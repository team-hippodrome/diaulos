// ares_ref — headless ares (N64 core + paraLLEl-RDP) driver that produces reference frames for the port.
//
// Boot logic (paks, CIC detection, power-on) follows michiiik/N64Recomp ares-bridge/src/ares_core_glue.cpp.
// Adds what the bridge does not have yet: scripted controller input, VI frame capture and save states.
//
// Usage: ARES_REF_FIRMWARE=<ares>/mia/Firmware/Nintendo\ 64 ares_ref <rom.z64> <script> [--load state.bin]
// Script lines (frames are emulated VI frames, counted from boot or from the loaded state):
//   hold <from> <to> <BUTTONS> [pad]   hold buttons on controller pad (1-4, default 1) (A, B, Z, START, L, R, UP, DOWN, LEFT, RIGHT, CU, CD, CL, CR; joined
//                                with +) for frames from..to inclusive
//   tap <frame> <BUTTONS>         hold for 2 frames
//   shot <frame> <file.ppm>       save the picture shown at that frame
//   every <n> <dir>               save a picture every n frames as <dir>/f_<frame>.ppm (for finding a moment)
//   window <from> <to> <dir>      save every frame from..to as <dir>/f_<frame>.ppm (tools/screen_diff: the frames
//                                 around a checkpoint, so a few frames of timing drift do not count as a difference)
//   save <frame> <state.bin>      save the emulator state
//   dump <frame> <file>           write RDRAM (8 MB, big-endian byte order) to a file
//   fill <from> <to> <addr> <bytes> <u16 hex>   before each of those frames, fill RDRAM [addr, addr+bytes) with a
//                                halfword (experiments: what does the RDP read from there?)
//   sync <frame> <event>          a sync point: from that frame on, the frames above wait until the game reaches
//                                 the event ("cmd": a battle command phase starts; "move": a move's presentation starts, after its message),
//                                 as the port's PORT_SYNC (tools/screen_diff sync:<event>; the xcheck section below)
//   end <frame>                   stop
// Environment: ARES_REF_SRAM / ARES_REF_SRAM_OUT (Stadium Zero's 32 KiB SRAM in / out, N64 byte order, the same bytes
// as the port's saves/stadium.sra), ARES_REF_GBROM / ARES_REF_GBSAV / ARES_REF_GBSAV_OUT / ARES_REF_GBBOARD
// (Transfer Pak cartridge in controller 1; needs ares built with the Game Boy core), ARES_REF_GBROM2 / ARES_REF_GBSAV2 /
// ARES_REF_GBSAV2_OUT / ARES_REF_GBBOARD2 (a second Transfer Pak cartridge in controller 2: two-cart trade, etc.; needs
// ares-multi-transfer-pak.patch, which build.sh applies), ARES_REF_WAV=<file> (the N64 audio output (AI),
// resampled to 48 kHz, as raw signed 16-bit stereo little-endian PCM), ARES_REF_XCHECK_RNG=<seed> and
// ARES_REF_XCHECK=<file>, ARES_REF_MOVES1/2, ARES_REF_HIT, ARES_REF_PEEK (the xcheck section below).
// Pictures are what ares's VI shows (normally 640x480 for Zero's 320x240 frame buffers at "Quality SD").
#include <ares/ares.hpp>
#include <n64/n64.hpp>
#include <nall/main.hpp>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <algorithm>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

using namespace ares;

