#ifndef _72540_H_
#define _72540_H_

#include "global.h"

typedef struct unk_func_80071984_entry {
    /* 0x00 */ void *unk_00; // PORT: the loaded model (was s32)
    /* 0x04 */ s32 unk_04;   // N64 address of its geo layout (ModelLibrary_GetFirstLayout)
    /* 0x08 */ s32 unk_08;   // main-pool bytes it took
} unk_func_80071984_entry;

typedef struct unk_func_80071984 {
    /* 0x000 */ unk_func_80071984_entry unk_000[0xE3 + 4]; // PORT: + the Japanese My Room decorations (japanese_decor.h)
    /* 0xAA4 */ s32 unk_AA4;
} unk_func_80071984;


/* Function prototypes */
// PORT: the table is passed as a pointer (was s32); 0xAA8 bytes on the N64, sizeof on the host
void *ModelLibrary_InitLoadTable(void *arg0, void *arg1);
void func_80071A40(void *arg0, s16 *arg1);
void *func_80071ADC(void *arg0, s32 arg1);


void func_80071984(void *arg0, s32 arg1);
s32 func_80071AA0(void *arg0, s32 arg1);

#endif // _72540_H_
