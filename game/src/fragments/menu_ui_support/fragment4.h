#ifndef _FRAGMENT4_H_
#define _FRAGMENT4_H_

#include "global.h"
#include "controller.h"

typedef struct { s16 x; s16 y; s16 w; s16 h; } Rect818017A8;

typedef struct { u8 bytes[8]; } Bytes818017A8;

typedef struct { u32 words[2]; } Words818017A8;

typedef struct { s16 left, top, right, bottom; } WidgetFrameInsets;

typedef struct { s16 s, t, scale, unk_06; } WidgetFrameCornerTile;

// PORT: the widget library's data (definitions, resources, records, selection scripts, frames) is lifted from the
// fragments' data with the host types below, so its pointers are host pointers. N64 offsets are in the comments.
struct Fragment4DefinitionView;
struct Fragment4StateView;

// A color/render style: eight color bytes, the render mode (0x08), a display list choice (0x09) and the combiner
// (0x0A..0x19). Bytes only, so the data stays in N64 form.
typedef u8 WidgetStyle;

// A texture (archive, entry) with insets and a style: the frame's border and center (0x10 on the N64).
typedef struct {
    /* 0x00 */ s16 archive, entry;
    /* 0x04 */ WidgetFrameInsets insets;
    /* 0x0C */ WidgetStyle *style;
} WidgetTextureRef;

// A nine-slice frame (0x50 on the N64).
typedef struct {
    /* 0x00 */ WidgetTextureRef border;
    /* 0x10 */ WidgetFrameCornerTile corners[4];
    /* 0x30 */ WidgetTextureRef center;
    /* 0x40 */ s16 center_s, center_t, center_width, center_height;
    /* 0x48 */ WidgetFrameInsets clip;
} WidgetFrameNineSlicePrefix;

typedef struct {
    /* 0x00 */ s32 unk_00; // passed to Font_PrintfAligned
    /* 0x04 */ s8 unk_04;  // func_8180351C
    /* 0x05 */ s8 unk_05;
    /* 0x06 */ s8 unk_06;
    /* 0x07 */ s8 unk_07;
} WidgetTextSettings;

// A text record (0x20 on the N64). Lists of them end at archive < 0.
typedef struct {
    /* 0x00 */ s16 archive;
    /* 0x02 */ s16 entry;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ WidgetTextSettings text_settings;
    /* 0x10 */ s32 blend;
    /* 0x14 */ WidgetStyle *styles[3];
} Fragment4TextRecordView;

// A texture record (0x20 on the N64). Lists of them end at archive < 0.
typedef struct {
    /* 0x00 */ s16 archive;
    /* 0x02 */ s16 entry;
    /* 0x04 */ Rect818017A8 dest;
    /* 0x0C */ Rect818017A8 source; // negative fields: the texture's own size
    /* 0x14 */ WidgetStyle *styles[3];
} WidgetTextureRecord;

typedef struct { f32 angles[4]; } WidgetSelection_DirectionAngles;

// Bits of WidgetSelectionScript.flags, read MSB first as the N64 bitfield did.
#define WIDGET_SELECTION_MARKER_ICON(flags) ((u32)(flags) >> 31)
#define WIDGET_SELECTION_RESET(flags) (((u32)(flags) >> 30) & 1)
#define WIDGET_SELECTION_HIDE_MASKED(flags) (((u32)(flags) >> 29) & 1)

typedef void (*Fragment4SelectionCallback)(void *, s32);

// One selectable entry (0x18 on the N64).
typedef struct {
    /* 0x00 */ u8 unk_00;
    /* 0x01 */ u8 neighbors[4]; // by direction (func_81803D80)
    /* 0x05 */ u8 unk_05;
    /* 0x06 */ Rect818017A8 rect;
    /* 0x10 */ Fragment4TextRecordView *texts;
    /* 0x14 */ WidgetTextureRecord *textures;
} WidgetSelectionNode;

// A selection script (0x18 on the N64). The value and mask live in the state at N64 offsets (Fragment4_StateField).
typedef struct {
    /* 0x00 */ WidgetSelectionNode *nodes;
    /* 0x04 */ u8 count;
    /* 0x05 */ u8 initial;
    /* 0x08 */ s32 valueOffset; // a u8, 1-based
    /* 0x0C */ s32 maskOffset;  // an s32: bit (31 + value) masks entry value
    /* 0x10 */ u32 flags;
    /* 0x14 */ Fragment4SelectionCallback callback;
} WidgetSelectionScript;

