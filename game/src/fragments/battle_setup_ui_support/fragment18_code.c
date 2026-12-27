#include "global.h"
#include "fragment18.h"
#include "44E70.h"
#include "47580.h"
#include "4CC20.h"
extern void GfxRect_DrawTextured(s16 x, s16 y, s16 width, s16 height, s16 s, s16 t, s16 dsdx, s16 dtdy, s32 cycle); // PORT: as defined in src/44E70.c

// PORT: the four banners, defined in C (D_81700DBC, D_81700DC0 and D_81700E40 were labels inside them)
s32 D_81700DA0;
unk_D_81700DB0 D_81700DB0[4];


extern s32 ResourceManager_LoadTextureFile(u16 arg0); // PORT: as defined in src/4CC20.c
void fragment18_main(unk_D_81700DB0 *arg0) { // PORT: typed
    _bzero(arg0, sizeof(unk_D_81700DB0));
    arg0->unk_00 = -1;
    arg0->unk_02 = -1;
    arg0->unk_04 = 0;
    arg0->font = 0;
    arg0->text = 0;
    arg0->flags = 0;
    arg0->unk_0E = 0;
    arg0->unk_10 = 0;
    arg0->width = 0;
    arg0->width_with_margin = 0;
    arg0->unk_16 = 0;
    arg0->unk_18 = 0;
    arg0->unk_1A = 0xFF;
    arg0->unk_1C = 0;
    arg0->unk_1E[0] = 0xFF;
    arg0->unk_1E[1] = 0xFF;
    arg0->unk_1E[2] = 0xFF;
    arg0->unk_1E[3] = 0xFF;
    arg0->unk_1E[4] = 0xFF;
    arg0->unk_1E[5] = 0xFF;
}

s32 func_817000A4(void) {
    s32 i;

    D_81700DA0 = 0;
    D_81700DA0 = ResourceManager_LoadTextureFile(0x13F);
    if (D_81700DA0 != 0) {
        ResourceManager_LoadTextureFile(0x11C);
        for (i = 0; i < 4; i++) {
            fragment18_main(&D_81700DB0[i]);
        }
    }
    return D_81700DA0;
}

void func_81700120(unk_D_81700DB0 *arg0)
{
  s16 temp_v0;
  s16 temp_v1;
  arg0->unk_0E = (s16) ((arg0->unk_0E) + 1);
  ;
  if ((arg0->unk_0E) < 5)
  {
    temp_v1 = arg0->unk_16;
    arg0->unk_10 = (s16) ((((s32) (((arg0->width_with_margin) - temp_v1) * (arg0->unk_0E))) / 5) + (arg0->unk_16));
    return;
  }
  arg0->unk_04 = 2;
  arg0->unk_0E = 0;
  arg0->unk_1C = 0;
  arg0->unk_10 = (s16) (arg0->width_with_margin);
}
void func_81700190(unk_D_81700DB0 *arg0) {
    s16 temp_v0;

    arg0->unk_0E = (s16) (arg0->unk_0E + 1);
    temp_v0 = arg0->unk_0E;
    if (temp_v0 < 0xA) {
        arg0->unk_1C = (s16) ((s32) (temp_v0 * 0xFF) / 10);
        return;
    }
    arg0->unk_0E = 0xA;
    arg0->unk_1C = 0xFF;
}

void func_817001E0(unk_D_81700DB0 *arg0)
{
  s16 temp_v0;
  s16 temp_v1;
  arg0->unk_0E = (s16) ((arg0->unk_0E) + 1);
  temp_v0 = arg0->unk_0E;
  if (temp_v0 < 5)
  {
    temp_v1 = 0xFF - (((s32) (temp_v0 * 0xFF)) / 5);
    if (1)
    {
      arg0->unk_1C = temp_v1;
      arg0->unk_1A = temp_v1;
    }
    return;
  }
  arg0->unk_04 = 0;
  arg0->unk_0E = 0;
  arg0->unk_1A = 0;
  arg0->unk_1C = 0;
}

