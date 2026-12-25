#include "global.h"
#include "226C0.h"
#include "audio_functions.h"
#include "27590.h"
#include "28D40.h"
#include "35BE0.h"
#include "254A0.h"
#include "269B0.h"
#include "23DA0.h"


// The decomp calls AudioLoad_Init (AudioLoad_Init) without arguments: this function's a0/a1 pass through, so the
// sound driver gets (heap, heapSize), (NULL, 0) from Audio_InitializeTaskState.
void Audio_InitPlayers(void *heap, s32 heapSize) {
    AudioLoad_Init(heap, heapSize);
    AudioThread_QueueCmdF32(0x41010000, 0.63f);
    AudioThread_QueueCmdF32(0x41000000, 0.81f);
}


void Audio_InitializeTaskState(void) {
    Audio_InitPlayers(NULL, 0);
    func_80028140();
    Rom_InitDevice(2);
    Audio_LoadVoiceCueTable();
    AudioThread_QueueCmdPtr(0xE40000FF, Audio_RenderNextBuffer); // PORT: pointer data
}

void Audio_PlaySeq0OnPlayer1(void) {
    AudioThread_QueueCmdS32(0x82010000, 0);
}

AudioTask *Audio_BuildSchedulerTask(void) {
    AudioTask **address;
    address = &D_80090090;
    *address = AudioThread_Update();
    GbAudio_Tick();
    if (*address == NULL) {
        return NULL;
    }
    return *address;
}

extern s32 AudioThread_ScheduleProcessCmds(void);
extern void Audio_UpdateCommandQueue(void);
extern u8 D_80090220;
extern u8 D_80090A54;
extern s8 D_80090B80;
extern s32 D_80094570;
void Audio_Update(void) {
    s32 desired;
    s32 first;
    s32 second_value;
    if (D_80090094 != 0) {
        AudioThread_QueueCmdS32(0x82010000, 0);
        D_80090B80 = 1;
        AudioThread_QueueCmdS32(0x82020600, 0);
        AudioThread_QueueCmdF32(0x41020000, 0.648f);
        D_80090094 = 0;
    }
    switch ((u32)D_80094570) {
    default:
        goto default_value;
    case 1:
    case 2:
        goto one_or_two_steps;
    case 3:
        goto three_steps;
    }
one_or_two_steps:
    desired = 225;
    goto value_selected;
three_steps:
    desired = 150;
    goto value_selected;
default_value:
    desired = 113;
value_selected:
    if (desired != D_80090098) {
        first = D_80090220;
        if (first >= 3 || first == 0) {
            AudioThread_QueueCmdS32(0x47010000, desired);
        } else {
            D_8009009C = 1;
        }
        if (D_80090A54 >= 3 || D_80090A54 == 0) {
            AudioThread_QueueCmdS32(0x47030000, desired);
        } else {
            D_800900A0 = 1;
        }
    }
    D_80090098 = desired;
    D_80094570 = 0;
    if (D_8009009C != 0) {
        first = D_80090220;
        if (first >= 3 || first == 0) {
            AudioThread_QueueCmdS32(0x47010000, D_80090098);
            D_8009009C = 0;
        }
    }
    second_value = D_80090A54;
    if (D_800900A0 != 0) {
        if (second_value >= 3 || D_80090A54 == 0) {
            AudioThread_QueueCmdS32(0x47030000, D_80090098);
            second_value = D_80090A54;
            D_800900A0 = 0;
        }
    }
    first = D_80090220;
    if (first > 0 && first < 3) {
        D_80090220 = first + 1;
    }
    if (second_value > 0 && second_value < 3) {
        D_80090A54 = D_80090A54 + 1;
    }
    Audio_UpdateSoundEvents();
    Audio_UpdateDeferredSounds();
    Audio_UpdateCommandQueue();
    Audio_UpdateMoveSfxFadeOutTimer();
    AudioThread_ScheduleProcessCmds();
}
