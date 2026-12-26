#include "global.h"
#include "57C0.h"
#include "65820.h"
#include "35D60.h"
#include "AC80.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void profiler_log_vblank_time(void);



// PORT: the decomp reaches the task through N64 offsets (state at 0x1C, notifyFlag at 0x1E, the OSTask at 0x20, the
// reply queue at 4); with host types those fields move, so the code below uses the struct.

extern void osWritebackDCacheAll(void);

void Sched_ResetTaskState(u8 *arg0) {
    osWritebackDCacheAll();
    ((S1_UnkStruct80001380 *)arg0)->state = 0; // PORT: was the u16 at 0x1C
    ((S1_UnkStruct80001380 *)arg0)->notifyFlag = 0; // PORT: was the u16 at 0x1E
}

/* Blocks until a message arrives on the completion queue of scheduler task arg0 and returns osRecvMesg's result.
 * Operation fully determined by the body. The display worker and the JPEG decoder wait for their RSP tasks with it. */
s32 Sched_WaitForTaskMessage(u8 *arg0) {
    OSMesg msg;
}

/* Starts an RSP task: resumes a yielded task, or loads and starts a new one
 * according to its type. Returns 1 when a task was started. Same as Stadium 1's
 * Sched_StartTask. */
s32 Sched_StartTask(S1_UnkStruct80001380 *arg0) {
    s32 var_v1 = 0;

    if (arg0->state == 2) {
        osSpTaskLoad(&arg0->task);
        osSpTaskStartGo(&arg0->task);
        arg0->state = 1;
        var_v1 = 1;
    } else if (arg0->state == 0) {
        switch (arg0->task.t.type) {
            case M_AUDTASK:
                profiler_log_vblank_time();
                break;

            case M_GFXTASK:
                profiler_log_gfx_time(0);
                arg0->notifyFlag = 1;
                osDpSetStatus(0x3C0);
                break;

            case 4:
                arg0->notifyFlag = 2;
                break;
        }

        osSpTaskLoad(&arg0->task);
        osSpTaskStartGo(&arg0->task);

        arg0->state = 1;
        var_v1 = 1;
    }
    return var_v1;
}

s32 Sched_RequestTaskYield(void *arg) { // PORT: the task (was u32)
    S1_UnkStruct80001380 *arg0 = arg;
    u32 temp_v0;
    s32 var_v1;

    temp_v0 = arg0->task.t.type;
    var_v1 = 0;
    if ((temp_v0 == 1) || (temp_v0 == 4)) {
        if (arg0->state == 1) {
            arg0->state = 2;
            osSpTaskYield();
            var_v1 = 1;
        }
    }
    return var_v1;
}

s32 Sched_HandleRspCompletion(u8 *arg) {
    S1_UnkStruct80001380 *arg0 = (S1_UnkStruct80001380 *)arg; // PORT: typed (were N64 offsets)
    s32 result;
    u32 taskType;
    u16 state;

    result = 0;
    state = arg0->state;
    if (state == 2) {
        if (osSpTaskYielded(&arg0->task) == 0) {
            taskType = arg0->task.t.type;
            arg0->state = 3;
            switch (taskType) {
            case 1:
                profiler_log_gfx_time(1);
                if (arg0->notifyFlag == 2) {
                    osSendMesg(&arg0->queue, (OSMesg)0x444F4E45, 0);
                }
                break;
            case 4:
                osSendMesg(&arg0->queue, (OSMesg)0x444F4E45, 0);
                break;
            }
        }
        result = 1;
    } else {
        taskType = arg0->task.t.type;
        switch (taskType) {
        case 2:
            if (state == 1) {
                profiler_log_vblank_time();
                osSendMesg(&arg0->queue, (OSMesg)0x444F4E45, 0);
            }
            break;
        case 1:
            profiler_log_gfx_time(1);
            if (arg0->notifyFlag == 2) {
                osSendMesg(&arg0->queue, (OSMesg)0x444F4E45, 0);
            }
            break;
        case 4:
            osSendMesg(&arg0->queue, (OSMesg)0x444F4E45, 0);
            break;
        }
        arg0->state = 3;
    }
    return result;
}


void Sched_HandleRdpCompletion(u8 *arg) {
    S1_UnkStruct80001380 *arg0 = (S1_UnkStruct80001380 *)arg; // PORT: typed (were N64 offsets)
    profiler_log_gfx_time(2);
    if (arg0->state == 3) {
        osSendMesg(&arg0->queue, (OSMesg)0x444F4E45, 0);
    }
    arg0->notifyFlag = 2;
}

