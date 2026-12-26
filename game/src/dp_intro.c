#include "global.h"
#include "dp_intro.h"
#include "9E00.h"
#include "AC80.h"
#include "4420.h"
#include "7A50.h"
#include "interp_hooks.h"


#define ALIGN16(val) (((val) + 0xFu) & ~0xFu)

// PORT: the display worker's state. On the N64 it is one bss block that the decomp reaches as offsets from leoDiskID
// (0x800AA9E0) plus names at fixed addresses inside it (D_800AB3C0 = leoDiskID + 0x9E0 and so on); here it is a host
// struct, in the N64 order, with host types (the thread, message queues and pointers are larger on the host).
typedef struct DisplayWorker {
    /* 0x000 */ OSThread thread;
    /* 0x1B0 */ OSMesg msgs[4];
    /* 0x1C0 */ OSMesgQueue queue; // validCount was read as leoDiskID + 0x1C8
    /* 0x1D8 */ void *nextClient;
    /* 0x1DC */ s32 eventFilter;
    /* 0x1E0 */ u8 stack[0x800];
    /* 0x9E0 */ struct FramebufferInfo *fb; // D_800AB3C0
    /* 0x9E4 */ OSMesg requestMsg;          // D_800AB3C4
    /* 0x9E8 */ OSMesg doneMsg;             // D_800AB3C8
    /* 0x9EC */ OSMesgQueue requestQueue;   // D_800AB3CC
    /* 0xA04 */ OSMesgQueue doneQueue;      // D_800AB3E4
    /* 0xA1C */ u8 padA1C[4];
    /* 0xA20 */ S1_UnkStruct80001380 task; // D_800AB400 (its queue's validCount was read as leoDiskID + 0xA2C)
    /* 0xA88 */ u16 unkA88;
    /* 0xA8A */ u8 busy;
    /* 0xA8B */ u8 retraces; // D_800AB46B
    /* 0xA8C */ f32 yScale;  // D_800AB46C
    /* 0xA90 */ DisplayFrameRequest cur;     // D_800AB470
    /* 0xAA0 */ DisplayFrameRequest pending; // D_800AB480
    /* 0xAB0 */ DisplayFrameRequest applied; // D_800AB490 (D_800AB49C is its frame id)
} DisplayWorker;
static DisplayWorker sDisplayWorker;
#define DW sDisplayWorker
extern u64 D_800AB4A0[0x100 / sizeof(u64)];
extern u64 D_800CC5B0[];
void DisplayTask_Initialize(S1_UnkStruct80001380* arg0) {
    arg0->task.t.type = M_GFXTASK;
    arg0->task.t.flags = 0;
    arg0->task.t.ucode_boot = D_800AB4A0;
    arg0->task.t.ucode_boot_size = 0x100;
    arg0->task.t.ucode = D_800A63D0;
    arg0->task.t.ucode_data = D_800A7A00;
    arg0->task.t.ucode_size = 0x1000;
    arg0->task.t.ucode_data_size = 0x800;
    arg0->task.t.dram_stack = (void*)ALIGN16((S1_uintptr_t)D_800AB5A0);
    arg0->task.t.dram_stack_size = 0x400;
    arg0->task.t.yield_data_ptr = (void*)ALIGN16((S1_uintptr_t)D_800AB9A8);
    arg0->task.t.yield_data_size = 0xC00;
    arg0->task.t.output_buff = (D_800AC5B0);
    arg0->task.t.output_buff_size = D_800CC5B0;
    osCreateMesgQueue(&arg0->queue, &arg0->mesg, 1);
}


extern void Sched_SubmitTask(void *, s32);
/* Sets display task arg0's display list pointer and size from frame request arg1 (+0x04, +0x08) and submits it with
 * Sched_SubmitTask(arg0, arg2). Operation fully determined by the body. */
void DisplayTask_Submit(void *arg0, void *arg1, s32 arg2) {
    // PORT: the task's data_ptr and data_size (task + 0x50 / 0x54 on the N64) from the request's display list
    ((S1_UnkStruct80001380 *)arg0)->task.t.data_ptr = ((DisplayFrameRequest *)arg1)->dl;
    ((S1_UnkStruct80001380 *)arg0)->task.t.data_size = ((DisplayFrameRequest *)arg1)->dlSize;
    Sched_SubmitTask(arg0, arg2);
}


