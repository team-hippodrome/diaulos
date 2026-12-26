#include "global.h"
#include "fragment44.h"


// Not referenced by code or data (debug format strings); they open this file's .rodata.
const char D_8AF2A480[] = "ogMedalCheck() : Congratulation !!!  clear  Class (%d) !! \n";
const char D_8AF2A4BC[] = "ogMedalCheckReigai() MORAISOKONE !!! \n";
const char D_8AF2A4E4[] = "CLASS FUKKATU !!!!\n";
const char D_8AF2A4F8[] = "medal_clear_event_flg = %d\n";
const char D_8AF2A514[] = "ogSetPage_QUIZ_Recover() mode = %d\n";
const char D_8AF2A538[] = "ogSetPage_BATTLE_Recover() class = %d\n";
extern u8 func_80054794(void);
s32 func_8AF244D0(void) {
    s32 var_v1;
    s32 sp1C;

    sp1C = 0;
    var_v1 = sp1C;
    if ((func_80054794() & 7) == 7) {
        var_v1 = 1;
    }
    return var_v1;
}

// PORT: func_8AC004E0 is declared in fragment43.h
void func_8AF24508(s16 arg0) {
    u8 flags;
    u8 mask;

    D_8AF279E4 = 0;
    flags = func_80054794();
    mask = 1 << arg0;
    if ((flags & mask) == 0 && func_8AC004E0(arg0) != 0) {
        D_8AF279E4 = 1;
        D_8AF3A660 = flags | mask;
        D_8AF3A661 = arg0;
    }
}

extern u8 func_80054794(void);
// PORT: func_8AC004E0 is declared in fragment43.h
extern void func_800547F4(s32);
extern void Save_CommitTypedRecord(s32, s32);
extern void Save_FlushBank(s32);
void func_8AF2458C(void) {
    s16 i;
    s32 bit;
    u8 flags;

    flags = func_80054794();
    D_8AF279E4 = 0;
    i = 0;
    do {
        bit = (1 << i) & 0xFF;
        if (!(flags & bit) && (func_8AC004E0(i) != 0)) {
            func_800547F4((flags | bit) & 0xFF);
            Save_CommitTypedRecord(0x13, 0);
            Save_FlushBank(3);
        }
        i++;
    } while (i < 3);
}


