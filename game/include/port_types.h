/* PORT: host types for N64 records that several files share and that hold pointers. The decomp spells them as
 * byte offsets and s32 words, which only works with 32-bit pointers. */
#ifndef PORT_TYPES_H
#define PORT_TYPES_H

#include <stdint.h>

/* A frame for the display worker (game/src/dp_intro.c: Display_QueueFramebufferRequest) */
typedef struct DisplayFrameRequest {
    /* 0x0 */ u8 b[4];     // buffer mode, video mode A, video mode B, buffer index
    /* 0x4 */ void *dl;    // display list (data_ptr of the task)
    /* 0x8 */ u32 dlSize;
    /* 0xC */ uintptr_t c; // frame id, or the framebuffer (struct FramebufferInfo *) in the crash-screen request
} DisplayFrameRequest;

/* The stage context (game/src/8470.c, StageContext_Allocate): 0x24 bytes on the N64, the images are pointers */
typedef struct StageContextRecord {
    /* 0x00 */ s16 width, height, left, right, top, bottom;
    /* 0x0C */ s8 resolution, mode, imageCount, depthFlag, type;
    /* 0x11 */ u8 fadeMode, duration, progress;
    /* 0x14 */ u16 clearColor;
    /* 0x16 */ s8 currentImage, status;
    /* 0x18 */ void *images[3];
} StageContextRecord;

/* A request for the storage thread (game/src/7140.c): ROM, SRAM and flash transfers. 0x2C bytes on the N64. */
typedef struct StorageRequest {
    /* 0x00 */ u8 command; // 0xF0 ROM read, 0xF2/0xF3 SRAM read/write, 0xF4 ROM write, 0xF5/0xF6 flash read/write
    /* 0x01 */ u8 pad01[0x1B];
    /* 0x1C */ u32 devAddr;
    /* 0x20 */ void *dramAddr;
    /* 0x24 */ s32 size;
    /* 0x28 */ OSMesgQueue *replyQueue;
} StorageRequest;
s32 Dma_QueueRomRead(s32 arg0, void *dram, uintptr_t devAddr, s32 size, OSMesgQueue *reply, s32 jam);
s32 Storage_QueueRomWrite(void *dram, uintptr_t devAddr, s32 size, OSMesgQueue *reply, s32 jam);
s32 Storage_QueueSramTransfer(s32 write, void *dram, uintptr_t devAddr, s32 size, OSMesgQueue *reply, s32 jam);
s32 Storage_QueueFlashTransfer(s32 write, void *dram, s16 page, OSMesgQueue *reply, s32 jam);
void *Util_Malloc(s32 size);
void Util_Free(void *arg0); // PORT: as defined in src/3E40.c

/* game/src/8470.c and game/src/dp_intro.c */
StageContextRecord *StageContext_Allocate(s8 resolution, s8 mode, s8 imageCount, s8 depthFlag, s8 type, s32 allocate);
void StageContext_Activate(void *context);
void *StageContext_GetCurrent(void);
void *StageContext_GetCurrentImage(void);
void Display_QueueFramebufferRequest(void *request);
void *GfxImage_Allocate(s32 fmt, s32 size, s32 width, s32 height, s32 side);

/* src/port/stubs.c: whether the sound engine runs (PORT_AUDIO=1; off until it is ported) */
int Port_AudioEnabled(void);
void Port_SpinWait(void); // PORT: lets other threads run during a busy wait (src/port/os_devices.cpp)

/* src/port/xcheck.c: battle cross-check hooks against ares (PORT_XCHECK_RNG, PORT_XCHECK_MOVES1/2, PORT_XCHECK_HIT,
   PORT_SYNC events) */
