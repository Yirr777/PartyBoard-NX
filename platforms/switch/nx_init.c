// Party Board on Horizon: process setup and teardown in libnx's hooks around main().
// Structure follows new-coke/strikers' src/platform/switch/nx_init.c (CC0 1.0).

#include <dirent.h>
#include <errno.h>
#include <malloc.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <switch.h>
#include <arpa/inet.h>

#include "nx_platform.h"

int port_sqlite_vfs_register(void);

static int s_nxlink = -1;
static FILE* s_logFile;

// libnx fills these from the loader's argument string; argv[0] is the .nro's own sdmc: path.
extern int __system_argc;
extern char** __system_argv;

static char s_homeDir[512] = MP4_SWITCH_HOME;

const char* mp4_switch_home(void)
{
    return s_homeDir;
}

static void resolve_home(void)
{
    const char* exe = (__system_argc > 0 && __system_argv != NULL) ? __system_argv[0] : NULL;
    if (exe == NULL || strncmp(exe, "sdmc:/", 6) != 0 || strrchr(exe, '/') == NULL)
        return;
    const size_t n = (size_t)(strrchr(exe, '/') - exe);
    if (n == 0 || n >= sizeof s_homeDir)
        return;
    memcpy(s_homeDir, exe, n);
    s_homeDir[n] = '\0';
}

// Logs of earlier runs kept beside the current one (logs/partyboard-log-1.txt ... -9.txt).
#define MP4_SWITCH_OLD_LOGS 9

static void open_log_file(void)
{
    char path[600];
    snprintf(path, sizeof path, "%s/partyboard-log.txt", s_homeDir);
    // Only when the user opted in by creating the file (or with nxlink), since SD writes are slow.
    struct stat st;
    if (stat(path, &st) != 0)
        return;
    // The last runs' logs are kept in logs/ (partyboard-log-1.txt is the previous run), so a crash
    // is still there after launching again. The SD card's rename() fails onto an existing file:
    // the oldest goes first.
    if (st.st_size > 0)
    {
        char from[640], to[640];
        snprintf(from, sizeof from, "%s/logs", s_homeDir);
        mkdir(from, 0777);
        snprintf(to, sizeof to, "%s/logs/partyboard-log-%d.txt", s_homeDir, MP4_SWITCH_OLD_LOGS);
        remove(to);
        for (int i = MP4_SWITCH_OLD_LOGS - 1; i >= 1; i--)
        {
            snprintf(from, sizeof from, "%s/logs/partyboard-log-%d.txt", s_homeDir, i);
            snprintf(to, sizeof to, "%s/logs/partyboard-log-%d.txt", s_homeDir, i + 1);
            rename(from, to);
        }
        snprintf(to, sizeof to, "%s/logs/partyboard-log-1.txt", s_homeDir);
        rename(path, to);
    }
    s_logFile = freopen(path, "w", stdout);
    if (s_logFile != NULL)
    {
        dup2(fileno(stdout), fileno(stderr));
        setvbuf(stdout, NULL, _IOLBF, 0);
        setvbuf(stderr, NULL, _IONBF, 0);
    }
}

// Copies of the memory cards from earlier launches, kept in user/backups/ (MemoryCardA.USA.raw.1 is
// the newest). A new copy is made only when a card changed since the newest one.
#define MP4_SWITCH_SAVE_BACKUPS 5

static unsigned char *read_whole_file(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL)
        return NULL;
    unsigned char *data = NULL;
    if (fseek(file, 0, SEEK_END) == 0)
    {
        const long length = ftell(file);
        if (length > 0 && length <= 64L * 1024 * 1024 && fseek(file, 0, SEEK_SET) == 0)
        {
            data = malloc((size_t)length);
            if (data != NULL && fread(data, 1, (size_t)length, file) != (size_t)length)
            {
                free(data);
                data = NULL;
            }
            *size = (size_t)length;
        }
    }
    fclose(file);
    return data;
}