/* mkdraft:func_8170024C begin */
s32 func_8170024C(void)
{
  s32 temp_v1;
  unk_D_81700DB0 *var_s0;
 do { temp_v1 = D_81700DA0; if (temp_v1 != 0) { var_s0 = D_81700DB0; do { s16 temp_v0; temp_v0 = (var_s0->unk_04); if (temp_v0 != 0) { switch (temp_v0) { case 1: func_81700120(var_s0); break; case 2: func_81700190(var_s0); break; case 3: func_817001E0(var_s0); break; } } var_s0++; } while (var_s0 != &D_81700DB0[4]); temp_v1 = D_81700DA0; } return temp_v1; } while (0);
}
/* mkdraft:func_8170024C end */

// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h
extern void Font_PrintfAligned(s32 x, s32 y, s32 mode, const char *format, ...);// PORT: as defined in game/src/47580.c

// IDO 7.1 puts the more complex operand subtree in src1 of addu. Writing the
// coordinate as a plain local in this arm makes the *mid load win src1 and the
// addu comes out as t9,t8,v0. Re-reading arg0[0] here keeps the load as the
// right-hand operand (tie -> right operand first), which reproduces retail's
// t9,v0,t8. Same value, CSE'd to the single lh v0.


s32 func_8170031C(unk_D_81700DB0 *arg0) {
    s32 x;
    s32 textX;
    s32 innerX;
    s32 tile;
    s32 step;
    s32 alignment;
    u16 *capLeft;
    u16 *capRight;
    u16 *mid;
    u8 *env;
    s32 unused2;
    f32 scale;

    innerX = 0;
    capLeft = ResourceManager_GetTexture(0x13F, 0);
    capRight = ResourceManager_GetTexture(0x13F, 1);
    mid = NULL;
    if (arg0->unk_10 > 0) {
        switch (arg0->unk_18) {
        case 1:
            mid = ResourceManager_GetTexture(0x11C, 0);
            break;
        case 2:
            mid = ResourceManager_GetTexture(0x11C, 1);
            break;
        }
        scale = (f32)arg0->unk_10 / (f32)(u32)*capLeft;
        env = &arg0->unk_1E[0];
        if (arg0->flags & 2) {
            textX = arg0->unk_00 - 0x38;
            x = arg0->unk_00 - arg0->unk_10;
            if (mid != NULL) {
                innerX = textX - arg0->width - *mid - 2;
            }
            tile = (*capLeft - 1) << 5;
            step = (s32)((-1024.0f / scale) + (((-1024.0f / scale) > 0.0f) ? 0.5f : -0.5f));
            alignment = 2;
        } else {
            unused2 = arg0->unk_00;
            tile = unused2;
            x = arg0->unk_00;
            if (mid == NULL) {
                textX = arg0->unk_00 + 0x37;
            } else {
                textX = *mid + arg0->unk_00 + 0x39;
            }
            innerX = arg0->unk_00 + 0x37;
            tile = 0;
            step = (s32)((1024.0f / scale) + (((1024.0f / scale) > 0.0f) ? 0.5f : -0.5f));
            alignment = 0;
        }
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetColor(D_800D0510++, G_SETENVCOLOR, _SHIFTL(env[1], 16, 8) | _SHIFTL(env[2], 8, 8) | _SHIFTL(arg0->unk_1A, 0, 8) | _SHIFTL(env[0], 24, 8));
        Texture_LoadBlock((u8 *)capLeft);
        GfxRect_DrawTextured(x, arg0->unk_02, arg0->unk_10, 2, tile, 0, step, 0x400, 0);
        GfxRect_DrawTextured(x, arg0->unk_02 + 0x10, arg0->unk_10, 2, tile, 0, step, 0x400, 0);
        scale = (f32)arg0->unk_10 / (f32)(u32)*capRight;
        env = &arg0->unk_1E[3];
        if (arg0->flags & 2) {
            tile = (*capRight - 1) << 5;
            step = (s32)((-1024.0f / scale) + (((-1024.0f / scale) > 0.0f) ? 0.5f : -0.5f));
        } else {
            tile = 0;
            step = (s32)((1024.0f / scale) + (((1024.0f / scale) > 0.0f) ? 0.5f : -0.5f));
        }
        gDPPipeSync(D_800D0510++);
        gDPSetColor(D_800D0510++, G_SETENVCOLOR, _SHIFTL(env[1], 16, 8) | _SHIFTL(env[2], 8, 8) | _SHIFTL(arg0->unk_1A, 0, 8) | _SHIFTL(env[0], 24, 8));
        Texture_LoadBlock((u8 *)capRight);
        GfxRect_DrawTextured(x, arg0->unk_02 + 2, arg0->unk_10, 0xE, tile, 0, step, 0x400, 0);
        if (arg0->width_with_margin == arg0->unk_10) {
            s32 offset = 0xC - Font_GetHeight(arg0->font);

            if (mid != NULL) {
                s32 unused1 = 0xE - mid[1];

                gSPDisplayList(D_800D0510++, D_80094E38);
                gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, arg0->unk_1C);
                Texture_Draw(innerX, arg0->unk_02 + unused1, mid, 0, 0);
            }
            Font_ResetDrawState();
            Font_SetActive(arg0->font, 0);
            Font_SetEnvColor(0, 0, 0, arg0->unk_1C);
            Font_PrintfAligned(textX + 2, arg0->unk_02 + offset + 2, alignment, arg0->text);
            Font_SetEnvColor(0xFF, 0xFF, 0xFF, arg0->unk_1C);
            Font_PrintfAligned(textX, arg0->unk_02 + offset, alignment, arg0->text);
            Font_EndDraw();
        }
    }
}