typedef struct S1_UnkStruct80083CA0_2 S1_UnkStruct80083CA0_2;
typedef struct S1_unk_D_800AA660 S1_unk_D_800AA660;
typedef struct S1_UnkArray4 S1_UnkArray4;
typedef struct S1_GbTowerLaunchData S1_GbTowerLaunchData;
struct S1_UnkArray4 {
    /* 0x00 */ u8 bufferMode; // Display_SetBufferConfig's arg3
    /* 0x01 */ u8 videoModeA; // arg1; feeds Video_SetMode's arg0 once committed
    /* 0x02 */ u8 videoModeB; // arg2; feeds Video_SetMode's arg1 once committed
    /* 0x03 */ u8 bufferIndex; // arg4; compared against the committed index to detect a new frame
    /* 0x04 */ u32 displayListPtr; // arg5; DisplayTask_Submit's task data_ptr
    /* 0x08 */ u32 displayListSize; // arg6; DisplayTask_Submit's task data_size
    /* 0x0C */ u32 frameId; // arg7; compared against the committed frameId to detect a new frame
};
struct S1_GbTowerLaunchData {
    /* 0x00 */ u16 buttonBindingsPacked;
    /* 0x02 */ u8 presentationMode;
    /* 0x03 */ u8 partyCount;
    /* 0x04 */ u16 (*partyIconFrames)[6][0x640];
};
struct S1_unk_D_800AA660 {
    /* 0x0000 */ OSThread thread;
    /* 0x01B0 */ OSMesg unk01B0[4]; // PORT: the client queue's messages (was char[0x10])
    /* 0x01C0 */ OSMesgQueue queue1;
    /* 0x01D8 */ struct S1_unk_D_800AA660* nextClient; // Sched_AddClient/NotifyClients linked-list traversal
    /* 0x01DC */ s32 eventFilter; // Sched_InitClientQueue's arg1; gates which broadcast events this client receives
    /* 0x01E0 */ char unk01E0[0x2000];
    /* 0x21E0 */ OSMesg mesg;
    /* 0x21E4 */ OSMesgQueue queue2;
    /* 0x21FC */ u8* font1;
    /* 0x2200 */ u8* font2;
    /* 0x2204 */ S1_GbTowerLaunchData launchData;
    /* 0x220C */ char unk220C[4];
};
struct S1_UnkStruct80083CA0_2 {
    /* 0x000 */ OSThread thread;
    /* 0x1B0 */ OSMesg unk_1B0[4]; // PORT: the queue's 4 messages (was OSMesg + char[0xC])
    /* 0x1C0 */ OSMesgQueue unk_1C0;
    /* 0x1D8 */ struct S1_unk_D_800AA660* nextClient; // same layout as S1_unk_D_800AA660's nextClient (PORT: a pointer, was s32)
    /* 0x1DC */ s32 eventFilter; // Sched_InitClientQueue's arg1
    /* 0x1E0 */ u8 unk1E0[0x800];
    /* 0x9E0 */ S1_UnkArray4* normalFramebuffer; // DisplayWorker_ProcessFrame's default osViSwapBuffer source
    /* 0x9E4 */ char unk9E4[0x48];
    /* 0xA2C */ s32 readyFrameCount; // Display_IsFrameReady: >0 gates readiness when taskSubmitted
    /* 0xA30 */ char unkA30[0x58];
    /* 0xA88 */ u16 unk_A88;
    /* 0xA8A */ u8 workerBusy; // set 1 before waiting on the frame-request mesg, 0 after receiving it
    /* 0xA8B */ u8 unk_A8B;
    /* 0xA8C */ u8 bufferMode; // committed copy of S1_UnkArray4.bufferMode
    /* 0xA8D */ u8 videoModeA; // committed copy of S1_UnkArray4.videoModeA
    /* 0xA8E */ u8 videoModeB; // committed copy of S1_UnkArray4.videoModeB
    /* 0xA8F */ u8 bufferIndex; // committed copy of S1_UnkArray4.bufferIndex
    /* 0xA90 */ s32 displayListPtr; // committed copy of S1_UnkArray4.displayListPtr; !=0 gates gfx task submission
    /* 0xA94 */ s32 displayListSize;
    /* 0xA98 */ s32 frameId;
    /* 0xA9C */ u8 pendingBufferMode; // restored into bufferMode/videoModeA/B when DisplayWorker_SetBufferConfig's arg is NULL
    /* 0xA9D */ u8 pendingVideoModeA; // Video_SetMode's arg0 once applied
    /* 0xA9E */ u8 pendingVideoModeB; // Video_SetMode's arg1 once applied
    /* 0xA9F */ u8 unk_A9F;
    /* 0xAA0 */ s32 taskSubmitted; // gates Sched_WaitForTaskMessage/Display_IsFrameReady
    /* 0xAA4 */ char unkAA4[0x4];
    /* 0xAA8 */ S1_UnkArray4* crashScreenFramebuffer; // overrides normalFramebuffer for osViSwapBuffer/crash_screen_set_draw_info when non-NULL
    /* 0xAAC */ u8 clientCount; // DisplayWorker_ProcessFrame's Sched_WaitClientQueue loop bound
    /* 0xAAD */ u8 appliedVideoModeA; // compared against pendingVideoModeA/B to detect a video-mode change
    /* 0xAAE */ u8 appliedVideoModeB;
    /* 0xAAF */ u8 appliedBufferIndex; // compared against bufferIndex to detect a new frame
    /* 0xAB0 */ char unkAB0[0x8];
    /* 0xAB8 */ s32 appliedFrameId; // compared against frameId to detect a new frame
};
void Sched_InitClientQueue(S1_UnkStruct80083CA0_2* arg0, s32 arg1, s32 arg2) {
    arg0->eventFilter = arg1;
    arg0->nextClient = 0;
    osCreateMesgQueue(&arg0->unk_1C0, arg0->unk_1B0, arg2);
}

