#ifndef _FRAGMENT35_H_
#define _FRAGMENT35_H_

#include "global.h"

typedef struct {
    u16 values[3];
} Value_88600020;

typedef struct Fragment35MembershipState {
    s32 mode;
    u8 unk_04[624];
    u8 flags[277];
    u8 unk_389[11];
} Fragment35MembershipState;

// PORT: two texture records (ResourceManager_GetTexture results); the N64 kept them as 4-byte words. The type previews point at the
// pairs D_886018A8 (file 2 entries 0/1) and D_886018B0 (entries 5/6); D_88601930 holds the pair in use.
typedef struct Fragment35TexturePair {
    u8 *first;
    u8 *second;
} Fragment35TexturePair;
extern Fragment35TexturePair D_886018A8; // was D_886018A8/D_886018AC
extern Fragment35TexturePair D_886018B0; // was D_886018B0/D_886018B4

typedef struct Fragment35TypePreview {
    s32 unk_00;
    /* Low command-byte parameter of gDPSetPrimColor in func_88600D64. */
    u8 lod_fraction;
    Color_RGBA8 primary;
    Color_RGBA8 secondary;
    s8 unk_0D, unk_0E, unk_0F, unk_10, unk_11, unk_12, unk_13, unk_14;
    f32 scale_x, scale_y;
    Fragment35TexturePair *textures;
} Fragment35TypePreview;

typedef struct {
    u8 pad[4];
    s16 unk4;
    s16 unk6;
} Func886013BCRecord;

/* Function prototypes */
void func_88600020(u8 *arg0);
void func_88600074(u8 *arg0);
u8 func_886000C8(u16 species);
void func_88600170(s32 x, s32 y, s8 type);
void func_88600270(void);
s32 func_8860043C(s32 arg0);
void func_8860047C(void);
void func_88600578(void);
void func_886006B8(s32 arg0, u8 arg1);
void func_88600860(s32 first_type, s32 second_type, s32 mode, u8 step);
void func_88600C38(u16 species, s32 mode);
void func_88600CC8(u16 species);
void func_88600D64(s32 translucent);
void func_886014D8(void *arg0);


void func_886013BC(void *arg0, s32 arg1);

#endif // _FRAGMENT35_H_
