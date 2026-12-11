#include "global.h"
#include "fragment17.h"
#include "4EE50.h" // PORT: UiNode for the typed node accesses
#include "4F800.h" // PORT

// PORT: the area select's slide state (D_8220E2D0 and D_8220E2F6 on the N64, 0x28 bytes): its pointers are host
// pointers, so it is a host struct owned here rather than the lifted 0x24-byte s32 storage it overflowed
static Fragment17SlideState sSlideState;

// This object's .data (0x8220D6F0-0x8220D770): four animation key lists, the
// records that point at them, the record table used by func_822000F0, and the
// slide state func_82200020 keeps between geo callbacks.

s16 D_8220D6F0[8] = { 0x3C, -1, 2, 1, 2, 2, 2, 1 };
Fragment17AnimKeys D_8220D700 = { 1, 4, D_8220D6F0 };
s16 D_8220D708[12] = { 0x28, -1, 1, 1, 1, 2, 2, 1, 2, 2, 2, 1 };
Fragment17AnimKeys D_8220D720 = { 1, 6, D_8220D708 };
s16 D_8220D728[8] = { 0x50, -1, 2, 1, 2, 2, 2, 1 };
Fragment17AnimKeys D_8220D738 = { 1, 4, D_8220D728 };
s16 D_8220D740[8] = { 0x78, -1, 1, 1, 1, 2, 1, 1 };
Fragment17AnimKeys D_8220D750 = { 1, 4, D_8220D740 };
uintptr_t D_8220D758[4] = { (uintptr_t)&D_8220D700, (uintptr_t)&D_8220D720, (uintptr_t)&D_8220D738, (uintptr_t)&D_8220D750 }; // PORT: pointers (s32 in the decomp)
static s16 D_8220D768 = 0;
static s16 D_8220D76C = 0;


/* mkdraft:func_82200020 begin */


s32 func_82200020(s32 arg0, void *arg1) {
    s16 pos;
    s16 lim;

    switch (arg0) {
    default:
        break;
    case 0:
        ((UiImageNode *)arg1)->renderMode = 0x21; // PORT: typed (an image node)
        // FAKE: &D_8220D758 + 0x14 and &D_8220D750 + 0x18 resolve to this TU's statics
        // D_8220D76C (0x8220D76C) and D_8220D768 (0x8220D768); they are spelled as an
        // offset from a preceding extern object on purpose. Naming the statics directly
        // keeps one address base live in a register across case 1 and rematerializes the
        // seven global accesses differently: plain diff 1310.
        D_8220D76C /* PORT: was &D_8220D758 + 0x14 (N64 adjacency) */ = ((UiNode *)arg1)->x;
        // FAKE: as1 fills the case-0 branch delay slot with the statement whose .loc line
        // is later. The target ends case 0 with or v0,zero,zero / jr ra / sh zero, so this
        // store's line has to sort after the shared return's. In source order it sits
        // before that return (line 68), so #line 100 moves its .loc past it; #line 38
        // resumes the file's numbering at the break, still below 100. Without both
        // directives: plain diff 265.
#line 100
        D_8220D768 /* PORT: was &D_8220D750 + 0x18 */ = 0;
#line 38
        break;
    case 1:
        if (sSlideState.unk_26 != 0) { // PORT: D_8220E2F6 is this field
            pos = D_8220D768 /* PORT: was &D_8220D708 + 0x60 */;
            if (pos < 0x280) {
                pos += 0x40;
                D_8220D768 /* PORT: was &D_8220D720 + 0x48 */ = pos;
                // FAKE: reading the clamp bound from a local keeps uopt from propagating
                // 0x280 into the store below, so the constant gets its own register
                // (addiu v0,zero,0x280, the register pos already holds) instead of v1.
                // The lim = 0 after the clamp is dead and emits no instruction; it exists
                // only to stop the propagation. Without this local: plain diff 155.
                lim = 0x280;
                if (pos > lim) {
                    pos = lim;
                    lim = 0;
                    D_8220D768 /* PORT: was &D_8220D728 + 0x40 */ = pos;
                }
            }
        }
        pos = D_8220D768 /* PORT: was &D_8220D738 + 0x30 */;
        if (pos >= 0x280) {
            ((UiNode *)arg1)->status &= 0xFFFD;
        } else {
            ((UiNode *)arg1)->status |= 2;
        }
        ((UiNode *)arg1)->x = pos + D_8220D76C;
        D_8220D768 /* PORT: was &D_8220D700 + 0x68 */ = pos;
        break;
    }
    return 0;
}
/* mkdraft:func_82200020 end */

