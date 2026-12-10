// The game state the player bot sees (PORT_BOT_*, os_devices.cpp; tools/bot): a table of named game globals, written as
// JSON members each frame. A policy that needs another variable adds a line here (the name is the decomp's symbol).
#include <stdint.h>
#include <stdio.h>

// Clear Cut Challenge (fragment 53): the frame counter of the falling log, the frame the cut is perfect on (plus its
// offset), the round and phase flags the cut handler tests, and the per-player "already cut" flags.
extern int32_t D_8650C5E4, D_8650C4DC, D_8650D9D4, D_8650C5E8, D_8650C5EC, D_8650C610, D_8650C494;
extern int32_t D_8650C45C[4];

// the four actor records (0x98 bytes each: Fragment53ActorState): +0x8 the cut's points, +0x18 the total score,
// +0x54 the last cut's timing (1 early, 2 late, 3 perfect)
extern char D_86511698[];
#define F53_ACTOR_STRIDE 0x98

typedef struct {
    const char* name;
    const int32_t* addr;
    int count;
} BotVar;

static const BotVar sVars[] = {
    { "D_8650C5E4", &D_8650C5E4, 1 }, { "D_8650C4DC", &D_8650C4DC, 1 }, { "D_8650D9D4", &D_8650D9D4, 1 },
    { "D_8650C5E8", &D_8650C5E8, 1 }, { "D_8650C5EC", &D_8650C5EC, 1 }, { "D_8650C610", &D_8650C610, 1 },
    { "D_8650C494", &D_8650C494, 1 }, { "D_8650C45C", D_8650C45C, 4 },
};

extern int Port_BotGameState(char* out, int size); // bot_state_game.c (compiled with the game code)
extern int Port_BotMinigameState(char* out, int size); // bot_state_minigames.c: the running game's own variables

// writes the members ("NAME":value or "NAME":[v,...], comma-separated) to out; returns the length
int Port_BotState(char* out, int size) {
    int n = 0;
    for (unsigned i = 0; i < sizeof sVars / sizeof sVars[0]; i++) {
        const BotVar* v = &sVars[i];
        n += snprintf(out + n, size - n, "%s\"%s\":", i ? "," : "", v->name);
        if (v->count == 1) {
            n += snprintf(out + n, size - n, "%d", (int)v->addr[0]);
        } else {
            n += snprintf(out + n, size - n, "[");
            for (int k = 0; k < v->count; k++) n += snprintf(out + n, size - n, "%s%d", k ? "," : "", (int)v->addr[k]);
            n += snprintf(out + n, size - n, "]");
        }
        if (n >= size - 64) break;
    }
    static const struct { const char* name; int offset; } sActorFields[] = {
        { "F53_cut_points", 0x8 }, { "F53_score", 0x18 }, { "F53_timing", 0x54 },
    };
    for (unsigned f = 0; f < sizeof sActorFields / sizeof sActorFields[0]; f++) {
        n += snprintf(out + n, size - n, ",\"%s\":[", sActorFields[f].name);
        for (int k = 0; k < 4; k++) {
            n += snprintf(out + n, size - n, "%s%d", k ? "," : "",
                          *(const int32_t*)(D_86511698 + k * F53_ACTOR_STRIDE + sActorFields[f].offset));
        }
        n += snprintf(out + n, size - n, "]");
    }
    if (n < size - 64) n += Port_BotGameState(out + n, size - n);
    if (n < size - 64) n += Port_BotMinigameState(out + n, size - n);
    return n < size ? n : size - 1;
}
