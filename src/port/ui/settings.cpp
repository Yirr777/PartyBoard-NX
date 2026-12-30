// Credits: TwilitRealm

#include "i18n.hpp"
#include "settings.hpp"

#include "aurora/gfx.h"
#include "bool_button.hpp"
#include "controller_config.hpp"
#include "port/config.hpp"
#include "../imgui/ImGuiEngine.hpp"
#include "../file_select.hpp"
#include "graphics_tuner.hpp"
#include "menu_bar.hpp"
#include "number_button.hpp"
#include "port/audio.h"
#include <fmt/format.h>
#ifdef __SWITCH__
#include "nx_platform.h"
#include "port/mp4_achievements.h"
#include <chrono>
#include <ctime>
#endif
#include "pane.hpp"
#include "prelaunch.hpp"
#include "ui.hpp"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <memory>
#include <vector>
#include <aurora/aurora.h>
#include <game/disp.h>
#include <port/widescreen.h>
#include <gx/GXAurora.h>
#include <vi.h>

namespace partyboard::ui {
namespace {

    constexpr std::array kLanguageNames = {
        "English",
        "German",
        "French",
        "Spanish",
        "Italian",
    };

    constexpr std::array kCardFileTypes = {
        "Card Image",
        "GCI Folder",
    };

    constexpr std::array kFpsOverlayCornerNames = {
        "Top Left",
        "Top Right",
        "Bottom Left",
        "Bottom Right",
    };

    constexpr std::array kGyroInputModeLabels = {
        "Sensor",
        "Mouse",
    };

    bool try_parse_backend(std::string_view backend, AuroraBackend &outBackend)
    {
        if (backend == "auto") {
            outBackend = BACKEND_AUTO;
            return true;
        }
        if (backend == "d3d11") {
            outBackend = BACKEND_D3D11;
            return true;
        }
        if (backend == "d3d12") {
            outBackend = BACKEND_D3D12;
            return true;
        }
        if (backend == "metal") {
            outBackend = BACKEND_METAL;
            return true;
        }
        if (backend == "vulkan") {
            outBackend = BACKEND_VULKAN;
            return true;
        }
        if (backend == "opengl") {
            outBackend = BACKEND_OPENGL;
            return true;
        }
        if (backend == "opengles") {
            outBackend = BACKEND_OPENGLES;
            return true;
        }
        if (backend == "webgpu") {
            outBackend = BACKEND_WEBGPU;
            return true;
        }
        if (backend == "null") {
            outBackend = BACKEND_NULL;
            return true;
        }

        return false;
    }

    std::string_view backend_name(AuroraBackend backend)
    {
        switch (backend) {
            default:
                return "Auto";
            case BACKEND_D3D12:
                return "D3D12";
            case BACKEND_D3D11:
                return "D3D11";
            case BACKEND_METAL:
                return "Metal";
            case BACKEND_VULKAN:
                return "Vulkan";
            case BACKEND_OPENGL:
                return "OpenGL";
            case BACKEND_OPENGLES:
                return "OpenGL ES";
            case BACKEND_WEBGPU:
                return "WebGPU";
            case BACKEND_NULL:
                return "Null";
        }
    }

    std::string_view backend_id(AuroraBackend backend)
    {
        switch (backend) {
            default:
                return "auto";
            case BACKEND_D3D12:
                return "d3d12";
            case BACKEND_D3D11:
                return "d3d11";
            case BACKEND_METAL:
                return "metal";
            case BACKEND_VULKAN:
                return "vulkan";
            case BACKEND_OPENGL:
                return "opengl";
            case BACKEND_OPENGLES:
                return "opengles";
            case BACKEND_WEBGPU:
                return "webgpu";
            case BACKEND_NULL:
                return "null";
        }
    }

    std::vector<AuroraBackend> available_backends()
    {
        std::vector<AuroraBackend> backends;
        backends.emplace_back(BACKEND_AUTO);
        size_t backendCount = 0;
        const AuroraBackend *raw = aurora_get_available_backends(&backendCount);
        for (size_t i = 0; i < backendCount; ++i) {
            // Do not expose NULL or D3D11
            if (raw[i] != BACKEND_NULL && raw[i] != BACKEND_D3D11) {
                backends.emplace_back(raw[i]);
            }
        }
        return backends;
    }

    AuroraBackend configured_backend()
    {
        AuroraBackend configuredBackend = BACKEND_AUTO;
        const auto configuredId = getSettings().backend.graphicsBackend.getValue();
        if (!try_parse_backend(configuredId, configuredBackend)) {
            configuredBackend = BACKEND_AUTO;
        }
        return configuredBackend;
    }

    // TODO PC
    void reset_for_speedrun_mode()
    {
        getSettings().game.infiniteHearts.setValue(false);

        getSettings().game.enableTurboKeybind.setValue(false);
    }

    const Rml::String kInternalResolutionHelpText = "Configure the resolution used for rendering the game. Higher values are more demanding on "
                                                    "your graphics hardware.";
    const Rml::String kShadowResolutionHelpText = "Configure the shadow-map resolution. Higher values improve shadow quality but increase GPU "
                                                  "and memory usage. Auto: the original size in handheld mode, 4× docked.";
    const Rml::String kBloomHelpText = "Configure the post-processing bloom effect. Classic uses the original bloom pass; Dusk uses "
                                       "a higher-quality bloom pass.";
    const Rml::String kBloomBrightnessHelpText = "Configure bloom intensity. Higher values make bright areas glow more strongly.";
    const Rml::String kUnlockFramerateHelpText = "Uses inter-frame interpolation to enable higher frame rates.<br/><br/>May introduce minor "
                                                 "visual artifacts or animation glitches.";

    int float_setting_percent(ConfigVar<float> &var)
    {
        return static_cast<int>(var.getValue() * 100.0f + 0.5f);
    }

    struct ConfigBoolProps {
        Rml::String key;
        Rml::String icon;
        Rml::String helpText;
        std::function<void(bool)> onChange;
        std::function<bool()> isDisabled;
    };

