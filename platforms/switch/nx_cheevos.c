// RetroAchievements (Casual mode), as RetroAchievements allows native ports since 6 December 2026:
// the original Mario Party 4 set as it is, the disc identified by the same hash the emulators use,
// and a User-Agent of our own. rcheevos evaluates the set; this file gives it the GameCube memory
// it expects, sends its requests from a worker thread and turns its events into notices.
//
// Memory: the set reads GameCube addresses (config/GMPE01_01/symbols.txt). The game's globals keep
// their GameCube layout here, so each read is answered from the port's variable, in big-endian:
// whole structs are rebuilt once a frame with the save code's byteswaps, and arrays of structs
// with pointers in them (sprites, models) are translated field by field. A read the map does not
// cover answers 0 and is logged once, so a missing address shows up in the log.
#include <dirent.h>
#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <switch.h>

#include "rc_client.h"
#include "rc_consoles.h"
#include "rc_hash.h"

#include "dolphin.h"
#include "game/gamework_data.h"
#include "game/hu3d.h"
#include "game/sprite.h"
#include "port/byteswap.h"
#include "port/mp4_achievements.h"

#include "nx_platform.h"

#define CHEEVOS_LOG(...) fprintf(stderr, "[ra] " __VA_ARGS__)

// Game globals that are static in their files (data.c, objmain.c, board/roll.c).
extern s32 partyboard_ra_data_dir_id(void);
extern const void *partyboard_ra_ovl_history(void);
extern const s8 *partyboard_ra_dice_value(void);
SHARED_SYM extern s32 omovlhisidx;
SHARED_SYM extern s32 omcurovl;
SHARED_SYM extern s16 mgBattleStarMax;
SHARED_SYM extern HUSPRITE HuSprData[];
SHARED_SYM extern HU3DMODEL Hu3DData[];

static rc_client_t *s_client;
static int s_state = MP4_CHEEVOS_OFF;
static char s_message[160];
static char s_userAgent[96];
static char s_dir[600];
static char s_hash[33];
static bool s_toasts = true;
static bool s_netHeld;

// ---------------------------------------------------------------------------------------------
// Worker thread: server requests, badge downloads and the disc hash, one at a time.

enum { JOB_REQUEST, JOB_BADGE, JOB_HASH };

typedef struct Job {
    int kind;
    char *url;
    char *post;
    char *contentType;
    char *path; // JOB_BADGE: where to save
    rc_client_server_callback_t callback;
    void *callbackData;
    // Filled by the worker.
    char *body;
    size_t length;
    int status;
    struct Job *next;
} Job;

static pthread_mutex_t s_jobLock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t s_jobCond = PTHREAD_COND_INITIALIZER;
static Job *s_jobs, *s_jobsTail; // waiting for the worker
static Job *s_done, *s_doneTail; // waiting for the main thread
static bool s_workerUp;

static char *dup_or_null(const char *text)
{
    return text != NULL ? strdup(text) : NULL;
}

static void free_job(Job *job)
{
    free(job->url);
    free(job->post);
    free(job->contentType);
    free(job->path);
    free(job->body);
    free(job);
}

static void push_job(Job **head, Job **tail, Job *job)
{
    job->next = NULL;
    if (*tail != NULL)
        (*tail)->next = job;
    else
        *head = job;
    *tail = job;
}

static void make_dirs(const char *path)
{
    char buffer[640];
    snprintf(buffer, sizeof buffer, "%s", path);
    for (char *p = buffer + 1; *p; p++)
    {
        if (*p == '/')
        {
            *p = '\0';
            mkdir(buffer, 0777);
            *p = '/';
        }
    }
    mkdir(buffer, 0777);
}

static bool file_exists(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && st.st_size > 0;
}

static void save_file(const char *path, const char *data, size_t length)
{
    char temp[660];
    snprintf(temp, sizeof temp, "%s.tmp", path);
    FILE *file = fopen(temp, "wb");
    if (file == NULL)
        return;
    const bool ok = fwrite(data, 1, length, file) == length;
    fclose(file);
    if (ok)
    {
        remove(path);
        rename(temp, path);
    }
    else
        remove(temp);
}