static void back_up_card(const char *userDir, const char *name)
{
    char path[640], from[700], to[700];
    snprintf(path, sizeof path, "%s/%s", userDir, name);
    size_t size = 0, newestSize = 0;
    unsigned char *card = read_whole_file(path, &size);
    if (card == NULL)
        return;
    snprintf(to, sizeof to, "%s/backups/%s.1", userDir, name);
    unsigned char *newest = read_whole_file(to, &newestSize);
    const bool same = newest != NULL && newestSize == size && memcmp(newest, card, size) == 0;
    free(newest);
    if (!same)
    {
        // The SD card's rename() fails onto an existing file: the oldest goes first.
        snprintf(to, sizeof to, "%s/backups/%s.%d", userDir, name, MP4_SWITCH_SAVE_BACKUPS);
        remove(to);
        for (int i = MP4_SWITCH_SAVE_BACKUPS - 1; i >= 1; i--)
        {
            snprintf(from, sizeof from, "%s/backups/%s.%d", userDir, name, i);
            snprintf(to, sizeof to, "%s/backups/%s.%d", userDir, name, i + 1);
            rename(from, to);
        }
        snprintf(to, sizeof to, "%s/backups/%s.1", userDir, name);
        FILE *copy = fopen(to, "wb");
        const bool ok = copy != NULL && fwrite(card, 1, size, copy) == size;
        if (copy != NULL && fclose(copy) != 0)
            fprintf(stderr, "[nx] save backup: could not finish %s\n", to);
        else if (!ok)
            fprintf(stderr, "[nx] save backup: could not write %s\n", to);
        else
            fprintf(stderr, "[nx] save backup: %s (%u KiB)\n", to, (unsigned)(size / 1024));
    }
    free(card);
}

static void back_up_saves(void)
{
    char userDir[600], backups[640];
    snprintf(userDir, sizeof userDir, "%s/user", s_homeDir);
    DIR *dir = opendir(userDir);
    if (dir == NULL)
        return;
    snprintf(backups, sizeof backups, "%s/backups", userDir);
    mkdir(backups, 0777);
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL)
    {
        const size_t n = strlen(entry->d_name);
        if (strncmp(entry->d_name, "MemoryCard", 10) == 0 && n > 4 && strcmp(entry->d_name + n - 4, ".raw") == 0)
            back_up_card(userDir, entry->d_name);
    }
    closedir(dir);
}

static bool video_capture_wanted(void)
{
    char path[640];
    size_t size = 0;
    snprintf(path, sizeof path, "%s/user/config.json", s_homeDir);
    unsigned char *config = read_whole_file(path, &size);
    if (config == NULL)
        return true;
    char *text = realloc(config, size + 1);
    if (text == NULL)
    {
        free(config);
        return true;
    }
    text[size] = '\0';
    bool wanted = true;
    const char *key = strstr(text, "\"game.videoCapture\"");
    if (key != NULL)
    {
        key = strchr(key, ':');
        while (key != NULL && (*key == ':' || *key == ' ' || *key == '\t'))
            key++;
        wanted = key == NULL || strncmp(key, "false", 5) != 0;
    }
    free(text);
    return wanted;
}