    SelectButton &config_bool_select(Pane &leftPane, Pane &rightPane, ConfigVar<bool> &var, ConfigBoolProps props)
    {
        auto &button = leftPane.add_child<BoolButton>(BoolButton::Props {
            .key = std::move(props.key),
            .icon = std::move(props.icon),
            .getValue = [&var] { return var.getValue(); },
            .setValue =
                [&var, callback = std::move(props.onChange)](bool value) {
                    if (value == var.getValue()) {
                        return;
                    }
                    var.setValue(value);
                    config::Save();
                    if (callback) {
                        callback(value);
                    }
                },
            .isDisabled = std::move(props.isDisabled),
            .isModified = [&var] { return var.getValue() != var.getDefaultValue(); },
        });
        leftPane.register_control(button, rightPane, [helpText = std::move(props.helpText)](Pane &pane) {
            pane.clear();
            pane.add_rml(helpText);
        });
        return button;
    }

    SelectButton &config_percent_select(Pane &leftPane, Pane &rightPane, ConfigVar<float> &var, Rml::String key, Rml::String helpText, int min,
        int max, int step = 5, std::function<bool()> isDisabled = {})
    {
        auto &button = leftPane.add_child<NumberButton>(NumberButton::Props {
            .key = std::move(key),
            .getValue = [&var] { return float_setting_percent(var); },
            .setValue =
                [&var, min, max](int value) {
                    var.setValue(std::clamp(value, min, max) / 100.0f);
                    config::Save();
                },
            .isDisabled = std::move(isDisabled),
            .isModified = [&var] { return var.getValue() != var.getDefaultValue(); },
            .min = min,
            .max = max,
            .step = step,
            .suffix = "%",
        });
        leftPane.register_control(button, rightPane, [helpText = std::move(helpText)](Pane &pane) {
            pane.clear();
            pane.add_text(helpText);
        });
        return button;
    }

