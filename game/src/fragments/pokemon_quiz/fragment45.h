#ifndef _FRAGMENT45_H_
#define _FRAGMENT45_H_

#include "global.h"
#include "4EE50.h" // PORT: UiNode
#include "controller.h"
#include "4F800.h" // PORT: UiTree_Draw
#include "4420.h" // PORT: BinArchive
#include "port_endian.h"
#include "47580.h" // PORT: struct FontItemGroup
#include "fragments/academy_shared_library/fragment43.h" // PORT: the Academy library, declared once



typedef struct Fragment45Color {
    /* 0x0 */ u8 unk_0;
    /* 0x1 */ u8 r;
    /* 0x2 */ u8 g;
    /* 0x3 */ u8 b;
} Fragment45Color;

typedef struct TextCallbackColorBytes { u8 bytes[4]; } TextCallbackColorBytes;


typedef struct { u16 a; u16 b; } P2;

typedef struct { u8 pad0[4]; s16 a; s16 b; u8 pad8[0x8C]; } F45Row;


typedef struct {
    u8 pad[8];
    s16 x;
    s16 y;
} Fragment45B96CState;

// PORT: one quiz player's row (D_8AB12CB0[4]; 0x94 bytes each on the N64).
// Offsets below are the N64 ones, read off the code that touches each field.
typedef struct QuizPlayerRow {
    /* 0x00 */ s16 unk_00;      // non-zero when this player slot is in the game
    /* 0x02 */ s16 unk_02;      // drawn through TextNumber_DrawCallback
    /* 0x04 */ s16 unk_04;      // 0/1/2
    /* 0x06 */ s16 unk_06;
    /* 0x08 */ s32 unk_08;
    /* 0x0C */ s32 unk_0C;
    /* 0x10 */ s16 unk_10;
    /* 0x12 */ u8 unk_12[2];
    /* 0x14 */ UiNode *node;    // 'cor5'..'cor8'
    /* 0x18 */ F43_49A8State sprite; // bound to node by func_8AC05E40
    /* 0x90 */ s16 delay_frames;
    /* 0x92 */ s16 correct_chance;
} QuizPlayerRow; // N64 0x94
typedef QuizPlayerRow TextMode8AnswerRow;

// PORT: a player's bouncing icon (D_8AB16548[4]; 0x90 bytes each on the N64).
typedef struct QuizBounceIcon {
    /* 0x00 */ UiNode *node;
    /* 0x04 */ f32 scale;        // target of sprite.scaleX
    /* 0x08 */ s16 mode;         // 0 idle pulse, 1 bounce, 2 shake
    /* 0x0A */ s16 baseX;
    /* 0x0C */ s16 baseY;
    /* 0x0E */ s16 unk_0E;
    /* 0x10 */ s16 curY;
    /* 0x12 */ s16 unk_12;
    /* 0x14 */ s16 velocity;
    /* 0x16 */ s16 shakeTimer;
    /* 0x18 */ F43_49A8State sprite;
} QuizBounceIcon; // N64 0x90
extern QuizBounceIcon D_8AB16548[4];
void func_8AB01378(void *page, UiNode *node, s16 player);
void TextNumber_DrawCallback(s32 phase, UiNode *node); // PORT: register with a (UiNodeCallback) cast; callers ignore the result
s32 TextLabel_DrawCallback(s32 phase, UiNode *node);
void func_8AB00B98(UiNode *textNode, u32 rgba); // sets both text colours
s32 func_8AB01C04(s32 mode, UiNode *node);
s32 func_8AB01C88(s32 mode, UiNode *node);


