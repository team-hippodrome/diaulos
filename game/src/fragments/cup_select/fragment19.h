#ifndef _FRAGMENT19_H_
#define _FRAGMENT19_H_

#include "global.h"
#include "geo.h"

#include "4EE50.h"
#include "517E0.h"

/* Packed RGBA8888 word used for struct-copied UI text colors. */
typedef struct CupSelectColorWord {
    /* 0x00 */ u8 rgba[4];
} CupSelectColorWord; // size = 0x4

/* Header at 0x82305EB0 controlling cup-label slide-in/out and yellow highlight color. */
typedef struct CupSelectCupLabelSlideHeader {
    /* 0x00 */ CupSelectColorWord highlightColor; // the highlighted row's text color (CupSelect_CupNameTextNodeCallback, CupSelect_CupLevelTextNodeCallback)
    /* 0x04 */ s16 state;            // 0 idle, 1 sliding in, 2 shown, 3 sliding out
    /* 0x06 */ s16 labelsStarted;    // rows whose slide has begun: one more every third frame
} CupSelectCupLabelSlideHeader;

/* Per-label animation tracks at 0x82305EB8 for the four cup ribbons. */
typedef struct CupSelectCupLabelSlideTracks {
    /* 0x00 */ s16 frameCounter;
    /* 0x02 */ s16 xOffsets[4];   // horizontal offset added to each row's nodes
    /* 0x0A */ s16 slideTimers[4]; // -1 until the row starts
    /* 0x12 */ s16 alphas[4];     // 0..255, the row text's alpha
    /* 0x1A */ s16 fadeTimers[4];
} CupSelectCupLabelSlideTracks; // size = 0x22

/* One cell of the 15x20 screen-wipe mosaic grid (32x32 px per cell). */
typedef struct CupSelectBgWipeCell {
    /* 0x00 */ s16 timer;
    /* 0x02 */ s16 pad;
    /* 0x04 */ f32 alpha;
} CupSelectBgWipeCell; // size = 0x8

// The 15x20 grid of 32x32 cells that cross-fades the cup background (CupSelect_StepBgWipeGrid, CupSelect_DrawBgWipeGrid).
typedef struct CupSelectBgWipe {
    /* 0x00 */ s16 state; // 0 idle, 1 running, 2 done
    /* 0x02 */ s16 counter;
    /* 0x04 */ s16 reverse; // 0 = forward to cup wallpaper, 1 = reverse to Stadium map
    /* 0x06 */ s16 pad;
    /* 0x08 */ CupSelectBgWipeCell cells[15 * 20];
} CupSelectBgWipe; // size = 0x968

// The cup select screen's state, N64 0x82305E68..0x82306844 (sCupSelectStateWords and the names inside it, sCursorCup..
// sBgWipeReverse). PORT: C-owned host struct; the N64 kept the pointers at 0x2C..0x44 as 32-bit words.
/* The decomp types 0x82305E68..0x82305EB0 as CupSelectSetup, the "Runtime setup and selection state block". */
typedef struct CupSelectState {
    /* 0x00 */ s16 delayFrames;        // short delays (CupSelect_WaitRulesExitReady, CupSelect_UpdateConfirmBgWipe, CupSelect_StepStateMachine state 6)
    /* 0x02 */ s16 cursorCup;          // sCursorCup: highlighted row of sCupEntries, moved by CupSelect_HandleCupInput
    /* 0x04 */ s16 confirmedCup;       // sConfirmedCup: row confirmed with A, -1 after B, -2 after the rules button
    /* 0x06 */ s16 cursorDivision;     // sCursorDivision: CupSelect_HandleDivisionInput, below unlockedDivisions[confirmedCup]
    /* 0x08 */ s16 confirmedDivision;  // sConfirmedDivision: -1 until a level is confirmed
    /* 0x0A */ u16 flags;              // sUiFlags: 1 rules buttons shown, 2 cup logos shown, 4 glints frozen
    /* 0x0C */ u16 nameArchive[4];     // archive and entry of each row's name text (CupSelect_CupNameTextNodeCallback)
    /* 0x14 */ u16 nameEntry[4];
    /* 0x1C */ u16 unlockedDivisions[4]; // sUnlockedDivisions: levels selectable per cup (CupSelect_CalcUnlockedDivisions)
    /* 0x24 */ u16 clearedCupMasks[4]; // sClearedCupMasks: per-cup level bits from the save (CupSelect_LoadClearedCupMasks)
    /* 0x2C */ void *wipeImage;        // sBaseBgImage: ResourceManager_LoadImage(12)
    /* 0x30 */ u8 *cupImage;           // sCupBgImage: the chosen row's background, ResourceManager_LoadImage
    /* 0x34 */ void *uiLayoutScript;   // sUiLayoutScript: UI layout 0x72 (UiScript_Load)
    /* 0x38 */ UiNode *uiTreeRoot;     // sUiTreeRoot: UiScript_Build
    /* 0x3C */ UiNode *infoWindowColorNode; // sInfoWindowColorNode: node 'wi_c', whose colors tint the window (CupSelect_DescWindowFrameNodeCallback)
    /* 0x40 */ struct BattleRules *selectedRulesData; // sSelectedRulesData: rules record shown by fragment 83 (BattleRules_GetPreset)
    /* 0x44 */ void *geoRootNode;      // sGeoRootNode: geo layout sCupSelectGeoLayout
    /* 0x48 */ CupSelectCupLabelSlideHeader transition; // D_82305EB0
    /* 0x50 */ CupSelectCupLabelSlideTracks rows; // sCupLabelSlideFrameCounter
    /* 0x72 */ s16 pad_72;
    /* 0x74 */ s16 windowState;        // sInfoWindowState: 0 closed, 1 opening, 2 open, 3 closing (CupSelect_UpdateInfoWindow)
    /* 0x76 */ s16 windowCounter;      // sInfoWindowTimer
    /* 0x78 */ f32 windowOpen;         // sInfoWindowScale: 0..1, scales the window height
    /* 0x7C */ CupSelectBgWipe wipe;     // sBgWipeStateVal
} CupSelectState;