    template <typename T>
    void graphics_tuner_control(Window &window, Pane &leftPane, Pane &rightPane, ConfigVar<T> &var, const GraphicsTunerProps &props, bool prelaunch)
    {
        leftPane.register_control(leftPane
                                      .add_select_button({
                                          .key = props.title,
                                          .getValue =
                                              [&var, option = props.option] {
                                                  if constexpr (std::is_same_v<T, float>) {
                                                      return format_graphics_setting_value(option, float_setting_percent(var));
                                                  }
                                                  else {
                                                      return format_graphics_setting_value(option, static_cast<int>(var.getValue()));
                                                  }
                                              },
                                          .isModified = [&var] { return var.getValue() != var.getDefaultValue(); },
                                          .submit = false,
                                      })
                                      .on_nav_command([&window, props, prelaunch](Rml::Event &, NavCommand cmd) {
                                          if (cmd == NavCommand::Confirm || cmd == NavCommand::Left || cmd == NavCommand::Right) {
                                              window.push(std::make_unique<GraphicsTuner>(props, prelaunch));
                                              return true;
                                          }
                                          return false;
                                      }),
            rightPane, [helpText = props.helpText](Pane &pane) {
                pane.clear();
                pane.add_text(helpText);
            });
    }

#ifdef __SWITCH__
    // Mario Party 4 disc images beside the .nro, by name.
    std::vector<std::string> switch_disc_images()
    {
        std::vector<std::string> found;
        std::error_code ec;
        for (const auto &entry : std::filesystem::directory_iterator(mp4_switch_home(), ec)) {
            if (!entry.is_regular_file(ec)) {
                continue;
            }
            std::string ext = entry.path().extension().string();
            for (auto &c : ext) {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            if (ext != ".iso" && ext != ".gcm" && ext != ".ciso" && ext != ".gcz") {
                continue;
            }
            iso::DiscInfo info {};
            if (iso::inspect(entry.path().string().c_str(), info) == iso::ValidationError::Success) {
                found.push_back(entry.path().string());
            }
        }
        std::sort(found.begin(), found.end());
        return found;
    }
#endif

} // namespace

SettingsWindow::SettingsWindow(bool prelaunch)
    : mPrelaunch(prelaunch)
{
    if (prelaunch) {
        mSuppressNavFallback = true;
#ifdef __SWITCH__
        add_tab("Startup", [this](Rml::Element *content) {
#else
        add_tab("Prelaunch", [this](Rml::Element *content) {
#endif
            auto &leftPane = add_child<Pane>(content, Pane::Type::Controlled);
            auto &rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);

#ifndef __SWITCH__
            leftPane.register_control(leftPane
                                          .add_select_button({
                                              .key = "Disc Image",
                                              .getValue =
                                                  [] {
                                                      const auto &path = prelaunch_state().configuredDiscPath;
                                                      std::string display;
                                                      if (path.empty()) {
                                                          display = "(none)";
                                                      }
                                                      else {
                                                          display = display_name_for_path(path);
                                                          if (display.empty()) {
                                                              display = path;
                                                          }
                                                      }
                                                      return display;
                                                  },
                                              .isModified =
                                                  [] {
                                                      const auto &state = prelaunch_state();
                                                      const auto &active = state.activeDiscPath;
                                                      return !active.empty() && state.configuredDiscPath != active;
                                                  },
                                          })
                                          .on_pressed([] { open_iso_picker(); }),
                rightPane, [](Pane &pane) {
                    pane.add_rml("Set the disc image that Party Board uses to launch the game.<br/><br/>"
                                 "Changes require a restart.");
                });
#else
            // Most people keep one disc image; the choice only appears when there are several.
            if (switch_disc_images().size() > 1) {
                leftPane.register_control(leftPane.add_select_button({
                                              .key = "Disc Image",
                                              .getValue =
                                                  [] {
                                                      const auto &path = prelaunch_state().configuredDiscPath;
                                                      return path.empty() ? Rml::String { "(none)" }
                                                                          : std::filesystem::path(path).filename().string();
                                                  },
                                              .isModified =
                                                  [] {
                                                      const auto &state = prelaunch_state();
                                                      return !state.activeDiscPath.empty() && state.configuredDiscPath != state.activeDiscPath;
                                                  },
                                          }),
                    rightPane, [](Pane &pane) {
                        for (const auto &path : switch_disc_images()) {
                            pane.add_button({
                                                .text = std::filesystem::path(path).filename().string(),
                                                .isSelected = [path] { return prelaunch_state().configuredDiscPath == path; },
                                            })
                                .on_pressed([path] {
                                    getSettings().backend.isoPath.setValue(path);
                                    getSettings().backend.isoVerification.setValue(DiscVerificationState::Unknown);
                                    config::Save();
                                    prelaunch_state().configuredDiscPath = path;
                                    refresh_configured_disc_state();
                                });
                        }
                        pane.add_rml("<br/>The Mario Party 4 disc images in sd:/switch/partyboard/.<br/><br/>"
                                     "Changes require a restart.");
                    });
            }
#endif
            leftPane.register_control(leftPane.add_select_button({
                                          .key = "Language",
                                          .getValue =
                                              [] {
                                                  const auto &state = prelaunch_state();
                                                  if (!state.configuredDiscCanLaunch || !state.configuredDiscInfo.isPal) {
                                                      return Rml::String { kLanguageNames[0] };
                                                  }
                                                  const u8 idx = static_cast<u8>(effectiveLanguage());
#ifdef __SWITCH__
                                                  if (getSettings().game.switchSystemLanguage.getValue()) {
                                                      return fmt::format(fmt::runtime(tr("System ({})")), tr(kLanguageNames[idx]));
                                                  }
#endif
                                                  return Rml::String { kLanguageNames[idx] };
                                              },
                                          .isDisabled =
                                              [] {
                                                  const auto &state = prelaunch_state();
                                                  return !state.configuredDiscCanLaunch || !state.configuredDiscInfo.isPal;
                                              },
                                          .isModified = [] { return effectiveLanguage() != prelaunch_state().initialLanguage; },
                                      }),
                rightPane, [](Pane &pane) {
#ifdef __SWITCH__
                    pane.add_button({
                                        .text = "System",
                                        .isSelected = [] { return getSettings().game.switchSystemLanguage.getValue(); },
                                    })
                        .on_pressed([] {
                            getSettings().game.switchSystemLanguage.setValue(true);
                            config::Save();
                        });
#endif
                    for (int i = 0; i < kLanguageNames.size(); i++) {
                        pane.add_button({
                                            .text = kLanguageNames[i],
                                            .isSelected = [i] {
#ifdef __SWITCH__
                                                if (getSettings().game.switchSystemLanguage.getValue()) {
                                                    return false;
                                                }
#endif
                                                return getSettings().game.language.getValue() == static_cast<GameLanguage>(i);
                                            },
                                        })
                            .on_pressed([i] {
                                // mDoAud_seStartMenu(kSoundItemChange); // TODO PC
#ifdef __SWITCH__
                                getSettings().game.switchSystemLanguage.setValue(false);
#endif
                                getSettings().game.language.setValue(static_cast<GameLanguage>(i));
                                config::Save();
                            });
                    }
#ifdef __SWITCH__
                    pane.add_rml("<br/>System uses the console's language. Japanese and other languages the game "
                                 "does not have use English. Only European discs have more than English.<br/><br/>"
                                 "Changes require a restart.");
#else
                    pane.add_rml("<br/>Changes require a restart.");
#endif
                });
            leftPane.register_control(
                leftPane.add_select_button({
                    .key = "Graphics Backend",
                    .getValue = [] { return Rml::String { backend_name(configured_backend()) }; },
                    .isModified = [] { return getSettings().backend.graphicsBackend.getValue() != prelaunch_state().initialGraphicsBackend; },
                }),
                rightPane, [](Pane &pane) {
                    const auto availableBackends = available_backends();
                    for (const auto backend : availableBackends) {
                        pane.add_button({
                                            .text = Rml::String { backend_name(backend) },
                                            .isSelected = [backend] { return configured_backend() == backend; },
                                        })
                            .on_pressed([backend] {
                                // mDoAud_seStartMenu(kSoundItemChange); // TODO PC
                                getSettings().backend.graphicsBackend.setValue(std::string { backend_id(backend) });
                                config::Save();
                            });
                    }
                    pane.add_rml("<br/>Changes require a restart.");
                });
            leftPane.register_control(
                leftPane.add_select_button({
                    .key = "Save File Type",
                    .getValue = [] { return kCardFileTypes[getSettings().backend.cardFileType.getValue()]; },
                    .isModified = [] { return getSettings().backend.cardFileType.getValue() != prelaunch_state().initialCardFileType; },
                }),
                rightPane, [](Pane &pane) {
                    for (int i = 0; i < kCardFileTypes.size(); i++) {
                        pane.add_button({
                                            .text = kCardFileTypes[i],
                                            .isSelected = [i] { return getSettings().backend.cardFileType.getValue() == i; },
                                        })
                            .on_pressed([i] {
                                // mDoAud_seStartMenu(kSoundItemChange); // TODO PC
                                getSettings().backend.cardFileType.setValue(i);
                                config::Save();
                            });
                    }
                });
        });
    }

    add_tab("Video", [this](Rml::Element *content) {
        auto &leftPane = add_child<Pane>(content, Pane::Type::Controlled);
        auto &rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);

        leftPane.add_section("Display");

#ifndef __SWITCH__
        leftPane.register_control(leftPane.add_button("Toggle Fullscreen").on_pressed([] {
            // mDoAud_seStartMenu(kSoundItemChange); // TODO PC
            getSettings().video.enableFullscreen.setValue(!getSettings().video.enableFullscreen);
            VISetWindowFullscreen(getSettings().video.enableFullscreen);
            config::Save();
        }),
            rightPane, [](Pane &pane) { pane.clear(); });
        leftPane.register_control(leftPane.add_button("Restore Default Window Size").on_pressed([] {
            // mDoAud_seStartMenu(kSoundItemChange); // TODO PC
            getSettings().video.enableFullscreen.setValue(false);
            VISetWindowFullscreen(false);
            VISetWindowSize(HU_FB_WIDTH * 2, HU_FB_HEIGHT * 2);
            VICenterWindow();
        }),
            rightPane, [](Pane &pane) { pane.clear(); });
#endif
#ifndef __SWITCH__
        config_bool_select(leftPane, rightPane, getSettings().video.enableVsync,
            {
                .key = "Enable VSync",
                .helpText = "Synchronizes the frame rate to your monitor's refresh rate.",
                .onChange = [](bool value) { aurora_enable_vsync(value); },
            });
#endif
#ifdef __SWITCH__
        config_bool_select(leftPane, rightPane, getSettings().video.widescreen,
            {
                .key = "Widescreen",
                .helpText = "Shows a wider view on 16:9 screens, with the HUD moved toward the edges. Turn it off "
                            "for the original 4:3 picture with side bars.",
                .onChange = [](bool) { applyAspect(); },
            });
        {
            // In menu order: Auto first. The values are HU_WIDE_BACKDROP_*.
            static const char *const kBackdropNames[] = {"Original 4:3", "Stretch", "Zoom", "Auto"};
            static const int kBackdropOrder[] = {HU_WIDE_BACKDROP_AUTO, HU_WIDE_BACKDROP_ORIGINAL,
                                                 HU_WIDE_BACKDROP_STRETCH, HU_WIDE_BACKDROP_ZOOM};
            leftPane.register_control(leftPane.add_select_button({
                                          .key = "Menus and Movies",
                                          .getValue =
                                              [] {
                                                  const int value = getSettings().video.wideBackdrops.getValue();
                                                  return Rml::String(kBackdropNames[value >= 0 && value <= 3 ? value : HU_WIDE_BACKDROP_AUTO]);
                                              },
                                          .isDisabled = [] { return !getSettings().video.widescreen.getValue(); },
                                      }),
                rightPane, [](Pane &pane) {
                    pane.clear();
                    pane.add_text("How the game's full-screen 4:3 pictures, the menu backgrounds and the movies, show in "
                                  "widescreen. Auto: the movies and the menus they lead into (title screen, mode and "
                                  "file select, credits) keep their shape with side bars, so the two line up; every "
                                  "other menu fills the screen. Original 4:3: all with side bars. Stretch: the whole "
                                  "screen, a little wide. Zoom: the whole screen in their own shape, with the top and "
                                  "bottom cut off.");
                    for (const int value : kBackdropOrder) {
                        pane.add_button({
                                            .text = kBackdropNames[value],
                                            .isSelected = [value] { return getSettings().video.wideBackdrops.getValue() == value; },
                                        })
                            .on_pressed([value] {
                                getSettings().video.wideBackdrops.setValue(value);
                                applyAspect();
                                config::Save();
                            });
                    }
                });
        }
        {
            static const char *const kHdNames[] = {"Off", "Docked Only", "Always"};
            leftPane.register_control(leftPane.add_select_button({
                                          .key = "HD Textures",
                                          .getValue =
                                              [] {
                                                  const int value = getSettings().video.hdTextures.getValue();
                                                  return Rml::String(kHdNames[value >= 0 && value <= 2 ? value : 1]);
                                              },
                                      }),
                rightPane, [](Pane &pane) {
                    pane.clear();
                    pane.add_text("Uses the HD texture packs in the textures folder beside the game. They cost the "
                                  "console's GPU more, which in handheld mode can drop some menus below 60 fps. Docked "
                                  "Only: HD on the TV, the game's own textures in handheld mode.");
                    for (int value = 0; value <= 2; value++) {
                        pane.add_button({
                                            .text = kHdNames[value],
                                            .isSelected = [value] { return getSettings().video.hdTextures.getValue() == value; },
                                        })
                            .on_pressed([value] {
                                getSettings().video.hdTextures.setValue(value);
                                applyTexturePacks();
                                config::Save();
                            });
                    }
                });
        }
#else
        config_bool_select(leftPane, rightPane, getSettings().video.widescreen,
            {
                .key = "Widescreen",
                .helpText = "Shows a wider 16:9 view instead of stretching the 4:3 picture.",
                .onChange = [](bool) { applyAspect(); },
            });
        config_bool_select(leftPane, rightPane, getSettings().video.lockAspectRatio,
            {
                .key = "Lock 4:3 Aspect Ratio",
                .helpText = "Lock the game's aspect ratio to the original.",
                .isDisabled = [] { return getSettings().video.widescreen.getValue(); },
                .onChange = [](bool) { applyAspect(); },
            });
#endif
#ifndef __SWITCH__
        config_bool_select(leftPane, rightPane, getSettings().game.pauseOnFocusLost,
            {
                .key = "Pause on Focus Lost",
                .isDisabled = [] { return IsMobile; },
            });
#endif
        leftPane.register_control(leftPane.add_select_button({
                                      .key = "Show FPS Counter",
                                      .getValue =
                                          [] {
                                              if (!getSettings().video.enableFpsOverlay.getValue()) {
                                                  return Rml::String { "Off" };
                                              }
                                              const int idx = getSettings().video.fpsOverlayCorner.getValue();
                                              return Rml::String { kFpsOverlayCornerNames[idx] };
                                          },
                                      .isModified =
                                          [] {
                                              const auto &enable = getSettings().video.enableFpsOverlay;
                                              const auto &corner = getSettings().video.fpsOverlayCorner;
                                              return enable.getValue() != enable.getDefaultValue()
                                                  || (enable.getValue() && corner.getValue() != corner.getDefaultValue());
                                          },
                                  }),
            rightPane, [](Pane &pane) {
                pane.add_button({
                                    .text = "Off",
                                    .isSelected = [] { return !getSettings().video.enableFpsOverlay.getValue(); },
                                })
                    .on_pressed([] {
                        // mDoAud_seStartMenu(kSoundItemChange); // TODO PC
                        getSettings().video.enableFpsOverlay.setValue(false);
                        config::Save();
                    });
                for (int i = 0; i < static_cast<int>(kFpsOverlayCornerNames.size()); ++i) {
                    pane
                        .add_button({
                            .text = kFpsOverlayCornerNames[i],
                            .isSelected
                            = [i] { return getSettings().video.enableFpsOverlay.getValue() && getSettings().video.fpsOverlayCorner.getValue() == i; },
                        })
                        .on_pressed([i] {
                            // mDoAud_seStartMenu(kSoundItemChange); // TODO PC
                            getSettings().video.enableFpsOverlay.setValue(true);
                            getSettings().video.fpsOverlayCorner.setValue(i);
                            config::Save();
                        });
                }
                pane.add_rml("<br/>Display the current framerate in a corner of the screen while playing.");
            });

        leftPane.add_section("Resolution");
        graphics_tuner_control(*this, leftPane, rightPane, getSettings().game.internalResolutionScale,
            GraphicsTunerProps {
                .option = GraphicsOption::InternalResolution,
#ifdef __SWITCH__
                .title = "Internal Resolution (Handheld)",
                .helpText = kInternalResolutionHelpText + "<br/><br/>Used in handheld mode. Docked mode has its own setting.",
                .valueMin = 0,
                .valueMax = 2,
#else
                .title = "Internal Resolution",
                .helpText = kInternalResolutionHelpText,
                .valueMin = 0,
                .valueMax = 12,
#endif
                .defaultValue = 0,
            },
            mPrelaunch);
#ifdef __SWITCH__
        graphics_tuner_control(*this, leftPane, rightPane, getSettings().game.internalResolutionScaleDocked,
            GraphicsTunerProps {
                .option = GraphicsOption::InternalResolutionDocked,
                .title = "Internal Resolution (Docked)",
                .helpText = kInternalResolutionHelpText + "<br/><br/>Used when the console is docked. It changes on its own when you dock or undock.",
                .valueMin = 0,
                .valueMax = 3,
                .defaultValue = 0,
            },
            mPrelaunch);
        config_bool_select(leftPane, rightPane, getSettings().game.handheldGpuBoost,
            {
                .key = "Faster GPU in Handheld",
                .helpText = "In handheld mode, run the GPU at 460.8 MHz, the fastest of the console's own handheld "
                            "speeds (not an overclock). Smoother at higher resolutions, at some cost in battery.",
                .onChange = [](bool on) { mp4_switch_set_handheld_gpu_boost(on); },
            });
        config_bool_select(leftPane, rightPane, getSettings().game.videoCapture,
            {
                .key = "Video Capture",
                .helpText = "Lets the Capture button record video (hold it). It keeps 96 MiB of memory; turning it "
                            "off frees that memory. Takes effect the next time the game starts.",
            });
#endif
        graphics_tuner_control(*this, leftPane, rightPane, getSettings().game.shadowResolutionMultiplier,
            GraphicsTunerProps {
                .option = GraphicsOption::ShadowResolution,
                .title = "Shadow Resolution",
                .helpText = kShadowResolutionHelpText,
                .valueMin = 0,
                .valueMax = 8,
                .defaultValue = 0,
            },
            mPrelaunch);

        // leftPane.add_section("Post-Processing");

        // leftPane.add_section("Rendering");
    });

    add_tab("Input", [this](Rml::Element *content) {
        auto &leftPane = add_child<Pane>(content, Pane::Type::Controlled);
        auto &rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);

        auto addOption = [&](const Rml::String &key, ConfigVar<bool> &value, const Rml::String &helpText, std::function<bool()> isDisabled = {}) {
            config_bool_select(leftPane, rightPane, value,
                {
                    .key = key,
                    .helpText = helpText,
                    .isDisabled = std::move(isDisabled),
                });
        };

        leftPane.add_section("Controller");
#ifdef __SWITCH__
        leftPane.register_control(
            leftPane.add_button("Connect Controllers").on_pressed([] { mp4_switch_show_controllers(); }),
            rightPane, [](Pane &pane) {
                pane.clear();
                pane.add_text("Open the Switch's controller screen to pair controllers or change their order.");
            });
        leftPane.register_control(leftPane.add_select_button({
                                      .key = "Rumble Strength",
                                      .getValue =
                                          [] {
                                              const int value = getSettings().game.rumbleStrength.getValue();
                                              return Rml::String(value == 0 ? "Off" : fmt::format("{}%", value));
                                          },
                                  }),
            rightPane, [](Pane &pane) {
                pane.clear();
                pane.add_text("How strongly controllers rumble. A GameCube controller's motor is either on or off, so for it only Off makes a difference.");
                for (int value = 100; value >= 0; value -= 10) {
                    pane.add_button({
                                        .text = value == 0 ? Rml::String("Off") : Rml::String(fmt::format("{}%", value)),
                                        .isSelected = [value] { return getSettings().game.rumbleStrength.getValue() == value; },
                                    })
                        .on_pressed([value] {
                            getSettings().game.rumbleStrength.setValue(value);
                            S3_SwitchSetRumbleStrength(value);
                            config::Save();
                        });
                }
            });
#endif
        leftPane.register_control(
            leftPane.add_button("Configure Controller").on_pressed([this] { push(std::make_unique<ControllerConfigWindow>()); }), rightPane,
            [](Pane &pane) {
                pane.clear();
                pane.add_text("Open controller binding configuration.");
            });
#ifndef __SWITCH__
        config_bool_select(leftPane, rightPane, getSettings().game.allowBackgroundInput,
            {
                .key = "Allow Background Input",
                .helpText = "Allow controller input even when the game window is not focused.",
                .onChange = [](bool value) { aurora_set_background_input(value); },
            });
#endif

#ifndef __SWITCH__
        leftPane.add_section("Tools");
        addOption("Turbo Key", getSettings().game.enableTurboKeybind, "Hold Tab to unlock the FPS, speeding up the game.",
            [] { return getSettings().game.speedrunMode; });
#endif
    });