extern OSViMode osViModeTable[];

void Vi_SelectMode(s8 arg0, s8 arg1) {
    s32 index;
#ifdef VERSION_EU
    index = (arg0 << 1) + arg1 + 12;
#else
    if (osTvType == 2) {
        index = (arg0 << 1) + arg1 + 8;
    } else {
        index = (arg0 << 1) + arg1 + 4;
    }
#endif
    osViSetMode(&osViModeTable[D_800871D4[index]]);
    osViSetSpecialFeatures(0x40);
    osViSetSpecialFeatures(2);
    osViSetSpecialFeatures(0x10);
    if (osTvType == 0) {
        DW.yScale = D_800A17F0;
        osViSetYScale(DW.yScale);
    }
}


/* Copies a frame request (display list, framebuffer, resolution, anti-alias,
 * retraces per frame) into the display thread's pending frame; NULL clears the
 * request. Same as Stadium 1's DisplayWorker_SetBufferConfig. */
void DisplayWorker_SetBufferConfig(u8 *arg0) {
    if (arg0 == NULL) {
        DW.cur.dl = 0;
        DW.cur.dlSize = 0;
        DW.cur.c = 0;
        DW.cur.b[1] = DW.pending.b[1];
        DW.cur.b[2] = DW.pending.b[2];
        DW.cur.b[0] = DW.pending.b[0];
    } else {
        DW.cur.b[1] = arg0[1];
        DW.cur.b[2] = arg0[2];
        DW.cur.b[0] = arg0[0];
        DW.cur.dl = ((DisplayFrameRequest *)arg0)->dl;
        DW.cur.dlSize = ((DisplayFrameRequest *)arg0)->dlSize;
        DW.cur.c = ((DisplayFrameRequest *)arg0)->c;
        DW.cur.b[3] = arg0[3];
    }
}













extern s32 D_800871D0;
extern void Sched_WaitForTaskMessage(void *);
extern OSMesg Sched_WaitClientQueue(u8 *arg0);// PORT: as defined in game/src/57C0.c
extern s32 Sched_TryReceiveClientQueue(void *);

/* A local `ctx` variable holding this cast (computed once) makes IDO
 * spill/rematerialize the pointer across calls instead of keeping it live
 * in one register the way retail does. A macro that re-expands the same
 * cast expression at every use site gets IDO to treat it the same way
 * retail's compiler did. */
#define ctx (&DW)

unsigned char Port_ReplayRetraces(unsigned char retraces); // src/port/xcheck.c
int Port_ReplayBehind(void);
/* Runs one display frame: submits the pending display list, swaps the
 * framebuffer and returns the number of retraces it took. Same as Stadium 1's
 * DisplayWorker_ProcessFrame. */
