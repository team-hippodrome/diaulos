#ifndef _GB_TOWER_EMULATOR_H_
#define _GB_TOWER_EMULATOR_H_

#include "global.h"

// Per-session emulator state. The Transfer Pak functions pass &pfs and &status to the
// libultra osGbpak* calls, and the handwritten core (gb_tower_emulator_core) keeps a
// pointer to it in $gp. Stadium 1's equivalent is unk_D_8122B2C0 (different layout).
typedef struct GbEmuContext {
    /* 0x0000 */ u8 unk_0000[0x208];
    /* 0x0208 */ u8 unk_0208[0x40];
    /* 0x0248 */ u8 unk_0248[0x40];
    /* 0x0288 */ u8 unk_0288[0x100];
    /* 0x0388 */ u8 unk_0388[0x400];
    /* 0x0788 */ u8 unk_0788[0x8];
    /* 0x0790 */ u8 unk_0790[0x4000];
    /* 0x4790 */ u8 unk_4790[0xC00];
    /* 0x5390 */ s32 unk_5390;
    /* 0x5394 */ u32 unk_5394;
    /* 0x5398 */ s32 unk_5398; // frame counter value when the clock was last set
    /* 0x539C */ s32 unk_539C;
    /* 0x53A0 */ u32 unk_53A0; // cartridge ROM size in bytes
    /* 0x53A4 */ u32 unk_53A4;
    /* 0x53A8 */ s32 unk_53A8;
    /* 0x53AC */ u8 unk_53AC[0x4];
    /* 0x53B0 */ u8* unk_53B0;
    /* 0x53B4 */ u8* unk_53B4;
    /* 0x53B8 */ u8* unk_53B8;
    /* 0x53BC */ u8* unk_53BC;
    /* 0x53C0 */ u8* unk_53C0;
    /* 0x53C4 */ u8 unk_53C4[0x4];
    /* 0x53C8 */ u8* unk_53C8; // compressed audio data
    /* 0x53CC */ s32 unk_53CC;
    /* 0x53D0 */ u8 unk_53D0[0x24];
    /* 0x53F4 */ u16 unk_53F4;
    /* 0x53F6 */ u8 unk_53F6[0x4];
    /* 0x53FA */ u16 unk_53FA;
    /* 0x53FC */ u16 unk_53FC;
    /* 0x53FE */ u16 unk_53FE; // buttons held
    /* 0x5400 */ u16 gbButtons; // the held buttons as the Game Boy's P1 nibbles (from unk_53FE)
    /* 0x5402 */ u16 unk_5402; // buttons pressed this frame
    /* 0x5404 */ u8 unk_5404[0x4];
    /* 0x5408 */ s8 unk_5408;
    /* 0x5409 */ s8 unk_5409; // game screen fade level
    /* 0x540A */ u8 unk_540A;
    /* 0x540B */ u8 sgbPlayer; // Super Game Boy multiplayer: the controller P1 reports (MLT_REQ)
    /* 0x540C */ u8 sgbPlayerMask; // MLT_REQ's player count bits
    /* 0x540D */ u8 sgbMaskShown; // MASK_EN in effect: a frame late, 4 frames late after a cancel (unk_5D53)
    /* 0x540E */ u8 sgbMaskEn; // the last MASK_EN sent
    /* 0x540F */ u8 unk_540F; // 0x80: a border transfer (CHR_TRN / PCT_TRN) came; unk_5410 once the mask is off
    /* 0x5410 */ u8 unk_5410; // a Super Game Boy border is ready: the tower slides to it (func_81509810)
    /* 0x5411 */ u8 unk_5411[0x80];
    /* 0x5491 */ u8 unk_5491;
    /* 0x5492 */ u8 unk_5492[0x7];
    /* 0x5499 */ u8 unk_5499;
    /* 0x549A */ u8 unk_549A;
    /* 0x549B */ u8 unk_549B;
    /* 0x549C */ u8 unk_549C;
    /* 0x549D */ u8 unk_549D[0xB];
    /* 0x54A8 */ volatile u8 unk_54A8[0x80];
    /* 0x5528 */ volatile u8 unk_5528[0x10];
    /* 0x5538 */ u8 unk_5538[0x40];
    /* 0x5578 */ u8 unk_5578[0x40];
    /* 0x55B8 */ u8 unk_55B8[0x200];
    /* 0x57B8 */ u8 unk_57B8[0x200];
    /* 0x59B8 */ u8 unk_59B8[0x200]; // per 256-byte page of cartridge RAM; nonzero entries set to 2 once written back
    /* 0x5BB8 */ u8 unk_5BB8[0x2C];
    /* 0x5BE4 */ OSGbpakId cartridgeId; // cartridge header read at startup; later reads must match it
    /* 0x5C34 */ OSGbpakId gbpakId; // cartridge header read before each transfer
    /* 0x5C84 */ OSPfs pfs;
    /* 0x5CEC */ u8* transferBuffer;
    /* 0x5CF0 */ u32 gbAddress; // cartridge address of the current Transfer Pak transfer
    /* 0x5CF4 */ s32 transferSize;
    /* 0x5CF8 */ u32 romChecksum; // running byte sum of the ROM read through the Transfer Pak
    /* 0x5CFC */ u8* unk_5CFC;
    /* 0x5D00 */ u32 probePattern[8]; // 32-byte block written to cartridge RAM and read back
    /* 0x5D20 */ u16 probeAddress; // cartridge RAM offset of the probe block
    /* 0x5D22 */ u16 pakRomBank; // MBC ROM bank last written through the Transfer Pak
    /* 0x5D24 */ u8 unk_5D24[0x20];
    /* 0x5D44 */ u8 probeValid; // set once the probe block has been written and verified
    /* 0x5D45 */ u8 unk_5D45;
    /* 0x5D46 */ u8 unk_5D46;
    /* 0x5D47 */ u8 unk_5D47; // Transfer Pak thread request
    /* 0x5D48 */ volatile u8 unk_5D48; // nonzero while the Transfer Pak thread is busy
    /* 0x5D49 */ volatile u8 unk_5D49;
    /* 0x5D4A */ volatile u8 unk_5D4A; // Transfer Pak connected
    /* 0x5D4B */ u8 status;
    /* 0x5D4C */ u8 pakPort; // the controller port of the Transfer Pak the cartridge is in
    /* 0x5D4D */ s8 unk_5D4D; // Transfer Pak retry budget
    /* 0x5D4E */ u8 pakRamBank; // MBC RAM bank last written through the Transfer Pak
    /* 0x5D4F */ u8 pakMbcMode; // MBC banking mode last written through the Transfer Pak
    /* 0x5D50 */ u8 unk_5D50;
    /* 0x5D51 */ u8 unk_5D51; // nonzero: func_81500B4C writes the MBC3 clock instead of a RAM page
    /* 0x5D52 */ u8 unk_5D52;
    /* 0x5D53 */ u8 unk_5D53;
    /* 0x5D54 */ volatile u8 unk_5D54;
    /* 0x5D55 */ u8 unk_5D55[0x5];
    /* 0x5D5A */ u8 rtcRegisters[5]; // cartridge MBC3 clock registers 0x08-0x0C, latched by func_815009E0
    /* 0x5D5F */ u8 unk_5D5F[0x5];
    /* 0x5D64 */ u8 unk_5D64[6]; // running clock: frames, then the five MBC3 clock registers
    /* 0x5D6A */ u8 unk_5D6A[0x3];
    /* 0x5D6D */ u8 unk_5D6D[5]; // clock register values func_81500B4C writes to the cartridge
    /* 0x5D72 */ u8 unk_5D72;
    /* 0x5D73 */ u8 unk_5D73[0x7];
    /* 0x5D7A */ u16 unk_5D7A; // ROM bank slots in unk_53C8 (func_81503C28: (D_8152EA60 + 0x80000) / 0x4000)
    /* 0x5D7C */ u16 unk_5D7C; // slots in use, 2 (banks 0 and 1) and up (func_8150D444)
    // PORT: the rest of the 0x33200-byte context, which the C code reaches by raw offsets ((u8*)emu + 0x12F90 and the
    // like) and the hand-written core through $gp. Named here so the host layout keeps every part (the host struct
    // above is a little larger than the N64 one: pointers and OSPfs).
    /* 0x5D7E */ u8 unk_5D7E[0xA];
    /* 0x5D88 */ u32 romBankSlots[0x82]; // func_8150D444's LRU list: (bank << 16) | slot, least recently used first
    /* 0x5F90 */ u8 wram[0x8000]; // Game Boy work RAM 0xC000-0xDFFF, eight 4 KB banks on the Game Boy Color
    /* 0xDF90 */ u8 sgbBorderChr[0x2000]; // Super Game Boy CHR_TRN (Stadium 1's layout, unk_D_8122B2C0)
    /* 0xFF90 */ u8 sgbBorderMap[0x800]; // PCT_TRN
    /* 0x10790 */ u8 sgbBorderPalettes[0x80];
    /* 0x10810 */ u8 unk_10810[0x780];
    /* 0x10F90 */ u8 sgbSystemPalettes[0x1000]; // PAL_TRN
    /* 0x11F90 */ u8 sgbAttrFiles[0x1000]; // ATTR_TRN
    /* 0x12F90 */ u8 cartRam[0x20000]; // cartridge RAM, up to 128 KB (header 0x149 code 4); pages written back by 256
    /* 0x32F90 */ u8 unk_32F90[0x270];
} GbEmuContext; // size = 0x33200 on the N64