// PORT: D_8AF3A464 is declared in fragment44.h
// PORT: D_8AF3A468 is declared in fragment44.h
// PORT: D_8AF3A46C is declared in fragment44.h
// PORT: D_8AF3A600 is declared in fragment44.h
// PORT: D_8AF3A604 is declared in fragment44.h
// PORT: D_8AF3A608 is declared in fragment44.h
// PORT: D_8AF3A60C is declared in fragment44.h
// PORT: D_8AF3A610 is declared in fragment44.h
// PORT: D_8AF3A614 is declared in fragment44.h
// PORT: D_8AF3A618 is declared in fragment44.h
// PORT: D_8AF3A61C is declared in fragment44.h
// PORT: D_8AF3A620 is declared in fragment44.h
// PORT: D_8AF3A624 is declared in fragment44.h
// PORT: D_8AF3A628 is declared in fragment44.h
// PORT: D_8AF3A62C is declared in fragment44.h
// PORT: D_8AF3A630 is declared in fragment44.h
// PORT: D_8AF3A634 is declared in fragment44.h
// PORT: D_8AF3A638 is declared in fragment44.h
extern u8 Save_GetAcademySectionClearFlag(s32);
// Clears bit 0 of every listed entry's flags, then sets it again for each entry whose
// Save_GetAcademySectionClearFlag, func_80054794 bit or func_8AC004E0 check passes. Only the first six of
// the nine D_8AF3A63C-D_8AF3A65C words are reset to 0 first.
void func_8AF24628(void) {
    D_8AF3A464->status &= ~1;
    D_8AF3A468->status &= ~1;
    D_8AF3A46C->status &= ~1;
    D_8AF3A600->status &= ~1;
    D_8AF3A604->status &= ~1;
    D_8AF3A608->status &= ~1;
    D_8AF3A60C->status &= ~1;
    D_8AF3A610->status &= ~1;
    D_8AF3A614->status &= ~1;
    D_8AF3A618->status &= ~1;
    D_8AF3A61C->status &= ~1;
    D_8AF3A620->status &= ~1;
    D_8AF3A624->status &= ~1;
    D_8AF3A628->status &= ~1;
    D_8AF3A62C->status &= ~1;
    D_8AF3A630->status &= ~1;
    D_8AF3A634->status &= ~1;
    D_8AF3A638->status &= ~1;

    D_8AF3A63C = 0;
    D_8AF3A640 = 0;
    D_8AF3A644 = 0;
    D_8AF3A648 = 0;
    D_8AF3A64C = 0;
    D_8AF3A650 = 0;

    if (Save_GetAcademySectionClearFlag(0) == 1) {
        D_8AF3A61C->status |= 1;
        D_8AF3A63C = 1;
    }

    if (Save_GetAcademySectionClearFlag(1) == 1) {
        D_8AF3A624->status |= 1;
        D_8AF3A640 = 1;
    }

    if (Save_GetAcademySectionClearFlag(2) == 1) {
        D_8AF3A62C->status |= 1;
        D_8AF3A644 = 1;
    }

    if (Save_GetAcademySectionClearFlag(3) == 1) {
        D_8AF3A618->status |= 1;
        D_8AF3A648 = 1;
    }

    if (Save_GetAcademySectionClearFlag(4) == 1) {
        D_8AF3A620->status |= 1;
        D_8AF3A64C = 1;
    }

    if (Save_GetAcademySectionClearFlag(5) == 1) {
        D_8AF3A628->status |= 1;
        D_8AF3A650 = 1;
    }

    if (Save_GetAcademySectionClearFlag(6) == 1) {
        D_8AF3A630->status |= 1;
        D_8AF3A654 = 1;
    }

    if (Save_GetAcademySectionClearFlag(7) == 1) {
        D_8AF3A634->status |= 1;
        D_8AF3A658 = 1;
    }

    if (Save_GetAcademySectionClearFlag(8) == 1) {
        D_8AF3A638->status |= 1;
        D_8AF3A65C = 1;
    }

    if ((func_80054794() & 1) != 0) {
        D_8AF3A464->status |= 1;
    }

    if ((func_80054794() & 2) != 0) {
        D_8AF3A468->status |= 1;
    }

    if ((func_80054794() & 4) != 0) {
        D_8AF3A46C->status |= 1;
    }

    if (func_8AC004E0(0) != 0) {
        D_8AF3A600->status |= 1;
        D_8AF3A604->status |= 1;
        D_8AF3A608->status |= 1;
    }

    if (func_8AC004E0(1) != 0) {
        D_8AF3A60C->status |= 1;
        D_8AF3A610->status |= 1;
        D_8AF3A614->status |= 1;
    }
}

// PORT: D_8AF3A3D8 is declared in fragment44.h

void func_8AF24A7C(void) {
    s32 index;

    for (index = 0; index < 12; index++) {
        D_8AF3A3D8[index]->status &= ~1;
    }
}


