#include "save_file.h"
#include <unordered_set>
#include "port_platform.h"
// Host stand-ins for the N64 hardware the game talks to through libultra: cartridge ROM (PI DMA),
// the VI retrace interrupt, RSP/RDP task completion, timers and the save/peripheral devices.
#include <ultra64.h>
#include <port_compat.h>

#include "Engine.h"
#include "file_io.h"
#include "interp.h"
#include "european_rom.h"
#include "language_rom.h"
#include "pacing.h"

#include <atomic>
#include <csignal>
#include <chrono>
#include <cfenv>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <cstring>
#include <string>
#include <sstream>
#include <deque>
#include <future>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#include <unordered_map>
#include <unistd.h>
#include "DiaulosPort.h"
#include "pad_assign.h"
#include "enhancements/enhancements.h" // Port_Enh_ComboMode

#include <hippodrome/combo_button.h>

extern "C" void port_PostEvent(OSEvent event);
extern "C" void port_PostMesgFromIrq(OSMesgQueue* mq, OSMesg msg);

// ---- Globals the SDK exposes ---------------------------------------------------------------------

extern "C" {
s32 osTvType = 1; // NTSC
s32 osResetType = 0;
u32 osMemSize = 0x800000;
OSViMode osViModeTable[1];
OSViMode osViModeNtscLpn1;
OSViMode osViModeMpalLpn1;
OSPiHandle* __osPiTable = nullptr;
}

// ---- Cartridge ROM -------------------------------------------------------------------------------

namespace {
std::vector<uint8_t> gRom;
OSPiHandle gCartHandle, gDriveHandle;
} // namespace

bool Port::LoadRom(const char* path) {
    FILE* f = OpenFileUtf8(path, "rb");
    if (!f) {
        return false;
    }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    gRom.resize((size_t)n);
    size_t got = fread(gRom.data(), 1, (size_t)n, f);
    fclose(f);
    if (got != (size_t)n) {
        return false;
    }
    return true;
}

bool Port::UseUsRomLayout() {
    return EuropeanRomToUsLayout(gRom);
}

const uint8_t* Port::RomData() {
    return gRom.data();
}

size_t Port::RomSize() {
    return gRom.size();
}

extern "C" {

OSPiHandle* port_osCartRomInit(void) {
    gCartHandle.type = DEVICE_TYPE_CART;
    gCartHandle.baseAddress = 0xB0000000;
    gCartHandle.domain = PI_DOMAIN1;
    return &gCartHandle;
}

OSPiHandle* osDriveRomInit(void) {
    gDriveHandle.type = DEVICE_TYPE_BULK;
    gDriveHandle.baseAddress = 0xA6000000;
    gDriveHandle.domain = PI_DOMAIN1;
    return &gDriveHandle;
}


s32 osEPiLinkHandle(OSPiHandle* h) {
    h->next = __osPiTable;
    __osPiTable = h;
    return 0;
}

// ---- Cartridge save memory: flash (the game's main save) and SRAM ------------------------------------
// The flash chip is emulated at the command level the game's flash.c drives it with: command writes through
// osEPiWriteIo, status/ID/array reads through osEPiReadIo and osEPiStartDma. Contents persist in a file.
namespace {
constexpr size_t kFlashSize = 0x20000;   // 1 Mbit MX29L1100
constexpr size_t kFlashPage = 128;
constexpr size_t kSramSize = 0x8000;
std::vector<uint8_t> gFlash(kFlashSize, 0xFF);
std::vector<uint8_t> gSram(kSramSize, 0);
uint8_t gFlashWriteBuf[kFlashPage];
enum class FlashMode { Array, Status, Id };
FlashMode gFlashMode = FlashMode::Array;
bool gFlashWriteArmed = false;
u32 gFlashStatus = 0;
size_t gFlashEraseFirstPage = 0;
bool gFlashEraseChip = false;
bool gFlashLoaded = false;
bool gFlashBankWrite = false;
bool gFlashBankWriteDirty = false;

std::string FlashPath() {
    const char* p = getenv("PORT_FLASH_FILE");
    return p ? p : "diaulos.flash";
}

void FlashLoad() {
    if (gFlashLoaded) return;
    gFlashLoaded = true;
    if (FILE* f = Port::OpenFileUtf8(FlashPath().c_str(), "rb")) {
        size_t n = fread(gFlash.data(), 1, gFlash.size(), f);
        if (getenv("PORT_TRACE_FLASH")) fprintf(stderr, "[flash] loaded %zu bytes from %s\n", n, FlashPath().c_str());
        fclose(f);
    }
}

void FlashSave() {
    if (gFlashBankWrite) {
        gFlashBankWriteDirty = true;
        return;
    }
    std::string error;
    if (!Port::WriteProtectedSave(std::filesystem::u8path(FlashPath()), gFlash.data(), gFlash.size(), error)) {
        Port::ReportSaveFailure(error);
        fprintf(stderr, "[flash] SAVE FAILED: %s\n", error.c_str());
    } else {
        Port_SaveWritten();
    }
}

// SRAM: not used by Stadium 2 (its save is the flash), kept for completeness. It persists in PORT_SRAM_FILE, or
// beside the flash file with the extension .sra.
bool gSramLoaded = false;
void SramSave();

std::string SramPath() {
    if (const char* p = getenv("PORT_SRAM_FILE")) return p;
    std::string path = FlashPath();
    size_t dot = path.find_last_of('.');
    size_t slash = path.find_last_of("/\\");
    if (dot != std::string::npos && (slash == std::string::npos || dot > slash)) path.resize(dot);
    return path + ".sra";
}

void SramLoad() {
    if (gSramLoaded) return;
    gSramLoaded = true;
    if (FILE* f = Port::OpenFileUtf8(SramPath().c_str(), "rb")) {
        size_t n = fread(gSram.data(), 1, gSram.size(), f);
        fclose(f);
        if (getenv("PORT_TRACE_FLASH")) fprintf(stderr, "[sram] loaded %zu bytes from %s\n", n, SramPath().c_str());
    }
}

// One chunked SRAM transfer is bracketed with Port_BeginSramWrite / Port_EndSramWrite: the file is written once.
std::atomic<int> gSramBracket{0};
std::atomic<bool> gSramBracketDirty{false};

void SramWriteFile();

void SramSave() {
    if (gSramBracket.load() > 0) {
        gSramBracketDirty = true;
        return;
    }
    SramWriteFile();
}

extern "C" void Port_BeginSramWrite(void) {
    gSramBracket++;
}

extern "C" void Port_EndSramWrite(void) {
    if (--gSramBracket == 0 && gSramBracketDirty.exchange(false)) SramWriteFile();
}

void SramWriteFile() {
    std::string error;
    if (!Port::WriteProtectedSave(std::filesystem::u8path(SramPath()), gSram.data(), gSram.size(), error)) {
        Port::ReportSaveFailure(error);
        fprintf(stderr, "[sram] SAVE FAILED: %s\n", error.c_str());
    } else {
        Port_SaveWritten();
    }
}

bool IsFlash(OSPiHandle* h) { return h->type == DEVICE_TYPE_FLASH; }
} // namespace

// The flash save's path (PORT_FLASH_FILE, else diaulos.flash): enhancements keep their side files beside it.
extern "C" const char* Port_FlashFilePath(void) {
    static std::string path;
    path = FlashPath();
    return path.c_str();
}


extern "C" void Port_BeginFlashBankWrite() {
    gFlashBankWrite = true;
    gFlashBankWriteDirty = false;
}

extern "C" void Port_EndFlashBankWrite() {
    gFlashBankWrite = false;
    if (gFlashBankWriteDirty) FlashSave();
}

s32 osEPiWriteIo(OSPiHandle* h, u32 devAddr, u32 data) {
    if (!IsFlash(h)) return 0;
    FlashLoad();
    if ((devAddr & 0x0FFFFFFF) < 0x10000) {
        return 0; // data-window writes are not used; the game writes pages through DMA
    }
    static const bool sTrace = getenv("PORT_TRACE_FLASH") != nullptr;
    if (sTrace) fprintf(stderr, "[flash] cmd dev=0x%x data=0x%08x\n", (unsigned)devAddr, (unsigned)data);
    switch (data >> 24) {
        case 0xD2: gFlashMode = FlashMode::Status; break;
        case 0xE1: gFlashMode = FlashMode::Id; break;
        case 0xF0: gFlashMode = FlashMode::Array; break;
        case 0x3C: gFlashEraseChip = true; gFlashEraseFirstPage = 0; break;
        case 0x4B: gFlashEraseChip = false; gFlashEraseFirstPage = data & 0xFFFF; break;
        case 0x78: {
            if (gFlashEraseChip) {
                std::fill(gFlash.begin(), gFlash.end(), 0xFF);
            } else {
                size_t off = gFlashEraseFirstPage * kFlashPage;
                if (off + 128 * kFlashPage <= gFlash.size()) {
                    std::fill(gFlash.begin() + off, gFlash.begin() + off + 128 * kFlashPage, 0xFF);
                }
            }
            gFlashStatus = 0x08;
            FlashSave();
            break;
        }
        case 0xB4: gFlashWriteArmed = true; break;
        case 0xA5: {
            size_t off = (data & 0xFFFF) * kFlashPage;
            if (off + kFlashPage <= gFlash.size()) {
                for (size_t i = 0; i < kFlashPage; i++) gFlash[off + i] &= gFlashWriteBuf[i];
            }
            gFlashStatus = 0x04;
            FlashSave();
            break;
        }
    }
    return 0;
}

s32 osEPiReadIo(OSPiHandle* h, u32 devAddr, u32* data) {
    *data = 0;
    if (IsFlash(h) && gFlashMode == FlashMode::Status) {
        *data = gFlashStatus;
    }
    static const bool sTrace = getenv("PORT_TRACE_FLASH") != nullptr;
    if (sTrace && IsFlash(h)) fprintf(stderr, "[flash] status read -> 0x%x (mode %d)\n", (unsigned)*data, (int)gFlashMode);
    return 0;
}

// Cartridge ROM, flash and SRAM transfers; the completion message goes back to the requester's queue as it
// would from the PI interrupt handler.
s32 port_osEPiStartDma(OSPiHandle* h, OSIoMesg* mb, s32 direction) {
    if ((uintptr_t)mb->dramAddr < 0x100000000ull) { // PORT: a truncated 32-bit buffer pointer somewhere in the game
        static int shown = 0;
        if (shown++ < 4) fprintf(stderr, "[dma-bad] dram=%p dev=0x%x size=0x%x caller=%p slide=0x%lx\n", mb->dramAddr, (unsigned)mb->devAddr, (unsigned)mb->size, __builtin_return_address(0), (unsigned long)Port_ImageSlide());
        port_PostMesgFromIrq(mb->hdr.retQueue, (OSMesg)mb);
        return 0;
    }
    static const bool trace = getenv("PORT_TRACE") != nullptr;
    if (trace) {
        fprintf(stderr, "[dma] dir=%d type=%d dev=0x%x dram=%p size=0x%zx\n", direction, h->type, mb->devAddr, mb->dramAddr, (size_t)mb->size);
    }
    if (IsFlash(h)) {
        FlashLoad();
        static const bool sTraceDma = getenv("PORT_TRACE_FLASH") != nullptr;
        if (sTraceDma) fprintf(stderr, "[flash] dma dir=%d dev=0x%x size=0x%zx mode=%d\n", direction, (unsigned)mb->devAddr, (size_t)mb->size, (int)gFlashMode);
        if (direction == OS_WRITE) {
            memcpy(gFlashWriteBuf, mb->dramAddr, std::min<size_t>(mb->size, kFlashPage));
        } else if (gFlashMode == FlashMode::Id) {
            u32 id[2] = { 0x11118001, 0x00C2001E }; // MX29L1100 type / maker words
            memcpy(mb->dramAddr, id, std::min<size_t>(mb->size, sizeof id));
        } else {
            size_t off = (size_t)mb->devAddr * 2; // devAddr counts halfwords for this chip
            if (off < gFlash.size()) {
                memcpy(mb->dramAddr, gFlash.data() + off, std::min<size_t>(mb->size, gFlash.size() - off));
            }
        }
    } else if (h->type == DEVICE_TYPE_CART && direction == OS_READ) {
        size_t off = mb->devAddr & 0x0FFFFFFF;
        if (Port_LangRomRead((u32)off, mb->dramAddr, mb->size)) {
            // the language ROM's text or announcer (language_rom.h)
        } else if (off < gRom.size()) {
            size_t n = std::min<size_t>(mb->size, gRom.size() - off);
            memcpy(mb->dramAddr, gRom.data() + off, n);
        }
    } else if (h->type == DEVICE_TYPE_SRAM) {
        size_t off = mb->devAddr & 0x7FFF;
        size_t n = std::min<size_t>(mb->size, gSram.size() - off);
        SramLoad();
        if (direction == OS_READ) {
            memcpy(mb->dramAddr, gSram.data() + off, n);
        } else if (memcmp(gSram.data() + off, mb->dramAddr, n) != 0) {
            memcpy(gSram.data() + off, mb->dramAddr, n);
            SramSave();
        }
    }
    port_PostMesgFromIrq(mb->hdr.retQueue, (OSMesg)mb);
    return 0;
}

// Big-endian read of the loaded ROM image (replaces direct loads from cartridge address space).
u32 port_rom_read_u32(u32 off) {
    if ((size_t)off + 4 > gRom.size()) {
        return 0;
    }
    return ((u32)gRom[off] << 24) | ((u32)gRom[off + 1] << 16) | ((u32)gRom[off + 2] << 8) | gRom[off + 3];
}

// The debug menu replaces the options menu (65820.c Game_State11_DebugMenu) when the ROM carries jrra's debug menu
// patch (its `j 0x8007A8A4` at ROM 0x65A44, the start of Game_State11_Options), the launcher's Debug box is checked
// (gLauncher.Debug) or the "Debug menu" enhancement (gEnhancements.DebugMenu) is on.
extern "C" int32_t CVarGetInteger(const char* name, int32_t defaultValue);
extern "C" s32 Port_DebugMenuEnabled(void) {
    return port_rom_read_u32(0x65A44) == 0x0801EA29 || CVarGetInteger("gLauncher.Debug", 0) != 0 ||
           CVarGetInteger("gEnhancements.DebugMenu", 0) != 0;
}

// osVirtualToPhysical: libultraship's (libultra/os_vm.cpp, the same identity mapping); a second copy here is a
// duplicate symbol for COFF lld, which links both archive members

u32 osGetMemSize(void) {
    return osMemSize;
}

void osInitialize(void) {}
s32 osAfterPreNMI(void) { return 0; }
u32 __osDisableInt(void) { return 1; }
void __osRestoreInt(u32) {}
void __osSetSR(u32) {}
void __osSetCause(u32) {}
void __osSetCompare(u32) {}
void __osSetCount(u32) {}
// The game's threads set the FPU control/status register when they start (0x01000C01: round toward zero, flush
// denormal results, trap invalid and divide-by-zero), so on the N64 every inexact float result of the game is
// truncated. The host's default, round to nearest, lands 1 ULP higher half the time, and that flips threshold tests:
// ParticleMath_ApproachFloat stopped one frame early on the N64 (the scale ended 1 ULP short of its target, which
// was itself rounded down), so Ice Beam's pulsing mouth flare had a 12 game frame period there and 11 here and
// drifted out of phase. The FP environment is per host thread and each OSThread is one (os_thread.cpp), so this only
// changes game code. Only the rounding mode is mirrored (no traps; denormal results are rare enough to leave).
u32 __osSetFpcCsr(u32 csr) {
    static thread_local u32 sCsr = 0x01000800; // libultra's boot value: round to nearest, flush, trap invalid
    static const int kModes[4] = { FE_TONEAREST, FE_TOWARDZERO, FE_UPWARD, FE_DOWNWARD };
    u32 old = sCsr;
    sCsr = csr;
    std::fesetround(kModes[csr & 3]);
    return old;
}
s32 __osAiDeviceBusy(void) { return 0; }
void osDpSetStatus(u32) {}
u32 osDpGetCounters(u32* buf) {
    memset(buf, 0, 16);
    return 0;
}

// ---- Peripherals not emulated yet ----------------------------------------------------------------
// Controller Pak / Transfer Pak report "no pak"; the real implementations will map onto libultraship.
// osPfsIsPlug and the osGbpak* calls: transfer_pak.cpp (Transfer Pak with a Game Boy cartridge, PORT_GB_ROM).

// ---- VI: frame buffers drawn by the CPU ----------------------------------------------------------
// Most frames are rendered by the RDP (Fast3D renders them straight to the window). Some screens (the GB Tower) are
// drawn by the CPU into a frame buffer in RAM and shown with osViSwapBuffer: when no display list rendered a frame
// buffer since the previous swap, the swapped buffer is presented from memory (PumpRspTasks).
extern "C" uint64_t Port_GpuDrawStamp(const void* address);
static std::mutex gSwapLock;
static void* gViPending = nullptr;
static void* gViCurrent = nullptr;
static std::unordered_map<const void*, uint64_t> gViStampAtLastSwap; // per frame buffer
static bool gViBlack = false;
static float gViXScale = 1.0f;

static std::condition_variable gSwapDone;
// PORT: every address the game has shown with osViSwapBuffer, or submitted a frame's display task for; the renderer
// uses it to tell full-screen-sized pictures drawn for use as textures (Gallery enlarge: a 640x480 photo) from frame
// buffers
static std::mutex gViFbLock;
static std::unordered_set<uintptr_t> gViFbs;
extern "C" int Port_ViFrameBufferState(const void* addr) { // -1: none shown yet, 1: shown, 0: never shown
    std::lock_guard<std::mutex> g(gViFbLock);
    if (gViFbs.size() < 2) return -1;
    return gViFbs.count((uintptr_t)addr) ? 1 : 0;
}
// The display worker's frame buffer for the task it submits (dp_intro.c DisplayTask_Submit). A scene's new frame
// buffers were only known after their first swap, so their first frame was rendered as an off-screen picture and the
// swap presented the buffer's RAM instead: one black frame after the title (Game Pak check, first time after boot).
extern "C" void Port_NoteFrameBuffer(const void* fb) {
    if (fb == nullptr) return;
    std::lock_guard<std::mutex> g(gViFbLock);
    gViFbs.insert((uintptr_t)fb);
}
extern "C" bool Port_Lockstep();
void* port_osViGetCurrentFramebuffer(void) {
    std::lock_guard<std::mutex> g(gSwapLock);
    return gViCurrent;
}

void port_osViSwapBuffer(void* fb) {
    {
        std::lock_guard<std::mutex> v(gViFbLock);
        gViFbs.insert((uintptr_t)fb);
    }
    std::unique_lock<std::mutex> g(gSwapLock);
    gViPending = fb;
    // In lockstep mode the swap completes when the main thread has looked at it (as a graphics task does), so each
    // CPU-drawn frame is shown and frame numbers stay deterministic.
    if (Port_Lockstep()) {
        gSwapDone.wait_for(g, std::chrono::milliseconds(200), [] { return gViPending == nullptr; });
    }
}
// osViRepeatLine(1): the VI shows the frame buffer's first line on every line (the game's blank screen between scenes
// is a one-line 640-pixel buffer in this mode).
static bool gViRepeatLine = false;
extern "C" void port_osViRepeatLine(u8 on) {
    std::lock_guard<std::mutex> g(gSwapLock);
    gViRepeatLine = on != 0;
}
// osViSetMode rewrites the VI registers, including the Y scale that repeat-line mode zeroes (the GB Tower sets its own
// mode after the scene change's blank screen).
extern "C" void port_osViSetMode(void* mode) {
    (void)mode;
    std::lock_guard<std::mutex> g(gSwapLock);
    gViRepeatLine = false;
}
void port_osViBlack(u8 black) {
    std::lock_guard<std::mutex> g(gSwapLock);
    gViBlack = black != 0;
}
void port_osViSetXScale(f32 scale) {
    std::lock_guard<std::mutex> g(gSwapLock);
    gViXScale = (scale > 0.1f && scale <= 1.0f) ? scale : 1.0f;
}

// The libultraship implementation, reached through its real symbol name (the macro in port_compat.h renames the
// game's calls to the wrapper below).
#if defined(__APPLE__)
extern "C" int32_t LUS_osContInit(OSMesgQueue* mq, uint8_t* bits, OSContStatus* status) __asm__("_osContInit");
extern "C" int32_t LUS_osContStartReadData(OSMesgQueue* mq) __asm__("_osContStartReadData");
#else
extern "C" int32_t LUS_osContInit(OSMesgQueue* mq, uint8_t* bits, OSContStatus* status) __asm__("osContInit");
extern "C" int32_t LUS_osContStartReadData(OSMesgQueue* mq) __asm__("osContStartReadData");
#endif
extern "C" void port_WakeQueue(OSMesgQueue* mq);

struct ControllerInitRequest {
    OSMesgQueue* mq;
    uint8_t* bits;
    OSContStatus* status;
    std::promise<s32> completion;
};
static std::mutex gControllerInitLock;
static std::deque<std::shared_ptr<ControllerInitRequest>> gControllerInitRequests;

extern "C" s32 port_osContInit(OSMesgQueue* mq, u8* bits, OSContStatus* status) {
    auto request = std::make_shared<ControllerInitRequest>();
    request->mq = mq;
    request->bits = bits;
    request->status = status;
    auto completion = request->completion.get_future();
    {
        std::lock_guard<std::mutex> lock(gControllerInitLock);
        gControllerInitRequests.push_back(request);
    }
    // Keep the virtual game thread runnable while the host waits. Releasing its scheduler token would let
    // retraces advance during initialization and change the replay's initial clock and RNG seed.
    return completion.get();
}

extern "C" void Port_ProcessControllerInitRequests(void) {
    for (;;) {
        std::shared_ptr<ControllerInitRequest> request;
        {
            std::lock_guard<std::mutex> lock(gControllerInitLock);
            if (gControllerInitRequests.empty()) return;
            request = gControllerInitRequests.front();
            gControllerInitRequests.pop_front();
        }
        // Both initialization and polling run on the window thread: the CVar map and partially installed
        // controller mappings must never be read by polling while initialization is changing them.
        int32_t result = LUS_osContInit(request->mq, request->bits, request->status);
        // libultraship gives every gamepad to player 1 until pad_assign gives each its own player. The launcher does
        // that while it shows, but a game started with a ROM argument (a front end such as RecompLauncher) never
        // shows it, so assign them here too, after osContInit has opened the gamepads.
        Port::RefreshPads();
        // libultraship sets only the port bits. Stadium 2 also checks each port's status type (Cont_SetupControllers keeps a
        // port only when it reports a standard controller), so report one on every connected port, and no response
        // on the others as the PIF does (the Free Battle player choices are offered by each port's err_no).
        // PORT_PADS=<n> (tools/screen_diff routes that press on controllers 2-4): controllers 1 to n are plugged in,
        // whatever devices the host has; the replay drives them.
        // Otherwise the controllers the launcher gave a player, or plugged in by hand (Port_ControllerBits): without
        // them the game saw controller 1 alone, so no second player could join a battle or a mini-game.
        if (const char* pads = getenv("PORT_PADS")) {
            int n = atoi(pads);
            if (n >= 1 && n <= 4) *request->bits = (u8)((1 << n) - 1);
        } else {
            *request->bits |= (u8)Port_ControllerBits();
        }
        for (int i = 0; i < 4; i++) {
            if (*request->bits & (1 << i)) {
                request->status[i].type = CONT_TYPE_NORMAL;
                request->status[i].err_no = 0;
            } else {
                request->status[i].type = 0;
                request->status[i].err_no = CONT_NO_RESPONSE_ERROR;
            }
        }
        request->completion.set_value(result);
    }
}

extern "C" s32 port_osContStartReadData(OSMesgQueue* mq) {
    // libultraship reads the pads synchronously in osContGetReadData and never posts the SI completion the game
    // waits for, so post it here.
    int32_t r = LUS_osContStartReadData(mq);
    port_osSendMesg(mq, nullptr, OS_MESG_NOBLOCK);
    return r;
}

// Debug aid: PORT_SPEED=<n> runs the game n times faster (VI retrace and OS timers shortened), to get through slow
// scenes quickly; PORT_SPEED=max runs as fast as the host allows (lockstep mode only). Vsync is turned off for
// speeds above 1 by Engine.cpp.
double Port_Speed() {
    static double speed = [] {
        const char* e = getenv("PORT_SPEED");
        if (e == nullptr) return 1.0;
        if (strcmp(e, "max") == 0 || atof(e) <= 0.0) return 1e6;
        return std::max(1.0, atof(e));
    }();
    return speed;
}

} // extern "C"

