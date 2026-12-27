#ifndef _FRAGMENT17_H_
#define _FRAGMENT17_H_

#include "global.h"

typedef struct AreaSelectAnimKeys {
    /* 0x0 */ s16 unk_0;
    /* 0x2 */ s16 count;
    /* 0x4 */ s16 *keys;
} AreaSelectAnimKeys; // size = 0x8

typedef struct AreaSelectContext {
    /* 0x00 */ s32 selectedArea;
    /* 0x04 */ u8 *backdrop; // PORT: a pointer, ResourceManager_LoadImage(6) (was s32: the main menu backdrop drew from a truncated address)
    /* 0x08 */ u8 *maikoLayout;
    /* 0x0C */ u8 *gbCheckLayout;
    /* 0x10 */ u8 *mainUiLayout;
    /* 0x14 */ u8 *messageUiLayout;
    /* 0x18 */ u8 *subMenuUiLayout;
    /* 0x1C */ void *maikoUiTree;
    /* 0x20 */ void *outputCtx;
    /* 0x24 */ s16 resumeSuspendFlag;
    /* 0x26 */ s16 unk_26; // PORT: sMaikoSlideOutFlag on the N64 (AreaSelect_InitContext clears 0x28 bytes; func_822087xx sets it)
} AreaSelectContext; // PORT: sAreaSelectContext (fragment17_10F9E0.c sSlideState)

typedef struct AreaSelectGbParticle {
    s16 unk0;
    s16 unk2;
    f32 unk4;
    s16 unk8;
    s16 unkA;
} AreaSelectGbParticle;

typedef struct AreaSelectGbGlowRecord {
    s16 active;
    s16 unk02;
    u16 flags;
    s16 unk06;
    s16 unk08;
    s16 unk0A;
    s32 unk0C;
    f32 unk10;
    f32 unk14;
    s16 x;
    s16 y;
    s16 dx;
    s16 dy;
} AreaSelectGbGlowRecord;

typedef struct AreaSelectTextureHeaderShort {
    u16 width;
    u16 height;
    u8 format;
    u8 size;
} AreaSelectTextureHeaderShort;

typedef struct AreaSelectGbPortEntry {
    /* 0x00 */ u8 saveState; // func_8005D8CC(port)
    /* 0x01 */ u8 gameId; // func_8005D92C(port): 1..4=Gen 1, 5..6=Gold/Silver, 7=Crystal
    /* 0x02 */ u8 partyCount; // func_8005D948(port)
    /* 0x03 */ u8 savedAtPokemonCenter; // func_8005DDD4(port)
    /* 0x04 */ u8 connected; // bit `port` of func_800060E8's controller bits
    /* 0x05 */ u8 status; // AreaSelect_GetGbPortStatus(entry)
    /* 0x06 */ u16 trainerId; // first halfword of GbSave_GetTrainerIdAndName's buffer
    /* 0x08 */ s8 name[12]; // trainer name string after ID
} AreaSelectGbPortEntry;

typedef struct { u8 pad[4]; } F82201960_Blob;

typedef struct { s16 x; s16 y; s16 w; s16 h; } F82201C70_Rect;

typedef struct { s16 mode; s16 flags; F82201C70_Rect current; F82201C70_Rect saved; s16 k0; s16 k1; s16 k2; s16 k3; Vec2s currentPair; Vec2s savedPair; s16 z0; s16 z1; } F82201C70_State;

// PORT: the window node is a UI panel node (4EE50.h): rect = node.x..height, pair = fillWidth/fillHeight. The decomp's
// N64-offset overlay (pad00[8], rect, pad10[0x18], pair) does not fit the host UiNode, whose pointers are 8 bytes.
#include "4EE50.h"
#include "229E0.h" // PORT: S1_unk_D_86002F58_004_000

// PORT: the render-target image of each of the three 24-byte sGatePanelStates records (the N64 keeps its address in the
// record's word at +4); C-owned so it holds a host pointer. Defined in fragment17_1162A0.c.
extern GfxImage *gFragment17PanelImages[3];
typedef UiPanelNode F82201C70_Input;

typedef struct { Vec2s origin; s16 w; s16 h; } F82201C70_NestedRect;

typedef struct { s16 mode; s16 flags; F82201C70_NestedRect current; F82201C70_NestedRect saved; s16 k0; s16 k1; s16 k2; s16 k3; Vec2s currentPair; Vec2s savedPair; s16 z0; s16 z1; } F82201C70_NestedState;