void func_8AF24AE0(void) {
    // FAKE: occupies 0x1C(sp) so that v is placed at 0x18(sp).
    s32 pad;
    s32 v;

    func_8AF24A7C();
    // PORT: the 'oha1'..'btl3' nodes are images (type 3): the N64 word at 0x2C the code sets is their primColor
    UiColor_Set(UI_IMAGE(D_8AF3A5F4)->primColor, 0xBE8C28FF);
    UiColor_Set(UI_IMAGE(D_8AF3A5F8)->primColor, 0xBE8C28FF);
    UiColor_Set(UI_IMAGE(D_8AF3A5FC)->primColor, 0xBE8C28FF);
    UiColor_Set(UI_IMAGE(D_8AF3A600)->primColor, 0x3CB45AFF);
    UiColor_Set(UI_IMAGE(D_8AF3A604)->primColor, 0x3CB45AFF);
    UiColor_Set(UI_IMAGE(D_8AF3A608)->primColor, 0x3CB45AFF);
    UiColor_Set(UI_IMAGE(D_8AF3A60C)->primColor, 0x3C78B4FF);
    UiColor_Set(UI_IMAGE(D_8AF3A610)->primColor, 0x3C78B4FF);
    UiColor_Set(UI_IMAGE(D_8AF3A614)->primColor, 0x3C78B4FF);
    // Each arm selects its 16-bit index with a conditional expression placed after the
    // arm's stores: IDO 7.1 hoists the false constant above those stores and moves the
    // true constant into the delay slot of the branch to the switch exit. A plain if
    // statement emits beqz/nop/li instead, which is four bytes shorter per arm and
    // colors the result to v1 rather than v0.
    switch (D_8AF3A3C8) {
        case 0:
            switch (D_8AF3A3CA) {
                case 0:
                    D_8AF3A3D8[0]->status |= 1;
                    UiColor_Set(UI_IMAGE(D_8AF3A5F4)->primColor, 0xF0E66EFF);
                    v = D_8AF3A654 ? 61 : 49;
                    break;
                case 1:
                    (D_8AF3A3E4->status) |= 1;
                    UiColor_Set(UI_IMAGE(D_8AF3A600)->primColor, 0x8CFF8CFF);
                    v = D_8AF3A658 ? 62 : 50;
                    break;
                case 2:
                    (D_8AF3A3F0->status) |= 1;
                    UiColor_Set(UI_IMAGE(D_8AF3A60C)->primColor, 0x1EFFFFFF);
                    v = D_8AF3A65C ? 63 : 51;
                    break;
            }
            break;
        case 1:
            switch (D_8AF3A3CA) {
                case 0:
                    (D_8AF3A3DC->status) |= 1;
                    UiColor_Set(UI_IMAGE(D_8AF3A5F8)->primColor, 0xF0E66EFF);
                    v = D_8AF3A648 ? 64 : 52;
                    break;
                case 1:
                    (D_8AF3A3E8->status) |= 1;
                    UiColor_Set(UI_IMAGE(D_8AF3A604)->primColor, 0x8CFF8CFF);
                    v = D_8AF3A64C ? 65 : 53;
                    break;
                case 2:
                    (D_8AF3A3F4->status) |= 1;
                    UiColor_Set(UI_IMAGE(D_8AF3A610)->primColor, 0x1EFFFFFF);
                    v = D_8AF3A650 ? 66 : 54;
                    break;
            }
            break;
        case 2:
            switch (D_8AF3A3CA) {
                case 0:
                    (D_8AF3A3E0->status) |= 1;
                    UiColor_Set(UI_IMAGE(D_8AF3A5FC)->primColor, 0xF0E66EFF);
                    v = D_8AF3A63C ? 67 : 55;
                    break;
                case 1:
                    (D_8AF3A3EC->status) |= 1;
                    UiColor_Set(UI_IMAGE(D_8AF3A608)->primColor, 0x8CFF8CFF);
                    v = D_8AF3A640 ? 68 : 56;
                    break;
                case 2:
                    (D_8AF3A3F8->status) |= 1;
                    UiColor_Set(UI_IMAGE(D_8AF3A614)->primColor, 0x1EFFFFFF);
                    v = D_8AF3A644 ? 69 : 57;
                    break;
            }
            break;
        case 3:
            switch (D_8AF3A3CA) {
                case 0:
                    (D_8AF3A3FC->status) |= 1;
                    v = (D_8AF3A648 && D_8AF3A63C && D_8AF3A654) ? 83 : 80;
                    break;
                case 1:
                    (D_8AF3A400->status) |= 1;
                    v = (D_8AF3A64C && D_8AF3A640 && D_8AF3A658) ? 84 : 81;
                    break;
                case 2:
                    (D_8AF3A404->status) |= 1;
                    v = (D_8AF3A650 && D_8AF3A644 && D_8AF3A65C) ? 85 : 82;
                    break;
            }
            break;
    }
    (UI_TEXT(D_8AF3A3C0)->entry) = (s16)v;
}



// PORT: D_8AF3A470, D_8AF3A4E8 and D_8AF3A560 are declared in fragment44.h

// PORT: D_8AF3A6E0 is declared in fragment44.h