typedef void (*Fragment4ActivateFunc)(void *definition, void *state);
typedef s32 (*Fragment4UpdateFunc)(void *definition, void *state);
typedef void (*Fragment4DrawFunc)(void *definition, void *state, void *rect);

// A widget's look and behavior for one variant (0x2C on the N64).
typedef struct {
    /* 0x00 */ Fragment4ActivateFunc activate;
    /* 0x04 */ Fragment4UpdateFunc update;
    /* 0x08 */ Fragment4DrawFunc draw;
    /* 0x0C */ Fragment4DrawFunc bounds;
    /* 0x10 */ Rect818017A8 rect;
    /* 0x18 */ s32 comparison_key;
    /* 0x1C */ WidgetFrameNineSlicePrefix *unk_1C;
    /* 0x20 */ WidgetSelectionScript *unk_20;
    /* 0x24 */ Fragment4TextRecordView *unk_24;
    /* 0x28 */ WidgetTextureRecord *unk_28;
} Fragment4ResourceView;

// A variant list entry (8 bytes on the N64); the list ends at id < 0.
typedef struct {
    /* 0x00 */ s16 id;
    /* 0x04 */ Fragment4ResourceView *resource;
} WidgetVariant;

// A widget (0x34 on the N64).
typedef struct Fragment4DefinitionView {
    /* 0x00 */ Fragment4ActivateFunc initialize;
    /* 0x04 */ Fragment4ResourceView resources;
    /* 0x30 */ WidgetVariant *variants;
} Fragment4DefinitionView;

// The state every widget menu starts with (0x38 on the N64). Menus extend it; their scalar fields keep their N64
// offsets relative to the end of this header (see Fragment4_StateField), and their pointers go after them.
// PORT: packed to 4 so the header is 0x44 bytes (the N64's 0x38 plus the three pointers' extra 4 bytes each): the scalars
// sit at their N64 offset + 0xC and a menu's extension at its N64 offset + 0xC, as the scripts' state offsets expect.
#pragma pack(push, 4)
typedef struct Fragment4StateView {
    /* 0x00 */ Fragment4DefinitionView **definitions;
    /* 0x04 */ void *unk_04; // the widget tree context (func_81600E28) or NULL (was an s32)
    /* 0x08 */ ControllerState *controller;
    /* 0x0C */ f32 unk_0C[2]; // stick x, y
    /* 0x14 */ u16 unk_14; // buttons pressed
    /* 0x16 */ u16 unk_16; // buttons repeated
    /* 0x18 */ u16 unk_18; // buttons held
    /* 0x1A */ u16 unk_1A; // transition phase
    /* 0x1C */ u8 unk_1C;
    /* 0x1D */ u8 unk_1D;
    /* 0x1E */ u8 unk_1E;
    /* 0x1F */ u8 unk_1F; // the variant being shown
    /* 0x20 */ u8 count;
    /* 0x21 */ u8 unk_21;
    /* 0x24 */ f32 progress;
    /* 0x28 */ f32 unk_28;
    /* 0x2C */ f32 unk_2C;
    // Status words produced by WidgetState_RefreshTransitionStatus.
    /* 0x30 */ s32 unk_30;
    /* 0x34 */ s32 unk_34;
} Fragment4StateView;
#pragma pack(pop)
_Static_assert(sizeof(Fragment4StateView) == 0x44, "the host widget state header");

// PORT: the host address of the state field a script names by its N64 offset: header fields keep their order, and
// a menu's extension starts right after the host header.
static inline u8 *Fragment4_StateField(void *state, s32 n64Offset) {
    if (n64Offset >= 0x38) {
        return (u8 *)state + sizeof(Fragment4StateView) + (n64Offset - 0x38);
    }
    return (u8 *)state + (n64Offset - 0x0C) + __builtin_offsetof(Fragment4StateView, unk_0C);
}

typedef struct {
    unsigned int enter_left : 1;
    unsigned int enter_right : 1;
    unsigned int enter_other : 1;
    unsigned int leave_left : 1;
    unsigned int leave_right : 1;
    unsigned int leave_other : 1;
    unsigned int grow : 1;
    unsigned int shrink : 1;
    unsigned int : 24;
} Fragment4TransitionFlags;

