#include "port/settings.h"
#include "port/config.hpp"
#include "port/widescreen.h"
#include <dolphin/gx/GXAurora.h>
#include <dolphin/vi.h>
#include <aurora/texture.hpp>
#include <cstdio>
#include <filesystem>
#include <string>
#ifdef __SWITCH__
#include "nx_platform.h"
#endif

namespace partyboard {

UserSettings g_userSettings = {
    .video = {
        .enableFullscreen {"video.enableFullscreen", false},
        .enableVsync {"video.enableVsync", true},
        // Stretching the 4:3 picture to a wide screen distorts it; on Switch the choice is 16:9
        // (port/widescreen.h) or the original 4:3 with side bars.
#ifdef __SWITCH__
        .lockAspectRatio {"video.lockAspectRatio", true},
        .widescreen {"video.widescreen", true},
        .wideBackdrops {"video.menusAndMovies", HU_WIDE_BACKDROP_AUTO},
        // HD textures cost the handheld GPU about 6 ms a frame in the heavier menus: docked only.
        .hdTextures {"video.hdTextures", 1},
#else
        .lockAspectRatio {"video.lockAspectRatio", false},
        .widescreen {"video.widescreen", false},
        .wideBackdrops {"video.menusAndMovies", HU_WIDE_BACKDROP_AUTO},
        .hdTextures {"video.hdTextures", 2},
#endif
        .enableFpsOverlay {"game.enableFpsOverlay", false},
        .fpsOverlayCorner {"game.fpsOverlayCorner", 0},
    },

    .audio = {
        .masterVolume {"audio.masterVolume", 80},
        .mainMusicVolume {"audio.mainMusicVolume", 100},
        .subMusicVolume {"audio.subMusicVolume", 100},
        .soundEffectsVolume {"audio.soundEffectsVolume", 100},
        .fanfareVolume {"audio.fanfareVolume", 100},
        .enableReverb {"audio.enableReverb", true},
        .enableHrtf {"audio.enableHrtf", false},
        .menuSounds {"audio.menuSounds", true},
    },

    .game = {
        .language { "game.language", GameLanguage::English },

        // Quality of Life
        .enableQuickTransform {"game.enableQuickTransform", false},

        // Preferences
        .pauseOnFocusLost {"game.pauseOnFocusLost", false},
        .enableAchievementToasts {"game.enableAchievementToasts", true},
        .enableControllerToasts {"game.enableControllerToasts", true},
        .switchButtonPrompts {"game.switchButtonPrompts", true},
        .achievementNotices {"game.achievementNotices", true},
        .rumbleStrength {"game.rumbleStrength", 100},
        .handheldGpuBoost {"game.handheldGpuBoost", true},
        .videoCapture {"game.videoCapture", true},
        .switchSystemLanguage {"game.switchSystemLanguage", true},

        // Graphics
        .internalResolutionScale {"game.internalResolutionScale", 0},
        .internalResolutionScaleDocked {"game.internalResolutionScaleDocked", 0},
        .shadowResolutionMultiplier {"game.shadowResolutionMultiplier", 0}, // 0: Auto

        // Audio

        // Input
        .allowBackgroundInput {"game.allowBackgroundInput", true},

        // Cheats
        .infiniteHearts {"game.infiniteHearts", false},
        .unlockAllMinigames {"game.unlockAllMinigames", false},
        .unlockBowsersGnarlyParty {"game.unlockBowsersGnarlyParty", false},

        // Technical

        // Controls
        .enableTurboKeybind {"game.enableTurboKeybind", false},

        // Tools
        .speedrunMode {"game.speedrunMode", false},
        .recordingMode {"game.recordingMode", false}
    },

    .backend = {
        .isoPath {"backend.isoPath", ""},
        .isoVerification {"backend.isoVerification", DiscVerificationState::Unknown},
        .graphicsBackend {"backend.graphicsBackend", "auto"},
#ifdef __SWITCH__
        // Its own key on Switch: earlier builds saved the PC default (false) without showing it.
        .skipPreLaunchUI {"backend.switchSkipMainMenu", true},
#else
        .skipPreLaunchUI {"backend.skipPreLaunchUI", false},
#endif
        .skipBootSequence {"backend.skipBootSequence", false},
        .showPipelineCompilation {"backend.showPipelineCompilation", false},
        .wasPresetChosen {"backend.wasPresetChosen", false},
        .enableCrashReporting {"backend.enableCrashReporting", true},
        .checkForUpdates {"backend.checkForUpdates", true},
        .cardFileType {"backend.cardFileType", static_cast<int>(CARD_RAWIMAGE)},
        .enableAdvancedSettings {"backend.enableAdvancedSettings", false},
    }
};

UserSettings& getSettings() {
    return g_userSettings;
}

void applyInternalResolution() {
    int scale = g_userSettings.game.internalResolutionScale.getValue();
#ifdef __SWITCH__
    if (mp4_switch_docked()) {
        scale = g_userSettings.game.internalResolutionScaleDocked.getValue();
    }
#endif
    VISetFrameBufferScale(static_cast<float>(scale));
#ifdef __SWITCH__
    printf("[nx] internal resolution %s: %s\n", mp4_switch_docked() ? "docked" : "handheld",
           scale <= 0 ? "auto" : (std::to_string(scale) + "x").c_str());
#endif
}

void applyTexturePacks() {
    // HD texture packs in Dolphin's format (tex1_<w>x<h>_<hash>_<format>.png/.dds), anywhere
    // under textures/ beside the game: a pack's folders go in as they are, as in Dolphin's
    // Load/Textures (whose packs for this game use the region-free ID GMP). Aurora reads each
    // file only when its texture is first drawn; dropping them puts the game's own back.
    static aurora::texture::ReplacementGroup s_group;
    static bool s_loaded = false;
    const int mode = g_userSettings.video.hdTextures.getValue();
#ifdef __SWITCH__
    const bool want = mode == 2 || (mode == 1 && mp4_switch_docked());
#else
    const bool want = mode != 0;
#endif
    if (want == s_loaded) {
        return;
    }
    if (want) {
        std::error_code ec;
        const std::filesystem::path dir("textures");
        if (!std::filesystem::is_directory(dir, ec)) {
            return;
        }
        s_group = aurora::texture::load_replacement_directory(dir);
        s_loaded = true;
        std::printf("[nx] HD textures on: %zu replacement(s) in textures\n", s_group.registrations.size());
    }
    else {
        aurora::texture::unregister_replacements(s_group);
        s_group = {};
        s_loaded = false;
        std::printf("[nx] HD textures off\n");
    }
}

void applyAspect() {
    const bool wide = g_userSettings.video.widescreen.getValue();
    PartyBoard_SetWidescreen(wide);
    const int backdrops = g_userSettings.video.wideBackdrops.getValue();
    PartyBoard_WideBackdrops = backdrops >= HU_WIDE_BACKDROP_ORIGINAL && backdrops <= HU_WIDE_BACKDROP_AUTO
        ? backdrops : HU_WIDE_BACKDROP_AUTO;
#ifdef __SWITCH__
    static const char *const kBackdropNames[] = {"original 4:3", "stretch", "zoom", "auto"};
    printf("[nx] widescreen %s, menus and movies: %s\n", wide ? "on" : "off", kBackdropNames[PartyBoard_WideBackdrops]);
#endif
    if (wide || !g_userSettings.video.lockAspectRatio.getValue()) {
        AuroraSetViewportPolicy(AURORA_VIEWPORT_STRETCH);
    } else {
        AuroraSetViewportPolicy(AURORA_VIEWPORT_FIT);
    }
}

GameLanguage effectiveLanguage() {
#ifdef __SWITCH__
    if (g_userSettings.game.switchSystemLanguage.getValue()) {
        return static_cast<GameLanguage>(mp4_switch_system_language());
    }
#endif
    return g_userSettings.game.language.getValue();
}

void registerSettings() {
    // Video
    Register(g_userSettings.video.enableFullscreen);
    Register(g_userSettings.video.enableVsync);
    Register(g_userSettings.video.lockAspectRatio);
    Register(g_userSettings.video.widescreen);
    Register(g_userSettings.video.wideBackdrops);
    Register(g_userSettings.video.hdTextures);
    Register(g_userSettings.video.enableFpsOverlay);
    Register(g_userSettings.video.fpsOverlayCorner);

    // Audio
    Register(g_userSettings.audio.masterVolume);
    Register(g_userSettings.audio.mainMusicVolume);
    Register(g_userSettings.audio.subMusicVolume);
    Register(g_userSettings.audio.soundEffectsVolume);
    Register(g_userSettings.audio.fanfareVolume);
    Register(g_userSettings.audio.enableReverb);
    Register(g_userSettings.audio.enableHrtf);
    Register(g_userSettings.audio.menuSounds);

    // Game
    Register(g_userSettings.game.language);
    Register(g_userSettings.game.enableQuickTransform);
    Register(g_userSettings.game.pauseOnFocusLost);
    Register(g_userSettings.game.internalResolutionScale);
    Register(g_userSettings.game.internalResolutionScaleDocked);
    Register(g_userSettings.game.shadowResolutionMultiplier);
    Register(g_userSettings.game.enableAchievementToasts);
    Register(g_userSettings.game.enableControllerToasts);
    Register(g_userSettings.game.switchButtonPrompts);
    Register(g_userSettings.game.achievementNotices);
    Register(g_userSettings.game.rumbleStrength);
    Register(g_userSettings.game.handheldGpuBoost);
    Register(g_userSettings.game.videoCapture);
    Register(g_userSettings.game.switchSystemLanguage);
    Register(g_userSettings.game.enableTurboKeybind);
    Register(g_userSettings.game.speedrunMode);
    Register(g_userSettings.game.recordingMode);
    Register(g_userSettings.game.infiniteHearts);
    Register(g_userSettings.game.unlockAllMinigames);
    Register(g_userSettings.game.unlockBowsersGnarlyParty);
    Register(g_userSettings.game.allowBackgroundInput);

    Register(g_userSettings.backend.isoPath);
    Register(g_userSettings.backend.isoVerification);
    Register(g_userSettings.backend.graphicsBackend);
    Register(g_userSettings.backend.skipPreLaunchUI);
    Register(g_userSettings.backend.skipBootSequence);
    Register(g_userSettings.backend.showPipelineCompilation);
    Register(g_userSettings.backend.wasPresetChosen);
    Register(g_userSettings.backend.enableCrashReporting);
    Register(g_userSettings.backend.checkForUpdates);
    Register(g_userSettings.backend.cardFileType);
    Register(g_userSettings.backend.enableAdvancedSettings);
}

}

