// PORT: the GB Tower's Game Boy core in C.
//
// On the N64 the GB Tower (fragment gb_tower_emulator) runs a hand-written MIPS Game Boy / Super Game Boy emulator
// (asm/us/fragments/gb_tower_emulator/gb_tower_emulator_core.s, ROM 0x1590FB0..0x15953C0: $gp holds the context,
// fixed registers hold the Game Boy registers, opcodes dispatch through jump tables) and three custom RSP microcodes
// (D_8152C270, D_8152CD40, D_8152D930) that turn the Game Boy picture into the frame buffer. Neither runs on the host.
// This file is a C core behind the same four entry points the decompiled C calls (func_815099E0 init,
// func_81509FB4 run, func_81509810 border, func_8150D444 ROM bank slot) plus Port_GbPresent, which composes the frame
// the microcode would have. It is Stadion's core (src/port/gb_core.c there) adapted to Stadium 2's context, as bike
// chose (2026-12-04): Stadium 2's own code still loads the cartridge through the Transfer Pak, keeps the clock, writes
// the save back, mixes the sound, runs the menus and the Doduo/Dodrio speed-up.
//
// What it keeps from the MIPS core, read from its disassembly:
// - memory lives in the context: OAM/IO/HRAM at 0x0, VRAM at 0x790, WRAM, cartridge RAM (GbEmuContext fields);
// - the ROM comes in 16 KB bank slots (func_8150D444, an LRU over unk_53C8). Switching to a bank the tower has not
//   loaded yet (unk_54A8[bank] == 0) parks the bank and its slot in unk_5D54 / unk_5CFC and stops the CPU until the
//   tower's code has loaded it (from the N64 ROM's copy or through the Transfer Pak);
// - a write to cartridge RAM clears the page's unk_59B8 entry, which makes the tower write the page back;
// - the MBC is picked by the tower's cartridge feature bits (unk_539C), the bank masks by the ROM / RAM sizes;
// - MBC3's clock: the running registers unk_5D64[1..5] (advanced by func_8150665C), latched into unk_5D5F;
// - the run budget is in lines (154 per Game Boy frame, times the speed: 1x, 2x, 4x);
// - Super Game Boy packets set the context flags the C reads: unk_540E (MASK_EN), unk_540D (the mask in effect, a
//   frame late, 4 frames after a cancel: unk_5D53), unk_540F / unk_5410 (a border arrived: CHR_TRN / PCT_TRN, then
//   the mask cancelled), unk_5D72 (MLT_REQ off), and unk_5491 = 7 (a Game Boy Color game that booted in Super Game
//   Boy mode for its border cancelled the mask: the tower restarts it in colour);
// - unk_5491 & 1 runs the Super Game Boy (DMG CPU and LCD), else the Game Boy Color;
// - with no cartridge features yet (unk_539C == 0) the core runs the tower's own boot program (D_81511D00 /
//   D_81511E50: the boot logo while the cartridge loads).
#include "global.h"
#include "gb_tower_emulator.h"
#include "DiaulosPort.h"
#include "cheats.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void func_8150F93C(u16 address, u8 value, u16 time); // the tower's sound (gb_tower_emulator_15957C0.c)
u8 func_8150FD68(u16 address);

extern u8 D_81511D00[]; // the tower's boot program, Super Game Boy (0x150 bytes)
extern u8 D_81511E50[]; // the tower's boot program, Game Boy Color
extern u8 D_81512240[]; // N64 A/B/Z/Start (buttons >> 12) -> Game Boy buttons, u16 per entry (N64 byte order)
extern u8 D_81512260[]; // N64 D-pad (buttons >> 8 & 0xF) -> Game Boy directions, u16 per entry (N64 byte order)


// ---- machine state ----
static struct {
    // CPU
    u8 a, f, b, c, d, e, h, l;
    u16 sp, pc;
    int ime, imeDelay, halted;
    // memory (in the context)
    const u8* rom0;   // 0x0000-0x3FFF
    const u8* romBank; // 0x4000-0x7FFF
    u32 romBankNo;
    int stallBank;    // a bank the CPU waits for (-1: none)
    u8* vram;
    u8* wram;
    u8* oam;
    u8* io;
    u8* hram; // 0xFF80-0xFFFF (hram[0x7F] is IE)
    u8* sram;
    u32 sramSize;
    int mbc;      // 0 none, 1, 2, 3, 5
    int ramEnable, ramBank, rtcSelect, mbc1Mode;
    u32 romBankMask, ramBankMask;
    // timer / serial
    u32 divCounter, timaCounter, serialCounter;
    // LCD
    u32 dot;
    int windowLine;
    u32 lines, offLines;
    int vblank;
    u8 shades[144][160];  // 0-3 after BGP/OBP
    u8 bgIndex[160];
    // joypad / SGB
    int sgbPlayers, sgbPlayer;
    u8 lastP1;
    int pktState, pktBits, pktCount, pktTotal;
    u8 pkt[7 * 16];
    u16 sgbPal[4][4];
    u16 sgbSysPal[512][4];
    u8 sgbAttr[18][20];
    u8 sgbAttrFiles[45][90];
    int sgbMask;
    u8 frozen[144][160];
    // Game Boy Color
    int cgb, doubleSpeed, vbk, svbk;
    int bootDone; // the boot program wrote FF50: the CPU is parked at 0x100 until the tower resets the core
    u8 bgPal[64], objPal[64], bcps, ocps;
    u16 hdmaSrc, hdmaDst;
    int hdmaLeft;
    u8 bgAttr[160];
    u16 color[144][160];
    // the published picture (what the microcode got: the last frame finished while the mask was off)
    u8 shownShades[144][160];
    u8 shownAttr[18][20];
    u16 shownPal[4][4];
    u16 shown[144][160];
    int shownCgb, shownLcdOn, shownMask;
    u32 soundCycles; // machine cycles since the run started (time stamp for the tower's sound)
    int trnCmd, trnFrames;
    u8 trnArg;
    int initialised;
} G;

static GbEmuContext* gEmu;

#define FZ 0x80
#define FN 0x40
#define FH 0x20
#define FC 0x10

static void SgbWriteP1(u8 v);
static void LcdStep(u32 cycles);
static void TimerStep(u32 cycles);

static void RequestInterrupt(int bit) {
    G.io[0x0F] |= (u8)(1 << bit);
}

// ---- ROM bank slots ----
// The bank's 16 KB slot in unk_53C8: banks 0 and 1 have slots 0 and 1; with fewer slots than banks (unk_5D7A) the
// others are kept in a least-recently-used list (romBankSlots: (bank << 16) | slot, oldest first). A bank evicted
// from its slot is marked not loaded (unk_54A8). As the MIPS core's func_8150D444.
u8* func_8150D444(GbEmuContext* emu, s32 bank) {
    s32 slot;
    s32 n;
    s32 i;

    if ((u32)bank < 2 || emu->unk_5D7A == 0) {
        return emu->unk_53C8 + bank * 0x4000;
    }
    n = emu->unk_5D7C - 2;
    for (i = 0; i < n; i++) {
        if ((emu->romBankSlots[i] >> 16) == (u32)bank) {
            u32 entry = emu->romBankSlots[i];
            for (; i < n - 1; i++) {
                emu->romBankSlots[i] = emu->romBankSlots[i + 1];
            }
            emu->romBankSlots[n - 1] = entry;
            return emu->unk_53C8 + (entry & 0xFFFF) * 0x4000;
        }
    }
    if (emu->unk_5D7A != emu->unk_5D7C) {
        slot = emu->unk_5D7C++;
        emu->romBankSlots[n] = ((u32)bank << 16) | slot;
    } else {
        u32 first = emu->romBankSlots[0];
        for (i = 0; i < n - 1; i++) {
            emu->romBankSlots[i] = emu->romBankSlots[i + 1];
        }
        emu->unk_54A8[first >> 16] = 0;
        slot = first & 0xFFFF;
        emu->romBankSlots[n - 1] = ((u32)bank << 16) | slot;
    }
    return emu->unk_53C8 + slot * 0x4000;
}

static void SwitchRomBank(u32 bank) {
    bank &= G.romBankMask;
    if (bank == G.romBankNo) {
        return;
    }
    G.romBankNo = bank;
    G.romBank = func_8150D444(gEmu, bank);
    if (gEmu->unk_54A8[bank] == 0) {
        // not loaded: the tower's code loads it (func_81506D9C), the CPU waits
        gEmu->unk_5D54 = bank;
        gEmu->unk_5CFC = (u8*)G.romBank;
        G.stallBank = bank;
    }
}

// ---- memory ----
static u8 ReadIo(u16 a);
static void WriteIo(u16 a, u8 v);