namespace {

// ---- boot helpers (from ares-bridge) ----
uint64_t ipl2checksum(uint32_t seed, const uint8_t* rom) {
    auto rotl = [](uint32_t v, uint32_t s) -> uint32_t { return (v << s) | (v >> ((-s) & 31)); };
    auto rotr = [](uint32_t v, uint32_t s) -> uint32_t { return (v >> s) | (v << ((-s) & 31)); };
    auto csum = [](uint32_t a0, uint32_t a1, uint32_t a2) -> uint32_t {
        if (a1 == 0) a1 = a2;
        uint64_t prod = (uint64_t)a0 * a1;
        uint32_t diff = (uint32_t)(prod >> 32) - (uint32_t)prod;
        return diff ? diff : a0;
    };
    size_t cursor = 0;
    auto readm = [&]() -> uint32_t {
        uint32_t v = rom[cursor] << 24 | rom[cursor + 1] << 16 | rom[cursor + 2] << 8 | rom[cursor + 3];
        cursor += 4;
        return v;
    };
    uint32_t init = 0x6c078965 * (seed & 0xff) + 1;
    uint32_t data = readm();
    init ^= data;
    uint32_t state[16];
    for (auto& s : state) s = init;
    uint32_t dataNext = data, dataLast, loop = 0;
    while (true) {
        loop++;
        dataLast = data;
        data = dataNext;
        state[0] += csum(1007 - loop, data, loop);
        state[1] = csum(state[1], data, loop);
        state[2] ^= data;
        state[3] += csum(data + 5, 0x6c078965, loop);
        state[9] = (dataLast < data) ? csum(state[9], data, loop) : state[9] + data;
        state[4] += rotr(data, dataLast & 0x1f);
        state[7] = csum(state[7], rotl(data, dataLast & 0x1f), loop);
        state[6] = (data < state[6]) ? (state[3] + state[6]) ^ (data + loop) : (state[4] + data) ^ state[6];
        state[5] += rotl(data, dataLast >> 27);
        state[8] = csum(state[8], rotr(data, dataLast >> 27), loop);
        if (loop == 1008) break;
        dataNext = readm();
        state[15] = csum(csum(state[15], rotl(data, dataLast >> 27), loop), rotl(dataNext, data >> 27), loop);
        state[14] = csum(csum(state[14], rotr(data, dataLast & 0x1f), loop), rotr(dataNext, data & 0x1f), loop);
        state[13] += rotr(data, data & 0x1f) + rotr(dataNext, dataNext & 0x1f);
        state[10] = csum(state[10] + data, dataNext, loop);
        state[11] = csum(state[11] ^ data, dataNext, loop);
        state[12] += state[8] ^ data;
    }
    uint32_t buf[4];
    for (auto& b : buf) b = state[0];
    for (loop = 0; loop < 16; loop++) {
        uint32_t d = state[loop];
        uint32_t tmp = buf[0] + rotr(d, d & 0x1f);
        buf[0] = tmp;
        buf[1] = d < tmp ? buf[1] + d : csum(buf[1], d, loop);
        uint32_t tb = (d & 2) >> 1, t2 = d & 1;
        buf[2] = tb == t2 ? buf[2] + d : csum(buf[2], d, loop);
        buf[3] = t2 == 1 ? buf[3] ^ d : csum(buf[3], d, loop);
    }
    uint64_t checksum = (uint64_t)csum(buf[0], buf[1], 16) << 32;
    checksum |= buf[3] ^ buf[2];
    return checksum & 0xffffffffffffull;
}

std::string detectCic(const uint8_t* ipl3) {
    switch (ipl2checksum(0x3f, ipl3)) {
        case 0x45cc73ee317aull: return "CIC-NUS-6101";
        case 0x44160ec5d9afull: return "CIC-NUS-7102";
        case 0xa536c0f1d859ull: return "CIC-NUS-6102";
    }
    if (ipl2checksum(0x78, ipl3) == 0x586fd4709867ull) return "CIC-NUS-6103";
    if (ipl2checksum(0x91, ipl3) == 0x8618a45bc2d3ull) return "CIC-NUS-6105";
    if (ipl2checksum(0x85, ipl3) == 0x2bbad4e6eb74ull) return "CIC-NUS-6106";
    return "CIC-NUS-6102";
}

// ---- input / video ----
std::atomic<uint32_t> gButtons[4]{}; // per controller port
enum : uint32_t { bA = 1, bB = 2, bZ = 4, bSTART = 8, bL = 16, bR = 32, bUP = 64, bDOWN = 128, bLEFT = 256,
                  bRIGHT = 512, bCU = 1024, bCD = 2048, bCL = 4096, bCR = 8192 };
const std::map<std::string, uint32_t> kButtonNames = {
    { "A", bA }, { "B", bB }, { "Z", bZ }, { "START", bSTART }, { "L", bL }, { "R", bR }, { "UP", bUP },
    { "DOWN", bDOWN }, { "LEFT", bLEFT }, { "RIGHT", bRIGHT }, { "CU", bCU }, { "CD", bCD }, { "CL", bCL },
    { "CR", bCR } };
const std::map<std::string, uint32_t> kNodeNames = {
    { "A", bA }, { "B", bB }, { "Z", bZ }, { "Start", bSTART }, { "L", bL }, { "R", bR }, { "Up", bUP },
    { "Down", bDOWN }, { "Left", bLEFT }, { "Right", bRIGHT }, { "C-Up", bCU }, { "C-Down", bCD },
    { "C-Left", bCL }, { "C-Right", bCR } };

std::mutex gVideoMutex;
std::vector<uint32_t> gPicture;
uint32_t gPicW = 0, gPicH = 0;
std::atomic<uint64_t> gPictures{ 0 };

struct RefPlatform : ares::Platform {
    std::shared_ptr<vfs::directory> systemPak, cartridgePak, gbPak[2]; // gbPak[i]: the Transfer Pak in controller i+1
    auto pak(Node::Object node) -> std::shared_ptr<vfs::directory> override {
        if (!node) return {};
        string name = node->name();
        if (name == "Nintendo 64") return systemPak;
        if (name == "Game Boy Cartridge" || name == "Game Boy Color Cartridge") {
            // which controller port the cartridge's Transfer Pak hangs off
            for (Node::Object up = node; up; up = up->parent().lock()) {
                if (up->name() == "Controller Port 2") return gbPak[1];
            }
            return gbPak[0];
        }
        if (name.endsWith("Cartridge")) return cartridgePak;
        return {};
    }
    auto status(string_view message) -> void override { fprintf(stderr, "[ares] %s\n", string{ message }.data()); }
    auto video(Node::Video::Screen, const u32* data, u32 pitch, u32 width, u32 height) -> void override {
        std::lock_guard<std::mutex> lock(gVideoMutex);
        gPicture.resize((size_t)width * height);
        for (u32 y = 0; y < height; y++) {
            memcpy(&gPicture[(size_t)y * width], (const uint8_t*)data + (size_t)y * pitch, width * 4);
        }
        gPicW = width;
        gPicH = height;
        gPictures++;
    }
    FILE* wav = nullptr;
    uint64_t wavFrames = 0;
    auto audio(Node::Audio::Stream stream) -> void override {
        // the N64 has one stream (AI); drain it whenever samples are pending
        while (stream->pending()) {
            f64 s[2] = { 0, 0 };
            stream->read(s);
            if (!wav) continue;
            int16_t out[2];
            for (int c = 0; c < 2; c++) {
                f64 v = s[c] * 32767.0;
                out[c] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
            }
            fwrite(out, 2, 2, wav);
            wavFrames++;
        }
    }
    auto input(Node::Input::Input node) -> void override {
        // controller ports 1-4's gamepads are driven (2-4 are plugged in with ARES_REF_PADS)
        if (auto button = node->cast<Node::Input::Button>()) {
            auto parent = node->parent().lock();
            auto port = parent ? parent->parent().lock() : nullptr;
            if (!port) return;
            std::string name = string{ port->name() }.data();
            if (name.size() != 17 || name.compare(0, 16, "Controller Port ") != 0 || name[16] < '1' || name[16] > '4') return;
            auto it = kNodeNames.find(std::string{ string{ node->name() }.data() });
            button->setValue(it != kNodeNames.end() && (gButtons[name[16] - '1'].load() & it->second));
        } else if (auto axis = node->cast<Node::Input::Axis>()) {
            axis->setValue(0);
        }
    }
} gPlatform;

bool savePicture(const std::string& path) {
    std::lock_guard<std::mutex> lock(gVideoMutex);
    if (gPicture.empty()) return false;
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    fprintf(f, "P6\n%u %u\n255\n", gPicW, gPicH);
    for (uint32_t p : gPicture) {
        uint8_t rgb[3] = { (uint8_t)(p >> 16), (uint8_t)(p >> 8), (uint8_t)p };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    return true;
}

uint32_t parseButtons(const std::string& s) {
    uint32_t v = 0;
    std::stringstream ss(s);
    std::string tok;
    while (std::getline(ss, tok, '+')) {
        auto it = kButtonNames.find(tok);
        if (it == kButtonNames.end()) {
            fprintf(stderr, "unknown button '%s'\n", tok.c_str());
            exit(2);
        }
        v |= it->second;
    }
    return v;
}



// ---- battle cross-check hooks (needs ares-host-hooks.patch, see build.sh) ----
// Stadium 2's battle engine is fragment79 (battle_engine, link address 0x84100000, fragment id 0x31), relocated to
// wherever the pool put it, which Memmap_SetFragmentMap records in gFragments. Addresses: pokestadiumgs's
// linker_scripts/us/symbol_addrs_code.txt and the built ELF. The port does the same in src/port/xcheck.cpp.
//
// ARES_REF_XCHECK_RNG=<seed>: the battle's random numbers seeded alike on both sides. Its only entropy is the
//   osGetCount() that Battle_InitState stores as the seed of the battle's random byte buffer; with a seed that call
//   returns a splitmix64 value instead. The presentation draws from guRandom (particles) and from the resident LCG
//   Math_NextLcg (D_80124D50: camera presets); both restart at each battle's start and at each move's presentation,
//   so the effects draw the same numbers although the two games' timing differs. ARES_REF_XCHECK=<file> writes the
//   seeds ("R <function> <call> 0 <value> frame=<n>") and battle starts ("B frame=<n>").
// ARES_REF_MOVES1 / ARES_REF_MOVES2=<m1>,<m2>,<m3>,<m4>: every Pokémon of side 1 (1P) / side 2 gets these moves
//   (decimal move ids, 0 = none; PP 5 each) when the battle starts, before Battle_InitState copies the active rows
//   into the battle state: the move-animation tests (tools/move_anim) put the move under test on 1P and Splash on the COM.
// ARES_REF_SPECIES1 / ARES_REF_SPECIES2=<s1>,...,<s6>: side 1's / 2's party rows (in team order) become these species
//   (0 = unchanged; stats, moves and nickname stay), as the port's PORT_XCHECK_SPECIES1/2.
// ARES_REF_HIT=1: every move hits: the accuracy roll of the hit check (BattleRng_NextByte's result in BattleMove_CheckHitAccuracy) counts
//   as 0, the lowest roll (it is still drawn), as the port's PORT_XCHECK_HIT.
// ARES_REF_EFFECT=1: every move's side effect happens: the effect chance roll (BattleRng_NextByte's result in
//   BattleCommand_RollEffectChance) counts as 0, as the port's PORT_XCHECK_EFFECT.
// Sync events (script "sync <frame> <event>"): "cmd": the engine asks for 1P's action (Battle_GetTurnChoicePromptMode(0), about 100
//   frames before the command menu takes input); "move": a move's presentation starts ("<user> used <move>!",
//   BattleAnim_SetActorCallbackSet(actor, 2); its animation follows); "anim1": the same, when the user is 1P's Pokémon.
namespace xcheck {
constexpr u32 kFragmentTable = 0x800CC630;   // gFragments[240] {vaddr, size}
constexpr u32 kBattleId = 0x31, kLinkBase = 0x84100000;
constexpr u32 kCastRoll = 0x87F0EA40;        // func_87F0EA40 (fragment64): picks each seat's mini-game Pokémon
constexpr u32 kPartyRoll = 0x82600D38;       // RecordSelection_PrepareTwoParties (fragment20): Battle Now!'s random teams
constexpr u32 kGreetingRoll = 0x82601F90;    // RecordText_SelectAndMeasure (fragment20): the COM trainers' greetings
constexpr u32 kGreetingRoll2 = 0x82602E14;   // func_82602E14 (fragment20): the same after a battle
constexpr u32 kSetFragmentMap = 0x80002470;  // Memmap_SetFragmentMap(id, vaddr, size): main code
constexpr u32 kOsGetCount = 0x800799C0;      // osGetCount: main code
constexpr u32 kGuRandomSeed = 0x800A1430;    // guRandom's xseed (lui 0x800A / lw 0x1430 in guRandom)
constexpr u32 kGuRandomStart = 174823885;    // its initial value (ROM), as Port_GuRandomSeed
constexpr u32 kLcgState = 0x80124D50;        // Math_NextLcg's state (seeded by Math_SeedLcg)
constexpr u32 kInitState = 0x8413DE28;       // Battle_InitState(arg0, state): a battle starts
constexpr u32 kInitStateEnd = 0x8413E2EC;
constexpr u32 kCopyActiveRow = 0x8413D6D4;   // Battle_InitActiveMonFromParty(battle mon, party row): its first call in Battle_InitState
constexpr u32 kTeams = 0x841951F8;           // sBattleTeams[2]: each side's team (header 24 bytes, rows of 88 bytes)
constexpr u32 kMoveCommand = 0x841252D0;
constexpr u32 kAnimationRecord = 0x841146D4;
constexpr u32 kActiveRows = 0x84195200;
constexpr u32 kBattleRows = 0x84195208;
constexpr u32 kActingSide = 0x841951BC;
constexpr u32 kPresentationPacket = 0x84193DD0;
constexpr u32 kCameraProjection = 0x841114A8;
constexpr u32 kRenderCamera = 0x8003A4CC;
constexpr u32 kPerspectiveNode = 0x8003AA58;
constexpr u32 kSetCallbacks = 0x841125F4;   // BattleAnim_SetActorCallbackSet(actor, set): an actor's presentation callbacks for a
                                             // record; set 2 = "<user> used <move>!" on the user's actor, the move's
                                             // animation (set 4 attack, 9 stat change, ...) follows
constexpr u32 kSide1Actor = 0x84191208;      // sSide0BattleActor: 1P's battle actor (sSide1BattleActor: 2P's)
constexpr u32 kChooseAction = 0x84134098;    // Battle_GetTurnChoicePromptMode(side): the engine asks for a side's action (side 0:
                                             // the turn's presentation is over, the command menu comes up)
constexpr u32 kAccuracyRolled = 0x84128634;  // in BattleMove_CheckHitAccuracy (the hit check), just after jal BattleRng_NextByte (the
                                             // accuracy roll, in v0) and before it is compared with the accuracy
constexpr u32 kEffectRolled = 0x841300A8;    // in BattleCommand_RollEffectChance (the effect chance), just after jal
                                             // BattleRng_NextByte (the roll, in v0) and before it is compared with the chance
// [from, to) link addresses of osGetCount's callers to replace, in any fragment (fragment id = link address bits 20-27
// minus 0x10, as the game's Fragment_Load calls). The index is the stream key, as the port's Port_XcheckOsGetCount fn.
// The COM's pre-battle reseeds of the resident LCG: its team pick (fragment81 func_84302148) and its order and lead
// (fragment80 func_842033EC, which also draws guRandom: restarted first, as the port does).
struct Caller { u32 from, to; const char* name; };
const Caller kCallers[] = { { kInitState, kInitStateEnd, "Battle_InitState" },
                            { 0x842033EC, 0x84203440, "func_842033EC" },
                            { 0x84302148, 0x84302280, "func_84302148" },
                            { 0x8AB04210, 0x8AB04AE4, "func_8AB04210" } }; // Pokémon Quiz's setup (fragment45): its
                                                                             // question order's LCG seed
// Mini-games: callers that seed the resident LCG (Math_SeedLcg) from osGetTime(); with a seed, Math_SeedLcg gets a
// splitmix64 value instead (stream index 4 on, as the port's Port_XcheckOsGetCount fn). And both generators restart
// when a mini-game's own fragment (ids 0x50-0x5B, link 0x86000000-0x86BFFFFF) is mapped, as the port's
// Port_XcheckFragmentMapped.
constexpr u32 kLcgSeed = 0x80035700; // Math_SeedLcg(seed): main code
const Caller kSeedCallers[] = { { 0x87E01424, 0x87E015C0, "func_87E01424" },   // the Mini-Game Park select screen
                                { 0x86202AC4, 0x86202C14, "func_86202AC4" },   // Furret's Frolic
                                { 0x86405CB4, 0x86405E08, "func_86405CB4" },   // Rampage Rolling
                                { 0x81C0034C, 0x81C00408, "MysteryGift_TryPrepareSelections" } }; // Mystery Gift's gift
                                // roll (fragment88): seeds the LCG from osGetCount() (stream 7)
constexpr u32 kSeedStream0 = 4;
// Credits_RandomRange(n) (fragment29, link 0x88000E54: Mystery Gift's own item and replies, the Lab) returns
// (osGetCount() + guRandom()) / 10 % n: with a seed it returns a value of stream 8 modulo n instead, as the port's
// Port_XcheckRandomRange.
// The girl's blinking and talking (func_88B01FE0, fragment40) draw from stream 9: how many draws they make follows
// the frame timing, which would shift the draws for her item and replies.
constexpr u32 kRandomRange = 0x88000E54;
constexpr u32 kRandomRangeStream = 8;
constexpr u32 kGiftFace = 0x88B01FE0, kGiftFaceEnd = 0x88B038E8;

// ARES_REF_RETRACES=<file>: the console's timing in mini-games, for the port to replay (its PORT_RETRACES,
// src/port/xcheck.c). func_80002014 returns how many retraces (VI frames) the last game frame took (the byte at
// 0x800AB46B): 2 normally, more when a frame ran late; the game scales its animations and timers by it
// (func_80008970). Loading a mini-game also takes the console ~40 frames' time that the port does not need. Both shift
// which game frame an input or a picture lands on. The file gets a line "G <id>" for each mini-game fragment mapped
// (and for the battle engine, fragment79: the console lags in heavy move animations too), then one
// "<retraces>,<route frames since the last call (since the mapping for the first)>" item per func_80002014 call. Route
// frames, as the port counts them: frames spent waiting at a sync point (sync:cmd in battles) do not count.
constexpr u32 kRetraces = 0x80002014;     // func_80002014: main code
constexpr u32 kRetracesByte = 0x800AB46B; // what it returns (lbu)
FILE* gRetraces = nullptr;
u64 gRetracesLast = 0; // the route frame of the last func_80002014 call (or of the mapping)

// ---- sync points (script "sync <frame> <event>", tools/screen_diff sync:<event>) ----
// The script's frames are route frames: they follow VI frames, except that at each sync point's frame they wait until
// the game reaches that event, so input and pictures after it line up with the game whatever its speed before (the
// N64 slows down in battle effects, the port does not). The port does the same (PORT_SYNC, src/port/os_devices.cpp).
// ARES_REF_SYNC_LOG=<file>: one line per sync point: "sync <n> <event> <frame> waited <VI frames>".
struct SyncPoint { u64 at; std::string event; };
std::vector<SyncPoint> gSync;
size_t gSyncNext = 0;
u64 gSyncLag = 0, gSyncWaitStart = 0;
bool gSyncSeen = false;
FILE* gSyncLog = nullptr;

bool gForce = false;
bool gHit = false; // ARES_REF_HIT
bool gEffect = false; // ARES_REF_EFFECT
u32 gSeed = 0, gBase = 0, gBaseSize = 0;
FILE* gOut = nullptr;
u64 gFrame = 0;
std::map<u32, u32> gCalls; // per function: calls since the battle started
int gHpPercent[2] = {-1, -1}, gStatus[2] = {-1, -1};
std::vector<u8> gMoves[2]; // ARES_REF_MOVES1 / ARES_REF_MOVES2
std::vector<u8> gSpecies[2]; // ARES_REF_SPECIES1 / ARES_REF_SPECIES2
bool gMovesDone = false;
bool gCamera = false;
bool gMesh = false;
bool gBeamTrace = false;
bool gLoadTrace = false;
bool gVisualTrace = false;
bool gReadyClock = false, gReadyClockArmed = false;
bool gMoveActive = false;
unsigned gPartyLogged = 0;
unsigned gVisualMove = 0, gVisualSide = 0, gVisualActorMask = 0;
bool gVisualBusy = false, gVisualEnded = false;
u32 gTerrainX = 0, gTerrainZ = 0;

auto& ram() { return Nintendo64::rdram.ram; }
u32 phys(u32 vaddr) { return vaddr & 0x1FFFFFFF; }
// a word as the CPU sees it: from its data cache when the line is there, else from RDRAM
u32 rd32(u32 vaddr) {
    u32 p = phys(vaddr) & ~3u;
    if (vaddr >= 0x80000000u && vaddr < 0xA0000000u) {
        auto& line = Nintendo64::cpu.dcache.line(vaddr);
        if (line.valid() && (line.tagKey & ~1u) == (p & ~0xFFFu)) return line.words[p >> 2 & 3];
    }
    if (p + 4 > ram().size) return 0;
    return ram().Nintendo64::Memory::Writable::read<Nintendo64::Word>(p);
}
u8 rd8(u32 vaddr) { return (u8)(rd32(vaddr & ~3u) >> ((3 - (vaddr & 3)) * 8)); }
// a byte as the CPU would store it: into its data cache line when the line is there, and into RDRAM
void wr8(u32 vaddr, u8 v) {
    u32 p = phys(vaddr) & ~3u, sh = (3 - (vaddr & 3)) * 8;
    if (p + 4 > ram().size) return;
    if (vaddr >= 0x80000000u && vaddr < 0xA0000000u) {
        auto& line = Nintendo64::cpu.dcache.line(vaddr);
        if (line.valid() && (line.tagKey & ~1u) == (p & ~0xFFFu)) {
            u32& w = line.words[p >> 2 & 3];
            w = (w & ~(0xFFu << sh)) | ((u32)v << sh);
        }
    }
    u32 w = ram().Nintendo64::Memory::Writable::read<Nintendo64::Word>(p);
    w = (w & ~(0xFFu << sh)) | ((u32)v << sh);
    ram().Nintendo64::Memory::Writable::write<Nintendo64::Word>(p, w);
}
void wr16(u32 vaddr, u16 v) { wr8(vaddr, (u8)(v >> 8)); wr8(vaddr + 1, (u8)v); }
void wr32(u32 vaddr, u32 v) { for (int i = 0; i < 4; i++) wr8(vaddr + i, (u8)(v >> (24 - 8 * i))); }
u32 rt(u32 link) { return gBase + (link - kLinkBase); } // link address -> runtime address
u32 rd32(u32 vaddr);
void invalidateActorAnimationStamps(u16 clock) {
    // Explicit fixture clock jumps must not alias cached render timestamps.
    // Preserve curve/event frames; only invalidate their update guards.
    for (unsigned side = 0; side < 2; ++side) {
        const u32 actor = rd32(rt(kSide1Actor) + 4 * side);
        if (actor) {
            wr16(actor + 0x52, (u16)(clock - 1));
            wr16(actor + 0x5E, (u16)(clock - 1));
        }
    }
}
// a link address in any fragment -> its runtime address (gFragments[id].vaddr; 0 when the fragment is not mapped)
u32 rtAny(u32 link) {
    u32 id = ((link & 0x0FF00000) >> 20) - 0x10, base = rd32(kFragmentTable + id * 8);
    return base ? base + (link & 0xFFFFF) : 0;
}

// splitmix64 of (seed, function, call index): identical in src/port/xcheck.cpp (StreamValue)
u32 streamValue(u32 seed, u32 key, u32 k) {
    u64 z = ((u64)seed << 32) ^ ((u64)key << 24) ^ k;
    z += 0x9E3779B97F4A7C15ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return (u32)(z ^ (z >> 31));
}
// the presentation's random numbers restart (a battle's or a move's start), as the port's Port_XcheckRestartEffects
void restartEffects() {
    wr32(kGuRandomSeed, kGuRandomStart);
    wr32(kLcgState, streamValue(gSeed, 0xFF, 0));
}

bool returnWith(u64 value) {
    auto& cpu = Nintendo64::cpu;
    cpu.ipu.r[2].u64 = value;
    cpu.pipeline.setPc(cpu.ipu.r[31].u64);
    return true;
}

// the route frame of VI frame <tick> (called once per frame, in order)
u64 routeFrame(u64 tick) {
    if (gSyncNext >= gSync.size()) return tick - gSyncLag;
    const SyncPoint& sp = gSync[gSyncNext];
    if (tick - gSyncLag <= sp.at) {
        gSyncWaitStart = tick;
        return tick - gSyncLag;
    }
    u64 waited = tick - gSyncWaitStart;
    if (gSyncSeen || waited > 6000) { // (a sync that never comes: go on after 100 s rather than hang)
        if (gSyncLog) {
            fprintf(gSyncLog, "sync %zu %s %llu waited %llu%s\n", gSyncNext, sp.event.c_str(), (unsigned long long)sp.at,
                    (unsigned long long)waited, gSyncSeen ? "" : " timeout");
            fflush(gSyncLog);
        }
        gSyncSeen = false;
        gSyncNext++;
        return tick - gSyncLag;
    }
    return tick - ++gSyncLag;
}

// the game reached a sync event: the next sync point, if it is waiting for this event, lets the route clock go on (one
// seen before the route clock gets there counts too: then it does not wait), as the port's Port_SyncEvent
void syncEvent(const char* name) {
    if (gSyncNext < gSync.size() && gSync[gSyncNext].event == name) gSyncSeen = true;
}

void place(u32 base, u32 size);
void unplace();

// ARES_REF_PEEK=<file> with ARES_REF_PEEK_AT="<link addr>[@<sp offset>...],...": each time the CPU reaches one of
// those addresses (battle-engine link addresses are relocated), one line "K <frame> <addr> ra=<ra> sp=<sp> a0..a3
// [<off>=<word at sp+off>...]" (when does a function run, what does it get). Link addresses in other fragments
// (0x81000000 and up, code and absolute data items) follow where their fragment is mapped. ARES_REF_PEEK_AT=@<file>: the list from a
// file (one per line); with ARES_REF_PEEK_CHANGED=1 a line is written only when the words differ from the last line's.
// ARES_REF_PEEK_FRAMES=<first>-<last> limits the lines to those route frames (for calls made many times a frame).
// Besides sp offsets, an item can be an absolute address (0x8xxxxxxx) or "a<off>": the word at a0 + off.
// Link addresses inside other fragments (mini-games: 0x86000000 ..) work too, as hooks and as absolute items: they are
// moved to where Memmap_SetFragmentMap maps the fragment (no hook and 0 for an item while it is not mapped).
FILE* gPeekLog = nullptr;
struct Peek { u32 link; std::vector<long long> offs; u32 at = 0; }; // at: runtime address of a fragment link address
const long long kPeekA0 = 1LL << 40;
std::vector<Peek> gPeeks;
bool gFragmentMapped = false;
bool gPeekChanged = false;
std::vector<u32> gPeekLast;
u64 gPeekFirst = 0, gPeekLastFrame = ~0ull;
bool inBattle(u32 link) { return link >= kLinkBase && link < kLinkBase + 0x100000; }
bool inFragment(u32 link) { return link >= 0x81000000 && link < 0x90000000 && !inBattle(link); }
u32 rtAny(u32 link);
void setHooks();
struct FragmentMap { u32 vaddr, size; };
std::map<u32, FragmentMap> gFragmentMaps; // fragment id -> where Memmap_SetFragmentMap last mapped it (dropped once
                                          // another fragment is mapped over it)
// where a fragment link address (0x81000000..) runs now, 0 while its fragment is not mapped
u32 fragmentAt(u32 link) {
    auto it = gFragmentMaps.find(((link & 0x0FF00000) >> 20) - 0x10);
    return it == gFragmentMaps.end() ? 0 : it->second.vaddr + (link & 0xFFFFF);
}
u32 peekAddress(const Peek& pk) { return inBattle(pk.link) ? rt(pk.link) : inFragment(pk.link) ? pk.at : pk.link; }
u32 peekWord(long long o, u32 sp) {
    if (o >= kPeekA0) return rd32((u32)Nintendo64::cpu.ipu.r[4].u64 + (s32)(o - kPeekA0));
    if (o >= 0x80000000LL && inFragment((u32)o)) {
        auto it = gFragmentMaps.find((((u32)o & 0x0FF00000) >> 20) - 0x10);
        return it == gFragmentMaps.end() ? 0 : rd32(it->second.vaddr + ((u32)o & 0xFFFFF));
    }
    if (o >= 0x80000000LL) return rd32((u32)o);
    return rd32(sp + (s32)o);
}
// a link address in another fragment -> where that fragment is mapped now (rtAny), else the link address itself
u32 linkAddress(u32 link) {
    if (inBattle(link)) return rt(link);
    if (inFragment(link)) { u32 a = rtAny(link); return a ? a : link; }
    return link;
}

// every Pokémon of both teams gets the moves of ARES_REF_MOVES1 / 2 (party row: moves at +2, PP at +24)
void applyMoves() {
    for (int side = 0; side < 2; side++) {
        if (gMoves[side].empty() && gSpecies[side].empty() && gHpPercent[side] < 0 && gStatus[side] < 0) continue;
        u32 team = rd32(rt(kTeams) + side * 4);
        u32 count = rd8(team + 7);
        for (u32 j = 0; j < count && j < 12; j++) {
            u32 row = team + 24 + j * 88;
            for (u32 m = 0; !gMoves[side].empty() && m < 4; m++) {
                u8 move = m < gMoves[side].size() ? gMoves[side][m] : 0;
                wr8(row + 2 + m, move);
                wr8(row + 24 + m, move ? 5 : 0);
            }
            if (gHpPercent[side] >= 1 && gHpPercent[side] <= 100) {
                unsigned maximum = ((unsigned)rd8(row + 0x28) << 8) | rd8(row + 0x29);
                unsigned hp = maximum * gHpPercent[side] / 100;
                if (maximum && !hp) hp = 1;
                wr16(row + 0x26, hp);
            }
            if (gStatus[side] >= 0 && gStatus[side] <= 255) wr8(row + 0x24, gStatus[side]);
            if (j < gSpecies[side].size() && gSpecies[side][j]) wr8(row, gSpecies[side][j]);
        }
        if (gOut) fprintf(gOut, "M side=%d team=%08x count=%u\n", side + 1, team, count);
    }
}

void logState(const char* event, unsigned side, unsigned move) {
    if (!gOut) return;
    fprintf(gOut, "S event=%s side=%u move=%u frame=%llu", event, side, move,
            (unsigned long long)(gFrame - gSyncLag));
    for (unsigned i = 0; i < 2; i++) {
        u32 row = rd32(rt(kActiveRows) + i * 4);
        if (!row) { fprintf(gOut, " p%u=none", i + 1); continue; }
        unsigned hp = ((unsigned)rd8(row + 0x26) << 8) | rd8(row + 0x27);
        unsigned maximum = ((unsigned)rd8(row + 0x28) << 8) | rd8(row + 0x29);
        fprintf(gOut, " p%u=%u,%u,%u,%u", i + 1, rd8(row), hp, maximum, rd8(row + 0x24));
        for (unsigned slot = 0; slot < 4; slot++) fprintf(gOut, ",%u", rd8(row + 2 + slot));
        for (unsigned slot = 0; slot < 4; slot++) fprintf(gOut, ",%u", rd8(row + 24 + slot));
    }
    fputc('\n', gOut);
    fprintf(gOut, "Q event=%s side=%u move=%u", event, side, move);
    for (unsigned i = 0; i < 2; i++) {
        u32 row = rd32(rt(kBattleRows) + i * 4);
        if (!row) { fprintf(gOut, " b%u=none", i + 1); continue; }
        fprintf(gOut, " b%u=%u,%u,%u", i + 1, rd8(row), rd8(row + 1), rd8(row + 2));
        for (unsigned slot = 5; slot < 13; slot++) fprintf(gOut, ",%u", rd8(row + slot));
        for (unsigned slot = 0x1E; slot < 0x25; slot++) fprintf(gOut, ",%u", rd8(row + slot));
        auto half = [&](unsigned slot) { return ((unsigned)rd8(row + slot) << 8) | rd8(row + slot + 1); };
        fprintf(gOut, ",%u", half(0x2C));
        for (unsigned slot = 0x32; slot < 0x46; slot += 2) fprintf(gOut, ",%u", half(slot));
        fprintf(gOut, " flags%u=", i + 1);
        for (unsigned slot = 0xD; slot <= 0x11; slot++) fprintf(gOut, "%s%u", slot == 0xD ? "" : ",", rd8(row + slot));
    }
    fputc('\n', gOut);
    fflush(gOut);
}

bool hook(u32 address) {
    auto& cpu = Nintendo64::cpu;
    if (gCamera && gOut && gBase) {
        if (address == rt(0x8415BB30)) {
            u32 matrix = cpu.ipu.r[17].u32, vertices = cpu.ipu.r[18].u32;
            fprintf(gOut, "WMTX frame=%llu", (unsigned long long)(gFrame - gSyncLag));
            for (unsigned i = 0; i < 16; i++) fprintf(gOut, " %08x", rd32(matrix + i * 4));
            fputc('\n', gOut);
            fprintf(gOut, "WQUAD frame=%llu", (unsigned long long)(gFrame - gSyncLag));
            for (unsigned i = 0; i < 4; i++) for (unsigned j = 0; j < 3; j++) fprintf(gOut, " %d", (short)((unsigned(rd8(vertices + i * 16 + j * 2)) << 8) | rd8(vertices + i * 16 + j * 2 + 1)));
            fputc('\n', gOut);
        } else if (address == rt(0x84159FA8)) {
            gTerrainX = cpu.fpu.r[12].u32; gTerrainZ = cpu.fpu.r[14].u32;
        } else if (address == rt(0x8415B704) || address == rt(0x8415B764)) {
            fprintf(gOut, "HGT frame=%llu sample=%u x=%08x z=%08x height=%08x\n", (unsigned long long)(gFrame - gSyncLag), address == rt(0x8415B704) ? 1u : 2u, gTerrainX, gTerrainZ, cpu.fpu.r[0].u32);
        }
    }
    if (gMesh && gOut && address == 0x8003BCB4) {
        u32 node = cpu.ipu.r[4].u32;
        unsigned id = (unsigned(rd8(node + 0x1A)) << 8) | rd8(node + 0x1B);
        {
            unsigned clock = (unsigned(rd8(0x80094904)) << 8) | rd8(0x80094905);
            fprintf(gOut, "MESH frame=%llu id=%u flags=%u anim=%u clock=%u", (unsigned long long)(gFrame - gSyncLag), id, rd8(node + 2), rd32(node + 0x48), clock);
            for (unsigned i = 0; i < 3; i++) fprintf(gOut, " r%u=%d", i, (short)((unsigned(rd8(node + 0x1E + i * 2)) << 8) | rd8(node + 0x1F + i * 2)));
            for (unsigned i = 0; i < 6; i++) fprintf(gOut, " f%u=%08x", i, rd32(node + 0x24 + i * 4));
            fputc('\n', gOut);
        }
    }
    if (address == kSetFragmentMap) {
        u32 id = cpu.ipu.r[4].u32, vaddr = cpu.ipu.r[5].u32, size = cpu.ipu.r[6].u32;
        bool remap = false;
        // fragments this one is loaded over are gone: a hook left at one of their addresses would fire in the new
        // code (a hook left from the select screen restarted the random numbers all through Streaming Stampede)
        for (auto it = gFragmentMaps.begin(); it != gFragmentMaps.end();) {
            if (it->first == id || (vaddr < it->second.vaddr + it->second.size && it->second.vaddr < vaddr + size)) {
                for (auto& pk : gPeeks)
                    if (inFragment(pk.link) && ((pk.link & 0x0FF00000) >> 20) - 0x10 == it->first) pk.at = 0;
                it = gFragmentMaps.erase(it);
                remap = true;
            } else {
                ++it;
            }
        }
        gFragmentMaps[id] = { vaddr, size };
        for (auto& pk : gPeeks)
            if (inFragment(pk.link) && ((pk.link & 0x0FF00000) >> 20) - 0x10 == id) pk.at = vaddr + (pk.link & 0xFFFFF), remap = true;
        if (gForce && id == ((kCastRoll & 0x0FF00000) >> 20) - 0x10) remap = true; // the mini-games' shared code: hook it
        if (remap && id != kBattleId) setHooks();
        if (id == kBattleId) place(vaddr, size);
        else if (gBase && vaddr < gBase + gBaseSize && gBase < vaddr + size) unplace(); // other code over the old place
        if ((gPeekLog || gForce) && id != kBattleId) { gFragmentMapped = true; } // (hooks re-armed after the map call returns)
        if (id >= 0x50 && id <= 0x5B) syncEvent("load"); // sync:load: a mini-game's fragment was mapped
        if (gRetraces && ((id >= 0x50 && id <= 0x5B) || id == kBattleId)) {
            fprintf(gRetraces, "\nG %u\n", id), fflush(gRetraces);
            gRetracesLast = gFrame - gSyncLag;
        }
        if (gForce && id >= 0x50 && id <= 0x5B) {
            restartEffects();
            if (gOut) fprintf(gOut, "G %u frame=%llu\n", id, (unsigned long long)gFrame), fflush(gOut);
        }
        return false;
    }
    if (gForce && address == linkAddress(kPartyRoll)) { // Battle Now!'s random teams are drawn (as Port_XcheckPartyRoll)
        restartEffects();
        if (gOut) fprintf(gOut, "P frame=%llu\n", (unsigned long long)gFrame), fflush(gOut);
        return false;
    }
    if (gForce && (address == linkAddress(kGreetingRoll) || address == linkAddress(kGreetingRoll2))) {
        restartEffects(); // the battle-prep greetings (and portraits) are drawn (as Port_XcheckGreetingRoll)
        if (gOut) fprintf(gOut, "G frame=%llu\n", (unsigned long long)gFrame), fflush(gOut);
        return false;
    }
    if (address == fragmentAt(kCastRoll)) { // the Mini-Game Park picks the cast (as Port_XcheckCastRoll)
        if (gForce) {
            restartEffects();
            if (gOut) fprintf(gOut, "C frame=%llu\n", (unsigned long long)gFrame), fflush(gOut);
        }
        return false;
    }
    if (gPeekLog && gFrame >= gPeekFirst && gFrame <= gPeekLastFrame) {
        for (auto& pk : gPeeks) {
            if (!address || address != peekAddress(pk)) continue;
            u32 sp = (u32)cpu.ipu.r[29].u64;
            u32 ra = (u32)cpu.ipu.r[31].u64;
            if (gPeekChanged) {
                std::vector<u32> now;
                for (long long o : pk.offs) now.push_back(peekWord(o, sp));
                if (now == gPeekLast) continue;
                gPeekLast = now;
            }
            if (ra >= gBase && ra < gBase + 0x100000) ra = ra - gBase + kLinkBase; // (battle engine: its link address)
            fprintf(gPeekLog, "K %llu %08x ra=%08x sp=%08x a0=%08x a1=%08x a2=%08x a3=%08x", (unsigned long long)gFrame,
                    pk.link, ra, sp, (u32)cpu.ipu.r[4].u64, (u32)cpu.ipu.r[5].u64,
                    (u32)cpu.ipu.r[6].u64, (u32)cpu.ipu.r[7].u64);
            for (long long o : pk.offs) {
                if (o >= kPeekA0) fprintf(gPeekLog, " a%lld=%08x", o - kPeekA0, peekWord(o, sp));
                else if (o >= 0x80000000LL) fprintf(gPeekLog, " %08llx=%08x", o, peekWord(o, sp));
                else fprintf(gPeekLog, " %lld=%08x", o, rd32(sp + (s32)o));
            }
            fputc('\n', gPeekLog);
            fflush(gPeekLog);
        }
    }
    if (gRetraces && address == kRetraces) {
        fprintf(gRetraces, "%u,%llu ", rd8(kRetracesByte), (unsigned long long)(gFrame - gSyncLag - gRetracesLast));
        fflush(gRetraces); // (ares_ref is stopped at the route's end)
        gRetracesLast = gFrame - gSyncLag;
        return false;
    }
    if (gForce && address && address == fragmentAt(kRandomRange)) { // Credits_RandomRange(n), as Port_XcheckRandomRange
        u32 n = cpu.ipu.r[4].u32, ra = cpu.ipu.r[31].u32, face = fragmentAt(kGiftFace);
        bool isFace = face && ra >= face && ra < face + (kGiftFaceEnd - kGiftFace);
        u32 key = (isFace ? 9 : kRandomRangeStream) << 16;
        if (n == 0) return returnWith(0); // (draws nothing)
        u32 k = gCalls[key]++;
        u32 v = streamValue(gSeed, key, k);
        if (gOut) fprintf(gOut, "R Credits_RandomRange%s %u 0 %u frame=%llu\n", isFace ? "_face" : "", k, v, (unsigned long long)gFrame), fflush(gOut);
        return returnWith(n ? v % n : 0);
    }
    if (gForce && address == kOsGetCount) {
        u32 ra = (u32)cpu.ipu.r[31].u64;
        for (u32 fn = 0; fn < sizeof kCallers / sizeof kCallers[0]; fn++) {
            u32 from = rtAny(kCallers[fn].from);
            if (!from || ra < from || ra >= from + (kCallers[fn].to - kCallers[fn].from)) continue;
            if (fn >= 1) restartEffects();
            u32 key = fn << 16, k = gCalls[key]++;
            u32 v = streamValue(gSeed, key, k);
            if (gOut) fprintf(gOut, "R %s %u 0 %u frame=%llu\n", kCallers[fn].name, k, v, (unsigned long long)gFrame), fflush(gOut);
            return returnWith((u64)(s64)(s32)v);
        }
        return false;
    }
    if (gForce && address == kLcgSeed) {
        u32 ra = (u32)cpu.ipu.r[31].u64;
        for (u32 i = 0; i < sizeof kSeedCallers / sizeof kSeedCallers[0]; i++) {
            u32 from = rtAny(kSeedCallers[i].from);
            if (!from || ra < from || ra >= from + (kSeedCallers[i].to - kSeedCallers[i].from)) continue;
            restartEffects();
            u32 key = (kSeedStream0 + i) << 16, k = gCalls[key]++;
            u32 v = streamValue(gSeed, key, k);
            if (gOut) fprintf(gOut, "R %s %u 0 %u frame=%llu\n", kSeedCallers[i].name, k, v, (unsigned long long)gFrame), fflush(gOut);
            if (strcmp(kSeedCallers[i].name, "func_87E01424") != 0) syncEvent("seed"); // a mini-game's own seed (not the menu's)
            cpu.ipu.r[4].u64 = (u64)(s64)(s32)v;
            return false;
        }
        return false;
    }
    if (!gBase) return false;
    if (gVisualTrace && gOut && gMoveActive && address == rt(0x84111BEC)) {
        const u32 actor = cpu.ipu.r[4].u32;
        unsigned side = actor == rd32(rt(kSide1Actor)) ? 1 : actor == rd32(rt(kSide1Actor) + 4) ? 2 : 0;
        if (side && gVisualMove && rd8(rd32(rt(kPresentationPacket)) + 8) == gVisualMove) {
            gVisualActorMask |= 1u << (side - 1);
        }
        if (side) fprintf(gOut, "VACTOR frame=%llu side=%u move=%u\n", (unsigned long long)(gFrame - gSyncLag), side, rd8(rd32(rt(kPresentationPacket)) + 8)), fflush(gOut);
        return false;
    }
    if (gVisualTrace && gOut && gMoveActive && address == rt(0x84105618)) {
        unsigned updateMask = 0, drawMask = 0, particles = 0, spawns = 0;
        for (unsigned i = 0; i < 8; ++i) {
            if (rd32(rt(0x841901C0) + 4 * i)) updateMask |= 1u << i;
            if (rd32(rt(0x841901E0) + 4 * i)) drawMask |= 1u << i;
        }
        const u32 pool = rd32(rt(0x8418C950)), spawnPool = rd32(rt(0x84190150));
        if (pool) for (unsigned i = 0; i < 300; ++i) if (rd8(pool + 0x9C * i + 0x98)) ++particles;
        if (spawnPool) for (unsigned i = 0; i < 64; ++i) if (rd8(spawnPool + 0xC * i + 8) & 1) ++spawns;
        unsigned values[] = { updateMask, drawMask, rd32(rt(0x84190170)) != 0,
            unsigned(rd32(rt(0x84190184)) != 0) | (unsigned(rd32(rt(0x84190190)) != 0) << 1),
            particles, spawns, rd8(rd32(rt(kPresentationPacket)) + 8) };
        const unsigned busy = values[0] | values[1] | values[2] | values[3] | values[4] | values[5];
        gVisualBusy |= busy != 0;
        if (!gVisualEnded && gVisualBusy && gVisualActorMask == 3 && !busy) {
            logState("visual_end", gVisualSide, gVisualMove);
            gVisualEnded = true;
        }
        static unsigned last[7];
        if (memcmp(values, last, sizeof last)) {
            memcpy(last, values, sizeof last);
            fprintf(gOut, "VPROBE frame=%llu move=%u update=%u draw=%u script=%u pending=%u particles=%u spawns=%u\n", (unsigned long long)(gFrame - gSyncLag), values[6], values[0], values[1], values[2], values[3], values[4], values[5]);
            fflush(gOut);
        }
        return false;
    }
    if (address == rt(0x84138EA4) && cpu.ipu.r[4].u32 == 0 && gMoveActive && gPartyLogged == 1) {
        logState("party_choice", 1, 0);
        gPartyLogged = 2;
        return false;
    }
    if ((gLoadTrace || gReadyClock) && address == rt(0x84113440)) {
        const u32 packet = rd32(rt(kPresentationPacket));
        const unsigned clock = (unsigned(rd8(0x80094904)) << 8) | rd8(0x80094905);
        if (cpu.ipu.r[2].u32 == 0 && gReadyClockArmed) {
            const char* value = getenv("ARES_REF_EFFECT_CLOCK_READY");
            if (gOut) fprintf(gOut, "K effect_clock_ready=%u reset=%s\n", clock, value);
            const u32 phase = (u16)strtoul(value, nullptr, 0);
            wr16(0x80094904, (u16)phase);
            invalidateActorAnimationStamps((u16)phase);
            // FrameCounter_Update's complete, RNG-free frame derivative set.
            const u32 cache[] = { phase, phase & 63, phase & 31, phase & 15, phase & 7, phase & 3,
                phase % 3, phase & 1, phase >> 6, phase >> 5, phase >> 4, phase >> 3, phase >> 2,
                phase / 3, phase >> 1, (phase >> 6) & 1, (phase >> 5) & 1, (phase >> 4) & 1,
                (phase >> 3) & 1, (phase >> 2) & 1, (phase / 3) & 1, (phase >> 1) & 1 };
            for (unsigned i = 0; i < 22; ++i) wr32(0x80128C00 + 4 * i, cache[i]);
            gReadyClockArmed = false;
        }
        if (gLoadTrace && gOut) {
            fprintf(gOut, "LOAD frame=%llu side=%u move=%u ready=%u clock=%u gu=%08x lcg=%08x\n", (unsigned long long)(gFrame - gSyncLag), rd8(rt(kActingSide)) + 1, packet ? rd8(packet + 8) : 0, cpu.ipu.r[2].u32 == 0, (unsigned(rd8(0x80094904)) << 8) | rd8(0x80094905), rd32(kGuRandomSeed), rd32(kLcgState));
            fflush(gOut);
        }
        return false;
    }
    if (gBeamTrace && gOut && address == rt(0x84168CA4)) {
        const u32 stack = cpu.ipu.r[29].u32;
        fprintf(gOut, "BEAM frame=%llu trail=%08x entry_sp=%08x phase=%08x\n", (unsigned long long)(gFrame - gSyncLag), cpu.ipu.r[4].u32, stack, rd32(stack - 8));
        fflush(gOut);
        return false;
    }
    if (address == rt(0x8413BBEC) && cpu.ipu.r[4].u32 == 0 && gMoveActive) {
        if (!gPartyLogged) { logState("party", 1, 0); gPartyLogged = true; }
        syncEvent("party1");
        return false;
    }
    if (address == kPerspectiveNode) {
        u32 camera = rd32(0x80094908);
        if (gCamera && gOut && camera) {
            u32 projection = rd32(camera + 0x24), view = rd32(camera + 0x60);
            fprintf(gOut, "T frame=%llu", (unsigned long long)(gFrame - gSyncLag));
            for (unsigned i = 0; i < 32; i++) fprintf(gOut, " %08x", rd32(i < 16 ? projection + i * 4 : view + (i - 16) * 4));
            fputc('\n', gOut);
            fflush(gOut);
        }
        return false;
    }
    if (address == rt(kCameraProjection) || address == kRenderCamera) {
        if (gCamera && gOut) {
            bool render = address == kRenderCamera;
            if (!render) {
                fprintf(gOut, "BGT frame=%llu rgba=%08x light=", (unsigned long long)(gFrame - gSyncLag), rd32(0x80128C5C));
                for (unsigned i = 0; i < 12; i++) fprintf(gOut, "%02x", rd8(rt(0x84190218) + i));
                fprintf(gOut, " scale=%08x\n", rd32(0x80128C58));
                if (rd8(rd32(rt(kPresentationPacket)) + 8) == 57) {
                    u32 water = rd32(rt(0x84187330)), bounds = rd32(rt(0x84187334));
                    if (water && bounds) {
                        auto half = [&](unsigned off) { return (unsigned(rd8(water + off)) << 8) | rd8(water + off + 1); };
                        fprintf(gOut, "WATER frame=%llu counter=%u limit=%u wave=%08x", (unsigned long long)(gFrame - gSyncLag), half(4), half(8), rd32(water));
                        for (unsigned i = 0; i < 9; i++) fprintf(gOut, " b%u=%08x", i, rd32(bounds + i * 4));
                        for (unsigned i = 0; i < 3; i++) fprintf(gOut, " h%u=%08x", i, rd32(water + 0x1014 + i * 127 * 20));
                        fputc('\n', gOut);
                    }
                }
            }
            for (unsigned side = 0; side < (render ? 1u : 2u); side++) {
                u32 camera = cpu.ipu.r[4 + side].u32;
                fprintf(gOut, "C side=%u frame=%llu", render ? 3 : side + 1, (unsigned long long)(gFrame - gSyncLag));
                for (unsigned i = 0; i < 5; i++) fprintf(gOut, " %08x", rd32(camera + 0x2C + i * 4));
                for (unsigned i = 0; i < 9; i++) fprintf(gOut, " %08x", rd32(camera + 0xA8 + i * 4));
                fputc('\n', gOut);
                fflush(gOut);
            }
        }
        return false;
    }
    if (address == rt(kInitState)) { // a battle starts (as the port's Port_XcheckBattleStart)
        gReadyClockArmed = false;
        gMoveActive = gPartyLogged = false;
        gCalls.clear();
        gMovesDone = false;
        if (gForce) restartEffects();
        if (gOut) fprintf(gOut, "B frame=%llu\n", (unsigned long long)gFrame), fflush(gOut);
        return false;
    }
    if (address == rt(kCopyActiveRow)) {
        u32 ra = (u32)cpu.ipu.r[31].u64;
        if (!gMovesDone && ra >= rt(kInitState) && ra < rt(kInitStateEnd)) {
            gMovesDone = true;
            applyMoves();
        }
        return false;
    }
    if (address == rt(kMoveCommand)) {
        unsigned move = cpu.ipu.r[4].u32 & 255, side = rd8(rt(kActingSide)) + 1;
        if (move && side == 1) { gMoveActive = true; gPartyLogged = false; }
        if (move && side == 1) syncEvent("exec1");
        if (move && gOut) {
            fprintf(gOut, "E side=%u move=%u\n", side, move);
            logState("execute", side, move);
        }
        return false;
    }
    if (address == rt(kAnimationRecord)) {
        int index = (int)cpu.ipu.r[5].u32;
        bool side1 = cpu.ipu.r[4].u32 == rd32(rt(kSide1Actor));
        if (side1 && index >= 0 && index < 251) syncEvent("record1");
        if (gOut && index >= 0 && index < 251) {
            fprintf(gOut, "V side=%u move=%d\n", side1 ? 1 : 2, index + 1);
            fflush(gOut);
        }
        return false;
    }
    if (address == rt(kSetCallbacks)) {
        if (cpu.ipu.r[5].u32 != 2) return false;
        bool side1 = cpu.ipu.r[4].u32 == rd32(rt(kSide1Actor));
        gReadyClockArmed = gForce && gReadyClock;
        const char* clock = getenv("ARES_REF_EFFECT_CLOCK");
        if (gOut) fprintf(gOut, "K effect_clock=%u reset=%s\n", (unsigned(rd8(0x80094904)) << 8) | rd8(0x80094905), gForce && clock ? clock : "none");
        if (gForce && clock) {
            const u16 phase = (u16)strtoul(clock, nullptr, 0);
            wr16(0x80094904, phase);
            invalidateActorAnimationStamps(phase);
        }
        if (gForce) restartEffects();
        syncEvent("move");
        if (side1) syncEvent("anim1");
        unsigned move = rd8(rd32(rt(kPresentationPacket)) + 8);
        gVisualMove = move;
        gVisualSide = side1 ? 1 : 2;
        gVisualActorMask = 0;
        gVisualBusy = gVisualEnded = false;
        if (gOut) fprintf(gOut, "A side=%d move=%u frame=%llu\n", side1 ? 1 : 2, move, (unsigned long long)gFrame), fflush(gOut);
        logState("present", side1 ? 1 : 2, move);
        return false;
    }
    if (address == rt(kEffectRolled)) {
        if (gOut) fprintf(gOut, "X %u frame=%llu\n", cpu.ipu.r[2].u32, (unsigned long long)gFrame), fflush(gOut);
        cpu.ipu.r[2].u64 = 0;
        return false;
    }
    if (address == rt(kAccuracyRolled)) {
        if (gOut) fprintf(gOut, "H %u frame=%llu\n", cpu.ipu.r[2].u32, (unsigned long long)gFrame), fflush(gOut);
        cpu.ipu.r[2].u64 = 0;
        return false;
    }
    if (address == rt(kChooseAction)) {
        if (cpu.ipu.r[4].u32 == 0) {
            logState("cmd", 1, 0);
            gMoveActive = gPartyLogged = false;
            syncEvent("cmd");
        }
        return false;
    }
    return false;
}

void setHooks() {
    auto& cpu = Nintendo64::cpu;
    cpu.hostHooks.addresses = { kSetFragmentMap };
    if (gBase) {
        if (gCamera) {
            cpu.hostHooks.addresses.push_back(rt(kCameraProjection));
            cpu.hostHooks.addresses.push_back(kRenderCamera);
            cpu.hostHooks.addresses.push_back(kPerspectiveNode);
            for (u32 a : { 0x84159FA8u, 0x8415B704u, 0x8415B764u, 0x8415BB30u }) cpu.hostHooks.addresses.push_back(rt(a));
        }
        if (gMesh) cpu.hostHooks.addresses.push_back(0x8003BCB4);
        for (u32 a : { rt(kInitState), rt(kCopyActiveRow), rt(kSetCallbacks), rt(kChooseAction), rt(kMoveCommand), rt(kAnimationRecord), rt(0x8413BBEC), rt(0x84138EA4) }) cpu.hostHooks.addresses.push_back(a);
        if (gBeamTrace) cpu.hostHooks.addresses.push_back(rt(0x84168CA4));
        if (gLoadTrace || gReadyClock) cpu.hostHooks.addresses.push_back(rt(0x84113440));
        if (gVisualTrace) for (u32 a : { 0x84111BECu, 0x84105618u }) cpu.hostHooks.addresses.push_back(rt(a));
        if (gHit) cpu.hostHooks.addresses.push_back(rt(kAccuracyRolled));
        if (gEffect) cpu.hostHooks.addresses.push_back(rt(kEffectRolled));
    }
    if (gForce && fragmentAt(kCastRoll)) cpu.hostHooks.addresses.push_back(fragmentAt(kCastRoll));
    if (gForce && fragmentAt(kRandomRange)) cpu.hostHooks.addresses.push_back(fragmentAt(kRandomRange));
    if (gForce) cpu.hostHooks.addresses.push_back(linkAddress(kPartyRoll)); // (fragment20 wherever it is mapped)
    if (gForce) cpu.hostHooks.addresses.push_back(linkAddress(kGreetingRoll));
    if (gForce) cpu.hostHooks.addresses.push_back(linkAddress(kGreetingRoll2));
    if (gRetraces) cpu.hostHooks.addresses.push_back(kRetraces);
    if (gForce) cpu.hostHooks.addresses.push_back(kOsGetCount); // main code: also the COM's pre-battle reseeds
    if (gForce) cpu.hostHooks.addresses.push_back(kLcgSeed);    // main code: the mini-games' osGetTime() seeds
    for (auto& pk : gPeeks)
        if ((gBase || !inBattle(pk.link)) && peekAddress(pk)) cpu.hostHooks.addresses.push_back(peekAddress(pk));
    std::sort(cpu.hostHooks.addresses.begin(), cpu.hostHooks.addresses.end());
    cpu.hostHooks.addresses.erase(std::unique(cpu.hostHooks.addresses.begin(), cpu.hostHooks.addresses.end()),
                                  cpu.hostHooks.addresses.end());
    cpu.recompiler.reset();
}

// another fragment was mapped over the battle engine: drop its hooks, which would otherwise end recompiler blocks
// inside that code
void unplace() {
    gBase = 0;
    setHooks();
}

// the battle engine was just mapped (Memmap_SetFragmentMap, before its relocation and the clearing of its bss, so
// nothing is written into it here): hooks at its new address
void place(u32 base, u32 size) {
    gBase = base;
    gBaseSize = size;
    setHooks();
    fprintf(stderr, "[xcheck] battle engine mapped at %08x (frame %llu)\n", base, (unsigned long long)gFrame);
    if (gOut) fprintf(gOut, "F base=%08x frame=%llu\n", base, (unsigned long long)gFrame), fflush(gOut);
}

std::vector<u8> parseMoves(const char* s) {
    std::vector<u8> v;
    std::stringstream all(s);
    std::string item;
    while (std::getline(all, item, ',')) if (!item.empty()) v.push_back((u8)std::stoul(item, nullptr, 0));
    return v;
}

void init() {
    if (const char* v = getenv("ARES_REF_CAMERA")) gCamera = *v && *v != '0';
    if (const char* v = getenv("ARES_REF_MESH")) gMesh = *v && *v != '0';
    if (const char* v = getenv("ARES_REF_BEAM_TRACE")) gBeamTrace = *v && *v != '0';
    if (const char* v = getenv("ARES_REF_LOAD")) gLoadTrace = *v && *v != '0';
    if (const char* v = getenv("ARES_REF_VISUAL")) gVisualTrace = *v && *v != '0';
    gReadyClock = getenv("ARES_REF_EFFECT_CLOCK_READY") != nullptr;
    const char* rng = getenv("ARES_REF_XCHECK_RNG");
    if (const char* l = getenv("ARES_REF_SYNC_LOG")) gSyncLog = fopen(l, "w");
    for (int side = 0; side < 2; side++) {
        std::string hp = "ARES_REF_HP" + std::to_string(side + 1);
        std::string status = "ARES_REF_STATUS" + std::to_string(side + 1);
        if (const char* v = getenv(hp.c_str())) gHpPercent[side] = std::atoi(v);
        if (const char* v = getenv(status.c_str())) gStatus[side] = std::atoi(v);
    }
    if (const char* m = getenv("ARES_REF_MOVES1")) gMoves[0] = parseMoves(m);
    if (const char* m = getenv("ARES_REF_MOVES2")) gMoves[1] = parseMoves(m);
    if (const char* m = getenv("ARES_REF_SPECIES1")) gSpecies[0] = parseMoves(m);
    if (const char* m = getenv("ARES_REF_SPECIES2")) gSpecies[1] = parseMoves(m);
    if (const char* l = getenv("ARES_REF_PEEK")) {
        gPeekLog = fopen(l, "w");
        std::string at = getenv("ARES_REF_PEEK_AT") ? getenv("ARES_REF_PEEK_AT") : "";
        if (!at.empty() && at[0] == '@') { // (a file with the list, for long ones)
            std::ifstream f(at.substr(1));
            std::stringstream text;
            text << f.rdbuf();
            at = text.str();
            for (char& c : at) if (c == '\n' || c == ' ') c = ',';
        }
        gPeekChanged = getenv("ARES_REF_PEEK_CHANGED") != nullptr;
        if (const char* r = getenv("ARES_REF_PEEK_FRAMES")) {
            gPeekFirst = strtoull(r, nullptr, 10);
            if (const char* dash = strchr(r, '-')) gPeekLastFrame = strtoull(dash + 1, nullptr, 10);
        }
        std::stringstream all(at);
        std::string item;
        while (std::getline(all, item, ',')) {
            if (item.empty()) continue;
            std::stringstream one(item);
            std::string part;
            Peek pk{};
            std::getline(one, part, '@');
            pk.link = (u32)std::stoul(part, nullptr, 16);
            while (std::getline(one, part, '@'))
                pk.offs.push_back(part[0] == 'a' ? kPeekA0 + std::stoll(part.substr(1), nullptr, 0) : std::stoll(part, nullptr, 0));
            gPeeks.push_back(pk);
        }
    }
    if (const char* h = getenv("ARES_REF_HIT")) gHit = *h && *h != '0';
    if (const char* e = getenv("ARES_REF_EFFECT")) gEffect = *e && *e != '0';
    if (const char* r = getenv("ARES_REF_RETRACES")) gRetraces = fopen(r, "w");
    if (!rng && gSync.empty() && !gPeekLog && !gRetraces && gMoves[0].empty() && gMoves[1].empty() && gSpecies[0].empty() && gSpecies[1].empty() && !gHit && !gEffect && gHpPercent[0] < 0 && gHpPercent[1] < 0 && gStatus[0] < 0 && gStatus[1] < 0) return;
    gForce = rng != nullptr;
    if (rng) gSeed = (u32)strtoul(rng, nullptr, 0);
    if (const char* out = getenv("ARES_REF_XCHECK")) gOut = fopen(out, "w");
    Nintendo64::cpu.hostHooks.callback = hook;
    // (from a saved state taken in a battle: the battle engine is already mapped)
    if (u32 base = rd32(kFragmentTable + kBattleId * 8)) place(base, rd32(kFragmentTable + kBattleId * 8 + 4));
    else setHooks();
    if (gForce) fprintf(stderr, "[xcheck] seeded battle random numbers, seed %u\n", gSeed);
    if (!gSync.empty()) fprintf(stderr, "[xcheck] %zu sync points\n", gSync.size());
}
} // namespace xcheck

struct Hold { uint64_t from, to; uint32_t buttons; int pad = 0; }; // pad: controller port - 1
struct Fill { uint64_t from, to; uint32_t addr, bytes; uint16_t value; };
struct Action { std::string kind, arg; uint64_t n; };
struct Window { uint64_t from, to; std::string dir; };

} // namespace

// Read-only RSP output trace for diagnosing backend parity. The optional core
// callback observes exactly the words sent to paraLLEl-RDP, without changing them.
extern "C" void Diaulos_TraceRdp(const unsigned int* words, unsigned count) {
    static FILE* file = []() -> FILE* {
        const char* path = getenv("ARES_REF_RDP_TRACE");
        return path && *path ? fopen(path, "w") : nullptr;
    }();
    if (!file) return;
    static const unsigned long long first = getenv("ARES_REF_RDP_FIRST") ? strtoull(getenv("ARES_REF_RDP_FIRST"), nullptr, 0) : 12330;
    static const unsigned long long last = getenv("ARES_REF_RDP_LAST") ? strtoull(getenv("ARES_REF_RDP_LAST"), nullptr, 0) : 12334;
    const auto frame = xcheck::gFrame - xcheck::gSyncLag;
    if (frame < first || frame > last) return;
    fprintf(file, "RDP frame=%llu words=%u", (unsigned long long)frame, count);
    for (unsigned i = 0; i < count; ++i) fprintf(file, " %08x", words[i]);
    fputc('\n', file);
    fflush(file);
}

namespace {
FILE* gRdpProbeFile = nullptr;
unsigned gRdpProbeImage = 0, gRdpProbeOp = 0;
bool gRdpProbeCyan = false;
}

extern "C" bool Diaulos_ProbeRdp(const unsigned int* words, unsigned count) {
    static bool initialized = false;
    if (!initialized) {
        initialized = true;
        if (const char* p = getenv("ARES_REF_RDP_PROBE")) if (*p) gRdpProbeFile = fopen(p, "w");
    }
    if (!gRdpProbeFile || count < 2) return false;
    const unsigned op = words[0] >> 24 & 63;
    if (op == 0x3f) gRdpProbeImage = words[1] & 0x00ffffff;
    if (op == 0x3a) gRdpProbeCyan = words[1] == 0x0096c882;
    static const auto wanted = getenv("ARES_REF_RDP_PROBE_FRAME") ? strtoull(getenv("ARES_REF_RDP_PROBE_FRAME"), nullptr, 0) : 12331;
    if (xcheck::gFrame - xcheck::gSyncLag != wanted) return false;
    gRdpProbeOp = words[0];
    return op == 0x29 || (gRdpProbeCyan && (op == 0x3a || (op >= 8 && op <= 15)));
}

extern "C" void Diaulos_LogRdpPixels(const unsigned int* memory, const char* stage) {
    if (!memory || !gRdpProbeFile) return;
    fprintf(gRdpProbeFile, "PIX frame=%llu op=%08x stage=%s cimg=%08x", (unsigned long long)(xcheck::gFrame - xcheck::gSyncLag), gRdpProbeOp, stage, gRdpProbeImage);
    for (unsigned base : {gRdpProbeImage, 0x0078f1c0u, 0x007b4a00u, 0x007da280u}) {
        for (unsigned y : {40u, 80u, 120u, 200u}) {
            const unsigned address = base + (y * 320 + 160) * 2;
            if (address < 0x800000) fprintf(gRdpProbeFile, " %08x=%08x", address, memory[address / 4]);
        }
    }
    fputc('\n', gRdpProbeFile);
    fflush(gRdpProbeFile);
}

extern "C" void Diaulos_TraceCpuWrite(unsigned long long pc, unsigned address, unsigned size, unsigned long long value) {
    static FILE* file = []() -> FILE* {
        const char* path = getenv("ARES_REF_BEAM_WRITES");
        return path && *path ? fopen(path, "w") : nullptr;
    }();
    if (!file) return;
    static const auto first = getenv("ARES_REF_BEAM_WRITES_FIRST") ? strtoull(getenv("ARES_REF_BEAM_WRITES_FIRST"), nullptr, 0) : 12000;
    static const auto last = getenv("ARES_REF_BEAM_WRITES_LAST") ? strtoull(getenv("ARES_REF_BEAM_WRITES_LAST"), nullptr, 0) : 12205;
    const auto frame = xcheck::gFrame - xcheck::gSyncLag;
    if (frame < first || frame > last) return;
    fprintf(file, "WRITE frame=%llu pc=%08x addr=%08x size=%u value=%016llx\n", (unsigned long long)frame, (unsigned)pc, address, size, value);
    fflush(file);
}

static int realMain(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: ares_ref <rom.z64> <script> [--load state.bin]\n");
        return 2;
    }
    std::string loadState, firmwareDir;
    for (int i = 3; i + 1 < argc; i++) {
        if (std::string{ argv[i] } == "--load") loadState = argv[i + 1];
    }
    // (an environment variable: nall rewrites path arguments)
    if (const char* fw = getenv("ARES_REF_FIRMWARE")) firmwareDir = fw;

