#include "global.h"
#include "controller.h"
#include "fragment76.h"
#include "4420.h"
#include "4AC10.h"
#include "65820.h"
#include "78D0.h"
#include "audio_cue_dispatch.h"
#include "3280.h"
#include "47580.h"
#include "4CC20.h"
#include "8470.h"

/* The title ends across the aligned data/rodata boundary. Preserve its
 * final eight bytes before this file's jump tables. */
const u32 D_8F7022E0[2] = { 0xA1C1A4EB, 0 };

void func_8F700020(void) {
}

// PORT: the AI record (sAiRecord, below) keeps the ROM's big-endian bytes: its first word holds the page-3 flags
static s32 AiEditor_ReadFlags(const void* value) {
    const u8* b = value;
    return (s32)(((u32)b[0] << 24) | ((u32)b[1] << 16) | ((u32)b[2] << 8) | b[3]);
}

static void AiEditor_WriteFlags(void* value, s32 flags) {
    u8* b = value;
    b[0] = (u32)flags >> 24;
    b[1] = (u32)flags >> 16;
    b[2] = (u32)flags >> 8;
    b[3] = (u32)flags;
}

extern u16 D_8F702288, D_8F70228C;
extern char D_8F7022A0[], D_8F7022A4[], D_8F7022AC[], D_8F7022B4[], D_8F7022BC[], D_8F7022C4[], D_8F7022CC[];
void func_8F700028(void* opaque) {
    F76MenuEntry* entry = opaque;
    if (D_8F7023B0 == entry->bank) {
        switch (entry->kind) {
        case 0:
            Font_PrintfAligned((entry->column - 1) * D_8F702288, entry->row * D_8F70228C, 2, entry->label);
            break;
        case 1: case 2: case 3: case 4:
            Font_PrintfAligned((entry->column - 1) * D_8F702288, entry->row * D_8F70228C, 2, entry->label);
            Font_Printf(entry->column * D_8F702288, entry->row * D_8F70228C, D_8F7022A0, *(u8*)entry->value);
            break;
        case 5:
            Font_PrintfAligned((entry->column - 1) * D_8F702288, entry->row * D_8F70228C, 2, entry->label);
            if ((AiEditor_ReadFlags(entry->value) & entry->maximum) != 0) {
                Font_Printf(entry->column * D_8F702288, entry->row * D_8F70228C, D_8F7022A4);
            } else {
                Font_Printf(entry->column * D_8F702288, entry->row * D_8F70228C, D_8F7022AC);
            }
            break;
        case 6:
            Font_PrintfAligned((entry->column - 1) * D_8F702288, entry->row * D_8F70228C, 2, entry->label);
            if ((AiEditor_ReadFlags(entry->value) & entry->maximum) != 0) {
                Font_Printf(entry->column * D_8F702288, entry->row * D_8F70228C, D_8F7022B4);
            } else {
                Font_Printf(entry->column * D_8F702288, entry->row * D_8F70228C, D_8F7022BC);
            }
            break;
        case 7:
            Font_PrintfAligned((entry->column - 1) * D_8F702288, entry->row * D_8F70228C, 2, entry->label);
            if ((AiEditor_ReadFlags(entry->value) & entry->maximum) == 0) {
                Font_Printf(entry->column * D_8F702288, entry->row * D_8F70228C, D_8F7022C4);
            } else {
                Font_Printf(entry->column * D_8F702288, entry->row * D_8F70228C, D_8F7022CC);
            }
            break;
        }
    }
}

// PORT: the title, えーあいつく〜る in EUC-JP (17 bytes). The lifted D_8F7022D4 holds only its first 12: the lifter sizes
// it up to the next symbol, D_8F7022E0, so the rest of the title read past the block (language_rom.cpp
// Port_DebugTextTranslate translates it)
static const char sAiEditorTitle[] = "\xA4\xA8\xA1\xBC\xA4\xA2\xA4\xA4\xA4\xC4\xA4\xAF\xA1\xC1\xA4\xEB";