s32 DisplayWorker_ProcessFrame(void) {
    s32 index;
    s32 retraceCount;
    s32 pendingStateCopied;

    retraceCount = 0;
    pendingStateCopied = 0;

    if (ctx->pending.dl != NULL) {
        Sched_WaitForTaskMessage(&DW.task);
    }

    if ((ctx->cur.dl != 0) &&
        (ctx->applied.c != ctx->cur.c) &&
        (ctx->applied.b[3] != ctx->cur.b[3])) {
        DisplayTask_Submit(&DW.task, &DW.cur, 1);
        pendingStateCopied = 1;
    }

    for (index = 1; index < (s32)ctx->applied.b[0]; index++) {
        if (Sched_WaitClientQueue(ctx) == 0x56545245) {
            retraceCount++;
        }
    }

    if (ctx->queue.validCount > 0) {
        do {
            if (Sched_TryReceiveClientQueue(ctx) == 0x56545245) {
                retraceCount++;
            }
        } while (ctx->queue.validCount > 0);
    }

    if (ctx->pending.c != 0) {
        osViSwapBuffer(((FramebufferInfo *)ctx->pending.c)->unk8);
        osViRepeatLine(0);

        if ((ctx->pending.b[1] != ctx->applied.b[1]) ||
            (ctx->pending.b[2] != ctx->applied.b[2])) {
            Vi_SelectMode((s8)ctx->pending.b[1], (s8)ctx->pending.b[2]);
        }

        if (D_800871D0 != 0) {
            osViBlack(1);
            osViSetYScale(1.0f);
        } else {
            osViBlack(0);
            osViSetYScale(ctx->yScale);
        }

        crash_screen_set_framebuffer(((FramebufferInfo *)ctx->pending.c)->unk8, ((FramebufferInfo *)ctx->pending.c)->unk4, 0x10);
    } else {
        if (((Display_GetFramebufferClearColor() | 1) & 0xFFFF) != 1) {
            osViRepeatLine(1);
        } else {
            osViBlack(1);
            osViSetYScale(1.0f);
        }

        osViSwapBuffer(ctx->fb->unk8);

        if ((ctx->pending.b[1] != ctx->applied.b[1]) ||
            (ctx->pending.b[2] != ctx->applied.b[2])) {
            Vi_SelectMode((s8)ctx->pending.b[1], (s8)ctx->pending.b[2]);
        }
    }

    if ((pendingStateCopied == 0) && (ctx->cur.dl != 0)) {
        DisplayTask_Submit(&DW.task, &DW.cur, 0);
    }

    DW.applied = DW.pending;
    DW.pending = DW.cur;

    profiler_log_worker_time(3);

    if (Sched_WaitClientQueue(ctx) == 0x56545245) {
        retraceCount++;
    }

    // PORT: under PORT_RETRACES (screen_diff @rng) the frame takes as many retraces as ares's same frame did and ends
    // no sooner than it did, so the console's lag frames and load time happen on the port too (src/port/xcheck.c)
    {
        s32 wanted = Port_ReplayRetraces(retraceCount);
        while (retraceCount < wanted || Port_ReplayBehind()) {
            if (Sched_WaitClientQueue(ctx) == 0x56545245) {
                retraceCount++;
            }
        }
        retraceCount = wanted;
    }

    return retraceCount;
}

#undef ctx


extern OSMesg Sched_WaitClientQueue(u8 *arg0);// PORT: as defined in game/src/57C0.c
extern s32 Sched_TryReceiveClientQueue(void *);

void DisplayWorker_DrainEvents(void) {
    Sched_WaitClientQueue(&DW);
    if (DW.queue.validCount > 0) {
        do {
            Sched_TryReceiveClientQueue(&DW);
        } while (DW.queue.validCount > 0);
    }
    Sched_WaitClientQueue(&DW);
}

// PORT: Display_SetBufferConfig is declared in dp_intro.h
extern void Sched_InitClientQueue(void *, s32, s32);
extern void Sched_AddClient(void *);

/* Display thread entry: sets up the frame configs and scheduler queue, then
 * processes frames and requests forever. Same as Stadium 1's
 * DisplayWorker_ThreadMain. */
void DisplayWorker_ThreadMain(UNUSED void *arg0) {
    OSMesg msg;

    __osSetFpcCsr(0x1000C01);
    Display_SetBufferConfig(DW.applied.b, 0, 1, 2, 0xFF, 0, 0, 0);
    Display_SetBufferConfig(DW.pending.b, 0, 1, 2, 0xFF, 0, 0, 0);
    Sched_InitClientQueue(&DW, 0, 4);
    Sched_AddClient(&DW);
    DisplayTask_Initialize(&DW.task);

    while (1) {
        if (gSched.shutdownCounter > 0) {
            DisplayWorker_DrainEvents();
        } else {
            profiler_log_worker_time(0);
            DW.busy = 1;
            osRecvMesg(&DW.requestQueue, &msg, 1);
            DW.busy = 0;
            profiler_log_worker_time(1);
            profiler_log_worker_time(2);
            DisplayWorker_SetBufferConfig(msg);
            DW.retraces = DisplayWorker_ProcessFrame();
            osSendMesg(&DW.doneQueue, (OSMesg)0x444F4E45, 0);
        }
    }
}

#ifndef VERSION_JP
/*
 * Empty function. No caller found in code or data statically.
 */
void func_80001CA8(void) {
}
#endif

#ifdef VERSION_EU
// Both empty functions stand before func_80001CB0 in the European ROM.
void func_80001CD4(void) {
}
#endif