    std::vector<Hold> holds;
    std::vector<Fill> fills;
    std::vector<Window> windows;
    std::multimap<uint64_t, Action> actions;
    uint64_t endFrame = 0, everyN = 0;
    std::string everyDir;
    {
        std::ifstream in(argv[2]);
        std::string line;
        while (std::getline(in, line)) {
            std::stringstream ss(line);
            std::string cmd;
            if (!(ss >> cmd) || cmd[0] == '#') continue;
            if (cmd == "hold") {
                Hold h; std::string b; int pad = 1;
                ss >> h.from >> h.to >> b;
                if (ss >> pad && pad >= 1 && pad <= 4) h.pad = pad - 1;
                h.buttons = parseButtons(b);
                holds.push_back(h);
            }
            else if (cmd == "tap") { Hold h; std::string b; ss >> h.from >> b; h.to = h.from + 1; h.buttons = parseButtons(b); holds.push_back(h); }
            else if (cmd == "shot" || cmd == "save" || cmd == "dump") { Action a; a.kind = cmd; ss >> a.n >> a.arg; actions.insert({ a.n, a }); }
            else if (cmd == "fill") { Fill f; std::string a, v; ss >> f.from >> f.to >> a >> f.bytes >> v; f.addr = std::stoul(a, nullptr, 16) & 0x7fffff; f.value = (uint16_t)std::stoul(v, nullptr, 16); fills.push_back(f); }
            else if (cmd == "window") { Window w; ss >> w.from >> w.to >> w.dir; windows.push_back(w); }
            else if (cmd == "every") { ss >> everyN >> everyDir; }
            else if (cmd == "end") { ss >> endFrame; }
            else if (cmd == "sync") { xcheck::SyncPoint p; ss >> p.at >> p.event; xcheck::gSync.push_back(p); }
            else { fprintf(stderr, "bad script line: %s\n", line.c_str()); return 2; }
        }
    }