extern F76MenuEntry D_8F701358[]; // PORT: lifted with the host layout (the N64 entries are 0x30 bytes, these are not)
extern s32 D_8F701350, D_8F701354;
void func_8F700420(void) {
    s32 index;

    Ui_DrawGradientPanel(0, 0, 640, 480, (u8 *)&D_8F701350, (u8 *)&D_8F701354);
    Font_ResetDrawState();
    Font_SetActive(16, 0);
    Font_PrintfAligned(320, 40, 1, sAiEditorTitle); // PORT: (was D_8F7022D4)
    Font_SetActive(4, 0);
    index = 0;
    if (D_8F701358->kind != 8) {
        do {
            if (index == D_8F7023B4) {
                Font_SetEnvColor(255, 255, 200, 255);
            } else {
                Font_SetEnvColor(128, 128, 100, 255);
            }
            func_8F700028(&D_8F701358[index]);
            index++;
        } while (D_8F701358[index].kind != 8);
    }
    Font_EndDraw();
}


// PORT: the 0x44-byte AI record copied from ROM. D_8F702368 was declared as one byte, so its lifted storage was
// 4 bytes and each copy overwrote the menu bank and cursor words that follow it.
static u8 sAiRecord[0x44];

void func_8F700538(u8 arg0) {
    u8 *temp_a2;

    if (!arg0) {
        return;
    }
    temp_a2 = D_15833A0 + arg0 * 0x44; // PORT: set before the call (its arguments are unsequenced)
    Dma_ReadRomChunks(sAiRecord, temp_a2 - 0x44, temp_a2, 0);
}
void func_8F70058C(u8 arg0) {
    u8 *temp_a2;
    u8 temp_a3 = arg0;
    if (temp_a3 != 0) {
        temp_a2 = (u8 *)((u32)&D_15833A0 + (temp_a3 * 0x44));
        Dma_CopyChunks(sAiRecord, temp_a2 - 0x44, temp_a2);
    }
}

void func_8F7005D8(void* opaque, s32* result) {
    F76MenuEntry* entry = opaque;
    switch (entry->kind) {
    case 1: case 2: case 3: case 4:
        *result = *(u8*)entry->value;
        return;
    case 5: case 6: case 7:
        *result = AiEditor_ReadFlags(entry->value); // PORT: (was *(s32*)entry->value)
        return;
    }
}

void func_8F700624(void* opaque, s32* value, u8 action) {
    F76MenuEntry* entry = opaque;
    switch (entry->kind) {
    case 1: case 2: case 3: case 4: {
        u32 step = (entry->maximum - entry->minimum) / 10U;
        switch (action) {
        case 4: *value += 1; break;
        case 5: *value -= 1; break;
        case 6: *value += step; break;
        case 7: *value -= step; break;
        }
        return;
    }
    case 5: case 6: case 7:
        *value ^= entry->maximum;
        return;
    }
}

void func_8F7006F0(void* opaque, s32 value) {
    F76MenuEntry* entry = opaque;
    switch (entry->kind) {
    case 3:
        if (value < entry->minimum) value = entry->minimum;
        if (value > entry->maximum) value = entry->maximum;
        *(u8*)entry->value = value;
        D_8F702361 = value;
        func_8F700538((u8)value);
        return;
    case 2: case 4:
        if (value < entry->minimum) value = entry->minimum;
        if (value > entry->maximum) value = entry->maximum;
        *(u8*)entry->value = value;
        return;
    case 5: case 6: case 7:
        AiEditor_WriteFlags(entry->value, value); // PORT: (was *(s32*)entry->value = value)
        return;
    }
}


void func_8F7007B8(u8 arg0) {
    s32 sp1C;

    Audio_PlayCue(1);
    func_8F7005D8(&D_8F701358[D_8F7023B4], &sp1C);
    func_8F700624(&D_8F701358[D_8F7023B4], &sp1C, arg0);
    func_8F7006F0(&D_8F701358[D_8F7023B4], sp1C);
}