extern "C" {

CARDFileType partyboard_settings_card_file_type(void)
{
    return (CARDFileType)partyboard::getSettings().backend.cardFileType.getValue();
}

bool partyboard_settings_enableTurboKeybind(void)
{
    return partyboard::getSettings().game.enableTurboKeybind;
}

bool partyboard_settings_skipBootSequence(void)
{
    return partyboard::getSettings().backend.skipBootSequence;
}

bool partyboard_settings_unlock_all_minigames(void)
{
    return partyboard::getSettings().game.unlockAllMinigames.getValue();
}

s32 partyboard_settings_shadow_resolution_multiplier(void)
{
    const s32 value = partyboard::getSettings().game.shadowResolutionMultiplier.getValue();
    if (value > 0) {
        return value;
    }
    // Auto: the original size in handheld, 4x on the TV, where the GPU has room for it.
#ifdef __SWITCH__
    return mp4_switch_docked() ? 4 : 1;
#else
    return 4;
#endif
}

bool partyboard_settings_switch_button_prompts(void)
{
    return partyboard::getSettings().game.switchButtonPrompts.getValue();
}

bool partyboard_settings_unlock_bowsers_gnarly_party(void)
{
    return partyboard::getSettings().game.unlockBowsersGnarlyParty.getValue();
}
}

#ifdef __SWITCH__
// Called by the Switch layer when the console docks or undocks.
extern "C" void mp4_switch_mode_changed(void) {
    partyboard::applyInternalResolution();
    partyboard::applyTexturePacks();
}
#endif