extern void *D_8AF3A5D8, *D_8AF3A5DC, *D_8AF3A5E0, *D_8AF3A5E4, *D_8AF3A5E8, *D_8AF3A5EC, *D_8AF3A5F0;

extern s32 ResourceManager_LoadTextureFile(s32); // PORT: ResourceManager_GetTexture is declared in port_types.h
extern void Font_ClearItemGroups(void *groups, s32 count); // PORT: groups is a struct FontItemGroup array (47580.h)
extern s32 Font_SetItemGroups(void *groups, s32 count); // PORT: groups is a struct FontItemGroup array (47580.h)
extern s32 Font_SetItemGroupAsset(s32 index, void *asset, void *callback, s32 arg3); // PORT: pointers (47580.h)

// PORT: func_8AF00504 is declared in fragment44.h

/* PORT: func_8AC06D8C is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c

/* PORT: func_8AC05E40 is declared in fragment43.h */// PORT: as defined in game/src/fragments/academy_shared_library/fragment43_1E5A10.c

// PORT: UiNode_SetCallback is declared in 4EE50.h

// PORT: Fragment43_TryGrantCompletionReward is declared in fragment43.h


// PORT: declared in fragment44.h with host types

void func_8AF25028(void) {
 s32 i;
 UiNode *resource;
 UiNode *parent1;
 UiNode *child1;
 UiNode *parent2;
 UiNode *child2;
 UiNode *parent3;
 UiNode *child3;
 UiNode *eye;
 ResourceManager_LoadTextureFile(190);ResourceManager_LoadTextureFile(187);
 Font_ClearItemGroups(D_8AF3A3A0,2);Font_SetItemGroups(D_8AF3A3A0,2);
 Font_SetItemGroupAsset(0,ResourceManager_GetTexture(190,0),0,0);
 Font_SetItemGroupAsset(1,ResourceManager_GetTexture(187,1),0,0);
 func_8AF00504(206);func_8AF00504(155);
 resource=func_8AF003A8(206);
 func_8AC04744(D_8AF3A6E8,resource,0x77696E5F,0x6D73675F);
D_8AF3A3D8[0] = (void *)func_8AC06D8C(resource,0x74655F31);
D_8AF3A3DC = (void *)func_8AC06D8C(resource,0x74655F32);
D_8AF3A3E0 = (void *)func_8AC06D8C(resource,0x74655F33);
D_8AF3A3E4 = (void *)func_8AC06D8C(resource,0x74655F34);
D_8AF3A3E8 = (void *)func_8AC06D8C(resource,0x74655F35);
D_8AF3A3EC = (void *)func_8AC06D8C(resource,0x74655F36);
D_8AF3A3F0 = (void *)func_8AC06D8C(resource,0x74655F37);
D_8AF3A3F4 = (void *)func_8AC06D8C(resource,0x74655F38);
D_8AF3A3F8 = (void *)func_8AC06D8C(resource,0x74655F39);
D_8AF3A3FC = (void *)func_8AC06D8C(resource,0x74653130);
D_8AF3A400 = (void *)func_8AC06D8C(resource,0x74653131);
D_8AF3A404 = (void *)func_8AC06D8C(resource,0x74653132);
D_8AF3A464=(void *)func_8AC06D8C(resource,0x636F7072);
D_8AF3A468=(void *)func_8AC06D8C(resource,0x73696C76);
D_8AF3A46C=(void *)func_8AC06D8C(resource,0x676F6C64);
func_8AC05E40(resource,0x636F7072,&D_8AF3A470);func_8AC06400(&D_8AF3A470,D_8AF3A464);
func_8AC05E40(resource,0x73696C76,&D_8AF3A4E8);func_8AC06400(&D_8AF3A4E8,D_8AF3A468);
func_8AC05E40(resource,0x676F6C64,&D_8AF3A560);func_8AC06400(&D_8AF3A560,D_8AF3A46C);
for(i=0;i<12;i++) UiNode_SetCallback(D_8AF3A3D8[i],func_8AF013D8,0);
func_8AC02C80(resource,0x725F6C5F,0x725F725F,D_8AF3A408);
func_8AC02C80(resource,0x73616E6C,0x73616E72,D_8AF3A438);
D_8AF3A5D8=(void *)func_8AC06D8C(resource,0x686C6330);
D_8AF3A5DC=(void *)func_8AC06D8C(resource,0x686C6331);
D_8AF3A5E0=(void *)func_8AC06D8C(resource,0x686C6332);
UiNode_SetCallback(D_8AF3A5D8,func_8AC03AFC,0);
UiNode_SetCallback(D_8AF3A5DC,func_8AC03AFC,0);
UiNode_SetCallback(D_8AF3A5E0,func_8AC03AFC,0);
D_8AF3A5E4=(void *)func_8AC06D8C(resource,0x766C6330);
D_8AF3A5E8=(void *)func_8AC06D8C(resource,0x766C6331);
D_8AF3A5EC=(void *)func_8AC06D8C(resource,0x766C6332);
D_8AF3A5F0=(void *)func_8AC06D8C(resource,0x766C6333);
UiNode_SetCallback(D_8AF3A5E4,func_8AC03AFC,0);
UiNode_SetCallback(D_8AF3A5E8,func_8AC03AFC,0);
UiNode_SetCallback(D_8AF3A5EC,func_8AC03AFC,0);
UiNode_SetCallback(D_8AF3A5F0,func_8AC03AFC,0);
parent1=(void *)func_8AC06D8C(resource,0x70695F5F);
 UiNode_SetCallback(parent1,func_8AC03C28,(child1=(void *)func_8AC06D8C(resource,0x70695F63)));
parent2=(void *)func_8AC06D8C(resource,0x70696B61);
 UiNode_SetCallback(parent2,func_8AC03C28,(child2=(void *)func_8AC06D8C(resource,0x706B5F63)));
parent3=(void *)func_8AC06D8C(resource,0x7261695F);
 UiNode_SetCallback(parent3,func_8AC03C28,(child3=(void *)func_8AC06D8C(resource,0x72695F63)));
D_8AF3A5F4=(void *)func_8AC06D8C(resource,0x6F686131);
D_8AF3A5F8=(void *)func_8AC06D8C(resource,0x71697A31);
D_8AF3A5FC=(void *)func_8AC06D8C(resource,0x62746C31);
D_8AF3A600=(void *)func_8AC06D8C(resource,0x6F686132);
D_8AF3A604=(void *)func_8AC06D8C(resource,0x71697A32);
D_8AF3A608=(void *)func_8AC06D8C(resource,0x62746C32);
D_8AF3A60C=(void *)func_8AC06D8C(resource,0x6F686133);
D_8AF3A610=(void *)func_8AC06D8C(resource,0x71697A33);
D_8AF3A614=(void *)func_8AC06D8C(resource,0x62746C33);
D_8AF3A618=(void *)func_8AC06D8C(resource,0x73747231);
D_8AF3A61C=(void *)func_8AC06D8C(resource,0x73747232);
D_8AF3A620=(void *)func_8AC06D8C(resource,0x73747233);
D_8AF3A624=(void *)func_8AC06D8C(resource,0x73747234);
D_8AF3A628=(void *)func_8AC06D8C(resource,0x73747235);
D_8AF3A62C=(void *)func_8AC06D8C(resource,0x73747236);
D_8AF3A630=(void *)func_8AC06D8C(resource,0x61647331);
D_8AF3A634=(void *)func_8AC06D8C(resource,0x61647332);
D_8AF3A638=(void *)func_8AC06D8C(resource,0x61647333);
D_8AF3A3C0=(void *)func_8AC06D8C(resource,0x6D73675F);
eye=(void *)func_8AC06D8C(resource,0x6579655F);
 UiNode_SetCallback(eye,func_8AC00270,0);
resource=func_8AF003A8(155);
D_8AF3A664=(void *)func_8AC06D8C(resource,0x6162746E);
func_8AC05E40(resource,0x6162746E,&D_8AF3A668);func_8AC06400(&D_8AF3A668,D_8AF3A664);
D_8AF3A664->status&=~1;
D_8AF3A6E0=func_8AC06D8C(resource,0x6D65646C);
for(i=0;i<3;i++) Fragment43_TryGrantCompletionReward((s16)i);
D_8AF3A3C8=0;D_8AF3A3CA=0;
if(D_8AF279E0==1) {D_8AF3A3C8=D_8AF3A3CC;D_8AF3A3CA=D_8AF3A3CE;} else func_8AF2458C();
func_8AF24628();func_8AF24AE0();
D_8AF3A3D0=0;D_8AF3A662=0;
if(D_8AF279E4) {D_8AF3A662=1;func_8AF24A7C();D_8AF279E4=0;D_8AF3A6E4=0;}
}
void func_8AF25870(s16 arg0) {
    D_8AF279E0 = 1;
    D_8AF3A3CE = arg0;
    D_8AF3A3CC = 0;
    func_8AF24508(arg0);
}