// Disc reads for rc_hash, through the port's disc layer (ISO, GCM, CISO or GCZ alike).
typedef struct {
    int64_t position;
} DiscFile;

static void *disc_open(const char *path)
{
    (void)path;
    return calloc(1, sizeof(DiscFile));
}

static void disc_seek(void *handle, int64_t offset, int origin)
{
    DiscFile *file = handle;
    if (origin == SEEK_SET)
        file->position = offset;
    else if (origin == SEEK_CUR)
        file->position += offset;
    else
        file->position = 0x57058000 + offset; // a GameCube disc's size
}

static int64_t disc_tell(void *handle)
{
    return ((DiscFile *)handle)->position;
}

static size_t disc_read(void *handle, void *buffer, size_t size)
{
    DiscFile *file = handle;
    DVDCommandBlock block;
    memset(&block, 0, sizeof block);
    if (!DVDReadAbsAsyncPrio(&block, buffer, (s32)size, (s32)file->position, NULL, 2))
        return 0;
    s32 state;
    while ((state = DVDGetCommandBlockStatus(&block)) != DVD_STATE_END && state != DVD_STATE_FATAL_ERROR
           && state != DVD_STATE_CANCELED)
        svcSleepThread(1000000);
    if (state != DVD_STATE_END)
        return 0;
    file->position += block.transferredSize;
    return block.transferredSize;
}

static void disc_close(void *handle)
{
    free(handle);
}

static void hash_message(const char *message, const rc_hash_iterator_t *iterator)
{
    (void)iterator;
    CHEEVOS_LOG("hash: %s\n", message);
}

static void run_job(Job *job)
{
    if (job->kind == JOB_HASH)
    {
        rc_hash_iterator_t iterator;
        rc_hash_initialize_iterator(&iterator, "game.iso", NULL, 0);
        iterator.callbacks.filereader.open = disc_open;
        iterator.callbacks.filereader.seek = disc_seek;
        iterator.callbacks.filereader.tell = disc_tell;
        iterator.callbacks.filereader.read = disc_read;
        iterator.callbacks.filereader.close = disc_close;
        iterator.callbacks.error_message = hash_message;
        char hash[33];
        job->status = rc_hash_generate(hash, RC_CONSOLE_GAMECUBE, &iterator) ? 1 : 0;
        rc_hash_destroy_iterator(&iterator);
        if (job->status)
            job->body = strdup(hash);
        return;
    }

    if (!s_netHeld)
    {
        job->status = RC_API_SERVER_RESPONSE_RETRYABLE_CLIENT_ERROR;
        return;
    }
    const u64 start = armGetSystemTick();
    if (!mp4_switch_https_request(job->url, job->post, job->contentType, s_userAgent, &job->body, &job->length, &job->status))
    {
        if (job->kind == JOB_BADGE)
            CHEEVOS_LOG("badge %s failed after %llu ms\n", strrchr(job->url, '/') + 1,
                (unsigned long long)(armTicksToNs(armGetSystemTick() - start) / 1000000));
        job->status = RC_API_SERVER_RESPONSE_RETRYABLE_CLIENT_ERROR;
        free(job->body);
        job->body = NULL;
        job->length = 0;
        return;
    }
    if (job->kind == JOB_BADGE)
    {
        if (job->status == 200 && job->length > 0)
            save_file(job->path, job->body, job->length);
        else
            CHEEVOS_LOG("badge %s: HTTP %d\n", strrchr(job->url, '/') + 1, job->status);
        // One picture at a time with a pause between them, so the downloads stay out of the game's way.
        svcSleepThread(100000000ull);
        return;
    }
    // The set's definition, kept for checking the memory map against what the set reads.
    if (job->status == 200 && job->post != NULL && (strstr(job->post, "r=achievementsets") != NULL || strstr(job->post, "r=patch") != NULL))
    {
        char path[640];
        snprintf(path, sizeof path, "%s/set.json", s_dir);
        save_file(path, job->body, job->length);
    }
}