/* Blocks until a scheduler client receives a message and returns it. Same as
 * Stadium 1's Sched_WaitClientQueue. */
OSMesg Sched_WaitClientQueue(u8 *arg0) {
    OSMesg msg;
    osRecvMesg(&((S1_UnkStruct80083CA0_2 *)arg0)->unk_1C0, &msg, 1); // PORT: was the queue at 0x1C0
    return msg;
}

s32 Sched_TryReceiveClientQueue(S1_UnkStruct80083CA0_2* arg0) {
    u32 sp1C = 'NULL';

    if (arg0->unk_1C0.validCount != 0) {
        osRecvMesg(&arg0->unk_1C0, &sp1C, 1);
    }

    return sp1C;
}


// PORT: the scheduler's task and client state, which the decomp reaches as offsets 0xA08..0xA38 from its thread
// D_800CD020 (names D_800CDA28 to D_800CDA58): pointers, so a host struct (port_types.h).
SchedState gSched;

void Sched_PromotePendingTasks(void) {
    if (gSched.audioTask == 0 && gSched.nextAudioTask != 0) {
        gSched.audioTask = gSched.nextAudioTask;
        gSched.nextAudioTask = 0;
    }
    if (gSched.gfxTask == 0 && gSched.nextGfxTask != 0) {
        gSched.gfxTask = gSched.nextGfxTask;
        gSched.nextGfxTask = 0;
    }
}

/*
 * Empty function. Called by Sched_HandleRetrace (same file).
 */
void func_80004FF4(void) {
}

typedef struct SchedState57C0 {
    u8 padA10[0xA10];
    S1_unk_D_800AA660 *clientList;
    u8 padA14[0x24];
    s16 shutdownCounter;
} SchedState57C0;
void Sched_NotifyClients(u32 arg0) {
    S1_unk_D_800AA660 *var_s0 = gSched.clients;
    if (var_s0 != NULL) {
        do {
            if (gSched.shutdownCounter == 0) {
                if (var_s0->eventFilter != 2) {
                    osSendMesg(&var_s0->queue1, (OSMesg)(uintptr_t)arg0, 0); // PORT: was the queue at 0x1C0
                }
            } else if (var_s0->eventFilter != 0) {
                osSendMesg(&var_s0->queue1, (OSMesg)(uintptr_t)arg0, 0); // PORT: was the queue at 0x1C0
            }
            var_s0 = var_s0->nextClient;
        } while (var_s0 != NULL);
    }
}

void *Sched_TryStartTask(void *arg0) {
    if (arg0 && !Sched_StartTask(arg0)) {
        arg0 = 0;
    }
    return arg0;
}

