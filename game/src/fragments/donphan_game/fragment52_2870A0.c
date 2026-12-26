#include "global.h"
#include "fragment52.h"


void func_86408BE0(void) {
    D_86416C00->unk_CEB8[0] = 0;
    D_86416C00->unk_CEB8[1] = 0;
    D_86416C00->unk_CEB8[2] = 0;
    D_86416C00->unk_CEB8[3] = 0;
}

extern void Audio_PlayMusic(s32);
void func_86408C1C(void) {
    if (D_86416C00->unk_CEB8[0] == D_86416C00->unk_CEB8[1]) {
        return;
    }
    D_86416C00->unk_CEB8[2]++;
    if (D_86416C00->unk_CEB8[2] <= D_86416C00->unk_CEB8[3]) {
        return;
    }
    D_86416C00->unk_CEB8[0] = D_86416C00->unk_CEB8[1];
    Audio_PlayMusic(D_86416C00->unk_CEB8[0]);
}

extern void Audio_FadeOutMusic(s32);
void func_86408CA0(s32 arg0, s32 arg1) {
    Audio_FadeOutMusic(arg1);
    D_86416C00->unk_CEB8[1] = arg0;
    D_86416C00->unk_CEB8[2] = 0;
    D_86416C00->unk_CEB8[3] = arg1;
}