extern s32 ResourceManager_LoadTextureFile(u16 arg0); // PORT: as defined in src/4CC20.c
s32 func_81700908(void)
{
  s32 temp_v1;
  unk_D_81700DB0 *var_s0;
 do { temp_v1 = D_81700DA0; if (temp_v1 != 0) { var_s0 = D_81700DB0; do { if ((var_s0->unk_04) != 0) { func_8170031C(var_s0); } var_s0++; } while (var_s0 != &D_81700DB0[4]); temp_v1 = D_81700DA0; } return temp_v1; } while (0);
}

/* mkdraft:func_81700974 begin */
// PORT: ResourceManager_GetTexture is declared in port_types.h

// Fills in the 0x24-byte move record D_81700DB0[arg0] and returns 1, or returns 0
// when arg0 >= 4 or the record's s16 at +4 is already non-zero. Stores, in order:
// +0x00 arg1, +0x02 arg2, +0x06 arg3, +0x1C 0xFF (all s16), +0x08 arg4 (s32),
// then the three bytes of *arg5 at +0x1E and the three bytes of *arg6 at +0x21,
// each copied as a 3-byte struct (IDO emits the copy byte by byte and reuses the
// first byte register for the third, which is what the retail code does; six
// separate u8 stores give the same instructions but a different allocation).
// The s16 at +0x18 is 0 when arg7 == 0, else 2 for arg3 == 0x10 and 1 otherwise;
// the two non-zero arms call ResourceManager_GetTexture(0x11C, 1 or 0) and keep its result as a
// u16 pointer. When arg4 != 0, +0x12 is Font_MeasureTextExtent(arg3, 0, arg4) and +0x14 is
// that value plus 0x4B, plus *lookup + 2 when lookup is non-NULL; when arg4 == 0,
// +0x14 is 0. Bit 0 of the u16 at +0x0C is always set, and bit 1 of it as well
// when arg0 is odd.
//
// Both the struct copy and the un-named entry->unk_04 test are needed:
// naming that test in a local reserves a register for it and shifts the whole
// temporary allocation by one, and expanding the copies to six u8 stores loses
// the byte-register reuse.


