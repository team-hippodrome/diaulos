#include "global.h"
#include "libaudio/os.h"


void Audio_InvalDCache(void *arg0, s32 arg1) {
    u32 sp1C;

    sp1C = osSetIntMask(1U);
    osInvalDCache(arg0, arg1);
    osSetIntMask(sp1C);
}

void Audio_WritebackDCache(void *arg0, s32 arg1) {
    u32 sp1C;

    sp1C = osSetIntMask(1U);
    osWritebackDCache(arg0, arg1);
    osSetIntMask(sp1C);
}


s32 Audio_AiSetNextBuffer(void *bufPtr, s32 size) {
    char *bptr = bufPtr;
    register s32 status;

    if (D_8008FAA0 != 0) {
        bptr = (char *)bufPtr - 0x2000;
    }

    if ((((uintptr_t)bufPtr + size) & 0x1FFF) == 0) {
        Audio_AiHdwrBugFlag = 1;
    } else {
        Audio_AiHdwrBugFlag = 0;
    }

    // PORT: the AI is virtual (src/port/audio_out.cpp) and takes the buffer by its host address. The 0x2000 taken
    // off bptr above makes up for a hardware bug the virtual AI does not have, so it gets bufPtr itself.
    (void)bptr;
    (void)status;
    return port_osAiSetNextBuffer(bufPtr, size);
}


void AudioDisk_SelectDiskType(s32 arg0) {
    D_8008FC18 = (arg0 * 0x22) + &D_8008FB28;
    D_8008FC1C = (arg0 * 0x10) + &D_8008FAB8;
}


s32 AudioDisk_GetLbaByteSize(s32 arg0) {
    s32 var_v1 = 0;
    s32 var_a1;

    for (var_a1 = 1; var_a1 < 16; var_a1++) {
        if (arg0 < ((s16*)D_8008FC18)[var_a1]) {
            break;
        }
        var_v1++;
    }
    if (var_a1 == 16) {
        return 0;
    }
    var_v1 = ((s8*)D_8008FC1C)[var_v1];
    return D_8008FAA4[var_v1];
}

s32 AudioDisk_AdvanceLbaByBytes(s32 *arg0, s32 *arg1) {
    s32 temp_v0;
    s32 var_s0;
    s32 var_s1;

    var_s0 = *arg0;
    var_s1 = *arg1;
loop_1:
    temp_v0 = AudioDisk_GetLbaByteSize(var_s0);
    if (temp_v0 == 0) {
        return -1;
    }
    if (var_s1 >= temp_v0) {
        var_s1 -= temp_v0;
        var_s0 += 1;
        goto loop_1;
    }
    *arg0 = var_s0;
    *arg1 = var_s1;
    return 0;
}
