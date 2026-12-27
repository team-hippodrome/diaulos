#ifndef _FRAGMENT20_H_
#define _FRAGMENT20_H_

#include "global.h"
#include "44300.h"
#include "controller.h"

typedef struct {
    u8 unk_00[0x74];
    s8 sides[4];
    s8 members[8];
    s16 pairs[2][2];
    s16 selection;
} Func826002BCState;

typedef struct {
    s16 count;
    s8 owners[2];
    u8 unk_04[2];
    u8 flag;
    u8 unk_07[US_JP(0x421, 0x3F1)];
} Func826002BCDescriptor;



typedef struct {
    u8 species;
    u8 unk_01[7];
    u32 experience;
    u16 hp_stat_exp;
    u16 attack_stat_exp;
    u16 defense_stat_exp;
    u16 speed_stat_exp;
    u16 special_stat_exp;
    u16 dvs;
    u8 unk_18[5];
    u8 level;
    u8 unk_1E[8];
    u16 current_hp;
    u16 maximum_hp;
    u8 unk_2A[US_JP(46, 42)];
} RecordSelectionWorkingEntry;

typedef struct {
    s8 owners[4];
    u8 unk_04[2];
    s8 metadata_layout;
    u8 unk_07;
    u16 mode_flags;
    u8 unk_0A[126];
    s16 selection;
    u8 unk_8A[6];
    RecordSelectionWorkingEntry groups[4][6];
} RecordSelectionWorkingGrid;

typedef char RecordSelectionWorkingEntrySize[sizeof(RecordSelectionWorkingEntry) == 88 ? 1 : PORT_N64_LAYOUT_CHECK];

typedef char RecordSelectionWorkingGridSize[sizeof(RecordSelectionWorkingGrid) == 2256 ? 1 : PORT_N64_LAYOUT_CHECK];

typedef struct {
    u8 bytes[24];
} RecordPartyPackedPokemon;

typedef struct {
    u8 metadata[4];
    u8 count;
    u8 unk_05[3];
    RecordPartyPackedPokemon pokemon[6];
} RecordPartyPackedRow;

typedef char RecordPartyPackedRowSize[sizeof(RecordPartyPackedRow) == 152 ? 1 : PORT_N64_LAYOUT_CHECK];

typedef struct {
    s16 count;
    s8 owners[2];
    s8 member_sizes[2];
    u8 unk_06[2];
    RecordSelectionWorkingEntry entries[12];
} RecordSelectionPartyDescriptor;

typedef char RecordSelectionPartyDescriptorSize[sizeof(RecordSelectionPartyDescriptor) == 1064 ? 1 : PORT_N64_LAYOUT_CHECK];

typedef struct {
    s8 owners[4];
    u8 unk_04[2];
    s8 metadata_layout;
    u8 unk_07;
    u16 mode_flags;
    u8 unk_0A[126];
    s16 selection;
    u8 unk_8A[6];
} RecordSelectedPartyHeader;

typedef char RecordSelectedPartyHeaderSize[sizeof(RecordSelectedPartyHeader) == 144 ? 1 : PORT_N64_LAYOUT_CHECK];

struct PokeIconList44300;

typedef struct { s16 width; s16 height; } RecordSelectionTextSize;

// Screen cutout drawn by func_82602710: everything outside the rect is cleared.
typedef struct BattlePrepCutout {
    /* 0x00 */ s16 enabled;
    /* 0x02 */ s16 unk_02;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 w;
    /* 0x0A */ s16 h;
} BattlePrepCutout; // size = 0xC

// D_82615A80: the battle-prep context that fragment20's entry (func_826003BC)
// builds in func_82600020 and passes to every phase. Retail is 0x920 bytes;
// this is the host layout (the offsets are the N64 ones). `state` is the
// battle-setup record passed in as the fragment argument (D_82615324); it holds
// no pointers, so its fields are still read by N64 offset.
typedef struct BattlePrepContext {
    /* 0x000 */ u8 *state;
    /* 0x004 */ struct PokeIconList44300 *iconList;
    /* 0x008 */ u8 *unk_08;                   // PokeIcon_LoadPoseTable(0)
    /* 0x00C */ u8 *table;                    // archive 0xB entry: u8 count, pad[3], RecordPartyPackedRow rows[]
    /* 0x010 */ s16 unk_10;
    /* 0x012 */ s16 wideLayout;               // a side has 2 trainers: 24 icons instead of 12
    /* 0x014 */ s16 rowCount;
    /* 0x016 */ s16 cursor;
    /* 0x018 */ s16 rowIndices[16];
    /* 0x038 */ s16 textIds[16];
    /* 0x058 */ RecordSelectionTextSize textSizes[16];
    /* 0x098 */ s32 seed;                     // nonzero: seeded random (Math_SeedLcg)
    /* 0x09C */ s32 result;
    /* 0x0A0 */ BattlePrepCutout cutout;
    /* 0x0AC */ u8 *altTable;                 // archive 0xB entry 5 (mode 0x700, rule 3)
    /* 0x0B0 */ RecordSelectionPartyDescriptor descs[2];
    /* 0x900 */ u8 unk_900[0x20];             // Save_LoadSuspendRecord save header
} BattlePrepContext;