s32 func_81700974(s32 arg0, s32 arg1, s32 arg2, s32 arg3, const char *arg4, u8 *arg5, // PORT: arg4 is the text (was s32)
                  u8 *arg6, s32 arg7) {
    s32 result = 0;
    u16 *lookup = 0;
    unk_D_81700DB0 *new_var;
    unk_D_81700DB0 *entry;
    typedef struct { u8 a, b, c; } Color;

    if (arg0 < 4) {
        entry = &D_81700DB0[arg0];
        if (entry->unk_04 == 0) {
            new_var = entry;
            result = 1;
            new_var->unk_00 = arg1;
            new_var->unk_02 = arg2;
            entry->text = arg4;
            new_var->font = arg3;
            new_var->unk_1C = 0xFF;
            *(Color *) &entry->unk_1E[0] = *(Color *) arg5;
            *(Color *) &entry->unk_1E[3] = *(Color *) arg6;
            if (arg7 != 0) {
                if (arg3 == 0x10) {
                    new_var->unk_18 = 2;
                    lookup = (u16 *) ResourceManager_GetTexture(0x11C, 1);
                } else {
                    new_var->unk_18 = 1;
                    lookup = (u16 *) ResourceManager_GetTexture(0x11C, 0);
                }
            } else {
                entry->unk_18 = 0;
            }
            if (arg4 != 0) {
                new_var->width = Font_MeasureTextExtent(arg3, 0, arg4);
                entry->width_with_margin = (entry->width) + 0x4B;
                if (lookup != 0) {
                    entry->width_with_margin += (*lookup) + 2;
                }
            } else {
                new_var->width_with_margin = 0;
            }
            new_var->flags |= 1;
            if (arg0 & 1) {
                entry->flags |= 2;
            }
        }
    }
    return result;
}
/* mkdraft:func_81700974 end */

s32 func_81700AF4(s32 arg0, void *arg1) {
    typedef struct { u8 bytes[4]; } Copy4;
    if (arg0 < 4) {
        *(Copy4 *)arg1 = *(Copy4 *)&D_81700DB0[arg0]; // the x and y
    }
    return 0;
}

s32 func_81700B2C(s32 arg0) { s32 result = 0; if (arg0 < 4) result = D_81700DB0[arg0].unk_10; return result; }

s32 func_81700B58(s32 arg0) { s32 result = 0; if (arg0 < 4) result = (D_81700DB0[arg0].flags & 2) != 0; return result; }

/* mkdraft:func_81700B8C begin */

s32 func_81700B8C(s32 arg0, const char *arg1) {
    unk_D_81700DB0 *entry;
    s32 result = 0;

    // Unsigned address arithmetic remains defined for indices skipped below.
    // Only the guarded path reads or writes the entry.
    entry = &D_81700DB0[arg0 & 3]; // PORT: kept in bounds (only read when arg0 < 4)
    if (arg0 < 4 && arg1 != NULL) {
        if (entry->text != arg1) {
            entry->text = arg1;
            entry->width = Font_MeasureTextExtent(entry->font, 0, arg1);
            entry->width_with_margin = entry->width + 75;
            result = 1;
        }
    }
    return result;
}
/* mkdraft:func_81700B8C end */

s32 func_81700C0C(s32 arg0) { s32 result = 0; if (arg0 < 4) { unk_D_81700DB0 *ptr = &D_81700DB0[arg0]; if ((ptr->flags & 1) && ptr->unk_04 == 0) { result = 1; ptr->unk_04 = 1; ptr->unk_0E = 0; ptr->unk_16 = 0; ptr->unk_1A = 0xFF; } } return result; }

s32 func_81700C70(s32 arg0) { s32 result = 0; if (arg0 < 4) { unk_D_81700DB0 *ptr = &D_81700DB0[arg0]; if ((ptr->flags & 1) && ptr->unk_04 == 0) { result = 1; ptr->unk_04 = 2; ptr->unk_0E = 10; ptr->unk_1A = 0xFF; ptr->unk_1C = 0xFF; ptr->unk_10 = ptr->width_with_margin; } } return result; }

s32 func_81700CDC(s32 arg0) { s32 result=0; if(arg0<4) { unk_D_81700DB0 *ptr=&D_81700DB0[arg0]; if((ptr->flags&1)!=0 && ptr->unk_04==2) { result=1; ptr->unk_04=1; ptr->unk_0E=0; ptr->unk_1C=0; ptr->unk_16=ptr->unk_10; } } return result; }

s32 func_81700D44(s32 arg0) { s32 result=0; if(arg0<4) { unk_D_81700DB0 *ptr=&D_81700DB0[arg0]; if((ptr->flags&1)!=0 && ptr->unk_04==2) { result=1; ptr->unk_04=3; ptr->unk_0E=0; } } return result; }