static void *worker_main(void *arg)
{
    (void)arg;
    for (;;)
    {
        pthread_mutex_lock(&s_jobLock);
        while (s_jobs == NULL)
            pthread_cond_wait(&s_jobCond, &s_jobLock);
        Job *job = s_jobs;
        s_jobs = job->next;
        if (s_jobs == NULL)
            s_jobsTail = NULL;
        pthread_mutex_unlock(&s_jobLock);

        run_job(job);

        pthread_mutex_lock(&s_jobLock);
        push_job(&s_done, &s_doneTail, job);
        pthread_mutex_unlock(&s_jobLock);
    }
    return NULL;
}

static void queue_job(Job *job)
{
    pthread_mutex_lock(&s_jobLock);
    if (!s_workerUp)
    {
        pthread_t thread;
        if (pthread_create(&thread, NULL, worker_main, NULL) == 0)
        {
            pthread_detach(thread);
            s_workerUp = true;
        }
    }
    push_job(&s_jobs, &s_jobsTail, job);
    pthread_cond_signal(&s_jobCond);
    pthread_mutex_unlock(&s_jobLock);
}

static void server_call(const rc_api_request_t *request, rc_client_server_callback_t callback, void *callbackData,
    rc_client_t *client)
{
    (void)client;
    Job *job = calloc(1, sizeof(Job));
    job->kind = JOB_REQUEST;
    job->url = dup_or_null(request->url);
    job->post = dup_or_null(request->post_data);
    job->contentType = dup_or_null(request->content_type);
    job->callback = callback;
    job->callbackData = callbackData;
    queue_job(job);
}

// ---------------------------------------------------------------------------------------------
// GameCube memory.

#define GC(addr) ((addr) & 0x01FFFFFFu)

static u8 s_gcPlayerCfg[0x28];
static u8 s_gcPlayer[0xC0];
static u8 s_gcSystem[0xDC];
static u8 s_gcGameStat[0x118];

static void put_be16(u8 *out, u16 value)
{
    out[0] = (u8)(value >> 8);
    out[1] = (u8)value;
}

static void put_be32(u8 *out, u32 value)
{
    out[0] = (u8)(value >> 24);
    out[1] = (u8)(value >> 16);
    out[2] = (u8)(value >> 8);
    out[3] = (u8)value;
}

_Static_assert(sizeof(PlayerConfig) * 4 == 0x28, "PlayerConfig keeps its GameCube size");
_Static_assert(sizeof(PlayerState) == 0x30, "PlayerState keeps its GameCube size");
_Static_assert(sizeof(SystemState) == 0xDC, "SystemState keeps its GameCube size");
_Static_assert(sizeof(GameStat) == 0x118, "GameStat keeps its GameCube size");

static void build_images(void)
{
    for (int i = 0; i < 4; i++)
    {
        const s16 *fields = (const s16 *)&GWPlayerCfg[i];
        for (int f = 0; f < 5; f++)
            put_be16(s_gcPlayerCfg + i * 10 + f * 2, (u16)fields[f]);
        PlayerState player = GWPlayer[i];
        byteswap_playerstate(&player);
        memcpy(s_gcPlayer + i * 0x30, &player, 0x30);
    }
    SystemState system = GWSystem;
    byteswap_systemstate(&system);
    memcpy(s_gcSystem, &system, sizeof system);
    GameStat stat = GWGameStat;
    byteswap_gamestat(&stat);
    memcpy(s_gcGameStat, &stat, sizeof stat);
}

// A byte of a little-endian field seen as big-endian: the field starts at port offset fieldPort
// and is size bytes long; index is the byte's position in the big-endian field.
static u8 field_byte(const u8 *base, size_t fieldPort, int size, int index)
{
    return base[fieldPort + (size_t)(size - 1 - index)];
}