extern CupSelectState gCupSelect;

// One row of the cup list (sCupEntries[4]: LITTLE CUP, POKé CUP, PRIME CUP, CHALLENGE CUP in the ares picture of the
// screen). ROM data; PORT: typed so the lifter swaps the halfwords.
typedef struct CupSelectCupEntry {
    /* 0x00 */ u16 cupId;        // BattleSetup_GetRulesForRoom's code and CupSelect_ConfigureBanners's style
    /* 0x02 */ s16 maxDivisions; // ball classes the cup has (1 = no class select)
    /* 0x04 */ s16 descTextEntry; // description text, archive 0x2E (CupSelect_CupDescTextNodeCallback)
    /* 0x06 */ s16 previewImageEntry; // picture in the 'imge' node (CupSelect_CupPreviewImageNodeCallback)
    /* 0x08 */ s16 bgWallpaperId; // file of the background the wipe fades to (ResourceManager_LoadImage)
    /* 0x0A */ s16 useFadeExit;  // 0 = 15x20 tile wipe, 1 = black fade (Challenge Cup); 0: no Pokémon entry step after the cup (CupSelect_StepStateMachine)
    /* 0x0C */ s16 slideOrder;   // the row starts sliding once transition.labelsStarted passes this
    /* 0x0E */ s16 slideStartX;       // the row's offscreen x offset
    /* 0x10 */ s16 neighbors[4]; // row reached by up, down, left, right (-1: none), CupSelect_HandleCupInput
    /* 0x18 */ s16 glintOffsetX;       // badge twinkle offset from the badge node
    /* 0x1A */ s16 glintOffsetY; // Trophy sparkle Y offset from trophy origin
    /* 0x1C */ s16 glintPhases[4];    // twinkle size per level bit
} CupSelectCupEntry; // size = 0x24

#define F19_CUP_CHALLENGE 3 // sCupEntries row of the CHALLENGE CUP (its badges: sBadgeChallenge, clearedLevels[3])

// The row bars behind the cup names (sCupLabelBars[8], CupSelect_CupLabelBarNodeCallback). ROM data.
typedef struct F19RowBar {
    /* 0x00 */ s16 flip;
    /* 0x02 */ Color_RGB8 color;
    /* 0x05 */ u8 pad_05;
} F19RowBar; // size = 0x6

extern CupSelectCupEntry sCupEntries[4];
extern F19RowBar sCupLabelBars[8];
// The Stadium save record the cups read their cleared classes from (Save_GetRoundProgress); unk_06..unk_09 are the bits of rows
// 0, 1, 3, 2 (CupSelect_CalcUnlockedDivisions, CupSelect_LoadClearedCupMasks).
extern unk_func_80055EF0 sStadiumSaveRecord;

/* One twinkling yellow star particle in the 16-slot cleared-trophy glint pool at 0x82305D88. */
typedef struct CupSelectTrophyGlint {
    /* 0x00 */ s16 visible;
    /* 0x02 */ u16 state; // 0 = free, 1 = pulsing, 2 = waiting
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 size;
    /* 0x0A */ s16 phase;
    /* 0x0C */ s16 timer;
} CupSelectTrophyGlint; // size = 0xE

