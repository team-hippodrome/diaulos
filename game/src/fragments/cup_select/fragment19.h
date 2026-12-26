#ifndef _FRAGMENT19_H_
#define _FRAGMENT19_H_

#include "global.h"
#include "geo.h"

#include "4EE50.h"
#include "517E0.h"

// An RGBA color copied between UI nodes (UiTextNode.color/color2) and the cup rows' saved colors; the N64 code moved it
// as one 32-bit word.
typedef struct CupSelectColorWord {
    /* 0x00 */ u8 rgba[4];
} CupSelectColorWord; // size = 0x4

// Row slide-in state (CupSelect_StartCupLabelSlideIn starts it, CupSelect_UpdateCupLabelSlide steps it, CupSelect_StartCupLabelSlideOut starts the slide-out).
typedef struct CupSelectCupLabelSlideHeader {
    /* 0x00 */ CupSelectColorWord color; // the highlighted row's text color (CupSelect_CupNameTextNodeCallback, CupSelect_CupLevelTextNodeCallback)
    /* 0x04 */ s16 state;            // 0 idle, 1 sliding in, 2 shown, 3 sliding out
    /* 0x06 */ s16 rowsStarted;      // rows whose slide has begun: one more every third frame
} CupSelectCupLabelSlideHeader;

typedef struct CupSelectCupLabelSlideTracks {
    /* 0x00 */ s16 frame;
    /* 0x02 */ s16 slideX[4];     // horizontal offset added to each row's nodes
    /* 0x0A */ s16 slideTimer[4]; // -1 until the row starts
    /* 0x12 */ s16 alpha[4];      // 0..255, the row text's alpha
    /* 0x1A */ s16 fadeTimer[4];
} CupSelectCupLabelSlideTracks; // size = 0x22

typedef struct WipeCell_8230010C {
    s16 timer;
    s16 pad;
    f32 alpha;
} WipeCell_8230010C;

// The 15x20 grid of 32x32 cells that cross-fades the cup background (CupSelect_StepBgWipeGrid, CupSelect_DrawBgWipeGrid).
typedef struct CupSelectBgWipe {
    /* 0x00 */ s16 state; // 0 idle, 1 running, 2 done
    /* 0x02 */ s16 counter;
    /* 0x04 */ s16 reverse;
    /* 0x06 */ s16 pad;
    /* 0x08 */ WipeCell_8230010C cells[15 * 20];
} CupSelectBgWipe;