// HUSPRITE: GameCube size 0x64. Offsets up to 0x3B are the same here; past the 4-byte pointers
// the fields move.
static bool sprite_byte(u32 offset, u8 *out)
{
    const u32 index = offset / 0x64, field = offset % 0x64;
    if (index >= HUSPR_MAX)
        return false;
    const u8 *base = (const u8 *)&HuSprData[index];
    if (field < 4)
        *out = base[field];
    else if (field < 0x10)
        *out = field_byte(base, field & ~1u, 2, (int)(field & 1));
    else if (field < 0x38)
        *out = field_byte(base, field & ~3u, 4, (int)(field & 3));
    else if (field < 0x3C)
        *out = field_byte(base, field & ~1u, 2, (int)(field & 1));
    else if (field >= 0x4C && field < 0x54)
        *out = field_byte(base, offsetof(HUSPRITE, work) + ((field - 0x4C) & ~1u), 2, (int)(field & 1));
    else if (field >= 0x58 && field < 0x62)
        *out = field_byte(base, offsetof(HUSPRITE, bgBank) + ((field - 0x58) & ~1u), 2, (int)(field & 1));
    else
        return false; // pointers
    return true;
}

// HU3DMODEL: GameCube size 0x124. Offsets up to 0x47 (before mallocNo) are the same here.
static bool model_byte(u32 offset, u8 *out)
{
    const u32 index = offset / 0x124, field = offset % 0x124;
    if (index >= HU3D_MODEL_MAX || field >= 0x48)
        return false;
    const u8 *base = (const u8 *)&Hu3DData[index];
    if (field < 6)
        *out = base[field];
    else
        *out = field_byte(base, field & ~1u, 2, (int)(field & 1));
    return true;
}

typedef struct {
    u32 start, size;
} Region;

static Region s_logged[64];
static int s_loggedCount;

static void log_unmapped(u32 address)
{
    for (int i = 0; i < s_loggedCount; i++)
    {
        if (address >= s_logged[i].start && address < s_logged[i].start + s_logged[i].size)
            return;
    }
    if (s_loggedCount < (int)(sizeof s_logged / sizeof s_logged[0]))
        s_logged[s_loggedCount++] = (Region){address & ~3u, 4};
    CHEEVOS_LOG("unmapped read 0x%08X\n", 0x80000000u | address);
}

static bool gc_byte(u32 address, u8 *out)
{
    u8 temp[4];
    if (address >= GC(0x80142840) && address < GC(0x80142844)) // ReadDataStat[0].dirId
    {
        put_be32(temp, (u32)partyboard_ra_data_dir_id());
        *out = temp[address - GC(0x80142840)];
        return true;
    }
    if (address >= GC(0x8014C490) && address < GC(0x8014C490) + 0x9600)
        return sprite_byte(address - GC(0x8014C490), out);
    if (address >= GC(0x801677C0) && address < GC(0x801677C0) + 0x24800)
        return model_byte(address - GC(0x801677C0), out);
    if (address >= GC(0x8018FB38) && address < GC(0x8018FB38) + 0xC0) // omovlhis: 16 x {s32, s32, s32}
    {
        const u32 offset = address - GC(0x8018FB38);
        const s32 *history = partyboard_ra_ovl_history();
        put_be32(temp, (u32)history[offset / 4]);
        *out = temp[offset & 3];
        return true;
    }
    if (address >= GC(0x8018FC10) && address < GC(0x8018FC10) + 0x28)
    {
        *out = s_gcPlayerCfg[address - GC(0x8018FC10)];
        return true;
    }
    if (address >= GC(0x8018FC38) && address < GC(0x8018FC38) + 0xC0)
    {
        *out = s_gcPlayer[address - GC(0x8018FC38)];
        return true;
    }
    if (address >= GC(0x8018FCF8) && address < GC(0x8018FCF8) + 0xDC)
    {
        *out = s_gcSystem[address - GC(0x8018FCF8)];
        return true;
    }
    if (address >= GC(0x8018FDD8) && address < GC(0x8018FDD8) + 0x118)
    {
        *out = s_gcGameStat[address - GC(0x8018FDD8)];
        return true;
    }
    if (address >= GC(0x801D3CD8) && address < GC(0x801D3CDC))
    {
        put_be32(temp, (u32)omovlhisidx);
        *out = temp[address - GC(0x801D3CD8)];
        return true;
    }
    if (address >= GC(0x801D3CE0) && address < GC(0x801D3CE4))
    {
        put_be32(temp, (u32)omcurovl);
        *out = temp[address - GC(0x801D3CE0)];
        return true;
    }
    if (address >= GC(0x801D3E96) && address < GC(0x801D3E98))
    {
        put_be16(temp, (u16)mgBattleStarMax);
        *out = temp[address - GC(0x801D3E96)];
        return true;
    }
    if (address >= GC(0x801D40A2) && address < GC(0x801D40A5))
    {
        *out = (u8)partyboard_ra_dice_value()[address - GC(0x801D40A2)];
        return true;
    }
    return false;
}