void userAppInit(void)
{
    if (R_SUCCEEDED(socketInitializeDefault()))
    {
        s_nxlink = nxlinkStdio();
        if (s_nxlink < 0)
        {
            // Launched from hbmenu, not netloader: the log can still go to a PC whose address is in
            // nxlink_host.txt, which listens on nxlink's port (28771), so a test build can be copied
            // over USB instead of sent over Wi-Fi.
            FILE *host = fopen("sdmc:/switch/partyboard/nxlink_host.txt", "r");
            if (host != NULL)
            {
                char address[64] = {0};
                if (fgets(address, sizeof address, host) != NULL)
                {
                    address[strcspn(address, " \r\n")] = '\0';
                    if (inet_aton(address, &__nxlink_host))
                        s_nxlink = nxlinkStdio();
                }
                fclose(host);
            }
        }
        if (s_nxlink < 0)
            socketExit();
    }

    resolve_home();
    mkdir(s_homeDir, 0777);
    chdir(s_homeDir);
    if (s_nxlink < 0)
        open_log_file();
    else
    {
        setvbuf(stdout, NULL, _IONBF, 0);
        setvbuf(stderr, NULL, _IONBF, 0);
    }
    fprintf(stderr, "[nx] Party Board home %s\n", s_homeDir);
    back_up_saves();

    if (R_SUCCEEDED(romfsInit()))
        setenv("PARTYBOARD_RESOURCES_DIR", "romfs:/", 0);

    // Launched from the album the process gets a few hundred MiB, less than the game needs.
    AppletType type = appletGetAppletType();
    if (type != AppletType_Application && type != AppletType_SystemApplication)
    {
        fprintf(stderr, "[nx] applet mode (type %d) has too little memory; exiting\n", (int)type);
        ErrorApplicationConfig error;
        if (R_SUCCEEDED(errorApplicationCreate(&error,
                "Party Board needs the full memory of title mode.",
                "Party Board cannot run from the album, which limits homebrew to a few hundred "
                "MiB.\n\nStart it from the HOME menu instead: hold R while launching any installed "
                "game, then pick Party Board in the homebrew menu.")))
            errorApplicationShow(&error);
        exit(1);
    }

    // Video capture (hold the Capture button). Works when the title's control.nacp allows it: the
    // forwarder's does; in title mode it is the host game's setting. It uses 96 MiB of the heap,
    // so - menu > Video > Video Capture can turn it off; the settings are not loaded yet, so the
    // choice is read straight from the config file and applies from the next launch.
    if (!video_capture_wanted())
        fprintf(stderr, "[nx] video capture off (settings)\n");
    else if (R_SUCCEEDED(appletInitializeGamePlayRecording()))
        appletSetGamePlayRecordingState(true);
    else
        fprintf(stderr, "[nx] video capture not available for this title\n");

    // Exit is not locked: HOME > Close ends the process at once, since the game loop has no
    // shutdown path to run first.
    // Shader compilation dominates the first launch; run the CPU at full speed while it does.
    appletSetCpuBoostMode(ApmCpuBoostMode_FastLoad);

    // NVK only exposes GPUs it knows as conformant without this; the Tegra X1 is not one.
    setenv("NVK_I_WANT_A_BROKEN_VULKAN_DRIVER", "1", 0);
    // The OpenGL ES fallback (devkitPro's Mesa nvc0) is what emulators run; without load
    // propagation its shaders avoid instruction forms they do not translate (IMAD with a
    // constant-buffer operand). NVK compiles with NAK and ignores this.
    setenv("NV50_PROG_OPTIMIZE", "1", 0);

    if (port_sqlite_vfs_register() != 0)
        fprintf(stderr, "[nx] SQLite file layer registration failed; caches will not persist\n");
}

int mp4_switch_system_language(void)
{
    static int cached = -1;
    if (cached >= 0)
        return cached;
    cached = 0;
    u64 code = 0;
    SetLanguage lang;
    if (R_SUCCEEDED(setInitialize())) {
        if (R_SUCCEEDED(setGetSystemLanguage(&code)) && R_SUCCEEDED(setMakeLanguage(code, &lang))) {
            switch (lang) {
                case SetLanguage_DE: cached = 1; break;
                case SetLanguage_FR:
                case SetLanguage_FRCA: cached = 2; break;
                case SetLanguage_ES:
                case SetLanguage_ES419: cached = 3; break;
                case SetLanguage_IT: cached = 4; break;
                default: cached = 0; break;
            }
        }
        setExit();
    }
    printf("[nx] system language -> %d\n", cached);
    return cached;
}

// The console's UI font, for notices in its style (src/port/ui). The pl service stays open: the
// font lives in its shared memory.
int mp4_switch_system_font(const void **data, size_t *size)
{
    static PlFontData font;
    static int state; // 0 not tried, 1 loaded, -1 failed
    if (state == 0)
    {
        state = -1;
        if (R_SUCCEEDED(plInitialize(PlServiceType_User)))
        {
            if (R_SUCCEEDED(plGetSharedFontByType(&font, PlSharedFontType_Standard)) && font.address != NULL)
                state = 1;
            else
                plExit();
        }
    }
    if (state != 1)
        return 0;
    *data = font.address;
    *size = font.size;
    return 1;
}