// The cup select screen's state, N64 0x82305E68..0x82306844 (sCupSelectStateWords and the names inside it, sCursorCup..
// sBgWipeReverse). PORT: C-owned host struct; the N64 kept the pointers at 0x2C..0x44 as 32-bit words.
typedef struct CupSelectState {
    /* 0x00 */ s16 frameCount;         // short delays (CupSelect_WaitRulesExitReady, CupSelect_UpdateConfirmBgWipe, CupSelect_StepStateMachine state 6)
    /* 0x02 */ s16 cursorCup;          // sCursorCup: highlighted row of sCupEntries, moved by CupSelect_HandleCupInput
    /* 0x04 */ s16 chosenCup;          // sConfirmedCup: row confirmed with A, -1 after B, -2 after the rules button
    /* 0x06 */ s16 cursorLevel;        // sCursorDivision: CupSelect_HandleDivisionInput, below levelCount[chosenCup]
    /* 0x08 */ s16 chosenLevel;        // sConfirmedDivision: -1 until a level is confirmed
    /* 0x0A */ u16 flags;              // sUiFlags: 1 rules buttons shown, 2 cup logos shown, 4 glints frozen
    /* 0x0C */ u16 nameArchive[4];     // archive and entry of each row's name text (CupSelect_CupNameTextNodeCallback)
    /* 0x14 */ u16 nameEntry[4];
    /* 0x1C */ u16 levelCount[4];      // sUnlockedDivisions: levels selectable per cup (CupSelect_CalcUnlockedDivisions)
    /* 0x24 */ u16 clearedLevels[4];   // sClearedCupMasks: per-cup level bits from the save (CupSelect_LoadClearedCupMasks)
    /* 0x2C */ void *wipeImage;        // sBaseBgImage: ResourceManager_LoadImage(12)
    /* 0x30 */ u8 *cupImage;           // sCupBgImage: the chosen row's background, ResourceManager_LoadImage
    /* 0x34 */ void *uiScript;         // sUiLayoutScript: UI layout 0x72 (UiScript_Load)
    /* 0x38 */ UiNode *uiTree;         // sUiTreeRoot: UiScript_Build
    /* 0x3C */ UiNode *windowColor;    // sInfoWindowColorNode: node 'wi_c', whose colors tint the window (CupSelect_DescWindowFrameNodeCallback)
    /* 0x40 */ struct BattleRules *rules; // sSelectedRulesData: rules record shown by fragment 83 (BattleRules_GetPreset)
    /* 0x44 */ void *geoRoot;          // sGeoRootNode: geo layout sCupSelectGeoLayout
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
    /* 0x02 */ s16 levelMax;     // ball classes the cup has (1 = no class select)
    /* 0x04 */ s16 descEntry;    // description text, archive 0x2E (CupSelect_CupDescTextNodeCallback)
    /* 0x06 */ s16 imageEntry;   // picture in the 'imge' node (CupSelect_CupPreviewImageNodeCallback)
    /* 0x08 */ s16 background;   // file of the background the wipe fades to (ResourceManager_LoadImage)
    /* 0x0A */ s16 needsEntry;   // 0: no Pokémon entry step after the cup (CupSelect_StepStateMachine)
    /* 0x0C */ s16 slideStart;   // the row starts sliding once transition.rowsStarted passes this
    /* 0x0E */ s16 unk_0E;       // the row's offscreen x offset
    /* 0x10 */ s16 next[4];      // row reached by up, down, left, right (-1: none), CupSelect_HandleCupInput
    /* 0x18 */ s16 unk_18;       // badge twinkle offset from the badge node
    /* 0x1A */ s16 unk_1A;
    /* 0x1C */ s16 unk_1C[4];    // twinkle size per level bit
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

typedef struct CupSelectTrophyGlint {
    /* 0x00 */ s16 unk_00;
    /* 0x02 */ u16 state;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 size;
    /* 0x0A */ s16 phase;
    /* 0x0C */ s16 timer;
} CupSelectTrophyGlint;

// A cleared-level badge row: the nodes 'b_cp', 'ni_0'..'ni_3', 'u_cp' and 'ch_0'..'ch_3' each show one level bit of a
// cup (CupSelect_ClearedTrophyNodeCallback), with a twinkle from sTrophyGlints on it. N64 0x10 bytes at sLittleCupTrophy, sPokeCupTrophies[4], sPrimeCupTrophy,
// sChallengeCupTrophies[4]. PORT: C-owned (holds pointers).
typedef struct unk_func_82301B2C {
    /* 0x00 */ s16 cup;           // row of sCupEntries
    /* 0x02 */ s16 bit;           // level bit tested in *cleared
    /* 0x04 */ u16 *cleared;      // gCupSelect.clearedLevels[cup]
    /* 0x08 */ s16 x;             // the node's position when attached
    /* 0x0A */ s16 y;
    /* 0x0C */ s16 *twinkle;      // CupSelect_SpawnTrophyGlint's sTrophyGlints entry, or NULL
} unk_func_82301B2C;

// The two models of one level banner and their slide (CupSelect_InitBanners, CupSelect_UpdateBannerSlide). N64 0x2F0 bytes.
typedef struct CupSelectBanner {
    /* 0x000 */ S1_unk_D_86002F58_004_000 obj;  // geo layout sBannerPlateGeoLayout, callback CupSelect_BannerPlateNodeCallback
    /* 0x168 */ S1_unk_D_86002F58_004_000 obj2; // geo layout sBannerLabelGeoLayout, callback CupSelect_BannerLabelNodeCallback
    /* 0x2D0 */ void *texture;  // ResourceManager_GetTexture(sBannerLabelTextureIds[i]): the level number drawn by CupSelect_DrawBannerLabelCallback
    /* 0x2D4 */ s16 state;      // 0 hidden, 1 sliding in, 2 shown, 3 sliding out, 4 moving to its place
    /* 0x2D6 */ s16 timer;
    /* 0x2D8 */ s16 unk_2D8;
    /* 0x2DA */ s16 rotZ;       // copied to the models' z rotation
    /* 0x2DC */ s16 index;
    /* 0x2DE */ Vec2s offset;   // current slide offset
    /* 0x2E2 */ Vec2s pos;      // sBannerBasePositions[i]
    /* 0x2E6 */ Vec2s slideFrom;
    /* 0x2EA */ Vec2s slideTo;
    /* 0x2EE */ s16 pad_2EE;
} CupSelectBanner;

// The level banners' state, N64 0x82306AF8 (sBannerState..D_82306AFE) followed by sDivisionBanners[4]. PORT: C-owned.
typedef struct F19BannerState {
    /* 0x00 */ s16 count;  // banners shown at full alpha (CupSelect_ConfigureBanners's arg1); the rest are dimmed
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
void CupSelect_UpdateBannerSlide(CupSelectBanner *arg0);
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