#ifdef VERSION_JP
s32 func_80001CB0(s32 arg0) {
    s32 result = 0;

    if (arg0 == 1) {
        result = 1;
    }
    return result;
}

/*
 * Empty function. No caller found in code or data statically.
 */
void func_80001CA8(void) {
}
#else
s32 func_80001CB0(arg0)
s32 arg0;
{
    s32 result = 0;
#ifdef VERSION_EU
    if (arg0 == 0) {
        result = 1;
    }
#else
    if (arg0 == 1) {
        goto set_result;
    }
    if (arg0 != 2) {
        goto done;
    }
set_result:
    result = 1;
done:
#endif
    return result;
}
#endif

#ifndef VERSION_EU
/*
 * Empty function. No caller found in code or data statically.
 */
void func_80001CD4(void) {
}
#endif

/* Returns 1 when TV type arg0 is 1 (NTSC) or 2 (MPAL), else 0 (func_80001CB0). Thread5_CreateThread blanks the screen
 * and halts on a PAL console when it returns 0. The European build accepts only TV type 0 (PAL). */
s32 Display_IsTvTypeSupported(s32 arg0) { return func_80001CB0(arg0); }

// PORT: GfxImage_Allocate is declared in port_types.h
extern void Display_ClearFramebufferLine(u16);
void Thread5_CreateThread(void) {
    OSThread *thread = &DW.thread;
    if (Display_IsTvTypeSupported(osTvType) == 0) {
        osViBlack(1);
        osViSetYScale(1.0f);
        while (1) {}
    }
    osCreateThread(thread, 5, DisplayWorker_ThreadMain, NULL, (void *)DW.stack + sizeof(DW.stack), 0x28);
    osStartThread(thread);
    osCreateMesgQueue(&DW.requestQueue, &DW.requestMsg, 1);
    osCreateMesgQueue(&DW.doneQueue, &DW.doneMsg, 1);
    DW.unkA88 = 0;
    DW.busy = 0;
    DW.retraces = 0;
    DW.yScale = 1.0f;
    DW.fb = GfxImage_Allocate(0, 2, 0x280, 1, 1);
    Display_ClearFramebufferLine(1);
    Dma_ReadRomChunks(D_800AB4A0, (u8 *)0xB0000B70, (u8 *)0xB0000C70, 0);
}

// PORT: the one-line frame buffer shown with osViRepeatLine between scenes is presented by the port as RDRAM, i.e.
// RGBA5551 in N64 byte order (os_devices.cpp PresentCpuFrame): store the colour swapped, and swap it back when read
// (stadion / Plethron stadion_bugfix_ref notes-vi-blank-line-n64-byte-order; host order turned black 0x0001 dark
// green there). Black 0x0001 and white 0xFFFF happened to work; the reset fade's in-between colours did not.
void Display_ClearFramebufferLine(u16 color) { s32 width = 640; u16 *buf = (u16 *)DW.fb->unk8; while (width-- > 0) { *buf++ = (u16)((color << 8) | (color >> 8)); } osWritebackDCache(DW.fb->unk8, 0x500); }


/*
 * Returns 1 when all 0x280 u16 pixels of the framebuffer at D_800AA9E0.unk_9E0->unk8 equal the first pixel (a uniform fill), otherwise 0.
 * No caller found in code or data statically.
 */
s32 func_80001E70(void) {
    s32 result = 1;
    u16 *ptr = (u16 *)DW.fb->unk8;
    u16 expected = *ptr;
    s32 count = 0x27F;

    do {
        if (expected != *ptr++) {
            result = 0;
        }
    } while (count-- > 0);
    return result;
}

s32 Display_GetFramebufferClearColor(void) { u16 c = *(u16 *)DW.fb->unk8; return (u16)((c << 8) | (c >> 8)); } // PORT: stored in N64 byte order (above)

extern void *osViGetCurrentFramebuffer(void);
s32 Display_IsCurrentFramebuffer(void) { s32 result = 0; if (osViGetCurrentFramebuffer() == DW.fb->unk8) result = 1; return result; }

void Display_WaitForCompletion(void) { osRecvMesg(&DW.doneQueue, NULL, OS_MESG_BLOCK); }


