#ifndef MP4_SWITCH_NX_PLATFORM_H
#define MP4_SWITCH_NX_PLATFORM_H

#include <stddef.h>

#define MP4_SWITCH_HOME "sdmc:/switch/partyboard"

#ifdef __cplusplus
extern "C" {
#endif

// The directory holding partyboard.nro (normally sdmc:/switch/partyboard); also the working
// directory, so res/, the disc image, saves and caches sit beside the .nro.
const char* mp4_switch_home(void);

// Called once the game starts, to drop the CPU boost used for the first shader compilation.
void mp4_switch_boot_done(void);

// Controllers the console reports as connected, the attached Joy-Con included.
int mp4_switch_controller_count(void);

// Rumble strength for every controller, 0-100 percent (sdl3on2).
void S3_SwitchSetRumbleStrength(int percent);

// Runs the GPU at its fastest handheld clock (460.8 MHz) in handheld mode while on.
void mp4_switch_set_handheld_gpu_boost(int on);

// Nonzero when the console is docked.
int mp4_switch_docked(void);

// Implemented by the port: applies the settings that differ between handheld and docked.
void mp4_switch_mode_changed(void);

// Shows the system's controller screen; nonzero if it ran.
int mp4_switch_show_controllers(void);

// The console's language as a GameCube OS language (0 English, 1 German, 2 French, 3 Spanish,
// 4 Italian). Languages the game does not have give English.
int mp4_switch_system_language(void);

// This build's release version, compared with GitHub's newest release by the update check.
// Raise it with each release (and the forwarder's VERSION in tools/switch/build_forwarder.sh).
#define MP4_SWITCH_VERSION "0.5.0"

// Nonzero while the network is up for the log (nxlink); otherwise nx_update.c brings it up itself.
int mp4_switch_sockets_up(void);

// Update check (nx_update.c): start it once at launch; the notice shows from the main thread.
void mp4_switch_start_update_check(void);
void mp4_switch_update_notice(void);

// Shared network (nx_net.c): sockets and the ssl service, by reference count.
int mp4_switch_net_acquire(void);
void mp4_switch_net_release(void);
// HTTPS GET (postData NULL) or POST; the body is malloc'ed and NUL-terminated. Nonzero on an answer.
int mp4_switch_https_request(const char *url, const char *postData, const char *contentType, const char *userAgent,
    char **outBody, size_t *outLength, int *outStatus);

// RetroAchievements (nx_cheevos.c), Casual mode. Everything from the main thread.
enum {
    MP4_CHEEVOS_OFF = 0,          // not signed in
    MP4_CHEEVOS_SIGNING_IN,
    MP4_CHEEVOS_LOADING,          // signed in, identifying the disc and loading the set
    MP4_CHEEVOS_ACTIVE,
    MP4_CHEEVOS_UNSUPPORTED_DISC, // signed in, but this disc has no set
    MP4_CHEEVOS_ERROR,            // see mp4_switch_cheevos_message
};

typedef struct Mp4Cheevo {
    char title[96];
    char description[256];
    char progress[24];
    char badge[640]; // local file, empty until downloaded
    unsigned points;
    int unlocked;
    long long unlockTime;
} Mp4Cheevo;

void mp4_switch_cheevos_start(int notices); // at launch: signs in with the saved token, if any
void mp4_switch_cheevos_login(const char *user, const char *password);
void mp4_switch_cheevos_logout(void);
void mp4_switch_cheevos_set_notices(int notices);
void mp4_switch_cheevos_frame(void); // once per frame, after the game's logic
int mp4_switch_cheevos_state(void);
const char *mp4_switch_cheevos_message(void);
const char *mp4_switch_cheevos_user(unsigned *points);
int mp4_switch_cheevos_summary(unsigned *unlocked, unsigned *total, unsigned *pointsUnlocked, unsigned *pointsTotal);
int mp4_switch_cheevos_list(Mp4Cheevo *out, int max);
// Downloads a badge (and its locked picture) from RetroAchievements when not on the SD card yet.
void mp4_switch_cheevos_fetch_badge(const char *badgeName);
void mp4_switch_cheevos_badge_path(const char *badgeName, int locked, char *out, size_t size);

// The console's UI font (pl service), kept loaded; nonzero on success.
int mp4_switch_system_font(const void **data, size_t *size);
// The system keyboard (password hides the text); nonzero when the player confirmed some text.
int mp4_switch_keyboard(const char *header, const char *guide, int password, char *out, size_t size);
// Nonzero when the console uses its dark theme.
int mp4_switch_dark_theme(void);

// A notice in the style of the console's own (src/port/ui/overlay.cpp); icon is a PNG path or NULL.
void ui_push_switch_notice(const char *icon, const char *title, const char *text);
// The menu's text in the console's language, looked up by its English wording (src/port/ui/i18n.cpp).
const char *ui_tr(const char *en);

#ifdef __cplusplus
}
#endif

#endif