    std::ifstream romIn(argv[1], std::ios::binary);
    std::vector<uint8_t> rom((std::istreambuf_iterator<char>(romIn)), std::istreambuf_iterator<char>());
    if (rom.size() < 0x1000 || rom[0] != 0x80) {
        fprintf(stderr, "need a big-endian .z64 ROM\n");
        return 2;
    }

    ares::platform = &gPlatform;
    gPlatform.systemPak = std::make_shared<vfs::directory>();
    // PIF boot firmware (ares ships it in mia/Firmware/Nintendo 64); without it the game never starts
    for (const char* name : { "pif.ntsc.rom", "pif.pal.rom", "pif.sm5.rom" }) {
        std::ifstream fin(firmwareDir + "/" + name, std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(fin)), std::istreambuf_iterator<char>());
        if (bytes.empty()) {
            fprintf(stderr, "missing firmware %s/%s (set ARES_REF_FIRMWARE=<ares>/mia/Firmware/Nintendo 64)\n", firmwareDir.c_str(), name);
            return 2;
        }
        gPlatform.systemPak->append(name, bytes);
    }
    auto cart = std::make_shared<vfs::directory>();
    std::string title((const char*)&rom[0x20], 20);
    while (!title.empty() && (title.back() == ' ' || title.back() == 0)) title.pop_back();
    cart->setAttribute("title", string{ title.c_str() });
    // The European ROMs (country code D, F, I, P, S, U, X or Y) are PAL: a PAL console, and the PAL twin of the CIC
    // (7101 for 6102 and so on; the boot code is the same)
    const bool pal = strchr("DFIPSUXY", rom[0x3E]) != nullptr && rom[0x3E] != 0;
    std::string cic = detectCic(&rom[0x40]);
    if (pal && cic.compare(0, 10, "CIC-NUS-61") == 0) {
        cic = cic == "CIC-NUS-6101" ? "CIC-NUS-7102" : "CIC-NUS-71" + cic.substr(10);
    }
    cart->setAttribute("region", string{ pal ? "PAL" : "NTSC" });
    cart->setAttribute("cic", string{ cic.c_str() });
    cart->append("program.rom", rom);
    // ARES_REF_SRAM=<file>: the cartridge's 32 KiB SRAM (N64 byte order, as the port's saves/stadium.sra). Without it
    // the game starts from a blank save (ares gives the cartridge empty SRAM from its database entry).
    if (const char* sr = getenv("ARES_REF_SRAM")) {
        std::ifstream fin(sr, std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(fin)), std::istreambuf_iterator<char>());
        if (bytes.size() != 32 * 1024) {
            fprintf(stderr, "[ref] SRAM image %s must be 32768 bytes (got %zu)\n", sr, bytes.size());
            return 2;
        }
        cart->append("save.ram", bytes);
        fprintf(stderr, "[ref] sram <- %s\n", sr);
    }
    // ARES_REF_FLASH=<file>: the cartridge's 128 KiB flash (Stadium 2's save, N64 byte order; tools/save_editor.py
    // --order n64 writes one). Without it the cartridge has no flash chip, as before.
    if (const char* fl = getenv("ARES_REF_FLASH")) {
        std::ifstream fin(fl, std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(fin)), std::istreambuf_iterator<char>());
        if (bytes.size() != 128 * 1024) {
            fprintf(stderr, "[ref] flash image %s must be 131072 bytes (got %zu)\n", fl, bytes.size());
            return 2;
        }
        cart->append("save.flash", bytes);
        cart->setAttribute("flash/model", string{ "Unknown" }); // the database's entry for Stadium 2 (NP3)
        fprintf(stderr, "[ref] flash <- %s\n", fl);
    }
    gPlatform.cartridgePak = cart;

    Nintendo64::option("Enable GPU acceleration", "true");
    Nintendo64::option("Deterministic Entropy", "true");
    Nintendo64::option("Expansion Pak", "true");
    Nintendo64::option("Quality", "SD");
    Nintendo64::option("Recompiler", "true");
    Node::System root;
    if (!Nintendo64::load(root, pal ? "[Nintendo] Nintendo 64 (PAL)" : "[Nintendo] Nintendo 64 (NTSC)")) {
        fprintf(stderr, "Nintendo64::load failed\n");
        return 1;
    }
    if (auto port = root->find<Node::Port>("Cartridge Slot")) { port->allocate(); port->connect(); }
    if (auto port = root->find<Node::Port>("Controller Port 1")) { port->allocate("Gamepad"); port->connect(); }
    // ARES_REF_PADS=<n>: controllers 2 to n plugged in too (routes that press on them)
    if (const char* pads = getenv("ARES_REF_PADS")) {
        for (int i = 2; i <= atoi(pads) && i <= 4; i++) {
            if (auto port = root->find<Node::Port>(string{ "Controller Port ", i })) { port->allocate("Gamepad"); port->connect(); }
        }
    }
    // ARES_REF_GBROM=<file.gb> (+ ARES_REF_GBSAV=<file.sav>, ARES_REF_GBBOARD=MBC5): a Transfer Pak with that cartridge
    // in controller 1 (needs ares built with the Game Boy core: ARES_CORES="n64;gb"). ARES_REF_GBROM2 (+ GBSAV2,
    // GBBOARD2): another one in controller 2, with its own cartridge (ares-multi-transfer-pak.patch).
    for (int i = 0; i < 2; i++) {
        auto env = [&](const char* base) { return getenv((std::string{ base } + (i ? "2" : "")).c_str()); };
        const char* gbrom = env("ARES_REF_GBROM");
        if (!gbrom) continue;
        std::ifstream gin(gbrom, std::ios::binary);
        std::vector<uint8_t> gb((std::istreambuf_iterator<char>(gin)), std::istreambuf_iterator<char>());
        auto& gbPak = gPlatform.gbPak[i];
        gbPak = std::make_shared<vfs::directory>();
        std::string gtitle(gb.size() > 0x144 ? (const char*)&gb[0x134] : "", gb.size() > 0x144 ? 15 : 0);
        gbPak->setAttribute("title", string{ gtitle.c_str() });
        const char* board = env("ARES_REF_GBBOARD");
        gbPak->setAttribute("board", string{ board ? board : "MBC5" });
        gbPak->append("program.rom", gb);
        std::vector<uint8_t> sram(32 * 1024, 0xFF);
        if (const char* gbsav = env("ARES_REF_GBSAV")) {
            std::ifstream sin(gbsav, std::ios::binary);
            std::vector<uint8_t> d((std::istreambuf_iterator<char>(sin)), std::istreambuf_iterator<char>());
            if (!d.empty()) sram = d;
        }
        gbPak->append("save.ram", sram);
        string port{ "Controller Port ", i + 1 };
        if (i) {
            if (auto pad = root->find<Node::Port>(port); pad && !pad->connected()) { pad->allocate("Gamepad"); pad->connect(); }
        }
        auto pak = root->find<Node::Port>(string{ port, "/Gamepad/Pak" });
        if (pak) {
            pak->allocate("Transfer Pak");
            pak->connect();
            if (auto slot = root->find<Node::Port>(string{ port, "/Gamepad/Pak/Transfer Pak/Cartridge Slot" })) {
                slot->allocate();
                slot->connect();
                fprintf(stderr, "[ref] %s: Transfer Pak with %s\n", port.data(), gbrom);
            } else {
                fprintf(stderr, "[ref] no Game Boy cartridge slot (ares built without the Game Boy core?)\n");
            }
        }
    }
    Nintendo64::system.power(false);
    FILE* wavFramesFile = nullptr;
    if (const char* wavPath = getenv("ARES_REF_WAV")) {
        gPlatform.wav = fopen(wavPath, "wb");
        wavFramesFile = fopen((std::string{ wavPath } + ".frames").c_str(), "wb");
        for (auto& stream : root->find<Node::Audio::Stream>()) stream->setResamplerFrequency(48000.0);
        fprintf(stderr, "[ref] audio -> %s (48000 Hz s16 stereo)\n", wavPath);
    }

    if (!loadState.empty()) {
        std::ifstream sin(loadState, std::ios::binary);
        std::vector<uint8_t> data((std::istreambuf_iterator<char>(sin)), std::istreambuf_iterator<char>());
        serializer s(data.data(), (u32)data.size());
        if (!Nintendo64::system.unserialize(s)) {
            fprintf(stderr, "could not load state %s\n", loadState.c_str());
            return 1;
        }
        fprintf(stderr, "[ref] loaded state %s\n", loadState.c_str());
    }

    auto t0 = std::chrono::steady_clock::now();
    xcheck::init();
    uint64_t lastFrame = 0;
    for (uint64_t tick = 1;; tick++) {
        xcheck::gFrame = tick;
        if (xcheck::gFragmentMapped) { xcheck::gFragmentMapped = false; xcheck::setHooks(); } // (peeks in fragments)
        // the script's frames are route frames: VI frames, except that they wait at each sync point for its event
        const uint64_t frame = xcheck::routeFrame(tick);
        if (endFrame && frame > endFrame) break;
        const bool fresh = frame != lastFrame; // (while waiting at a sync point the route frame stays put)
        lastFrame = frame;
        uint32_t b[4] = {};
        for (auto& h : holds) {
            if (frame >= h.from && frame <= h.to) b[h.pad] |= h.buttons;
        }
        for (int i = 0; i < 4; i++) gButtons[i] = b[i];
        for (auto& f : fills) {
            if (frame < f.from || frame > f.to) continue;
            auto& ram = Nintendo64::rdram.ram;
            for (u32 i = 0; i + 2 <= f.bytes; i += 2) {
                u32 a = (f.addr + i) & ~3u;
                u32 w = ram.Nintendo64::Memory::Writable::read<Nintendo64::Word>(a);
                if (((f.addr + i) & 2) == 0) w = (w & 0xffff) | ((u32)f.value << 16);
                else w = (w & 0xffff0000) | f.value;
                ram.Nintendo64::Memory::Writable::write<Nintendo64::Word>(a, w);
            }
        }
        uint64_t before = gPictures.load();
        Nintendo64::system.run();
        if (wavFramesFile) {
            uint32_t n = (uint32_t)gPlatform.wavFrames;
            fwrite(&n, 4, 1, wavFramesFile);
        }
        bool inWindow = false;
        for (auto& w : windows) inWindow |= frame >= w.from && frame <= w.to;
        bool wantShot = fresh && (actions.count(frame) || (everyN && frame % everyN == 0) || inWindow);
        if (getenv("REF_DEBUG") && frame % 30 == 0) { std::this_thread::sleep_for(std::chrono::milliseconds(50)); fprintf(stderr, "[ref] frame %llu pictures %llu\n", (unsigned long long)frame, (unsigned long long)gPictures.load()); }
        if (wantShot) { // the screen thread delivers the picture shortly after the frame
            for (int i = 0; i < 200 && gPictures.load() == before; i++) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        if (fresh && everyN && frame % everyN == 0) {
            char name[64];
            snprintf(name, sizeof(name), "/f_%06llu.ppm", (unsigned long long)frame);
            savePicture(everyDir + name);
        }
        for (auto& w : windows) {
            if (!fresh || frame < w.from || frame > w.to) continue;
            char name[64];
            snprintf(name, sizeof(name), "/f_%06llu.ppm", (unsigned long long)frame);
            savePicture(w.dir + name);
        }
        auto range = fresh ? actions.equal_range(frame) : std::make_pair(actions.end(), actions.end());
        for (auto it = range.first; it != range.second; ++it) {
            const Action& a = it->second;
            if (a.kind == "shot") {
                fprintf(stderr, "[ref] frame %llu -> %s (%s)\n", (unsigned long long)frame, a.arg.c_str(), savePicture(a.arg) ? "ok" : "no picture");
            } else if (a.kind == "dump") {
                auto& ram = Nintendo64::rdram.ram;
                std::vector<uint8_t> buf(ram.size);
                for (u32 i = 0; i + 4 <= ram.size; i += 4) {
                    u32 w = ram.Nintendo64::Memory::Writable::read<Nintendo64::Word>(i);
                    buf[i] = w >> 24; buf[i + 1] = w >> 16; buf[i + 2] = w >> 8; buf[i + 3] = w;
                }
                std::ofstream out(a.arg, std::ios::binary);
                out.write((const char*)buf.data(), buf.size());
                fprintf(stderr, "[ref] frame %llu RDRAM -> %s\n", (unsigned long long)frame, a.arg.c_str());
            } else if (a.kind == "save") {
                serializer s = Nintendo64::system.serialize();
                std::ofstream out(a.arg, std::ios::binary);
                out.write((const char*)s.data(), s.size());
                fprintf(stderr, "[ref] frame %llu state -> %s (%u bytes)\n", (unsigned long long)frame, a.arg.c_str(), (unsigned)s.size());
            }
        }
    }
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    fprintf(stderr, "[ref] %llu frames in %.1f s, %llu pictures\n", (unsigned long long)endFrame, secs, (unsigned long long)gPictures.load());
    // ARES_REF_GBSAV_OUT=<file> (ARES_REF_GBSAV2_OUT for controller 2): the Transfer Pak cartridge's battery RAM as
    // the game left it
    for (int i = 0; i < 2; i++) {
        const char* gbout = getenv(i ? "ARES_REF_GBSAV2_OUT" : "ARES_REF_GBSAV_OUT");
        if (!gbout || !gPlatform.gbPak[i]) continue;
        if (i) Nintendo64::controllerPort2.save(); else Nintendo64::controllerPort1.save();
        if (auto fp = gPlatform.gbPak[i]->read("save.ram")) {
            std::vector<uint8_t> bytes(fp->size());
            fp->seek(0);
            fp->read({ bytes.data(), bytes.size() });
            std::ofstream(gbout, std::ios::binary).write((const char*)bytes.data(), bytes.size());
            fprintf(stderr, "[ref] gb save %d -> %s (%zu bytes)\n", i + 1, gbout, bytes.size());
        }
    }
    if (gPlatform.wav) fclose(gPlatform.wav);
    if (wavFramesFile) fclose(wavFramesFile);
    // ARES_REF_SRAM_OUT=<file>: the cartridge SRAM as the game left it (N64 byte order, like ARES_REF_SRAM)
    if (const char* flOut = getenv("ARES_REF_SRAM_OUT")) {
        Nintendo64::cartridge.save();
        if (auto fp = cart->read("save.ram")) {
            std::vector<uint8_t> bytes(fp->size());
            fp->seek(0);
            fp->read({ bytes.data(), bytes.size() });
            std::ofstream(flOut, std::ios::binary).write((const char*)bytes.data(), bytes.size());
            fprintf(stderr, "[ref] sram -> %s (%zu bytes)\n", flOut, bytes.size());
        } else {
            fprintf(stderr, "[ref] no SRAM to write (ARES_REF_SRAM_OUT needs ARES_REF_SRAM)\n");
        }
    }
    Nintendo64::system.unload();
    return 0;
}

// nall provides the process entry point and calls nall::main with the arguments (without the program path).
auto nall::main(nall::Arguments arguments) -> void {
    std::vector<std::string> args{ "ares_ref" };
    for (auto& a : arguments) args.push_back(a.data());
    std::vector<char*> argv;
    for (auto& a : args) argv.push_back(a.data());
    exit(realMain((int)argv.size(), argv.data()));
}