    add_tab("Audio", [this](Rml::Element *content) {
        auto &leftPane = add_child<Pane>(content, Pane::Type::Controlled);
        auto &rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);

        leftPane.add_section("Volume");
        // A list to pick from: there is no keyboard to type a number with on a console.
        leftPane.register_control(leftPane.add_select_button({
                                      .key = "Master Volume",
                                      .getValue =
                                          [] {
                                              return Rml::String(
                                                  fmt::format("{}%", getSettings().audio.masterVolume.getValue()));
                                          },
                                  }),
            rightPane, [](Pane &pane) {
                pane.clear();
                pane.add_text("Adjusts the volume of all music and sound effects.");
                for (int value = 100; value >= 0; value -= 10) {
                    pane.add_button({
                                        .text = fmt::format("{}%", value),
                                        .isSelected = [value] { return getSettings().audio.masterVolume.getValue() == value; },
                                    })
                        .on_pressed([value] {
                            getSettings().audio.masterVolume.setValue(value);
                            partyboard_audio_set_master_volume(value);
                            config::Save();
                        });
                }
            });
    });

    // add_tab("Audio", [this](Rml::Element *content) {
    //     auto &leftPane = add_child<Pane>(content, Pane::Type::Controlled);
    //     auto &rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);
    //
    //     // TODO: Individual sliders for Main Music, Sub Music, Sound Effects, and Fanfare.
    //     // leftPane.add_section("Volume");
    //     // leftPane.register_control(
    //     //     leftPane.add_child<NumberButton>(NumberButton::Props {
    //     //         .key = "Master Volume",
    //     //         .getValue = [] { return getSettings().audio.masterVolume.getValue(); },
    //     //         .setValue =
    //     //             [](int value) {
    //     //                 getSettings().audio.masterVolume.setValue(value);
    //     //                 config::Save();
    //     //                 // audio::SetMasterVolume(value / 100.f); // TODO PC
    //     //             },
    //     //         .isModified = [] { return getSettings().audio.masterVolume.getValue() != getSettings().audio.masterVolume.getDefaultValue(); },
    //     //         .max = 100,
    //     //         .suffix = "%",
    //     //     }),
    //     //     rightPane, [](Pane &pane) {
    //     //         pane.clear();
    //     //         pane.add_text("Adjusts the volume of all sounds in the game.");
    //     //     });
    //
    //     leftPane.add_section("Effects");
    //     // config_bool_select(leftPane, rightPane, getSettings().audio.enableReverb,
    //     //     {
    //     //         .key = "Enable Reverb",
    //     //         .helpText = "Enables the reverb effect in game audio.",
    //     //         .onChange = [](bool value) {
    //     //             // audio::SetEnableReverb(value); // TODO PC
    //     //         },
    //     //     });
    //     // config_bool_select(leftPane, rightPane, getSettings().audio.enableHrtf,
    //     //     {
    //     //         .key = "Enable Spatial Sound",
    //     //         .helpText = "Emulate surround sound via HRTF. Recommended only for use with headphones!",
    //     //         .onChange = [](bool value) {
    //     //             // audio::EnableHrtf = value; // TODO PC
    //     //         },
    //     //     });
    //     // config_bool_select(leftPane, rightPane, getSettings().audio.menuSounds,
    //     //     {
    //     //         .key = "Party Board Menu Sounds",
    //     //         .helpText = "Play sound effects when navigating the Party Board menu.",
    //     //     });
    //
    //     leftPane.add_section("Tweaks");
    // });

