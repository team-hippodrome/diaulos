#ifndef _FRAGMENT74_H_
#define _FRAGMENT74_H_

#include "global.h"


#include "4420.h"

typedef struct F74PrefixBF0 { BinArchive *context; // PORT: the trainer image archive (was a 32-bit pointer to the resource manager)
    s16 unk_04; s16 unk_06; } F74PrefixBF0;

typedef struct F74RuntimeState {
    F74PrefixBF0 prefix;
    s16 unk_08[4];
    s16 unk_10[4];
    u8 image[8200];
} F74RuntimeState;

/* Function prototypes */
void func_8F60009C(s16 *arg0, s32 arg1, s32 arg2);
void func_8F6000EC(s32 x, s32 y, u8* image);
void func_8F6001FC(void);
void func_8F60028C(void);
void func_8F6004D4(void);
void func_8F60051C(void);
s32 func_8F600610(void);
s32 func_8F600948(s32 arg0);
void func_8F6009F0(void);
s32 fragment74_main(s32 arg0, s32 arg1);


void func_8F600020(void *arg0);

#endif // _FRAGMENT74_H_
