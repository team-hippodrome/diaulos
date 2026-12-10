// The Mini-Game Park state the player bot sees (PORT_BOT_*, bot_state.c; tools/bot): which scene is loaded, the session
// (modes, human players, scores) and the select screen's flow (rounds, die, game roulette). Compiled with the game
// code (it reads the typed structs); Port_BotState in bot_state.c appends its members.
#include <stdio.h>
#include "global.h"
#include "72C30.h"
#include "fragments/minigame_select/fragment63.h"

extern unsigned gPortLastFragmentRom;
extern const char* gPortLastFragmentName;
extern unsigned long long gPortLastFragmentTick;

extern u8 D_87E19B7C[]; // the game picker's neighbours: per game (0-11) the games up, down, left, right of it
extern s16 D_8AB1269A; // the Pokémon Quiz (fragment 45): the index of the right answer (0 C-up, 1 C-right, 2 C-down, 3 C-left)

#define SESS ((u8*)&D_801291E0)

// writes ,"NAME":value members to out; returns the length
int Port_BotGameState(char* out, int size) {
    int n = 0;
    n += snprintf(out + n, size - n, ",\"FRAG\":\"%s\",\"FRAG_ROM\":%u,\"FRAG_TICK\":%llu",
                  gPortLastFragmentName ? gPortLastFragmentName : "", gPortLastFragmentRom, gPortLastFragmentTick);
    // the session: 0x2180 the kind (0 Park, 1 ..., 4 Champion), 0x2181 the level, 0x2182 the human ports (bit i),
    // 0x2183 the game, 0x2188 the target score, the players' records (score = tokens) at 0x2190, played games 0x21F4
    n += snprintf(out + n, size - n, ",\"MG_kind\":%d,\"MG_level\":%d,\"MG_humans\":%d,\"MG_game\":%d,\"MG_goal\":%d",
                  SESS[0x2180], SESS[0x2181], SESS[0x2182], SESS[0x2183], *(s32*)(SESS + 0x2188));
    n += snprintf(out + n, size - n, ",\"MG_tokens\":[%d,%d,%d,%d],\"MG_played\":%d", MG_SESSION_PLAYER(SESS, 0)->score,
                  MG_SESSION_PLAYER(SESS, 1)->score, MG_SESSION_PLAYER(SESS, 2)->score, MG_SESSION_PLAYER(SESS, 3)->score,
                  *(u16*)(SESS + 0x21F4));
    n += snprintf(out + n, size - n, ",\"MG_round\":[%d,%d,%d,%d,%d,%d]", SESS[0x218C], SESS[0x218D], SESS[0x218E],
                  SESS[0x218F], SESS[0x2188 + 4], SESS[0x2188 + 5]);
    n += snprintf(out + n, size - n, ",\"QZ_answer\":%d", D_8AB1269A);
    if (D_87E1BA20 != NULL) {
        MinigameSelectMain* m = &D_87E1BA20->unk_8C4;
        MinigameSelectGameMenu* g = &m->gameMenu; // (the Champion's game picker: roulette or a player's choice)
        n += snprintf(out + n, size - n,
                      ",\"SEL_phase\":%d,\"SEL_state\":%d,\"SEL_sub\":%d,\"SEL_mode\":%d,\"SEL_next\":%d,\"SEL_outcome\":%d,"
                      "\"SEL_frames\":%u,\"SEL_game\":%d,\"SEL_player\":%d,\"SEL_die\":%d,\"SEL_diephase\":%d,"
                      "\"SEL_menu\":[%d,%d,%d,%d,%d,%u,%d]",
                      D_87E1BA20->phase, m->state, m->substate, m->mode, m->nextMode, m->outcome, m->frames, m->game, m->player,
                      m->dice.result, m->dice.phase, g->phase, g->selected, g->target, g->mode, g->port, g->roulettePhase,
                      g->flags);
        n += snprintf(out + n, size - n, ",\"SEL_nav\":[");
        for (int i = 0; i < 48; i++) n += snprintf(out + n, size - n, "%s%d", i ? "," : "", D_87E19B7C[i]);
        n += snprintf(out + n, size - n, "]");
    }
    return n < size ? n : size - 1;
}