// The system keyboard; password hides what is typed. Nonzero when the player confirmed some text.
int mp4_switch_keyboard(const char *header, const char *guide, int password, char *out, size_t size)
{
    SwkbdConfig keyboard;
    if (R_FAILED(swkbdCreate(&keyboard, 0)))
        return 0;
    swkbdConfigMakePresetDefault(&keyboard);
    if (password)
        swkbdConfigMakePresetPassword(&keyboard);
    swkbdConfigSetHeaderText(&keyboard, header);
    swkbdConfigSetGuideText(&keyboard, guide);
    swkbdConfigSetStringLenMax(&keyboard, (u32)(size > 1 ? size - 1 : 1));
    out[0] = '\0';
    const Result rc = swkbdShow(&keyboard, out, size);
    swkbdClose(&keyboard);
    return R_SUCCEEDED(rc) && out[0] != '\0';
}

int mp4_switch_dark_theme(void)
{
    static int cached = -1;
    if (cached >= 0)
        return cached;
    cached = 1;
    ColorSetId id;
    if (R_SUCCEEDED(setsysInitialize()))
    {
        if (R_SUCCEEDED(setsysGetColorSetId(&id)))
            cached = id == ColorSetId_Dark;
        setsysExit();
    }
    return cached;
}

int mp4_switch_controller_count(void)
{
    int count = 0;
    for (int i = 0; i < 8; i++)
    {
        if (hidGetNpadStyleSet((HidNpadIdType)(HidNpadIdType_No1 + i)) != 0)
            count++;
    }
    if (hidGetNpadStyleSet(HidNpadIdType_Handheld) != 0)
        count++;
    return count;
}

// Which Joy-Con sit on the console's rails (0 if none), as device type
// bits. The handheld state's attributes do not say (both on the rails reads 0x3), and with only one
// there the handheld style is gone; the device type still names the halves.
static u32 rail_joycons_any_mode(void)
{
    return hidGetNpadDeviceType(HidNpadIdType_Handheld)
        & (HidDeviceTypeBits_HandheldLeft | HidDeviceTypeBits_HandheldRight | HidDeviceTypeBits_HandheldLarkHvcLeft
           | HidDeviceTypeBits_HandheldLarkHvcRight | HidDeviceTypeBits_HandheldLarkNesLeft
           | HidDeviceTypeBits_HandheldLarkNesRight);
}

int mp4_switch_docked(void)
{
    return appletGetOperationMode() == AppletOperationMode_Console;
}

// Whether the screen may be the single-player one: only while a Joy-Con is still on the console and
// no new controller came in (a new controller means more players, which that screen refuses).
static bool s_screenSingleOk = false;

int mp4_switch_show_controllers(void)
{
    // The system's controller screen, for up to the game's four players. It suspends the game the
    // way the HOME menu does, and the pads layer picks up whatever it changes.
    HidLaControllerSupportArg arg;
    hidLaCreateControllerSupportArg(&arg);
    arg.hdr.player_count_min = 1;
    // The system takes Joy-Con on the console only on its single-player screen: any other screen,
    // even one for a single player, asks to detach them. So one player in handheld mode gets that
    // screen, which takes the console's Joy-Con, a pair held together or a single Joy-Con.
    // A Joy-Con put back on the console means going back to handheld play, even after a
    // multiplayer game: the other screen would only ask to detach it again.
    const bool single = appletGetOperationMode() == AppletOperationMode_Handheld && s_screenSingleOk
                        && rail_joycons_any_mode() != 0;
    arg.hdr.player_count_max = single ? 1 : 4;
    s_screenSingleOk = false;
    arg.hdr.enable_take_over_connection = 1;
    arg.hdr.enable_left_justify = 1;
    arg.hdr.enable_permit_joy_dual = 1;
    arg.hdr.enable_single_mode = single;
    const Result rc = hidLaShowControllerSupport(NULL, &arg);
    // Leaving the screen with B ends it without a result, which libnx reports as LibAppletBadExit.
    if (rc == MAKERESULT(Module_Libnx, LibnxError_LibAppletBadExit))
        fprintf(stderr, "[nx] controller screen closed without changes\n");
    else if (R_FAILED(rc))
        fprintf(stderr, "[nx] controller screen failed: 0x%x\n", (unsigned)rc);
    return R_SUCCEEDED(rc);
}