/* mkdraft:func_822000F0 begin */
// PORT: func_800506A4 and func_80050578 come from 4F800.h

s32 func_822000F0(s32 arg0, void *arg1) {
    s32 index = ((UiNode *)arg1)->userData;

    switch (arg0) {
    case 0:
        ((UiImageNode *)arg1)->renderMode = 0x21; // PORT: typed (an image node)
        if (index == 1) {
            ((UiNode *)arg1)->status &= 0xFFFD;
        }
        break;
    case 1:
        if (func_800506A4(arg1) != 0) {
            s32 idx = guRandom() & 3;
            func_80050578(arg1, (void *)D_8220D758[idx]);
        }
        break;
    }
    return 0;
}
/* mkdraft:func_822000F0 end */

/* mkdraft:func_82200184 begin */
extern u8 *func_80047588(s32 flags, s32 side);
extern s32 func_8004C8C0(u16 arg0);
// PORT: func_8004D690 is declared in port_types.h
extern void *func_8004DC6C(s32 arg0);
extern void func_8004DCFC(u8 *cursor, s32 *flags);
// PORT: the UI tree functions come from 4EE50.h and 4F800.h
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h

// Slide state kept between this fragment's geo callbacks; func_822003EC passes
// the address of D_8220E2D0 to func_82200184. Fields 0x8-0x18 hold the cursors
// that func_8004DCFC scans for the condition flags combined at 0x8220025C.

// arg0 is typed s32 * by the file's prototype, which func_822003EC calls with
// &sSlideState; the casts below reach the state fields through that prototype.


void func_82200184(void *arg0, intptr_t arg1) { // PORT: arg0 is a Fragment17SlideState, arg1 a pointer (Unk667B0)
    s32 scan_flags_0;
    s32 scan_flags_1;
    s32 scan_flags_2;
    s32 scan_flags_3;
    s32 scan_flags_4;
    void *pool_state;
    void *node;

    _bzero(((Fragment17SlideState *)arg0), sizeof(Fragment17SlideState)); // PORT: was 0x28 (the N64 size)
    ((Fragment17SlideState *)arg0)->unk_00 = -1;
    ((Fragment17SlideState *)arg0)->unk_04 = func_8004D690(6);
    ((Fragment17SlideState *)arg0)->unk_08 = (u8 *)func_8004DC6C(0xD);
    ((Fragment17SlideState *)arg0)->unk_0C = (u8 *)func_8004DC6C(0x14);
    ((Fragment17SlideState *)arg0)->unk_10 = (u8 *)func_8004DC6C(0x1A);
    ((Fragment17SlideState *)arg0)->unk_14 = (u8 *)func_8004DC6C(0xAA);
    ((Fragment17SlideState *)arg0)->unk_18 = (u8 *)func_8004DC6C(0xBD);
    if (((Fragment17SlideState *)arg0)->unk_08 != NULL) {
        func_8004DCFC(((Fragment17SlideState *)arg0)->unk_08, &scan_flags_0);
    }
    if (((Fragment17SlideState *)arg0)->unk_0C != NULL) {
        func_8004DCFC(((Fragment17SlideState *)arg0)->unk_0C, &scan_flags_1);
    }
    if (((Fragment17SlideState *)arg0)->unk_10 != NULL) {
        func_8004DCFC(((Fragment17SlideState *)arg0)->unk_10, &scan_flags_2);
    }
    if (((Fragment17SlideState *)arg0)->unk_14 != NULL) {
        func_8004DCFC(((Fragment17SlideState *)arg0)->unk_14, &scan_flags_3);
    }
    if (((Fragment17SlideState *)arg0)->unk_18 != NULL) {
        func_8004DCFC(((Fragment17SlideState *)arg0)->unk_18, &scan_flags_4);
    }
    func_8004C8C0(0xE);
    func_80047588(scan_flags_0 | 8 | scan_flags_1 | scan_flags_2 | scan_flags_3 | scan_flags_4, 0);
    pool_state = MainPool_AllocState(main_pool_get_available(), 0);
    ((Fragment17SlideState *)arg0)->unk_1C =
        (void *)func_8004EB58(pool_state, ((Fragment17SlideState *)arg0)->unk_08); // PORT: no s32 casts (host pointers)
    MainPool_FinalizeAllocation(pool_state);
    func_8004E308(func_8005049C(((Fragment17SlideState *)arg0)->unk_1C, 0x6D61696B), &func_82200020, NULL);
    node = func_8005049C(((Fragment17SlideState *)arg0)->unk_1C, 0x45594553);
    func_8004E308(node, func_822000F0, NULL);
    func_8005053C(node, &D_8220E2F8);
    func_80050578(node, (void *)D_8220D758[0]);
    func_8004E308(func_8005049C(((Fragment17SlideState *)arg0)->unk_1C, 0x4D415955), func_822000F0,
                  (void *)1);
    ((Fragment17SlideState *)arg0)->unk_20 = (void *)arg1;
    _bzero((void *)arg1, 0x28);
    ((Fragment17SlideState *)arg0)->unk_24 = 0;
}
/* mkdraft:func_82200184 end */