typedef struct { u8 c[4]; } F17ColorWord2E0C;

typedef struct F82202FC8_Record { u8 pad0[5]; u8 type; u8 pad6[2]; u8 payload[12]; } F82202FC8_Record;

typedef struct { s16 f0; s16 f2; } E368;

typedef struct { u8 pad[0x36]; s16 f36; s16 f38; s16 f3A; } E378;

typedef struct AreaSelectTransitionState {
    s16 state;
    s16 unk_02;
} AreaSelectTransitionState;

typedef struct F17TransitionRecord {
    s16 unk_00;
    AreaSelectTransitionState transition;
    u16 unk_06;
    s16 unk_08;
    u8 unk_0A[0xA];
    f32 unk_14;
    f32 unk_18;
    s16 unk_1C;
    s16 unk_1E;
    s16 unk_20;
    s16 unk_22;
    s16 unk_24; // PORT: sCursorLerpStart (the static is 0x28 bytes: sCursorModels follows)
    s16 unk_26; // PORT: D_822106D6
} F17TransitionRecord;
extern F17TransitionRecord sCursorState; // PORT: fragment17_118870.c; was the lifted sCursorStateAlias..D_822106D7

typedef struct { s16 a; s16 b; } Pair16_b2;

typedef struct { s32 unk_0; } unk_func_82205E04_word;

typedef union unk_func_822061A8_color {
    u32 word;
    struct {
        u8 r;
        u8 g;
        u8 b;
        u8 a;
    } rgba;
} unk_func_822061A8_color;

typedef struct AreaSelectSceneHeader {
    /* 0x00 */ s16 unk_00;
    /* 0x02 */ u16 flags; // bit 0 is tested by AreaSelect_GateNodeCb and AreaSelect_DrawScene
    /* 0x04 */ s16 unk_04;
    /* 0x08 */ void *unk_08;
} AreaSelectSceneHeader; // size = 0xC

typedef struct AreaSelectMobileUnlockFlags {
    /* 0x00 */ s32 unk_00; // sMobileStadiumVisible, tested by AreaSelect_MobileIconNodeCb
    /* 0x04 */ u8 *unk_04; // PORT: a pointer, ResourceManager_LoadImage(6) (was s32: the main menu backdrop drew from a truncated address)
} AreaSelectMobileUnlockFlags; // size = 0x8

extern unk_func_80050528 gFragment17ImageCursors[6]; // PORT: sSubMenuIconCursor0..sSubMenuIconCursor5 (fragment17_port_globals.c)

typedef struct AreaSelectClipRect {
    s16 x;
    s16 y;
    s16 width;
    s16 height;
} AreaSelectClipRect;

typedef struct AreaSelectClipBuffer {
    s16 count;
    AreaSelectClipRect rectangles[100];
} AreaSelectClipBuffer;

typedef struct AreaSelectFadeRenderState {
    u8 *resource; // PORT: ResourceManager_LoadImage(7), the backdrop image the fade draws (was s32: truncated)
    s16 alpha;
    s16 timer;
    s16 countdown;
    s16 active_buffer;
    AreaSelectClipBuffer buffers[2];
} AreaSelectFadeRenderState;

typedef struct AreaSelectChoiceEntry {
    /* 0x00 */ s32 enabled;
    /* 0x04 */ s32 isGate;
    /* 0x08 */ s32 flipCursor;
    /* 0x0C */ Vec2s cursorPos;
    /* 0x10 */ Vec2s exitOffset;
    /* 0x14 */ s16 upNeighbor;
    /* 0x16 */ s16 downNeighbor;
    /* 0x18 */ s16 leftNeighbor;
    /* 0x1A */ s16 rightNeighbor;
} AreaSelectChoiceEntry; // size = 0x1C
// PORT: the six choice records run from sAreaCursorEntries on over D_8220DF10 and D_8220DF64, which the data lifter keeps
// apart (the decomp sizes sAreaCursorEntries as one record). Read them from fragment17's loaded image, where they are
// contiguous: every field after enabled stays big-endian there (read with Port_ReadBE16/32), and AreaSelect_InitCursor sets every enabled word
// natively before it is read.
#define sAreaCursorEntries ((AreaSelectChoiceEntry *)Memmap_GetFragmentVaddr(0x8220DEF4))