    add_tab("Gameplay", [this](Rml::Element *content) {
        auto &leftPane = add_child<Pane>(content, Pane::Type::Controlled);
        auto &rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);

        auto addOption = [&](const Rml::String &key, ConfigVar<bool> &value, const Rml::String &helpText) {
            config_bool_select(leftPane, rightPane, value,
                {
                    .key = key,
                    .helpText = helpText,
                });
        };
        auto addSpeedrunDisabledOption = [&](const Rml::String &key, ConfigVar<bool> &value, const Rml::String &helpText) {
            config_bool_select(leftPane, rightPane, value,
                {
                    .key = key,
                    .helpText = helpText,
                    .isDisabled = [] { return getSettings().game.speedrunMode; },
                });
        };

        // leftPane.add_section("General");
        // leftPane.add_section("Difficulty");
        // leftPane.add_section("Quality of Life");
        leftPane.add_section("Speedrunning");
        config_bool_select(leftPane, rightPane, getSettings().game.speedrunMode,
            {
                .key = "Speedrun Mode",
                .helpText = "Enables speedrunning options while restricting certain gameplay modifiers.",
                .onChange = [](bool) { reset_for_speedrun_mode(); },
            });
    });

    add_tab("Cheats", [this](Rml::Element *content) {
        auto &leftPane = add_child<Pane>(content, Pane::Type::Controlled);
        auto &rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);

        auto addCheat = [&](const Rml::String &key, ConfigVar<bool> &value, const Rml::String &helpText) {
            config_bool_select(leftPane, rightPane, value,
                {
                    .key = key,
                    .helpText = helpText,
                    .isDisabled = [] { return getSettings().game.speedrunMode; },
                });
        };

        leftPane.add_section("Minigames");
        addCheat("Unlock All Minigames", getSettings().game.unlockAllMinigames,
            "Treat every minigame as unlocked when the game checks minigame availability.");

        leftPane.add_section("Boards");
        addCheat("Unlock Bowser's Gnarly Party", getSettings().game.unlockBowsersGnarlyParty,
            "Treat Bowser's Gnarly Party as unlocked when the game checks board availability.");

        // leftPane.add_section("Resources");
        // addCheat("Infinite Hearts", getSettings().game.infiniteHearts, "Keeps your health full.");

        // leftPane.add_section("Abilities");
    });