void Port_XcheckBattleStart(void);
void Port_XcheckBattleEnd(unsigned winner);
unsigned int Port_XcheckOsGetCount(int fn, const char *name, unsigned int count);
int Port_XcheckForcingRandom(void);
unsigned int Port_XcheckRandomRange(unsigned int stream, unsigned int n);
void Port_XcheckFragmentMapped(unsigned int id);
void Port_XcheckApplyMoves(u8 *const teams[2]);
void Port_XcheckMoveStart(int side1);
void Port_XcheckCastRoll(void);
void Port_XcheckPartyRoll(void);
// IDO converts a u32 to f32 as cvt.s.w of the signed word, then add.s 2^32 when it was negative: two roundings, so
// ~16% of values >= 2^31 come out one ulp off a host's correctly rounded (f32)u32. The resident LCG's draws
// (Math_NextLcg() / 4294967296.0f) go through it, and mini-game physics drifts from ares without it.
static inline float Port_IdoU32ToF32(unsigned int x) {
    float f = (float)(int)x;
    return (int)x < 0 ? f + 4294967296.0f : f;
}
void Port_XcheckMoveCommand(unsigned int move);
void Port_XcheckAnimationRecord(int side1, int index);
void Port_XcheckCamera(unsigned int side, const float* fovy, const float* eye, const float* at);
void Port_XcheckModel(int id, unsigned int flags, unsigned int frame, const short* rotation, const float* position, const float* scale);
void Port_XcheckCommandStart(void);
unsigned int Port_XcheckAccuracyRoll(unsigned int roll);
unsigned int Port_XcheckCriticalRoll(unsigned int roll);
unsigned int Port_XcheckProtectRoll(unsigned int roll);
unsigned int Port_XcheckRoll(unsigned int roll);
unsigned int Port_XcheckEffectRoll(unsigned int roll);


/* game/src/4420.c: ROM archives (a 0x10-byte header and 0x10-byte file entries) and the loaders */
void *BinArchive_Open(void *romStart, void *romEnd, s32 mode, s32 noCache);
void BinArchive_Free(void *archive);
void *BinArchive_GetFile(void *archive, s32 file_number);
void *func_80004B78(void *poolState, void *archive, s32 file_number);
void *BinArchive_GetCachedFile(void *archive, s32 file_number);
u32 Port_PtrToHandle(void *p);
void *Port_HandleToPtr(u32 h);
void Port_FixPersHeader(void *h);
void Port_FixPresJpegHeader(void *h);


/* game/src/4CC20.c: the resource manager (text, textures, images, icons and model archives) */
void *ResourceManager_Init(u16 flags);
void *BinArchive_GetLoadedFile(void *archive, s32 file_number);
void *ResourceManager_LoadFile(void *archive, s32 file_number, s32 useCache);
s32 ResourceManager_FreeFile(void *archive, s32 file_number);
void *func_8004C4A4(void);
s32 func_8004C54C(s32 index, const void *string);
// The model asset's animation bank (src/3FBE0.c): the decomp called the asset's getter at N64 +0x2C
void *Port_ModelAnimationBank(void *asset, s32 arg); // a SceneAnimationBank *
void Model_SetAnimationBlob(void *node, void *blob); // PORT: stores a model blob in a type 0xE node (ModelLibrary_BuildModel)
void *Text_GetString(s32 file, s32 entry);
void *ResourceManager_GetTexture(s32 file, s32 entry);
void *ResourceManager_LoadImage(s32 file);


/* src/port/os_devices.cpp: a big-endian word of the loaded ROM (for the game's direct cartridge reads) */
u32 port_rom_read_u32(u32 off);


/* game/src/57C0.c: the scheduler's task and client state (N64: D_800CD020 + 0xA08..0xA38, D_800CDA28..D_800CDA58) */
typedef struct SchedState {
    /* 0xA08 */ OSTime lastRetrace;           // D_800CDA28
    /* 0xA10 */ struct S1_unk_D_800AA660 *clients; // D_800CDA30, linked through nextClient
    /* 0xA14 */ void *running;                // D_800CDA34: the task on the RSP
    /* 0xA18 */ void *audioTask;
    /* 0xA1C */ void *gfxTask;
    /* 0xA20 */ void *nextAudioTask;
    /* 0xA24 */ void *nextGfxTask;
    /* 0xA28 */ s32 unkA28;
    /* 0xA2C */ s32 unkA2C;
    /* 0xA30 */ s32 unkA30;
    /* 0xA34 */ u32 retraceCount;             // D_800CDA34 + 0x20 (read by fragments 40 and 41)
    /* 0xA38 */ s16 shutdownCounter;          // D_800CDA58: counts up after a pre-NMI
} SchedState;
extern SchedState gSched;

/* game/src/4F800.c + fragment gb_tower_emulator: the GB Tower thread blocks (N64: D_801281B0 0x2210 bytes,
 * D_801281B4 0x21E0 bytes). The head is the scheduler client (57C0.c S1_unk_D_800AA660's first fields), then the
 * N64 thread stack. PORT: host pointers; the scheduler only touches the head. */
typedef struct GbAudioClient {
    /* 0x0000 */ OSThread thread;
    /* 0x01B0 */ OSMesg clientMesgs[4];
    /* 0x01C0 */ OSMesgQueue clientQueue;
    /* 0x01D8 */ struct S1_unk_D_800AA660 *nextClient;
    /* 0x01DC */ s32 eventFilter;
    /* 0x01E0 */ u8 stack[0x2000];
} GbAudioClient; // size = 0x21E0 on the N64