typedef char BattlePrepContextSize[sizeof(BattlePrepContext) == 0x920 ? 1 : PORT_N64_LAYOUT_CHECK];

extern BattlePrepContext D_82615A80;



typedef struct {
    u8 unk_00[52];
    s8 text[12];
    u8 unk_40[US_JP(24, 20)];
} RecordTextEntry88;

typedef struct {
    u8 unk_00[144];
    RecordTextEntry88 groups[4][6];
} RecordTextGridState;

typedef char RecordTextEntrySizeCheck[sizeof(RecordTextEntry88) == 88 ? 1 : PORT_N64_LAYOUT_CHECK];

typedef char RecordTextGridSizeCheck[sizeof(RecordTextGridState) == 2256 ? 1 : PORT_N64_LAYOUT_CHECK];



typedef struct {
    u8 pad_00[8];
    u16 unk_08;
    s16 unk_0A;
    u8 pad_0C[0x7C];
    s16 unk_88;
} Func826028E0StateX;

typedef struct Mon_82602FE8 {
    /* 0x00 */ u8 unk_00[0x2E];
    /* 0x2E */ u16 hp;
    /* 0x30 */ u8 unk_30[US_JP(0x28, 0x24)];
} Mon_82602FE8; // size = 0x58

typedef struct Hdr_82602FE8 {
    /* 0x00 */ s16 count;
    /* 0x02 */ u8 unk_02[2];
    /* 0x04 */ s8 sizes[1];
} Hdr_82602FE8;

typedef struct PokeIconList44300 PokeIconList44300;

typedef char RecordSelectionTextDimensionsSize[sizeof(RecordSelectionTextSize) == 4 ? 1 : PORT_N64_LAYOUT_CHECK];

typedef struct {
    s16 index;
    s16 unk_02;
    s16 count;
    s16 unk_06;
    f32 step;
    Vec2f velocity;
    Vec2f points[256];
} RecordTrail;

typedef char RecordTrailSize[sizeof(RecordTrail) == 2068 ? 1 : PORT_N64_LAYOUT_CHECK];

typedef struct Func82604D40Pair {
    s16 unk_00;
    s16 unk_02;
} Func82604D40Pair;

typedef struct unk_func_8260F108 {
    s16 state, alpha, timer, selection, stopped;
    u8 unk_0A[2];
    u32 phase, speed;
    Func82604D40Pair position, origin, target;
} unk_func_8260F108;

typedef struct unk_func_82604C98 {
    s16 unk_00;
    s16 unk_02;
    s16 unk_04;
} unk_func_82604C98;

typedef struct Func82604D40Desc {
    /* 0x00 */ s16 unk_00;
    /* 0x02 */ s16 unk_02;
    /* 0x04 */ u16 unk_04;
    /* 0x06 */ u8 unk_06[0xA];
    /* 0x10 */ Func82604D40Pair unk_10;
    /* 0x14 */ s16 unk_14;
    /* 0x16 */ s16 unk_16;
    /* 0x18 */ Func82604D40Pair unk_18;
    /* 0x1C */ u8 unk_1C[8];
    /* 0x24 */ s16 unk_24;
    /* 0x26 */ s16 unk_26;
    /* 0x28 */ u8 unk_28[8];
    /* 0x30 */ s16 unk_30[2];
} Func82604D40Desc;