void func_8AF258B4(s16 arg0, s16 arg1) {
    D_8AF279E0 = 1;
    D_8AF3A3CE = arg1;
    D_8AF3A3CC = arg0;
    func_8AF24508(arg1);
}


void func_8AF25908(void) {
    NodeA1FC *entry = D_8AF2BDD8;

    D_8AF3A3CA = entry->unk_00;
    D_8AF3A3C8 = 2;
    D_8AF279E0 = 1;
    D_8AF3A3CE = D_8AF3A3CA;
    D_8AF3A3CC = D_8AF3A3C8;
    func_8AF24508(entry->unk_00);
}

// PORT: func_8AC007FC is declared in fragment43.h
// PORT: func_8AC063AC is declared in fragment43.h
s16 func_8AF25974(void) {
    s16 var_v0;

    var_v0 = 36;
    if (D_8AF3A3D0 < 16) {
        D_8AF3A3D0 += 1;
    } else {
        func_8AC007FC();
    }

    switch (D_8AF3A662) {
        case 0:
            var_v0 = func_8AF25A84(36);
            break;
        case 1:
            func_8AF25DF0();
            break;
        case 2:
            func_8AF25EA0();
            break;
        case 3:
            func_8AF2610C();
            break;
        case 4:
            func_8AF26154();
            break;
        case 5:
            func_8AF261C0();
            break;
        case 6:
            func_8AF26234();
            break;
        case 7:
            func_8AF262AC();
            break;
        case 8:
            func_8AF26324();
            break;
    }
    func_8AC063AC(&D_8AF3A668, D_8AF2BDC6);
    return var_v0;
}

