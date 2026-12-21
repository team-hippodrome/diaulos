#ifndef _FRAGMENT13_H_
#define _FRAGMENT13_H_

#include "global.h"
#include "geo.h"
#include "port_endian.h" // PORT: Fragment13_ItemWord

typedef struct { s32 a, b, c; } Unk12;

typedef struct {
    s16 unk_0;
    s16 unk_2;
    s32 unk_4;
    s32 unk_8;
} unk_D_82407458;

struct Fragment13GroupItem {
    u8 opaque[6]; // N64 byte order: three s16, read with Fragment13_ItemWord
    s16 labelIndex;
    s16 id;
    s16 value;
};

// PORT: an item's first three s16 (word 0: its model's resource id in the room; words 1 and 2: its two list pictures, in
// asset files 0xE7 and 0xE9) are lifted as bytes, so they stay in N64 byte order. Read as host s16 they named models and
// pictures that do not exist: no decoration was drawn in the room or in the list.
static inline s16 Fragment13_ItemWord(const struct Fragment13GroupItem *item, s32 word) {
    return (s16)Port_ReadBE16(&item->opaque[word * 2]);
}

struct Fragment13GroupAnchor {
    f32 x, y, z;
    Vec3f placeholderPosition; // func_824001C0 puts the empty-spot model (resource 1) here
    f32 placeholderScale;      // ROM: 1.0 for spot 0
    Vec3f eye;
    Vec3f target;
    struct Fragment13GroupItem *items;
    s16 defaultValue;
    u16 count;
};

struct Fragment13GroupItemSpan {
    struct Fragment13GroupItem *items;
    u8 rest[56];
};

struct Fragment13GroupedList {
    s16 entries[128];
    s16 counts[8];
    s16 starts[8];
};

struct Fragment13GroupCountSpan { u16 count; u8 rest[58]; };

struct Fragment13DialogView {
    s16 x, y, width, height;
    u32 title, leftLabel, rightLabel; // PORT: handles (Port_PtrToHandle) in the N64 4-byte slots
    u32 leftImage, rightImage;
    f32 phase;
    s8 selected;
    u8 state;
};

struct Fragment13GroupSelection {
    u8 prefix[0x54];
    struct Fragment13GroupedList list;
    u8 gap[0x1C];
    s32 handle;
    s32 current[8];
    s32 previous[8];
};

/* The room's lighting for one time of day (func_824054E4 blends two of them; the light callbacks read it from the
 * group state at +0x24). PORT: bytes and floats by field, so the lifter byte-swaps only the floats (as u32 words
 * the colour bytes came out reversed). */
typedef struct {
    /* 0x00 */ u8 light0Color[3];
    /* 0x03 */ u8 pad03;
    /* 0x04 */ Vec3f light0Direction;
    /* 0x10 */ u8 light1Color[3];
    /* 0x13 */ u8 pad13;
    /* 0x14 */ Vec3f light1Direction;
    /* 0x20 */ u8 ambientColor[3];
    /* 0x23 */ u8 colors[4][3];
    /* 0x2F */ u8 unk_2F;
} Fragment13KeyframeColor;

typedef struct {
    Fragment13KeyframeColor color;
    s32 start;
    s32 end;
} Fragment13ColorKeyframe;

struct Fragment13CameraState {
    u8 prefix[0x174];
    Vec3f eye;
    Vec3f target;
    u8 gap[0x50];
    s32 group;
    u8 gap1[0x18];
    f32 offsetX;
    f32 offsetZ;
};

struct Fragment13GroupState {
    u8 prefix[0x54];
    struct Fragment13GroupedList list;
    Vec3f eye;
    Vec3f target;
    s32 field18C;
    s32 handle;
    s32 current[8];
    s32 previous[8];
    s32 end;
    s32 start;
    s32 group;
    s32 previousGroup;
    s32 state;
    s32 targetState;
    s32 previousState;
    s32 selected;
    s32 field1F4;
    f32 offsetX;
    f32 offsetZ;
    f32 timer;
    f32 transition;
    f32 selectionTimer;
    s32 idle;
    s32 dirty;
    u32 field214; // PORT: Port_PtrToHandle of the room model root (a pointer on the N64)
    s8 name[16];
    u8 panel[0x24];
};