typedef struct unk_func_82605110 {
    /* 0x00 */ s16 unk_00;
    /* 0x02 */ s16 unk_02;
    /* 0x04 */ u16 unk_04;
    /* 0x06 */ u8 unk_06[0xA];
    /* 0x10 */ Func82604D40Pair unk_10;
    /* 0x14 */ s16 unk_14;
    /* 0x16 */ s16 unk_16;
    /* 0x18 */ Func82604D40Pair unk_18;
    /* 0x1C */ u8 unk_1C[8];
    /* 0x24 */ s16 unk_24;
    /* 0x26 */ s16 unk_26;
    /* 0x28 */ u8 unk_28[8];
    /* 0x30 */ s16 unk_30[2];
    /* 0x34 */ s16 unk_34[2][2];
    /* 0x3C */ s16 unk_3C[2];
} unk_func_82605110;

typedef struct {
    s16 unk_00;
    s16 unk_02;
    u16 unk_04;
    u8 unk_06[0xA];
    Func82604D40Pair unk_10;
    s16 unk_14;
    s16 unk_16;
    Func82604D40Pair unk_18;
    u8 unk_1C[8];
    s16 unk_24;
    s16 unk_26;
    s16 unk_28;
    s16 unk_2A;
    s16 unk_2C;
    s16 unk_2E;
    s16 unk_30[2];
} unk_desc_826057A8;

typedef struct {
    s16 unk_00;
    s16 unk_02;
    s16 unk_04;
    s16 unk_06;
    u8 *unk_08;
} unk_out_826057A8;

typedef struct {
    u8 *unk_00;
    u8 unk_04[8];
    u8 *unk_0C;
    u8 unk_10[8];
    s16 unk_18[0x10];
    s16 unk_38[0x10];
} unk_res_826057A8;

typedef struct { u8 pad[0x1C]; u8 q[4][0x16]; } QT;    /* state + 0x1C, 4 x 0x16 */

typedef struct { u8 pad[0xB0]; u8 r[4][US_JP(0x428, 0x3F8)]; } RT;   /* root + 0xB0, 4 x 0x428, JP 0x3F8 */

typedef struct { u8 pad[4]; u8 e[8][0x98]; } VT;       /* tbl + 4, 8 x 0x98 */

typedef struct { u8 pad[0x18]; s16 v[8]; } NT;         /* root + 0x18, 8 x s16 */

typedef struct { u8 pad[0x74]; s8 f[4]; } ST;          /* state + 0x74, 4 x s8 */

typedef struct { s8 f[4]; } ZT;                        /* state + 0, 4 x s8 */

typedef struct { u8 pad[US_JP(0x8D0, 0x870)]; u8 m[4][12]; } MT;     /* state + 0x8D0, 4 x 12 */

typedef struct {
  s16 unk_00;
  s16 unk_02;
  s16 unk_04;
  s16 unk_06;
  s16 unk_08;
  s16 unk_0A;
} Entry5FE4;

// One choice of a type 9 menu (lifted tables D_82615420..D_826154E0).
typedef struct BattlePrepMenuEntry {
  /* 0x0 */ s16 unk_00;   // enabled
  /* 0x2 */ s16 unk_02;   // nonzero: uses up one of the state's 0x8C counter
  /* 0x4 */ s16 unk_04;   // text id in group 0x12
  /* 0x6 */ u16 unk_06;   // passed to func_82604390 for the result
  /* 0x8 */ s32 sound;    // played when chosen
} BattlePrepMenuEntry; // size = 0xC

typedef struct {
  u16 unk_00;
  s16 unk_02;   // selection
  s16 unk_04;   // entry count
  s16 unk_06;
  BattlePrepMenuEntry *unk_08;
} Head5FE4;

typedef struct { s16 w; s16 h; } Extent063AC;

typedef struct { s16 a; s16 b; } Pair16_6548;

typedef struct {
    s16 f0; s16 f2; u16 f4; s16 f6; s16 f8; s16 fA; s16 fC; s16 fE;
    Pair16_6548 f10; Pair16_6548 f14; Pair16_6548 f18;
    s16 f1C; s16 f1E; s16 f20; s16 f22; s16 f24; s16 f26;
} Rec6548;

typedef struct List_82606B28 {
    s16 unk_0;
    s16 sel;
    s16 count;
    s16 limit;
    s16 active;
    s16 vals[1];
} List_82606B28;

typedef struct Self_82606B28 {
    s16 unk_0;
    s16 unk_2;
    s16 unk_4;
    s16 unk_6;
    s16 unk_8;
} Self_82606B28;