static u8 Read(u16 a) {
    if (a < 0x4000) {
        return G.rom0[a];
    }
    if (a < 0x8000) {
        return G.romBank[a - 0x4000];
    }
    if (a < 0xA000) {
        return G.vram[G.vbk * 0x2000 + (a - 0x8000)];
    }
    if (a < 0xC000) {
        if (G.rtcSelect) {
            return gEmu->unk_5D5F[(G.rtcSelect - 8) % 5]; // the latched clock
        }
        if (G.sramSize == 0) {
            return 0xFF;
        }
        if (G.mbc == 2) {
            return (u8)(G.sram[(a - 0xA000) & 0x1FF] | 0xF0);
        }
        return G.sram[(G.ramBank * 0x2000 + (a - 0xA000)) % G.sramSize];
    }
    if (a < 0xFE00) {
        u16 w = (u16)((a - 0xC000) & 0x1FFF);
        return G.wram[w < 0x1000 ? w : (G.svbk ? G.svbk : 1) * 0x1000 + (w - 0x1000)];
    }
    if (a < 0xFEA0) {
        return G.oam[a - 0xFE00];
    }
    if (a < 0xFF00) {
        return 0xFF;
    }
    if (a < 0xFF80) {
        return ReadIo(a);
    }
    return G.hram[a - 0xFF80];
}

static void WriteMbc(u16 a, u8 v) {
    switch (G.mbc) {
        case 1:
            if (a < 0x2000) {
                G.ramEnable = (v & 0x0F) == 0x0A;
            } else if (a < 0x4000) {
                u32 low = (v & 0x1F) ? (v & 0x1F) : 1;
                SwitchRomBank((G.mbc1Mode ? 0 : (G.romBankNo & 0x60)) | low);
            } else if (a < 0x6000) {
                if (G.mbc1Mode) {
                    G.ramBank = (v & 3) & G.ramBankMask;
                } else {
                    SwitchRomBank((G.romBankNo & 0x1F) | ((u32)(v & 3) << 5));
                }
            } else {
                G.mbc1Mode = v & 1;
            }
            break;
        case 2:
            if (a < 0x2000) {
                // RAM enable: the MIPS core leaves MBC2's RAM read-only (its write handler is the no-op)
            } else if (a < 0x4000) {
                SwitchRomBank((v & 0x0F) ? (v & 0x0F) : 1);
            }
            break;
        case 3:
            if (a < 0x2000) {
                G.ramEnable = (v & 0x0F) == 0x0A;
            } else if (a < 0x4000) {
                SwitchRomBank((v & 0x7F) ? (v & 0x7F) : 1);
            } else if (a < 0x6000) {
                if (v & 0x08) {
                    G.rtcSelect = v & 0x0F;
                } else {
                    G.rtcSelect = 0;
                    G.ramBank = (v & 7) & G.ramBankMask;
                }
            } else {
                // latch: 0 then 1 copies the running clock
                if ((v & 1) && !gEmu->unk_5D55[0]) {
                    for (int i = 0; i < 5; i++) {
                        gEmu->unk_5D5F[i] = gEmu->unk_5D64[1 + i];
                    }
                }
                gEmu->unk_5D55[0] = v & 1;
            }
            break;
        case 5:
            if (a < 0x2000) {
                G.ramEnable = v == 0x0A;
            } else if (a < 0x3000) {
                SwitchRomBank(v);
            } else if (a < 0x4000) {
                // the ROM bank's bit 8: the MIPS core ignores it (at most 256 banks)
            } else if (a < 0x6000) {
                G.ramBank = (v & 0x0F) & G.ramBankMask;
            }
            break;
        default:
            break;
    }
}

static void Write(u16 a, u8 v) {
    if (a < 0x8000) {
        WriteMbc(a, v);
        return;
    }
    if (a < 0xA000) {
        G.vram[G.vbk * 0x2000 + (a - 0x8000)] = v;
    } else if (a < 0xC000) {
        if (G.rtcSelect) {
            if (G.ramEnable) {
                int r = (G.rtcSelect - 8) % 5;
                u8 old = gEmu->unk_5D64[1 + r];
                gEmu->unk_5D64[1 + r] = v;
                if (r == 0) {
                    gEmu->unk_5D64[0] = 0; // seconds written: the sub-second count restarts
                }
                if (old != v) {
                    gEmu->unk_5D64[1] &= 0x3F;
                    gEmu->unk_5D64[2] &= 0x3F;
                    gEmu->unk_5D64[3] &= 0x1F;
                    gEmu->unk_5D64[5] &= 0xC1;
                    gEmu->unk_59B8[0x100] = 0; // the clock page: written back to the cartridge
                }
            }
        } else if (G.ramEnable && G.sramSize != 0 && G.mbc != 2) {
            u32 off = (G.ramBank * 0x2000 + (a - 0xA000)) % G.sramSize;
            G.sram[off] = v;
            gEmu->unk_59B8[off >> 8] = 0; // the page is written back by the tower's code (func_81506D9C)
        }
    } else if (a < 0xFE00) {
        u16 w = (u16)((a - 0xC000) & 0x1FFF);
        G.wram[w < 0x1000 ? w : (G.svbk ? G.svbk : 1) * 0x1000 + (w - 0x1000)] = v;
    } else if (a < 0xFEA0) {
        G.oam[a - 0xFE00] = v;
    } else if (a < 0xFF00) {
    } else if (a < 0xFF80) {
        WriteIo(a, v);
    } else {
        G.hram[a - 0xFF80] = v;
    }
}

static u8 ReadIo(u16 a) {
    u8 r = (u8)(a & 0x7F);
    switch (r) {
        case 0x00: { // P1, as the MIPS core: the selected nibble of context 0x5400 (with the SGB player id), inverted
            u8 sel = G.io[0x00] & 0x30;
            u32 bits = gEmu->gbButtons | ((u32)gEmu->sgbPlayer << 12);
            return (u8)((sel | ((bits >> (sel >> 2)) & 0x0F)) ^ 0xCF);
        }
        case 0x02:
            return G.io[0x02] | 0x7E;
        case 0x04:
            return (u8)(G.divCounter >> 8);
        case 0x07:
            return G.io[0x07] | 0xF8;
        case 0x26:
            return func_8150FD68(0xFF26) | 0x70;
        case 0x0F:
            return G.io[0x0F] | 0xE0;
        case 0x41:
            return G.io[0x41] | 0x80;
        default:
            if (r >= 0x10 && r < 0x40) {
                static const u8 mask[0x30] = {
                    0x80, 0x3F, 0x00, 0xFF, 0xBF, 0xFF, 0x3F, 0x00, 0xFF, 0xBF, 0x7F, 0xFF, 0x9F, 0xFF, 0xBF, 0xFF,
                    0xFF, 0x00, 0x00, 0xBF, 0x00, 0x00, 0x70, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                };
                return G.io[r] | (r < 0x30 ? mask[r - 0x10] : 0);
            }
            if (G.cgb) {
                switch (r) {
                    case 0x4D: return (u8)(0x7E | (G.doubleSpeed ? 0x80 : 0) | (G.io[0x4D] & 1));
                    case 0x4F: return (u8)(0xFE | G.vbk);
                    case 0x55: return G.hdmaLeft ? (u8)(G.hdmaLeft - 1) : 0xFF;
                    case 0x68: return (u8)(G.bcps | 0x40);
                    case 0x69: return G.bgPal[G.bcps & 0x3F];
                    case 0x6A: return (u8)(G.ocps | 0x40);
                    case 0x6B: return G.objPal[G.ocps & 0x3F];
                    case 0x70: return (u8)(0xF8 | G.svbk);
                }
            }
            if (r >= 0x4C) {
                return 0xFF;
            }
            return G.io[r];
    }
}