// PORT: D_8AF263C0 is declared in a header
extern void func_8AF00130(s32);
// PORT: func_8AC004E0 is declared in fragment43.h


s16 func_8AF25A84(s16 arg0) {
    s16 old_state;
    s16 old_col;
    s32 pressed;
    unk_func_8AF25A84 *e;

    old_state = D_8AF3A3C8;
    old_col = D_8AF3A3CA;
    switch (D_8AF3A3C8) {
        case 0:
            if (*(u16 *)((u8 *)D_8AF263C0 + 0xC) & 0x100) {
                D_8AF3A3C8 = 1;
            }
            break;
        case 1:
            if (*(u16 *)((u8 *)D_8AF263C0 + 0xC) & 0x200) {
                D_8AF3A3C8 = 0;
            }
            if (*(u16 *)((u8 *)D_8AF263C0 + 0xC) & 0x100) {
                D_8AF3A3C8 = 2;
            }
            break;
        case 2:
            if (*(u16 *)((u8 *)D_8AF263C0 + 0xC) & 0x200) {
                D_8AF3A3C8 = 1;
            }
            if (*(u16 *)((u8 *)D_8AF263C0 + 0xC) & 0x100) {
                D_8AF3A3C8 = 3;
            }
            break;
        case 3:
            if (*(u16 *)((u8 *)D_8AF263C0 + 0xC) & 0x200) {
                D_8AF3A3C8 = 2;
            }
            break;
    }
    if (*(u16 *)((u8 *)D_8AF263C0 + 0xC) & 0x800) {
        if (D_8AF3A3CA > 0) {
            D_8AF3A3CA--;
        }
    } else if (*(u16 *)((u8 *)D_8AF263C0 + 0xC) & 0x400) {
        if (D_8AF3A3CA < 2 && func_8AC004E0((s32)D_8AF3A3CA) != 0) {
            D_8AF3A3CA++;
        }
    }
    if (old_state != D_8AF3A3C8 || old_col != D_8AF3A3CA) {
        func_8AF00130(1);
    }
    pressed = *(u16 *)((u8 *)D_8AF263C0 + 8);
    if (pressed & 0x8000) {
        D_8AF3A3CC = D_8AF3A3C8;
        D_8AF3A3CE = D_8AF3A3CA;
        D_8AF279E0 = 1;
        switch (D_8AF3A3C8) {
            case 0:
                func_8AF07A90();
                func_8AF00130(0xBF);
                switch (D_8AF3A3CA) {
                    case 0:
                        arg0 = 3;
                        break;
                    case 1:
                        arg0 = 4;
                        break;
                    case 2:
                        arg0 = 5;
                        break;
                }
                break;
            case 2:
                func_8AF00130(0xBF);
                D_8AF2BDD8->unk_00 = D_8AF3A3CA;
                arg0 = 0x1F;
                break;
            case 1:
                func_8AF00130(0xBF);
                e = D_8AF2BDD8->value;
                switch (D_8AF3A3CA) {
                    case 0:
                        e->a = 1;
                        e->b = 1;
                        e->c = 0;
                        break;
                    case 1:
                        e->a = 2;
                        e->b = 2;
                        e->c = 1;
                        break;
                    case 2:
                        e->a = 3;
                        e->b = 3;
                        e->c = 2;
                        break;
                    default:
                        e->a = 0;
                        break;
                }
                D_8AF2BA68 = 3;
                break;
        }
    } else if (pressed & 0x4000) {
        func_8AF00130(3);
        D_8AF2C65C = 0;
        arg0 = 1;
    }
    func_8AF24AE0();
    return arg0;
}