typedef struct unk_func_82607790 {
    /* 0x00 */ s16 unk_00;
    /* 0x02 */ s16 unk_02[2];
    /* 0x06 */ s16 unk_06;
    /* 0x08 */ s16 unk_08;
    /* 0x0A */ s16 unk_0A[5];
    /* 0x14 */ Func82604D40Pair unk_14;
    /* 0x18 */ s16 unk_18[2];
    /* 0x1C */ Func82604D40Pair unk_1C;
    /* 0x20 */ Func82604D40Pair unk_20;
    /* 0x24 */ s16 unk_24[7];
    /* 0x32 */ s16 unk_32;
} unk_func_82607790;

typedef struct unk_func_8260850C {
    /* 0x00 */ u8 unk_00[0x24];
    /* 0x24 */ s16 unk_24;
    /* 0x26 */ s16 unk_26;
} unk_func_8260850C;

typedef struct unk_func_8260DB98 {
    /* 0x00 */ u8 unk_00[0x04];
    /* 0x04 */ s16 unk_04;
    /* 0x06 */ u8 unk_06[0x06];
    /* 0x0C */ s16 unk_0C;
    /* 0x0E */ u8 unk_0E[0x06];
    /* 0x14 */ s16 unk_14;
} unk_func_8260DB98;

typedef struct unk_func_8260DD84 {
    /* 0x00 */ u8 unk_00[0x16];
    /* 0x16 */ s16 unk_16;
    /* 0x18 */ s16 unk_18;
    /* 0x1A */ s16 unk_1A;
    /* 0x1C */ s16 unk_1C;
    /* 0x1E */ s16 unk_1E;
    /* 0x20 */ Entry5FE4 unk_20[40];
} unk_func_8260DD84;

typedef struct {
    u8 unk_00[0x32];
    s16 unk_32;
} unk_func_8260E03C;

typedef struct LayoutEntry8261A490 {
    /* 0x0 */ s16 type;
    /* 0x2 */ s16 index;
    /* 0x4 */ s16 offset;
} LayoutEntry8261A490; // size = 0x6

// --- Battle-prep UI (team order screen) -------------------------------------------
// D_8261A490 holds the screen state: 20 panels (0x298 bytes each on the N64) plus the
// trainer and Pokemon images they draw. Each panel is a 0x30-byte header followed by a
// payload whose layout depends on the panel type (header.type, 1..11); the init
// function each type uses is named in its payload struct. These are host layouts: the
// payloads hold pointers that retail stored as 32-bit words. Offsets are the N64 ones.

typedef struct BattlePrepPanelHeader {
    /* 0x00 */ s16 type;
    /* 0x02 */ s16 index;
    /* 0x04 */ u16 flags;
    /* 0x06 */ s16 animState;
    /* 0x08 */ s16 timer;
    /* 0x0A */ s16 layoutIndex;
    /* 0x0C */ s16 alpha;
    /* 0x0E */ s16 alphaTimer;
    /* 0x10 */ Func82604D40Pair offset;
    /* 0x14 */ Func82604D40Pair pos;
    /* 0x18 */ Func82604D40Pair unk_18;
    /* 0x1C */ Func82604D40Pair unk_1C;
    /* 0x20 */ Func82604D40Pair unk_20;
    /* 0x24 */ s16 width;
    /* 0x26 */ s16 height;
    /* 0x28 */ s16 unk_28;
    /* 0x2A */ s16 unk_2A;
    /* 0x2C */ s16 unk_2C;
    /* 0x2E */ s16 unk_2E;
} BattlePrepPanelHeader; // size = 0x30

// Type 1 (func_82604D40): a row of up to four trainer cards.
typedef struct BattlePrepPanelData1 {
    /* 0x00 */ s16 unk_00;
    /* 0x02 */ s16 sel;
    /* 0x04 */ s16 count;
    /* 0x06 */ s16 limit;
    /* 0x08 */ s16 active;
    /* 0x0A */ s16 alpha[4];
    /* 0x12 */ s16 unk_12[4];
    /* 0x1A */ s16 labelCounts[4];
    /* 0x24 */ u8 *images[4];
    /* 0x34 */ TextureRenderHeader *labels[4][2]; // text glyph textures (ResourceManager_GetTexture)
    /* 0x54 */ s16 unk_54[4];
} BattlePrepPanelData1;

// Types 2 and 3 (func_82605110, func_82605218): a row of glyph textures.
typedef struct BattlePrepPanelData2 {
    /* 0x00 */ s32 count;
    /* 0x04 */ void *glyphs[8];
} BattlePrepPanelData2;

