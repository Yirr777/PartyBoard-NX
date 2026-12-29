// Party Board's own achievements, modelled on the RetroAchievements Mario Party 4 set: they are
// checked against the game's state, saved on the SD card and need no account or network (only the
// badge pictures are fetched once from RetroAchievements' image server).
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

enum
{
    PB_ACH_LANG_EN,
    PB_ACH_LANG_DE,
    PB_ACH_LANG_FR,
    PB_ACH_LANG_ES,
    PB_ACH_LANG_IT,
    PB_ACH_LANG_COUNT
};

enum
{
    PB_ACH_CAT_STORY,
    PB_ACH_CAT_PARTY,
    PB_ACH_CAT_MINIGAME,
    PB_ACH_CAT_COLLECTION,
    PB_ACH_CAT_COUNT
};

typedef struct PbAchDef
{
    const char *key;
    unsigned raId;
    const char *badge; // RetroAchievements badge name
    unsigned char points;
    unsigned char category;
    const char *title[PB_ACH_LANG_COUNT];
    const char *desc[PB_ACH_LANG_COUNT];
} PbAchDef;

extern const PbAchDef pbAchDefs[];
extern const int pbAchCount;

// mp4_achievements.c (game side)
int pb_ach_find(const char *key);
int pb_ach_find_ra(unsigned raId);
// Marks an achievement as earned; the next tick unlocks it and shows the notice.
void pb_ach_award(const char *key);
// From RetroAchievements: returns 1 when the achievement is one of ours (it is then unlocked
// locally and shown once), 0 when not.
int pb_ach_award_ra(unsigned raId);
int pb_ach_take_pending(int index);
// Achievements found in the save (presents, records, mini-games): 1 when met.
// progress/goal, when not NULL, get a count for the list (goal 0 when there is none).
int pb_ach_state_met(int index, int *progress, int *goal);
const char *pb_ach_category_name(int category, int lang);
// Fixed interface text, by id.
enum
{
    PB_ACH_TXT_UNLOCKED,     // notice title
    PB_ACH_TXT_ALL_UNLOCKED, // notice title, every achievement
    PB_ACH_TXT_ALL_LINE,
    PB_ACH_TXT_LOCKED,
    PB_ACH_TXT_EARNED,
    PB_ACH_TXT_POINTS,
    PB_ACH_TXT_SUMMARY, // "%d of %d unlocked, %d of %d points"
    PB_ACH_TXT_NOTICE,  // the notice's sentence, "%s" = the achievement
    PB_ACH_TXT_COUNT
};
const char *pb_ach_text(int id, int lang);

// mp4_achievements_store.cpp (port side)
void pb_ach_tick(void);
int pb_ach_language(void);
int pb_ach_unlocked(int index);
long long pb_ach_unlock_time(int index); // Unix time, 0 when unknown
// Path of the badge picture when it is on the SD card, else NULL (the static buffer is reused).
const char *pb_ach_badge_file(int index, int locked);

#ifdef __cplusplus
}
#endif