// Only every n-th frame is drawn when running fast (PORT_RENDER_EVERY overrides); the game cannot tell.

static uint64_t Port_RenderEvery() {
    static uint64_t n = getenv("PORT_RENDER_EVERY") ? (uint64_t)std::max(1, atoi(getenv("PORT_RENDER_EVERY")))
                                                   : (uint64_t)std::min(10.0, Port_Speed());
    return n;
}

// ---- Lockstep clock -------------------------------------------------------------------------------
// By default time is virtual: the VI retrace and OS timers fire only when every game thread is blocked, and
// osGetTime/osGetCount report that virtual time. Game code then always sees the same sequence of events for the
// same input, so a run can be recorded (pad state per frame) and replayed to the exact same situation, at any
// speed. PORT_REALTIME=1 switches back to the free-running wall-clock threads.
namespace {
constexpr uint64_t kViCycles = 46875000 / 60; // CPU count cycles per NTSC frame
std::mutex gClockLock;
uint64_t gVTime = 0;      // virtual CPU count of the current event
uint64_t gCountBump = 0;  // advances osGetCount between events, deterministically
std::atomic<uint64_t> gTick{ 0 }; // VI retraces so far

// ---- Route sync points (tools/screen_diff: sync:<event>) ----------------------------------------------------------
// PORT_SYNC=<frame>:<event>,...: the replay, PORT_SHOT_AT and PORT_STOP_AT count "route frames", which follow VI
// retraces except that at each sync point's frame they wait until the game reports that event (Port_SyncEvent: e.g.
// "cmd", 1P's command phase starts), so input and pictures after it line up with the game whatever its speed before
// (the N64 slows down in battle effects, the port does not). tools/ares_ref does the same (its "sync" lines).
// PORT_SYNC_LOG=<file>: one line per sync point: "sync <n> <event> <frame> waited <retraces>".
struct SyncPoint { uint64_t at; std::string event; };
std::vector<SyncPoint> gSync;
size_t gSyncNext = 0;
std::atomic<uint64_t> gSyncLag{ 0 }; // retraces spent waiting so far: route frame = retrace count - this
std::atomic<bool> gSyncSeen{ false };
uint64_t gSyncWaitStart = 0;
FILE* gSyncLog = nullptr;

void SyncInit() {
    const char* e = getenv("PORT_SYNC");
    if (!e) return;
    std::stringstream ss(e);
    std::string item;
    while (std::getline(ss, item, ',')) {
        auto colon = item.find(':');
        if (colon == std::string::npos) continue;
        gSync.push_back({ strtoull(item.c_str(), nullptr, 10), item.substr(colon + 1) });
    }
    if (const char* l = getenv("PORT_SYNC_LOG")) gSyncLog = fopen(l, "w");
    fprintf(stderr, "[sync] %zu sync points\n", gSync.size());
}

// a new retrace: the route clock waits at the next sync point until its event has been seen
void SyncStep(uint64_t tick) {
    if (gSyncNext >= gSync.size()) return;
    const SyncPoint& sp = gSync[gSyncNext];
    uint64_t route = tick - gSyncLag.load();
    if (route <= sp.at) {
        gSyncWaitStart = tick;
        return;
    }
    uint64_t waited = tick - gSyncWaitStart;
    if (gSyncSeen.load() || waited > 6000) { // (a sync that never comes: go on after 100 s rather than hang)
        if (gSyncLog) {
            fprintf(gSyncLog, "sync %zu %s %llu waited %llu%s\n", gSyncNext, sp.event.c_str(), (unsigned long long)sp.at,
                    (unsigned long long)waited, gSyncSeen.load() ? "" : " timeout");
            fflush(gSyncLog);
        }
        gSyncSeen = false;
        gSyncNext++;
        return;
    }
    gSyncLag++;
}
struct VTimer {
    uint64_t due, seq;
    OSMesgQueue* mq;
    OSMesg msg;
};
std::vector<VTimer> gVTimers;
uint64_t gTimerSeq = 0;
std::atomic<uint64_t> gPictureChangedTick{ 0 }; // last game frame whose presented picture differed from the one before
} // namespace