// PORT: declared in fragment44.h with host types
// PORT: D_8AF263C0 is declared in a header
extern void func_8AF00130(s32);

void func_8AF25DF0(void) {
    (UI_TEXT(D_8AF3A3C0)->archive) = 0x36;
    (UI_TEXT(D_8AF3A3C0)->entry) = 0x4A;
    if (D_8AF3A6E4 < 0x1E) {
        D_8AF3A6E4 += 1;
        return;
    }
    (D_8AF3A664->status) =
        (u16)((D_8AF3A664->status) | 1);
    if ((*(u16 *)((u8 *)(D_8AF263C0) + (8))) & 0x8000) {
        D_8AF3A662 = 2;
        func_8AF00130(0xC2);
        D_8AF3A6E6 = 0;
        (D_8AF3A664->status) =
            (u16)((D_8AF3A664->status) & 0xFFFE);
    }
}

/* mkdraft:func_8AF25EA0 begin */

void func_8AF25EA0(void) {
    (UI_TEXT(D_8AF3A3C0)->archive) = 0x36;
    (UI_TEXT(D_8AF3A3C0)->entry) = 0x4B;
    if (D_8AF3A6E6 >= 0x15) {
        func_800547F4(D_8AF3A660);
        Save_CommitTypedRecord(0x13, 0);
        Save_FlushBank(3);
        func_8AF24628();
        D_8AF3A662 = 3;
        func_8AF25F40(0);
        func_8AF00130(0xC2);
    }
    D_8AF3A6E6 += 1;
}
/* mkdraft:func_8AF25EA0 end */

extern void Audio_FadeOutMusic(s32);
extern void Audio_PlayMusic(s32);
extern void func_8AF00130(s32);

