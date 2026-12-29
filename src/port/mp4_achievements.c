// Party Board's own achievements: the RetroAchievements Mario Party 4 set (game 25450, by
// lordpsycho), checked against the game's state directly, so they work offline, without an account
// and with any disc. Titles and goals follow the set; badges are fetched from RetroAchievements'
// image server at run time (nothing of them ships with the port).
//
// Two kinds of checks: state (pb_ach_state_met: presents, records and mini-games kept in the save,
// so progress made before is found) and events (pb_ach_event_*: called from the game when a party
// or an Extra Room board ends).
#include "port/mp4_achievements.h"
#include "port/mp4_achievements_events.h"

#include <string.h>

#include "game/gamework_data.h"
#include "game/object.h"
#include "game/objsub.h"
#include "version.h"

const PbAchDef pbAchDefs[] = {
#include "mp4_achievements_defs.inc"
};

const int pbAchCount = (int)(sizeof pbAchDefs / sizeof pbAchDefs[0]);

static unsigned char s_pending[sizeof pbAchDefs / sizeof pbAchDefs[0]];

int pb_ach_find(const char *key)
{
    for (int i = 0; i < pbAchCount; i++)
    {
        if (strcmp(pbAchDefs[i].key, key) == 0)
            return i;
    }
    return -1;
}

int pb_ach_find_ra(unsigned raId)
{
    for (int i = 0; i < pbAchCount; i++)
    {
        if (pbAchDefs[i].raId == raId)
            return i;
    }
    return -1;
}

void pb_ach_award(const char *key)
{
    const int i = pb_ach_find(key);
    if (i >= 0)
        s_pending[i] = 1;
}

int pb_ach_award_ra(unsigned raId)
{
    const int i = pb_ach_find_ra(raId);
    if (i < 0)
        return 0;
    s_pending[i] = 1;
    return 1;
}

int pb_ach_take_pending(int index)
{
    if (index < 0 || index >= pbAchCount || !s_pending[index])
        return 0;
    s_pending[index] = 0;
    return 1;
}

// ---------------------------------------------------------------------------------------------
// State found in the save.

// Raw bits: GWMGAvailGet answers yes for everything when "unlock all mini-games" is on.
static int mg_have(int index)
{
    return (int)((GWGameStat.mg_avail[index >> 5] >> (index & 31)) & 1u);
}

static int mg_type_count(int type, int *have)
{
    int total = 0;
    *have = 0;
    for (int i = 0; i < 64 && mgInfoTbl[i].ovl != (u16)DLL_NONE; i++)
    {
        if (mgInfoTbl[i].type != type)
            continue;
        total++;
        *have += mg_have(i);
    }
    return total;
}

static int any_present(int slot)
{
    for (int c = 0; c < 8; c++)
    {
        if (GWGameStat.present[c * 6 + slot])
            return 1;
    }
    return 0;
}

// Times are kept in frames, lower is better; a record of 0 was never set.
static int time_at_most(int record, u32 frames)
{
    const u32 value = GWGameStat.mg_record[record];
    return value != 0 && value <= frames;
}

static int time_under(int record, u32 frames)
{
    const u32 value = GWGameStat.mg_record[record];
    return value != 0 && value < frames;
}

static int count_at_least(int record, u32 count)
{
    return GWGameStat.mg_record[record] >= count;
}

static int set_count(int *progress, int *goal, int have, int total)
{
    if (progress != NULL)
        *progress = have;
    if (goal != NULL)
        *goal = total;
    return total > 0 && have >= total;
}

