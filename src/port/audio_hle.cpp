// Host replacement for the game's audio microcode: the N64 sound driver's later ABI (the one Majora's Mask also
// uses; opcode names from its include/PR/abi.h). The synthesis code (game/src/libaudio/synthesis.c) builds a command list per audio
// update; this runs it.
//
// Opcodes: 0x01 ADPCM, 0x02 CLEARBUFF, 0x04 ADDMIXER, 0x05 RESAMPLE, 0x06 RESAMPLE_ZOH, 0x07 FILTER, 0x08 SETBUFF,
// 0x0A DMEMMOVE, 0x0B LOADADPCM, 0x0C MIXER, 0x0D INTERLEAVE, 0x0E HILOGAIN, 0x0F SETLOOP, 0x11 INTERL,
// 0x12 ENVSETUP1, 0x13 ENVMIXER, 0x14 LOADBUFF, 0x15 SAVEBUFF, 0x16 ENVSETUP2, 0x17 S8DEC. Opcode 0 is a no-op, which
// is what Stadium 2's version of MM's AudioSynth_UnkCmd19 emits.
//
// DMEM is modelled byte for byte in N64 byte order, and command DMEM addresses are absolute. Commands that carry a
// DRAM address got the full host pointer recorded beside them when the list was built (Port_AcmdAddr): the 32-bit
// command word cannot hold one. That record also says how the data is stored: PORT_ACMD_BE for data in N64 byte
// order (sample data, codebooks and loop predictor states from the ROM), PORT_ACMD_NATIVE for host-order 16-bit
// words (everything the CPU or this file writes: state blocks, delay lines, CPU-built codebooks, the output).
#include "Engine.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include "DiaulosPort.h"