static void WriteIo(u16 a, u8 v) {
    u8 r = (u8)(a & 0x7F);
    switch (r) {
        case 0x00:
            G.io[0x00] = v & 0x30;
            if (!G.cgb) {
                SgbWriteP1(v & 0x30);
            }
            return;
        case 0x02:
            G.io[0x02] = v;
            G.serialCounter = 0;
            return;
        case 0x04:
            G.divCounter = 0;
            return;
        case 0x0F:
            G.io[0x0F] = v & 0x1F;
            return;
        case 0x41:
            G.io[0x41] = (G.io[0x41] & 0x07) | (v & 0x78);
            return;
        case 0x44:
            return;
        case 0x46: {
            u16 src = (u16)(v << 8);
            for (int i = 0; i < 0xA0; i++) {
                G.oam[i] = Read((u16)(src + i));
            }
            G.io[0x46] = v;
            return;
        }
        case 0x4D:
            if (G.cgb) G.io[0x4D] = (u8)((G.io[0x4D] & 0x80) | 0x7E | (v & 1));
            return;
        case 0x4F: if (G.cgb) G.vbk = v & 1; return;
        case 0x51: G.hdmaSrc = (u16)((G.hdmaSrc & 0x00F0) | (v << 8)); return;
        case 0x52: G.hdmaSrc = (u16)((G.hdmaSrc & 0xFF00) | (v & 0xF0)); return;
        case 0x53: G.hdmaDst = (u16)((G.hdmaDst & 0x00F0) | ((v & 0x1F) << 8)); return;
        case 0x54: G.hdmaDst = (u16)((G.hdmaDst & 0x1F00) | (v & 0xF0)); return;
        case 0x55:
            if (!G.cgb) return;
            if (G.hdmaLeft && !(v & 0x80)) {
                G.hdmaLeft = 0;
                return;
            }
            if (v & 0x80) {
                G.hdmaLeft = (v & 0x7F) + 1;
            } else {
                for (int i = 0; i < ((v & 0x7F) + 1) * 16; i++) {
                    G.vram[G.vbk * 0x2000 + ((G.hdmaDst + i) & 0x1FFF)] = Read((u16)(G.hdmaSrc + i));
                }
                G.hdmaSrc = (u16)(G.hdmaSrc + ((v & 0x7F) + 1) * 16);
                G.hdmaDst = (u16)(G.hdmaDst + ((v & 0x7F) + 1) * 16);
            }
            return;
        case 0x68: G.bcps = v & 0xBF; return;
        case 0x69:
            if (!G.cgb) return;
            // as the MIPS core: with a Pokémon cartridge (unk_5D45) BG palette writes are dropped while MASK_EN is on
            if (gEmu->unk_5D45 != 0 && gEmu->sgbMaskEn != 0) return;
            G.bgPal[G.bcps & 0x3F] = v;
            if (G.bcps & 0x80) G.bcps = (u8)(0x80 | ((G.bcps + 1) & 0x3F));
            return;
        case 0x6A: G.ocps = v & 0xBF; return;
        case 0x6B:
            if (!G.cgb) return;
            G.objPal[G.ocps & 0x3F] = v;
            if (G.ocps & 0x80) G.ocps = (u8)(0x80 | ((G.ocps + 1) & 0x3F));
            return;
        case 0x70: if (G.cgb) G.svbk = v & 7; return;
        case 0x50:
            // the end of the tower's boot program, as the MIPS core (0x8150AE68): a Game Boy Color game goes on in Super
            // Game Boy mode for its border (unk_5491 = 3), and the CPU stays at 0x100, which is what the tower waits for
            // (unk_53F4) before it starts the cartridge. The Game Boy Color program spins at 0x84, not at 0x100.
            if (gEmu->unk_539C == 0) {
                if (gEmu->unk_5491 == 2) {
                    gEmu->unk_5491 = 3;
                }
                G.pc = 0x0100;
                G.bootDone = 1;
            }
            return;
        case 0x40:
            if ((G.io[0x40] & 0x80) && !(v & 0x80)) {
                G.io[0x44] = 0;
                G.dot = 0;
                G.io[0x41] &= ~3;
            }
            G.io[0x40] = v;
            return;
        default:
            G.io[r] = v;
            if (r >= 0x10 && r < 0x40 && gEmu->unk_549B == 0) {
                // as the MIPS core: the time stamp is the run's machine cycles divided by the speed (unk_549C), so the
                // tower's mixer plays a fast-forwarded run in one buffer
                u32 t = (u32)gEmu->unk_53CC + (G.soundCycles >> 2);
                func_8150F93C((u16)(0xFF00 | r), v, (u16)(t / (gEmu->unk_549C ? gEmu->unk_549C : 1)));
            }
            return;
    }
}

// ---- Super Game Boy ----
static u16 Rd16(const u8* p) {
    return (u16)(p[0] | (p[1] << 8));
}

static void SgbSetAttrBlockAll(int pal) {
    for (int y = 0; y < 18; y++) {
        for (int x = 0; x < 20; x++) {
            G.sgbAttr[y][x] = (u8)pal;
        }
    }
}

// The 4 KB a *_TRN command transfers: the tiles the BG map shows (20x13 cells, in order), as the SGB samples the
// picture of the next frame
static void SgbVramTransfer(u8* out, int size) {
    u8 lcdc = G.io[0x40];
    u16 map = (lcdc & 0x08) ? 0x1C00 : 0x1800;
    int n = 0;
    for (int ty = 0; ty < 18 && n < size; ty++) {
        for (int tx = 0; tx < 20 && n < size; tx++) {
            u8 t = G.vram[map + ty * 32 + tx];
            u16 base = (lcdc & 0x10) ? (u16)(t * 16) : (u16)(0x1000 + (s8)t * 16);
            for (int k = 0; k < 16 && n < size; k++) {
                out[n++] = G.vram[(base + k) & 0x1FFF];
            }
        }
    }
}

static void SgbSetPal(int p0, int p1, const u8* d) {
    u16 c0 = Rd16(d + 1);
    for (int p = 0; p < 4; p++) {
        G.sgbPal[p][0] = c0;
    }
    for (int i = 0; i < 3; i++) {
        G.sgbPal[p0][1 + i] = Rd16(d + 3 + i * 2);
        G.sgbPal[p1][1 + i] = Rd16(d + 9 + i * 2);
    }
}

static void SgbAttrBlk(const u8* d) {
    int sets = d[1];
    const u8* s = d + 2;
    for (int i = 0; i < sets && i < 18; i++, s += 6) {
        int ctrl = s[0];
        int pin = s[1] & 3, pline = (s[1] >> 2) & 3, pout = (s[1] >> 4) & 3;
        int x1 = s[2] & 31, y1 = s[3] & 31, x2 = s[4] & 31, y2 = s[5] & 31;
        if ((ctrl & 7) == 1) {
            pline = pin; // only "inside" given: the border gets it too
        }
        if ((ctrl & 7) == 4) {
            pline = pout;
        }
        for (int y = 0; y < 18; y++) {
            for (int x = 0; x < 20; x++) {
                int inside = x > x1 && x < x2 && y > y1 && y < y2;
                int onLine = !inside && x >= x1 && x <= x2 && y >= y1 && y <= y2;
                if (inside && (ctrl & 1)) {
                    G.sgbAttr[y][x] = (u8)pin;
                } else if (onLine && (ctrl & 2 || (ctrl & 7) == 1 || (ctrl & 7) == 4)) {
                    G.sgbAttr[y][x] = (u8)pline;
                } else if (!inside && !onLine && (ctrl & 4)) {
                    G.sgbAttr[y][x] = (u8)pout;
                }
            }
        }
    }
}

static void SgbAttrLin(const u8* d) {
    int n = d[1];
    for (int i = 0; i < n && i < 110; i++) {
        u8 b = d[2 + i];
        int line = b & 31, pal = (b >> 5) & 3;
        if (b & 0x80) { // horizontal
            if (line < 18)
                for (int x = 0; x < 20; x++) G.sgbAttr[line][x] = (u8)pal;
        } else if (line < 20) {
            for (int y = 0; y < 18; y++) G.sgbAttr[y][line] = (u8)pal;
        }
    }
}

static void SgbAttrDiv(const u8* d) {
    int pr = d[1] & 3, pb = (d[1] >> 2) & 3, pl = (d[1] >> 4) & 3;
    int horiz = d[1] & 0x40;
    int pos = d[2] & 31;
    for (int y = 0; y < 18; y++) {
        for (int x = 0; x < 20; x++) {
            int c = horiz ? y : x;
            G.sgbAttr[y][x] = (u8)(c < pos ? pl : c == pos ? pb : pr);
        }
    }
}

static void SgbAttrChr(const u8* d) {
    int x = d[1] % 20, y = d[2] % 18;
    int n = d[3] | (d[4] << 8);
    int vertical = d[5] & 1;
    for (int i = 0; i < n && i < 360; i++) {
        u8 b = d[6 + i / 4];
        G.sgbAttr[y][x] = (u8)((b >> (6 - 2 * (i % 4))) & 3);
        if (vertical) {
            if (++y >= 18) { y = 0; if (++x >= 20) x = 0; }
        } else if (++x >= 20) {
            x = 0;
            if (++y >= 18) y = 0;
        }
    }
}

static void SgbAttrSet(int file) {
    if (file >= 45) {
        return;
    }
    const u8* f = G.sgbAttrFiles[file];
    for (int i = 0; i < 360; i++) {
        G.sgbAttr[i / 20][i % 20] = (u8)((f[i / 4] >> (6 - 2 * (i % 4))) & 3);
    }
}

// The *_TRN commands take their data from the picture the SGB samples after the packet: run them at the end of the
// next frame (games with a Game Boy Color path, like Yellow, fill VRAM only after sending the packet).

// The *_TRN commands take their data from the picture the SGB samples after the packet: done at the end of the next
// frame (as Stadion; games fill VRAM around the packet). The MIPS core copies into the context: border tiles at
// 0xDF90, border map and palettes at 0xFF90 / 0x10790, system palettes at 0x10F90, attribute files at 0x11F90.
static void SgbTransfer(int cmd, u8 arg) {
    static u8 trn[4096];
    GbEmuContext* emu = gEmu;
    switch (cmd) {
        case 0x0B: // PAL_TRN
            SgbVramTransfer(trn, 4096);
            memcpy(emu->sgbSystemPalettes, trn, sizeof(emu->sgbSystemPalettes));
            for (int i = 0; i < 512; i++)
                for (int c = 0; c < 4; c++) G.sgbSysPal[i][c] = Rd16(trn + i * 8 + c * 2);
            break;
        case 0x13: // CHR_TRN
            SgbVramTransfer(trn, 4096);
            memcpy(emu->sgbBorderChr + (arg & 1) * 0x1000, trn, 0x1000);
            break;
        case 0x14: // PCT_TRN: the map (32x28 entries), then 4 palettes of 16 colours
            SgbVramTransfer(trn, 4096);
            memcpy(emu->sgbBorderMap, trn, sizeof(emu->sgbBorderMap));
            memcpy(emu->sgbBorderPalettes, trn + 0x800, sizeof(emu->sgbBorderPalettes));
            break;
        case 0x15: // ATTR_TRN
            SgbVramTransfer(trn, 45 * 90);
            memcpy(emu->sgbAttrFiles, trn, 45 * 90);
            memcpy(G.sgbAttrFiles, trn, sizeof(G.sgbAttrFiles));
            break;
    }
}

