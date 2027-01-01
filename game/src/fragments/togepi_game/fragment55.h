#ifndef _FRAGMENT55_H_
#define _FRAGMENT55_H_

#include "global.h"
#include "geo.h"

typedef struct {
    s32 mode;
    s32 unk04[3];
    s32 time;
    s32 unk14[2];
    f32 unk1C;
    f32 unk20;
    f32 unk24;
    f32 unk28;
    s32 unk2C[1];
    s32 transition_mode;
    s32 unk34[2];
    s32 animation_frame;
    s32 unk40;
    s32 unk44[1];
    s32 exit_result;
    s32 unk4C;
    s32 unk50[5];
    s32 unk64;
} Stage55MainState;

typedef struct {
    s32 resource_index;
    s32 unk04[3];
} Stage55Slot;

// PORT: a display object (model instance) of the minigame, as the host struct. Its N64 layout (0x168 bytes) put the
// position at 0x24 and the scale at 0x30; the host's is 0x198 bytes (pointers are 8 bytes) with them at 0x3C and 0x48,
// so this fragment's raw offsets were rewritten to fields.
typedef S1_unk_D_86002F58_004_000 Row86706A30;

// PORT: this fragment reaches the object's fields by their N64 offsets (PF/PI/PH below); these map each offset it uses to
// the host field. An offset with no entry stops the game, naming it.
void Stage55_BadObjectOffset(s32 offset, const char *kind);
static inline f32 *Stage55Obj_F32(Row86706A30 *o, s32 off) {
    switch (off) {
    case 0x24: return &o->unk_024.x;
    case 0x28: return &o->unk_024.y;
    case 0x2C: return &o->unk_024.z;
    case 0x30: return &o->unk_030.x;
    case 0x34: return &o->unk_030.y;
    case 0x38: return &o->unk_030.z;
    case 0xAC: return &o->anchors[0].position.x;
    case 0xB0: return &o->anchors[0].position.y;
    case 0xB4: return &o->anchors[0].position.z;
    }
    Stage55_BadObjectOffset(off, "f32");
    return &o->unk_024.x;
}
static inline s32 *Stage55Obj_S32(Row86706A30 *o, s32 off) {
    switch (off) {
    case 0x14: return (s32 *)&o->unk_000.unk_14;
    case 0x48: return (s32 *)&o->unk_040.unk_08;
    case 0x4C: return (s32 *)&o->unk_040.unk_0C;
    }
    Stage55_BadObjectOffset(off, "s32");
    return (s32 *)&o->unk_000.unk_14;
}
static inline s16 *Stage55Obj_S16(Row86706A30 *o, s32 off) {
    switch (off) {
    case 0x18: return &o->animType;
    case 0x1A: return &o->modelId;
    case 0x1E: return &o->unk_01E.x;
    case 0x20: return &o->unk_01E.y;
    case 0x22: return &o->unk_01E.z;
    }
    Stage55_BadObjectOffset(off, "s16");
    return &o->unk_01E.x;
}
// PORT: PUH reads the angle unsigned (retail's lhu): signed, a turn to the left gave a negative sine table index
static inline u16 *Stage55Obj_U16(Row86706A30 *o, s32 off) { return (u16 *)Stage55Obj_S16(o, off); }
// raw accessors for everything that is not a display object (the per-player state, the main state)
static inline f32 *Stage55Raw_F32(void *p, s32 off) { return (f32 *)((u8 *)p + off); }
static inline s32 *Stage55Raw_S32(void *p, s32 off) { return (s32 *)((u8 *)p + off); }
static inline s16 *Stage55Raw_S16(void *p, s32 off) { return (s16 *)((u8 *)p + off); }
static inline u16 *Stage55Raw_U16(void *p, s32 off) { return (u16 *)((u8 *)p + off); }
#define PF(p, o) STAGE55_FIELD(p, o, Stage55Obj_F32, Stage55Raw_F32)
#define PI(p, o) STAGE55_FIELD(p, o, Stage55Obj_S32, Stage55Raw_S32)
#define PH(p, o) STAGE55_FIELD(p, o, Stage55Obj_S16, Stage55Raw_S16)
#define PUH(p, o) STAGE55_FIELD(p, o, Stage55Obj_U16, Stage55Raw_U16)
#define STAGE55_FIELD(p, o, objfn, rawfn) (*_Generic((p), Row86706A30 *: objfn, default: rawfn)((p), (o)))