static uint32_t read_memory(uint32_t address, uint8_t *buffer, uint32_t count, rc_client_t *client)
{
    (void)client;
    if (address + count > 0x01800000u) // 24 MiB of main memory
        return 0;
    for (uint32_t i = 0; i < count; i++)
    {
        if (!gc_byte(address + i, &buffer[i]))
        {
            buffer[i] = 0;
            log_unmapped(address + i);
        }
    }
    return count;
}

// ---------------------------------------------------------------------------------------------
// Account, game and badges.

static void credentials_path(char *path, size_t size)
{
    snprintf(path, size, "%s/account.txt", s_dir);
}

static void save_credentials(const char *user, const char *token)
{
    char path[640], text[256];
    credentials_path(path, sizeof path);
    const int length = snprintf(text, sizeof text, "%s\n%s\n", user, token);
    if (length > 0 && (size_t)length < sizeof text)
        save_file(path, text, (size_t)length);
}

static bool load_credentials(char *user, size_t userSize, char *token, size_t tokenSize)
{
    char path[640];
    credentials_path(path, sizeof path);
    FILE *file = fopen(path, "r");
    if (file == NULL)
        return false;
    const bool ok = fgets(user, (int)userSize, file) != NULL && fgets(token, (int)tokenSize, file) != NULL;
    fclose(file);
    user[strcspn(user, "\r\n")] = '\0';
    token[strcspn(token, "\r\n")] = '\0';
    return ok && user[0] && token[0];
}

void mp4_switch_cheevos_badge_path(const char *badgeName, int locked, char *out, size_t size)
{
    snprintf(out, size, "%s/badges/%s%s.png", s_dir, badgeName, locked ? "_lock" : "");
}

static void queue_badge(const char *badgeName, int locked)
{
    char path[640];
    mp4_switch_cheevos_badge_path(badgeName, locked, path, sizeof path);
    if (file_exists(path))
        return;
    Job *job = calloc(1, sizeof(Job));
    job->kind = JOB_BADGE;
    char url[160];
    snprintf(url, sizeof url, "https://media.retroachievements.org/Badge/%s%s.png", badgeName, locked ? "_lock" : "");
    job->url = strdup(url);
    job->path = strdup(path);
    queue_job(job);
}

// Party Board's own achievements use the set's pictures too, with or without an account.
void mp4_switch_cheevos_fetch_badge(const char *badgeName)
{
    if (s_dir[0] == '\0')
        snprintf(s_dir, sizeof s_dir, "user/retroachievements");
    static bool s_dirsMade;
    if (!s_dirsMade)
    {
        char badges[640];
        snprintf(badges, sizeof badges, "%s/badges", s_dir);
        make_dirs(badges);
        s_dirsMade = true;
    }
    if (!s_netHeld)
        s_netHeld = mp4_switch_net_acquire() != 0;
    queue_badge(badgeName, 0);
    queue_badge(badgeName, 1);
}