#ifdef __SWITCH__
    // Party Board's own achievements (src/port/mp4_achievements.c), modelled on the RetroAchievements
    // set, in the game's language; signing in to RetroAchievements (nx_cheevos.c) is optional.
    add_tab("Achievements", [this](Rml::Element *content) {
        auto &leftPane = add_child<Pane>(content, Pane::Type::Controlled);
        auto &rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);
        const int lang = pb_ach_language();

        int unlocked = 0, points = 0, pointsTotal = 0;
        for (int i = 0; i < pbAchCount; i++) {
            pointsTotal += pbAchDefs[i].points;
            if (pb_ach_unlocked(i)) {
                unlocked++;
                points += pbAchDefs[i].points;
            }
        }
        char summary[160];
        snprintf(summary, sizeof summary, pb_ach_text(PB_ACH_TXT_SUMMARY, lang), unlocked, pbAchCount, points, pointsTotal);
        leftPane.add_section(summary);
        config_bool_select(leftPane, rightPane, getSettings().game.achievementNotices,
            {
                .key = "Notices",
                .helpText = "Show a notice, in the console's style, when you unlock an achievement.",
                .onChange = [](bool value) { mp4_switch_cheevos_set_notices(value); },
            });


        // One button per category on the left; its achievements are listed on the right. A flat list of
        // all 57 made every move in the menu re-lay out ~65 rows and dropped the game to 35-40 fps.
        leftPane.add_section("Achievements");
        for (int cat = 0; cat < PB_ACH_CAT_COUNT; cat++) {
            leftPane.register_control(leftPane.add_select_button({
                                          .key = Rml::String(pb_ach_category_name(cat, lang)),
                                          .getValue =
                                              [cat] {
                                                  int got = 0, total = 0;
                                                  for (int i = 0; i < pbAchCount; i++) {
                                                      if (pbAchDefs[i].category == cat) {
                                                          total++;
                                                          got += pb_ach_unlocked(i) ? 1 : 0;
                                                      }
                                                  }
                                                  return fmt::format("{}/{}", got, total);
                                              },
                                      }),
                rightPane, [cat, lang](Pane &pane) {
                    const auto start = std::chrono::steady_clock::now();
                    pane.clear();
                    for (int i = 0; i < pbAchCount; i++) {
                        if (pbAchDefs[i].category != cat) {
                            continue;
                        }
                        const bool done = pb_ach_unlocked(i);
                        Rml::String status;
                        if (done) {
                            status = pb_ach_text(PB_ACH_TXT_EARNED, lang);
                            if (pb_ach_unlock_time(i) > 0) {
                                const time_t when = static_cast<time_t>(pb_ach_unlock_time(i));
                                char date[32];
                                strftime(date, sizeof date, "%Y-%m-%d", localtime(&when));
                                status += fmt::format("<br/>{}", date);
                            }
                        }
                        else {
                            status = fmt::format("{} {}", pbAchDefs[i].points, escape(pb_ach_text(PB_ACH_TXT_POINTS, lang)));
                            int progress = 0, goal = 0;
                            pb_ach_state_met(i, &progress, &goal);
                            if (goal > 0) {
                                status += fmt::format("<br/>{}/{}", progress, goal);
                            }
                        }
                        const char *badge = pb_ach_badge_file(i, done ? 0 : 1);
                        const Rml::String icon = badge != nullptr ? fmt::format("<img src=\"/{}\"/>", badge) : Rml::String("<achnobadge/>");
                        auto &row = pane.add_button(Rml::String());
                        row.root()->SetClass("ach-row", true);
                        row.root()->SetClass("ach-locked", !done);
                        row.root()->SetInnerRML(fmt::format("{}<achinfo><achtitle>{}</achtitle><achdesc>{}</achdesc></achinfo><achstat>{}</achstat>", icon,
                            escape(pbAchDefs[i].title[lang]), escape(pbAchDefs[i].desc[lang]), status));
                    }
                    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
                    printf("[ach] menu page %d built in %.1f ms\n", cat, ms);
                });
        }

        leftPane.add_section("RetroAchievements");
        leftPane.register_control(leftPane.add_select_button({
                                      .key = "Account",
                                      .getValue =
                                          [] {
                                              const char *user = mp4_switch_cheevos_user(nullptr);
                                              if (user != nullptr) {
                                                  return Rml::String(user);
                                              }
                                              return Rml::String(mp4_switch_cheevos_state() == MP4_CHEEVOS_SIGNING_IN ? "Signing in..." : "Sign In");
                                          },
                                  }),
            rightPane, [](Pane &pane) {
                pane.clear();
                unsigned points = 0;
                const char *user = mp4_switch_cheevos_user(&points);
                if (user == nullptr) {
                    pane.add_text("The achievements work without an account. Sign in with your retroachievements.org account to also earn them "
                                  "there (Casual mode, as for every native port; the set supports the USA Rev 1 disc). "
                                  "Only your sign-in token is kept on the SD card, never your password.");
                    pane.add_button("Sign In").on_pressed([] {
                        char user[64], password[128];
                        if (!mp4_switch_keyboard("RetroAchievements", Rml::String(tr("Username")).c_str(), 0, user, sizeof user)) {
                            return;
                        }
                        if (!mp4_switch_keyboard("RetroAchievements", Rml::String(tr("Password")).c_str(), 1, password, sizeof password)) {
                            return;
                        }
                        mp4_switch_cheevos_login(user, password);
                        memset(password, 0, sizeof password);
                    });
                }
                else {
                    pane.add_text(fmt::format(fmt::runtime(tr("Signed in as {} ({} Casual points).")), user, points));
                    pane.add_button("Sign Out").on_pressed([] { mp4_switch_cheevos_logout(); });
                }
                const char *message = mp4_switch_cheevos_message();
                if (message != nullptr && message[0] != '\0') {
                    pane.add_text(message);
                }
            });
    });