/* mkdraft:func_82200374 begin */

// Selects one of eight codes from the slide state's selector word (offset 0x0)
// and, for selector 1, the flag at offset 0x24.


s32 func_82200374(void) {
    s32 result = 0;

    switch (sSlideState.unk_00) {
    case 0:
        result = 1;
        break;
    case 1:
        if (sSlideState.unk_24 != 0) {
            result = 7;
        } else {
            result = 2;
        }
        break;
    case 2:
        result = 3;
        break;
    case 3:
        result = 4;
        break;
    case 4:
        result = 5;
        break;
    case 5:
        result = 6;
        break;
    }
    return result;
}
/* mkdraft:func_82200374 end */

// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern void Gfx_InitDisplayListBuffers(s32, s32);
extern void Gfx_FreeDisplayListBuffers(void);
// PORT: StageContext_Allocate is declared in port_types.h
// PORT: func_8004C09C is declared in port_types.h
extern void func_80055948(s32);
extern void func_80054E48(s32);
extern u8 *Asset_LoadToSegment(s32, u8 *, u8 *, s32);
extern u8 D_1000000[], D_446E30[], D_447D00[];
// PORT: func_80008514 is declared in port_types.h
extern void func_80008574(void);
extern void func_80047610(void);
extern void func_8004C398(void);
extern void func_82200184(void *, intptr_t);
extern void func_822033BC(void *);
extern void func_8220792C(void *, s32);

s32 func_822003EC(u32 arg0, intptr_t arg1) { // PORT: arg1 is Game_State02_Run's &sp30; returns the choice (the N64 leaves func_82200374's v0)
    s32 phase;
    s32 mode;
    void *configuration; // PORT: a pointer (was 32-bit)

    switch (arg0) {
        case 0:
            phase = 0;
            mode = -1;
            break;
        case 1:
            phase = 1;
            mode = 0;
            break;
        case 2:
            phase = 1;
            mode = 1;
            break;
        case 3:
            phase = 1;
            mode = 2;
            break;
        case 4:
            phase = 1;
            mode = 3;
            break;
        case 5:
            phase = 1;
            mode = 4;
            break;
        case 6:
            phase = 1;
            mode = 5;
            break;
        case 7:
            phase = 1;
            mode = 1;
            break;
        default:
            phase = 1;
            mode = -1;
            break;
    }
    main_pool_push_state(0x47424348); // "GBCH"
    Gfx_InitDisplayListBuffers(0x20000, 0);
    configuration = StageContext_Allocate(1, 0, 2, 0, 2, 1);
    func_8004C09C(263);
    func_80055948(3);
    func_82200184(&sSlideState, arg1);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    func_80008514(configuration);
    while (phase >= 0) {
        main_pool_push_state(0x6D707263); // "mprc"
        switch (phase) {
            case 0:
                func_822033BC(&sSlideState);
                func_8220402C();
                if (sSlideState.unk_00 >= 0) {
                    phase = 1;
                } else {
                    phase = -1;
                }
                break;
            case 1:
                func_8220792C(&sSlideState, mode);
                phase = -1;
                func_82208DCC();
                break;
        }
        main_pool_pop_state(0x6D707263); // "mprc"
    }
    func_80008574();
    func_80054E48(3);
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x47424348); // "GBCH"
    return func_82200374(); // PORT: returned explicitly
}