// A cleared-level badge row: the nodes 'b_cp', 'ni_0'..'ni_3', 'u_cp' and 'ch_0'..'ch_3' each show one level bit of a
// cup (CupSelect_ClearedTrophyNodeCallback), with a twinkle from sTrophyGlints on it. N64 0x10 bytes at sLittleCupTrophy, sPokeCupTrophies[4], sPrimeCupTrophy,
// sChallengeCupTrophies[4]. PORT: C-owned (holds pointers).
typedef struct CupSelectTrophyContext {
    /* 0x00 */ s16 cupSlot;       // row of sCupEntries
    /* 0x02 */ s16 trophyBit;     // level bit tested in *clearMask
    /* 0x04 */ u16 *clearMask;    // gCupSelect.clearedCupMasks[cupSlot]
    /* 0x08 */ s16 baseX;         // the node's position when attached
    /* 0x0A */ s16 baseY;
    /* 0x0C */ s16 *glintVisible; // CupSelect_SpawnTrophyGlint's sTrophyGlints entry, or NULL
} CupSelectTrophyContext;

// The two models of one level banner and their slide (CupSelect_InitBanners, CupSelect_UpdateBannerSlide). N64 0x2F0 bytes.
typedef struct CupSelectBanner {
    /* 0x000 */ S1_unk_D_86002F58_004_000 plateObj; // geo layout sBannerPlateGeoLayout, callback CupSelect_BannerPlateNodeCallback
    /* 0x168 */ S1_unk_D_86002F58_004_000 labelObj; // geo layout sBannerLabelGeoLayout, callback CupSelect_BannerLabelNodeCallback
    /* 0x2D0 */ void *labelTexture; // ResourceManager_GetTexture(sBannerLabelTextureIds[i]): the level number drawn by CupSelect_DrawBannerLabelCallback
    /* 0x2D4 */ s16 state;      // 0 hidden, 1 sliding in, 2 shown, 3 sliding out, 4 moving to its place
    /* 0x2D6 */ s16 timer;
    /* 0x2D8 */ s16 unk_2D8; // Cleared in CupSelect_InitBanners; never read
    /* 0x2DA */ s16 rotZ;       // copied to the models' z rotation
    /* 0x2DC */ s16 index; // 0..3 (banner 0 skips landing SFX 0xB0, triggers split-exit SFX 0xB2)
    /* 0x2DE */ Vec2s offset;   // current slide offset
    /* 0x2E2 */ Vec2s basePos;  // sBannerBasePositions[i]
    /* 0x2E6 */ Vec2s slideFrom;
    /* 0x2EA */ Vec2s slideTo;
    /* 0x2EE */ s16 pad_2EE;
} CupSelectBanner; // size = 0x2F0

// The level banners' state, N64 0x82306AF8 (sBannerState..D_82306AFE) followed by sDivisionBanners[4]. PORT: C-owned.
typedef struct F19BannerState {
    /* 0x00 */ s16 unlockedCount; // banners shown at full alpha (CupSelect_ConfigureBanners's arg1); the rest are dimmed
    /* 0x02 */ s16 state;  // sBannerAnimState: 0 idle, 1 slide in, 3 slide out, 4 move (CupSelect_UpdateBanners)
    /* 0x04 */ s16 style;  // sBannerStyle: 1 or 2 picks the colors of CupSelect_DrawBannerPlateCallback/CupSelect_DrawBannerLabelCallback
    /* 0x06 */ s16 timer;
    /* 0x08 */ CupSelectBanner banners[4];
} F19BannerState;

extern F19BannerState gCupSelectBanners;

