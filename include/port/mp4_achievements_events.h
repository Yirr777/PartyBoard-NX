// Calls from the game into Party Board's achievements (port/mp4_achievements.c).
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// Party Mode menu: fresh = 1 for a new party, 0 for one resumed from the save.
void pb_ach_event_party_start(int fresh);
// Results of a board game, once the ranking is final.
void pb_ach_event_party_end(void);
// Extra Room boards (mode 0 Mega Board Mayhem, 1 Mini Board Mad-Dash): how many players share the
// most coins, the first of them and that coin count.
void pb_ach_event_extra_board(int mode, int winners, int winner, int topCoins);

#ifdef __cplusplus
}
#endif