typedef struct GbEmuClient {
    /* 0x0000 */ OSThread thread;
    /* 0x01B0 */ OSMesg clientMesgs[4];
    /* 0x01C0 */ OSMesgQueue clientQueue;
    /* 0x01D8 */ struct S1_unk_D_800AA660 *nextClient;
    /* 0x01DC */ s32 eventFilter;
    /* 0x01E0 */ u8 stack[0x2000];
    /* 0x21E0 */ OSMesg exitMesg;
    /* 0x21E4 */ OSMesgQueue queue; // carries the fragment id to load on exit (0 = back to the menu)
    /* 0x21FC */ u8 *font1;
    /* 0x2200 */ u8 *font2;
    /* 0x2204 */ u16 (*partyIcons)[6][0x640];
    /* 0x2208 */ s16 buttonBindings; // launch parameters: 8 bytes copied in by GbTower_Start, out by GbTower_Stop
    /* 0x220A */ u8 unk_220A;
    /* 0x220B */ u8 unk_220B;
    /* 0x220C */ u8 unk_220C;
    /* 0x220D */ u8 unk_220D[3];
} GbEmuClient; // size = 0x2210 on the N64
#define GB_EMU_CLIENT_LAUNCH_SIZE 8


/* game/src/78D0.c: the frame's display list buffers */
Gfx *Gfx_AllocDisplayList(s32 arg0); // PORT: as defined in src/78D0.c
void Gfx_GetDisplayListRange(void **start, s32 *size);

s32 Texture_DrawFlipped(s32 x, s32 y, void *texture, s32 align, s32 flags, s32 arg5);
s32 Texture_Draw(s32 a0, s32 a1, void *a2, s32 a3, s32 a4); // PORT: as defined in src/4CC20.c
void func_8004D1C4(s32 x, s32 y, s32 w, s32 h, void *texture, s32 align, s32 arg6);

/* game/src/4420.c: EEPROM block transfers (arg0 is the buffer) */
s32 Flash_TransferPages(u8 *buffer, s32 block, s32 count, s32 write);

/* game/src/3FBE0.c, 3EA20.c, 41B60.c and 6DEC0.c: the model object and its scene load context are host pointers.
 * The decomp passes both as s32 in most callers; the types are 229E0.h's S1_unk_D_86002F58_004_000 and
 * SceneLoadContext. */