// Freeze detection by picture comparison (PORT_FREEZE_CHECK=1, on by default for replays and screenshot runs): the
// window thread hashes every presented frame and reports changes here; the clock reports a freeze when the picture
// has not changed for PORT_FREEZE_FRAMES game frames (default 300 = 5 s), whether frames are still drawn or not.
extern "C" bool Port_FreezeCheckEnabled() {
    // (it compares the presented pictures, which PORT_NO_RENDER does not draw)
    static bool on = Port::NoRender() ? false
                     : getenv("PORT_FREEZE_CHECK") ? atoi(getenv("PORT_FREEZE_CHECK")) != 0
                                                   : (getenv("PORT_REPLAY") != nullptr || getenv("PORT_SCREENSHOT_DIR") != nullptr);
    return on;
}

// A picture counts as progress only if it was not seen in the last PORT_LOOP_WINDOW game frames (default 600 = 10 s):
// a static screen and an animation that keeps cycling through the same pictures (a hang that still animates, or a
// screen waiting for input) both stop producing new pictures.
namespace {
std::mutex gPicLock;
std::unordered_map<uint64_t, uint64_t> gPicLastSeen; // picture hash -> last game frame it was presented
size_t gPicLoopSize = 0;                             // distinct pictures seen since the last new one
}

extern "C" void Port_NotePictureHash(uint64_t hash) {
    static const uint64_t window = getenv("PORT_LOOP_WINDOW") ? strtoull(getenv("PORT_LOOP_WINDOW"), nullptr, 10) : 600;
    std::lock_guard<std::mutex> g(gPicLock);
    uint64_t tick = gTick.load();
    auto it = gPicLastSeen.find(hash);
    bool novel = it == gPicLastSeen.end() || tick - it->second > window;
    gPicLastSeen[hash] = tick;
    if (novel) {
        static const bool trace = getenv("PORT_TRACE_PICTURES") != nullptr;
        if (trace) fprintf(stderr, "[pic] frame %llu new picture %016llx (known %zu)\n", (unsigned long long)tick,
                           (unsigned long long)hash, gPicLastSeen.size());
        gPictureChangedTick = tick;
        gPicLoopSize = 0;
    } else if (it->second < gPictureChangedTick.load()) {
        gPicLoopSize++; // first repeat since the last new picture
    }
    if (gPicLastSeen.size() > 20000) { // forget pictures older than the window
        for (auto e = gPicLastSeen.begin(); e != gPicLastSeen.end();) {
            e = (tick - e->second > window) ? gPicLastSeen.erase(e) : std::next(e);
        }
    }
}

static size_t Port_PictureLoopSize() {
    std::lock_guard<std::mutex> g(gPicLock);
    return gPicLoopSize;
}

extern "C" int port_ThreadsIdle(void);
extern "C" void port_NotifyMaybeIdle(void);
extern "C" void port_DumpThreads(void);

extern "C" bool Port_Lockstep() {
    static bool on = getenv("PORT_REALTIME") == nullptr;
    return on;
}

// Steady-clock time of the last VI retrace (both clocks), for Port_NextRetraceNs.
static std::atomic<int64_t> gLastRetraceNs{ 0 };

// When the next VI retrace is expected (steady clock, ns), or 0 when retraces do not follow real time (PORT_SPEED=max,
// none yet). The window thread polls input just before it (Engine.cpp, PumpFrame).
extern "C" int64_t Port_NextRetraceNs() {
    const double periodNs = 16666667.0 / Port_Speed();
    const int64_t last = gLastRetraceNs.load(std::memory_order_relaxed);
    if (last == 0 || periodNs < 1000000.0) return 0;
    return last + (int64_t)periodNs;
}

extern "C" uint64_t Port_ViTick() {
    return gTick.load();
}

#undef osGetTime
#undef osGetCount
extern "C" OSTime port_osGetTime(void) {
    if (!Port_Lockstep()) {
        return osGetTime();
    }
    // Each read advances time a little, like running code does; busy-waits on the clock therefore still finish.
    std::lock_guard<std::mutex> g(gClockLock);
    gCountBump += 1000;
    return gVTime + gCountBump;
}

extern "C" u32 port_osGetCount(void) {
    if (!Port_Lockstep()) {
        return osGetCount();
    }
    return (u32)port_osGetTime();
}

extern "C" {

// ---- Timers ---------------------------------------------------------------------------------------

s32 port_osSetTimer(OSTimer* t, OSTime countdown, OSTime interval, OSMesgQueue* mq, OSMesg msg) {
    if (Port_Lockstep()) {
        std::lock_guard<std::mutex> g(gClockLock);
        // a timer never fires in zero time (code ran in between), so timer loops still move the clock forward
        gVTimers.push_back({ gVTime + gCountBump + std::max<OSTime>(countdown, 2000), ++gTimerSeq, mq, msg });
        static bool trace = getenv("PORT_TRACE_TIMERS") != nullptr;
        if (trace) fprintf(stderr, "[timer] frame %llu countdown %llu\n", (unsigned long long)gTick.load(), (unsigned long long)countdown);
        return 0;
    }
    // 46.875 MHz CPU count rate -> microseconds
    auto us = std::chrono::microseconds((long long)(((countdown * 64) / 3000) / Port_Speed()));
    std::thread([us, interval, mq, msg]() {
        std::this_thread::sleep_for(us);
        port_PostMesgFromIrq(mq, msg);
    }).detach();
    return 0;
}

} // extern "C"

// ---- Behavior switches that recordings made before them must replay without ---------------------------------
// A change that moves game timing would make older input recordings replay differently, so each such change writes a
// line into new recordings, and replaying a recording without that line keeps the old behavior.
namespace {
bool ReplayHasLine(const char* tag) {
    const char* rp = getenv("PORT_REPLAY");
    if (rp == nullptr) return true;
    bool found = false;
    if (FILE* f = fopen(rp, "r")) {
        char line[256];
        size_t n = strlen(tag);
        while (!found && fgets(line, sizeof line, f)) found = strncmp(line, tag, n) == 0;
        fclose(f);
    }
    return found;
}
int Switch(const char* env, const char* tag, const char* what) {
    if (const char* e = getenv(env)) return atoi(e) != 0 ? 1 : 0;
    if (ReplayHasLine(tag)) return 1;
    fprintf(stderr, "[replay] %s off (the replayed recording predates it)\n", what);
    return 0;
}
} // namespace

// The game's sound engine: running it changes the game's timing (it waits for fades and sounds to end, as on the
// N64), so recordings made while it was not ported only replay correctly without it ("# game audio";
// PORT_GAME_AUDIO=0/1 decides explicitly).
extern "C" int Port_GameAudio(void) {
    static const int on = Switch("PORT_GAME_AUDIO", "# game audio", "game sound");
    return on;
}

// Waits where the N64 spent frames loading and the game's choreography counts on it (the boot diorama's music:
// demo_scenes_15FA60.c); "# load waits", PORT_LOAD_WAITS=0/1.
extern "C" int Port_LoadWaits(void) {
    static const int on = Switch("PORT_LOAD_WAITS", "# load waits", "N64 load waits");
    return on;
}

// The game frame as recordings and PORT_STOP_AT count it (VI retraces, less the waits at sync points): 0 before the clock runs.
extern "C" uint64_t Port_RouteFrame(void) {
    return gTick.load() - gSyncLag.load();
}

// The Transfer Pak at the console's speed (transfer_pak.cpp PaceTransfer); "# tpak timing", PORT_TPAK_TIMING=0/1.
extern "C" int Port_TpakTiming(void) {
    static const int on = Switch("PORT_TPAK_TIMING", "# tpak timing", "Transfer Pak timing");
    return on;
}

extern "C" int Port_PacedLogoHold(void) {
    static const int on = Switch("PORT_PACED_LOGO_HOLD", "# paced logo hold", "paced logo hold");
    return on;
}

// Zero's N64 logo hold (n64_logo.c N64Logo_Main): the game busy-waits one second on osGetTime with the logo up. In
// lockstep, time only moves at a retrace, which never comes while the game thread spins, so each osGetTime read
// stepping the clock ended the second after ~0.1 s of host time and a single retrace: the logo was up for 0.2 s
// instead of the N64's second. With this on, the hold draws the logo every retrace until the same second has passed.
// stadion's "# paced logo hold" tag is in every recording Zero made before this switch existed (it was never called
// from Zero's code), so the hold has its own tag; recordings without it keep the short hold. "# zero logo hold",
// PORT_ZERO_LOGO_HOLD=0/1.
extern "C" int Port_ZeroLogoHold(void) {
    static const int on = Switch("PORT_ZERO_LOGO_HOLD", "# zero logo hold", "the N64 logo's one-second hold");
    return on;
}

// The controllers plugged into the N64, as the game's controller bits (bit 0 = controller 1). libultraship's
// ControlDeck::Init reports only controller 1, which grays out every multiplayer choice (Free Battle with 2-4
// players, team battles, minigames for several players). Controller 1 is always plugged in; controllers 2-4 when a
// connected controller plays them (pad_assign.h), when the launcher's Controls panel says so
// (gPort.Controller<N>.PluggedIn), when PORT_CONTROLLERS lists them ("1,2" or "12"), or, replaying a recording, when
// its "# controllers" line does (a recording without it was made with controller 1 alone, and replays that way
// whatever the settings say).
extern "C" int32_t CVarGetInteger(const char* name, int32_t defaultValue); // (libultraship's console variables)
extern "C" int Port_ControllerBits(void) {
    static bool fixed = false; // PORT_CONTROLLERS or a recording chose them: the connected controllers don't count
    static const int bits = [] {
        auto parse = [](const char* s) {
            int b = 1;
            for (; *s != '\0'; s++) {
                if (*s >= '1' && *s <= '4') b |= 1 << (*s - '1');
            }
            return b;
        };
        if (const char* e = getenv("PORT_CONTROLLERS")) {
            fixed = true;
            return parse(e);
        }
        if (const char* rp = getenv("PORT_REPLAY")) {
            fixed = true;
            int b = 1;
            if (FILE* f = fopen(rp, "r")) {
                char line[256];
                while (fgets(line, sizeof line, f)) {
                    if (strncmp(line, "# controllers ", 14) == 0) b = parse(line + 14);
                }
                fclose(f);
            }
            return b;
        }
        int b = 1;
        for (int i = 1; i < 4; i++) {
            std::string key = "gPort.Controller" + std::to_string(i + 1) + ".PluggedIn";
            if (CVarGetInteger(key.c_str(), 0) != 0) b |= 1 << i;
        }
        return b;
    }();
    // and every player a connected controller plays (pad_assign.h), as assigned right now
    return fixed ? bits : bits | Port::PadPortBits();
}

static void Port_PlannerSyncEvent(const char* name); // (the battle planner, below)
static bool Port_PlannerActive();
static void Port_PlannerRetrace(uint64_t routeTick);
static void Port_BotApply(uint64_t tick, OSContPad* pads, uint8_t* face); // (the player bot, below)