/* Function prototypes */
void func_8AB00020(void);
void func_8AB00084(void);
s32 func_8AB0019C(void);
void func_8AB0026C(s16 arg0, s16 arg1);
void func_8AB003A4(s32 archive);
void func_8AB003C4(s32 entry);
void func_8AB00478(void);
void func_8AB004E0(void);
void func_8AB005B0(void);
void func_8AB01288(void);
void func_8AB012A4(void);
s32 func_8AB01340(s16 arg0);
void func_8AB01728(void);
void func_8AB01ECC_padding(void);
void TextPreview_InitializeModel(s16 species);
void func_8AB01F80(s16 arg0);
void func_8AB01FBC(void);
void TextPreview_DrawRgba16Rect(s16 x, s16 y, s16 width, s16 height, void *image, s16 stride);
void TextPreview_DrawImage80(s32 x, s32 y, u8 *image, s16 lod_fraction);
void TextChoice_ShuffleAndRefresh(void);
void func_8AB029BC(u16 count, u16 start);
void TextReference_BuildShuffledRange(u16 count, u16 start);
s32 func_8AB02BA8(void);
s32 func_8AB02C20(void);
s32 func_8AB02CB4(void);
void TextReference_BuildModeSelection(void);
void * func_8AB02EF8(void);
void func_8AB02FE0(u16 arg0, u8 *arg1, u16 arg2);
void func_8AB03064(u8 *arg0, u16 arg1, u16 arg2);
void func_8AB030BC(u8 *arg0, u16 arg1, u16 arg2, u16 arg3);
void func_8AB0318C(void);
s32 func_8AB03194(void);
void func_8AB0322C(void);
void func_8AB03394(void);
void TextHighlight_AnimateScales(void);
void func_8AB04038(void);
void func_8AB04210(void);
void func_8AB04AE4(void);
void TextPanels_UpdateVisibility(void);
void TextInterface_DrawMarkers(void);
void func_8AB04ED8(void);
void func_8AB04ED8_padding(void);
s32 func_8AB051AC(s32 arg0);
void func_8AB05254(void);
void TextInterface_RunMainLoop(void);
s32 TextInterface_Run(s32 arg0, u8 *configuration);
void func_8AB05A00(void);
void * func_8AB05B88(void);
void func_8AB06270(F43_49A8State *arg0, u16 arg1);
void * func_8AB080A0(void);
s32 func_8AB092F4(void);
void func_8AB09418(QuizPlayerRow *arg0);
void func_8AB09428(void);
void func_8AB09DCC(QuizPlayerRow *arg0, s32 arg1);
void func_8AB0A1A4(void);
void * func_8AB0A950(void);
s32 func_8AB0BE4C(void);
void func_8AB0BF70(QuizPlayerRow *arg0);
void func_8AB0BF80(void);
void func_8AB0C7C0(QuizPlayerRow *arg0, s32 arg1);
void func_8AB0CBCC(void);
void TextMode8_InitCpuAnswerSettings(void);
s32 TextMode8_ChooseCpuAnswerMask(TextMode8AnswerRow *row);
void * func_8AB0D5F4(void);
s32 TextMode8_RevealPromptText(void);
void func_8AB0E9D8(QuizPlayerRow *arg0);
void TextMode8_HandleAnswerInput(void);
s32 func_8AB0EED8(s32 arg0);
s32 func_8AB0F760(s32 arg0, UiNode *arg1);
void * func_8AB0F87C(void);
void func_8AB0FE08(void);