// A mask cancel (MASK_EN 0, or PAL_SET / ATTR_SET with bit 6): the mask goes off 4 frames later (unk_5D53). A Game
// Boy Color game that booted in Super Game Boy mode for its border (unk_5491 == 3) is then restarted in colour by the
// tower (unk_5491 = 7).
static void SgbCancelMask(void) {
    G.sgbMask = 0;
    gEmu->sgbMaskEn = 0;
    gEmu->unk_5D53 = 4;
    if (gEmu->unk_5491 == 3) {
        gEmu->unk_5491 = 7;
    }
}

static void SgbCommand(void) {
    const u8* d = G.pkt;
    int cmd = d[0] >> 3;
    switch (cmd) {
        case 0x00: SgbSetPal(0, 1, d); break;
        case 0x01: SgbSetPal(2, 3, d); break;
        case 0x02: SgbSetPal(0, 3, d); break;
        case 0x03: SgbSetPal(1, 2, d); break;
        case 0x04: SgbAttrBlk(d); break;
        case 0x05: SgbAttrLin(d); break;
        case 0x06: SgbAttrDiv(d); break;
        case 0x07: SgbAttrChr(d); break;
        case 0x0A: { // PAL_SET
            for (int p = 0; p < 4; p++) {
                int idx = (d[1 + p * 2] | (d[2 + p * 2] << 8)) & 511;
                memcpy(G.sgbPal[p], G.sgbSysPal[idx], sizeof(G.sgbPal[p]));
            }
            for (int p = 1; p < 4; p++) {
                G.sgbPal[p][0] = G.sgbPal[0][0];
            }
            if (d[9] & 0x80) {
                SgbAttrSet(d[9] & 0x3F);
            }
            if (d[9] & 0x40) {
                SgbCancelMask();
            }
            break;
        }
        case 0x0B: case 0x13: case 0x14: case 0x15:
            if (cmd == 0x13 || cmd == 0x14) {
                gEmu->unk_540F = 0xFF;
            }
            if (G.trnFrames) {
                SgbTransfer(G.trnCmd, G.trnArg); // the one before is due first
            }
            G.trnCmd = cmd;
            G.trnArg = d[1];
            G.trnFrames = 2;
            break;
        case 0x11: // MLT_REQ
            if (d[1] == 0) {
                gEmu->unk_5D72 = 1;
            }
            gEmu->sgbPlayerMask = d[1] & 3;
            G.sgbPlayers = (d[1] & 3) == 3 ? 4 : (d[1] & 3) + 1;
            if (G.sgbPlayers == 3) G.sgbPlayers = 2;
            G.sgbPlayer = 0;
            gEmu->sgbPlayer = 0;
            break;
        case 0x16: // ATTR_SET
            SgbAttrSet(d[1] & 0x3F);
            if (d[1] & 0x40) {
                SgbCancelMask();
            }
            break;
        case 0x17: // MASK_EN
            G.sgbMask = d[1] & 3;
            gEmu->sgbMaskEn = d[1] & 3;
            gEmu->unk_5D53 = 0;
            if (G.sgbMask == 0) {
                SgbCancelMask();
            }
            break;
        default:
            break; // sound, data transfer, jump, icon, ...: not needed
    }
}

static void SgbWriteP1(u8 v) {
    u8 old = G.lastP1;
    G.lastP1 = v;
    // multiplayer: the controller id advances when P15 goes from low to high
    if (G.sgbPlayers > 1 && !(old & 0x20) && (v & 0x20) && G.pktState == 0) {
        G.sgbPlayer = (G.sgbPlayer + 1) % G.sgbPlayers;
        gEmu->sgbPlayer = (u8)G.sgbPlayer;
    }
    if (v == 0x00) { // reset pulse: a packet starts
        G.pktState = 1;
        G.pktBits = 0;
        if (G.pktCount == 0) {
            memset(G.pkt, 0, sizeof(G.pkt));
        }
        return;
    }
    if (G.pktState == 0 || v == 0x30 || old != 0x30) {
        return;
    }
    int bit = (v == 0x10) ? 1 : 0; // P15 low: 1, P14 low: 0
    if (G.pktBits < 128) {
        int byte = G.pktCount * 16 + G.pktBits / 8;
        if (byte < (int)sizeof(G.pkt) && bit) {
            G.pkt[byte] |= (u8)(1 << (G.pktBits & 7));
        }
        G.pktBits++;
        return;
    }
    // stop bit: the packet is complete
    G.pktState = 0;
    if (G.pktCount == 0) {
        G.pktTotal = G.pkt[0] & 7;
        if (G.pktTotal == 0) G.pktTotal = 1;
    }
    if (++G.pktCount >= G.pktTotal) {
        SgbCommand();
        G.pktCount = 0;
    }
}

// ---- LCD ----
static void RenderLine(int ly) {
    u8 lcdc = G.io[0x40];
    u8* out = G.shades[ly];
    u8 bgp = G.io[0x47];
    if (!(lcdc & 0x01)) {
        memset(out, bgp & 3, 160);
        memset(G.bgIndex, 0, 160);
    } else {
        u8 scy = G.io[0x42], scx = G.io[0x43];
        u16 map = (lcdc & 0x08) ? 0x1C00 : 0x1800;
        int y = (ly + scy) & 255;
        for (int x = 0; x < 160; x++) {
            int bx = (x + scx) & 255;
            u8 t = G.vram[map + (y / 8) * 32 + bx / 8];
            u16 base = (lcdc & 0x10) ? (u16)(t * 16) : (u16)(0x1000 + (s8)t * 16);
            u8 lo = G.vram[base + (y & 7) * 2], hi = G.vram[base + (y & 7) * 2 + 1];
            int bit = 7 - (bx & 7);
            int ci = ((lo >> bit) & 1) | (((hi >> bit) & 1) << 1);
            G.bgIndex[x] = (u8)ci;
            out[x] = (bgp >> (ci * 2)) & 3;
        }
        // window
        u8 wy = G.io[0x4A], wx = G.io[0x4B];
        if ((lcdc & 0x20) && ly >= wy && wx <= 166) {
            u16 wmap = (lcdc & 0x40) ? 0x1C00 : 0x1800;
            int wl = G.windowLine;
            int drawn = 0;
            for (int x = 0; x < 160; x++) {
                int wxp = x - (wx - 7);
                if (wxp < 0) continue;
                drawn = 1;
                u8 t = G.vram[wmap + (wl / 8) * 32 + wxp / 8];
                u16 base = (lcdc & 0x10) ? (u16)(t * 16) : (u16)(0x1000 + (s8)t * 16);
                u8 lo = G.vram[base + (wl & 7) * 2], hi = G.vram[base + (wl & 7) * 2 + 1];
                int bit = 7 - (wxp & 7);
                int ci = ((lo >> bit) & 1) | (((hi >> bit) & 1) << 1);
                G.bgIndex[x] = (u8)ci;
                out[x] = (bgp >> (ci * 2)) & 3;
            }
            if (drawn) G.windowLine++;
        }
    }
    // sprites
    if (lcdc & 0x02) {
        int h = (lcdc & 0x04) ? 16 : 8;
        int idx[10], n = 0;
        for (int i = 0; i < 40 && n < 10; i++) {
            int sy = G.oam[i * 4] - 16;
            if (ly >= sy && ly < sy + h) idx[n++] = i;
        }
        // DMG priority: smaller X first, then OAM order: draw in reverse priority
        for (int a = 0; a < n; a++)
            for (int b = a + 1; b < n; b++)
                if (G.oam[idx[b] * 4 + 1] < G.oam[idx[a] * 4 + 1] ||
                    (G.oam[idx[b] * 4 + 1] == G.oam[idx[a] * 4 + 1] && idx[b] < idx[a])) {
                    int t = idx[a]; idx[a] = idx[b]; idx[b] = t;
                }
        for (int k = n - 1; k >= 0; k--) {
            const u8* s = &G.oam[idx[k] * 4];
            int sy = s[0] - 16, sx = s[1] - 8;
            u8 tile = s[2], attr = s[3];
            int row = ly - sy;
            if (attr & 0x40) row = h - 1 - row;
            if (h == 16) tile &= 0xFE;
            u16 base = (u16)(tile * 16 + row * 2);
            u8 lo = G.vram[base & 0x1FFF], hi = G.vram[(base + 1) & 0x1FFF];
            u8 pal = (attr & 0x10) ? G.io[0x49] : G.io[0x48];
            for (int px = 0; px < 8; px++) {
                int x = sx + px;
                if (x < 0 || x >= 160) continue;
                int bit = (attr & 0x20) ? px : 7 - px;
                int ci = ((lo >> bit) & 1) | (((hi >> bit) & 1) << 1);
                if (ci == 0) continue;
                if ((attr & 0x80) && G.bgIndex[x] != 0) continue;
                out[x] = (pal >> (ci * 2)) & 3;
            }
        }
    }
}