typedef struct State86703DF4 {
    u8 pad00[8];
    s32 unk08;
    u8 pad0C[4];
    f32 unk10;
    s32 unk14;
    s32 unk18;
    f32 unk1C;
    s32 unk20;
    u8 pad24[8];
    s32 unk2C;
    u8 pad30[8];
    s32 unk38;
    u8 pad3C[12];
    s32 unk48;
    s32 unk4C;
    u8 pad50[4];
    s32 unk54;
    f32 unk58;
    f32 unk5C;
    s32 unk60;
    s32 unk64;
    s32 unk68;
    s32 unk6C;
    u8 pad70[4];
    s32 unk74;
    u8 pad78[4];
    s32 unk7C;
    u8 pad80[4];
    f32 unk84;
    u8 pad88[12];
    s32 unk94;
    u8 pad98[4];
    s32 unk9C;
    s32 unkA0;
    s32 unkA4;
    u8 padA8[4];
} State86703DF4;

typedef struct {
    u8 unk00[0x24];
    s32 count;
    f32 offset;
    u8 unk2C[0x80];
} Stage55ScrollState;

typedef struct {
    f32 unk00;
    u8 pad04[0x10];
    s32 unk14;
    u8 pad18[0x08];
    s32 unk20;
    u8 pad24[0x14];
} Stage55RankCtx;

typedef struct {
    f32 unk00; f32 unk04; f32 unk08; f32 unk0C; s32 unk10; s32 unk14;
    s32 unk18; s32 unk1C; s32 unk20; s32 unk24; u8 pad28[4]; s32 unk2C; s32 unk30; s32 unk34;
} Ent86728328;
extern Ent86728328 D_86728328[4]; // PORT: real extent: one 0x38-byte record per player (splat cut it at sub-labels)

typedef struct { s32 v[4]; } Flags8670C0D8;

typedef struct { u8 unk00[0x10]; f32 score; u8 unk14[0x10]; s32 whole; f32 fraction; s32 mode; u8 unk30[0x58]; s32 sound14; s32 sound32; u8 unk90[0x1C]; } Stage55SoundState;


typedef struct { u8 unk00[0x94]; s32 mode; u8 unk98[0x14]; } Stage55FadeState;

typedef struct { s32 index; u8 unk04[0xA8]; } Stage55VariantIndex;

typedef struct { u8 pad38[0x38]; s32 index; u8 pad3C[0x0C]; f32 out48; f32 out4C; f32 out50; f32 in54; f32 out58; } State86706A30;


/* Function prototypes */
void func_86700020(s32 arg0, s32 arg1);
void func_867000C8(s32 arg0, s32 arg1);
void Stage55_DrawAnimatedResource(s32 arg0, s32 arg1);
void func_86700318(s32 arg0, s32 arg1);
void func_86700418(s32 arg0, s32 arg1);
void func_86700588(s32 arg0, s32 arg1);
void func_867006C4(s32 arg0, s32 arg1);
void func_867007B4(s32 arg0, S1_GraphNode *arg1); // PORT: node whose unk_14 is the player index
void func_86701224_padding(void);
void func_8670211C(void);
void func_867035A8(void);
void func_86703DF4_padding(void);
void func_86703F9C(void);
void Stage55_UpdateModelFade(s32 arg0);
s32 func_8670675C(s32 arg0, S1_unk_D_86002F34_00C *arg1); // PORT: camera node
s32 GeoCallback_OrientToCamera(s32 arg0, SceneDirectionalLight *arg1);
void func_867068DC(void);
void D_867068E4(void);
void func_86706A30(void);
void func_86707E2C(void);
void func_867086E4(void);
void func_867086EC(void);
void func_86708720(void);
void func_86708944(void);
void Stage55_UpdateTransition(void);
void func_86709040(void);
s32 func_867090A8(void);
void func_86709128(void);
void func_86709130(void);
void func_8670972C(void);
void func_867097D8(void);
void Stage55_UpdateResourcePools(void);
void func_86709AD0(void);
void func_8670A07C(void);
void func_8670A404(void);
void Stage55_RunStage(void);
s32 func_8670A96C(s32 arg0, u8 *arg1);