// ---- Controller input: live, recorded, replayed -----------------------------------------------------
// The window thread publishes the live pad state (PublishPads). In lockstep mode the clock latches one state per
// frame (what the game reads during that frame), records it to PORT_RECORD (default last_input.rec) and, with
// PORT_REPLAY=<file>, takes it from a recording instead until the recording runs out; live input applies after that.
// A recording line is "<frame> <button stick_x stick_y> x4" and is written only when the state changes.
namespace {
std::mutex gPadLock;
OSContPad gPadSnapshot[MAXCONTROLLERS];
OSContPad gPadLatched[MAXCONTROLLERS];
// The face buttons by position (hippodrome-utils HU_FACE_*), for the combo button: the N64's pads have no bits for
// north and west, so they travel beside the pads (recorded as four more numbers on a line, when any is held).
uint8_t gFaceSnapshot[MAXCONTROLLERS];
uint8_t gFaceLatched[MAXCONTROLLERS];

struct PadFrame {
    uint64_t tick;
    OSContPad pads[MAXCONTROLLERS];
    uint8_t face[MAXCONTROLLERS]; // (0 on lines without them)
};
std::vector<PadFrame> gReplay;
std::mutex gReplayLock; // (the battle planner adds presses from the game thread)
size_t gReplayIdx = 0;
uint64_t gReplayEnd = 0;
OSContPad gReplayCur[MAXCONTROLLERS];
uint8_t gReplayFaceCur[MAXCONTROLLERS];
FILE* gRecord = nullptr;
OSContPad gRecordLast[MAXCONTROLLERS];
uint8_t gRecordFaceLast[MAXCONTROLLERS];
bool gRecordAny = false;

void InputInit() {
    (void)Port_BootSceneSpec(); // (parses PORT_BOOT_SCENE now: a bad value stops the run here, not at the jump)
    const char* rp = getenv("PORT_REPLAY");
    if (rp != nullptr) {
        if (FILE* f = fopen(rp, "r")) {
            char line[256];
            std::string bootScene; // the recording's "# boot scene" line (PORT_BOOT_SCENE)
            while (fgets(line, sizeof line, f)) {
                if (line[0] == '#') {
                    unsigned long long end;
                    if (sscanf(line, "# end %llu", &end) == 1) gReplayEnd = end;
                    if (strncmp(line, "# boot scene ", 13) == 0) {
                        bootScene = line + 13;
                        while (!bootScene.empty() && (bootScene.back() == '\n' || bootScene.back() == '\r')) bootScene.pop_back();
                    }
                    continue;
                }
                PadFrame pf = {};
                unsigned long long t;
                int b[4], x[4], y[4], f[4] = { 0, 0, 0, 0 };
                const int n = sscanf(line, "%llu %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d", &t, &b[0], &x[0],
                                     &y[0], &b[1], &x[1], &y[1], &b[2], &x[2], &y[2], &b[3], &x[3], &y[3], &f[0],
                                     &f[1], &f[2], &f[3]);
                if (n != 13 && n != 17) {
                    continue;
                }
                pf.tick = t;
                for (int i = 0; i < 4; i++) {
                    pf.pads[i].button = (u16)b[i];
                    pf.pads[i].stick_x = (s8)x[i];
                    pf.pads[i].stick_y = (s8)y[i];
                    pf.face[i] = (uint8_t)f[i];
                }
                gReplay.push_back(pf);
            }
            fclose(f);
            Port_BootSceneCheckReplay(rp, bootScene.empty() ? nullptr : bootScene.c_str());
            if (!gReplay.empty()) gReplayEnd = std::max(gReplayEnd, gReplay.back().tick);
            if (Port_PlannerActive()) gReplayEnd = UINT64_MAX / 2; // (presses are added as the battle goes)
            fprintf(stderr, "[input] replaying %zu input changes from %s (until frame %llu)\n", gReplay.size(), rp,
                    (unsigned long long)gReplayEnd);
        } else {
            fprintf(stderr, "[input] cannot read replay file %s\n", rp);
        }
    }
    // (default: in the app's data folder; a started app's working directory may not be writable)
    static const std::string defaultRecord = Port::AppPath("last_input.rec");
    static const std::string continuedRecord = Port::AppPath("last_input_continued.rec");
    const char* wp = getenv("PORT_RECORD") ? getenv("PORT_RECORD") : defaultRecord.c_str();
    if (rp != nullptr && strcmp(rp, wp) == 0) {
        wp = continuedRecord.c_str(); // never overwrite the recording being replayed
    }
    if (*wp != '\0' && (gRecord = fopen(wp, "w")) != nullptr) {
        fprintf(gRecord, "# pokestadium input recording v1: frame, then button stick_x stick_y for pads 1-4\n");
        if (Port_GameAudio()) {
            fprintf(gRecord, "# game audio\n"); // made with the sound engine running (see Port_GameAudio)
        }
        if (Port_LoadWaits()) {
            fprintf(gRecord, "# load waits\n"); // (see Port_LoadWaits)
        }
        if (Port_PacedLogoHold()) {
            fprintf(gRecord, "# paced logo hold\n");
        }
        if (Port_ZeroLogoHold()) {
            fprintf(gRecord, "# zero logo hold\n"); // (see Port_ZeroLogoHold)
        }
        if (Port_TpakTiming()) {
            fprintf(gRecord, "# tpak timing\n"); // (see Port_TpakTiming)
        }
        if (*Port_BootSceneSpec() != '\0') {
            fprintf(gRecord, "# boot scene %s\n", Port_BootSceneSpec()); // the inputs start after this jump (boot_scene.cpp)
        }
        if (Port_ControllerBits() != 1) { // the controllers plugged in (see Port_ControllerBits)
            fprintf(gRecord, "# controllers");
            for (int i = 0; i < 4; i++) {
                if (Port_ControllerBits() & (1 << i)) fprintf(gRecord, " %d", i + 1);
            }
            fputc('\n', gRecord);
        }
        fflush(gRecord);
    }
}

} // namespace

// the game reached a sync event (PORT_SYNC, above): the route clock may go on past the next sync point if it is
// waiting for this event (one seen before the route clock gets there counts too: then it does not wait)
extern "C" void Port_SyncEvent(const char* name) {
    if (gSyncNext < gSync.size() && gSync[gSyncNext].event == name) gSyncSeen = true;
    Port_PlannerSyncEvent(name);
}

// PORT_PHASELOG=<file>: one line each time the battle scene's state changes (BattleScene_UpdatePhase): "P <retrace>
// <mode> <phase> <step> <substep> <acting side> <move effect kind>". tools/ares_ref writes the same (ARES_REF_PHASELOG);
// tools/screen_diff/phase_diff.py lists the states that last a different number of frames on the two sides.
extern "C" void Port_PhaseLog(int mode, int phase, int step, int substep, int side, int kind) {
    static FILE* f = getenv("PORT_PHASELOG") ? fopen(getenv("PORT_PHASELOG"), "w") : nullptr;
    static int last[6] = { -9 };
    int v[6] = { mode, phase, step, substep, side, kind };
    if (f == nullptr || memcmp(v, last, sizeof v) == 0) return;
    memcpy(last, v, sizeof v);
    fprintf(f, "P %llu %d %d %d %d %d %d\n", (unsigned long long)gTick.load(), mode, phase, step, substep, side, kind);
    fflush(f);
}

// PORT_SOUNDLOG=<file>: one line for each call of Audio_PlayCry and Audio_PlayCommand, and each announcer line asked
// for (Announcer_QueueLine: the JIKKYOU.WBK effect id and the volume): "S <retrace> cry|cmd|ann <a0> <a1>".
// tools/ares_ref writes the same (ARES_REF_SOUNDLOG, with the caller), to check which sounds a scene asks for.
extern "C" void Port_SoundLog(const char* what, int a0, int a1) {
    static FILE* f = getenv("PORT_SOUNDLOG") ? fopen(getenv("PORT_SOUNDLOG"), "w") : nullptr;
    if (f == nullptr) return;
    fprintf(f, "S %llu %s %d %d\n", (unsigned long long)gTick.load(), what, a0, a1);
    fflush(f);
}

// the route frame (PORT_SYNC): retraces less the ones spent waiting at sync points
extern "C" uint64_t Port_RouteTick(void) {
    return gTick.load() - gSyncLag.load();
}

// Records the frame the run reached, so a replay knows how long the recording lasted (also called on crash).
extern "C" void Port_InputFinish() {
    if (gRecord != nullptr) {
        fprintf(gRecord, "# end %llu\n", (unsigned long long)gTick.load());
        fflush(gRecord);
    }
}

namespace {
void LatchPads(uint64_t tick) {
    OSContPad p[MAXCONTROLLERS];
    uint8_t face[MAXCONTROLLERS];
    {
        std::lock_guard<std::mutex> g(gPadLock);
        memcpy(p, gPadSnapshot, sizeof p);
        memcpy(face, gFaceSnapshot, sizeof face);
    }
    // Debug aid: PORT_AUTOSTART=<period in ms> taps Start (A as well with PORT_AUTOA) every period after 8 s.
    static const char* autoStart = getenv("PORT_AUTOSTART");
    if (autoStart != nullptr) {
        uint64_t ms = tick * 1000 / 60;
        uint64_t period = atol(autoStart) > 0 ? (uint64_t)atol(autoStart) : 5000;
        static const bool autoA = getenv("PORT_AUTOA") != nullptr;
        if (ms > 8000 && (ms % period) < 150) p[0].button |= autoA ? (CONT_A | CONT_START) : CONT_START;
    }
    if (tick <= gReplayEnd && (!gReplay.empty() || gReplayEnd != 0)) {
        std::lock_guard<std::mutex> rg(gReplayLock);
        while (gReplayIdx < gReplay.size() && gReplay[gReplayIdx].tick <= tick) {
            memcpy(gReplayCur, gReplay[gReplayIdx].pads, sizeof gReplayCur);
            memcpy(gReplayFaceCur, gReplay[gReplayIdx].face, sizeof gReplayFaceCur);
            gReplayIdx++;
        }
        memcpy(p, gReplayCur, sizeof p);
        memcpy(face, gReplayFaceCur, sizeof face);
        if (tick == gReplayEnd) fprintf(stderr, "[input] replay finished at frame %llu, live input from here\n", (unsigned long long)tick);
    }
    Port_BotApply(tick, p, face); // (PORT_BOT_*: an outside script decides the pads from this frame on)
    if (gRecord != nullptr) {
        bool changed = !gRecordAny;
        bool anyFace = false;
        for (int i = 0; i < MAXCONTROLLERS; i++) {
            changed |= p[i].button != gRecordLast[i].button || p[i].stick_x != gRecordLast[i].stick_x ||
                       p[i].stick_y != gRecordLast[i].stick_y || face[i] != gRecordFaceLast[i];
            anyFace |= face[i] != 0;
        }
        if (changed) {
            fprintf(gRecord, "%llu", (unsigned long long)tick);
            for (int i = 0; i < 4; i++) fprintf(gRecord, " %d %d %d", p[i].button, p[i].stick_x, p[i].stick_y);
            if (anyFace) { // (only then: every other line stays as it was)
                for (int i = 0; i < 4; i++) fprintf(gRecord, " %d", face[i]);
            }
            fputc('\n', gRecord);
            fflush(gRecord);
            memcpy(gRecordLast, p, sizeof p);
            memcpy(gRecordFaceLast, face, sizeof face);
            gRecordAny = true;
        }
        if (tick % 600 == 0) Port_InputFinish();
    }
    std::lock_guard<std::mutex> g(gPadLock);
    memcpy(gPadLatched, p, sizeof p);
    memcpy(gFaceLatched, face, sizeof face);
}
} // namespace

void Port::PublishPads(const void* pads, const uint8_t* face) {
    std::lock_guard<std::mutex> g(gPadLock);
    memcpy(gPadSnapshot, pads, sizeof(gPadSnapshot));
    memcpy(gFaceSnapshot, face, sizeof(gFaceSnapshot));
}

// LZ (Port_LZPressed): held at the game's last pad read, and went down at it. Only the game's thread reads the pads.
// Whether an enhancement uses LZ for itself at this read (Port_LZClaim) comes from Port_InputClaimsRead
// (enhancements.cpp, hippodrome/analog_dpad.h); otherwise LZ is a second Z.
static bool gLZHeld[MAXCONTROLLERS];
static bool gLZPressed[MAXCONTROLLERS];
// The combo button (DiaulosPort.h Port_ComboContext): only the game's thread uses it, like LZ above.
static hu_combo gCombo[MAXCONTROLLERS];

// A real N64 controller that has L, R and START down together recalibrates its stick (the "reset" combination) and
// reports it, instead of those inputs: START reads released, the RST bit (0x0080, n64brew's Joybus protocol page) is
// set and the stick reads (0, 0); L and R stay down, so the button word of the combination is 0x00B0. Mini-Game
// Champion's join icons test exactly that (buttonsHeld == 0xB0). Applied where the game reads the pads, after the
// recording and the replay: a recording holds the physical buttons (L+R+START), never the reported word.
#define PORT_CONT_RST 0x0080
static void Port_ApplyControllerReset(OSContPad* pad) {
    if ((pad->button & (CONT_L | CONT_R | CONT_START)) == (CONT_L | CONT_R | CONT_START)) {
        pad->button = (pad->button & ~CONT_START) | PORT_CONT_RST;
        pad->stick_x = 0;
        pad->stick_y = 0;
    }
}

extern "C" void port_osContGetReadData(OSContPad* pad) {
    const bool lz_claimed = Port_InputClaimsRead() != 0; // once per read: counts the claims down
    const hu_combo_mode combo = (hu_combo_mode)Port_Enh_ComboMode();
    static const bool comboLog = getenv("PORT_COMBO_LOG") != nullptr; // test aid: what the combo changed, per read
    std::lock_guard<std::mutex> g(gPadLock);
    memcpy(pad, Port_Lockstep() ? gPadLatched : gPadSnapshot, sizeof(gPadSnapshot));
    const uint8_t* face = Port_Lockstep() ? gFaceLatched : gFaceSnapshot;
    for (int i = 0; i < MAXCONTROLLERS; i++) {
        const bool held = (pad[i].button & PORT_BTN_LZ) != 0;
        gLZPressed[i] = held && !gLZHeld[i];
        gLZHeld[i] = held;
        pad[i].button &= ~PORT_BTN_LZ; // not an N64 button: the game never sees it as such
        Port_ApplyControllerReset(&pad[i]);
        bool combo_held = held; // LZ, as steady as R and Z: some controllers' drop out while held
        pad[i].button = hu_combo_steady(&gCombo[i], combo, pad[i].button, &combo_held);
        const bool combo_lz = hu_combo_lz_claimed(&gCombo[i], combo, combo_held);
        if (held && !lz_claimed && !combo_lz) {
            pad[i].button |= CONT_G; // Z (bike: LZ is Z wherever nothing claims it)
        }
        const u16 before = pad[i].button;
        const int context = (int)hu_combo_context_now(&gCombo[i]);
        pad[i].button = hu_combo_update(&gCombo[i], combo, before, face[i], combo_held);
        if (comboLog && combo != HU_COMBO_OFF && (before != 0 || face[i] != 0 || combo_held)) {
            fprintf(stderr, "[combo] frame %llu pad %d context %d lz %d face %x: 0x%04x -> 0x%04x\n",
                    (unsigned long long)Port_RouteTick(), i + 1, context, combo_held ? 1 : 0, face[i], before, pad[i].button);
        }
    }
}