// Game Boy Color line: tile attributes from VRAM bank 1 (palette, bank, flips, BG priority), colour palettes, sprites
// by OAM order. LCDC bit 0 only takes the BG/window's priority away.
static u16 PalColor(const u8* pal, int p, int ci) {
    return (u16)((pal[p * 8 + ci * 2] | (pal[p * 8 + ci * 2 + 1] << 8)) & 0x7FFF);
}

static void BgPixelCgb(u16 map, int tx, int ty, int px, int py, int x, u16* out) {
    u16 m = (u16)(map + ty * 32 + tx);
    u8 t = G.vram[m], attr = G.vram[0x2000 + m];
    u8 lcdc = G.io[0x40];
    u16 base = (lcdc & 0x10) ? (u16)(t * 16) : (u16)(0x1000 + (s8)t * 16);
    if (attr & 0x08) base = (u16)(base + 0x2000);
    if (attr & 0x40) py = 7 - py;
    u8 lo = G.vram[base + py * 2], hi = G.vram[base + py * 2 + 1];
    int bit = (attr & 0x20) ? px : 7 - px;
    int ci = ((lo >> bit) & 1) | (((hi >> bit) & 1) << 1);
    G.bgIndex[x] = (u8)ci;
    G.bgAttr[x] = attr;
    out[x] = PalColor(G.bgPal, attr & 7, ci);
}

static void RenderLineCgb(int ly) {
    u8 lcdc = G.io[0x40];
    u16* out = G.color[ly];
    u8 scy = G.io[0x42], scx = G.io[0x43];
    u16 map = (lcdc & 0x08) ? 0x1C00 : 0x1800;
    int y = (ly + scy) & 255;
    for (int x = 0; x < 160; x++) {
        int bx = (x + scx) & 255;
        BgPixelCgb(map, bx / 8, y / 8, bx & 7, y & 7, x, out);
    }
    u8 wy = G.io[0x4A], wx = G.io[0x4B];
    if ((lcdc & 0x20) && ly >= wy && wx <= 166) {
        u16 wmap = (lcdc & 0x40) ? 0x1C00 : 0x1800;
        int wl = G.windowLine, drawn = 0;
        for (int x = 0; x < 160; x++) {
            int wxp = x - (wx - 7);
            if (wxp < 0) continue;
            drawn = 1;
            BgPixelCgb(wmap, wxp / 8, wl / 8, wxp & 7, wl & 7, x, out);
        }
        if (drawn) G.windowLine++;
    }
    if (lcdc & 0x02) {
        int h = (lcdc & 0x04) ? 16 : 8;
        int idx[10], n = 0;
        for (int i = 0; i < 40 && n < 10; i++) {
            int sy = G.oam[i * 4] - 16;
            if (ly >= sy && ly < sy + h) idx[n++] = i;
        }
        u8 done[160] = { 0 };
        for (int k = 0; k < n; k++) { // lower OAM index first; the first opaque sprite pixel wins
            const u8* sp = &G.oam[idx[k] * 4];
            int sy = sp[0] - 16, sx = sp[1] - 8;
            u8 tile = sp[2], attr = sp[3];
            int row = ly - sy;
            if (attr & 0x40) row = h - 1 - row;
            if (h == 16) tile &= 0xFE;
            u16 base = (u16)(((attr & 0x08) ? 0x2000 : 0) + tile * 16 + row * 2);
            u8 lo = G.vram[base], hi = G.vram[base + 1];
            for (int px = 0; px < 8; px++) {
                int x = sx + px;
                if (x < 0 || x >= 160 || done[x]) continue;
                int bit = (attr & 0x20) ? px : 7 - px;
                int ci = ((lo >> bit) & 1) | (((hi >> bit) & 1) << 1);
                if (ci == 0) continue;
                done[x] = 1;
                if ((lcdc & 0x01) && G.bgIndex[x] != 0 && ((G.bgAttr[x] & 0x80) || (attr & 0x80))) continue;
                out[x] = PalColor(G.objPal, attr & 7, ci);
            }
        }
    }
}

static void HBlankDma(void) {
    if (!G.hdmaLeft) return;
    for (int i = 0; i < 16; i++) {
        G.vram[G.vbk * 0x2000 + ((G.hdmaDst + i) & 0x1FFF)] = Read((u16)(G.hdmaSrc + i));
    }
    G.hdmaSrc = (u16)(G.hdmaSrc + 16);
    G.hdmaDst = (u16)(G.hdmaDst + 16);
    G.hdmaLeft--;
}

static void SetMode(int mode) {
    u8 stat = G.io[0x41];
    G.io[0x41] = (u8)((stat & ~3) | mode);
    if ((mode == 0 && (stat & 0x08)) || (mode == 1 && (stat & 0x10)) || (mode == 2 && (stat & 0x20))) {
        RequestInterrupt(1);
    }
}

static void CheckLyc(void) {
    if (G.io[0x44] == G.io[0x45]) {
        if (!(G.io[0x41] & 0x04)) {
            G.io[0x41] |= 0x04;
            if (G.io[0x41] & 0x40) RequestInterrupt(1);
        }
    } else {
        G.io[0x41] &= ~0x04;
    }
}

static void LcdStep(u32 cycles) {
    if (!(G.io[0x40] & 0x80)) {
        // LCD off: lines (the call's budget) and frames still pass
        G.dot += cycles;
        while (G.dot >= 456) {
            G.dot -= 456;
            G.lines++;
            if (++G.offLines >= 154) {
                G.offLines = 0;
                G.vblank = 1;
            }
        }
        return;
    }
    while (cycles > 0) {
        u32 step = cycles > 4 ? 4 : cycles;
        cycles -= step;
        u32 lineDot = G.dot % 456;
        int ly = G.io[0x44];
        u32 before = lineDot;
        G.dot += step;
        lineDot = G.dot % 456;
        if (ly < 144) {
            if (before < 80 && lineDot >= 80) {
                SetMode(3);
                if (G.cgb) RenderLineCgb(ly);
                else RenderLine(ly);
            } else if (before < 252 && lineDot >= 252) {
                SetMode(0);
                if (G.cgb) HBlankDma();
            }
        }
        if (G.dot >= 456) {
            G.dot -= 456;
            G.lines++;
            ly++;
            if (ly == 144) {
                SetMode(1);
                RequestInterrupt(0);
                G.vblank = 1;
            } else if (ly > 153) {
                ly = 0;
                G.windowLine = 0;
            }
            G.io[0x44] = (u8)ly;
            if (ly < 144) SetMode(2);
            CheckLyc();
        }
    }
}

static void TimerStep(u32 cycles) {
    u32 oldDiv = G.divCounter;
    G.divCounter = (G.divCounter + cycles) & 0xFFFF;
    (void)oldDiv;
    if (G.io[0x07] & 4) {
        static const u32 period[4] = { 1024, 16, 64, 256 };
        G.timaCounter += cycles;
        u32 p = period[G.io[0x07] & 3];
        while (G.timaCounter >= p) {
            G.timaCounter -= p;
            if (++G.io[0x05] == 0) {
                G.io[0x05] = G.io[0x06];
                RequestInterrupt(2);
            }
        }
    }
    // serial with the internal clock and no partner: 8 bits shift in 0xFF
    if ((G.io[0x02] & 0x81) == 0x81) {
        G.serialCounter += cycles;
        if (G.serialCounter >= 4096) {
            G.io[0x01] = 0xFF;
            G.io[0x02] &= 0x7F;
            RequestInterrupt(3);
        }
    }
}

// ---- CPU ----
#define BC ((u16)((G.b << 8) | G.c))
#define DE ((u16)((G.d << 8) | G.e))
#define HL ((u16)((G.h << 8) | G.l))
#define SET_BC(v) (G.b = (u8)((v) >> 8), G.c = (u8)(v))
#define SET_DE(v) (G.d = (u8)((v) >> 8), G.e = (u8)(v))
#define SET_HL(v) (G.h = (u8)((v) >> 8), G.l = (u8)(v))

static u8 Fetch(void) {
    return Read(G.pc++);
}
static u16 Fetch16(void) {
    u16 lo = Fetch();
    return (u16)(lo | (Fetch() << 8));
}
static void Push(u16 v) {
    Write(--G.sp, (u8)(v >> 8));
    Write(--G.sp, (u8)v);
}
static u16 Pop(void) {
    u16 lo = Read(G.sp++);
    return (u16)(lo | (Read(G.sp++) << 8));
}

static u8* Reg8(int i) {
    switch (i) {
        case 0: return &G.b;
        case 1: return &G.c;
        case 2: return &G.d;
        case 3: return &G.e;
        case 4: return &G.h;
        case 5: return &G.l;
        default: return &G.a;
    }
}
static u8 GetR(int i) {
    return i == 6 ? Read(HL) : *Reg8(i);
}
static void SetR(int i, u8 v) {
    if (i == 6) Write(HL, v);
    else *Reg8(i) = v;
}