// PORT: the context's size in the emulator heap (the host struct is larger than 0x33200), and what the heap grows by
#define GB_EMU_CONTEXT_SIZE ((s32)((sizeof(GbEmuContext) + 0xF) & ~0xF))
#define GB_EMU_HEAP_EXTRA (GB_EMU_CONTEXT_SIZE - 0x33200 + 0x20000)

// Bump allocator for the audio output buffers. Same shape and semantics as libultra's
// ALHeap (base, cur, len, count) and alHeapInit/alHeapDBAlloc, with integer addresses.
typedef struct GbAudioHeap {
    /* 0x00 */ uintptr_t base; // 16-byte aligned start of the arena (PORT: an address, was s32)
    /* 0x04 */ uintptr_t cur; // next free address
    /* 0x08 */ s32 len; // usable size in bytes
    /* 0x0C */ s32 count; // number of successful allocations
} GbAudioHeap; // size = 0x10

// Audio output settings, filled in by func_8150DD20.
typedef struct GbAudioOutputConfig {
    /* 0x00 */ u8 pad0[2];
    /* 0x02 */ u16 frequency; // requested AI sample rate (48000 Hz)
    /* 0x04 */ s16 actualFrequency; // rate returned by osAiSetFrequency
    /* 0x06 */ s16 samplesPerFrame; // frequency / D_81535E1C, rounded up to 16
    /* 0x08 */ s16 maxSamplesPerFrame; // samplesPerFrame + 16
    /* 0x0A */ s16 minSamplesPerFrame; // samplesPerFrame - 16
} GbAudioOutputConfig;

// PORT: the C Game Boy core that replaces the hand-written MIPS one, and the frame the RSP microcode composed
// (gb_tower_emulator_core.c)
void Port_GbPresent(GbEmuContext* emu, OSTask_t* task);
u8* func_8150D444(GbEmuContext* emu, s32 bank);
void func_815099E0(GbEmuContext* emu);
s32 func_81509FB4(GbEmuContext* emu, s32 lines);
s32 func_81509810(GbEmuContext* emu, u8* image);


#endif