static void queue_all_badges(void)
{
    rc_client_achievement_list_t *list =
        rc_client_create_achievement_list(s_client, RC_CLIENT_ACHIEVEMENT_CATEGORY_CORE, RC_CLIENT_ACHIEVEMENT_LIST_GROUPING_LOCK_STATE);
    if (list == NULL)
        return;
    for (uint32_t b = 0; b < list->num_buckets; b++)
    {
        for (uint32_t a = 0; a < list->buckets[b].num_achievements; a++)
        {
            const rc_client_achievement_t *achievement = list->buckets[b].achievements[a];
            queue_badge(achievement->badge_name, 0);
            queue_badge(achievement->badge_name, 1);
        }
    }
    rc_client_destroy_achievement_list(list);
}

static void set_message(const char *format, const char *detail)
{
    snprintf(s_message, sizeof s_message, format, detail != NULL ? detail : "");
}

static void game_loaded(int result, const char *error, rc_client_t *client, void *userdata)
{
    (void)client;
    (void)userdata;
    if (result != RC_OK)
    {
        s_state = result == RC_NO_GAME_LOADED ? MP4_CHEEVOS_UNSUPPORTED_DISC : MP4_CHEEVOS_ERROR;
        if (result == RC_NO_GAME_LOADED)
            set_message(ui_tr("This disc has no achievements on RetroAchievements. The set supports Mario Party 4 (USA) (Rev 1)."), NULL);
        else
            set_message(ui_tr("Could not load the achievements: %s"), error);
        CHEEVOS_LOG("game not loaded (%d): %s, hash %s\n", result, error != NULL ? error : "", s_hash);
        return;
    }
    s_state = MP4_CHEEVOS_ACTIVE;
    rc_client_user_game_summary_t summary;
    rc_client_get_user_game_summary(s_client, &summary);
    CHEEVOS_LOG("game loaded: %u of %u achievements unlocked (Casual)\n", summary.num_unlocked_achievements,
        summary.num_core_achievements);
    s_message[0] = '\0';
    queue_all_badges();
    if (s_toasts)
    {
        char content[96];
        snprintf(content, sizeof content, ui_tr("%u of %u achievements unlocked"), summary.num_unlocked_achievements,
            summary.num_core_achievements);
        ui_push_switch_notice(NULL, "RetroAchievements", content);
    }
}

static void start_hash(void)
{
    if (s_hash[0])
    {
        s_state = MP4_CHEEVOS_LOADING;
        rc_client_begin_load_game(s_client, s_hash, game_loaded, NULL);
        return;
    }
    s_state = MP4_CHEEVOS_LOADING;
    Job *job = calloc(1, sizeof(Job));
    job->kind = JOB_HASH;
    queue_job(job);
}

static void logged_in(int result, const char *error, rc_client_t *client, void *userdata)
{
    (void)client;
    (void)userdata;
    if (result != RC_OK)
    {
        CHEEVOS_LOG("login failed (%d): %s\n", result, error != NULL ? error : "");
        if (result == RC_INVALID_CREDENTIALS || result == RC_EXPIRED_TOKEN || result == RC_ACCESS_DENIED)
        {
            char path[640];
            credentials_path(path, sizeof path);
            remove(path);
            s_state = MP4_CHEEVOS_OFF;
            set_message(ui_tr("Sign-in failed: %s"), error);
        }
        else
        {
            s_state = MP4_CHEEVOS_ERROR;
            set_message(ui_tr("Could not reach RetroAchievements: %s"), error);
        }
        return;
    }
    const rc_client_user_t *user = rc_client_get_user_info(s_client);
    save_credentials(user->username, user->token);
    CHEEVOS_LOG("signed in as %s (%u Casual points)\n", user->display_name, user->score_softcore);
    s_message[0] = '\0';
    start_hash();
}