static void Alu(int op, u8 v) {
    u8 a = G.a;
    int carry = (G.f & FC) ? 1 : 0;
    int r;
    switch (op) {
        case 0: // ADD
            r = a + v;
            G.f = (u8)(((r & 0xFF) ? 0 : FZ) | (((a & 15) + (v & 15)) > 15 ? FH : 0) | (r > 255 ? FC : 0));
            G.a = (u8)r;
            break;
        case 1: // ADC
            r = a + v + carry;
            G.f = (u8)(((r & 0xFF) ? 0 : FZ) | (((a & 15) + (v & 15) + carry) > 15 ? FH : 0) | (r > 255 ? FC : 0));
            G.a = (u8)r;
            break;
        case 2: // SUB
            r = a - v;
            G.f = (u8)(((r & 0xFF) ? 0 : FZ) | FN | ((a & 15) < (v & 15) ? FH : 0) | (r < 0 ? FC : 0));
            G.a = (u8)r;
            break;
        case 3: // SBC
            r = a - v - carry;
            G.f = (u8)(((r & 0xFF) ? 0 : FZ) | FN | (((a & 15) - (v & 15) - carry) < 0 ? FH : 0) | (r < 0 ? FC : 0));
            G.a = (u8)r;
            break;
        case 4: G.a &= v; G.f = (u8)((G.a ? 0 : FZ) | FH); break;
        case 5: G.a ^= v; G.f = (u8)(G.a ? 0 : FZ); break;
        case 6: G.a |= v; G.f = (u8)(G.a ? 0 : FZ); break;
        default: // CP
            r = a - v;
            G.f = (u8)(((r & 0xFF) ? 0 : FZ) | FN | ((a & 15) < (v & 15) ? FH : 0) | (r < 0 ? FC : 0));
            break;
    }
}

static int Cond(int cc) {
    switch (cc) {
        case 0: return !(G.f & FZ);
        case 1: return (G.f & FZ) != 0;
        case 2: return !(G.f & FC);
        default: return (G.f & FC) != 0;
    }
}

static u32 ExecCB(void) {
    u8 op = Fetch();
    int r = op & 7, b = (op >> 3) & 7;
    u8 v = GetR(r);
    u32 cyc = r == 6 ? 16 : 8;
    switch (op >> 6) {
        case 0: {
            u8 res = v;
            int c = 0;
            switch (b) {
                case 0: c = v >> 7; res = (u8)((v << 1) | c); break;               // RLC
                case 1: c = v & 1; res = (u8)((v >> 1) | (c << 7)); break;         // RRC
                case 2: c = v >> 7; res = (u8)((v << 1) | ((G.f & FC) ? 1 : 0)); break; // RL
                case 3: c = v & 1; res = (u8)((v >> 1) | ((G.f & FC) ? 0x80 : 0)); break; // RR
                case 4: c = v >> 7; res = (u8)(v << 1); break;                     // SLA
                case 5: c = v & 1; res = (u8)((v >> 1) | (v & 0x80)); break;       // SRA
                case 6: c = 0; res = (u8)((v >> 4) | (v << 4)); break;             // SWAP
                default: c = v & 1; res = (u8)(v >> 1); break;                     // SRL
            }
            G.f = (u8)((res ? 0 : FZ) | (c ? FC : 0));
            SetR(r, res);
            break;
        }
        case 1: // BIT
            G.f = (u8)((G.f & FC) | FH | ((v >> b) & 1 ? 0 : FZ));
            cyc = r == 6 ? 12 : 8;
            break;
        case 2: SetR(r, (u8)(v & ~(1 << b))); break; // RES
        default: SetR(r, (u8)(v | (1 << b))); break; // SET
    }
    return cyc;
}

static u32 Step(void) {
    // interrupts
    u8 pending = G.hram[0x7F] /* IE */ & G.io[0x0F] & 0x1F;
    if (pending) {
        G.halted = 0;
        if (G.ime) {
            for (int i = 0; i < 5; i++) {
                if (pending & (1 << i)) {
                    G.ime = 0;
                    G.io[0x0F] &= (u8)~(1 << i);
                    Push(G.pc);
                    G.pc = (u16)(0x40 + i * 8);
                    return 20;
                }
            }
        }
    }
    if (G.halted) {
        return 4;
    }
    if (G.imeDelay) {
        G.imeDelay = 0;
        G.ime = 1;
    }
    u8 op = Fetch();
    switch (op) {
        case 0x00: return 4;
        case 0x01: { u16 v = Fetch16(); SET_BC(v); return 12; }
        case 0x02: Write(BC, G.a); return 8;
        case 0x03: SET_BC(BC + 1); return 8;
        case 0x07: { int c = G.a >> 7; G.a = (u8)((G.a << 1) | c); G.f = c ? FC : 0; return 4; }
        case 0x08: { u16 a = Fetch16(); Write(a, (u8)G.sp); Write((u16)(a + 1), (u8)(G.sp >> 8)); return 20; }
        case 0x09: case 0x19: case 0x29: case 0x39: {
            u16 v = op == 0x09 ? BC : op == 0x19 ? DE : op == 0x29 ? HL : G.sp;
            u32 r = (u32)HL + v;
            G.f = (u8)((G.f & FZ) | (((HL & 0xFFF) + (v & 0xFFF)) > 0xFFF ? FH : 0) | (r > 0xFFFF ? FC : 0));
            SET_HL(r);
            return 8;
        }
        case 0x0A: G.a = Read(BC); return 8;
        case 0x0B: SET_BC(BC - 1); return 8;
        case 0x0F: { int c = G.a & 1; G.a = (u8)((G.a >> 1) | (c << 7)); G.f = c ? FC : 0; return 4; }
        case 0x10: // STOP: on the Game Boy Color with KEY1 armed, the speed switch
            Fetch();
            if (G.cgb && (G.io[0x4D] & 1)) {
                G.doubleSpeed ^= 1;
                G.io[0x4D] = (u8)(0x7E | (G.doubleSpeed << 7)); // KEY1 bit 7: the tower's sound reads the speed

            }
            return 4;
        case 0x11: { u16 v = Fetch16(); SET_DE(v); return 12; }
        case 0x12: Write(DE, G.a); return 8;
        case 0x13: SET_DE(DE + 1); return 8;
        case 0x17: { int c = G.a >> 7; G.a = (u8)((G.a << 1) | ((G.f & FC) ? 1 : 0)); G.f = c ? FC : 0; return 4; }
        case 0x18: { s8 e = (s8)Fetch(); G.pc = (u16)(G.pc + e); return 12; }
        case 0x1A: G.a = Read(DE); return 8;
        case 0x1B: SET_DE(DE - 1); return 8;
        case 0x1F: { int c = G.a & 1; G.a = (u8)((G.a >> 1) | ((G.f & FC) ? 0x80 : 0)); G.f = c ? FC : 0; return 4; }
        case 0x20: case 0x28: case 0x30: case 0x38: {
            s8 e = (s8)Fetch();
            if (Cond((op >> 3) & 3)) { G.pc = (u16)(G.pc + e); return 12; }
            return 8;
        }
        case 0x21: { u16 v = Fetch16(); SET_HL(v); return 12; }
        case 0x22: Write(HL, G.a); SET_HL(HL + 1); return 8;
        case 0x23: SET_HL(HL + 1); return 8;
        case 0x27: { // DAA
            int a = G.a;
            if (!(G.f & FN)) {
                if ((G.f & FC) || a > 0x99) { a += 0x60; G.f |= FC; }
                if ((G.f & FH) || (a & 0x0F) > 0x09) a += 0x06;
            } else {
                if (G.f & FC) a -= 0x60;
                if (G.f & FH) a -= 0x06;
            }
            G.a = (u8)a;
            G.f = (u8)((G.f & (FN | FC)) | (G.a ? 0 : FZ));
            return 4;
        }
        case 0x2A: G.a = Read(HL); SET_HL(HL + 1); return 8;
        case 0x2B: SET_HL(HL - 1); return 8;
        case 0x2F: G.a = (u8)~G.a; G.f |= FN | FH; return 4;
        case 0x31: G.sp = Fetch16(); return 12;
        case 0x32: Write(HL, G.a); SET_HL(HL - 1); return 8;
        case 0x33: G.sp++; return 8;
        case 0x37: G.f = (u8)((G.f & FZ) | FC); return 4;
        case 0x3A: G.a = Read(HL); SET_HL(HL - 1); return 8;
        case 0x3B: G.sp--; return 8;
        case 0x3F: G.f = (u8)((G.f & FZ) | ((G.f & FC) ? 0 : FC)); return 4;
        case 0x76: G.halted = 1; return 4;
        case 0xC0: case 0xC8: case 0xD0: case 0xD8:
            if (Cond((op >> 3) & 3)) { G.pc = Pop(); return 20; }
            return 8;
        case 0xC1: { u16 v = Pop(); SET_BC(v); return 12; }
        case 0xD1: { u16 v = Pop(); SET_DE(v); return 12; }
        case 0xE1: { u16 v = Pop(); SET_HL(v); return 12; }
        case 0xF1: { u16 v = Pop(); G.a = (u8)(v >> 8); G.f = (u8)(v & 0xF0); return 12; }
        case 0xC2: case 0xCA: case 0xD2: case 0xDA: {
            u16 a = Fetch16();
            if (Cond((op >> 3) & 3)) { G.pc = a; return 16; }
            return 12;
        }
        case 0xC3: G.pc = Fetch16(); return 16;
        case 0xC4: case 0xCC: case 0xD4: case 0xDC: {
            u16 a = Fetch16();
            if (Cond((op >> 3) & 3)) { Push(G.pc); G.pc = a; return 24; }
            return 12;
        }
        case 0xC5: Push(BC); return 16;
        case 0xD5: Push(DE); return 16;
        case 0xE5: Push(HL); return 16;
        case 0xF5: Push((u16)((G.a << 8) | G.f)); return 16;
        case 0xC6: case 0xCE: case 0xD6: case 0xDE: case 0xE6: case 0xEE: case 0xF6: case 0xFE:
            Alu((op >> 3) & 7, Fetch());
            return 8;
        case 0xC7: case 0xCF: case 0xD7: case 0xDF: case 0xE7: case 0xEF: case 0xF7: case 0xFF:
            Push(G.pc);
            G.pc = (u16)(op & 0x38);
            return 16;
        case 0xC9: G.pc = Pop(); return 16;
        case 0xCB: return ExecCB();
        case 0xCD: { u16 a = Fetch16(); Push(G.pc); G.pc = a; return 24; }
        case 0xD9: G.pc = Pop(); G.ime = 1; return 16;
        case 0xE0: Write((u16)(0xFF00 + Fetch()), G.a); return 12;
        case 0xE2: Write((u16)(0xFF00 + G.c), G.a); return 8;
        case 0xE8: {
            s8 e = (s8)Fetch();
            G.f = (u8)((((G.sp & 15) + (e & 15)) > 15 ? FH : 0) | (((G.sp & 255) + (u8)e) > 255 ? FC : 0));
            G.sp = (u16)(G.sp + e);
            return 16;
        }
        case 0xE9: G.pc = HL; return 4;
        case 0xEA: Write(Fetch16(), G.a); return 16;
        case 0xF0: G.a = Read((u16)(0xFF00 + Fetch())); return 12;
        case 0xF2: G.a = Read((u16)(0xFF00 + G.c)); return 8;
        case 0xF3: G.ime = 0; G.imeDelay = 0; return 4;
        case 0xF8: {
            s8 e = (s8)Fetch();
            G.f = (u8)((((G.sp & 15) + (e & 15)) > 15 ? FH : 0) | (((G.sp & 255) + (u8)e) > 255 ? FC : 0));
            SET_HL(G.sp + e);
            return 12;
        }
        case 0xF9: G.sp = HL; return 8;
        case 0xFA: G.a = Read(Fetch16()); return 16;
        case 0xFB: G.imeDelay = 1; return 4;
        default:
            break;
    }
    if (op >= 0x40 && op < 0x80) { // LD r,r'
        SetR((op >> 3) & 7, GetR(op & 7));
        return ((op & 7) == 6 || ((op >> 3) & 7) == 6) ? 8 : 4;
    }
    if (op >= 0x80 && op < 0xC0) {
        Alu((op >> 3) & 7, GetR(op & 7));
        return (op & 7) == 6 ? 8 : 4;
    }
    switch (op & 0xC7) {
        case 0x04: { // INC r
            int r = (op >> 3) & 7;
            u8 v = GetR(r);
            u8 res = (u8)(v + 1);
            SetR(r, res);
            G.f = (u8)((G.f & FC) | (res ? 0 : FZ) | ((v & 15) == 15 ? FH : 0));
            return r == 6 ? 12 : 4;
        }
        case 0x05: { // DEC r
            int r = (op >> 3) & 7;
            u8 v = GetR(r);
            u8 res = (u8)(v - 1);
            SetR(r, res);
            G.f = (u8)((G.f & FC) | FN | (res ? 0 : FZ) | ((v & 15) == 0 ? FH : 0));
            return r == 6 ? 12 : 4;
        }
        case 0x06: { // LD r,n
            int r = (op >> 3) & 7;
            SetR(r, Fetch());
            return r == 6 ? 12 : 8;
        }
    }
    // undefined opcodes (0xD3, 0xDB, ...): the CPU locks up; treat as NOP
    return 4;
}