/* Function prototypes */
void CupSelect_InitBgWipeState(void);
s32 CupSelect_IsBgWipeIdle(void);
s32 CupSelect_IsBgWipeComplete(void);
void CupSelect_StepBgWipeGrid(CupSelectBgWipe *w);
void CupSelect_UpdateBgWipe(void);
void CupSelect_DrawBgWipeGrid(CupSelectBgWipe *arg0);
void CupSelect_StartCupLabelSlideIn(void);
void CupSelect_StartCupLabelSlideOut(void);
s32 CupSelect_AreCupLabelsHidden(void);
s32 CupSelect_AreCupLabelsShown(void);
void CupSelect_UpdateCupLabelSlide(void);
void CupSelect_ResetInfoWindow(void);
void CupSelect_OpenInfoWindow(void);
void CupSelect_CloseInfoWindow(void);
s32 CupSelect_IsInfoWindowClosed(void);
void CupSelect_UpdateInfoWindow(void);
void CupSelect_ClearTrophyGlints(void);
void * CupSelect_SpawnTrophyGlint(s32 arg0, s32 arg1, s16 arg2);
void CupSelect_DrawGlintSprite(s32 arg0, s32 arg1, s16 arg2);
s32 CupSelect_GetDivisionCursor(void);
s32 CupSelect_NodeIndexToCupSlot(s32 value);
s32 CupSelect_WindowColorNodeCallback(s32 arg0, UiNode *arg1);
void CupSelect_DrawWindowInteriorFill(s32 x, s32 y, s32 width, s32 height);
void CupSelect_CalcUnlockedDivisions(CupSelectState *arg0);
void CupSelect_LoadClearedCupMasks(CupSelectState *arg0);
void CupSelect_InitScreen(s32 arg0, s32 arg1);
void CupSelect_FlushQueuedText(void);
void CupSelect_DrawCupLabelBarStrip(s32 x, s32 y, s32 width, s32 height, Color_RGB8 *color, s32 flip);
void CupSelect_DrawNineSliceBorder(s32 x, s32 y, s32 width, s32 height);
void CupSelect_DrawFrame(void);
s32 CupSelect_IsEntryWipeFinished(void);
s32 CupSelect_HandleCupInput(void);
s32 CupSelect_WaitRulesExitReady(void);
s32 CupSelect_UpdateConfirmBgWipe(void);
s32 CupSelect_StepStateMachine(s32 arg0, s32 arg1);
s32 CupSelect_PackSelectionResult(void);
s32 CupSelect_Main(s32 arg0, s8 *arg1);
void CupSelect_UpdateBannerSlide(CupSelectBanner *banner);
s32 CupSelect_BannerPlateNodeCallback(s32 arg0, S1_unk_D_86002F58_004_000 *arg1);
s32 CupSelect_BannerLabelNodeCallback(s32 arg0, S1_unk_D_86002F58_004_000 *arg1);
s32 CupSelect_DrawBannerPlateCallback(s32 arg0, s32 arg1);
s32 CupSelect_DrawBannerLabelCallback(s32 arg0, s32 arg1);
s32 CupSelect_DrawBannerCursorCallback(s32 arg0, s32 arg1);
void CupSelect_InitBanners(void);
void CupSelect_StepBannersSlideIn(F19BannerState *arg0);
void CupSelect_UpdateBanners(void);
void CupSelect_ConfigureBanners(u16 arg0, s32 arg1);
void CupSelect_StartBannersSlideIn(void);
void CupSelect_StartBannersSlideOut(void);
void CupSelect_StartBannersConfirmExit(void);
s32 CupSelect_AreBannersHidden(void);


void CupSelect_StartBgWipe(s32 arg0);
void CupSelect_UpdateAndDrawTrophyGlints(void);
s32 CupSelect_StadiumDetailNodeCallback(s32 arg0, UiNode *arg1);
s32 CupSelect_CupLabelBarNodeCallback(s32 arg0, UiNode *arg1);
s32 CupSelect_RulesButtonNodeCallback(s32 arg0, UiNode *arg1);
s32 CupSelect_CupDescTextNodeCallback(s32 arg0, UiNode *arg1);
s32 CupSelect_CupNameTextNodeCallback(s32 arg0, UiNode *arg1);
s32 CupSelect_CupLevelTextNodeCallback(s32 arg0, UiNode *arg1);
s32 CupSelect_CupPreviewImageNodeCallback(s32 arg0, UiNode *arg1);
s32 CupSelect_CursorHandNodeCallback(s32 arg0, UiNode *arg1);
s32 CupSelect_ClearedTrophyNodeCallback(s32 arg0, UiNode *arg1);
s32 CupSelect_ImageWindowFrameNodeCallback(s32 arg0, UiNode *arg1);
s32 CupSelect_DescWindowFrameNodeCallback(s32 arg0, UiNode *arg1);
s32 CupSelect_RunScreenLoop(s32 arg0, s32 arg1);
void CupSelect_AddVec2s(Vec2s *arg0, Vec2s *arg1, Vec2s *arg2);
s32 CupSelect_ComputeHighlightPulse(u32 arg0);
s32 CupSelect_BannerCursorNodeCallback(s32 arg0, S1_unk_D_86002F58_004_000 *arg1);
void CupSelect_DrawBannerSprite(s32 x, s32 y, void *texture, u8 *colorTop, u8 *colorBottom, s32 alpha);
void CupSelect_DrawCursorGlowSprite(s32 x, s32 y, void *texture, void *colorTop, void *colorBottom, s32 alpha);
void CupSelect_StepBannersConfirmExit(F19BannerState *arg0);


extern Vec2s sSelectedBannerPos;


#endif // _FRAGMENT19_H_