// The GPU's fastest handheld clock, 460.8 MHz: one of the console's own handheld profiles (as gcNX
// uses), not an overclock. Docked, the console already runs the GPU faster and sets it itself.
#define MP4_SWITCH_HANDHELD_GPU_HZ 460800000u

static bool s_gpuBoostWanted;
static bool s_gpuBoosted;
static bool s_bootDone;
static u32 s_gpuRateBefore;
static ClkrstSession s_gpuClock;
static bool s_gpuClockOpen;
static u64 s_gpuCheckAt;

// Keeps the handheld GPU clock at 460.8 MHz while wanted. The console resets it when its
// performance profile changes (docking, the boot's CPU boost ending), so it is checked again
// every couple of seconds.
static void gpu_boost_update(bool force)
{
    const u64 now = armGetSystemTick();
    if (!force && armTicksToNs(now - s_gpuCheckAt) < 2000000000ull)
        return;
    s_gpuCheckAt = now;
    if (!s_bootDone)
        return;

    const bool handheld = appletGetOperationMode() == AppletOperationMode_Handheld;
    const bool want = s_gpuBoostWanted && handheld;
    if (!handheld)
        s_gpuBoosted = false; // the docked profile replaced ours
    if (!want && !s_gpuBoosted)
        return;
    if (!s_gpuClockOpen)
    {
        if (!hosversionAtLeast(8, 0, 0) || R_FAILED(clkrstInitialize()))
            return;
        if (R_FAILED(clkrstOpenSession(&s_gpuClock, PcvModuleId_GPU, 3)))
        {
            clkrstExit();
            return;
        }
        s_gpuClockOpen = true;
    }

    u32 hz = 0;
    if (R_FAILED(clkrstGetClockRate(&s_gpuClock, &hz)))
        return;
    if (want && hz < MP4_SWITCH_HANDHELD_GPU_HZ)
    {
        if (!s_gpuBoosted)
            s_gpuRateBefore = hz;
        if (R_SUCCEEDED(clkrstSetClockRate(&s_gpuClock, MP4_SWITCH_HANDHELD_GPU_HZ)) && !s_gpuBoosted)
        {
            s_gpuBoosted = true;
            fprintf(stderr, "[nx] handheld GPU at 460.8 MHz (was %.1f MHz)\n", hz / 1e6);
        }
    }
    else if (!want && s_gpuBoosted)
    {
        if (s_gpuRateBefore != 0)
            clkrstSetClockRate(&s_gpuClock, s_gpuRateBefore);
        s_gpuBoosted = false;
        fprintf(stderr, "[nx] handheld GPU back to %.1f MHz\n", s_gpuRateBefore / 1e6);
    }
}

void mp4_switch_set_handheld_gpu_boost(int on)
{
    s_gpuBoostWanted = on != 0;
    gpu_boost_update(true);
}

void mp4_switch_boot_done(void)
{
    static int done;
    if (done)
        return;
    done = 1;
    appletSetCpuBoostMode(ApmCpuBoostMode_Normal);
    s_bootDone = true;
    gpu_boost_update(true);
}

// Tint's recursive resolver and Dawn's error paths need more than newlib's default thread stack.
#define MP4_SWITCH_THREAD_STACK (16u * 1024u * 1024u)

int __real_pthread_create(pthread_t* thread, const pthread_attr_t* attr, void* (*start)(void*), void* arg);

int __wrap_pthread_create(pthread_t* thread, const pthread_attr_t* attr, void* (*start)(void*), void* arg)
{
    pthread_attr_t sized;
    size_t size = 0;
    if (attr != NULL)
    {
        sized = *attr;
        pthread_attr_getstacksize(&sized, &size);
    }
    else
    {
        pthread_attr_init(&sized);
    }
    if (size < MP4_SWITCH_THREAD_STACK)
        pthread_attr_setstacksize(&sized, MP4_SWITCH_THREAD_STACK);
    return __real_pthread_create(thread, &sized, start, arg);
}