// Type 4 (func_826053A4): one side's party (12 slots for a two-trainer side).
typedef struct BattlePrepPanelData4 {
    /* 0x00 */ u8 *image;
    /* 0x04 */ s16 wide;
    /* 0x06 */ s16 count;
    /* 0x08 */ s16 base;
    /* 0x0A */ s16 unk_0A;
    /* 0x0C */ char *name;
    /* 0x10 */ char *title;
    /* 0x14 */ s16 alpha[12];
    /* 0x2C */ s16 order[12];
} BattlePrepPanelData4;

// Type 5 (func_826057A8): a speech line.
typedef struct BattlePrepPanelData5 {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 alpha;
    /* 0x06 */ s16 unk_06;
    /* 0x08 */ u8 *text;
} BattlePrepPanelData5;

// Type 6 (func_82605908): one side's team with HP bars and the order picks.
typedef struct BattlePrepPanelData6 {
    /* 0x000 */ u8 *image;
    /* 0x004 */ s16 wide;
    /* 0x006 */ s16 count;
    /* 0x008 */ s16 base;
    /* 0x00A */ s16 total;
    /* 0x00C */ s16 unk_0C;
    /* 0x00E */ s16 unk_0E;
    /* 0x010 */ s16 unk_10;
    /* 0x012 */ s16 unk_12;
    /* 0x014 */ s16 unk_14;
    /* 0x016 */ s16 unk_16;
    /* 0x018 */ s16 unk_18;
    /* 0x01A */ s16 unk_1A;
    /* 0x01C */ s16 unk_1C;
    /* 0x01E */ s16 unk_1E;
    /* 0x020 */ Entry5FE4 sparkles[40];
    /* 0x200 */ char *name;
    /* 0x204 */ char *title;
    /* 0x208 */ s16 alpha[6];
    /* 0x214 */ s16 fade[6];
    /* 0x220 */ s16 order[6];
    /* 0x22C */ s16 unk_22C[6];
    /* 0x238 */ s16 targetHp[6];
    /* 0x244 */ s16 shownHp[6];
    /* 0x250 */ s16 maxHp[6];
    /* 0x25C */ s16 unk_25C[6];
} BattlePrepPanelData6;

// Type 9 (func_82605FE4): a menu whose entries live in a fragment table.
typedef Head5FE4 BattlePrepPanelData9;

typedef struct BattlePrepPanel {
    /* 0x000 */ BattlePrepPanelHeader h;
    /* 0x030 */ union {
        s16 raw[0x134];
        BattlePrepPanelData1 d1;
        BattlePrepPanelData2 d2;
        BattlePrepPanelData4 d4;
        BattlePrepPanelData5 d5;
        BattlePrepPanelData6 d6;
        BattlePrepPanelData9 d9;
    } u;
} BattlePrepPanel; // N64 size = 0x298

typedef char BattlePrepPanelSize[sizeof(BattlePrepPanel) == 0x298 ? 1 : PORT_N64_LAYOUT_CHECK];

typedef struct BattlePrepUi {
    /* 0x0000 */ s16 mode;
    /* 0x0002 */ s16 phase;
    /* 0x0004 */ u16 flags;
    /* 0x0006 */ s16 timer;
    /* 0x0008 */ s16 unk_08;
    /* 0x000A */ s16 unk_0A;
    /* 0x000C */ s16 unk_0C;
    /* 0x000E */ s16 unk_0E;
    /* 0x0010 */ s16 unk_10;
    /* 0x0012 */ s16 rowCount;
    /* 0x0014 */ s16 layoutCount;
    /* 0x0016 */ s16 unk_16;
    /* 0x0018 */ s16 activeCount;
    /* 0x001A */ s16 unk_1A;
    /* 0x001C */ s16 unk_1C;
    /* 0x001E */ s16 unk_1E;
    /* 0x0020 */ s16 unk_20[12];
    /* 0x0038 */ s16 iconSlots[24];
    /* 0x0068 */ u8 *iconMons[24];
    /* 0x00C8 */ u8 *trainerImages[2];
    /* 0x00D0 */ u8 *rowImages[16];
    /* 0x0110 */ BattlePrepContext *context;
    /* 0x0114 */ BattlePrepPanel panels[20];
    /* 0x34F4 */ BattlePrepPanel *activePanels[20];
    /* 0x3544 */ LayoutEntry8261A490 layout[20];
    /* 0x35BC */ unk_func_8260F108 unk_35BC;
} BattlePrepUi; // N64 size = 0x35DC

