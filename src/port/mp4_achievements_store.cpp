// Party Board's own achievements, port side: what is unlocked (saved next to the settings), the
// notice when one is earned, and the badge pictures.
#include "port/mp4_achievements.h"

#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <string>
#include <vector>

#include "nlohmann/json.hpp"
#include "nx_platform.h"
#include "port/io.hpp"
#include "port/main.h"
#include "port/settings.h"

extern "C" {
#include "game/gamework_data.h"
}

namespace {

using json = nlohmann::json;

constexpr const char *kFileName = "partyboard-achievements.json";

struct State {
    bool unlocked = false;
    long long time = 0;
};

std::vector<State> s_state;
bool s_loaded = false;
bool s_badgesQueued = false;
OSTime s_saveSeen = -1; // create_time of the save last checked
unsigned s_frames = 0;

std::filesystem::path file_path() {
    return PartyBoard_ConfigPath / kFileName;
}

void load() {
    s_loaded = true;
    s_state.assign(pbAchCount, State{});
    std::error_code ec;
    if (!std::filesystem::exists(file_path(), ec)) {
        return;
    }
    try {
        const auto data = partyboard::io::FileStream::ReadAllBytes(file_path());
        const auto j = json::parse(data);
        if (!j.is_object() || !j.contains("unlocked") || !j["unlocked"].is_object()) {
            return;
        }
        const auto &u = j["unlocked"];
        for (int i = 0; i < pbAchCount; i++) {
            const auto it = u.find(pbAchDefs[i].key);
            if (it != u.end() && it->is_number_integer()) {
                s_state[i].unlocked = true;
                s_state[i].time = it->get<long long>();
            }
        }
    } catch (const std::exception &e) {
        printf("[ach] could not read %s: %s\n", kFileName, e.what());
    }
}

void save() {
    json u = json::object();
    for (int i = 0; i < pbAchCount; i++) {
        if (s_state[i].unlocked) {
            u[pbAchDefs[i].key] = s_state[i].time;
        }
    }
    json j = {{"version", 1}, {"unlocked", std::move(u)}};
    try {
        partyboard::io::FileStream::WriteAllText(file_path(), j.dump(2));
    } catch (const std::exception &e) {
        printf("[ach] could not save %s: %s\n", kFileName, e.what());
    }
}

int unlocked_count() {
    int n = 0;
    for (const auto &s : s_state) {
        n += s.unlocked ? 1 : 0;
    }
    return n;
}

void unlock(int i, bool notify) {
    s_state[i].unlocked = true;
    s_state[i].time = static_cast<long long>(std::time(nullptr));
    const int lang = pb_ach_language();
    printf("[ach] unlocked %s%s\n", pbAchDefs[i].key, notify ? "" : " (found in the save)");
    if (!notify || !partyboard::getSettings().game.achievementNotices.getValue()) {
        return;
    }
    char line[256];
    snprintf(line, sizeof line, pb_ach_text(PB_ACH_TXT_NOTICE, lang), pbAchDefs[i].title[lang]);
    const size_t n = strlen(line);
    if (n > 0 && strchr(".!?)", line[n - 1]) == nullptr) {
        snprintf(line + n, sizeof line - n, "."); // a closing full stop, as the system's notices
    }
    ui_push_switch_notice(pb_ach_badge_file(i, 0), "", line);
    if (unlocked_count() == pbAchCount) {
        ui_push_switch_notice(nullptr, "", pb_ach_text(PB_ACH_TXT_ALL_UNLOCKED, lang));
    }
}

} // namespace

extern "C" {

int pb_ach_language(void) {
    const int lang = static_cast<int>(partyboard::effectiveLanguage());
    return lang >= 0 && lang < PB_ACH_LANG_COUNT ? lang : PB_ACH_LANG_EN;
}

int pb_ach_unlocked(int index) {
    if (!s_loaded) {
        load();
    }
    return index >= 0 && index < pbAchCount && s_state[index].unlocked;
}

long long pb_ach_unlock_time(int index) {
    return pb_ach_unlocked(index) ? s_state[index].time : 0;
}

const char *pb_ach_badge_file(int index, int locked) {
    static char path[640];
    if (index < 0 || index >= pbAchCount) {
        return nullptr;
    }
    // Remember badges already found on the SD so the menu does not probe the card for each row.
    static unsigned char found[256][2];
    locked = locked ? 1 : 0;
    mp4_switch_cheevos_badge_path(pbAchDefs[index].badge, locked, path, sizeof path);
    if (index < 256 && found[index][locked]) {
        return path;
    }
    FILE *f = fopen(path, "rb");
    if (f == nullptr) {
        return nullptr;
    }
    fclose(f);
    if (index < 256) {
        found[index][locked] = 1;
    }
    return path;
}

void pb_ach_tick(void) {
    if (!s_loaded) {
        load();
    }
    if (!PartyBoard_IsGameLaunched) {
        return;
    }
    if (!s_badgesQueued) {
        s_badgesQueued = true;
        for (int i = 0; i < pbAchCount; i++) {
            mp4_switch_cheevos_fetch_badge(pbAchDefs[i].badge); // skipped when already on the SD card
        }
    }

    bool changed = false;
    for (int i = 0; i < pbAchCount; i++) {
        if (pb_ach_take_pending(i) && !s_state[i].unlocked) {
            unlock(i, true);
            changed = true;
        }
    }

    // The save, twice a second. Right after a save file is loaded (a new create_time), what it
    // already holds is unlocked without notices: that was earned before.
    if (++s_frames % 30 == 0) {
        const bool newSave = GWGameStat.create_time != s_saveSeen;
        int found = 0;
        for (int i = 0; i < pbAchCount; i++) {
            if (!s_state[i].unlocked && pb_ach_state_met(i, nullptr, nullptr)) {
                unlock(i, !newSave);
                changed = true;
                found++;
            }
        }
        if (newSave && GWGameStat.mg_record[6] != 0) {
            s_saveSeen = GWGameStat.create_time;
            if (found > 0) {
                printf("[ach] %d achievements found in the save\n", found);
            }
        }
    }
    if (changed) {
        save();
    }
}

} // extern "C"