s32 func_8AF25F40(s16 mode) {
    F43_49A8State *panel; // PORT: was an N64-offset view (unk_40..unk_54)
    f32 x;
    f32 y;
    f32 scale;
    f32 tx;
    f32 ty;
    // Function-scope statics: retail re-materializes each address per access.
    static f32 sStepX;
    static f32 sStepY;
    static f32 sScaleStep;
    static s16 sFrame;

    switch (D_8AF3A661) {
        case 0:
            panel = &D_8AF3A470;
            break;
        case 1:
            panel = &D_8AF3A4E8;
            break;
        case 2:
            panel = &D_8AF3A560;
            break;
    }
    switch (mode) {
        case 0:
            tx = panel->x2;
            ty = panel->y2;
            x = D_8AF3A6E0->x;
            y = D_8AF3A6E0->y;
            scale = 0.1f;
            sStepX = (tx - x) / 15.0f;
            sStepY = (ty - y) / 15.0f;
            panel->x = x;
            panel->y = y;
            panel->scaleX = scale;
            panel->scaleY = scale;
            sScaleStep = (1.0f - scale) / 15.0f;
            sFrame = 0;
            Audio_FadeOutMusic(0xF);
            func_8AF00130(0xEC);
            return 0;
        case 1:
            panel->scaleX += sScaleStep;
            panel->scaleY += sScaleStep;
            panel->x += sStepX;
            panel->y += sStepY;
            if (sFrame >= 15) {
                panel->scaleX = 1.0f;
                panel->x = panel->x2;
                panel->scaleY = 1.0f;
                panel->y = panel->y2;
                Audio_PlayMusic(0x49);
                func_8AF00130(0xED);
                return -1;
            }
            sFrame++;
            break;
    }
    return 0;
}
// PORT: declared in fragment44.h with host types

void func_8AF2610C(void) {
    (D_8AF3A664->status) = (u16) ((D_8AF3A664->status) & 0xFFFE);
    if (func_8AF25F40(1) == -1) {
        D_8AF3A662 = 4;
    }
}

extern void Audio_PlayMusic(s32);
s32 Audio_GetPlayingNoteCount();

void func_8AF26154(void) {
    if (Audio_GetPlayingNoteCount() == 0) {
        (D_8AF3A664->status) = (u16) ((D_8AF3A664->status) | 1);
        Audio_PlayMusic(7);
        D_8AF3A662 = 5;
        if (D_8AF3A661 == 2) {
            D_8AF3A662 = 6;
        }
    }
}

extern void func_8AF00130(s32);
// PORT: D_8AF263C0 is declared in a header
void func_8AF261C0(void) {
    (UI_TEXT(D_8AF3A3C0)->archive) = 0x36;
    (UI_TEXT(D_8AF3A3C0)->entry) = 0x4C;
    if ((*(u16 *)((u8 *)(D_8AF263C0) + (8))) & 0x8000) {
        (D_8AF3A664->status) = (u16) ((D_8AF3A664->status) & 0xFFFE);
        D_8AF3A662 = 0;
        func_8AF00130(0xC2);
    }
}

void func_8AF26234(void) {
    (UI_TEXT(D_8AF3A3C0)->archive) = 0x36;
    (UI_TEXT(D_8AF3A3C0)->entry) = 0x4D;
    (D_8AF3A664->status) = (u16) ((D_8AF3A664->status) | 1);
    if ((*(u16 *)((u8 *)(D_8AF263C0) + (8))) & 0x8000) {
        D_8AF3A662 = 7;
        func_8AF00130(0xC2);
    }
}

void func_8AF262AC(void) {
    (UI_TEXT(D_8AF3A3C0)->archive) = 0x36;
    (UI_TEXT(D_8AF3A3C0)->entry) = 0x4E;
    (D_8AF3A664->status) = (u16) ((D_8AF3A664->status) | 1);
    if ((*(u16 *)((u8 *)(D_8AF263C0) + (8))) & 0x8000) {
        D_8AF3A662 = 8;
        func_8AF00130(0xC2);
    }
}

void func_8AF26324(void) {
    (UI_TEXT(D_8AF3A3C0)->archive) = 0x36;
    (UI_TEXT(D_8AF3A3C0)->entry) = 0x4F;
    (D_8AF3A664->status) = (u16) ((D_8AF3A664->status) | 1);
    if ((*(u16 *)((u8 *)(D_8AF263C0) + (8))) & 0x8000) {
        (D_8AF3A664->status) = (u16) ((D_8AF3A664->status) & 0xFFFE);
        D_8AF3A662 = 0;
        func_8AF00130(0xC2);
    }
}

void func_8AF263AC(void) {
}
