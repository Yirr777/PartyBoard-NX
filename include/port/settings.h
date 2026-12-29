// Credits: TwilitRealm

#ifndef PARTY_BOARD_CONFIG_H
#define PARTY_BOARD_CONFIG_H

#ifndef __cplusplus
#include <stdbool.h>
#endif
#include <card.h>

#ifdef __cplusplus
#include "port/config_var.hpp"

#include <os/OSRtc.h>

namespace partyboard {

using namespace config;

enum class GameLanguage : u8 {
    English = OS_LANGUAGE_ENGLISH,
    German = OS_LANGUAGE_GERMAN,
    French = OS_LANGUAGE_FRENCH,
    Spanish = OS_LANGUAGE_SPANISH,
    Italian = OS_LANGUAGE_ITALIAN,
};

enum class DiscVerificationState : u8 {
    Unknown = 0,
    Success,
    HashMismatch,
};

namespace config {
template <>
struct ConfigEnumRange<GameLanguage> {
    static constexpr auto min = GameLanguage::English;
    static constexpr auto max = GameLanguage::Italian;
};

template <>
struct ConfigEnumRange<DiscVerificationState> {
    static constexpr auto min = DiscVerificationState::Unknown;
    static constexpr auto max = DiscVerificationState::HashMismatch;
};

}

// Persistent user settings

struct UserSettings {
    // Program settings

    struct {
        // Video
        ConfigVar<bool> enableFullscreen;
        ConfigVar<bool> enableVsync;
        ConfigVar<bool> lockAspectRatio;
        ConfigVar<bool> widescreen;
        ConfigVar<int> wideBackdrops; // HU_WIDE_BACKDROP_* (port/widescreen.h)
        ConfigVar<int> hdTextures;    // texture packs in textures/: 0 off, 1 docked only, 2 always
        ConfigVar<bool> enableFpsOverlay;
        ConfigVar<int> fpsOverlayCorner;
    } video;

    struct {
        // Audio
        ConfigVar<int> masterVolume;
        ConfigVar<int> mainMusicVolume;
        ConfigVar<int> subMusicVolume;
        ConfigVar<int> soundEffectsVolume;
        ConfigVar<int> fanfareVolume;
        ConfigVar<bool> enableReverb;
        ConfigVar<bool> enableHrtf;
        ConfigVar<bool> menuSounds;
    } audio;

    // Game settings

    struct {
        ConfigVar<GameLanguage> language;

        // QoL
        ConfigVar<bool> enableQuickTransform;

        // Preferences
        ConfigVar<bool> pauseOnFocusLost;
        ConfigVar<bool> enableAchievementToasts;
        ConfigVar<bool> enableControllerToasts;
        ConfigVar<bool> switchButtonPrompts;
        ConfigVar<bool> achievementNotices; // RetroAchievements notices (Switch)
        // Controller rumble strength, 0-100 (Switch).
        ConfigVar<int> rumbleStrength;
        // Switch: the GPU's fastest handheld clock (460.8 MHz) in handheld mode.
        ConfigVar<bool> handheldGpuBoost;
        ConfigVar<bool> videoCapture; // read at startup by platforms/switch/nx_init.c
        ConfigVar<bool> switchSystemLanguage;

        // Graphics
        ConfigVar<int> internalResolutionScale;
        // On Switch, internalResolutionScale is for handheld mode and this one for docked.
        ConfigVar<int> internalResolutionScaleDocked;
        ConfigVar<int> shadowResolutionMultiplier;

        // Audio

        // Input
        ConfigVar<bool> allowBackgroundInput;

        // Cheats
        ConfigVar<bool> infiniteHearts;
        ConfigVar<bool> unlockAllMinigames;
        ConfigVar<bool> unlockBowsersGnarlyParty;

        // Technical

        // Controls
        ConfigVar<bool> enableTurboKeybind;

        // Tools
        ConfigVar<bool> speedrunMode;
        ConfigVar<bool> recordingMode;
    } game;

    struct {
        ConfigVar<std::string> isoPath;
        ConfigVar<DiscVerificationState> isoVerification;
        ConfigVar<std::string> graphicsBackend;
        ConfigVar<bool> skipPreLaunchUI;
        ConfigVar<bool> skipBootSequence;
        ConfigVar<bool> showPipelineCompilation;
        ConfigVar<bool> wasPresetChosen;
        ConfigVar<bool> enableCrashReporting;
        ConfigVar<bool> checkForUpdates;
        ConfigVar<int> cardFileType;
        ConfigVar<bool> enableAdvancedSettings;
    } backend;
};

UserSettings& getSettings();

// Applies video.widescreen and video.lockAspectRatio: the viewport policy and the game's 16:9 view.
void applyAspect();

// Applies the internal resolution for the current mode (on Switch, handheld or docked).
void applyInternalResolution();

// Loads or drops the texture packs in textures/ as video.hdTextures and the mode ask.
void applyTexturePacks();

// The language the game starts in: on Switch, the console's language unless one was picked.
GameLanguage effectiveLanguage();

void registerSettings();

}
#endif // __cplusplus

#ifdef __cplusplus
extern "C" {
#endif

CARDFileType partyboard_settings_card_file_type(void);
bool partyboard_settings_enableTurboKeybind(void);
bool partyboard_settings_skipBootSequence(void);
bool partyboard_settings_unlock_all_minigames(void);
bool partyboard_settings_unlock_bowsers_gnarly_party(void);
bool partyboard_settings_switch_button_prompts(void);
s32 partyboard_settings_shadow_resolution_multiplier(void);

#ifdef __cplusplus
}
#endif

#endif // PARTY_BOARD_CONFIG_H
