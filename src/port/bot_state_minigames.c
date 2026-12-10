// Per-game state of the Mini-Game Park games for the player bot (PORT_BOT_*, bot_state.c; tools/bot): only the block of
// the game whose fragment was loaded last is written (gPortLastFragmentName), so a frame's JSON stays small and a game's
// stale globals are not read while another game runs. Plain externs, no game headers: these are the decomp's globals
// (or, for the structs the port made, the object's address and an N64 offset).
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "global.h"
#include "72C30.h"
#include "fragment64_shared.h"
#include "fragments/togepi_game/fragment55.h"

extern const char* gPortLastFragmentName;

#define W(base, off) (*(const int32_t*)((const char*)(base) + (off)))

static int arr(char* out, int size, const char* name, const int32_t* a, int count) {
    int n = snprintf(out, size, ",\"%s\":[", name);
    for (int i = 0; i < count; i++) n += snprintf(out + n, size - n, "%s%d", i ? "," : "", (int)a[i]);
    return n + snprintf(out + n, size - n, "]");
}

// per player (4 records, stride 0x58 from base): the word at offset
static int rec(char* out, int size, const char* name, const void* base, int stride, int off) {
    int32_t v[4];
    for (int i = 0; i < 4; i++) v[i] = W(base, i * stride + off);
    return arr(out, size, name, v, 4);
}

// Pichu's Power Plant (fragment 54, fragment54_code.c): the game state, the lit lamps (direction 1..4 -> 5 or 6, the
// button that scores it: A or B) and the four player records (+0xC power, +0x1C "pressed" latch, +0x28 animation)
extern char gPichu54Game[];
extern int32_t D_8660AAEC[5];
extern uint8_t D_8660A990[];
extern int32_t D_866066F4[6], D_86606720, D_866066F0;

static int pichu(char* out, int size) {
    int n = snprintf(out, size, ",\"P_mode\":%d,\"P_tick\":%d,\"P_goal\":%d,\"P_input\":%d,\"P_next\":%d", (int)W(gPichu54Game, 4),
                     (int)W(gPichu54Game, 0x14), (int)D_86606720, (int)D_866066F0, (int)W(gPichu54Game, 0x5C));
    n += arr(out + n, size - n, "P_lamp", D_8660AAEC, 5);
    n += arr(out + n, size - n, "P_com", D_866066F4, 4);
    n += rec(out + n, size - n, "P_power", D_8660A990, 0x58, 0xC);
    n += rec(out + n, size - n, "P_latch", D_8660A990, 0x58, 0x1C);
    n += rec(out + n, size - n, "P_anim", D_8660A990, 0x58, 0x28);
    return n;
}

// Tumbling Togepi (fragment 55, fragment55_code.c): D_8670BB48 is the game mode (1 playing, 8/14 the results), +0x4C the
// winner's index; per player (State86703DF4 records in D_86728408): +0x10 progress (f32 percent), +0x2C animation state
// (0 run, 12 finished), +0x8 a "hit" flag, +0x34 the rank
extern int32_t D_8670BB48, D_8670B388, D_8670B3D0, D_8670B394;

static int togepi(char* out, int size) {
    int n = snprintf(out, size, ",\"T_mode\":%d,\"T_winner\":%d,\"T_time\":%d,\"T_b388\":%d,\"T_b3d0\":%d,\"T_b394\":%d",
                     (int)D_8670BB48, (int)W(&D_8670BB48, 0x4C), (int)W(&D_8670BB48, 0x14), (int)D_8670B388, (int)D_8670B3D0,
                     (int)D_8670B394);
    int32_t prog[4], state[4], flag[4], rank[4];
    for (int i = 0; i < 4; i++) {
        const char* r = (const char*)&D_86728408[i];
        prog[i] = (int32_t)(*(const float*)(r + 0x10) * 100.0f);
        state[i] = W(r, 0x2C);
        flag[i] = W(r, 0x8);
        rank[i] = W(r, 0x34);
    }
    n += arr(out + n, size - n, "T_prog100", prog, 4);
    n += arr(out + n, size - n, "T_state", state, 4);
    n += arr(out + n, size - n, "T_flag8", flag, 4);
    n += arr(out + n, size - n, "T_rank", rank, 4);
    return n;
}

int Port_BotMinigameState(char* out, int size) {
    const char* f = gPortLastFragmentName ? gPortLastFragmentName : "";
    int n = 0;
    if (!strcmp(f, "fragment54")) n += pichu(out + n, size - n);
    if (!strcmp(f, "fragment55")) n += togepi(out + n, size - n);
    return n < size ? n : size - 1;
}