/* PORT: the eight furniture spots (0x3C bytes each on the N64). The decomp splits the table at D_824073A4/D_824073AA
 * (views of spot 0's items/count with a 0x3C stride) and D_82407458 (inside spot 3), so the lifter kept one spot; the
 * declared size makes it lift all eight in host layout, and the code names the fields instead of the views. */
extern struct Fragment13GroupAnchor D_82407370[8];

/* My Room's furniture models at D_82409308 (func_82400020 creates them). N64: eight 0x168-byte model parts, a
 * 0x168-byte block nothing here touches, the graph node a geo callback stores (func_82400520) at 0xCA8 and a u16
 * angle at 0xCAC. PORT: host layout (a host model part is 0x198 bytes), C-owned in fragment13_port_globals.c. */
typedef struct Fragment13RoomParts {
    /* 0x000 */ S1_unk_D_86002F58_004_000 parts[8];
    /* 0xB40 */ u8 unk_B40[0x168];
    /* 0xCA8 */ u8 *unk_CA8;
    /* 0xCAC */ u16 unk_CAC;
} Fragment13RoomParts;
extern Fragment13RoomParts D_82409308;

/* Function prototypes */
void func_82400154(u8 *arg0, void *arg1, void *arg2, f32 arg3, s32 arg4, s16 arg5);
void func_82400438(Fragment13RoomParts *arg0);
void * func_82400520(void *arg0, void *arg1);
s32 func_82400530(s32 arg0, s32 arg1);
void func_82400578(u8 *arg0, s32 arg1);
s32 func_82400584(s32 arg0, S1_unk_D_86002F58_004_000 *arg1);
s32 func_824005D8(s32 arg0, void *arg1);
void func_824006C8(s32 arg0, s32 arg1);
void func_82400704(s32 arg0);
void func_82400880(void);
s32 func_824008C4(s32 arg0);
void func_824009AC(void);
s32 func_82400A9C(s32 arg0, s32 arg1);
void Fragment13_DrawClippedTextureRect(f32 arg0, f32 arg1, f32 arg2, f32 arg3, s16 arg4, s16 arg5, f32 arg6, f32 arg7);
void func_82401000(void);
void func_82401198(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void Fragment13_DrawTexturedPanelBorder(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void Fragment13_DrawPanelCorners(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void Fragment13_DrawColoredPanelFill(s32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 *arg4);
void Fragment13_DrawSelectionFooter(s32 arg0, void *arg1);
void func_824021AC(s32 arg0, void *arg1);
void func_8240227C(s32 arg0, void *arg1);
void Fragment13_DrawTintedPanel(void *context, s32 x_center, s32 y_center, u16 *size, void *selector, f32 amount, u8 *color);
void func_824027F4(void *arg0, s32 x_center, s32 y_center, u16 *size, void *arg4, f32 amount);
void Fragment13_DrawSelectionHeader(s32 arg0, void *arg1);
s32 func_824029E4(struct Fragment13GroupedList *arg0, s16 arg1);
void *Fragment13_GetGroupedItemLabel(struct Fragment13GroupedList *arg0, s32 arg1, s16 arg2);
f32 func_82403F10(void);
void func_82403F58(void);
void func_82404000(void);
void func_824040A8(void);
void func_82404150(void);
void func_824041F8(void);
s32 func_82404230(void *arg0);
void func_8240429C(u8 *arg0);
s32 func_82404360(u8 *arg0);
s32 func_824043D8(void *arg0);
s32 func_82404430(u8 *arg0);
s32 Fragment13_HandleConfirmationInput(u8 *arg0);
s8 func_82404564(void *arg0);
void Fragment13_UpdateConfirmationDialog(u8 *arg0, void *arg1);
void Fragment13_DrawConfirmationDialog(struct Fragment13DialogView *arg0, void *arg1);
void Fragment13_InitGroupedList(struct Fragment13GroupedList *arg0);
void Fragment13_InitAvailableGroupedList(struct Fragment13GroupedList *arg0, s32 handle);
s32 Fragment13_HasSelectionChanges(struct Fragment13GroupSelection *arg0);
void Fragment13_LoadGroupSelections(struct Fragment13GroupSelection *arg0);
void Fragment13_ApplyGroupSelections(struct Fragment13GroupSelection *arg0);
s32 func_82404DD8(u8 *arg0);
void Fragment13_UpdateGroupTransition(void *arg0);
void func_82404F64(void *arg0);
void func_82404FE8(s16 *arg0, s16 *arg1, void *arg2);
void func_8240504C(void *arg0, s32 arg1);
void Fragment13_LerpRgb(void *arg0, void *arg1, void *arg2, f32 arg3);
void func_824054E4(u8 *arg0, u8 *arg1, u8 *arg2, f32 arg3);
void func_82405718(void *dst, void *state);
void Fragment13_UpdateSceneLightNode(s32 arg0, void *arg1);
void Fragment13_UpdateSceneDirectionalLightNode(s32 arg0, void *arg1);
void func_82405A58(s32 arg0, void *arg1);
void Fragment13_UpdateClockHourHand(s32 arg0, void *arg1); // PORT: as defined in src/fragments/my_room/fragment13_EEC50.c
void Fragment13_UpdateClockMinuteHand(s32 arg0, void *arg1); // PORT: as defined in src/fragments/my_room/fragment13_EEC50.c
void func_82405BAC(s32 arg0, void *arg1); // PORT: as defined in src/fragments/my_room/fragment13_EEC50.c
void Fragment13_ResetGroupCamera(struct Fragment13CameraState *arg0);
s32 func_82405EE0(s32 arg0, void *arg1); // PORT: as defined in src/fragments/my_room/fragment13_EEC50.c
s32 Fragment13_StepVectorToward(Vec3f *arg0, Vec3f *arg1, f32 step);
void func_82406060(void *arg0);
void func_8240641C(void *arg0);
void Fragment13_UpdateGroupListTransition(void *arg0, void *arg1);
void Fragment13_UpdateGroupScene(u8 *arg0, void *arg1);
s32 func_82406CCC(u8 *arg0);
void func_82406CDC(void *arg0, void *arg1);
f32 func_82407088(void *arg0);
f32 Fragment13_GetInterpolatedListPosition(void *arg0);
s32 Fragment13_FindNearestGroup(Vec3f *arg0);


void func_82401DD4(void *arg0);
void func_82401E30(s32 arg0, s32 arg1);
void func_82401F08(s32 arg0, s32 arg1);
void func_82401FE0(s32 arg0, s32 arg1);
void Fragment13_DrawScrollIndicatorPanel(void *arg0, void *list, f32 selection, s16 group, f32 amount, s32 base_y, s32 show, s32 direction);
void Fragment13_DrawScrollingLabelPanel(void *context, void *list, f32 selection, s16 group, f32 amount, s32 base_y, s32 show, s32 direction);
void Fragment13_DrawPageIndicatorPanel(void *arg0, s32 group, f32 amount, s32 end, s32 start, f32 progress);
void func_82403624(void *arg0, void *arg1, s32 group, f32 amount, s32 end, s32 start, f32 progress);
void func_82403C84(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
s32 func_824048A0(void *arg0, s32 arg1);
s32 Fragment13_GetGroupedListItem(struct Fragment13GroupedList *arg0, s32 group, s32 index);
void func_824050A8(void *arg0, f32 arg1);
void func_82405494(void *arg0, void *arg1, void *arg2, f32 arg3);
void func_82406560(void *arg0);
// PORT: My Room in a widescreen picture (fragment13_EEC50.c)
s32 MyRoom_WideMargin(void);
s32 MyRoom_FrameShift(void);
void MyRoom_BeginWide2D(void);
void MyRoom_EndWide2D(void);
void MyRoom_SetViewScissor(void);
void MyRoom_DrawWideBackdrop(void);
void MyRoom_BuildUpFrameEdgeInMargins(void);

#endif // _FRAGMENT13_H_