s32 func_8F700858(void *arg0) {
    if (*(u16 *)((u8 *)arg0 + 8) & 0x200) {
        D_8F7023BC = 0xB;
        return 0x200;
    }
    if (*(u16 *)((u8 *)arg0 + 8) & 0x100) {
        D_8F7023BC = 0xB;
        return 0x100;
    }
    if (*(u16 *)((u8 *)arg0 + 8) & 0x800) {
        D_8F7023BC = 0xB;
        return 0x800;
    }
    if (*(u16 *)((u8 *)arg0 + 8) & 0x400) {
        D_8F7023BC = 0xB;
        return 0x400;
    }
    if (*(u16 *)((u8 *)arg0 + 8) & 8) {
        D_8F7023BC = 0xB;
        return 8;
    }
    if (*(u16 *)((u8 *)arg0 + 8) & 4) {
        D_8F7023BC = 0xB;
        return 4;
    }
    if (*(u16 *)((u8 *)arg0 + 8) & 2) {
        D_8F7023BC = 0xB;
        return 2;
    }
    if (*(u16 *)((u8 *)arg0 + 8) & 1) {
        D_8F7023BC = 0xB;
        return 1;
    }
    D_8F7023BC -= 1;
    if (D_8F7023BC <= 0) {
        D_8F7023BC = 1;
        if (*(u16 *)((u8 *)arg0 + 6) & 0x200) {
            D_8F7023BC = 2;
            return 0x200;
        }
        if (*(u16 *)((u8 *)arg0 + 6) & 0x100) {
            D_8F7023BC = 2;
            return 0x100;
        }
        if (*(u16 *)((u8 *)arg0 + 6) & 0x800) {
            D_8F7023BC = 2;
            return 0x800;
        }
        if (*(u16 *)((u8 *)arg0 + 6) & 0x400) {
            D_8F7023BC = 2;
            return 0x400;
        }
        if (*(u16 *)((u8 *)arg0 + 6) & 8) {
            D_8F7023BC = 2;
            return 8;
        }
        if (*(u16 *)((u8 *)arg0 + 6) & 4) {
            D_8F7023BC = 2;
            return 4;
        }
        if (*(u16 *)((u8 *)arg0 + 6) & 2) {
            D_8F7023BC = 2;
            return 2;
        }
        if (*(u16 *)((u8 *)arg0 + 6) & 1) {
            D_8F7023BC = 2;
            return 1;
        }
    }
    return 0;
}

extern u8 D_8F702295, D_8F702291;
void func_8F700A54(void) {
    s32 index;
    u8 column;
    u8 row;
    u8 bestIndex;
    u8 wrapIndex;
    u8 bestCoordinate;
    u8 wrapCoordinate;
    u8 coordinate;
    bestIndex = D_8F7023B4;
    wrapIndex = D_8F7023B4;
    column = ((F76MenuEntry*)D_8F701358)[(u32)D_8F7023B4].column;
    row = ((F76MenuEntry*)D_8F701358)[(u32)D_8F7023B4].row;
    bestCoordinate = 0;
    wrapCoordinate = row;
    Audio_PlayCue(1);
    index = 0;
    if (((u8*)D_8F701358)[0] != 8) {
        do {
            if (((F76MenuEntry*)D_8F701358)[index].bank == D_8F7023B0 &&
                ((F76MenuEntry*)D_8F701358)[index].column == column) {
                coordinate = ((F76MenuEntry*)D_8F701358)[index].row;
                if (coordinate < row && coordinate >= bestCoordinate) {
                    bestCoordinate = coordinate;
                    bestIndex = index;
                }
                if (coordinate > wrapCoordinate) {
                    wrapCoordinate = coordinate;
                    wrapIndex = index;
                }
            }
            index++;
        } while (((F76MenuEntry*)D_8F701358)[index].kind != 8);
    }
    if (D_8F7023B4 == bestIndex) {
        bestIndex = wrapIndex;
    }
    D_8F7023B4 = bestIndex;
}

void func_8F700B78(void) {
    s32 index;
    u8 column;
    u8 row;
    u8 bestIndex;
    u8 wrapIndex;
    u8 bestCoordinate;
    u8 wrapCoordinate;
    u8 coordinate;
    bestIndex = D_8F7023B4;
    wrapIndex = D_8F7023B4;
    column = ((F76MenuEntry*)D_8F701358)[(u32)D_8F7023B4].column;
    row = ((F76MenuEntry*)D_8F701358)[(u32)D_8F7023B4].row;
    bestCoordinate = D_8F702295;
    wrapCoordinate = row;
    Audio_PlayCue(1);
    index = 0;
    if (((u8*)D_8F701358)[0] != 8) {
        do {
            if (((F76MenuEntry*)D_8F701358)[index].bank == D_8F7023B0 &&
                ((F76MenuEntry*)D_8F701358)[index].column == column) {
                coordinate = ((F76MenuEntry*)D_8F701358)[index].row;
                if (coordinate > row && coordinate <= bestCoordinate) {
                    bestCoordinate = coordinate;
                    bestIndex = index;
                }
                if (coordinate < wrapCoordinate) {
                    wrapCoordinate = coordinate;
                    wrapIndex = index;
                }
            }
            index++;
        } while (((F76MenuEntry*)D_8F701358)[index].kind != 8);
    }
    if (D_8F7023B4 == bestIndex) {
        bestIndex = wrapIndex;
    }
    D_8F7023B4 = bestIndex;
}