typedef char BattlePrepUiSize[sizeof(BattlePrepUi) == 0x35DC ? 1 : PORT_N64_LAYOUT_CHECK];

extern BattlePrepUi D_8261A490;

typedef struct Sub826 {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ u8 pad2[4];
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 pad7;
    /* 0x08 */ u8 unk8;
    /* 0x09 */ u8 pad9[US_JP(0x58, 0x54) - 0x9];
} Sub826; // size = 0x58

typedef struct Rec826 {
    /* 0x000 */ Sub826 unk0[12];
    /* 0x420 */ u8 pad420[8];
} Rec826; // size = 0x428

typedef struct Root826 {
    /* 0x00 */ u8 *unk0;
    /* 0x04 */ u8 *unk4;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ u8 pad16[0xB0 - 0x16];
    /* 0xB0 */ Rec826 unkB0[4];
} Root826;

// Row label table (lifted data): label count and two text ids per record row.
typedef struct BattlePrepRowLabels {
    /* 0x0 */ s32 count;
    /* 0x4 */ s16 labels[2];
} BattlePrepRowLabels;

/* Lifted fragment20 tables, typed here so the data lifter swaps them as s16. */
extern BattlePrepRowLabels D_826153E0[];
extern BattlePrepMenuEntry D_82615420[];
extern BattlePrepMenuEntry D_82615444[];
extern BattlePrepMenuEntry D_8261545C[];
extern BattlePrepMenuEntry D_8261548C[];
extern BattlePrepMenuEntry D_826154B0[];
extern BattlePrepMenuEntry D_826154C8[];
extern BattlePrepMenuEntry D_826154E0[];
extern s16 D_82615730[];
extern s16 D_82615734[];
extern s16 D_82615738[];
extern s16 D_8261573C[];
extern s16 D_82615740[];