extern "C" void Port_ComboContext(int pad, int context) {
    if (pad >= 0 && pad < MAXCONTROLLERS) hu_combo_set_context(&gCombo[pad], (hu_combo_context)context);
}

extern "C" int Port_ComboActive(int pad) {
    return pad >= 0 && pad < MAXCONTROLLERS && hu_combo_active(&gCombo[pad]);
}

extern "C" int Port_LZPressed(int pad) {
    return pad >= 0 && pad < MAXCONTROLLERS && gLZPressed[pad];
}

// ---- VI retrace -----------------------------------------------------------------------------------

namespace {
std::mutex gViLock;
OSMesgQueue* gViQueue = nullptr;
OSMesg gViMsg = nullptr;
u32 gViEvery = 1;
std::atomic<bool> gViRunning{false};
std::atomic<bool> gStop{false};
std::atomic<uint64_t> gStopAt{ 0 }; // PORT_STOP_AT=<frame>: draw and capture that frame, then exit
std::mutex gTaskLock;
// Port_MustDrawThisFrame: set by the game while it builds a frame, taken by the next display list task submitted
std::atomic<int> gMustDrawPending{ 0 };
std::deque<OSTask*> gMustDrawTasks; // (gTaskLock) display list tasks that must be drawn, not skipped
std::condition_variable gTaskDoneCv;
uint64_t gTasksSubmitted = 0, gTasksProcessed = 0;
std::condition_variable gTaskQueuedCv; // the window loop waits on it (Port::WaitForRspTasks)
std::deque<OSTask*> gTasks;
OSTask* gLoaded = nullptr;

#if defined(__EMSCRIPTEN__)
// Web build: the window loop runs once per animation frame (main.cpp), and the thread that submits a task waits for it,
// so every task the window thread ran cost up to a frame of waiting (the lockstep clock waits too). Only display lists
// need the window thread (WebGL); the tasks the host emulates on the CPU (audio, JPEG) run on a thread of their own.
// The game has at most one task in flight, so their order stays as it was.
std::deque<OSTask*> gCpuTasks;
std::condition_variable gCpuTaskCv;
#endif

// The lockstep clock sleeps until the game may have gone idle (LockstepClock): woken when the last runnable game
// thread blocks (os_thread.cpp, Reschedule) and when a task completes. It used to poll every 20 us, which cost a
// wake-up and two context switches per poll (~28000 per second, more kernel time than the game itself used).
std::mutex gIdleLock;
std::condition_variable gIdleCv;
uint64_t gIdleEpoch = 0; // (gIdleLock) bumped by every notification

void NotifyMaybeIdle() {
    {
        std::lock_guard<std::mutex> g(gIdleLock);
        gIdleEpoch++;
    }
    gIdleCv.notify_all();
}

bool TasksDrained() {
    std::lock_guard<std::mutex> g(gTaskLock);
#if defined(__EMSCRIPTEN__)
    if (!gCpuTasks.empty()) {
        return false;
    }
#endif
    return gTasks.empty() && gTasksProcessed == gTasksSubmitted;
}

// When the next VI retrace is due in wall-clock time (PORT_SPEED times real time). At normal speed retraces follow the
// refresh of the display the window is on, when it runs at a whole multiple of 60 Hz (within 2%: 59.94, 60, 120, 240
// Hz): every n-th vblank (n = refresh / 60), shortly after it. The game's frame is then drawn early in the refresh and
// every drawn frame stays on screen for the same number of refreshes. A free-running 16.67 ms clock beat against the
// display instead: retraces drifted through the refresh and were delayed by the window thread, frames drawn late in a
// refresh missed it, and a 30 fps scene alternated 1 and 3 refreshes per frame (PORT_TRACE_PACING=1 shows it).
// PORT_DISPLAY_PACING=0 turns it off (the free-running clock); PORT_PACING_LEAD_US sets how long after the vblank a
// retrace comes (default 500).
std::atomic<bool> gDisplayPaced{ false };
std::atomic<int64_t> gRetraceVblank{ 0 }; // the vblank the last paced retrace followed (steady clock), 0: not paced
std::atomic<int64_t> gRetracePeriod{ 0 };
// How far the last retrace came after its place in wall-clock time (ns; 0: on time). When the host cannot draw every
// frame in time (a weak GPU: an Intel HD 520 needs ~20-25 ms per frame), game time, and with it the sound the game
// produces, fell behind real time: the game ran in slow motion and the sound queue ran dry over and over (audible
// stutter). Retraces now make up a lag of up to kMaxLagNs, and while the clock lags the window thread draws fewer
// frames (PumpRspTasks, interp.cpp) until game time has caught up. A longer stall (loading) is not made up.
std::atomic<int64_t> gClockLagNs{ 0 };
constexpr int64_t kMaxLagNs = 100000000;

class RetraceSchedule {
  public:
    void Wait() {
        const double periodUs = 16667.0 / Port_Speed();
        if (periodUs <= 1.0) return; // PORT_SPEED=max
        int64_t now = Port_SteadyNs();
        bool wasPaced = mPaced;
        int64_t target = Port_Speed() == 1.0 ? DisplayTarget(now) : 0;
        if (target == 0) { // the free-running clock
            if (wasPaced) mNext = std::chrono::steady_clock::now();
            const auto period = std::chrono::microseconds((long long)periodUs);
            mNext += period;
            auto wallNow = std::chrono::steady_clock::now();
            // A late retrace comes at once and the next ones follow quickly until the clock is back on time; after a
            // stall longer than kMaxLagNs the clock restarts from now instead (no burst of game frames into the sound
            // queue after loading). At other speeds a late retrace is not made up.
            const auto maxLag = Port_Speed() == 1.0 ? std::chrono::nanoseconds(kMaxLagNs)
                                                    : std::chrono::nanoseconds(period);
            if (mNext < wallNow - maxLag) mNext = wallNow;
            gClockLagNs = std::max<int64_t>(0, std::chrono::duration_cast<std::chrono::nanoseconds>(wallNow - mNext).count());
            std::this_thread::sleep_until(mNext);
            return;
        }
        gClockLagNs = std::max<int64_t>(0, now - target);
        if (target > now) std::this_thread::sleep_for(std::chrono::nanoseconds(target - now));
    }

  private:
    // the steady-clock time of the next retrace on the display's refresh grid; 0 when the display does not set it
    int64_t DisplayTarget(int64_t now) {
        static const bool sOn = !(getenv("PORT_DISPLAY_PACING") && atoi(getenv("PORT_DISPLAY_PACING")) == 0);
        static const int64_t sLeadNs = getenv("PORT_PACING_LEAD_US") ? atoll(getenv("PORT_PACING_LEAD_US")) * 1000 : 500000;
        constexpr double kRetraceNs = 1e9 / 60;
        int64_t refresh = 0, vblank = 0;
        int n = 0;
        if (sOn && Port_DisplayVblank(&refresh, &vblank) && refresh > 1000000) {
            n = (int)std::lround(kRetraceNs / refresh);
            if (n < 1 || std::fabs(n * refresh - kRetraceNs) > 0.02 * kRetraceNs) n = 0;
        }
        if (n != mRefreshes || std::llabs(refresh - mRefreshNs) > mRefreshNs / 500) { // (the estimate settles slowly)
            if (Port_PacingTrace()) {
                if (n > 0) {
                    fprintf(stderr, "[pacing] retraces follow the display: %.3f Hz, every %d refresh(es), %.1f ms after the vblank\n",
                            1e9 / refresh, n, sLeadNs / 1e6);
                } else {
                    fprintf(stderr, "[pacing] retraces on the free-running clock (display: %s)\n",
                            refresh > 0 ? (std::to_string(1e9 / refresh) + " Hz, not a multiple of 60 Hz").c_str()
                                        : "refresh not known");
                }
            }
            mRefreshes = n;
            mRefreshNs = refresh;
        }
        mPaced = n > 0;
        gDisplayPaced = mPaced;
        if (!mPaced) gRetraceVblank = 0;
        if (!mPaced) {
            mTarget = 0;
            return 0;
        }
        int64_t base = vblank + sLeadNs;
        double k;
        if (mTarget == 0 || mTarget + n * refresh < now - kMaxLagNs) {
            // the first retrace, or one after a stall: the next grid point (no racing to catch up)
            k = std::ceil((double)(now - base) / refresh);
        } else {
            // n refreshes after the previous one, snapped to the grid (it follows the display's measured clock); one
            // that is already late (the game was busy) comes at once, and so do the next ones until the clock is back
            // on the grid (a lag of up to kMaxLagNs is made up)
            k = std::floor((double)(mTarget + n * refresh - base) / refresh + 0.5);
        }
        mTarget = base + (int64_t)k * refresh;
        gRetraceVblank = mTarget - sLeadNs;
        gRetracePeriod = refresh;
        return mTarget;
    }

    std::chrono::steady_clock::time_point mNext = std::chrono::steady_clock::now();
    int64_t mTarget = 0;
    int64_t mRefreshNs = 0;
    int mRefreshes = 0;
    bool mPaced = false;
};

// The lockstep clock: waits until the game is idle, then delivers the next event in virtual time (an OS timer or
// the next VI retrace, throttled to PORT_SPEED times real time).
void LockstepClock() {
    const double periodUs = 16667.0 / Port_Speed();
    RetraceSchedule schedule;
    if (Port_Speed() == 1.0) Port_PreciseTimingThread();
    for (;;) {
        auto waitStart = std::chrono::steady_clock::now();
        bool reported = false;
        // drained, idle, drained: the two are read under different locks; a completion posted after the first check
        // leaves a runnable thread, and a task submitted after the idle check shows in the second one
        for (;;) {
            uint64_t epoch;
            {
                std::lock_guard<std::mutex> g(gIdleLock);
                epoch = gIdleEpoch; // read before the checks: a change after them ends the wait below at once
            }
            if (TasksDrained() && port_ThreadsIdle() && TasksDrained()) break;
            if (gStop) return;
            {   // (the timeout is only a safety net: every way into the idle state notifies)
                std::unique_lock<std::mutex> g(gIdleLock);
                gIdleCv.wait_for(g, std::chrono::milliseconds(1), [&] { return gIdleEpoch != epoch || gStop; });
            }
            // (after 150 ms with PORT_TRACE_PACING=1, to see what a hitch waits for)
            static const auto reportAfter = getenv("PORT_TRACE_PACING") ? std::chrono::milliseconds(150)
                                                                         : std::chrono::milliseconds(3000);
            if (!reported && std::chrono::steady_clock::now() - waitStart > reportAfter) {
                reported = true; // a thread that never blocks stops the clock: say which one
                fprintf(stderr, "[clock] frame %llu: game not idle for %lld ms (tasks drained: %d)\n",
                        (unsigned long long)gTick.load(), (long long)reportAfter.count(), (int)TasksDrained());
                port_DumpThreads();
            }
        }
        if (gStop) return;
        uint64_t tick = gTick.load();
        // (a stop frame does not freeze the clock: the run ends at the first frame drawn at or after it, and the game
        // may not draw on every retrace)
        uint64_t nextVi = (tick + 1) * kViCycles;
        VTimer due{};
        bool haveTimer = false;
        {
            std::lock_guard<std::mutex> g(gClockLock);
            auto best = gVTimers.end();
            for (auto it = gVTimers.begin(); it != gVTimers.end(); ++it) {
                if (it->due <= nextVi && (best == gVTimers.end() || it->due < best->due ||
                                          (it->due == best->due && it->seq < best->seq))) {
                    best = it;
                }
            }
            if (best != gVTimers.end()) {
                due = *best;
                gVTimers.erase(best);
                haveTimer = true;
                gVTime = std::max(gVTime + gCountBump, due.due);
                gCountBump = 0;
            }
        }
        if (haveTimer) {
            port_PostMesgFromIrq(due.mq, due.msg);
            continue;
        }
        // PORT_TRACE_PACING=1: retraces that came late in wall-clock time (a visible hitch), with how long the clock
        // waited for the game to go idle
        static const bool tracePacing = getenv("PORT_TRACE_PACING") != nullptr;
        if (tracePacing) {
            static auto lastTick = std::chrono::steady_clock::now();
            auto now = std::chrono::steady_clock::now();
            double gapMs = std::chrono::duration<double, std::milli>(now - lastTick).count();
            double busyMs = std::chrono::duration<double, std::milli>(now - waitStart).count();
            if (gapMs > periodUs / 1000.0 * 1.5 + 2) {
                fprintf(stderr, "[pace] frame %llu: %.1f ms since the last retrace (game busy %.1f ms)\n",
                        (unsigned long long)tick, gapMs, busyMs);
            }
            lastTick = now;
        }
        schedule.Wait();
        Port_PacingNote(PORT_PACE_RETRACE, Port_SteadyNs());
        {
            std::lock_guard<std::mutex> g(gClockLock);
            gVTime = std::max(nextVi, gVTime + gCountBump);
            gCountBump = 0;
        }
        gTick = ++tick;
        gLastRetraceNs = Port_SteadyNs();
        SyncStep(tick);
        Port_PlannerRetrace(tick - gSyncLag.load());
        LatchPads(tick - gSyncLag.load());
        if (Port_FreezeCheckEnabled()) { // freeze report: the picture has not changed for PORT_FREEZE_FRAMES game frames
            static const uint64_t limit = getenv("PORT_FREEZE_FRAMES") ? strtoull(getenv("PORT_FREEZE_FRAMES"), nullptr, 10) : 300;
            static uint64_t reportedFor = UINT64_MAX, nextReport = 0;
            uint64_t changed = gPictureChangedTick.load();
            if (reportedFor != changed) {
                reportedFor = changed;
                nextReport = changed + limit;
            }
            if (tick > nextReport) { // reported again at 2x, 4x, ... the limit, to compare where the threads are
                nextReport = changed + (tick - changed) * 2;
                size_t loop = Port_PictureLoopSize();
                if (loop > 1) {
                    fprintf(stderr, "[freeze] frame %llu: no new picture since frame %llu (looping over %zu pictures); game threads:\n",
                            (unsigned long long)tick, (unsigned long long)changed, loop);
                } else {
                    fprintf(stderr, "[freeze] frame %llu: picture unchanged since frame %llu; game threads:\n",
                            (unsigned long long)tick, (unsigned long long)changed);
                }
                port_DumpThreads();
                {
                    std::lock_guard<std::mutex> g(gViLock);
                    if (gViQueue) fprintf(stderr, "  VI queue %p: %d/%d, every %u\n", (void*)gViQueue, (int)gViQueue->validCount, (int)gViQueue->msgCount, gViEvery);
                }
                if (getenv("PORT_EXIT_ON_FREEZE") && tick - changed > limit * 3) {
                    Port_InputFinish();
                    fflush(stderr);
                    _exit(3);
                }
            }
        }
        OSMesgQueue* q;
        OSMesg m;
        u32 every;
        {
            std::lock_guard<std::mutex> g(gViLock);
            q = gViQueue;
            m = gViMsg;
            every = gViEvery;
        }
        if (q && (tick % every) == 0) {
            port_PostMesgFromIrq(q, m);
        }
    }
}
} // namespace