void func_8F700CA4(void) {
    s32 index;
    u8 column;
    u8 row;
    u8 bestIndex;
    u8 wrapIndex;
    u8 bestCoordinate;
    u8 wrapCoordinate;
    u8 coordinate;
    bestIndex = D_8F7023B4;
    wrapIndex = D_8F7023B4;
    column = ((F76MenuEntry*)D_8F701358)[(u32)D_8F7023B4].column;
    row = ((F76MenuEntry*)D_8F701358)[(u32)D_8F7023B4].row;
    bestCoordinate = 0;
    wrapCoordinate = column;
    Audio_PlayCue(1);
    index = 0;
    if (((u8*)D_8F701358)[0] != 8) {
        do {
            if (((F76MenuEntry*)D_8F701358)[index].bank == D_8F7023B0 &&
                ((F76MenuEntry*)D_8F701358)[index].row == row) {
                coordinate = ((F76MenuEntry*)D_8F701358)[index].column;
                if (coordinate < column && coordinate >= bestCoordinate) {
                    bestCoordinate = coordinate;
                    bestIndex = index;
                }
                if (coordinate > wrapCoordinate) {
                    wrapCoordinate = coordinate;
                    wrapIndex = index;
                }
            }
            index++;
        } while (((F76MenuEntry*)D_8F701358)[index].kind != 8);
    }
    if (D_8F7023B4 == bestIndex) {
        bestIndex = wrapIndex;
    }
    D_8F7023B4 = bestIndex;
}

void func_8F700DC8(void) {
    s32 index;
    u8 column;
    u8 row;
    u8 bestIndex;
    u8 wrapIndex;
    u8 bestCoordinate;
    u8 wrapCoordinate;
    u8 coordinate;
    bestIndex = D_8F7023B4;
    wrapIndex = D_8F7023B4;
    column = ((F76MenuEntry*)D_8F701358)[(u32)D_8F7023B4].column;
    row = ((F76MenuEntry*)D_8F701358)[(u32)D_8F7023B4].row;
    bestCoordinate = D_8F702291;
    wrapCoordinate = column;
    Audio_PlayCue(1);
    index = 0;
    if (((u8*)D_8F701358)[0] != 8) {
        do {
            if (((F76MenuEntry*)D_8F701358)[index].bank == D_8F7023B0 &&
                ((F76MenuEntry*)D_8F701358)[index].row == row) {
                coordinate = ((F76MenuEntry*)D_8F701358)[index].column;
                if (coordinate > column && coordinate <= bestCoordinate) {
                    bestCoordinate = coordinate;
                    bestIndex = index;
                }
                if (coordinate < wrapCoordinate) {
                    wrapCoordinate = coordinate;
                    wrapIndex = index;
                }
            }
            index++;
        } while (((F76MenuEntry*)D_8F701358)[index].kind != 8);
    }
    if (D_8F7023B4 == bestIndex) {
        bestIndex = wrapIndex;
    }
    D_8F7023B4 = bestIndex;
}

void func_8F700EF4(void) {
    s32 index = 0;
    if (((u8*)D_8F701358)[0] != 8) {
        do {
            if (D_8F701358[index].bank == D_8F7023B0) {
                D_8F7023B4 = index;
                return;
            }
            index++;
        } while (D_8F701358[index].kind != 8);
    }
}

void func_8F700F48(void) {
    Audio_PlayCue(1);
    D_8F7023B0 = D_8F7023B0 + 1;
    if (D_8F7023B0 >= 3) {
        D_8F7023B0 = 0;
    }
    func_8F700EF4();
}

void func_8F700F90(void) {
    Audio_PlayCue(1);
    D_8F7023B0 = D_8F7023B0 - 1;
    if (D_8F7023B0 < 0) {
        D_8F7023B0 = 2;
    }
    func_8F700EF4();
}

void func_8F700FD8(void) {
    s32 temp_v0;
    temp_v0 = D_8F701358[D_8F7023B4].kind;
    switch (temp_v0) {
    case 0:
        D_8F7023B8 = 0;
        break;
    case 2:
        Audio_PlayCue(2);
        func_8F70058C(D_8F702361);
        break;
    }
}