s16 func_8AB001D8(s16 arg0);
s32 func_8AB002F8(s16 arg0, s16 arg1);
void func_8AB00858(s32 arg0, s32 arg1);
void func_8AB009E0(s32 arg0, s32 arg1);
void func_8AB00BA4(s32 event, s32 parameter, s32 variant);
void func_8AB00BC4(s16 arg0, s16 arg1, s16 arg2, u8 arg3, u8 arg4, u8 arg5);
void func_8AB00FF8(s16 arg0, s16 arg1);
void func_8AB01140(s16 arg0, s16 arg1);
void func_8AB0130C(s16 arg0);
void func_8AB01414(s16 arg0);
void func_8AB01454(s16 arg0);
void func_8AB016E4(u8 arg0);
void func_8AB019B8(s16 arg0, s16 arg1, void *arg2);
void func_8AB0234C(void);
void TextReference_BuildShuffledPairs(u16 count, u16 start);
u8 * TextReference_GetText(u8 *references, u16 entry_index);
void TextRow_SetOrangeState(s16 row_index);
void func_8AB03DFC(s16 arg0, s16 arg1);
void func_8AB04EE8(s32 arg0);
s32 func_8AB05A6C(s32 arg0, UiNode *arg1);
s32 func_8AB062C4(s32 arg0);
void func_8AB064C4(s32 arg0);
s32 func_8AB06650(s32 arg0);
s32 func_8AB066B4(s32 arg0);
s32 func_8AB06718(s32 arg0);
s32 func_8AB0683C(s32 arg0);
s32 func_8AB0699C(s32 arg0);
int func_8AB06AE8(s32 arg0);
s32 func_8AB06D78(s32 arg0);
s32 func_8AB07128(s32 arg0);
s32 func_8AB072EC(s32 arg0);
s32 func_8AB073F4(s32 arg0);
s32 func_8AB07538(s32 arg0);
s32 func_8AB07A34(s32 arg0);
s32 func_8AB07C34(s32 arg0);
s32 func_8AB07DC4(s32 arg0);
s32 func_8AB07E6C(s32 arg0);
s32 func_8AB07F80(s32 arg0);
s32 func_8AB0896C(s32 arg0);
void func_8AB08B14(s32 arg0);
s32 func_8AB08C6C(s32 arg0);
s32 func_8AB08CD0(s32 arg0);
s32 func_8AB08D3C(s32 arg0);
s32 func_8AB08DBC(s32 arg0);
s32 func_8AB08F58(s32 arg0);
s32 func_8AB090B8(s32 mode);
s32 func_8AB099BC(s32 arg0);
s32 func_8AB09A28(s32 arg0);
s32 func_8AB09BD8(s32 arg0);
s32 func_8AB09E28(s32 phase);
s32 func_8AB09FC4(s32 arg0);
s32 func_8AB0A074(s32 arg0);
s32 func_8AB0A2D8(s32 arg0);
s32 func_8AB0A720(s32 arg0);
s32 func_8AB0A8D4(s32 arg0);
s32 func_8AB0B24C(s32 arg0);
void func_8AB0B3F4(s32 arg0);
s32 func_8AB0B54C(s32 arg0);
s32 func_8AB0B5E0(s32 arg0);
s32 func_8AB0B67C(s32 arg0);
s32 func_8AB0B6E0(s32 arg0);
s32 func_8AB0B74C(s32 arg0);
s32 func_8AB0B7CC(s32 arg0);
s32 func_8AB0B96C(s32 arg0);
s32 func_8AB0BACC(s32 arg0);
s32 func_8AB0C414(s32 arg0);
s32 func_8AB0C5CC(s32 arg0);
s32 func_8AB0C7FC(s32 arg0);
s32 func_8AB0C9B8(s32 arg0);
s32 func_8AB0CA58(s32 arg0);
s32 func_8AB0CD00(s32 arg0);
s32 func_8AB0D08C(s32 arg0);
s32 func_8AB0D20C(s32 arg0);
s32 TextMode8_UpdateState(s32 state);
void TextMode8_DrawState(s32 state);
s32 func_8AB0E21C(s32 arg0);
s32 func_8AB0E280(s32 arg0);
s32 func_8AB0E2EC(s32 arg0);
s32 TextMode8_HandlePromptState(s32 phase);
s32 func_8AB0E4BC(s32 arg0);
s32 TextMode8_HandlePrePromptState(s32 phase);
s32 func_8AB0EF44(s32 arg0);
s32 func_8AB0F0A8(s32 arg0);
void func_8AB0F29C(QuizPlayerRow *arg0, s32 arg1);
s32 TextMode8_HandleRowCleanupState(s32 phase);
s32 func_8AB0F484(s32 arg0);
s32 func_8AB0F518(s32 arg0);
s32 func_8AB0F5F8(s32 arg0);
s32 func_8AB0FE10(s32 arg0);
void func_8AB0FF40(s32 state);
s32 func_8AB1007C(s32 arg0);
s32 func_8AB100E0(s32 arg0);
s32 func_8AB10144(s32 arg0);
s32 func_8AB10248(s32 arg0);
s32 func_8AB103B0(s32 arg0);
s32 func_8AB104FC(s32 mode);
s32 func_8AB1075C(s32 arg0);
s32 func_8AB10AD0(s32 arg0);
s32 func_8AB10D30(s32 arg0);
s32 func_8AB10DE4(s32 arg0);
s32 func_8AB10F14(s32 arg0);


extern s16 D_8AB12690;
extern s16 D_8AB12692;
extern s16 D_8AB1269C;
extern u8 D_8AB126A8[];
extern u8 D_8AB127A8[];
extern u8 D_8AB12F00[0x1000];
extern UiNode *D_8AB14268[4]; // 'cor1'..'cor4'
extern F43_49A8State D_8AB14278[4];
extern UiNode *D_8AB14458[4]; // 'cbu1'..'cbu4'
extern F43_49A8State D_8AB14468[4];
extern s16 D_8AB14668;
extern s16 D_8AB1466A;
extern s16 D_8AB17238;

extern UiNode *D_8AB12688;

extern UiNode *D_8AB16D08;

extern UiNode *D_8AB16A58;

extern UiNode *D_8AB16FC8;

extern UiNode *D_8AB16974;

extern UiNode *D_8AB16E3C;