// D_81805960: the two display lists and the library's nine frames (one N64 symbol).
typedef struct {
    /* 0x000 */ Gfx dl[4];
    /* 0x020 */ WidgetFrameNineSlicePrefix frames[9];
} Fragment4Frames;

// PORT: typed so the lifter widens the frames' pointers (were declared as raw bytes in variables.h).
extern Fragment4Frames D_81805960;
extern Rect818017A8 *D_81805930; // the clip rect in use: D_81805CE0 (full screen) or D_81805CE8
extern Rect818017A8 D_81805CE0;
extern Rect818017A8 D_81805CE8;
extern Rect818017A8 D_81805F90;

/* Function prototypes */
f32 func_818006B4(void);
void func_818006FC(s32 arg0, s32 arg1, s32 arg2, f32 alpha);
void *func_818008E4(s32 arg0);
void Gfx_SetupOrthoProjection(void);
void func_81800C18(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_81800D70(s32 arg0, s32 arg1);
s32 func_81800DE4(f32 arg0);
void func_81800E30(void);
void func_818011EC(s16 arg0, s16 arg1, u16 arg2, u16 arg3, void *arg4);
s32 func_8180128C(u8 *arg0);
s32 func_8180132C(s32 arg0);
s32 func_81801388(s32 duration, s32 audio_fade);
void func_81801420(void);
f32 func_818014A8(void);
f32 func_81801748(void *arg0);
void func_81801780(void);
void func_81801794(void);
void func_818017A8(void);
f32 func_8180181C(void *arg0);
void func_81801854(u8 *arg0, u8 *arg1, u8 *arg2);
void func_81801878(u8 *arg0, u8 *arg1, u8 *arg2);
void func_8180189C(u8 *arg0, void *arg1, f32 arg2);
s32 func_818019B8(u8 *arg0, u8 *arg1);
void func_818019E8(u8 *arg0);
void func_81801A10(u8 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void func_81801A28(u8 *arg0, u8 *arg1, u8 *arg2);
s32 func_81801A94(s32 arg0, s32 arg1);
s32 func_81801AB0(s32 arg0, s32 arg1);
void func_81801ACC(u8 *arg0, u8 *arg1, u8 *arg2);
void func_81801B7C(u8 *arg0, u8 *arg1, u8 *arg2);
s32 func_81801BC0(u8 *arg0, u8 *arg1);
s32 func_81801C30(u8 *arg0, u8 *arg1);
s32 func_81801C90(u8 *arg0);
void func_81801CB8(u8 *arg0, u8 *arg1, u8 *arg2, f32 arg3);
void func_81801D04(u8 *arg0);
void func_81801E3C(u8 *arg0, u8 *arg1);
s32 func_81801E70(u8 *arg0, u8 *arg1);
void func_81801EB8(u8 *arg0);
void func_81801EC0(u8 *arg0, u8 *arg1);
void func_81801F04(u8 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void func_81801F1C(u8 *arg0, u8 *arg1, u8 *arg2);
void func_81801F60(u8 *arg0);
void func_81801F80(u8 *arg0);
u8 * WidgetTexture_GetDescriptor(void *arg0);
void WidgetTexture_TileViewport(void *arg0, u8 red, u8 green, u8 blue);
u8 * WidgetText_GetString(void *arg0);
u8 * WidgetText_GetBufferedString(void *arg0);
void WidgetTexture_SetWeightedColors(void *arg0, f32 weight);
void func_81802690(u8 *arg0, f32 arg1);
void WidgetTexture_ApplyStyle(void *style, f32 weight);
s32 func_81802C14(u8 *arg0);
u8 * func_81802CA8(void *arg0, s32 arg1);
void func_81802D98(void *arg0);
void func_81802DC8(u8 *arg0);
void func_81802DE8(u8 *arg0);
void func_81802E34(u8 *arg0);
void func_81802E54(u8 *arg0);
void WidgetFrame_DrawNineSlice(WidgetFrameNineSlicePrefix *record, s32 x, s32 y, s32 width, s32 height);
void func_8180351C(void *arg0);
void WidgetText_DrawRecord(void *arg0, void *arg1, f32 weight, s32 variant);
void WidgetText_DrawRecordList(u8 *record, void *origin, f32 weight, s32 variant);
void WidgetText_DrawRecordWithSetup(void *record, void *origin, f32 weight, s32 variant);
void WidgetText_DrawRecordListWithSetup(u8 *record, void *origin, f32 weight, s32 variant);
void func_818037A0(u8 *arg0, u8 *arg1, s32 arg2, s32 arg3);
void func_81803868(u8 *arg0, void *arg1, void *arg2);
void func_81803868_padding(void);
void WidgetTexture_DrawRecord(u8 *record, u8 *origin, f32 weight, s32 variant);
void func_81803A74(u8 *arg0, u8 *arg1, f32 arg2, s32 arg3);
s32 func_81803AE4(u16 arg0);
void func_81803B18(void *arg0);
u8 * WidgetSelection_GetValuePointer(void *arg0, void *state);
s32 WidgetSelection_GetMask(void *arg0, void *state);
s32 func_81803C14(void *script, void *state);
void WidgetSelection_ResetToDefault(void *script, void *state);
f32 WidgetSelection_WrapAngle(f32 arg0);
f32 WidgetSelection_AngleDifference(f32 from, f32 to);
s32 func_81803D80(void *script, s32 index, s32 direction, s32 mask);
s32 func_81804088(void *script, void *state);
void func_818042E4(void *script, u8 *origin, void *state, f32 weight, s32 showSelected);
void WidgetSelection_DrawMarker(void *script, void *origin, s32 selected, f32 weight, s32 active);
void WidgetResources_Release(Fragment4ResourceView *arg0);
void func_818047E0(Fragment4DefinitionView *arg0);
void func_81804858(Fragment4DefinitionView **arg0);
void WidgetDefinitions_Initialize(Fragment4DefinitionView **list, Fragment4StateView *state);
void WidgetState_Initialize(Fragment4StateView *state, s32 controller, s32 count, void *definitions, void *arg4);
void WidgetTree_OpenMessagePanel_fragment4(Fragment4StateView *arg0);
s32 func_81804A20(Fragment4StateView *arg0);
s32 WidgetState_AdvanceTransition(Fragment4StateView *state, s32 duration);
f32 func_81804AE8(f32 arg0);
void func_81804AE8_padding(void);
s32 WidgetResources_UseTransitionWeight(void *arg0, void *arg1);
void WidgetState_RefreshTransitionStatus(void *arg0);
void WidgetState_Update(Fragment4StateView *state);
void WidgetDefinitions_Draw(Fragment4StateView *state);
void WidgetSelection_ResetFlaggedVariant(void *arg0, void *arg1);
void func_81805474(void *arg0, void *arg1, void *arg2);
Fragment4ResourceView *func_818054D0(void *arg0, u8 arg1); // PORT: as defined in src/fragments/menu_ui_support/fragment4_B2D00.c
s32 func_81805524(void *arg0, void *arg1);
s32 func_81805594(void *arg0, void *arg1);
s32 func_818055A4(void *arg0, void *arg1);
f32 func_818055E0(void *arg0, void *arg1);
void func_81805644(void *arg0, void *arg1, void *arg2);
void WidgetResources_DrawSelection(void *arg0, void *arg1, void *arg2);
void WidgetResources_DrawRecords(void *arg0, void *arg1, void *arg2);


void func_81800E38(s16 x, s16 y, u16 w, u16 h, u16 imgw, u16 imgh, u8 *img, s32 fmt, s32 size, s32 swapped);
void func_81801810(u8 *arg0, s32 arg1, s32 arg2);
void func_8180194C(u8 *arg0, u8 *arg1, u8 *arg2, f32 arg3);
// PORT: func_81802208 is declared by the port (merge)
// PORT: func_81802308 is declared by the port (merge)
// PORT: func_81802438 is declared by the port (merge)
void func_81802754(void *arg0, void *arg1, f32 arg2);
s32 func_81802BF0(s32 arg0);
s32 func_81803D80(void *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_81804858(Fragment4DefinitionView **arg0); // PORT: the port's declaration (merge)
Fragment4ResourceView *func_818054D0(void *arg0, u8 arg1); // PORT: as defined in src/fragments/menu_ui_support/fragment4_B2D00.c
void WidgetResources_DrawSelection(void *arg0, void *arg1, void *arg2); // PORT: the port's declaration (merge)
void WidgetResources_DrawRecords(void *arg0, void *arg1, void *arg2); // PORT: the port's declaration (merge)

#endif // _FRAGMENT4_H_