extern "C" void port_NotifyMaybeIdle(void) {
    NotifyMaybeIdle();
}

// The battle's portrait cameras, anchored to the picture's edges like its HUD (port_compat.h): registered every frame
// the battle draws its HUD; a registration older than 4 retraces is ignored, so a camera node that a later scene
// allocates at the same address is not anchored.
static std::atomic<const void*> sHudCamLeft{ nullptr }, sHudCamRight{ nullptr };
static std::atomic<uint64_t> sHudCamTick{ 0 };
extern "C" void Port_SetHudAnchorCameras(const void* left, const void* right) {
    sHudCamLeft = left;
    sHudCamRight = right;
    sHudCamTick = gTick.load();
}
extern "C" int Port_HudAnchorSide(const void* camera) {
    if (camera == nullptr || gTick.load() > sHudCamTick.load() + 4) return 0;
    return camera == sHudCamLeft.load() ? -1 : camera == sHudCamRight.load() ? 1 : 0;
}

// how far game time lags behind real time at the latest retrace (ns; see gClockLagNs)
extern "C" int64_t Port_ClockLagNs() {
    return gClockLagNs.load();
}

// whether the game has submitted a task the window thread has not run yet (it waits for it)
extern "C" bool Port_RspTaskPending() {
    std::lock_guard<std::mutex> g(gTaskLock);
    return !gTasks.empty();
}

// whether retraces follow the display's refresh (Engine.cpp then keeps libultraship's frame limiter out of the way)
extern "C" bool Port_DisplayPaced() {
    return gDisplayPaced.load();
}

// the vblank the latest retrace followed and the refresh period, when retraces follow the display (else false)
extern "C" bool Port_LastRetraceVblank(int64_t* vblankNs, int64_t* periodNs) {
    *vblankNs = gRetraceVblank.load();
    *periodNs = gRetracePeriod.load();
    return *vblankNs != 0 && *periodNs > 0;
}

extern "C" {

void port_osViSetEvent(OSMesgQueue* mq, OSMesg msg, u32 retraceCount) {
    std::lock_guard<std::mutex> g(gViLock);
    gViQueue = mq;
    gViMsg = msg;
    gViEvery = retraceCount ? retraceCount : 1;
}

// SIGUSR1: capture the next drawn frame and end the run (tools/replay.sh UNTIL=<pattern> sends it as soon as the
// condition being tested shows up in the log, so runs do not continue past it).
[[maybe_unused]] static void Port_StopSoonSignal(int) {
    gStopAt = gTick.load() + 1;
}

void port_osCreateViManager(OSPri) {
    if (gViRunning.exchange(true)) {
        return;
    }
#ifdef SIGUSR1 // not on Windows
    signal(SIGUSR1, Port_StopSoonSignal);
#endif
    if (Port_Lockstep()) {
        InputInit();
        SyncInit();
        if (getenv("PORT_STOP_AT")) gStopAt = strtoull(getenv("PORT_STOP_AT"), nullptr, 10);
        std::thread(LockstepClock).detach();
        return;
    }
    std::thread([]() {
        u32 tick = 0;
        RetraceSchedule schedule;
        if (Port_Speed() == 1.0) Port_PreciseTimingThread();
        while (!gStop) {
            schedule.Wait();
            Port_PacingNote(PORT_PACE_RETRACE, Port_SteadyNs());
            OSMesgQueue* q;
            OSMesg m;
            u32 every;
            {
                std::lock_guard<std::mutex> g(gViLock);
                q = gViQueue;
                m = gViMsg;
                every = gViEvery;
            }
            gTick = ++tick;
            gLastRetraceNs = Port_SteadyNs();
            if (q && (tick % every) == 0) {
                port_PostMesgFromIrq(q, m);
            }
        }
    }).detach();
}

} // extern "C"

// Battle debug aid: the COM side keeps its shown Pokémon at 1 HP and the rest at 0 (command_menu.c), so one hit wins
// a round. PORT_DEBUG_WEAK_COM=1, or the launcher's Files & help option while Debug is on.
extern "C" int Port_DebugWeakCom(void) {
    if (getenv("PORT_DEBUG_WEAK_COM") != nullptr) return 1;
    return CVarGetInteger("gLauncher.Debug", 0) != 0 && CVarGetInteger("gLauncher.DebugWeakCom", 0) != 0;
}

extern "C" void osYieldThread(void);
extern "C" void Port_SpinWait(void) {
    if (!Port_Lockstep()) {
        osYieldThread();
        return;
    }
    OSMesgQueue queue;
    OSMesg message;
    OSTimer timer;
    osCreateMesgQueue(&queue, &message, 1);
    osSetTimer(&timer, 46875000 / 60, 0, &queue, nullptr);
    osRecvMesg(&queue, nullptr, OS_MESG_BLOCK);
}

// The GB Player's busy waits for its Transfer Pak thread: with the Transfer Pak at the console's speed
// (Port_TpakTiming) that thread sleeps in virtual time, which passes only while every game thread is blocked, so each
// spin waits a little (8192 CPU cycles, under a quarter of one 32-byte transfer). Without it, transfers finish at once
// and the loops never spin.
extern "C" void Port_GbIoSpin(void) {
    if (!Port_TpakTiming()) {
        return;
    }
    if (!Port_Lockstep()) {
        osYieldThread();
        return;
    }
    OSMesgQueue queue;
    OSMesg message;
    OSTimer timer;
    osCreateMesgQueue(&queue, &message, 1);
    osSetTimer(&timer, 8192, 0, &queue, nullptr);
    osRecvMesg(&queue, nullptr, OS_MESG_BLOCK);
}

// The comparison runner supplies an observed N64 retrace schedule for battle frames.
extern "C" void Port_XcheckWaitRetraces(uint64_t retraces) {
    OSMesgQueue queue;
    OSMesg message;
    OSTimer timer;
    osCreateMesgQueue(&queue, &message, 1);
    osSetTimer(&timer, retraces * (46875000 / 60), 0, &queue, nullptr);
    osRecvMesg(&queue, nullptr, OS_MESG_BLOCK);
}

// ---- RSP / RDP tasks --------------------------------------------------------------------------------

extern "C" void Port_RunJpegTask(void* data);
extern "C" void Port_RunAudioTask(const void* data, uint32_t size);

#if defined(__EMSCRIPTEN__)
// Runs the CPU-emulated tasks (gCpuTasks), as Port::PumpRspTasks does on the other platforms.
static void Port_CpuTaskThread() {
    for (;;) {
        OSTask* t;
        {
            std::unique_lock<std::mutex> g(gTaskLock);
            gCpuTaskCv.wait(g, [] { return !gCpuTasks.empty() || gStop; });
            if (gStop) {
                return;
            }
            t = gCpuTasks.front();
        }
        if (t->t.type == 4) { // M_NJPEGTASK
            Port_RunJpegTask(t->t.data_ptr);
        }
        if (t->t.type == M_AUDTASK) {
            Port_RunAudioTask(t->t.data_ptr, (uint32_t)t->t.data_size);
        }
        port_PostEvent(OS_EVENT_SP);
        {
            std::lock_guard<std::mutex> g(gTaskLock);
            gCpuTasks.pop_front(); // (only now: TasksDrained must not see the task gone before its completion)
            gTasksProcessed++;
        }
        gTaskDoneCv.notify_all();
        NotifyMaybeIdle();
    }
}
#endif

extern "C" {

void Port_MustDrawThisFrame(void) {
    gMustDrawPending.store(1);
}

void osSpTaskLoad(OSTask* t) { gLoaded = t; }

void osSpTaskStartGo(OSTask* t) {
    static const bool trace = getenv("PORT_TRACE") != nullptr;
    static const bool asyncTasks = getenv("PORT_ASYNC_TASKS") != nullptr;
    if (trace) fprintf(stderr, "[sp] task type=%u flags=0x%x data=%p\n", (t ? t : gLoaded)->t.type, (t ? t : gLoaded)->t.flags, (void*)(t ? t : gLoaded)->t.data_ptr);
    std::unique_lock<std::mutex> g(gTaskLock);
#if !defined(__EMSCRIPTEN__)
    // A JPEG decode (pure CPU work, emulated on the host) is run right here when no other task is queued or in flight,
    // so the order of tasks is unchanged. Scenes decode their backgrounds as 300 small tasks, the game submitting the
    // next when the last is done: handing each to the window thread and back cost ~25 us, 8-10 ms per screen change,
    // plus a pass of the window loop each (its event pump), which held up the next frame by 15-30 ms. The completion
    // is posted as the window thread posts it (PumpRspTasks). PORT_JPEG_ON_WINDOW_THREAD=1: the old way.
    static const bool jpegOnWindow = getenv("PORT_JPEG_ON_WINDOW_THREAD") != nullptr;
    if ((t ? t : gLoaded)->t.type == 4 && !jpegOnWindow && !asyncTasks && Port_Lockstep() && gTasks.empty() &&
        gTasksProcessed == gTasksSubmitted) {
        OSTask* task = t ? t : gLoaded;
        ++gTasksSubmitted;
        g.unlock();
        Port_RunJpegTask(task->t.data_ptr);
        port_PostEvent(OS_EVENT_SP);
        g.lock();
        gTasksProcessed++;
        g.unlock();
        gTaskDoneCv.notify_all();
        NotifyMaybeIdle();
        return;
    }
#endif
    if ((t ? t : gLoaded)->t.type == M_GFXTASK && gMustDrawPending.exchange(0) != 0) {
        gMustDrawTasks.push_back(t ? t : gLoaded);
    }
#if defined(__EMSCRIPTEN__)
    if ((t ? t : gLoaded)->t.type != M_GFXTASK) {
        static std::once_flag started;
        std::call_once(started, [] { std::thread(Port_CpuTaskThread).detach(); });
        gCpuTasks.push_back(t ? t : gLoaded);
        gCpuTaskCv.notify_one();
    } else // (guards the gTasks.push_back below: a task goes into one queue only)
#endif
    gTasks.push_back(t ? t : gLoaded);
    uint64_t mine = ++gTasksSubmitted;
    gTaskQueuedCv.notify_one();
    // The RSP/RDP of the original finish before the CPU can free or reuse the task's data (scenes unload display-list
    // data right after submitting the last frame). Rendering here happens later on the window thread, so the submitting
    // thread keeps the scheduling token and waits for it. In realtime mode a timeout keeps boot (before the window
    // loop runs) alive; in lockstep mode the wait is unbounded so the game never runs ahead of the RSP.
    if (Port_Lockstep()) {
        while (!gStop && !gTaskDoneCv.wait_for(g, std::chrono::milliseconds(250), [&] { return gTasksProcessed >= mine; })) {
        }
    } else if (!asyncTasks) {
        gTaskDoneCv.wait_for(g, std::chrono::milliseconds(250), [&] { return gTasksProcessed >= mine; });
    }
}

s32 osSpTaskYielded(OSTask*) { return 0; }
void osSpTaskYield(void) {}

} // extern "C"