void Sched_StartPendingTask(void) {
    if (gSched.running == NULL) {
        gSched.running = Sched_TryStartTask(gSched.gfxTask); // PORT: D_800CDA34 is the running task
    }
}


s32 Sched_TryYieldActiveTask(void) {
    s32 var_v1;

    var_v1 = 0;
    if (gSched.running != NULL) {
        var_v1 = Sched_RequestTaskYield(gSched.running);
    }
    return var_v1;
}

void Sched_HandlePreNMI(void) {
    S1_unk_D_800AA660 *var_s0;
    var_s0 = gSched.clients;
    if (var_s0 != NULL) {
        do {
            if (var_s0->eventFilter == 0) {
                osStopThread(var_s0);
            }
            var_s0 = var_s0->nextClient;
        } while (var_s0 != NULL);
    }
    gSched.shutdownCounter = 1;
    func_80064DF4();
    Audio_StopProcessing();
}

// Retrace handler. Same body as Pokemon Stadium 1 Sched_HandleRetrace (src/scheduler.c there),
// whose gRspTaskManager fields give the D_800CD020 offsets: 0xA08 OSTime of the last retrace,
// 0xA34 frame count, 0xA38 pre-NMI counter (from 26 the SP is halted until osAfterPreNMI
// returns 0), 0xA14 running task, 0xA18 audio task, 0xA1C graphics task. Starts the audio task
// first (yielding a running task for it), else the graphics task, then notifies clients 'VTRE'.
// The SP_STATUS_REG store assembles to the same lui/ori pair as the target, whose relocation
// names the linker symbol SP_STATUS_REG (linker_scripts/us/hardware_regs.ld) instead.
extern s32 osAfterPreNMI(void);
/* Vertical retrace handler: counts the frame, finishes the pre-NMI shutdown
 * after 26 retraces, starts or yields pending tasks and notifies the clients
 * with 'VTRE'. Same as Stadium 1's Sched_HandleRetrace. */
void Sched_HandleRetrace(void) {
    gSched.lastRetrace = osGetTime();
    gSched.retraceCount++;

    if ((gSched.shutdownCounter > 0) && (gSched.shutdownCounter < 30)) {
        (gSched.shutdownCounter)++;
        if (gSched.shutdownCounter == 26) {
            while (osAfterPreNMI() != 0) {
                *(vu32 *)PHYS_TO_K1(SP_STATUS_REG) = 0x8000;
            }
        }
    }

    Sched_PromotePendingTasks();
    func_80004FF4();

    if (gSched.audioTask != NULL) {
        if (gSched.running == 0) {
            gSched.running = Sched_TryStartTask(gSched.audioTask);
        } else {
            Sched_TryYieldActiveTask();
        }
    } else if ((gSched.gfxTask != NULL) && (gSched.running == 0)) {
        gSched.running = Sched_TryStartTask(gSched.gfxTask);
    }

    Sched_NotifyClients('VTRE');
}

void Sched_HandleRspEvent(void) {
    S1_UnkStruct80001380* sp24 = (S1_UnkStruct80001380 *)gSched.running;
    s32 tmp = Sched_HandleRspCompletion((u8 *)gSched.running);

    gSched.running = 0;

    if (tmp) {
        gSched.running = Sched_TryStartTask(gSched.audioTask);
    }

    if (sp24->state == 3) {
        switch (sp24->task.t.type) {
            case M_AUDTASK:
                gSched.audioTask = 0;
                gSched.unkA28 = 0;
                gSched.running = Sched_TryStartTask(gSched.gfxTask);
                break;

            case M_GFXTASK:
                if (((S1_UnkStruct80001380 *)gSched.gfxTask)->notifyFlag == 2) {
                    gSched.gfxTask = 0;
                    gSched.unkA2C = 0;
                }
                break;

            case 4:
                gSched.gfxTask = 0;
                gSched.unkA30 = 0;
                break;
        }
    }
}

void Sched_HandleRdpEvent(void) {
    Sched_HandleRdpCompletion((u8 *)gSched.gfxTask);
    if (((S1_UnkStruct80001380 *)gSched.gfxTask)->state == 3) { // PORT: was the u16 at 0x1C
        gSched.gfxTask = 0;
        gSched.unkA2C = 0;
    }
}

/* Scheduler thread: sets up the retrace, SP, DP and pre-NMI events and
 * dispatches them forever. Same as Stadium 1's Sched_ThreadEntry. */