#endif

    add_tab("Interface", [this](Rml::Element *content) {
        auto &leftPane = add_child<Pane>(content, Pane::Type::Controlled);
        auto &rightPane = add_child<Pane>(content, Pane::Type::Uncontrolled);

        leftPane.add_section("Party Board");
#ifdef __SWITCH__
        config_bool_select(leftPane, rightPane, getSettings().game.switchButtonPrompts,
            {
                .key = "Switch Button Prompts",
                .helpText = "Show Switch buttons in the game's prompts instead of the GameCube ones. "
                            "A GameCube controller gets GameCube buttons: on a board, for the player whose turn it is; "
                            "elsewhere, for player 1.",
            });
#endif
#if PARTY_BOARD_CAN_OPEN_DATA_FOLDER
        leftPane.register_control(leftPane.add_button("Open Data Folder").on_pressed([] {
            // mDoAud_seStartMenu(kSoundClick); // TODO PC
            partyboard::OpenDataFolder();
        }),
            rightPane, [](Pane &pane) {
                pane.add_text("Open the folder where Party Board stores settings, saves, logs, texture "
                              "replacements, and other app data.");
            });
#endif
#ifndef __SWITCH__
        leftPane.register_control(leftPane.add_select_button({
                                      .key = "Notifications",
                                      .getValue =
                                          [] {
                                              const bool ach = getSettings().game.enableAchievementToasts.getValue();
                                              const bool ctl = getSettings().game.enableControllerToasts.getValue();
                                              if (!ach && !ctl) {
                                                  return Rml::String { "Off" };
                                              }
                                              if (ach && ctl) {
                                                  return Rml::String { "All" };
                                              }
                                              return Rml::String { "Some" };
                                          },
                                      .isModified =
                                          [] {
                                              const auto &ach = getSettings().game.enableAchievementToasts;
                                              const auto &ctl = getSettings().game.enableControllerToasts;
                                              return ach.getValue() != ach.getDefaultValue() || ctl.getValue() != ctl.getDefaultValue();
                                          },
                                  }),
            rightPane, [](Pane &pane) {
                pane.clear();
                pane.add_button("Select All").on_pressed([] {
                    // mDoAud_seStartMenu(kSoundItemChange); // TODO PC
                    getSettings().game.enableAchievementToasts.setValue(true);
                    getSettings().game.enableControllerToasts.setValue(true);
                    config::Save();
                });
                pane.add_button("Select None").on_pressed([] {
                    // mDoAud_seStartMenu(kSoundItemChange); // TODO PC
                    getSettings().game.enableAchievementToasts.setValue(false);
                    getSettings().game.enableControllerToasts.setValue(false);
                    config::Save();
                });

                pane.add_section("Types");
                pane.add_button({
                                    .text = "Achievements",
                                    .isSelected = [] { return getSettings().game.enableAchievementToasts.getValue(); },
                                })
                    .on_pressed([] {
                        // mDoAud_seStartMenu(kSoundItemChange); // TODO PC
                        auto &v = getSettings().game.enableAchievementToasts;
                        v.setValue(!v.getValue());
                        config::Save();
                    });
                pane.add_button({
                                    .text = "Controller",
                                    .isSelected = [] { return getSettings().game.enableControllerToasts.getValue(); },
                                })
                    .on_pressed([] {
                        // mDoAud_seStartMenu(kSoundItemChange); // TODO PC
                        auto &v = getSettings().game.enableControllerToasts;
                        v.setValue(!v.getValue());
                        config::Save();
                    });
                pane.add_rml("<br/>Choose which notifications can be displayed.");
            });
#endif
        config_bool_select(leftPane, rightPane, getSettings().backend.skipPreLaunchUI,
            {
                .key = "Skip Party Board Main Menu",
#ifdef __SWITCH__
                .helpText = "When starting Party Board, skip the main menu and boot straight into the "
                            "game. Turn it off to change the language, graphics backend or save file type.",
#else
                .helpText = "When starting Party Board, skip the main menu and boot straight into the "
                            "game if a disc image is available.",
#endif
            });
        config_bool_select(leftPane, rightPane, getSettings().backend.skipBootSequence,
            {
                .key = "Skip Game Boot Sequence",
                .helpText = "Start directly at mode select after running the startup initialization normally "
                            "performed by the logos, title, and file select screens.",
            });
#ifdef __SWITCH__
        config_bool_select(leftPane, rightPane, getSettings().backend.checkForUpdates,
            {
                .key = "Check for Updates",
                .helpText = "At startup, ask GitHub whether a newer version of Party Board for Switch is out, and "
                            "show a notice if there is one. Takes effect the next time the game starts.",
            });
#endif
        // config_bool_select(leftPane, rightPane, getSettings().backend.showPipelineCompilation,
        //     {
        //         .key = "Show Pipeline Compilation",
        //         .helpText = "Show an overlay when shaders are being compiled for your hardware.",
        //     });
#ifndef __SWITCH__
        config_bool_select(leftPane, rightPane, getSettings().game.pauseOnFocusLost,
            {
                .key = "Pause On Focus Lost",
                .helpText = "Pause the game when window focus is lost.",
                .onChange = [](bool value) { aurora_set_pause_on_focus_lost(value); },
            });
#endif
        // config_bool_select(leftPane, rightPane, getSettings().backend.enableAdvancedSettings,
        //     {
        //         .key = "Enable Advanced Settings",
        //         .icon = "warning",
        //         .helpText = "Show advanced settings and debugging tools with "
        //                     "Shift+F1.<br/><br/><icon class=\"warning\"/> WARNING: Debugging tools "
        //                     "can easily break your game. Do not use on a regular save!",
        //         .onChange =
        //             [](bool) {
        //                 for (auto &doc : get_document_stack()) {
        //                     if (dynamic_cast<MenuBar *>(doc.get())) {
        //                         doc = std::make_unique<MenuBar>();
        //                         break;
        //                     }
        //                 }
        //             },
        //     });

        // leftPane.add_section("Game");
        // config_bool_select(leftPane, rightPane, getSettings().game.recordingMode,
        //     {
        //         .key = "Recording Mode",
        //         .helpText = "Disables the game HUD and all background music.<br/><br/>Useful for "
        //                     "recording footage.",
        //     });
    });
}

void SettingsWindow::update()
{
    if (mPrelaunch && top_document() == this) {
        try_push_verification_modal(*this);
    }

    Window::update();
}

} // namespace partyboard::ui