// ---- Battle planner (tools/move_coverage) ------------------------------------------------------------------------
// PORT_PLANNER_OUT=<fifo> and PORT_PLANNER_IN=<fifo>: a script decides 1P's input in battle as it goes (the replay,
// PORT_REPLAY, holds the menus before it). The port writes events to OUT, one per line, and at the ones marked (r)
// waits for the script's reply on IN:
//   cmd <frame> + state + "?"   (r) a command phase starts (Port_SyncEvent "cmd")
//   poll <frame> + state + "?"  (r) the frame the script asked for (poll)
//   idle <frame> + "?"          (r) no command phase for PORT_PLANNER_IDLE route frames (default 1500): e.g. the battle
//                                   is over
//   move <frame>                    a move's presentation starts (Port_SyncEvent "move")
//   anim <frame> <side> <move>      a move animation starts (BattleAnim_PlayMoveEffectScript), side 0 = 1P
//   charge <frame> <side> <move>    a charging animation starts (BattleAnim_PlayChargingMoveEffectScript)
// The state is Port_MoveCoverageState's lines (src/port/move_coverage.c). Replies, ended by "ok":
//   p <frame> <buttons> <hold>      press controller 1's buttons (the game's bits) at that route frame for hold frames
//   poll <frame>                    report the state at that route frame
//   stop <frame>                    end the run there (PORT_STOP_AT)
// Frames are route frames (Port_RouteTick); the script writes what it pressed as a tools/screen_diff route, which
// replays the same battle on the port and on ares. Debug only: off unless both variables are set.
extern "C" int Port_MoveCoverageState(char* out, int size);
namespace {
FILE* gPlanOut = nullptr;
FILE* gPlanIn = nullptr;
std::mutex gPlanLock;
uint64_t gPlanPollAt = 0;
uint64_t gPlanLastContact = 0;
uint64_t gPlanIdle = 1500;
bool gPlanOpened = false;

bool PlanOpen() {
    if (gPlanOpened) return gPlanOut != nullptr;
    gPlanOpened = true;
    const char* o = getenv("PORT_PLANNER_OUT");
    const char* i = getenv("PORT_PLANNER_IN");
    if (!o || !i) return false;
    gPlanOut = fopen(o, "w"); // (fifos: opened in this order by the script too)
    gPlanIn = fopen(i, "r");
    if (!gPlanOut || !gPlanIn) {
        fprintf(stderr, "[planner] cannot open %s / %s\n", o, i);
        gPlanOut = nullptr;
        return false;
    }
    if (const char* e = getenv("PORT_PLANNER_IDLE")) gPlanIdle = strtoull(e, nullptr, 10);
    fprintf(stderr, "[planner] on\n");
    return true;
}

void PlanInsertPad(uint64_t frame, u16 button) {
    PadFrame pf = {};
    pf.tick = frame;
    pf.pads[0].button = button;
    auto it = std::upper_bound(gReplay.begin() + gReplayIdx, gReplay.end(), frame,
                               [](uint64_t f, const PadFrame& p) { return f < p.tick; });
    gReplay.insert(it, pf);
}

// sends a request and applies the reply (the caller holds gPlanLock)
void PlanExchange(const char* head, uint64_t frame, bool withState) {
    fprintf(gPlanOut, "%s %llu\n", head, (unsigned long long)frame);
    if (withState) {
        static char buf[4096];
        int n = Port_MoveCoverageState(buf, sizeof buf);
        fwrite(buf, 1, n, gPlanOut);
    }
    fputs("?\n", gPlanOut);
    fflush(gPlanOut);
    gPlanLastContact = frame;
    char line[256];
    while (fgets(line, sizeof line, gPlanIn)) {
        unsigned long long f;
        unsigned b, h;
        if (strncmp(line, "ok", 2) == 0) return;
        if (sscanf(line, "p %llu %u %u", &f, &b, &h) == 3) {
            std::lock_guard<std::mutex> rg(gReplayLock);
            if (f <= frame) fprintf(stderr, "[planner] press at %llu is not after frame %llu\n", f, (unsigned long long)frame);
            PlanInsertPad(f, (u16)b);
            PlanInsertPad(f + h, 0);
        } else if (sscanf(line, "poll %llu", &f) == 1) {
            gPlanPollAt = f;
        } else if (sscanf(line, "stop %llu", &f) == 1) {
            gStopAt = f;
        } else {
            fprintf(stderr, "[planner] unknown reply: %s", line);
        }
    }
    fprintf(stderr, "[planner] the script closed its pipe\n");
    gPlanOut = nullptr;
}
} // namespace

static bool Port_PlannerActive() {
    std::lock_guard<std::mutex> g(gPlanLock);
    return PlanOpen();
}

static void Port_PlannerSyncEvent(const char* name) {
    std::lock_guard<std::mutex> g(gPlanLock);
    if (!PlanOpen()) return;
    uint64_t frame = Port_RouteTick();
    if (strcmp(name, "cmd") == 0) {
        PlanExchange("cmd", frame, true);
    } else if (strcmp(name, "move") == 0) {
        fprintf(gPlanOut, "%s %llu\n", name, (unsigned long long)frame);
        fflush(gPlanOut);
    }
}

extern "C" void Port_PlannerEvent(const char* kind, int side, int move) {
    std::lock_guard<std::mutex> g(gPlanLock);
    if (!PlanOpen()) return;
    fprintf(gPlanOut, "%s %llu %d %d\n", kind, (unsigned long long)Port_RouteTick(), side, move);
    fflush(gPlanOut);
}

// each retrace (the clock thread; the game threads are idle): the frame the script asked for, or the idle report
static void Port_PlannerRetrace(uint64_t routeTick) {
    std::lock_guard<std::mutex> g(gPlanLock);
    if (!gPlanOut) return;
    if (gPlanPollAt != 0 && routeTick >= gPlanPollAt) {
        gPlanPollAt = 0;
        PlanExchange("poll", routeTick, true);
    } else if (routeTick >= gPlanLastContact + gPlanIdle) {
        PlanExchange("idle", routeTick, false);
    }
}


// ---- Player bot (tools/bot) ----------------------------------------------------------------------------------------
// PORT_BOT_OUT=<fifo>, PORT_BOT_IN=<fifo> and PORT_BOT_FROM=<frame>: from that route frame on, every retrace the port
// writes one line of JSON, the game state Port_BotState gives ({"frame":N,"v":{"NAME":value or [values],...}}), and
// waits for the script's reply, lines ended by "ok":
//   pad <port 1-4> <buttons> <stick_x> <stick_y>   the pad the game reads during this frame (unlisted ports: all zero)
//   stop                                            end the run after this frame (PORT_STOP_AT)
// The pads go through the same latch as a recording's, so the run's own recording (PORT_RECORD, default
// last_input.rec) is the plain replay of what the bot did. The exchange happens on the clock thread at the retrace,
// with the game threads idle, so the run is deterministic: the same replies give the same run. Debug only: off
// unless both fifos are set (the script opens them in the opposite order: OUT for reading first).
extern "C" int Port_BotState(char* out, int size);
namespace {
FILE* gBotOut = nullptr;
FILE* gBotIn = nullptr;
bool gBotOpened = false;
uint64_t gBotFrom = 0;

bool BotOpen() {
    if (gBotOpened) return gBotOut != nullptr;
    gBotOpened = true;
    const char* o = getenv("PORT_BOT_OUT");
    const char* i = getenv("PORT_BOT_IN");
    if (!o || !i) return false;
    gBotOut = fopen(o, "w");
    gBotIn = fopen(i, "r");
    if (!gBotOut || !gBotIn) {
        fprintf(stderr, "[bot] cannot open %s / %s\n", o, i);
        gBotOut = nullptr;
        return false;
    }
    if (const char* e = getenv("PORT_BOT_FROM")) gBotFrom = strtoull(e, nullptr, 10);
    fprintf(stderr, "[bot] on, from frame %llu\n", (unsigned long long)gBotFrom);
    return true;
}
} // namespace

static void Port_BotApply(uint64_t tick, OSContPad* pads, uint8_t* face) {
    if (!BotOpen() || tick < gBotFrom || gBotOut == nullptr) return;
    static char buf[8192];
    int n = Port_BotState(buf, sizeof buf);
    fprintf(gBotOut, "{\"frame\":%llu,\"v\":{", (unsigned long long)tick);
    fwrite(buf, 1, n, gBotOut);
    fputs("}}\n", gBotOut);
    fflush(gBotOut);
    for (int i = 0; i < MAXCONTROLLERS; i++) pads[i] = OSContPad{};
    memset(face, 0, MAXCONTROLLERS);
    char line[256];
    while (fgets(line, sizeof line, gBotIn)) {
        int port, b, x, y;
        if (strncmp(line, "ok", 2) == 0) return;
        if (sscanf(line, "pad %d %d %d %d", &port, &b, &x, &y) == 4 && port >= 1 && port <= MAXCONTROLLERS) {
            pads[port - 1].button = (u16)b;
            pads[port - 1].stick_x = (s8)x;
            pads[port - 1].stick_y = (s8)y;
        } else if (strncmp(line, "stop", 4) == 0) {
            gStopAt = tick + 1;
        } else {
            fprintf(stderr, "[bot] unknown reply: %s", line);
        }
    }
    fprintf(stderr, "[bot] the script closed its pipe\n");
    gBotOut = nullptr;
}

extern "C" void Port_RequestCapture(uint64_t frame);

// PORT_STOP_AT / PORT_SHOT_AT=f1,f2,...: whether the frame drawn now is to be saved (and the run ended at the stop frame)
static void CheckCapture(bool* stopFrame, bool* shotFrame) {
    const uint64_t now = gTick.load() - gSyncLag.load(); // the route frame (PORT_SYNC)
    *stopFrame = gStopAt != 0 && now >= gStopAt;
    static std::vector<uint64_t> sShots = [] {
        std::vector<uint64_t> v;
        if (const char* e = getenv("PORT_SHOT_AT")) {
            for (const char* p = e; *p;) {
                char* end;
                uint64_t f = strtoull(p, &end, 10);
                if (end == p) break;
                v.push_back(f);
                p = (*end == ',') ? end + 1 : end;
            }
            std::sort(v.begin(), v.end());
        }
        return v;
    }();
    static size_t sShotNext = 0;
    *shotFrame = sShotNext < sShots.size() && now >= sShots[sShotNext];
    if (*shotFrame) {
        while (sShotNext < sShots.size() && now >= sShots[sShotNext]) sShotNext++;
    }
    if (*stopFrame || *shotFrame) {
        Port_RequestCapture(now);
    }
}

// A CPU-drawn frame buffer (RGBA5551, N64 byte order, 320 wide): drawn to the screen with a copy-mode display list.
extern "C" bool Port_LastFrameFilledWide(void); // interpreter.cpp

// Whether every pixel of a CPU-drawn 320x240 frame buffer has the same color (the white or black frames the game
// shows between screens); with the VI repeating the first line, only that line counts
static bool CpuFrameIsOneColor(const void* fb, bool repeatLine) {
    const uint16_t* p = (const uint16_t*)fb;
    for (int i = 1; i < 320 * (repeatLine ? 1 : 240); i++) {
        if (p[i] != p[0]) {
            return false;
        }
    }
    return true;
}