// ---- entry points used by the GB Tower code ----

static u16 Be16(const u8* p) {
    return (u16)((p[0] << 8) | p[1]);
}

static void Reset(GbEmuContext* emu) {
    if (G.initialised && gEmu == emu && G.trnFrames) {
        SgbTransfer(G.trnCmd, G.trnArg); // a border transfer still due: before the tower clears VRAM (unk_5491 == 7)
    }
    memset(&G, 0, sizeof(G));
    gEmu = emu;
    G.stallBank = -1;
    G.oam = emu->unk_0000;
    G.io = emu->unk_0000 + 0x100;
    G.hram = emu->unk_0000 + 0x180;
    G.vram = emu->unk_0790;
    G.wram = emu->wram;
    G.sram = emu->cartRam;
    G.sramSize = (u32)emu->unk_53A4 > sizeof(emu->cartRam) ? (u32)sizeof(emu->cartRam) : (u32)emu->unk_53A4;
    G.cgb = !(emu->unk_5491 & 1);

    // the MBC, from the tower's cartridge feature bits (D_8151052C by header byte 0x147)
    G.mbc = (emu->unk_539C & 0x10) ? 1 : (emu->unk_539C & 0x20) ? 2 : (emu->unk_539C & 0x40) ? 3
          : (emu->unk_539C & 0x100) ? 5 : 0;
    G.romBankMask = (emu->unk_53A0 >> 14) ? (emu->unk_53A0 >> 14) - 1 : 0;
    G.ramBankMask = (emu->unk_53A4 >> 13) ? (emu->unk_53A4 >> 13) - 1 : 0;
    emu->unk_549D[0] = 1;
    emu->unk_549D[1] = 0;
    emu->unk_549D[3] = (u8)G.romBankMask;
    emu->unk_549D[4] = (u8)G.ramBankMask;
    emu->unk_549D[6] = 0x80;
    G.romBankNo = 1;
    G.romBank = emu->unk_53C8 + 0x4000;
    if (emu->unk_539C == 0) {
        // no cartridge yet: the tower's boot program (the logo while the cartridge loads), from address 0
        G.rom0 = (emu->unk_5491 & 1) ? D_81511D00 : D_81511E50;
        G.pc = 0x0000;
    } else {
        G.rom0 = emu->unk_53C8;
        G.pc = 0x0100;
    }

    // the registers after the boot ROM, as the MIPS core sets them
    if (G.cgb) {
        G.a = 0x11; G.f = 0x80; G.b = 0x00; G.c = 0x00; G.d = 0xFF; G.e = 0x56; G.h = 0x00; G.l = 0x00;
    } else {
        G.a = 0xFF; G.f = 0x00; G.b = 0x00; G.c = 0x13; G.d = 0x00; G.e = 0xC1; G.h = 0x84; G.l = 0x03;
    }
    G.sp = 0xFFFE;
    emu->unk_53F4 = G.pc;

    G.io[0x00] = 0x30;
    G.io[0x01] = 0xFF;
    G.io[0x02] = 0x7E;
    G.io[0x0F] = 0xE0;
    G.io[0x40] = 0x91;
    G.io[0x41] = 0x80;
    G.io[0x42] = 0; G.io[0x43] = 0; G.io[0x4A] = 0; G.io[0x4B] = 0;
    G.io[0x47] = 0xFC;
    G.io[0x48] = 0; G.io[0x49] = 0;
    G.io[0x4D] = 0x7E;
    G.io[0x4F] = 0xFE;
    G.io[0x56] = 0x3E;
    G.io[0x70] = 0xF8;
    G.hram[0x7F] = 0; // IE
    emu->unk_5499 = 0;
    emu->unk_5D72 = 0;
    G.svbk = 1;
    G.lastP1 = 0x30;
    G.sgbPlayers = 1;
    emu->sgbPlayer = 0;
    // Game Boy Color palettes: colours 0-1 white, 2-3 black; Super Game Boy palettes: the MIPS core's default
    for (int i = 0; i < 64; i += 8) {
        memcpy(&G.bgPal[i], "\xFF\x7F\xFF\x7F\x00\x00\x00\x00", 8);
        memcpy(&G.objPal[i], "\xFF\x7F\xFF\x7F\x00\x00\x00\x00", 8);
    }
    static const u16 defPal[4] = { 0x6BFF, 0x4B15, 0x222A, 0x0120 };
    for (int p = 0; p < 4; p++) {
        memcpy(G.sgbPal[p], defPal, sizeof(defPal));
    }
    G.initialised = 1;
}

void func_815099E0(GbEmuContext* emu) {
    Reset(emu);
}

// GameShark writes go through the bus: D000-DFFF is the work RAM bank the game has switched in (SVBK, Game Boy Color)
static void CheatWrite(u16 address, u8 value) {
    const u16 w = (u16)(address - 0xC000);
    G.wram[w < 0x1000 ? w : (G.svbk ? G.svbk : 1) * 0x1000 + (w - 0x1000)] = value;
}