namespace {

enum { kInit = 1, kLoop = 2, kShort = 4 }; // A_INIT, A_LOOP, A_ADPCM_SHORT
enum { kNative = 0, kBe = 1 };             // PORT_ACMD_NATIVE, PORT_ACMD_BE

struct AddrEntry {
    uintptr_t addr;
    int kind;
};
std::mutex gAddrLock;
std::unordered_map<const void*, AddrEntry> gAddr;

uint8_t gDmem[0x1000];
int16_t gTable[0x100]; // ADPCM codebook (LOADADPCM)
uint16_t gIn, gOut, gCount; // SETBUFF
AddrEntry gLoop{ 0, kBe };  // SETLOOP
uint16_t gEnvValues[3], gEnvSteps[3]; // ENVSETUP1/2: left, right, reverb
uint16_t gFilterCount;
AddrEntry gFilterCoefs{ 0, kNative };
int16_t gLut[64 * 4];
bool gLutLoaded = false;

int16_t Clamp16(int64_t v) {
    return (int16_t)(v < -32768 ? -32768 : (v > 32767 ? 32767 : v));
}

int16_t Rd(uint32_t a) {
    a &= 0xffe;
    return (int16_t)((gDmem[a] << 8) | gDmem[a + 1]);
}
void Wr(uint32_t a, int16_t v) {
    a &= 0xffe;
    gDmem[a] = (uint8_t)((uint16_t)v >> 8);
    gDmem[a + 1] = (uint8_t)v;
}
uint8_t Rb(uint32_t a) {
    return gDmem[a & 0xfff];
}

// 16-bit word i of DRAM data of either byte order
int16_t DramRd(const AddrEntry& e, size_t i) {
    const uint8_t* p = (const uint8_t*)e.addr + 2 * i;
    if (e.kind == kBe) {
        return (int16_t)((p[0] << 8) | p[1]);
    }
    int16_t v;
    memcpy(&v, p, 2);
    return v;
}
void DramWr(const AddrEntry& e, size_t i, int16_t v) {
    uint8_t* p = (uint8_t*)e.addr + 2 * i;
    if (e.kind == kBe) {
        p[0] = (uint8_t)((uint16_t)v >> 8);
        p[1] = (uint8_t)v;
    } else {
        memcpy(p, &v, 2);
    }
}

bool LookupAddr(const void* cmd, AddrEntry* out) {
    std::lock_guard<std::mutex> g(gAddrLock);
    auto it = gAddr.find(cmd);
    if (it == gAddr.end()) {
        return false;
    }
    *out = it->second;
    return out->addr != 0;
}

void Warn(const char* what, uint32_t w0, uint32_t w1) {
    static int shown = 0;
    if (shown++ < 16) {
        fprintf(stderr, "[audio] %s: %08x %08x\n", what, (unsigned)w0, (unsigned)w1);
    }
}

void LoadLut() {
    if (gLutLoaded) {
        return;
    }
    // The resampler's 64 x 4 tap table is part of the microcode's data. Its place differs between games and microcode
    // versions, so find it in the ROM by its first eight taps (0x0c39 0x66ad 0x0d46 0xffdf 0x0b39 0x6696 0x0e5f 0xffd8).
    const uint8_t* rom = Port::RomData();
    const size_t size = rom != nullptr ? Port::RomSize() : 0;
    static const uint8_t kHead[16] = { 0x0c, 0x39, 0x66, 0xad, 0x0d, 0x46, 0xff, 0xdf,
                                       0x0b, 0x39, 0x66, 0x96, 0x0e, 0x5f, 0xff, 0xd8 };
    size_t found = SIZE_MAX;
    for (size_t o = 0; o + sizeof gLut <= size; o += 2) {
        if (memcmp(rom + o, kHead, sizeof kHead) == 0) {
            found = o;
            break;
        }
    }
    if (found != SIZE_MAX) {
        for (int i = 0; i < 64 * 4; i++) {
            gLut[i] = (int16_t)((rom[found + 2 * i] << 8) | rom[found + 2 * i + 1]);
        }
        fprintf(stderr, "[audio] resampler table at ROM 0x%zX\n", found);
    } else {
        fprintf(stderr, "[audio] resampler table not found in the ROM\n");
    }
    gLutLoaded = true;
}

// PORT_TRACE_ACMD=<n>: print the command lists of tasks n, n+1 and n+2
int64_t TraceFrom() {
    static const int64_t from = getenv("PORT_TRACE_ACMD") != nullptr ? atoll(getenv("PORT_TRACE_ACMD")) : -1;
    return from;
}

// ---- DMA ---------------------------------------------------------------------------------------------------------
// The RSP's DMA drops the low three address bits; the synthesis code aligns its addresses with that in mind.
void Load(uint16_t dmem, AddrEntry e, uint32_t count) {
    dmem &= ~7;
    e.addr &= ~(uintptr_t)7;
    count = (count + 7) & ~7u;
    if (e.kind == kBe) {
        const uint8_t* src = (const uint8_t*)e.addr;
        for (uint32_t i = 0; i < count; i++) {
            gDmem[(dmem + i) & 0xfff] = src[i];
        }
    } else {
        for (uint32_t i = 0; i < count / 2; i++) {
            Wr(dmem + 2 * i, DramRd(e, i));
        }
    }
}

void Save(uint16_t dmem, AddrEntry e, uint32_t count) {
    dmem &= ~7;
    e.addr &= ~(uintptr_t)7;
    count = (count + 7) & ~7u;
    if (e.kind == kBe) {
        uint8_t* dst = (uint8_t*)e.addr;
        for (uint32_t i = 0; i < count; i++) {
            dst[i] = gDmem[(dmem + i) & 0xfff];
        }
    } else {
        for (uint32_t i = 0; i < count / 2; i++) {
            DramWr(e, i, Rd(dmem + 2 * i));
        }
    }
}

// ---- commands ------------------------------------------------------------------------------------------------------
// The 16 samples before the decoded data: zero, the loop's predictor state, or the state saved by the last call.
void LoadLastFrame(int16_t* last, uint8_t flags, const AddrEntry& state) {
    if (flags & kInit) {
        memset(last, 0, 16 * sizeof *last);
        return;
    }
    const AddrEntry& src = (flags & kLoop) ? gLoop : state;
    for (int i = 0; i < 16; i++) {
        last[i] = src.addr != 0 ? DramRd(src, i) : 0;
    }
}

void Adpcm(uint8_t flags, const AddrEntry& state) {
    uint32_t dmemi = gIn;
    uint32_t dmemo = gOut;
    int32_t count = (gCount + 0x1f) & ~0x1f;
    int16_t last[16];
    LoadLastFrame(last, flags, state);
    for (int i = 0; i < 16; i++, dmemo += 2) {
        Wr(dmemo, last[i]);
    }
    while (count > 0) {
        uint8_t code = Rb(dmemi++);
        unsigned scale = (code & 0xf0) >> 4;
        const int16_t* book1 = gTable + ((code & 0xf) << 4);
        const int16_t* book2 = book1 + 8;
        int16_t frame[16];
        if (flags & kShort) { // 2 bits per sample, 5-byte frames
            unsigned rshift = scale < 14 ? 14 - scale : 0;
            for (int i = 0; i < 4; i++) {
                uint8_t b = Rb(dmemi++);
                frame[4 * i + 0] = (int16_t)((uint16_t)(b & 0xc0) << 8) >> rshift;
                frame[4 * i + 1] = (int16_t)((uint16_t)(b & 0x30) << 10) >> rshift;
                frame[4 * i + 2] = (int16_t)((uint16_t)(b & 0x0c) << 12) >> rshift;
                frame[4 * i + 3] = (int16_t)((uint16_t)(b & 0x03) << 14) >> rshift;
            }
        } else { // 4 bits per sample, 9-byte frames
            unsigned rshift = scale < 12 ? 12 - scale : 0;
            for (int i = 0; i < 8; i++) {
                uint8_t b = Rb(dmemi++);
                frame[2 * i] = (int16_t)((uint16_t)(b & 0xf0) << 8) >> rshift;
                frame[2 * i + 1] = (int16_t)((uint16_t)(b & 0x0f) << 12) >> rshift;
            }
        }
        for (int half = 0; half < 2; half++) {
            const int16_t* src = frame + 8 * half;
            // the predictor uses the two samples before this half: the previous frame's last two, then this frame's
            int16_t l1 = half == 0 ? last[14] : last[6];
            int16_t l2 = half == 0 ? last[15] : last[7];
            int16_t out[8];
            for (int i = 0; i < 8; i++) {
                int32_t accu = (int32_t)src[i] << 11;
                accu += book1[i] * l1 + book2[i] * l2;
                for (int j = 0; j < i; j++) {
                    accu += book2[i - 1 - j] * src[j];
                }
                out[i] = Clamp16(accu >> 11);
            }
            memcpy(last + 8 * half, out, sizeof out);
        }
        for (int i = 0; i < 16; i++, dmemo += 2) {
            Wr(dmemo, last[i]);
        }
        count -= 32;
    }
    if (state.addr != 0) {
        for (int i = 0; i < 16; i++) {
            DramWr(state, i, last[i]);
        }
    }
}

// 8-bit PCM: same framing as ADPCM (the 16 samples before, then 16 samples per 32 output bytes)
void S8Dec(uint8_t flags, const AddrEntry& state) {
    uint32_t dmemi = gIn;
    uint32_t dmemo = gOut;
    int32_t count = (gCount + 0x1f) & ~0x1f;
    int16_t last[16];
    LoadLastFrame(last, flags, state);
    for (int i = 0; i < 16; i++, dmemo += 2) {
        Wr(dmemo, last[i]);
    }
    while (count > 0) {
        for (int i = 0; i < 16; i++, dmemo += 2) {
            last[i] = (int16_t)(Rb(dmemi++) << 8);
            Wr(dmemo, last[i]);
        }
        count -= 32;
    }
    if (state.addr != 0) {
        for (int i = 0; i < 16; i++) {
            DramWr(state, i, last[i]);
        }
    }
}

// State: the four input samples before the next output, then the fractional position.
void Resample(uint8_t flags, uint16_t pitch16, const AddrEntry& state) {
    uint32_t pitch = (uint32_t)pitch16 << 1; // Q16.16
    uint32_t ipos = gIn - 8;
    uint32_t opos = gOut;
    uint32_t count = ((gCount + 0xf) & ~0xf) / 2;
    uint32_t accu;
    LoadLut();
    if ((flags & kInit) || state.addr == 0) {
        for (int k = 0; k < 4; k++) {
            Wr(ipos + 2 * k, 0);
        }
        accu = 0;
    } else {
        for (int k = 0; k < 4; k++) {
            Wr(ipos + 2 * k, DramRd(state, k));
        }
        accu = (uint16_t)DramRd(state, 4);
    }
    for (; count != 0; count--) {
        const int16_t* lut = gLut + ((accu & 0xfc00) >> 8);
        int64_t v = (int64_t)Rd(ipos) * lut[0] + (int64_t)Rd(ipos + 2) * lut[1] + (int64_t)Rd(ipos + 4) * lut[2] +
                    (int64_t)Rd(ipos + 6) * lut[3];
        Wr(opos, Clamp16(v >> 15));
        opos += 2;
        accu += pitch;
        ipos += (accu >> 16) * 2;
        accu &= 0xffff;
    }
    if (state.addr != 0) {
        for (int k = 0; k < 4; k++) {
            DramWr(state, k, Rd(ipos + 2 * k));
        }
        DramWr(state, 4, (int16_t)accu);
    }
}

void ResampleZoh(uint16_t pitch16, uint16_t accu16) {
    uint32_t pitch = (uint32_t)pitch16 << 1;
    uint32_t accu = accu16;
    uint32_t ipos = gIn;
    uint32_t opos = gOut;
    for (uint32_t count = gCount / 2; count != 0; count--) {
        Wr(opos, Rd(ipos));
        opos += 2;
        accu += pitch;
        ipos += (accu >> 16) * 2;
        accu &= 0xffff;
    }
}

// 8-tap FIR over count bytes at dmem. The state block holds the last eight input samples, then the coefficients of
// the previous run; this run uses the average of those and the new ones.
void Filter(uint8_t flags, uint16_t dmem, const AddrEntry& state) {
    if (gFilterCoefs.addr == 0 || state.addr == 0) {
        return;
    }
    int16_t coef[8], hist[8];
    for (int k = 0; k < 8; k++) {
        int16_t now = DramRd(gFilterCoefs, k);
        int16_t before = (flags & kInit) ? now : DramRd(state, 8 + k);
        coef[k] = (int16_t)(((int32_t)now + before) >> 1);
        hist[k] = (flags & kInit) ? 0 : DramRd(state, k);
    }
    int16_t window[16];
    for (uint32_t n = 0; n < gFilterCount / 2u; n += 8) {
        memcpy(window, hist, sizeof hist);
        for (int i = 0; i < 8; i++) {
            window[8 + i] = Rd(dmem + 2 * (n + i));
        }
        for (int i = 0; i < 8; i++) {
            int64_t acc = 0;
            for (int k = 0; k < 8; k++) {
                acc += (int64_t)coef[k] * window[8 + i - k];
            }
            Wr(dmem + 2 * (n + i), Clamp16(acc >> 15));
        }
        memcpy(hist, window + 8, sizeof hist);
    }
    for (int k = 0; k < 8; k++) {
        DramWr(state, k, hist[k]);
        DramWr(state, 8 + k, coef[k]);
    }
}

// dst += src * gain (gain Q1.15, rounded)
void Mix(uint32_t count, int16_t gain, uint16_t dmemi, uint16_t dmemo) {
    for (uint32_t k = 0; k < count / 2; k++) {
        uint32_t o = dmemo + 2 * k;
        int32_t m = Clamp16(((int32_t)Rd(dmemi + 2 * k) * gain + 0x4000) >> 15);
        Wr(o, Clamp16((int32_t)Rd(o) + m));
    }
}

void EnvMixer(uint32_t w0, uint32_t w1) {
    uint32_t dmemi = (w0 >> 12) & 0xff0;
    uint32_t count = ((w0 >> 8) & 0xff);
    count = (count + 7) & ~7u;
    bool swapWet = (w0 >> 4) & 1;
    int16_t xors[4] = {
        (int16_t)-(int16_t)((w0 >> 1) & 1), // dry left
        (int16_t)-(int16_t)(w0 & 1),        // dry right
        (int16_t)-(int16_t)((w0 >> 3) & 1), // wet left
        (int16_t)-(int16_t)((w0 >> 2) & 1), // wet right
    };
    uint32_t dl = (w1 >> 20) & 0xff0;
    uint32_t dr = (w1 >> 12) & 0xff0;
    uint32_t wl = (w1 >> 4) & 0xff0;
    uint32_t wr = (w1 << 4) & 0xff0;
    if (swapWet) {
        uint32_t t = wl;
        wl = wr;
        wr = t;
    }
    for (uint32_t base = 0; base < count; base += 8) {
        for (uint32_t i = base; i < base + 8; i++) {
            int32_t in = Rd(dmemi + 2 * i);
            int16_t l = (int16_t)((in * (int64_t)gEnvValues[0]) >> 16) ^ xors[0];
            int16_t r = (int16_t)((in * (int64_t)gEnvValues[1]) >> 16) ^ xors[1];
            int16_t l2 = (int16_t)(((int32_t)l * (int64_t)gEnvValues[2]) >> 16) ^ xors[2];
            int16_t r2 = (int16_t)(((int32_t)r * (int64_t)gEnvValues[2]) >> 16) ^ xors[3];
            Wr(dl + 2 * i, Clamp16((int32_t)Rd(dl + 2 * i) + l));
            Wr(dr + 2 * i, Clamp16((int32_t)Rd(dr + 2 * i) + r));
            Wr(wl + 2 * i, Clamp16((int32_t)Rd(wl + 2 * i) + l2));
            Wr(wr + 2 * i, Clamp16((int32_t)Rd(wr + 2 * i) + r2));
        }
        for (int k = 0; k < 3; k++) {
            gEnvValues[k] = (uint16_t)(gEnvValues[k] + gEnvSteps[k]);
        }
    }
}

} // namespace