// libnx's abort exits silently; a fault makes Atmosphere write a crash report with the PC.
__attribute__((noreturn)) void abort(void)
{
    fflush(NULL);
    volatile int* fault = NULL;
    *fault = 0;
    for (;;)
    {
    }
}

void userAppExit(void)
{
    appletSetCpuBoostMode(ApmCpuBoostMode_Normal);
    if (s_gpuClockOpen)
    {
        // Hand the console back the clock it had.
        s_gpuBoostWanted = false;
        gpu_boost_update(true);
        clkrstCloseSession(&s_gpuClock);
        clkrstExit();
    }
    fflush(NULL);
    romfsExit();
    if (s_nxlink >= 0)
    {
        close(s_nxlink);
        socketExit();
    }
}

// MusyX's mixer (hw_pc_nx.c). libnx's default core is the creator's, here the game thread's, so
// the mixer is pinned to core 2; core 3 belongs to the system. Slightly higher priority than the
// game, as a late cycle is an audible gap and a late frame is not.
static Thread s_audioThread;

int mp4_switch_audio_thread_start(void (*entry)(void*))
{
    if (R_FAILED(threadCreate(&s_audioThread, entry, NULL, NULL, 0x100000, 0x2B, 2)))
        return 0;
    if (R_FAILED(threadStart(&s_audioThread)))
    {
        threadClose(&s_audioThread);
        return 0;
    }
    return 1;
}

void mp4_switch_audio_thread_join(void)
{
    threadWaitForExit(&s_audioThread);
    threadClose(&s_audioThread);
}

// THP movie decoding (thpmain.c). The GameCube decoded movies in an idle thread beside the game;
// here the decoder gets core 1, so a 640x480 frame no longer costs the game thread its 16 ms.
static Thread s_movieThread;

int mp4_switch_movie_thread_start(void (*entry)(void*), void* arg)
{
    if (R_FAILED(threadCreate(&s_movieThread, entry, arg, NULL, 0x100000, 0x2C, 1)))
        return 0;
    if (R_FAILED(threadStart(&s_movieThread)))
    {
        threadClose(&s_movieThread);
        return 0;
    }
    return 1;
}

void mp4_switch_movie_thread_join(void)
{
    threadWaitForExit(&s_movieThread);
    threadClose(&s_movieThread);
}

void mp4_switch_sleep_ms(unsigned ms)
{
    svcSleepThread((s64)ms * 1000000);
}

// Frame statistics for hardware reports, written only when logging is on (see open_log_file).
extern char* fake_heap_end;
extern unsigned mp4_switch_audio_underruns;
extern size_t HuMemUsedMallocSizeGet(int heap);
extern size_t HuMemHeapSizeGet(int heap);

#define MP4_HEAP_DATA 2 // HEAP_DATA in include/game/memory.h
#define MP4_SWITCH_STATS_FRAMES 300u

static u64 s_frameStart, s_workSum, s_workMax, s_windowStart;
static unsigned s_statFrames;

void mp4_switch_frame_work_done(void)
{
    const u64 work = armGetSystemTick() - s_frameStart;
    s_workSum += work;
    if (work > s_workMax)
        s_workMax = work;
}

// As Switch games do, the system's controller screen opens by itself when a controller in use goes
// away: a Joy-Con taken off the console in handheld mode, a player's controller disconnected
// (turned off, out of battery or range), or a Joy-Con pair losing a half. There a lone Joy-Con can
// be registered sideways with SL + SR. Docking ends handheld input by changing the operation mode,
// and controllers drop while the game is suspended, so those do not count.
#define MP4_SWITCH_PLAYERS 4