typedef struct AreaSelectTextureHeader {
    u16 width;
    u16 height;
    u8 format;
    u8 size;
    u8 unk_06[2];
} AreaSelectTextureHeader;

typedef struct AreaSelectTextureRecord {
    S1_unk_D_86002F58_004_000 model; // PORT: the model object itself (was u8[360], its N64 size)
    void *layout;
    AreaSelectTextureHeader *texture;
    s16 tile_count;
    s16 tile_height;
} AreaSelectTextureRecord;

typedef s32 (*Fragment17NodeCallback)(s32, void *);

typedef struct unk_func_8220AC64_pair { s16 unk_00; s16 unk_02; } unk_func_8220AC64_pair;

typedef struct AreaSelectCursorModelRecord {
    S1_unk_D_86002F58_004_000 model; // PORT: the model object itself (was u8[360], its N64 size)
    void *layout;
    void *unk_16C; // PORT: a texture (was u8[4]); the N64 names it sCursorShadowTexture and sCursorSpriteTexture for entries 0 and 1
} AreaSelectCursorModelRecord;

typedef struct AreaSelectBurstParticle {
    /* 0x00 */ f32 center_x;
    /* 0x04 */ f32 center_y;
    /* 0x08 */ f32 scale_x;
    /* 0x0C */ f32 scale_y;
    /* 0x10 */ f32 vel_x;
    /* 0x14 */ f32 vel_y;
} AreaSelectBurstParticle; // size = 0x18

typedef struct AreaSelectConfirmBurstHeader {
    /* 0x00 */ s16 state;
    /* 0x02 */ s16 unk_02;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
} AreaSelectConfirmBurstHeader; // size = 0x8

// The star-glint burst that plays when the cursor flies into the chosen painting (AreaSelect_StartConfirmBurst starts it,
// AreaSelect_DrawConfirmBurst draws it with texture file 0x93 entry 0, the six-pointed star glint). On the N64 this is the block at
// 0x822109C0 (sConfirmBurstState header, sConfirmBurstAlpha alpha, sConfirmBurstPrimColor/CF colours, sConfirmBurstTexture texture, sConfirmBurstParticles glints).
// PORT: one C-owned object (fragment17_11A7F0.c). The decomp's file-static header and the lifted symbols the draw code
// read were two copies, so the burst started in one and was never drawn from the other. Offsets are the N64's; the
// texture pointer lives in sConfirmBurstTexture (C-owned) instead of at 0x14.
typedef struct F17GlintBurst {
    /* 0x00 */ AreaSelectConfirmBurstHeader header;
    /* 0x08 */ s16 alpha;
    /* 0x0A */ u8 unk_0A[2];
    /* 0x0C */ u8 color[3];
    /* 0x0F */ u8 color2[3];
    /* 0x12 */ u8 unk_12[6]; // 0x14 held the texture on the N64
    /* 0x18 */ AreaSelectBurstParticle glints[16];
} F17GlintBurst;

typedef struct AreaSelectSuspendPromptHeader {
    s16 state;
    s16 unk_02;
    s16 unk_04;
} AreaSelectSuspendPromptHeader;

typedef struct AreaSelectLandingEffectSlot {
    s16 state;
    s16 counter;
    s16 unk_04;
    s16 unk_06;
    void *resource; // PORT: a texture (was s32; ResourceManager_GetTexture)
    s16 unk_0C;
    s16 unk_0E;
    f32 unk_10;
    f32 unk_14;
} AreaSelectLandingEffectSlot;

typedef struct AreaSelectLandingEffectPool {
    u32 unk_00;
    AreaSelectLandingEffectSlot slots[8];
} AreaSelectLandingEffectPool; // PORT: sLandingEffectPool (fragment17_11B210.c sSlotPool)

typedef struct AreaSelectLandingEffectFrame {
    s16 resource_id;
    s16 unk_02;
    f32 unk_04;
    f32 unk_08;
} AreaSelectLandingEffectFrame;

typedef struct AreaSelectSuspendPanel {
    s16 mode;
    s16 state;
    s16 counter;
    Vec2s size;
    Vec2s offset;
    Vec2s startOffset;
    Vec2s pos;
} AreaSelectSuspendPanel;

typedef struct AreaSelectSuspendPromptPrefix {
    s16 enabled;
    s16 state;
    s16 counter;
    s16 selected_panel;
    s16 result;
    s16 selection;
    s16 secondary_selection;
} AreaSelectSuspendPromptPrefix;