extern UiNode *D_8AB16E40;

extern UiNode *D_8AB16E44;

extern UiNode *D_8AB16E48;

extern UiNode *D_8AB17380;

extern UiNode *D_8AB1725C;

extern UiNode *D_8AB16960;

extern UiNode *D_8AB168D0;

extern UiNode *D_8AB167AC;

/* Accessed through D_8AB13F28 in fragment pokemon_quiz; fields are the offsets those accesses use. */
extern ControllerState D_8AB13F00; // copy of the selected port's state
extern ControllerState *D_8AB13F28;

extern UiNode *D_8AB16E4C;

extern UiNode *D_8AB11D04; // PORT: a UI node (was a struct of its N64 offsets)

extern UiNode *D_8AB16B9C;

extern UiNode *D_8AB1740C;

extern UiNode *D_8AB1695C;

extern UiNode *D_8AB16968;

extern UiNode *D_8AB17250;

extern UiNode *D_8AB17410;

extern UiNode *D_8AB167A0;

extern UiNode *D_8AB16970;

extern UiNode *D_8AB1696C;

extern UiNode *D_8AB16978;

extern UiNode *D_8AB16964;

extern UiNode *D_8AB16A0C;

extern UiNode *D_8AB16CF0;

extern UiNode *D_8AB16F64;

extern UiNode *D_8AB16FA0;

extern UiNode *D_8AB17220;

extern UiNode *D_8AB141AC; // PORT: a UI node (was a struct of its N64 offsets)

extern UiNode *D_8AB141B0;

extern UiNode *D_8AB141B4;

extern UiNode *D_8AB141B8;

extern UiNode *D_8AB141BC;

extern UiNode *D_8AB141C0;

extern UiNode *D_8AB16A40;

extern u32 D_8AB1268C;
extern UiNode *D_8AB12678[4]; // 'anb1'..'anb4'; D_8AB12668[4..7] on the N64
extern UiNode *D_8AB12668[8]; // 'ans1'..'ans4', then the D_8AB12678 nodes (one walk covers both)
extern UiNode *D_8AB1266C;
extern UiNode *D_8AB12670;
extern UiNode *D_8AB12674;
extern UiNode *D_8AB1267C;
extern UiNode *D_8AB12680;
extern UiNode *D_8AB12684;
extern u8 D_8AB12BA8[];
extern Sprite43Tile D_8AB16508; // copied from one of the D_8AB11060.. templates
extern UiNode *D_8AB11D00;
/* RGBA16 preview image handle: set from ResourceManager_LoadImage, passed to func_8AC00F04 (s32). */
extern void *D_8AB11D08; // PORT: void * (was u32): holds ResourceManager_LoadImage's image
/* Flag cleared to 0 in three fragment45 files; fragment45_2251A0.c also reads the word at
   + arg0 * 0x94 through a (u8 *) cast. */

extern struct FontItemGroup D_8AB16478[9]; // PORT: font queues (0x10 bytes each on the N64, 0x20 on the host; was u8[])