// The end of one Game Boy frame (VBlank).
static void FrameEnd(void) {
    GbEmuContext* emu = gEmu;
    if (G.trnFrames && --G.trnFrames == 0) {
        SgbTransfer(G.trnCmd, G.trnArg);
    }
    // PORT: the launcher's Game Boy cheats (GameShark codes into work RAM, src/port/cheats.h) for this Transfer Pak's
    // cartridge, where a GameShark writes them: at VBlank
    Port_GbCheatsApply(CheatWrite, emu->pakPort & 3);
    // the frame goes to the microcode unless the screen is masked (the MIPS core hands over its line buffer only while
    // the mask in effect, unk_540D, is off): the last picture stays
    if (emu->sgbMaskShown == 0) {
        G.shownCgb = G.cgb;
        G.shownLcdOn = (G.io[0x40] & 0x80) != 0;
        if (G.cgb) {
            memcpy(G.shown, G.color, sizeof(G.shown));
        } else {
            memcpy(G.shownShades, G.shades, sizeof(G.shownShades));
            memcpy(G.shownAttr, G.sgbAttr, sizeof(G.shownAttr));
            memcpy(G.shownPal, G.sgbPal, sizeof(G.shownPal));
        }
        emu->unk_53B0 = emu->unk_53B4; // a picture is ready (the microcode's line buffer on the N64)
    }
}

// Runs the Game Boy for `lines` lines (154 per Game Boy frame, NTSC; 184 PAL; times the speed).
s32 func_81509FB4(GbEmuContext* emu, s32 lines) {
    if (!G.initialised || gEmu != emu) {
        Reset(emu);
    }
    u16 held = emu->unk_53FE;
    emu->gbButtons = (u16)(Be16(D_81512240 + ((held >> 12) & 0xF) * 2) | Be16(D_81512260 + ((held >> 8) & 0xF) * 2));
    if (G.bootDone) {
        return 0; // the cartridge is still being loaded
    }
    if (G.stallBank >= 0) {
        if (emu->unk_54A8[G.stallBank] == 0) {
            return 0; // the bank is still being loaded
        }
        G.stallBank = -1;
    } else {
        // a new run: the Super Game Boy mask in effect follows MASK_EN a frame late (4 frames after a cancel); when it
        // went off after a border transfer, the border is ready (unk_5410)
        emu->unk_5394++;
        if (emu->unk_5D53 != 0) {
            emu->unk_5D53--;
        } else if (emu->sgbMaskShown != emu->sgbMaskEn) {
            emu->sgbMaskShown = emu->sgbMaskEn;
            if (emu->sgbMaskEn == 0 && (s8)emu->unk_540F < 0) {
                emu->unk_5410 = 1;
                emu->unk_540F = 0;
            }
        }
    }
    G.lines = 0;
    G.soundCycles = 0;
    for (u32 guard = 0; G.lines < (u32)lines && guard < 2000000; guard++) {
        u32 c = Step();
        u32 t = G.doubleSpeed ? c / 2 : c; // the LCD and the sound keep their pace in double speed
        G.soundCycles += t;
        TimerStep(c);
        LcdStep(t);
        if (G.vblank) {
            G.vblank = 0;
            FrameEnd();
        }
        if (G.stallBank >= 0 || G.bootDone) {
            break;
        }
    }
    emu->unk_53F4 = G.pc;
    return 0;
}

// Renders the Super Game Boy border (tiles 0xDF90, map 0xFF90, palettes 0x10790) into a tower frame image: 256
// RGBA5551 palette entries (N64 byte order), then 256x224 colour indices. Index pal * 16 + colour; colour 0 of each
// palette is the Super Game Boy backdrop.
static u16 Rgba5551(u16 bgr) {
    u16 r = bgr & 31, g = (bgr >> 5) & 31, b = (bgr >> 10) & 31;
    return (u16)((r << 11) | (g << 6) | (b << 1) | 1);
}

s32 func_81509810(GbEmuContext* emu, u8* image) {
    u16 backdrop = Rgba5551(G.sgbPal[0][0]);
    memset(image, 0, 0x200);
    for (int p = 0; p < 4; p++) {
        for (int c = 0; c < 16; c++) {
            u16 v = c == 0 ? backdrop : Rgba5551(Rd16(emu->sgbBorderPalettes + p * 32 + c * 2) & 0x7FFF);
            image[(p * 16 + c) * 2] = (u8)(v >> 8);
            image[(p * 16 + c) * 2 + 1] = (u8)v;
        }
    }
    u8* out = image + 0x200;
    for (int y = 0; y < 224; y++) {
        for (int x = 0; x < 256; x++) {
            const u8* m = &emu->sgbBorderMap[((y / 8) * 32 + x / 8) * 2];
            u16 entry = (u16)(m[0] | (m[1] << 8));
            int tile = entry & 0xFF, pal = ((entry >> 10) & 7) - 4;
            int px = (entry & 0x4000) ? 7 - (x & 7) : (x & 7), py = (entry & 0x8000) ? 7 - (y & 7) : (y & 7);
            const u8* t = &emu->sgbBorderChr[tile * 32];
            int bit = 7 - px;
            int ci = ((t[py * 2] >> bit) & 1) | (((t[py * 2 + 1] >> bit) & 1) << 1) | (((t[16 + py * 2] >> bit) & 1) << 2) |
                     (((t[17 + py * 2] >> bit) & 1) << 3);
            out[y * 256 + x] = (u8)((pal < 0 || ci == 0) ? 0 : (pal & 3) * 16 + ci);
        }
    }
    return 0;
}

// ---- frame composition (the job of the GB Tower's RSP microcodes) ----
#define GB_PIC_X 14  // the 256x224 Super Game Boy picture in the 320-wide frame buffer
#define GB_PIC_Y 8
#define GB_STRIP_Y 208 // the status strip (320x16)

static void PutPx(u16* fb, int x, int y, u16 c) {
    if (x >= 0 && x < 320 && y >= 0 && y < 288) {
        fb[y * 320 + x] = (u16)((c >> 8) | (c << 8)); // frame buffers hold N64 byte order
    }
}

static u16 Fade(u16 c, int k) {
    if (k >= 0x40) {
        return c;
    }
    if (k < 0) {
        k = 0;
    }
    return (u16)(((((c >> 11) & 31) * k / 0x40) << 11) | ((((c >> 6) & 31) * k / 0x40) << 6) |
                 ((((c >> 1) & 31) * k / 0x40) << 1) | (c & 1));
}

// The frame the tower's RSP task composes, from the task's fields (gb_tower_emulator_15877C0.c, func_81506D9C):
// output_buff = the frame buffer, yield_data_ptr = the frame image around the Game Boy screen (the console art,
// the Doduo / Dodrio art, or the game's Super Game Boy border: func_81509810), yield_data_size = the frame's brightness
// (bits 24-31) and the Game Boy screen's (16-23, 0..0x40), ucode_data = the status strip.
void Port_GbPresent(GbEmuContext* emu, OSTask_t* task) {
    u16* fb = (u16*)task->output_buff;
    const u8* img = (const u8*)task->yield_data_ptr;
    int frameBrightness = (int)((task->yield_data_size >> 24) & 0xFF);
    int brightness = (int)((task->yield_data_size >> 16) & 0xFF);
    const u16* strip = (const u16*)task->ucode_data;
    // a Game Boy Color game running in Super Game Boy mode for its border (unk_5491 == 3): the tower blanks the
    // palettes (all 0xFF), the screen is white
    int white = emu->unk_5491 == 3;

    if (fb == NULL || !G.initialised) {
        return;
    }
    for (int y = 0; y < 224; y++) {
        for (int x = 0; x < 256; x++) {
            int gx = x - 48, gy = y - 40;
            int inGb = gx >= 0 && gx < 160 && gy >= 0 && gy < 144;
            u16 c;
            if (!inGb) {
                if (img != NULL) {
                    u8 ci = img[0x200 + y * 256 + x];
                    c = (u16)((img[ci * 2] << 8) | img[ci * 2 + 1]);
                } else {
                    c = 0x0001;
                }
                c = Fade(c, frameBrightness);
            } else {
                if (white) {
                    c = 0xFFFF;
                } else if (G.shownCgb) {
                    c = G.shownLcdOn ? Rgba5551(G.shown[gy][gx]) : 0xFFFF;
                } else {
                    u8 shade = G.shownLcdOn ? G.shownShades[gy][gx] : 0;
                    c = Rgba5551(G.shownPal[G.shownAttr[gy / 8][gx / 8] & 3][shade] & 0x7FFF);
                }
                c = Fade(c, brightness);
            }
            PutPx(fb, GB_PIC_X + x, GB_PIC_Y + y, c);
        }
    }
    if (strip != NULL) {
        for (int y = 0; y < 16; y++) {
            for (int x = 0; x < 320; x++) {
                u16 v = strip[y * 320 + x];
                if (v & 0xFFFE) { // drawn pixels (N64 byte order; the strip is cleared to 0)
                    fb[(GB_STRIP_Y + y) * 320 + x] = v;
                }
            }
        }
    }
}