s32 func_86700FD4(s32 arg0, s32 arg1);
s32 func_8670122C(s32 arg0);
void func_86701C6C(s32 idx);
void func_86702434(void);
void func_86702B28(void);
void func_86702E50(s32 idx);
void func_867036B4(s32 arg0);
s32 func_867037B8(s32 arg0, f32 arg1, f32 arg2);
s16 func_86703D98(s8 arg0, s8 arg1);
void func_86703DF4(s32 arg0);
void func_86703E9C(s32 arg0);
void Stage55_UpdateModelSounds(s32 arg0);
void func_867043AC(s32 arg0, S1_GraphNode *arg1); // PORT: object node
void Stage55_SpawnVariantEffect(s32 arg0);
void func_86706AC8(s32 arg0);
void func_86706B88(void);
void func_86706D3C(s32 arg0);
void func_86708B18(void);
s32 func_8670A4D4(s32 arg0);


extern s32 D_8670B3D8;
extern f32 D_8670BAE8[24]; // PORT: sized to D_8670BB48 (sub-label D_8670BAEC)
extern f32 D_8670BE7C;
extern s16 D_8670BE80;
extern s16 D_8670BE84;
extern Stage55Slot D_8670C980[4][60];
extern void *D_8670FF08[12]; // PORT: pointers (were s32)
extern Row86706A30 D_867100C8[4];
extern S1_GraphNode D_8670C6D0[1]; // PORT: a graph container node (GeoNode_CreateContainer), host-sized
extern S1_GraphNode D_8670C6E8[1]; // PORT: a graph container node (GeoNode_CreateContainer), host-sized
extern S1_GraphNode D_8670C700[1]; // PORT: a graph container node (GeoNode_CreateContainer), host-sized
extern S1_GraphNode D_8670C718[1]; // PORT: a graph container node (GeoNode_CreateContainer), host-sized
extern S1_GraphNode D_8670C730[1]; // PORT: a graph container node (GeoNode_CreateContainer), host-sized
extern S1_GraphNode D_8670C748[1]; // PORT: a graph container node (GeoNode_CreateContainer), host-sized
extern S1_GraphNode D_8670C760[1]; // PORT: a graph container node (GeoNode_CreateContainer), host-sized
extern S1_GraphNode D_8670C778[1]; // PORT: a graph container node (GeoNode_CreateContainer), host-sized
extern S1_GraphNode D_8670C790[1]; // PORT: a graph container node (GeoNode_CreateContainer), host-sized
extern S1_GraphNode D_8670C7A8[1]; // PORT: a graph container node (GeoNode_CreateContainer), host-sized
extern S1_GraphNode D_8670C7C0[1]; // PORT: a graph container node (GeoNode_CreateContainer), host-sized
extern S1_GraphNode D_8670C7D8[1]; // PORT: a graph container node (GeoNode_CreateContainer), host-sized
extern S1_GraphNode D_8670C7F0[1]; // PORT: a graph container node (GeoNode_CreateContainer), host-sized
extern S1_GraphNode D_8670C808[1]; // PORT: a graph container node (GeoNode_CreateContainer), host-sized
extern S1_GraphNode D_8670C820[1]; // PORT: a graph container node (GeoNode_CreateContainer), host-sized
extern Fragment64PanelState D_8670D8B8; // PORT: host-sized
extern MinigameInstructions D_8670D880; // PORT: host-sized (0x38 on the N64)
extern MinigamePlayerGlow D_8670D920; // PORT: host-sized (0x28 on the N64)
extern MinigameModelSlot D_8670D960[8], D_8670E5D8[12], D_8670F880[4]; // PORT: slot pools (func_87F0252C)
extern Row86706A30 D_867276F0[4];
extern Row86706A30 D_86710C20[4];
extern Row86706A30 D_867111C0[4];
extern Row86706A30 D_86710668[4];
extern Row86706A30 D_86711760[4][60];
extern State86703DF4 D_86728408[12]; // PORT: real extent (splat cut it at sub-labels)

/* Accessed through D_8670FEB0 in fragment togepi_game; fields are the offsets those accesses use. */
typedef struct unk_D_8670FEB0 {
    /* 0x00 */ char unk_00[US_JP(0x2180, 0x2018)];
    /* 0x2180 */ u8 unk_2180;
    /* 0x2181 */ s8 unk_2181;
    /* 0x2182 */ u8 unk_2182;
} unk_D_8670FEB0;
extern unk_D_8670FEB0 *D_8670FEB0;

#endif // _FRAGMENT55_H_