extern "C" {

// Called while the list is built: remember the full address of the command's DRAM operand.
unsigned int Port_AcmdAddr(void* cmd, uintptr_t addr, int kind) {
    std::lock_guard<std::mutex> g(gAddrLock);
    gAddr[cmd] = AddrEntry{ addr, kind };
    return (unsigned int)addr;
}

// PORT_NO_AUDIO=1 skips the audio microcode emulation: nobody hears the audio of a run for coverage or checks, and the
// recordings never read it back, so running the command lists is wasted work there (about a quarter to a third of such a
// run's CPU). The game's own side (the synthesizer building the command list) still runs. Not the default with drawing
// off: the audio engine's own counts (note updates, the Game Boy streams) differ a little from a run that mixes.
static bool AudioDiscarded() {
    static const bool discarded = [] {
        const char* e = getenv("PORT_NO_AUDIO");
        return e != nullptr && *e != '\0' && strcmp(e, "0") != 0;
    }();
    return discarded;
}

// One audio task: data is the command list, size its length in bytes.
void Port_RunAudioTask(const void* data, uint32_t size) {
    if (AudioDiscarded()) return;
    const uint32_t* list = (const uint32_t*)data;
    uint32_t n = size / 8;
    static uint64_t sTasks = 0;
    bool trace = TraceFrom() >= 0 && sTasks >= (uint64_t)TraceFrom() && sTasks < (uint64_t)TraceFrom() + 3;
    sTasks++;
    for (uint32_t i = 0; i < n; i++) {
        const void* cmd = list + 2 * i;
        uint32_t w0 = list[2 * i];
        uint32_t w1 = list[2 * i + 1];
        AddrEntry e{ 0, kNative };
        uint8_t op = (w0 >> 24) & 0xff;
        uint8_t flags = (w0 >> 16) & 0xff;
        if (trace) {
            AddrEntry t{ 0, 0 };
            bool has = LookupAddr(cmd, &t);
            fprintf(stderr, "[acmd] %02x %08x %08x", (unsigned)op, (unsigned)w0, (unsigned)w1);
            if (has) {
                fprintf(stderr, "  @%p%s", (void*)t.addr, t.kind ? " be" : "");
            }
            fputc('\n', stderr);
        }
        switch (op) {
            case 0x00: // SPNOOP
                break;
            case 0x01: // ADPCM
                LookupAddr(cmd, &e);
                Adpcm(flags, e);
                break;
            case 0x02: { // CLEARBUFF
                uint32_t dmem = w0 & 0xffff;
                uint32_t count = ((w1 & 0xffff) + 0xf) & ~0xfu;
                for (uint32_t c = 0; c < count; c++) {
                    gDmem[(dmem + c) & 0xfff] = 0;
                }
                break;
            }
            case 0x04: { // ADDMIXER
                uint32_t count = ((w0 >> 16) & 0xff) << 4;
                uint16_t dmemi = w1 >> 16, dmemo = (uint16_t)w1;
                for (uint32_t k = 0; k < count / 2; k++) {
                    Wr(dmemo + 2 * k, Clamp16((int32_t)Rd(dmemo + 2 * k) + Rd(dmemi + 2 * k)));
                }
                break;
            }
            case 0x05: // RESAMPLE
                LookupAddr(cmd, &e);
                Resample(flags, (uint16_t)w0, e);
                break;
            case 0x06: // RESAMPLE_ZOH
                ResampleZoh((uint16_t)w0, (uint16_t)w1);
                break;
            case 0x07: // FILTER
                LookupAddr(cmd, &e);
                if (flags > 1) {
                    gFilterCount = (uint16_t)w0;
                    gFilterCoefs = e;
                } else {
                    Filter(flags, (uint16_t)w0, e);
                }
                break;
            case 0x08: // SETBUFF
                gIn = (uint16_t)w0;
                gOut = (uint16_t)(w1 >> 16);
                gCount = (uint16_t)w1;
                break;
            case 0x0A: { // DMEMMOVE
                uint32_t dmemi = w0 & 0xffff;
                uint32_t dmemo = w1 >> 16;
                uint32_t count = ((w1 & 0xffff) + 0xf) & ~0xfu;
                uint8_t tmp[0x1000];
                for (uint32_t c = 0; c < count && c < sizeof tmp; c++) {
                    tmp[c] = gDmem[(dmemi + c) & 0xfff];
                }
                for (uint32_t c = 0; c < count && c < sizeof tmp; c++) {
                    gDmem[(dmemo + c) & 0xfff] = tmp[c];
                }
                break;
            }
            case 0x0B: // LOADADPCM
                if (LookupAddr(cmd, &e)) {
                    uint32_t count = (w0 & 0xffff) / 2;
                    if (count > 0x100) {
                        count = 0x100;
                    }
                    for (uint32_t k = 0; k < count; k++) {
                        gTable[k] = DramRd(e, k);
                    }
                }
                break;
            case 0x0C: // MIXER
                Mix(((w0 >> 16) & 0xff) << 4, (int16_t)w0, (uint16_t)(w1 >> 16), (uint16_t)w1);
                break;
            case 0x0D: { // INTERLEAVE: count bytes of each channel
                uint32_t count = ((w0 >> 16) & 0xff) << 4;
                uint32_t dmemo = w0 & 0xffff;
                uint32_t left = w1 >> 16, right = w1 & 0xffff;
                static int16_t l[0x800], r[0x800];
                uint32_t samples = count / 2;
                for (uint32_t k = 0; k < samples; k++) {
                    l[k] = Rd(left + 2 * k);
                    r[k] = Rd(right + 2 * k);
                }
                for (uint32_t k = 0; k < samples; k++) {
                    Wr(dmemo + 4 * k, l[k]);
                    Wr(dmemo + 4 * k + 2, r[k]);
                }
                break;
            }
            case 0x0E: { // HILOGAIN: gain Q4.4
                uint8_t gain = flags;
                uint32_t count = w0 & 0xffff;
                uint32_t dmem = w1 >> 16;
                for (uint32_t k = 0; k < count / 2; k++) {
                    Wr(dmem + 2 * k, Clamp16(((int32_t)Rd(dmem + 2 * k) * gain) >> 4));
                }
                break;
            }
            case 0x0F: // SETLOOP
                if (!LookupAddr(cmd, &gLoop)) {
                    gLoop = AddrEntry{ 0, kBe };
                }
                break;
            case 0x11: { // INTERL: every other sample
                uint32_t count = w0 & 0xffff;
                uint32_t dmemi = w1 >> 16, dmemo = w1 & 0xffff;
                for (uint32_t k = 0; k < count; k++) {
                    Wr(dmemo + 2 * k, Rd(dmemi + 4 * k));
                }
                break;
            }
            case 0x12: // ENVSETUP1
                gEnvValues[2] = (uint16_t)((w0 >> 8) & 0xff00);
                gEnvSteps[2] = (uint16_t)w0;
                gEnvSteps[0] = (uint16_t)(w1 >> 16);
                gEnvSteps[1] = (uint16_t)w1;
                break;
            case 0x13: // ENVMIXER
                EnvMixer(w0, w1);
                break;
            case 0x14: // LOADBUFF
                if (LookupAddr(cmd, &e)) {
                    Load((uint16_t)w0, e, ((w0 >> 16) & 0xff) << 4);
                } else {
                    Warn("LOADBUFF without address", w0, w1);
                }
                break;
            case 0x15: // SAVEBUFF
                if (LookupAddr(cmd, &e)) {
                    Save((uint16_t)w0, e, ((w0 >> 16) & 0xff) << 4);
                } else {
                    Warn("SAVEBUFF without address", w0, w1);
                }
                break;
            case 0x16: // ENVSETUP2
                gEnvValues[0] = (uint16_t)(w1 >> 16);
                gEnvValues[1] = (uint16_t)w1;
                break;
            case 0x17: // S8DEC
                LookupAddr(cmd, &e);
                S8Dec(flags, e);
                break;
            default:
                Warn("unknown audio command", w0, w1);
                break;
        }
    }
}

} // extern "C"