// The main menu's suspended-battle prompt (N64 0x82210C30, bss). Keeps the N64 offsets: AreaSelect_UpdateSuspendPrompt and
// AreaSelect_DrawSuspendPrompt walk the panels as raw record + 0x14 + i * 0x16.
typedef struct Fragment17SuspendPrompt {
    /* 0x00 */ AreaSelectSuspendPromptPrefix menu;
    /* 0x0E */ s16 pad_0E;
    /* 0x10 */ u8 pad_10[4]; // sSuspendBattleData on the N64; C-owned on its own (a host pointer)
    /* 0x14 */ AreaSelectSuspendPanel panels[2];
} Fragment17SuspendPrompt; // 0x40

/* Function prototypes */
s32 AreaSelect_MaikoSlideNodeCb(s32 arg0, void *arg1);
s32 AreaSelect_MaikoFaceAnimNodeCb(s32 arg0, void *arg1);
s32 AreaSelect_GetExitCode(void);
s32 AreaSelect_Main(u32 arg0, intptr_t arg1); // PORT: returns the choice
s32 AreaSelect_GetGen1GlowColor(u8 *arg0, u16 arg1);
s32 AreaSelect_FindFreeGbParticleSlot(void *arg0);
void AreaSelect_InitGbParticle(AreaSelectGbParticle *arg0, s32 arg1, s32 arg2);
void AreaSelect_UpdateGbParticles(u8 *arg0);
void AreaSelect_ClearGbParticles(u8* arg0);
s32 AreaSelect_AreGbParticlesFinished(void);
void AreaSelect_InitGbGlowSystem(void);
s32 AreaSelect_IsGen1GameId(s32 a0);
void AreaSelect_StartGbBurstGlow(u8 *arg0, u8 arg1);
void AreaSelect_DrawGbGlowHalo(s32 arg0, s32 arg1, f32 arg2, s32 arg3, s32 arg4);
void AreaSelect_DrawGbGlowEffect(AreaSelectGbGlowRecord *arg0);
void AreaSelect_SetBgClipRect(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
s32 AreaSelect_GetGbPortStatus(u8 *arg0);
s32 AreaSelect_IsGbPortVisible(void *arg0);
s32 AreaSelect_ScanGbPorts(void);
void AreaSelect_UpdatePortAnimIdle(u8* arg0);
s32 AreaSelect_StartCartArcAnim(s16 *arg0);
void AreaSelect_UpdateCartArcAnim(u8 *arg0);
void AreaSelect_UpdatePortAnimBob(u8 *arg0);
s32 AreaSelect_AreAllPortAnimsDone(void);
void AreaSelect_InitWindowMorph(F82201C70_State *arg0, F82201C70_Input *arg1);
s32 AreaSelect_StartWindowMorph(void *arg0);
s32 AreaSelect_UpdateWindowMorph(u8 *arg0);
s32 AreaSelect_GetLeftCartSpriteIdx(s32 arg0);
s32 AreaSelect_GetCartSpriteIdx(s32 arg0, s32 arg1);
s32 AreaSelect_MessageWindowNodeCb(s32 arg0, F82201C70_Input *arg1);
void AreaSelect_DrawPortErrorTexts(void);
void AreaSelect_InitGbCheckIntro(void);
s32 AreaSelect_UpdateGbCheckIntro(void);
s32 AreaSelect_PollGbCheckInput(void);
void AreaSelect_StartGbCheckExit(void);
void AreaSelect_StartGbCheckCancel(void);
void AreaSelect_RunGbCheckLoop(void);
void AreaSelect_InitMessageWindowAnim(s16 *arg0);
void AreaSelect_UpdateMessageWindowAnim(void);
void AreaSelect_DrawMessageAndSubmenu(void);
void AreaSelect_ResetMobileFlashState(s16 *arg0);
void AreaSelect_StartMobileFlash(void);
s32 AreaSelect_CalcStripHeight(s32 arg0, s32 arg1);
s32 AreaSelect_DivCeil(s32 arg0, s32 arg1);
void AreaSelect_RenderGateTexture(s32 arg0);
s32 AreaSelect_OptionTextColorCb(s32 mode, void *node);
s32 AreaSelect_GateNodeCb(s32 arg0, u8 *arg1);
s32 AreaSelect_SubmenuPageNodeCb(s32 arg0, void *arg1);
s32 AreaSelect_PlayerModeIconNodeCb(s32 arg0, void *arg1);
void AreaSelect_MobileIconNodeCb(s32 arg0, void *arg1);
void AreaSelect_MobileFlashNodeCb(s32 arg0, void *arg1); // PORT: a UI callback (the node was left in a1)
void AreaSelect_InitFadeState(void);
s32 AreaSelect_StepBackdropFade(void);
s32 AreaSelect_CalcTextureStripHeight(s32 arg0);
s32 AreaSelect_SlowkingPartGeoCb(s32 mode, void *node);
s32 AreaSelect_MarillPartDrawCb(s32 mode, void *node);
s32 AreaSelect_SentretPartGeoCb(s32 mode, void *node);
s32 AreaSelect_SentretPartDrawCb(s32 mode, void *node);
void AreaSelect_DrawScene(void);
s32 AreaSelect_UpdateFadeIn(void);
s32 AreaSelect_UpdateBattleNowSubMenu(void);
s32 AreaSelect_PollSuspendPromptResult(void);
s32 AreaSelect_UpdateExitDelay(void);
s32 AreaSelect_StepStateMachine(s32 arg0);
void AreaSelect_RunMainLoop(void);
s32 AreaSelect_InitCursorModel(void *arg0);
void AreaSelect_MoveCursorSelection(s32 arg0);
f32 AreaSelect_CalcComplementScale(f32 arg0);
void AreaSelect_UpdateCursorDropIn(void);
void AreaSelect_UpdateCursorBounceRecover(void);
void AreaSelect_UpdateCursorIdle(void);
void AreaSelect_UpdateCursorMove(void);
void AreaSelect_UpdateCursorConfirmWindUp(void);
void AreaSelect_UpdateCursorConfirmEnter(void);
void AreaSelect_UpdateCursorHidden(void);
s32 AreaSelect_StepCursorState(void);
s32 AreaSelect_UpdateCursorShadowTransform(void *arg0);
s32 AreaSelect_UpdateCursorSpriteTransform(void *arg0);
s32 AreaSelect_CursorGeoCb(s32 arg0, void *arg1);
s32 AreaSelect_CursorShadowDrawCb(s32 arg0, s32 arg1);
s32 AreaSelect_CursorSpriteDrawCb(s32 arg0, s32 arg1);
s32 AreaSelect_StartCursorDropIn(void);
s32 AreaSelect_StartCursorConfirm(void);
void AreaSelect_ClearCursorResult(void);
s32 AreaSelect_GetCursorResult(void);
s32 AreaSelect_GetSelectedArea(void);
void AreaSelect_GetCursorPosition(s16 *arg0);
s32 AreaSelect_IsCursorIdle(void);
void AreaSelect_InitConfirmBurstParticles(s16 *arg0);
void AreaSelect_InitConfirmBurst(void);
void AreaSelect_StepLandingEffectSlot(AreaSelectLandingEffectSlot *slot);
void AreaSelect_InitLandingEffectPool(void);
void AreaSelect_UpdateLandingEffects(void);
s32 AreaSelect_AllocLandingEffectSlot(void);
void AreaSelect_InitSuspendPanel(void *arg0, s32 mode);
void AreaSelect_OpenSuspendPanel(s16 *arg0);
void AreaSelect_UpdateSuspendPanelSlideIn(void *arg0);
void AreaSelect_CloseSuspendPanel(s16 *arg0);
void AreaSelect_UpdateSuspendPanelSlideOut(void *arg0);
void AreaSelect_UpdateSuspendPromptOpen(void *arg0);
void AreaSelect_UpdateSuspendPromptMenu(void *arg0);
void AreaSelect_UpdateSuspendDeleteConfirm(void *arg0);
void AreaSelect_UpdateSuspendPrompt(void);
void AreaSelect_GetSuspendPanelColors(u8 *arg0, u8 *arg1, s16 *arg2);
void AreaSelect_DrawSuspendPanelBackground(AreaSelectSuspendPanel *panel);
void AreaSelect_DrawSuspendInnerFrame(s32 x, s32 y, s32 width, s32 height);
void AreaSelect_DrawSuspendPanelInnerFrames(AreaSelectSuspendPanel *panel);
s32 AreaSelect_OpenSuspendPrompt(void);
s32 AreaSelect_GetSuspendPromptResult(void);
s32 AreaSelect_IsSuspendPromptActive(void);
s32 AreaSelect_IsSuspendPromptInteractive(void);

#endif // _FRAGMENT17_H_