// PORT: Quiz UI nodes and Academy-library states, moved from variables.h with host types (they held N64 pointers as words).
extern UiNode *D_8AB14190;
// PORT: one answer picture (D_8AB141D8[4]; 0x10 bytes each on the N64). userData of the 'pic1'..'pic4' nodes.
typedef struct QuizAnswerPicture {
    /* 0x00 */ UiNode *label;   // the answer text node, D_8AB12668[i]
    /* 0x04 */ u8 *texture;     // 0xC80-byte buffer (40x40 RGBA16)
    /* 0x08 */ s16 entry;       // archive entry loaded into texture
    /* 0x0C */ s32 loaded;
} QuizAnswerPicture;
extern QuizAnswerPicture D_8AB141D8[4];
extern UiNode *D_8AB141C8[4];
extern UiNode *D_8AB141CC;
extern UiNode *D_8AB141D0;
extern UiNode *D_8AB141D4;
extern UiNode *D_8AB167A4;
extern UiNode *D_8AB167A8;
extern UiNode *D_8AB168B0;
extern UiNode *D_8AB168B4;
extern UiNode *D_8AB168B8;
extern UiNode *D_8AB168BC;
extern UiNode *D_8AB168C0;
extern UiNode *D_8AB168C4;
extern UiNode *D_8AB168C8;
extern UiNode *D_8AB168CC;
extern F43_49A8State D_8AB168D8[1];
extern UiNode *D_8AB16954;
extern F43_49A8State D_8AB16980[1];
extern UiNode *D_8AB169F8;
extern UiNode *D_8AB169FC;
extern UiNode *D_8AB16A00;
extern UiNode *D_8AB16A04;
extern UiNode *D_8AB16A08;
extern UiNode *D_8AB16A10;
extern UiNode *D_8AB16A48[4];
extern UiNode *D_8AB16B60;
extern UiNode *D_8AB16B64;
extern UiNode *D_8AB16B68;
extern UiNode *D_8AB16B6C;
extern UiNode *D_8AB16B70[4];
extern UiNode *D_8AB16B74;
extern UiNode *D_8AB16B78;
extern UiNode *D_8AB16B7C;
extern UiNode *D_8AB16B80;
extern UiNode *D_8AB16B84;
extern UiNode *D_8AB16B88;
extern UiNode *D_8AB16B8C;
extern UiNode *D_8AB16B90;
extern UiNode *D_8AB16B94;
extern UiNode *D_8AB16B98;
extern F43_49A8State D_8AB16BA0;
extern UiNode *D_8AB16C20[4];
extern UiNode *D_8AB16C30;
extern DualTexture43State D_8AB16C38[1];
extern DualTexture43State D_8AB16C68[1];
extern UiNode *D_8AB16C98[4];
extern UiNode *D_8AB16CB0;
extern UiNode *D_8AB16CB8;
extern UiNode *D_8AB16CF8[4];
extern UiNode *D_8AB16E10;
extern UiNode *D_8AB16E14;
extern UiNode *D_8AB16E18;
extern UiNode *D_8AB16E1C;
extern UiNode *D_8AB16E20[4];
extern UiNode *D_8AB16E24;
extern UiNode *D_8AB16E28;
extern UiNode *D_8AB16E2C;
extern UiNode *D_8AB16E30;
extern UiNode *D_8AB16E34;
extern UiNode *D_8AB16E38;
extern F43_49A8State D_8AB16E50;
extern UiNode *D_8AB16ED0[4];
extern UiNode *D_8AB16EE0;
extern UiNode *D_8AB16EE4;
extern DualTexture43State D_8AB16EE8;
extern DualTexture43State D_8AB16F18;
extern UiNode *D_8AB16F48[4];
extern UiNode *D_8AB16F58;
extern UiNode *D_8AB16F5C;
extern UiNode *D_8AB16FA8[4];
extern UiNode *D_8AB16FB8[4];
extern UiNode *D_8AB170D0;
extern UiNode *D_8AB170D4;
extern UiNode *D_8AB170D8;
extern UiNode *D_8AB170DC;
extern UiNode *D_8AB170E0[4];
extern UiNode *D_8AB170E4;
extern UiNode *D_8AB170E8;
extern UiNode *D_8AB170EC;
extern UiNode *D_8AB170F0;
extern UiNode *D_8AB170F4;
extern UiNode *D_8AB170F8;
extern UiNode *D_8AB170FC;
extern UiNode *D_8AB17100;
extern UiNode *D_8AB17104;
extern UiNode *D_8AB17108;
extern UiNode *D_8AB1710C;
extern F43_49A8State D_8AB17110; // the image state of D_8AB1710C ('abu1')
extern UiNode *D_8AB17190[4];
extern UiNode *D_8AB171A0;
extern DualTexture43State D_8AB171A8;
extern DualTexture43State D_8AB171D8;
extern UiNode *D_8AB17208[4];
extern UiNode *D_8AB17218;
extern UiNode *D_8AB17228;
extern F43_49A8State D_8AB17388[1];
extern UiNode *D_8AB17404;
#endif // _FRAGMENT45_H_

extern QuizPlayerRow D_8AB12CB0[4];

extern s32 D_8AB14188; // current state number of the running quiz mode

extern UiNode *D_8AB16C24;
extern UiNode *D_8AB16C28;
extern UiNode *D_8AB16C2C;
extern UiNode *D_8AB16C9C;
extern UiNode *D_8AB16CA0;
extern UiNode *D_8AB16CA4;
extern UiNode *D_8AB16CA8;
extern UiNode *D_8AB16F4C;
extern UiNode *D_8AB16F50;
extern UiNode *D_8AB16F54;
extern u16 *D_8AB11D10[598]; // the quiz archive's entries (u16 lists, swapped to host order at load)
extern u16 *D_8AB14198;      // the list func_8AB03194 copies (one of D_8AB11D10)