/* Function prototypes */
void func_82600020(BattlePrepContext *arg0);
void func_826002BC(BattlePrepContext *arg0);
s32 func_826003BC(s32 arg0, void *arg1);
void func_826007E4(void);
s32 func_82600838(s32 arg0);
void func_826009A0(void);
void RecordSelection_ChooseSortedIndices(s32 *output, s32 draw_count, s32 pool_count);
void func_82600CF4(void *arg0);
void RecordSelection_PrepareTwoParties(BattlePrepContext *context, s32 randomize);
void RecordSelection_LoadLevelMatchedParties(BattlePrepContext *context);
void RecordSelection_InitializePartyRecords(BattlePrepContext *context, s32 enabled, s32 suppress_unassigned_flag, s32 profile, s32 update_history);
void RecordSelection_LoadSelectedParties(BattlePrepContext *context, s32 load_records);
void func_82601824(BattlePrepContext *arg0);
void func_826018BC(BattlePrepContext *arg0);
void RecordText_CopyUnassignedEntries(BattlePrepContext *arg0);
void RecordNames_LoadFourSlots(BattlePrepContext *context, s32 override_names);
void RecordNames_FormatTwoSlots(BattlePrepContext *context);
void RecordNames_LoadTwoSlots(BattlePrepContext *context);
void RecordNames_LoadSelectedOrDefaultSlots(BattlePrepContext *context);
void RecordText_SelectAndMeasure(BattlePrepContext *context, u8 records[][152]);
void func_82602888(void);
void func_826005F0(BattlePrepContext *arg0);
void func_826020C0(BattlePrepContext *context);
void func_826026E8(BattlePrepContext *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void func_82602708(BattlePrepContext *arg0);
void func_82602710(BattlePrepContext *arg0);
s32 func_82610C84(BattlePrepContext *arg0, s32 arg1);
void func_826028E0(Func826028E0StateX *arg0);
s32 func_82602930(s32 arg0);
void func_82602A0C(void);
void RecordNames_LoadUnassignedFourSlots(BattlePrepContext *context);
void RecordNames_LoadTwoSlotsOptionalDefaults(BattlePrepContext *context, s32 use_defaults);
void RecordNames_LoadSelectedOrDefaultPair(BattlePrepContext *context);
void func_82602E14(BattlePrepContext *arg0);
s32 func_82602FE8(void *arg0);
void RecordSelection_InitializeDisplayContext(BattlePrepContext *context);
void func_82603684(void);
void func_826036DC(void *arg0);
void func_826037BC(void *arg0);
s32 RecordOwners_AnyUnassigned(void);
void RecordSelection_RunPhaseLoop(void);
void func_82603A90(s16 *arg0);
s16 * func_82603A9C(s16 *arg0, s32 arg1);
void TrailEffect_Advance(RecordTrail *arg0, s32 arg1);
// PORT: widescreen 2D for the battle prep screens (fragment20_12BB60.c)
s32 BattlePrep_WideMargin(void);
void BattlePrep_BeginWide2D(void);
void BattlePrep_EndWide2D(void);
s32 TrailEffect_Initialize(void);
s32 TrailEffect_DrawAll(void);
s32 func_826046D0(s32 arg0, s32 arg1);
s32 func_82604720(void **arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_826047C4(s32 arg0, s32 arg1);
s32 func_82604814(void **arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_826049A0(void **arg0, s32 arg1);
s32 func_82604A78(void **arg0, s32 arg1, s32 arg2, s32 arg3);
BattlePrepPanel *func_82604C40(s32 arg0, s32 arg1, BattlePrepPanel *arg2, s32 arg3);
void func_82605110(BattlePrepUi *arg0, BattlePrepPanel *arg1);
void func_82605218(BattlePrepUi *arg0, BattlePrepPanel *arg1);
void func_826053A4(BattlePrepUi *arg0, BattlePrepPanel *arg1);
void func_826057A8(BattlePrepUi *arg0, BattlePrepPanel *arg1);
void func_82605908(BattlePrepUi *arg0, BattlePrepPanel *arg1);
void func_82605E04(BattlePrepUi *arg0, BattlePrepPanel *arg1);
void func_82605EF4(BattlePrepUi *arg0, BattlePrepPanel *arg1);
void func_826063AC(BattlePrepUi *arg0, BattlePrepPanel *arg1);
void func_82606548(BattlePrepUi *arg0, BattlePrepPanel *arg1);
void func_8260675C(u8 *arg0);
void func_82606784(u8*a0,s32 a1,s32 a2,s32 a3);
void func_82606B28(Self_82606B28 *arg0);
void func_82606CE8(BattlePrepPanel *arg0);
Entry5FE4* func_82606E90(Entry5FE4* arg0);
void func_82606EC8(BattlePrepPanel *arg0);
void func_82607790(unk_func_82607790 *arg0);
void func_826078B4(void *arg0);
void func_82607AA0(s16 *arg0);
void func_82607B74(void *arg0);
void func_82608054(u8 *arg0, u8 *arg1, s32 arg2);
void func_82608270(Color_RGB8 *arg0, Color_RGB8 *arg1, s32 arg2);
void func_82609584(s32 arg0, s32 arg1, TextureRenderHeader *arg2, s32 arg3);
void func_82609730(BattlePrepPanel *arg0, s32 arg1);
void func_82609938(s32 arg0, s32 arg1, u8 *arg2, s32 arg3, s32 arg4, s32 arg5);
void func_8260BBA8(void *arg0, s32 arg1);
void func_8260BD50(u8 *arg0, s32 arg1);
void func_8260BE24(u8 *arg0, s32 arg1);
void func_8260C7D4(BattlePrepPanel *arg0, s32 arg1);
void func_8260C988(BattlePrepPanel *arg0, s32 arg1);
void func_8260CC24(u8 *arg0, s32 arg1, s32 arg2);
void *func_8260D3F4(s32 arg0, s32 arg1, s32 arg2);
void func_8260D440(void *arg0, s32 arg1);
void func_8260E03C(u8 *arg0, s32 arg1);
void func_8260E140(u8 *arg0, s32 arg1);
void func_8260E1B4(void *arg0, s32 arg1, s32 *arg2, s32 *arg3, s32 arg4);
void func_8260E2C4(void *arg0, s32 arg1);
void func_8260E398(void *arg0, s32 arg1);
void func_8260F0DC(u8 *arg0);
void func_8260F108(unk_func_8260F108 *state);
void func_8260F4E4(PokeIconSlot44300 *arg0);
s32 func_8260F7FC(BattlePrepContext *arg0);
s32 func_826101B4(BattlePrepContext *arg0);
void func_8260FFE8(BattlePrepUi *arg0, u32 arg1);
s32 func_82610D14(void);

#endif // _FRAGMENT20_H_