int pb_ach_state_met(int index, int *progress, int *goal)
{
    if (progress != NULL)
        *progress = 0;
    if (goal != NULL)
        *goal = 0;
    if (index < 0 || index >= pbAchCount)
        return 0;
    // Nothing is read until the save holds real values: the jigsaw times are never 0 once the
    // save is set up.
    if (GWGameStat.mg_record[6] == 0)
        return 0;
    const char *key = pbAchDefs[index].key;
    const u32 rr = REFRESH_RATE;

    static const char *const boards[] = {"story_toad", "story_goomba", "story_shyguy", "story_boo", "story_koopa"};
    for (int b = 0; b < 5; b++)
    {
        if (strcmp(key, boards[b]) == 0)
            return any_present(b);
    }
    static const char *const chars[] = {"story_mario", "story_luigi", "story_peach", "story_yoshi",
        "story_wario", "story_dk", "story_daisy", "story_waluigi"};
    for (int c = 0; c < 8; c++)
    {
        if (strcmp(key, chars[c]) == 0)
            return GWGameStat.present[c * 6 + 5] != 0;
    }
    if (strcmp(key, "story_hard") == 0)
        return GWGameStat.veryHardUnlock != 0; // set only by the ending of a Hard Story Mode

    // Mini-game records, and the presents the games hand out at the same goals.
    if (strcmp(key, "mario_medley") == 0)
        return GWGameStat.present[53] || time_under(0, 60 * rr);
    if (strcmp(key, "domination") == 0)
        return GWGameStat.present[56] || count_at_least(1, 100);
    if (strcmp(key, "right_oar") == 0)
        return GWGameStat.present[52] || time_at_most(2, 45 * rr);
    if (strcmp(key, "dungeon_duos") == 0)
        return time_under(3, 90 * rr); // the PAL present asks for 105 seconds
    if (strcmp(key, "speedwagons") == 0)
        return GWGameStat.present[57] || time_at_most(5, 10 * rr);
    if (strcmp(key, "jigsaw_20_60") == 0)
        return GWGameStat.present[58] || time_at_most(6, 60 * rr);
    if (strcmp(key, "jigsaw_30_120") == 0)
        return GWGameStat.present[54] || time_at_most(7, 120 * rr);
    if (strcmp(key, "jigsaw_30_90") == 0)
        return time_under(7, 90 * rr);
    if (strcmp(key, "jigsaw_40_180") == 0)
        return GWGameStat.present[48] || time_at_most(8, 180 * rr);
    if (strcmp(key, "jigsaw_40_120") == 0)
        return time_under(8, 120 * rr);
    if (strcmp(key, "booksquirm") == 0)
        return GWGameStat.present[49] || count_at_least(9, 15);
    if (strcmp(key, "take_breather") == 0)
        return GWGameStat.present[51] != 0;
    if (strcmp(key, "beach_volley") == 0)
        return GWGameStat.present[55] || (GWGameStat.mg_avail[1] & 1u);

    // Extra Room titles: the top rank of each table.
    if (strcmp(key, "title_oil") == 0)
        return count_at_least(4, 360);
    if (strcmp(key, "title_doctor") == 0)
        return count_at_least(11, 50);
    if (strcmp(key, "title_door") == 0)
        return count_at_least(12, 9);
    if (strcmp(key, "title_splodey") == 0)
        return count_at_least(13, 540 * rr);
    if (strcmp(key, "title_stomp") == 0)
        return count_at_least(14, 55);

    // Every mini-game of a type.
    static const struct
    {
        const char *key;
        int type;
    } types[] = {{"all_4p", 0}, {"all_1v3", 1}, {"all_2v2", 2}, {"all_battle", 4}, {"all_bowser", 3},
        {"all_story", 6}, {"all_etc", 8}};
    for (int t = 0; t < (int)(sizeof types / sizeof types[0]); t++)
    {
        if (strcmp(key, types[t].key) == 0)
        {
            int have;
            const int total = mg_type_count(types[t].type, &have);
            return set_count(progress, goal, have, total);
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Events.

static struct
{
    int fresh; // started from the Party Mode menu in this session, not resumed from the save
    int mgList;
    int diff[4];
    int com[4];
} s_party;

void pb_ach_event_party_start(int fresh)
{
    s_party.fresh = fresh;
    s_party.mgList = GWMGListGet();
    for (int i = 0; i < 4; i++)
    {
        s_party.com[i] = GWPlayerCfg[i].iscom;
        s_party.diff[i] = GWPlayerCfg[i].diff;
    }
}

// The one human player against three CPUs (all of difficulty cpuDiff when it is not -1), or -1.
static int lone_human(int cpuDiff)
{
    int human = -1;
    for (int i = 0; i < 4; i++)
    {
        if (!GWPlayer[i].com)
        {
            if (human >= 0)
                return -1;
            human = i;
        }
        else if (cpuDiff >= 0 && GWPlayer[i].diff != cpuDiff)
            return -1;
    }
    return human;
}

#define MOST(field)                                                                                                    \
    (GWPlayer[(h + 1) % 4].field < GWPlayer[h].field && GWPlayer[(h + 2) % 4].field < GWPlayer[h].field                \
        && GWPlayer[(h + 3) % 4].field < GWPlayer[h].field)

void pb_ach_event_party_end(void)
{
    if (!GWPartyGet() || GWSystem.board > 5 || GWTeamGet())
        return;
    const int h = lone_human(-1);
    if (h < 0)
        return;
    if (MOST(blue_count))
        pb_ach_award("most_blue");
    if (MOST(red_count))
        pb_ach_award("most_red");
    if (MOST(question_count))
        pb_ach_award("most_happening");
    if (MOST(fortune_count))
        pb_ach_award("most_fortune");
    if (MOST(bowser_count))
        pb_ach_award("most_bowser");
    if (MOST(battle_count))
        pb_ach_award("most_battle");
    if (MOST(mushroom_count))
        pb_ach_award("most_mushroom");
    if (MOST(warp_count))
        pb_ach_award("most_warp");
    if (MOST(coins_mg))
        pb_ach_award("most_mg_coins");
    if (MOST(coins_max))
        pb_ach_award("most_coins");

    // Expert CPUs, no handicap, all mini-games, kept so from the start of a party begun this session.
    if (GWPlayer[h].rank != 0 || lone_human(3) != h || !s_party.fresh || s_party.mgList != 0 || GWMGListGet() != 0)
        return;
    for (int i = 0; i < 4; i++)
    {
        if (GWPlayer[i].handicap != 0)
            return;
        if (i != h && (!s_party.com[i] || s_party.diff[i] != 3))
            return;
    }
    static const char *const keys[] = {"expert_toad", "expert_goomba", "expert_shyguy", "expert_boo", "expert_koopa", "expert_bowser"};
    pb_ach_award(keys[GWSystem.board]);
}

void pb_ach_event_extra_board(int mode, int winners, int winner, int topCoins)
{
    if ((mode != 0 && mode != 1) || winners != 1 || topCoins <= 0 || winner < 0 || winner > 3)
        return;
    if (lone_human(2) != winner)
        return;
    pb_ach_award(mode == 0 ? "mega_board" : "mini_board");
}

// ---------------------------------------------------------------------------------------------
// Text.

const char *pb_ach_category_name(int category, int lang)
{
    static const char *const names[PB_ACH_CAT_COUNT][PB_ACH_LANG_COUNT] = {
        {"Story Mode", "Story-Modus", "Mode Histoire", "Modo Historia", "Modalità Storia"},
        {"Party Mode", "Party-Modus", "Mode Party", "Modo Fiesta", "Modalità Party"},
        {"Mini-Games", "Minispiele", "Mini-jeux", "Minijuegos", "Minigiochi"},
        {"Collection", "Sammlung", "Collection", "Colección", "Collezione"},
    };
    if (category < 0 || category >= PB_ACH_CAT_COUNT)
        return "";
    if (lang < 0 || lang >= PB_ACH_LANG_COUNT)
        lang = 0;
    return names[category][lang];
}

const char *pb_ach_text(int id, int lang)
{
    static const char *const text[PB_ACH_TXT_COUNT][PB_ACH_LANG_COUNT] = {
        {"Achievement unlocked", "Erfolg freigeschaltet", "Succès débloqué", "Logro desbloqueado", "Obiettivo sbloccato"},
        {"You unlocked every achievement in Mario Party 4!", "Du hast alle Erfolge in Mario Party 4 freigeschaltet!",
            "Tu as débloqué tous les succès de Mario Party 4 !", "¡Has conseguido todos los logros de Mario Party 4!",
            "Hai sbloccato tutti gli obiettivi di Mario Party 4!"},
        {"Mario Party 4 completed", "Mario Party 4 abgeschlossen", "Mario Party 4 terminé", "Mario Party 4 completado", "Mario Party 4 completato"},
        {"Locked", "Gesperrt", "Verrouillé", "Bloqueado", "Bloccato"},
        {"Unlocked", "Freigeschaltet", "Débloqué", "Desbloqueado", "Sbloccato"},
        {"points", "Punkte", "points", "puntos", "punti"},
        {"%d of %d unlocked · %d of %d points", "%d von %d freigeschaltet · %d von %d Punkten", "%d sur %d débloqués · %d sur %d points",
            "%d de %d desbloqueados · %d de %d puntos", "%d su %d sbloccati · %d su %d punti"},
        {"You unlocked the achievement “%s”.", "Du hast den Erfolg „%s“ freigeschaltet.", "Tu as débloqué le succès « %s ».",
            "Has conseguido el logro «%s».", "Hai sbloccato l'obiettivo “%s”."},
    };
    if (id < 0 || id >= PB_ACH_TXT_COUNT)
        return "";
    if (lang < 0 || lang >= PB_ACH_LANG_COUNT)
        lang = 0;
    return text[id][lang];
}