struct S1_unk_D_86002F58_004_000;
/* PORT: the players' highlight of the mini-game shared library (MinigamePlayerGlow, fragment64_shared.h) */
struct MinigamePlayerGlow;
void func_87F0D48C(struct MinigamePlayerGlow *arg0, u8 *session, void *graph);
void func_87F0D5B8(struct MinigamePlayerGlow *arg0);
void func_87F0D600(struct MinigamePlayerGlow *arg0, s32 player, s32 x, s32 y, f32 scaleX, f32 scaleY);
void func_87F0DB3C(struct MinigamePlayerGlow *arg0, s32 player, void *source);
struct SceneLoadContext;
void ModelRenderer_AttachDisplayObject(struct S1_unk_D_86002F58_004_000 *arg0);
void ModelRenderer_AttachDisplayObjectTo(struct S1_unk_D_86002F58_004_000 *arg0, void *arg1);
void ModelRenderer_ClearDisplayObject(void *arg0);
void Model_SetFogBlendColor(void *arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4);
void Model_SetFogBlendColorAlt(void *arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4);
s32 ModelAnim_SetResourceAnimation(struct SceneLoadContext *resource, u8 *object, s32 animation);
s32 ModelAnim_SetEventTrack(void *arg0, s32 arg1);
s16 ModelAnim_BindEventTrack(struct S1_unk_D_86002F58_004_000 *arg0, s16 arg1, uintptr_t arg2);
void func_8006D430(void *arg0);
void func_80041FA0(struct SceneLoadContext *arg0, u16 arg1, Func80041FA0State arg2);
s32 SceneLoader_RequestModelLoad(struct SceneLoadContext *arg0, u16 arg1, Func80041FA0State arg2, s32 arg3);
s32 SceneLoader_RequestResourceListLoad(struct SceneLoadContext *arg0, intptr_t arg1, void *arg2); // PORT: arg1 may be a pointer (was s32)
s32 SceneLoader_RequestAnimationLoad(struct SceneLoadContext *arg0, s32 arg1, u16 arg2, u16 arg3);
s32 SceneLoader_RequestImageLoad(struct SceneLoadContext *arg0, s32 arg1);
s32 SceneLoader_PollModelLoad(struct SceneLoadContext *arg0);
s32 SceneLoader_PollResourceListLoad(struct SceneLoadContext *arg0);
// PORT: the first geometry of a load context's model (the decomp's *(*(ctx + 0x38) + 8)), for callers that see
// SceneLoadContext only as an incomplete type (fragment79's battle actors); game/src/41B60.c
void *PokeIcon_GetLoadedGeometry(struct SceneLoadContext *context);
s32 SceneLoader_PollAnimationLoad(struct SceneLoadContext *arg0);
s32 SceneLoader_PollImageLoad(struct SceneLoadContext *arg0);
s32 SceneLoader_WaitModelLoad(struct SceneLoadContext *arg0);
void PokeIcon_WaitBackgroundLoad(struct SceneLoadContext *arg0);
// A request to load a model's background resource list (fragment79's sMoveResourceRequest). PORT: source (the s16 id list)
// and background (the output table, later the loaded background) hold pointers (were s32 at N64 offsets 8 / 0xC).
typedef struct SceneBackgroundRequest {
    /* 0x00 */ u8 *context; // a SceneLoadContext
    /* 0x04 */ u8 flags;
    /* 0x05 */ u8 unknown05[3];
    /* 0x08 */ intptr_t source;
    /* 0x0C */ void *background;
} SceneBackgroundRequest; // N64 size 0x10
void SceneLoader_WaitAnimationLoad(struct SceneLoadContext *arg0);
void SceneLoader_WaitImageLoad(struct SceneLoadContext *arg0);
s32 func_80042A64(struct SceneLoadContext *arg0);
u8 *func_800429D8(struct SceneLoadContext *arg0, s32 arg1);
struct S1_BinArchive;
struct S1_BinArchiveFile4420;
void *Fragment_LoadResourceFromRomRange(void *pool, void *destination, u32 start, u32 end, u8 *buffer, s32 capacity);
void *BinArchive_LoadEntryFromRom(void *arg0, void *arg1, struct S1_BinArchive *arg2, struct S1_BinArchiveFile4420 *arg3, u8 *arg4, s32 arg5);
void *BinArchive_LoadFileToPool(void *arg0, void *arg1, void *arg2, s32 arg3, u8 *arg4, s32 arg5);
s32 Port_FragmentSlotOf(void *image, s32 fallback);
// Loads a fragment and calls its entry. arg3/arg4 are pointer-wide: entries receive pointers in them, and the decomp's
// per-file declarations (u32/s32 arguments) truncated those.
// The rules record of set arg0 (71E10.c); NULL outside 0..14.
struct BattleRules *BattleRules_GetPreset(s32 arg0);
s32 Fragment_LoadAndCall(s32 slot, void *romStart, void *romEnd, uintptr_t arg3, uintptr_t arg4);

// PORT: data the code reaches only through raw 32-bit words (the battle effect scripts point at their descriptor
// trees), lifted as a C type: PORT_LIFT_TYPE(T) once in a header, then PORT_LIFT_AS(addr, T) gives the host copy of the
// N64 data at addr converted as T, pointers inside followed as their pointee types (tools/lift/gen_lift.py emits
// gLiftTypeOf_T for each probe; src/port/data_lift.c Lift_ResolveAs). NULL for address 0.
void *Lift_ResolveAs(u32 addr, int type);
#define PORT_LIFT_TYPE(T) extern T gLiftTypeProbe_##T; extern const s32 gLiftTypeOf_##T
#define PORT_LIFT_AS(addr, T) ((T *)Lift_ResolveAs((u32)(addr), gLiftTypeOf_##T))

// The minigame model slot pool (fragment64_324FB0.c; types in fragment64_shared.h), declared once with host types
struct F2684State;
struct MinigameModelSlot;
void func_87F0252C(void *arg0, struct F2684State *arg1, struct MinigameModelSlot *arg2, s32 arg3);
void func_87F024F4(struct F2684State *arg0, struct MinigameModelSlot *arg1, s32 arg2);
struct MinigameModelSlot *func_87F025B8(struct F2684State *arg0, void (*arg1)(void));
void func_87F02684(struct F2684State *arg0);
void func_87F026E8(struct F2684State *state, struct MinigameModelSlot *item);
void func_87F0277C(void *arg0);
void func_87F023B0(void *arg0, struct F2684State *arg1);

#endif // PORT_TYPES_H