// PORT: D_800CD020 is declared in a header
void Sched_ThreadEntry(void *arg0) {
    s32 sp24;

    __osSetFpcCsr(0x01000C01);
    // PORT: 16 host OSMesgs do not fit in the 0x40 bytes at D_800CD9D0 (they ran into the queue D_800CDA10)
    static OSMesg sSchedMsgs[0x10];
    osCreateMesgQueue(&D_800CDA10, sSchedMsgs, 0x10);
    osViSetEvent(&D_800CDA10, 0x66, 1);
    osSetEventMesg(4, &D_800CDA10, 0x64);
    osSetEventMesg(9, &D_800CDA10, 0x65);
    osSetEventMesg(0xE, &D_800CDA10, 0x68);

    while (1) {
        osRecvMesg(&D_800CDA10, &sp24, 1);

        switch (sp24) {
            case 0x66:
                Sched_HandleRetrace();
                break;

            case 0x64:
                Sched_HandleRspEvent();
                break;

            case 0x65:
                Sched_HandleRdpEvent();
                break;

            case 0x67:
                Sched_StartPendingTask();
                break;

            case 0x68:
                Sched_HandlePreNMI();
                break;
        }
    }
}

// PORT: D_800CD020 is declared in a header
void Thread3_CreateThread(void) {
    gSched.clients = 0;
    gSched.running = 0;
    gSched.audioTask = 0;
    gSched.gfxTask = 0;
    gSched.nextAudioTask = 0;
    gSched.nextGfxTask = 0;
    gSched.unkA28 = 0;
    gSched.unkA2C = 0;
    osCreateThread((OSThread *)D_800CD020, 3, Sched_ThreadEntry, NULL, &D_800CD9D0, 0x64);
    osStartThread((OSThread *)D_800CD020);
}

/* Appends a client to the scheduler's client list. Same as Stadium 1's
 * Sched_AddClient. */
void Sched_AddClient(S1_unk_D_800AA660 *arg0) {
    S1_unk_D_800AA660 *var_v1;
    S1_unk_D_800AA660 *var_a1;
    if (gSched.clients == NULL) {
        gSched.clients = arg0;
    } else {
        var_v1 = gSched.clients;
        var_a1 = var_v1->nextClient;
        while (var_a1 != NULL) {
            var_v1 = var_a1;
            var_a1 = var_a1->nextClient;
        }
        var_v1->nextClient = arg0;
    }
    arg0->nextClient = NULL;
}

/* Unlinks scheduler client arg0 from the client list (D_800CD020's clientList, head D_800CDA30); Sched_AddClient adds
 * clients. Operation fully determined by the body.
 * pj64 (Dec 20 hunt on a382167): hit exiting GB Tower back to White City, called from GbTower_Stop+0x50. */
void Sched_RemoveClient(S1_unk_D_800AA660 *arg0) {
    S1_unk_D_800AA660 **var_v0 = &gSched.clients;
    S1_unk_D_800AA660 *var_v1 = gSched.clients;

    while (var_v1 != NULL) {
        if (var_v1 == arg0) {
            *var_v0 = var_v1->nextClient;
            break;
        }
        var_v0 = &var_v1->nextClient;
        var_v1 = var_v1->nextClient;
    }
}

void Sched_SubmitTask(void *arg0, s32 arg1) {
    s32 taskType;

    if (arg0 != NULL) {
        Sched_ResetTaskState((u8 *)arg0);
        // PORT: was the s32 at 0x20 (task.t.type on the N64); on the host that offset is inside the message queue
        // (its msgCount, 1 for every task), which made the audio task look like a graphics task
        taskType = ((S1_UnkStruct80001380 *)arg0)->task.t.type;
        switch (taskType) {
        case 2:
            gSched.nextAudioTask = arg0;
            return;
        case 1:
            if (arg1 != 0 && gSched.gfxTask == 0) {
                gSched.gfxTask = arg0;
                gSched.nextGfxTask = 0;
                osSendMesg(&D_800CDA10, (OSMesg)0x67, 0);
                return;
            }
            gSched.nextGfxTask = arg0;
            return;
        case 4:
            if (gSched.gfxTask == 0) {
                gSched.gfxTask = arg0;
                gSched.nextGfxTask = 0;
                osSendMesg(&D_800CDA10, (OSMesg)0x67, 0);
            }
            break;
        }
    }
}