// The controller's attributes (HidNpadAttribute), or 0 if nothing is connected.
static u32 npad_attributes(HidNpadIdType id)
{
    const u32 styles = hidGetNpadStyleSet(id);
    HidNpadCommonState state;
    size_t count = 0;
    if (styles & HidNpadStyleTag_NpadGc)
    {
        HidNpadGcState gc;
        if (hidGetNpadStatesGc(id, &gc, 1) != 0)
            return (gc.attributes & HidNpadAttribute_IsConnected) ? gc.attributes : 0;
        return 0;
    }
    if (styles & HidNpadStyleTag_NpadFullKey)
        count = hidGetNpadStatesFullKey(id, &state, 1);
    else if (styles & HidNpadStyleTag_NpadHandheld)
        count = hidGetNpadStatesHandheld(id, &state, 1);
    else if (styles & HidNpadStyleTag_NpadJoyDual)
        count = hidGetNpadStatesJoyDual(id, &state, 1);
    else if (styles & HidNpadStyleTag_NpadJoyLeft)
        count = hidGetNpadStatesJoyLeft(id, &state, 1);
    else if (styles & HidNpadStyleTag_NpadJoyRight)
        count = hidGetNpadStatesJoyRight(id, &state, 1);
    return count != 0 && (state.attributes & HidNpadAttribute_IsConnected) ? state.attributes : 0;
}

// Connected halves of a Joy-Con pair (0 to 2), or 1 for any other controller, 0 for none.
static int npad_parts(HidNpadIdType id)
{
    const u32 attributes = npad_attributes(id);
    if (attributes == 0)
        return 0;
    if ((hidGetNpadStyleSet(id) & HidNpadStyleTag_NpadJoyDual) && !(hidGetNpadStyleSet(id) & HidNpadStyleTag_NpadFullKey))
        return !!(attributes & HidNpadAttribute_IsLeftConnected) + !!(attributes & HidNpadAttribute_IsRightConnected);
    return 1;
}

static int s_padParts[MP4_SWITCH_PLAYERS];
static bool s_handheldAttached;
static u64 s_lastPadCheck;
// What changed the controllers, and when. The screen opens a moment later: a Joy-Con put back on
// the console leaves its player slot a moment before it joins handheld input, and a pair joins
// one half at a time.
static const char *s_padReason;
static u64 s_padChangedAt;
static int s_padPlayers; // players before the change
// Docking and undocking connect and drop controllers (a GameCube adapter lives on the dock) over
// a few seconds: the screen waits for that to settle, then opens if a player gained or lost one.
static AppletOperationMode s_lastMode;
static u64 s_modeChangedAt;

static void pad_changed(const char *reason, u64 now, int players)
{
    if (s_padReason != NULL)
        return;
    s_padReason = reason;
    s_padChangedAt = now;
    s_padPlayers = players;
}