void Display_QueueFramebufferRequest(void *arg0) { // PORT: a request record (was s32)
    osSendMesg(&DW.requestQueue, (OSMesg)arg0, NULL);
}

void Display_WaitForFrames(s32 arg0) {
    while (arg0-- > 0) {
        Display_QueueFramebufferRequest(0);
        Display_WaitForCompletion();
    }
}

/* Fills frame request arg0: bytes +0x01, +0x02, +0x00 and +0x03 from arg1-arg4 (+0x00 is the buffer mode), display
 * list arg5, its size arg6 and framebuffer info arg7. Operation fully determined by the body; DisplayTask_Submit sends
 * the display list from it. */
void Display_SetBufferConfig(u8 *arg0, u8 arg1, u8 arg2, u8 arg3, u8 arg4, void *arg5, s32 arg6, uintptr_t arg7) {
    DisplayFrameRequest *request = (DisplayFrameRequest *)arg0; // PORT: a host struct (the display list is a pointer)

    request->b[1] = arg1;
    request->b[2] = arg2;
    request->b[0] = arg3;
    request->b[3] = arg4;
    request->dl = arg5;
    request->dlSize = arg6;
    request->c = arg7;
}

/*
 * Returns D_800AA9E0.unk_AB0.unk_0C as s32.
 * Called by SoftReset_ThreadMain (//@src/62E0.c).
 * pj64 (Dec 20 hunt on a382167): hit in scene "soft reset prenmi", called from SoftReset_ThreadMain+0x78. */
s32 func_80001FE4(void) {
    return (s32)DW.applied.c;
}

/* Returns the TV refresh rate: 50 for PAL (osTvType 0), else 60. */
s32 Display_GetRefreshRate(void) { extern s32 osTvType; return osTvType == 0 ? 0x32 : 0x3C; }

/*
 * Returns the u8 field D_800AA9E0.unk_A8B.
 * Called by StageContext_Activate, StageContext_Deactivate, BgStage_AdvanceFrame and StageLoader_RunFrames (//@src/8470.c) and Battle_UpdateTimers
 * (//@src/fragments/battle_engine/fragment79_3A4250.c).
 * PC port note (xcheck.c): this value is the retrace count of the last game frame, 2 on the port.
 */
u8 func_80002014(void) {
    return DW.retraces;
}

void Display_ApplyPendingVideoMode(void) { Vi_SelectMode((s8)DW.applied.b[1], (s8)DW.applied.b[2]); }

/* Returns 1 when the display thread can take a new frame (always, while no
 * display list is pending). StageLoader_WaitForRetrace spins on it. Same as
 * Stadium 1's Display_IsFrameReady. */
// Whether the display has finished the last display list. The game waits for this before it frees or reuses memory
// that list read (the Academy Library frees its zoomed background picture and loads the list's cells over it; the
// Pokedex, the Lab and the stage loader do the same).
s32 Display_IsFrameReady(void) {
    s32 ready = 1;
    if ((DW.pending.dl != NULL) != 0) ready = DW.task.queue.validCount > 0;
    // PORT: with smooth motion, in-between pictures of that list are still drawn later, after the game has changed the
    // memory: one of them drew the Library's half-overwritten background into a frame buffer, and the pages after it
    // only draw over that background, so the noise flickered on every other picture. The game is about to change
    // memory a display list reads: no more in-between pictures of the older lists.
    if (ready) Port_InterpMapsChanged();
    return ready;
}

extern s32 D_800871D0;
void Display_EnableBlackout(void) {
    D_800871D0 = 1;
}

/* Clears D_800871D0, the flag the VI swap path above tests (dp_intro.c, after Vi_SelectMode): while it is nonzero
 * each swap calls osViBlack(1) and osViSetYScale(1.0), so the screen stays black; when 0 it calls osViBlack(0) and
 * restores the Y scale. Display_EnableBlackout (same file) sets it to 1. No caller found in code or data statically. */
void Display_DisableBlackout(void) {
    D_800871D0 = 0;
}

/* Returns the VI Y scale D_800AA9E0.unk_A8C (1.0, or D_800A17F0 after Vi_SelectMode on a PAL console). The crash
 * screen reapplies it with osViSetYScale. Operation fully determined by the body. */
f32 Display_GetViYScale(void) {
    return D_800AB46C;
}