static void event_handler(const rc_client_event_t *event, rc_client_t *client)
{
    (void)client;
    switch (event->type)
    {
    case RC_CLIENT_EVENT_ACHIEVEMENT_TRIGGERED:
    {
        const rc_client_achievement_t *achievement = event->achievement;
        CHEEVOS_LOG("unlocked %u: %s\n", achievement->id, achievement->title);
        if (pb_ach_award_ra(achievement->id))
            break; // shown (once) by Party Board's own achievements
        if (s_toasts)
        {
            char badge[640], line[160];
            mp4_switch_cheevos_badge_path(achievement->badge_name, 0, badge, sizeof badge);
            snprintf(line, sizeof line, "%s (%u)", achievement->title, achievement->points);
            ui_push_switch_notice(file_exists(badge) ? badge : NULL, ui_tr("Achievement unlocked"), line);
        }
        break;
    }
    case RC_CLIENT_EVENT_GAME_COMPLETED:
        CHEEVOS_LOG("set completed\n");
        break;
    case RC_CLIENT_EVENT_SERVER_ERROR:
        CHEEVOS_LOG("server error: %s\n", event->server_error != NULL ? event->server_error->error_message : "");
        break;
    case RC_CLIENT_EVENT_DISCONNECTED:
        CHEEVOS_LOG("offline: unlocks will be sent later\n");
        break;
    case RC_CLIENT_EVENT_RECONNECTED:
        CHEEVOS_LOG("back online: pending unlocks sent\n");
        break;
    default:
        break;
    }
}

static void log_message(const char *message, const rc_client_t *client)
{
    (void)client;
    CHEEVOS_LOG("%s\n", message);
}

static bool ensure_client(void)
{
    if (s_client != NULL)
        return true;
    snprintf(s_dir, sizeof s_dir, "user/retroachievements"); // relative to the working directory, for the UI too
    char badges[640];
    snprintf(badges, sizeof badges, "%s/badges", s_dir);
    make_dirs(badges);
    s_client = rc_client_create(read_memory, server_call);
    if (s_client == NULL)
        return false;
    rc_client_enable_logging(s_client, RC_CLIENT_LOG_LEVEL_WARN, log_message);
    rc_client_set_hardcore_enabled(s_client, 0); // RetroAchievements allows native ports in Casual mode only
    rc_client_set_unofficial_enabled(s_client, 0);
    rc_client_set_event_handler(s_client, event_handler);
    char clause[48];
    rc_client_get_user_agent_clause(s_client, clause, sizeof clause);
    snprintf(s_userAgent, sizeof s_userAgent, "PartyBoardNX/%s (Nintendo Switch) %s", MP4_SWITCH_VERSION, clause);
    if (!s_netHeld)
        s_netHeld = mp4_switch_net_acquire() != 0;
    return true;
}

// ---------------------------------------------------------------------------------------------
// Public, main thread only.

void mp4_switch_cheevos_start(int notices)
{
    s_toasts = notices != 0;
    char user[64], token[64];
    snprintf(s_dir, sizeof s_dir, "user/retroachievements"); // relative to the working directory, for the UI too
    if (!load_credentials(user, sizeof user, token, sizeof token))
        return;
    if (!ensure_client())
        return;
    s_state = MP4_CHEEVOS_SIGNING_IN;
    rc_client_begin_login_with_token(s_client, user, token, logged_in, NULL);
}

void mp4_switch_cheevos_login(const char *user, const char *password)
{
    if (!ensure_client())
        return;
    if (rc_client_get_user_info(s_client) != NULL)
        rc_client_logout(s_client);
    s_state = MP4_CHEEVOS_SIGNING_IN;
    s_message[0] = '\0';
    rc_client_begin_login_with_password(s_client, user, password, logged_in, NULL);
}

void mp4_switch_cheevos_logout(void)
{
    if (s_client != NULL)
        rc_client_logout(s_client); // also unloads the game
    char path[640];
    credentials_path(path, sizeof path);
    remove(path);
    s_state = MP4_CHEEVOS_OFF;
    s_message[0] = '\0';
}

void mp4_switch_cheevos_set_notices(int notices)
{
    s_toasts = notices != 0;
}