static void PresentCpuFrame(void* fb, bool black, float xscale, bool repeatLine) {
    static Gfx dl[2048];
    static uint16_t zero[320 * 6];
    static uint16_t line[320 * 6];
    const int width = 320, rows = 240, strip = 6;
    int srcW = (int)(width * xscale + 0.5f);
    Gfx* g = dl;
    gDPPipeSync(g++);
    gDPSetColorImage(g++, G_IM_FMT_RGBA, G_IM_SIZ_16b, width, fb);
    gDPSetScissor(g++, G_SC_NON_INTERLACE, 0, 0, width, rows);
    gDPSetCycleType(g++, G_CYC_1CYCLE);
    gDPSetRenderMode(g++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    gDPSetCombineMode(g++, G_CC_DECALRGBA, G_CC_DECALRGBA);
    gDPSetTexturePersp(g++, G_TP_NONE);
    gDPSetTextureFilter(g++, G_TF_POINT);
    gDPSetTextureLUT(g++, G_TT_NONE);
    // A single-color frame after a frame that filled a widescreen picture (a widened menu backdrop) is drawn as one
    // rectangle of that color, which the renderer widens to the screen edges (a backdrop constant horizontally):
    // shown 4:3, its black sides flickered between the widescreen frames before and after it
    const bool wideFill = Port_LastFrameFilledWide() && (black || CpuFrameIsOneColor(fb, repeatLine));
    static const bool sTraceVi = getenv("PORT_TRACE_VI") != nullptr;
    if (sTraceVi) fprintf(stderr, "[vi] wide fill %d (last frame wide %d, one color %d, repeat %d)\n", (int)wideFill,
                                         (int)Port_LastFrameFilledWide(), (int)CpuFrameIsOneColor(fb, repeatLine), (int)repeatLine);
    if (wideFill) {
        gDPLoadTextureTile(g++, black ? zero : (const uint16_t*)fb, G_IM_FMT_RGBA, G_IM_SIZ_16b, width, strip, 0, 0,
                           width - 1, strip - 1, 0, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP,
                           G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
        gSPTextureRectangle(g++, 0, 0, width << 2, rows << 2, G_TX_RENDERTILE, 0, 0, 0, 0);
    }
    for (int y = 0; y < rows && !wideFill; y += strip) {
        const uint16_t* src = black ? zero : (const uint16_t*)fb + y * width;
        if (!black && repeatLine) { // every line is the buffer's first line
            for (int r = 0; r < strip; r++) memcpy(line + r * width, fb, width * sizeof(uint16_t));
            src = line;
        }
        gDPLoadTextureTile(g++, src, G_IM_FMT_RGBA, G_IM_SIZ_16b, width, strip, 0, 0, width - 1, strip - 1, 0,
                           G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                           G_TX_NOLOD);
        // osViSetXScale < 1: the VI shows the first width*scale columns stretched over the screen
        gSPTextureRectangle(g++, 0, y << 2, width << 2, (y + strip) << 2, G_TX_RENDERTILE, 0, 0,
                            (int)(1024.0f * srcW / width), 1 << 10);
    }
    gDPFullSync(g++);
    gSPEndDisplayList(g++);
    Port::CancelInterpolation();
    Port::RunFrame(dl);
}

// Runs on the thread that owns the window: executes queued RSP tasks and signals completion.
static bool gViCurrentIsCpu = false;  // the frame buffer on screen was drawn by the CPU (presented from memory)
static uint64_t gViCurrentHash = 0;    // its pixels when last presented
static uint64_t gViRescanTick = ~0ull; // the retrace it was last checked for in-place changes
static bool gViCurrentBlack = false;   // osViBlack when it was last presented
static uint64_t HashFrame(const void* fb) {
    uint64_t h = 1469598103934665603ull;
    const uint64_t* p = (const uint64_t*)fb;
    for (int i = 0; i < 320 * 240 * 2 / 8; i++) h = (h ^ p[i]) * 1099511628211ull;
    return h;
}
static void TryPresentCpuFrame() {
    void* fb = nullptr;
    void* rescan = nullptr;
    bool black;
    bool repeatLine;
    float xscale;
    {
        std::lock_guard<std::mutex> g(gSwapLock);
        std::lock_guard<std::mutex> t(gTaskLock);
        // only when no graphics task is waiting (its frame may be the one being swapped)
        bool gfxQueued = false;
        for (OSTask* q : gTasks) {
            gfxQueued |= q->t.type == M_GFXTASK;
        }
        if (gViPending != nullptr && !gfxQueued) {
            fb = gViPending;
            gViCurrent = fb;
            gViPending = nullptr;
            gSwapDone.notify_all();
        } else if (gViPending == nullptr && !gfxQueued && gViCurrent != nullptr && gViCurrentIsCpu && !gViRepeatLine &&
                   gTick.load() != gViRescanTick) {
            // The VI scans the current frame buffer out every retrace: a CPU-drawn picture changed in place without a
            // new swap is shown too (the GB Player's 「よみこみちゅうです」 copy screen animates its buffer while
            // osViBlack(0) shows it). Checked once per retrace, presented only when the pixels changed.
            gViRescanTick = gTick.load();
            if (HashFrame(gViCurrent) != gViCurrentHash || gViBlack != gViCurrentBlack) {
                rescan = gViCurrent;
            }
        }
        black = gViBlack;
        repeatLine = gViRepeatLine;
        xscale = gViXScale;
    }
    if (fb != nullptr) {
        uint64_t stamp = Port_GpuDrawStamp(fb);
        auto last = gViStampAtLastSwap.find(fb);
        // the RDP did not render this frame buffer since it was last shown: a CPU-drawn frame
        static const bool sTraceVi = getenv("PORT_TRACE_VI") != nullptr;
        if (sTraceVi) fprintf(stderr, "[vi] swap %p stamp %llu last %lld frame %llu\n", fb, (unsigned long long)stamp,
                              last != gViStampAtLastSwap.end() ? (long long)last->second : -1LL, (unsigned long long)gTick.load());
        if (stamp == 0 || (last != gViStampAtLastSwap.end() && last->second == stamp)) {
            bool stopFrame, shotFrame;
            CheckCapture(&stopFrame, &shotFrame);
            if (sTraceVi) fprintf(stderr, "[vi] CPU present %p black %d frame %llu\n", fb, (int)black, (unsigned long long)gTick.load());
            if (sTraceVi) { // non-zero 16-bit pixels of the first 16 rows (320 wide) and in the whole buffer
                const uint16_t* p = (const uint16_t*)fb;
                int nz = 0, nzTop = 0;
                for (int i = 0; i < 320 * 240; i++) if (p[i]) { nz++; if (i < 320 * 16) nzTop++; }
                fprintf(stderr, "[vi]   nonzero %d (top16 rows %d); first:", nz, nzTop);
                for (int i = 0, k = 0; i < 320 * 240 && k < 12; i++) if (p[i]) { fprintf(stderr, " %d:%04x", i, p[i]); k++; }
                fputc('\n', stderr);
            }
            PresentCpuFrame(fb, black, xscale, repeatLine);
            gViCurrentIsCpu = !repeatLine; // (a repeat-line buffer is one line: never rescanned)
            gViCurrentHash = repeatLine ? 0 : HashFrame(fb);
            gViCurrentBlack = black;
            if (stopFrame) {
                fprintf(stderr, "[stop] reached frame %llu\n", (unsigned long long)gTick.load());
                Port_InputFinish();
                fflush(stderr);
                _exit(0);
            }
        }
        else {
            gViCurrentIsCpu = false;
        }
        gViStampAtLastSwap[fb] = Port_GpuDrawStamp(fb);
    } else if (rescan != nullptr && Port_GpuDrawStamp(rescan) == gViStampAtLastSwap[rescan]) {
        bool stopFrame, shotFrame;
        CheckCapture(&stopFrame, &shotFrame);
        PresentCpuFrame(rescan, black, xscale, repeatLine);
        gViCurrentHash = HashFrame(rescan);
        gViCurrentBlack = black;
        gViStampAtLastSwap[rescan] = Port_GpuDrawStamp(rescan); // (presenting draws into it too)
        if (stopFrame) {
            fprintf(stderr, "[stop] reached frame %llu\n", (unsigned long long)gTick.load());
            Port_InputFinish();
            fflush(stderr);
            _exit(0);
        }
    }
}

// At normal speed, while game time lags behind real time by more than a retrace (the host took too long to draw), a
// game frame is not drawn, only tracked (its state changes still happen, and a frame that renders to a texture or
// draws over the previous picture with a changed amount of drawing is drawn after all, as when running fast), so that
// the game catches up and keeps producing sound at the real rate. At most 2 frames in a row are skipped.
// The launcher's Graphics panel switches it (gPort.FrameSkip, default on); PORT_NO_FRAME_SKIP=1 turns it off.
// PORT_DEBUG_FRAME_SKIP=<from>-<to>[,<from>-<to>...] (test): the game counts as behind on these retraces and on no
// others, at any speed: a slow computer falls behind at random, so what it loses is lost at the same place in each run.
static bool WantSkipWhileBehind() {
    static const char* const sDebug = getenv("PORT_DEBUG_FRAME_SKIP");
    if (sDebug != nullptr) {
        const unsigned long long tick = gTick.load();
        for (const char* p = sDebug; p != nullptr; p = strchr(p, ',')) {
            if (*p == ',') p++;
            unsigned long long from = 0, to = 0;
            if (sscanf(p, "%llu-%llu", &from, &to) == 2 && tick >= from && tick <= to) return true;
        }
        return false;
    }
    static const bool sOff = getenv("PORT_NO_FRAME_SKIP") != nullptr && atoi(getenv("PORT_NO_FRAME_SKIP")) != 0;
    if (sOff || Port_Speed() != 1.0 || !Port_Lockstep() || CVarGetInteger("gPort.FrameSkip", 1) == 0) return false;
    constexpr int64_t kSkipLagNs = 16666667;
    return gClockLagNs.load() > kSkipLagNs;
}

// counts a game frame: drawn, or skipped to catch up (PORT_TRACE_PACING=1 reports them every 600 retraces)
static void NoteGameFrame(bool skipped) {
    static uint64_t sSkipped = 0, sDrawn = 0, sLastReport = 0;
    (skipped ? sSkipped : sDrawn)++;
    if (Port_PacingTrace() && gTick.load() >= sLastReport + 600) {
        if (sSkipped > 0) {
            fprintf(stderr, "[pace] last %llu retraces: %llu game frames drawn, %llu skipped to catch up (lag now %.1f ms)\n",
                    (unsigned long long)(gTick.load() - sLastReport), (unsigned long long)sDrawn,
                    (unsigned long long)sSkipped, gClockLagNs.load() / 1e6);
        }
        sSkipped = sDrawn = 0;
        sLastReport = gTick.load();
    }
}

void Port::PumpRspTasks() {
    TryPresentCpuFrame();
    for (;;) {
        OSTask* t = nullptr;
        {
            std::lock_guard<std::mutex> g(gTaskLock);
            if (gTasks.empty()) {
                break;
            }
            t = gTasks.front();
            gTasks.pop_front();
        }
        static const bool sTracePacing = getenv("PORT_TRACE_PACING") != nullptr;
        auto taskStart = std::chrono::steady_clock::now();
        if (t->t.type == M_GFXTASK) {
            static uint64_t gfxCount = 0;
            bool stopFrame, shotFrame;
            CheckCapture(&stopFrame, &shotFrame);
            // (Port_XcheckWantDraw: the battle cross-check is capturing a move animation, src/port/xcheck.cpp)
            constexpr int kMaxSkipsInRow = 2;
            static int sSkipsInRow = 0;
            const bool regular = (gfxCount++ % Port_RenderEvery()) == 0;
            const bool catchUp = regular && sSkipsInRow < kMaxSkipsInRow && WantSkipWhileBehind();
            bool skipped = false;
            bool mustDraw = false;
            {
                std::lock_guard<std::mutex> g(gTaskLock);
                auto it = std::find(gMustDrawTasks.begin(), gMustDrawTasks.end(), t);
                if (it != gMustDrawTasks.end()) {
                    gMustDrawTasks.erase(it);
                    mustDraw = true;
                }
            }
            if (Port::NoRender()) {
                // no picture to show: RunFrame walks the frame for the state later ones need and draws it only if it
                // renders into an off-screen target, which the game reads back (Engine.cpp, RunFrameWith)
                Port::CancelInterpolation();
                Port::RunFrame(t->t.data_ptr);
            } else if ((regular && !catchUp) || stopFrame || shotFrame || mustDraw || Port_XcheckWantDraw()) {
                Port::RunGameFrame(t->t.data_ptr, stopFrame || shotFrame); // (interp.cpp: in-between frames)
            } else if (Port::TrackFrame(t->t.data_ptr)) { // not drawn, but its state changes must still happen
                Port::CancelInterpolation();
                Port::RunFrame(t->t.data_ptr);                  // renders to a texture: draw it after all
            } else {
                skipped = true;
            }
            if (regular) {
                sSkipsInRow = catchUp && skipped ? sSkipsInRow + 1 : 0;
                NoteGameFrame(catchUp && skipped);
            }
            if (stopFrame) {
                fprintf(stderr, "[stop] reached frame %llu\n", (unsigned long long)gTick.load());
                Port_InputFinish();
                fflush(stderr);
                _exit(0);
            }
            port_PostEvent(OS_EVENT_DP);
        }
        if (t->t.type == 4) { // M_NJPEGTASK: JPEG decode microcode, emulated on the host
            Port_RunJpegTask(t->t.data_ptr);
        }
        if (t->t.type == M_AUDTASK) { // audio microcode, emulated on the host (audio_hle.cpp)
            Port_RunAudioTask(t->t.data_ptr, (uint32_t)t->t.data_size);
        }
        if (sTracePacing) { // PORT_TRACE_PACING=1: RSP tasks that took long on the window thread
            double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - taskStart).count();
            // per retrace and task type: many short tasks add up too (a scene's JPEG backgrounds)
            static uint64_t sumTick = 0;
            static double sumMs[8] = {};
            static int sumCount[8] = {};
            uint64_t tick = gTick.load();
            if (tick != sumTick) {
                for (int k = 0; k < 8; k++) {
                    if (sumMs[k] > 30 || sumCount[k] > 20) {
                        fprintf(stderr, "[task] frame %llu: %d tasks of type %d took %.1f ms\n",
                                (unsigned long long)sumTick, sumCount[k], k, sumMs[k]);
                    }
                    sumMs[k] = 0;
                    sumCount[k] = 0;
                }
                sumTick = tick;
            }
            int k = (int)std::min<uint32_t>(t->t.type, 7);
            sumMs[k] += ms;
            sumCount[k]++;
        }
        // The completion is posted before the task counts as processed: in between, the lockstep clock saw the game
        // idle with all tasks drained and could deliver the next retrace first (runs then depended on host speed).
        port_PostEvent(OS_EVENT_SP);
        {
            std::lock_guard<std::mutex> g(gTaskLock);
            gTasksProcessed++;
        }
        gTaskDoneCv.notify_all();
        NotifyMaybeIdle();
    }
    TryPresentCpuFrame(); // a frame buffer swapped while the tasks above ran
}

bool Port::WaitForRspTasks(std::chrono::milliseconds timeout) {
    std::unique_lock<std::mutex> g(gTaskLock);
    return gTaskQueuedCv.wait_for(g, timeout, [] { return !gTasks.empty() || gStop; }) && !gStop;
}

void Port::StopDevices() {
    gStop = true;
}

// ---- N64 address translation for the renderer -----------------------------------------------------------
// Display lists built by the game can reference data by segment address (0x0Nxxxxxx, resolved through the
// segment table the game sets up each frame) or by fragment link address (0x8Nxxxxxx -> where that fragment's
// data image was loaded). Fast3D calls this for every address below 4 GB.
extern "C" uintptr_t Memmap_GetSegmentVaddr(uintptr_t mask);
extern "C" uintptr_t Memmap_GetFragmentVaddr(void* addr);

extern "C" void* Port_VResolve(uintptr_t addr);
extern "C" void* Port_ResolveN64Address(uintptr_t addr) {
    uintptr_t r = addr;
    if ((addr >> 28) == 0) {
        r = Memmap_GetSegmentVaddr(addr);
    } else if (addr >= 0x81000000 && addr < 0x90000000) {
        r = Memmap_GetFragmentVaddr((void*)addr);
    } else if (addr >= 0x30000000 && addr < 0x50000000) {
        void* v = Port_VResolve(addr); // pseudo address of a relocated data blob (model textures)
        return v;
    }
    return (r == addr) ? nullptr : (void*)r; // unresolved (< 4 GB can never be a host pointer) // unresolvable segment address: let Fast3D skip it
}


// C access to the cartridge image for the data lifter (src/port/data_lift.c)
extern "C" const uint8_t* Port_RomBytes(void) {
    return gRom.empty() ? nullptr : gRom.data();
}

extern "C" size_t Port_RomLength(void) {
    return gRom.size();
}

// The low half of the big-endian ROM word at `offset`, for the fragments' anti-piracy reads of the cartridge bus
// (PI_DOM1_ADDR2 + offset & 0xFFFF); 0 when there is no ROM or the word is past its end.
extern "C" uint32_t Port_ReadCartHalfLow(uint32_t offset) {
    const uint8_t* rom = Port_RomBytes();
    return (rom != nullptr && (size_t)offset + 4 <= Port_RomLength()) ? ((rom[offset + 2] << 8) | rom[offset + 3]) : 0;
}
