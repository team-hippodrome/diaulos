#include "global.h"
#include "fragment79.h"


void func_841242B0(u8 *arg0, s32 arg1, s32 arg2) {}

void func_841242C0(void) {
}

void func_841242C8(ActivePokemon *arg0) {}

void func_841242D0(ActivePokemon *arg0) {}

void BattleDebug_DispatchActorMode(void) {
    s16 mode;
    sSide0BattleActor->unk_7EC |= 1;
    sSide1BattleActor->unk_7EC |= 1;
    mode = *(s16 *)(sBattleSceneDebugState + 0x80);
    if (mode == 0)
        goto call_d0;
    if (mode != 1)
        goto finish;
    goto call_c8;
call_d0:
    func_841242D0(sSide0BattleActor);
    goto finish;
call_c8:
    func_841242C8(sSide0BattleActor);
finish:
    ;
}