// Opens the system's controller screen when the game's controllers change, as Switch games do: a
// controller connected or disconnected, a Joy-Con taken off the console or a pair split, or the
// console docked with nothing to play with.
static void check_controllers_lost(void)
{
    const u64 now = armGetSystemTick();
    const bool resumed = s_lastPadCheck == 0 || armTicksToNs(now - s_lastPadCheck) > 500000000ull;
    const AppletOperationMode mode = appletGetOperationMode();
    const bool handheldMode = mode == AppletOperationMode_Handheld;
    int i;
    s_lastPadCheck = now;

    if (resumed)
        s_padReason = NULL;

    int players = s_handheldAttached ? 1 : 0;
    for (i = 0; i < MP4_SWITCH_PLAYERS; i++)
        players += s_padParts[i] != 0;

    const bool modeChanged = !resumed && s_lastMode != mode && s_modeChangedAt != 0;
    if (s_lastMode != mode || s_modeChangedAt == 0)
    {
        if (s_modeChangedAt != 0)
            mp4_switch_mode_changed();
        s_lastMode = mode;
        s_modeChangedAt = now;
    }
    const bool settling = armTicksToNs(now - s_modeChangedAt) < 3000000000ull;

    const bool attached = handheldMode && npad_attributes(HidNpadIdType_Handheld) != 0;
    if (attached && !s_handheldAttached && s_padReason != NULL && players <= 1)
        s_padReason = NULL; // the Joy-Con went back on the console: handheld play goes on
    if (!resumed && handheldMode && s_handheldAttached && !attached)
        pad_changed("Joy-Con taken off the console", now, players);
    // The Joy-Con leave handheld play a moment before the console reports the dock: that was docking.
    static const char kDocked[] = "docked while playing on the console's Joy-Con";
    if (modeChanged && !handheldMode && s_padReason != NULL && strcmp(s_padReason, "Joy-Con taken off the console") == 0)
        s_padReason = kDocked;
    if (modeChanged && !handheldMode && s_handheldAttached)
        pad_changed(kDocked, now, players);
    s_handheldAttached = attached;

    for (i = 0; i < MP4_SWITCH_PLAYERS; i++)
    {
        const int parts = npad_parts((HidNpadIdType)(HidNpadIdType_No1 + i));
        if (!resumed && parts < s_padParts[i])
            pad_changed(parts == 0 ? "a player's controller disconnected" : "a Joy-Con pair lost a half", now, players);
        else if (!resumed && parts != 0 && s_padParts[i] == 0)
            pad_changed("a controller connected", now, players);
        s_padParts[i] = parts;
    }

    // Putting the Joy-Con back on the console takes a few seconds for the second one, and the console
    // may be on its way out of the dock: wait for both.
    const u64 wait = rail_joycons_any_mode() != 0 ? 4000000000ull : 1000000000ull;
    if (s_padReason != NULL && !settling && armTicksToNs(now - s_padChangedAt) >= wait)
    {
        fprintf(stderr, "[nx] %s; opening the controller screen (players %d, on the rails: 0x%x)\n", s_padReason,
                s_padPlayers, (unsigned)rail_joycons_any_mode());
        s_screenSingleOk = strcmp(s_padReason, "a controller connected") != 0;
        s_padReason = NULL;
        mp4_switch_show_controllers();
        // The screen changes the controllers: start over from what it leaves.
        s_lastPadCheck = 0;
    }
}

int mp4_switch_sockets_up(void)
{
    return s_nxlink >= 0;
}

extern void pb_ach_tick(void); // src/port/mp4_achievements_store.cpp

void mp4_switch_frame_done(void)
{
    mp4_switch_update_notice();
    mp4_switch_cheevos_frame();
    pb_ach_tick();
    const u64 now = armGetSystemTick();
    s_frameStart = now;
    check_controllers_lost();
    gpu_boost_update(false);
    if (s_nxlink < 0 && s_logFile == NULL)
        return;
    if (s_windowStart == 0)
    {
        s_windowStart = now;
        s_workSum = s_workMax = 0;
        s_statFrames = 0;
        return;
    }
    if (++s_statFrames < MP4_SWITCH_STATS_FRAMES)
        return;

    const double windowMs = (double)armTicksToNs(now - s_windowStart) / 1e6;
    const struct mallinfo heap = mallinfo();
    const unsigned long long heapFree =
        (unsigned long long)heap.fordblks + (unsigned long long)(fake_heap_end - (char*)sbrk(0));
    // The game's own HEAP_DATA holds its models; PartyBoard-X found a leak there on long boards.
    const size_t dataFree = HuMemHeapSizeGet(MP4_HEAP_DATA) - HuMemUsedMallocSizeGet(MP4_HEAP_DATA);
    fprintf(stderr,
            "[nx] perf %s: %.1f fps, work avg %.1f ms max %.1f ms, heap used %llu MiB free %llu MiB, "
            "HEAP_DATA free %zu KiB, audio underruns %u\n",
            appletGetOperationMode() == AppletOperationMode_Console ? "docked" : "handheld",
            s_statFrames * 1000.0 / windowMs,
            (double)armTicksToNs(s_workSum) / 1e6 / s_statFrames,
            (double)armTicksToNs(s_workMax) / 1e6,
            (unsigned long long)heap.uordblks >> 20, heapFree >> 20, dataFree >> 10,
            mp4_switch_audio_underruns);
    s_windowStart = now;
    s_workSum = s_workMax = 0;
    s_statFrames = 0;
}