void func_8F70104C(void) {
    Audio_PlayCue(3);
    D_8F7023B0 = 0;
    D_8F7023B4 = 2;
}

void func_8F70107C(void) {
    s32 temp_v0;

    temp_v0 = func_8F700858(D_80087200);
    if (temp_v0 == 0) {
        goto common_tail;
    }
    if (temp_v0 == 1) {
        goto result_1;
    }
    if (temp_v0 == 2) {
        goto result_2;
    }
    if (temp_v0 == 4) {
        goto result_4;
    }
    if (temp_v0 == 8) {
        goto result_8;
    }
    if (temp_v0 == 0x100) {
        goto result_100;
    }
    if (temp_v0 == 0x200) {
        goto result_200;
    }
    if (temp_v0 == 0x400) {
        goto result_400;
    }
    if (temp_v0 != 0x800) {
        goto common_tail;
    }
result_800:
    func_8F700A54();
    goto common_tail;
result_400:
    func_8F700B78();
    goto common_tail;
result_200:
    func_8F700CA4();
    goto common_tail;
result_100:
    func_8F700DC8();
    goto common_tail;
result_8:
    func_8F7007B8(4);
    goto common_tail;
result_4:
    func_8F7007B8(5);
    goto common_tail;
result_2:
    func_8F7007B8(7);
    goto common_tail;
result_1:
    func_8F7007B8(6);
common_tail:
    if (D_80087200->buttonsPressed & 0x8000) {
        func_8F700FD8();
    } else if (D_80087200->buttonsPressed & 0x4000) {
        func_8F70104C();
    } else if (D_80087200->buttonsPressed & 0x20) {
        func_8F700F90();
    } else if (D_80087200->buttonsPressed & 0x10) {
        func_8F700F48();
    }
}

void func_8F7011C8(void) {
    do {
        Game_ReadInputs();
        BgStage_DrawFrame();
        func_8F70107C();
        func_8F700420();
        BgStage_AdvanceFrame();
    } while (D_8F7023B8 != 0);
}

// PORT: the menu entries' value pointers were lifted to the AI record's N64 address (0x8F702368..0x8F7023AB), which
// the lifter backs with its own zeroed blocks, while the ROM record is copied into sAiRecord: every value read 0 (ares
// shows the record's 128s). Point them at sAiRecord. After the first call they no longer map back, so this runs once.
uint32_t Lift_N64Addr(const void* host); // PORT: src/port/data_lift.c
#define AI_RECORD_N64 0x8F702368u
static void AiEditor_BindRecord(void) {
    F76MenuEntry* entry;
    u32 addr;

    for (entry = D_8F701358; entry->kind != 8; entry++) {
        if (entry->value == NULL) {
            continue;
        }
        addr = Lift_N64Addr(entry->value);
        if (addr >= AI_RECORD_N64 && addr < AI_RECORD_N64 + sizeof(sAiRecord)) {
            entry->value = &sAiRecord[addr - AI_RECORD_N64];
        }
    }
}

void func_8F701224(void) {
    u8 value;
    AiEditor_BindRecord(); // PORT
    D_8F7023B0 = 0;
    D_8F7023B4 = 0;
    value = 1;
    D_8F702360 = value;
    D_8F7023AC = value;
    D_8F702361 = value;
    D_8F7023B8 = 1;
    func_8F700538(D_8F702360);
}

// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: StageContext_Allocate is declared in port_types.h
// PORT: ResourceManager_Init is declared in port_types.h
// PORT: StageContext_Activate is declared in port_types.h
extern void func_80047610(void);
s32 fragment76_main(s32 arg0, s32 arg1) {
    void *sp24; // PORT: a pointer (was 32-bit)
    main_pool_push_state(0x41494544);
    Gfx_InitDisplayListBuffers(0x10000, 0);
    sp24 = StageContext_Allocate(1, 1, 2, 0, 2, 1);
    Font_Init(0x1C, 0);
    ResourceManager_Init(3);
    func_8F701224();
    StageContext_Activate(sp24);
    StageLoader_RunFrames(2);
    StageFade_StartFromOpaque(0x10);
    func_8F7011C8();
    StageContext_Deactivate();
    func_80047610();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x41494544);
    return 0;
}