void mp4_switch_cheevos_frame(void)
{
    if (s_client == NULL && !s_workerUp)
        return;
    // Finished jobs: answers to rcheevos, and the hash.
    pthread_mutex_lock(&s_jobLock);
    Job *done = s_done;
    s_done = s_doneTail = NULL;
    pthread_mutex_unlock(&s_jobLock);
    while (done != NULL)
    {
        Job *next = done->next;
        if (done->kind == JOB_REQUEST && s_client != NULL)
        {
            rc_api_server_response_t response = {.body = done->body, .body_length = done->length, .http_status_code = done->status};
            done->callback(&response, done->callbackData);
        }
        else if (done->kind == JOB_HASH && s_client != NULL)
        {
            if (done->status && done->body != NULL)
            {
                snprintf(s_hash, sizeof s_hash, "%s", done->body);
                CHEEVOS_LOG("disc hash %s\n", s_hash);
                if (rc_client_get_user_info(s_client) != NULL)
                    rc_client_begin_load_game(s_client, s_hash, game_loaded, NULL);
            }
            else
            {
                s_state = MP4_CHEEVOS_ERROR;
                set_message(ui_tr("Could not read the disc to identify it."), NULL);
            }
        }
        free_job(done);
        done = next;
    }
    if (s_client == NULL)
        return;
    if (s_state == MP4_CHEEVOS_ACTIVE)
    {
        build_images();
        rc_client_do_frame(s_client);
    }
    else
        rc_client_idle(s_client);
}

int mp4_switch_cheevos_state(void)
{
    return s_state;
}

const char *mp4_switch_cheevos_message(void)
{
    return s_message;
}

const char *mp4_switch_cheevos_user(unsigned *points)
{
    const rc_client_user_t *user = s_client != NULL ? rc_client_get_user_info(s_client) : NULL;
    if (user == NULL)
        return NULL;
    if (points != NULL)
        *points = user->score_softcore;
    return user->display_name;
}

int mp4_switch_cheevos_summary(unsigned *unlocked, unsigned *total, unsigned *pointsUnlocked, unsigned *pointsTotal)
{
    if (s_state != MP4_CHEEVOS_ACTIVE)
        return 0;
    rc_client_user_game_summary_t summary;
    rc_client_get_user_game_summary(s_client, &summary);
    *unlocked = summary.num_unlocked_achievements;
    *total = summary.num_core_achievements;
    *pointsUnlocked = summary.points_unlocked;
    *pointsTotal = summary.points_core;
    return 1;
}

int mp4_switch_cheevos_list(Mp4Cheevo *out, int max)
{
    if (s_state != MP4_CHEEVOS_ACTIVE)
        return 0;
    rc_client_achievement_list_t *list =
        rc_client_create_achievement_list(s_client, RC_CLIENT_ACHIEVEMENT_CATEGORY_CORE, RC_CLIENT_ACHIEVEMENT_LIST_GROUPING_LOCK_STATE);
    if (list == NULL)
        return 0;
    int count = 0;
    for (uint32_t b = 0; b < list->num_buckets; b++)
    {
        for (uint32_t a = 0; a < list->buckets[b].num_achievements && count < max; a++)
        {
            const rc_client_achievement_t *achievement = list->buckets[b].achievements[a];
            Mp4Cheevo *item = &out[count++];
            snprintf(item->title, sizeof item->title, "%s", achievement->title);
            snprintf(item->description, sizeof item->description, "%s", achievement->description);
            snprintf(item->progress, sizeof item->progress, "%s", achievement->measured_progress);
            item->points = achievement->points;
            item->unlocked = (achievement->unlocked & RC_CLIENT_ACHIEVEMENT_UNLOCKED_SOFTCORE) != 0;
            item->unlockTime = (long long)achievement->unlock_time;
            mp4_switch_cheevos_badge_path(achievement->badge_name, !item->unlocked, item->badge, sizeof item->badge);
            if (!file_exists(item->badge))
                item->badge[0] = '\0';
        }
    }
    rc_client_destroy_achievement_list(list);
    return count;
}
