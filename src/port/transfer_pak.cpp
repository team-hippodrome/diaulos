#include "file_io.h"
#include "save_file.h"
#include "gb_jp_save.h"
#include "gb_gen2_save.h"
// Transfer Pak (64GB-Pak) emulation: the libultra osGbpak* calls, served by a Game Boy cartridge held in memory.
//
// Configuration (environment):
//   PORT_GB_ROM=<file.gb>       cartridge in the Transfer Pak of controller 1 (PORT_GB_ROM2..4 for controllers 2-4)
//   PORT_GB_SAVE=<file.sav>     its battery RAM (default: the ROM path with .sav); written back after every write
//   PORT_GB_REGION_COMPAT=0     off: present the cartridge header as it is. On (default): European Pokémon
//                               Red/Blue/Yellow are presented under their US title ("POKEMON YELLOW" ...), which the
//                               US Stadium requires (on hardware it only accepts the US/English carts). Japanese
//                               Red/Green/Blue/Yellow are presented as western cartridges too (gb_jp_save.h): a 1 MB ROM
//                               image with a western header, and their battery RAM in the western layout,
//                               converted back on every write. So are Japanese and Korean Gold/Silver (gb_gen2_save.h). The GB
//                               Tower, which runs the game itself (Port_GbPakRawSave), reads and writes the RAM as it is.
//
//   PORT_GB_UNPLUG=<n>:<from>-<to>[,...]  pulls the Transfer Pak of controller n (1-4) out between those game frames (route
//                               frames, as PORT_STOP_AT counts; <to> empty or 0: for good) and puts it back at <to>: every
//                               call finds no pak meanwhile (the removed-pak screens, the Tower's shutdown). The cartridge's
//                               mapper starts afresh when it is back. A recording needs the same value to replay.
//                               <n>c:<from>-<to> pulls only the cartridge out, the Transfer Pak stays: the status calls
//                               say PFS_ERR_NO_GBCART, then PFS_ERR_NEW_GBCART once when it is back, with the power off,
//                               as libultra does.
//                               <n>w:<from>-<to> is a bad contact instead: writes of more than one 32-byte block to the
//                               battery RAM are lost and return PFS_ERR_CONTRFAIL (the pak check writes one block, and
//                               works), so a save fails with the pak still answering. The game then asks for the
//                               cartridge to be taken out (a <n>c window) and put back, and tries again.
//
// The game reaches the cartridge through osGbpakReadWrite with Game Boy bus addresses: 0x0000-0x7FFF read ROM through
// the cartridge's mapper and write mapper registers, 0xA000-0xBFFF read/write the battery RAM. The mapper (MBC1, MBC3
// or MBC5, from the header) is emulated here.
//
// The save file is read once, when the game starts. If another program (a Game Boy emulator) changes it after that, the
// cartridge in memory is no longer the one on disk: every call fails from then on, like with a Transfer Pak that was
// pulled out, so the game shows its own Transfer Pak error screen, and the newer file is never written over. The screen
// has no way back, as on the console; the next start reads the new file.
#include <ultra64.h>
#include <port_compat.h>
#include <PR/os_gbpak.h>

#include "port_platform.h"
#include "DiaulosPort.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <mutex>
#include <string>
#include <vector>

extern "C" uint64_t Port_RouteFrame(void); // os_devices.cpp: the route frame (VI retraces minus sync waits)

namespace {

struct Cart {
    bool present = false; // in the Transfer Pak right now
    bool loaded = false;  // a cartridge was given (PORT_GB_ROM): 'present' except while PORT_GB_UNPLUG has it out
    bool power = false;
    bool cartOut = false;   // PORT_GB_UNPLUG=<n>c: the Transfer Pak is in, the cartridge is not
    bool badContact = false; // PORT_GB_UNPLUG=<n>w: long writes to the battery RAM fail
    bool cartPulled = false; // the Transfer Pak's "cartridge was pulled" bit, until a status call reports it
    std::vector<uint8_t> rom;
    std::vector<uint8_t> ram;
    std::string savePath;
    Port::SaveFileWatch watch;
    bool disturbed = false; // another program changed the save file
    int mbc = 0; // 0 none, 1 MBC1, 3 MBC3, 5 MBC5
    bool ramEnabled = false;
    uint32_t romBank = 1;
    uint32_t ramBank = 0;
    uint32_t mbc1Mode = 0;
    bool ramDirty = false;
    // MBC3 real-time clock (Gold, Silver, Crystal): bank 0x08..0x0C selects seconds, minutes, hours, day low, and
    // day high/halt/carry. rtcBase is the clock's value in seconds at rtcEpoch (host time); a fixed clock
    // (PORT_GB_RTC=<seconds>) never advances, as ares's does without a time.rtc file.
    uint32_t rtcSelect = 0; // the raw value written to 0x4000-0x5FFF; 0x08..0x0C select an RTC register
    uint8_t rtcLatch[5] = {};
    // The last value written to 0x6000-0x7FFF; a 1 after a 0 latches the clock. 0 at power-on, as in ares: the game only
    // ever writes a 1 (GbPak_EnableRamAccess), so that first 1 has to latch.
    uint8_t rtcLatchWrite = 0;
    int64_t rtcBase = 0;
    int64_t rtcEpoch = 0;
    bool rtcFixed = false;
    uint8_t rtcFlags = 0; // halt (bit 6) and day carry (bit 7), as last written
    // Japanese or Korean (Japanese or Korean) cartridge: 'ram' is the cartridge's own RAM; Stadium sees 'view', the western
    // layout of it. 'gen2' says which Gold/Silver/Crystal it is (None: Japanese Red/Green/Blue/Yellow).
    bool japaneseOrKorean = false;
    Port::Gen2Cart gen2 = Port::Gen2Cart::None;
    std::vector<uint8_t> view;
    bool viewValid = false;
    bool viewWritten = false;
    Port::GbJpSaveMap jpMap;
    Port::Gen2SaveMap gen2Map;
};

int64_t RtcNow(const Cart& c) {
    return c.rtcFixed || (c.rtcFlags & 0x40) ? c.rtcBase : c.rtcBase + ((int64_t)time(nullptr) - c.rtcEpoch);
}

// The clock starts at the host's local time of day (day counter from the Unix day number, as ares does when its
// time.rtc holds no timestamp), or at PORT_GB_RTC seconds and stays there.
void RtcInit(Cart& c) {
    const char* e = getenv("PORT_GB_RTC");
    time_t t = time(nullptr);
    c.rtcEpoch = (int64_t)t;
    if (e != nullptr && *e) {
        c.rtcFixed = true;
        c.rtcBase = strtoll(e, nullptr, 0);
        return;
    }
    struct tm local = *localtime(&t);
    c.rtcBase = (int64_t)(((int64_t)t / 86400) % 512) * 86400 + local.tm_hour * 3600 + local.tm_min * 60 + local.tm_sec;
}

void RtcLatch(Cart& c) {
    int64_t v = RtcNow(c);
    int64_t day = v / 86400;
    c.rtcLatch[0] = (uint8_t)(v % 60);
    c.rtcLatch[1] = (uint8_t)(v / 60 % 60);
    c.rtcLatch[2] = (uint8_t)(v / 3600 % 24);
    c.rtcLatch[3] = (uint8_t)(day & 0xFF);
    c.rtcLatch[4] = (uint8_t)(((day >> 8) & 1) | (c.rtcFlags & 0x40) | (day >= 512 ? 0x80 : (c.rtcFlags & 0x80)));
}

void RtcWrite(Cart& c, uint32_t reg, uint8_t v) {
    int64_t now = RtcNow(c);
    int64_t sec = now % 60, min = now / 60 % 60, hour = now / 3600 % 24, day = now / 86400 % 512;
    switch (reg) {
        case 0: sec = v % 60; break;
        case 1: min = v % 60; break;
        case 2: hour = v % 24; break;
        case 3: day = (day & 0x100) | v; break;
        default: day = (day & 0xFF) | ((int64_t)(v & 1) << 8); c.rtcFlags = v & 0xC0; break;
    }
    c.rtcBase = ((day * 24 + hour) * 60 + min) * 60 + sec;
    c.rtcEpoch = (int64_t)time(nullptr);
}

std::mutex gLock;
Cart gCarts[4];
bool gLoaded = false;
const OSPfs* gRawPfs[4] = {}; // the GB Tower's Transfer Pak handles: the cartridge's RAM as it is

bool RegionCompat() {
    const char* e = getenv("PORT_GB_REGION_COMPAT");
    return e == nullptr || strcmp(e, "0") != 0;
}

uint8_t Sum(const uint8_t* p, size_t n) {
    uint8_t sum = 0;
    while (n--) sum = static_cast<uint8_t>(sum + *p++);
    return static_cast<uint8_t>(~sum);
}

// The western view of a Japanese or Korean cartridge's RAM. Checksums the cartridge fails stay wrong in the view, so that
// Stadium treats a blank or damaged save as it would on the cartridge.
void EnsureView(Cart& c) {
    if (c.viewValid) {
        return;
    }
    if (c.gen2 != Port::Gen2Cart::None) {
        c.view.assign(Port::kGen2ViewSize, 0);
        Port::Gen2CartToWestern(c.gen2, c.ram.data(), c.ram.size(), c.view.data(), c.gen2Map);
        c.viewValid = true;
        return;
    }
    c.view.assign(Port::kGbSaveSize, 0);
    Port::JapaneseSaveToWestern(c.ram.data(), c.view.data(), c.jpMap);
    const uint8_t* jp = c.ram.data();
    uint8_t* v = c.view.data();
    if (jp[0x3594] != Sum(jp + 0x2598, 0x3594 - 0x2598)) {
        v[0x3523] ^= 0xFF;
    }
    if (jp[0x2842] & 0x80) {
        for (int bank = 0x4000; bank <= 0x6000; bank += 0x2000) {
            if (jp[bank + 0x1598] != Sum(jp + bank, 0x1598)) {
                v[bank + 0x1A4C] ^= 0xFF;
            }
        }
    }
    c.viewValid = true;
}

// After Stadium wrote to the view: the cartridge's RAM in its own layout.
void ApplyViewWrites(Cart& c) {
    if (!c.viewWritten) {
        return;
    }
    c.viewWritten = false;
    const std::vector<uint8_t> before = c.ram;
    if (c.gen2 != Port::Gen2Cart::None) {
        Port::WesternToGen2Cart(c.view.data(), c.ram.data(), c.ram.size(), c.gen2Map);
    } else {
        Port::WesternSaveToJapanese(c.view.data(), c.ram.data(), c.jpMap);
    }
    if (c.ram != before) {
        c.ramDirty = true;
    }
}

void PatchRegion(std::vector<uint8_t>& rom) {
    if (!RegionCompat()) {
        return;
    }
    if (rom.size() < 0x150 || rom[0x14A] != 1) {
        return;
    }
    // European Gen 1 titles: "POKEMON RED" / "POKEMON BLUE" + manufacturer code, "POKEMON YEL" + "APSx"
    const char* title = (const char*)&rom[0x134];
    const char* us = nullptr;
    if (memcmp(title, "POKEMON YEL", 11) == 0 && memcmp(title, "POKEMON YELLOW", 14) != 0) {
        us = "POKEMON YELLOW";
    } else if (memcmp(title, "POKEMON RED", 11) == 0 && title[11] != 0) {
        us = "POKEMON RED";
    } else if (memcmp(title, "POKEMON BLUE", 12) == 0 && title[12] != 0) {
        us = "POKEMON BLUE";
    }
    if (us == nullptr) {
        return;
    }
    memset(&rom[0x134], 0, 15); // keep 0x143 (CGB flag)
    memcpy(&rom[0x134], us, strlen(us));
    uint8_t sum = 0; // header checksum over 0x134-0x14C
    for (int i = 0x134; i <= 0x14C; i++) {
        sum = sum - rom[i] - 1;
    }
    rom[0x14D] = sum;
    fprintf(stderr, "[gbpak] presenting the cartridge as \"%s\" (PORT_GB_REGION_COMPAT=0 to turn off)\n", us);
}

void LoadCarts() {
    if (gLoaded) {
        return;
    }
    gLoaded = true;
    static const char* romVars[4] = { "PORT_GB_ROM", "PORT_GB_ROM2", "PORT_GB_ROM3", "PORT_GB_ROM4" };
    static const char* saveVars[4] = { "PORT_GB_SAVE", "PORT_GB_SAVE2", "PORT_GB_SAVE3", "PORT_GB_SAVE4" };
    for (int ch = 0; ch < 4; ch++) {
        const char* romPath = getenv(romVars[ch]);
        if (romPath == nullptr || *romPath == 0) {
            continue;
        }
        FILE* f = Port::OpenFileUtf8(romPath, "rb");
        if (f == nullptr) {
            fprintf(stderr, "[gbpak] cannot open %s\n", romPath);
            continue;
        }
        Cart& c = gCarts[ch];
        fseek(f, 0, SEEK_END);
        c.rom.resize((size_t)ftell(f));
        fseek(f, 0, SEEK_SET);
        if (fread(c.rom.data(), 1, c.rom.size(), f) != c.rom.size() || c.rom.size() < 0x8000) {
            fclose(f);
            fprintf(stderr, "[gbpak] %s is not a Game Boy ROM\n", romPath);
            c.rom.clear();
            continue;
        }
        fclose(f);
        switch (c.rom[0x147]) {
            case 0x01: case 0x02: case 0x03: c.mbc = 1; break;
            case 0x0F: case 0x10: case 0x11: case 0x12: case 0x13: c.mbc = 3; break;
            case 0x19: case 0x1A: case 0x1B: case 0x1C: case 0x1D: case 0x1E: c.mbc = 5; break;
            default: c.mbc = 0; break;
        }
        static const uint32_t ramSizes[] = { 0, 0x800, 0x2000, 0x8000, 0x20000, 0x10000 };
        uint8_t rs = c.rom[0x149];
        c.ram.assign(rs < 6 ? ramSizes[rs] : 0, 0xFF);
        const char* sp = getenv(saveVars[ch]);
        if (sp != nullptr && *sp) {
            c.savePath = sp;
        } else {
            c.savePath = romPath;
            size_t dot = c.savePath.find_last_of('.');
            c.savePath = (dot == std::string::npos ? c.savePath : c.savePath.substr(0, dot)) + ".sav";
        }
        const std::vector<uint8_t>& saved = c.watch.Start(std::filesystem::u8path(c.savePath));
        if (!saved.empty()) {
            const size_t n = std::min(saved.size(), c.ram.size());
            std::copy_n(saved.begin(), n, c.ram.begin());
            fprintf(stderr, "[gbpak] controller %d: save %s (%zu bytes)\n", ch + 1, c.savePath.c_str(), n);
        } else {
            fprintf(stderr, "[gbpak] controller %d: no save file %s (empty battery RAM)\n", ch + 1, c.savePath.c_str());
        }
        PatchRegion(c.rom);
        if (RegionCompat() && c.ram.size() == Port::kGbSaveSize && Port::IsJapaneseGen1Rom(c.rom.data(), c.rom.size())) {
            c.rom = Port::WesternRomImage(c.rom);
            c.mbc = c.rom[0x147] == 0x13 ? 3 : c.mbc;
            c.japaneseOrKorean = true;
            fprintf(stderr, "[gbpak] controller %d: Japanese cartridge, presented as a western one (%zu KB ROM image, "
                            "save in the western layout; PORT_GB_REGION_COMPAT=0 to turn off)\n", ch + 1, c.rom.size() / 1024);
        } else if (RegionCompat() && (c.ram.size() == Port::kGen2ViewSize || c.ram.size() == 2 * Port::kGen2ViewSize) &&
                   (c.gen2 = Port::DetectGen2Cart(c.rom.data(), c.rom.size())) != Port::Gen2Cart::None) {
            c.rom = Port::WesternGen2RomImage(c.rom);
            c.japaneseOrKorean = true;
            fprintf(stderr, "[gbpak] controller %d: %s cartridge, presented as a western one "
                            "(save in the western layout; PORT_GB_REGION_COMPAT=0 to turn off)\n", ch + 1,
                    Port::Gen2CartName(c.gen2));
        }
        RtcInit(c);
        c.present = true;
        c.loaded = true;
        fprintf(stderr, "[gbpak] controller %d: %s, MBC%d, ROM %zu KB, RAM %zu KB\n", ch + 1, romPath, c.mbc,
                c.rom.size() / 1024, c.ram.size() / 1024);
    }
}

// Whether another program changed the cartridge's save file (`now`: compare the contents at once, before a write).
bool Disturbed(Cart& c, bool now = false) {
    if (!c.disturbed && !c.savePath.empty() && (now ? c.watch.ChangedNow() : c.watch.Changed())) {
        c.disturbed = true;
        fprintf(stderr, "[gbpak] controller %d: another program changed the save file while the game was running; it is "
                        "left as it is and the cartridge reports an error until the next start\n", (int)(&c - gCarts) + 1);
    }
    return c.disturbed;
}

void FlushSave(Cart& c) {
    if (!c.ramDirty || c.savePath.empty() || Disturbed(c, true)) {
        return;
    }
    std::string error;
    if (Port::WriteProtectedSave(std::filesystem::u8path(c.savePath), c.ram.data(), c.ram.size(), error)) {
        c.ramDirty = false;
        c.watch.Wrote(c.ram.data(), c.ram.size());
        Port_SaveWritten();
    } else {
        Port::ReportSaveFailure(error);
        fprintf(stderr, "[gbpak] SAVE FAILED: %s\n", error.c_str());
    }
}

uint8_t BusRead(Cart& c, uint32_t a, bool raw) {
    if (a < 0x4000) {
        return c.rom[a % c.rom.size()];
    }
    if (a < 0x8000) {
        size_t off = (size_t)c.romBank * 0x4000 + (a - 0x4000);
        return c.rom[off % c.rom.size()];
    }
    if (a >= 0xA000 && a < 0xC000) {
        if (c.mbc == 3 && c.ramEnabled && c.rtcSelect >= 0x08) {
            return c.rtcSelect <= 0x0C ? c.rtcLatch[c.rtcSelect - 0x08] : 0xFF;
        }
        if (!c.ramEnabled || c.ram.empty()) {
            return 0xFF;
        }
        size_t off = ((size_t)c.ramBank * 0x2000 + (a - 0xA000)) % c.ram.size();
        if (c.japaneseOrKorean && !raw) {
            EnsureView(c);
            return c.view[off % c.view.size()]; // the view is the western cartridge's 32 KB
        }
        return c.ram[off];
    }
    return 0xFF;
}

void BusWrite(Cart& c, uint32_t a, uint8_t v, bool raw) {
    if (a < 0x2000) {
        c.ramEnabled = (v & 0x0F) == 0x0A;
    } else if (a < 0x4000) {
        if (c.mbc == 5) {
            if (a < 0x3000) {
                c.romBank = (c.romBank & 0x100) | v;
            } else {
                c.romBank = (c.romBank & 0xFF) | ((uint32_t)(v & 1) << 8);
            }
        } else if (c.mbc == 3) {
            c.romBank = (v & 0x7F) ? (v & 0x7F) : 1;
        } else if (c.mbc == 1) {
            c.romBank = (c.romBank & 0x60) | ((v & 0x1F) ? (v & 0x1F) : 1);
        }
    } else if (a < 0x6000) {
        if (c.mbc == 5) {
            c.ramBank = v & 0x0F;
        } else if (c.mbc == 3) {
            c.ramBank = v & (c.ram.size() > 0x8000 ? 0x07 : 0x03); // 64 KB (Japanese Crystal, MBC30): 8 banks
            c.rtcSelect = v; // 0x08-0x0C select the RTC registers
        } else if (c.mbc == 1) {
            if (c.mbc1Mode) {
                c.ramBank = v & 3;
            } else {
                c.romBank = (c.romBank & 0x1F) | ((uint32_t)(v & 3) << 5);
            }
        }
    } else if (a < 0x8000) {
        if (c.mbc == 1) {
            c.mbc1Mode = v & 1;
        } else if (c.mbc == 3) {
            if (c.rtcLatchWrite == 0 && v == 1) {
                RtcLatch(c);
            }
            c.rtcLatchWrite = v;
        }
    } else if (a >= 0xA000 && a < 0xC000) {
        if (c.mbc == 3 && c.rtcSelect >= 0x08) {
            if (c.ramEnabled && c.rtcSelect <= 0x0C) {
                RtcWrite(c, c.rtcSelect - 0x08, v);
            }
            return;
        }
        if (c.ramEnabled && !c.ram.empty()) {
            size_t off = ((size_t)c.ramBank * 0x2000 + (a - 0xA000)) % c.ram.size();
            if (c.japaneseOrKorean && !raw) {
                EnsureView(c);
                c.view[off % c.view.size()] = v;
                c.viewWritten = true;
                return;
            }
            if (c.japaneseOrKorean) {
                c.viewValid = false; // the game changed its RAM: rebuild the view on Stadium's next access
            }
            if (c.ram[off] != v) {
                c.ram[off] = v;
                c.ramDirty = true;
            }
        }
    }
}

// PORT_GB_UNPLUG: the windows (game frames) in which a controller's Transfer Pak is out.
struct UnplugWindow {
    int channel;
    char what; // 'p' the Transfer Pak, 'c' only the cartridge, 'w' nothing is out, but writes fail
    uint64_t from;
    uint64_t to; // 0: never put back
};
std::vector<UnplugWindow> gUnplug;
bool gUnplugParsed = false;

void ParseUnplug() {
    gUnplugParsed = true;
    const char* e = getenv("PORT_GB_UNPLUG");
    if (e == nullptr) {
        return;
    }
    std::string list(e);
    size_t at = 0;
    while (at < list.size()) {
        size_t end = list.find(',', at);
        if (end == std::string::npos) {
            end = list.size();
        }
        std::string item = list.substr(at, end - at);
        at = end + 1;
        size_t colon = item.find(':');
        size_t dash = item.find('-');
        if (colon == std::string::npos || dash == std::string::npos || dash < colon) {
            fprintf(stderr, "[gbpak] PORT_GB_UNPLUG: cannot read \"%s\" (<controller>:<from>-<to>)\n", item.c_str());
            continue;
        }
        int ch = atoi(item.c_str()) - 1;
        if (ch < 0 || ch > 3) {
            continue;
        }
        const char what = item.find('c') < colon ? 'c' : item.find('w') < colon ? 'w' : 'p';
        gUnplug.push_back({ ch, what, strtoull(item.c_str() + colon + 1, nullptr, 10), strtoull(item.c_str() + dash + 1, nullptr, 10) });
        fprintf(stderr, "[gbpak] controller %d: %s from game frame %llu%s\n", ch + 1,
                what == 'c' ? "cartridge out" : what == 'w' ? "writes fail" : "Transfer Pak out",
                (unsigned long long)gUnplug.back().from, gUnplug.back().to ? "" : " for good");
    }
}

// Puts the pak in or out as the game frame says (gLock held). A pak that comes back has its mapper at power-on.
void ApplyUnplug() {
    if (!gUnplugParsed) {
        ParseUnplug();
    }
    if (gUnplug.empty()) {
        return;
    }
    const uint64_t frame = Port_RouteFrame();
    for (int ch = 0; ch < 4; ch++) {
        Cart& c = gCarts[ch];
        if (!c.loaded) {
            continue;
        }
        bool out = false;
        bool cartOut = false;
        c.badContact = false;
        for (const UnplugWindow& w : gUnplug) {
            if (w.channel == ch && frame >= w.from && (w.to == 0 || frame < w.to)) {
                (w.what == 'c' ? cartOut : w.what == 'w' ? c.badContact : out) = true;
            }
        }
        if (cartOut != c.cartOut) {
            c.cartOut = cartOut;
            c.cartPulled = true;
            c.power = false;
            c.ramEnabled = false;
            c.romBank = 1;
            c.ramBank = 0;
            c.mbc1Mode = 0;
            fprintf(stderr, "[gbpak] controller %d: cartridge %s (game frame %llu)\n", ch + 1, cartOut ? "pulled out" : "put back",
                    (unsigned long long)frame);
        }
        if (out && c.present) {
            c.present = false;
            c.power = false;
            fprintf(stderr, "[gbpak] controller %d: Transfer Pak pulled out (game frame %llu)\n", ch + 1, (unsigned long long)frame);
        } else if (!out && !c.present) {
            c.present = true;
            c.ramEnabled = false;
            c.romBank = 1;
            c.ramBank = 0;
            c.mbc1Mode = 0;
            fprintf(stderr, "[gbpak] controller %d: Transfer Pak put back (game frame %llu)\n", ch + 1, (unsigned long long)frame);
        }
    }
}

Cart* CartFor(OSPfs* pfs) {
    ApplyUnplug();
    if (pfs == nullptr || pfs->channel < 0 || pfs->channel > 3) {
        return nullptr;
    }
    Cart& c = gCarts[pfs->channel];
    return c.present ? &c : nullptr;
}

// What osGbpakGetStatus reports for the cartridge slot (0, or the error it ends with). The pulled bit is reported once.
s32 CartSlotStatus(Cart& c, u8* status) {
    if (c.cartOut) {
        *status = 0;
        return PFS_ERR_NO_GBCART;
    }
    *status = OS_GBPAK_GBCART_ON | OS_GBPAK_RSTB_STATUS | (c.power ? OS_GBPAK_POWER : 0);
    if (c.cartPulled) {
        c.cartPulled = false;
        *status |= OS_GBPAK_GBCART_PULL;
        return PFS_ERR_NEW_GBCART;
    }
    return 0;
}

} // namespace

extern "C" {

s32 osPfsIsPlug(OSMesgQueue*, u8* pattern) {
    std::lock_guard<std::mutex> g(gLock);
    LoadCarts();
    ApplyUnplug();
    *pattern = 0;
    for (int ch = 0; ch < 4; ch++) {
        if (gCarts[ch].present) {
            *pattern |= (u8)(1 << ch);
        }
    }
    return 0;
}

s32 osGbpakInit(OSMesgQueue* mq, OSPfs* pfs, int channel) {
    std::lock_guard<std::mutex> g(gLock);
    LoadCarts();
    ApplyUnplug();
    pfs->queue = mq;
    pfs->channel = channel;
    pfs->status = 0;
    pfs->activebank = 0;
    if (channel < 0 || channel > 3 || !gCarts[channel].present) {
        return PFS_ERR_NOPACK;
    }
    pfs->status = PFS_GBPAK_INITIALIZED;
    return 0;
}

s32 osGbpakPower(OSPfs* pfs, s32 flag) {
    std::lock_guard<std::mutex> g(gLock);
    Cart* c = CartFor(pfs);
    if (c == nullptr) {
        return PFS_ERR_NOPACK;
    }
    if (getenv("PORT_TRACE_GBPAK")) fprintf(stderr, "[gbpak-trace] power channel=%d flag=%d\n", pfs->channel, (int)flag);
    c->power = flag != 0 && !c->cartOut;
    if (!c->power) {
        FlushSave(*c);
    }
    return Disturbed(*c) ? PFS_ERR_CONTRFAIL : 0;
}

int Port_GbSaveDisturbed(int port) {
    std::lock_guard<std::mutex> g(gLock);
    return port >= 0 && port < 4 && gCarts[port].disturbed;
}

s32 osGbpakGetStatus(OSPfs* pfs, u8* status) {
    std::lock_guard<std::mutex> g(gLock);
    Cart* c = CartFor(pfs);
    if (c == nullptr) {
        *status = 0;
        return PFS_ERR_NOPACK;
    }
    if (Disturbed(*c)) {
        *status = 0;
        return PFS_ERR_CONTRFAIL;
    }
    return CartSlotStatus(*c, status);
}

s32 osGbpakReadWrite(OSPfs* pfs, u16 flag, u16 address, u8* buffer, u16 size) {
    std::lock_guard<std::mutex> g(gLock);
    Cart* c = CartFor(pfs);
    if (c == nullptr) {
        return PFS_ERR_NOPACK;
    }
    if (Disturbed(*c)) {
        return PFS_ERR_CONTRFAIL;
    }
    if (c->cartOut) { // the open bus: the pak answers, so there is no error
        if (flag == OS_READ) {
            memset(buffer, 0xFF, size);
        }
        return 0;
    }
    if (c->badContact && flag != OS_READ && address >= 0xA000 && size > 0x20) {
        return PFS_ERR_CONTRFAIL;
    }
    const bool raw = c->japaneseOrKorean && (gRawPfs[pfs->channel] == pfs);
    for (u32 i = 0; i < size; i++) {
        if (flag == OS_READ) {
            buffer[i] = BusRead(*c, (u32)address + i, raw);
        } else {
            BusWrite(*c, (u32)address + i, buffer[i], raw);
        }
    }
    ApplyViewWrites(*c);
    if (getenv("PORT_TRACE_GBPAK") && flag == OS_READ && (address < 0x8000 || size >= 0x100)) {
        unsigned sum = 0;
        for (unsigned i = 0; i < size; i++) sum += buffer[i];
        fprintf(stderr, "[gbpak-trace] read channel=%d addr=%04x size=%04x rombank=%u rambank=%u sum=%x\n",
                pfs->channel, address, size, c->romBank, c->ramBank, sum);
    }
    if (flag != OS_READ) {
        FlushSave(*c);
    }
    return c->disturbed ? PFS_ERR_CONTRFAIL : 0;
}

s32 osGbpakReadId(OSPfs* pfs, OSGbpakId* id, u8* status) {
    std::lock_guard<std::mutex> g(gLock);
    Cart* c = CartFor(pfs);
    if (c == nullptr) {
        *status = 0;
        return PFS_ERR_NOPACK;
    }
    if (Disturbed(*c)) {
        *status = 0;
        return PFS_ERR_CONTRFAIL;
    }
    if (c->cartOut) {
        return CartSlotStatus(*c, status);
    }
    c->cartPulled = false; // libultra asks for the status again when the first answer is a changed cartridge
    c->power = true; // libultra powers the cartridge on to read the header
    *status = OS_GBPAK_GBCART_ON | OS_GBPAK_RSTB_STATUS | OS_GBPAK_POWER;
    const uint8_t* h = &c->rom[0x100];
    auto be16 = [](const uint8_t* p) { return (u16)((p[0] << 8) | p[1]); };
    id->fixed1 = be16(h + 0x00);
    id->start_address = be16(h + 0x02);
    memcpy(id->nintendo_chr, h + 0x04, sizeof(id->nintendo_chr));
    memcpy(id->game_title, h + 0x34, sizeof(id->game_title));
    id->company_code = be16(h + 0x44);
    id->body_code = h[0x46];
    id->cart_type = h[0x47];
    id->rom_size = h[0x48];
    id->ram_size = h[0x49];
    id->country_code = h[0x4A];
    id->fixed2 = h[0x4B];
    id->version = h[0x4C];
    id->isum = h[0x4D];
    id->sum = be16(h + 0x4E);
    return 0;
}

s32 osGbpakCheckConnector(OSPfs* pfs, u8* status) {
    std::lock_guard<std::mutex> g(gLock);
    Cart* c = CartFor(pfs);
    if (c == nullptr) {
        *status = 0;
        return PFS_ERR_NOPACK;
    }
    if (Disturbed(*c)) {
        *status = 0;
        return PFS_ERR_CONTRFAIL;
    }
    if (c->cartOut) {
        return CartSlotStatus(*c, status);
    }
    c->cartPulled = false;
    c->power = true; // libultra powers the cartridge on to read and compare the header through the connector
    *status = OS_GBPAK_GBCART_ON | OS_GBPAK_RSTB_STATUS | OS_GBPAK_POWER;
    return 0;
}

// The GB Tower's Transfer Pak handle (gb_tower_emulator_7F9A0.c): it loads the cartridge into the Game Boy it runs,
// so a Japanese or Korean cartridge's RAM goes to it as it is, not in the western layout the rest of Stadium reads.
void Port_GbPakRawSave(void* handle) {
    std::lock_guard<std::mutex> g(gLock);
    const OSPfs* pfs = static_cast<const OSPfs*>(handle);
    if (pfs != nullptr && pfs->channel >= 0 && pfs->channel < 4) {
        gRawPfs[pfs->channel] = pfs;
    }
}

// Direct access for a host-side Game Boy core (GB Tower): the cartridge bus of controller 'channel'.
int Port_GbCartPresent(int channel) {
    std::lock_guard<std::mutex> g(gLock);
    LoadCarts();
    ApplyUnplug();
    return channel >= 0 && channel < 4 && gCarts[channel].present;
}
// Whether the cartridge is a Japanese or Korean one, which the game sees as a western one (the area map's Pokémon Blue).
int Port_GbCartIsJapaneseOrKorean(int channel) {
    std::lock_guard<std::mutex> g(gLock);
    LoadCarts();
    return channel >= 0 && channel < 4 && gCarts[channel].japaneseOrKorean;
}
uint8_t Port_GbCartRead(int channel, uint32_t address) {
    std::lock_guard<std::mutex> g(gLock);
    ApplyUnplug();
    return gCarts[channel].present && !gCarts[channel].cartOut ? BusRead(gCarts[channel], address, true) : 0xFF;
}
void Port_GbCartWrite(int channel, uint32_t address, uint8_t value) {
    std::lock_guard<std::mutex> g(gLock);
    ApplyUnplug();
    if (gCarts[channel].present && !gCarts[channel].cartOut) {
        BusWrite(gCarts[channel], address, value, true);
    }
}
void Port_GbCartFlush(int channel) {
    std::lock_guard<std::mutex> g(gLock);
    if (gCarts[channel].present) {
        FlushSave(gCarts[channel]);
    }
}

} // extern "C"

// Mobile Stadium's records for a cartridge (game/src/585D0.c). The Japanese Pokémon Crystal keeps them in battery RAM
// that the US cartridge doesn't have (and a US cartridge's RAM at those addresses holds boxes), so they are kept in a
// file next to the cartridge's save: <save>.mobile, never in the save itself, which stays valid for the Game Boy game.
//   0x00  "PSMB"                      0x04  u32 version (1)           0x08  u32 Dld size (0x1000)
//   0x0C  u32 Ptp size (0x220)        0x10  u8 profile count (0/1)    0x14  u32 CRC-32 of the two blocks
//   0x40  Dld block (rules and teams)  0x40 + Dld size: Ptp block (the profile)
// Integers are little-endian; the blocks are the game's records in host byte order (little-endian on every host).
namespace {
constexpr uint32_t kMobileMagic = 0x424D5350; // "PSMB"
constexpr uint32_t kMobileVersion = 1;
constexpr size_t kMobileHeader = 0x40;

uint32_t MobileCrc(const uint8_t* p, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    while (n--) {
        crc ^= *p++;
        for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1)));
    }
    return crc;
}
void MobilePut32(uint8_t* p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (8 * i)); }
uint32_t MobileGet32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
} // namespace

extern "C" {
// Fills dld[dldSize], ptp[ptpSize] and *profileCount from the cartridge's sidecar. 0 when there is none, or it is not a
// valid sidecar of these sizes (the caller then starts a new one).
int Port_GbMobileLoad(int channel, uint8_t* dld, uint32_t dldSize, uint8_t* ptp, uint32_t ptpSize, uint8_t* profileCount) {
    std::lock_guard<std::mutex> g(gLock);
    if (channel < 0 || channel > 3 || !gCarts[channel].present || gCarts[channel].savePath.empty()) {
        return 0;
    }
    FILE* f = Port::OpenFileUtf8((gCarts[channel].savePath + ".mobile").c_str(), "rb");
    if (f == nullptr) {
        return 0;
    }
    std::vector<uint8_t> data(kMobileHeader + dldSize + ptpSize + 1);
    size_t n = fread(data.data(), 1, data.size(), f);
    fclose(f);
    if (n != kMobileHeader + dldSize + ptpSize || MobileGet32(&data[0]) != kMobileMagic ||
        MobileGet32(&data[4]) != kMobileVersion || MobileGet32(&data[8]) != dldSize || MobileGet32(&data[12]) != ptpSize ||
        MobileGet32(&data[0x14]) != ~MobileCrc(&data[kMobileHeader], dldSize + ptpSize)) {
        fprintf(stderr, "[gbpak] controller %d: %s.mobile is not a valid Mobile Stadium file; starting a new one\n", channel + 1,
                gCarts[channel].savePath.c_str());
        return 0;
    }
    memcpy(dld, &data[kMobileHeader], dldSize);
    memcpy(ptp, &data[kMobileHeader + dldSize], ptpSize);
    *profileCount = data[0x10];
    return 1;
}

// The path of the Mobile Stadium file of controller 'channel's cartridge (<save>.mobile) with 'suffix' appended, in out
// (size bytes). 0 when the controller has no cartridge with a save.
int Port_GbMobilePath(int channel, const char* suffix, char* out, size_t size) {
    std::lock_guard<std::mutex> g(gLock);
    if (channel < 0 || channel > 3 || !gCarts[channel].present || gCarts[channel].savePath.empty()) {
        return 0;
    }
    return snprintf(out, size, "%s.mobile%s", gCarts[channel].savePath.c_str(), suffix) < (int)size;
}

void Port_GbMobileStore(int channel, const uint8_t* dld, uint32_t dldSize, const uint8_t* ptp, uint32_t ptpSize, uint8_t profileCount) {
    std::lock_guard<std::mutex> g(gLock);
    if (channel < 0 || channel > 3 || !gCarts[channel].present || gCarts[channel].savePath.empty()) {
        return;
    }
    std::vector<uint8_t> data(kMobileHeader + dldSize + ptpSize, 0);
    MobilePut32(&data[0], kMobileMagic);
    MobilePut32(&data[4], kMobileVersion);
    MobilePut32(&data[8], dldSize);
    MobilePut32(&data[12], ptpSize);
    data[0x10] = profileCount;
    memcpy(&data[kMobileHeader], dld, dldSize);
    memcpy(&data[kMobileHeader + dldSize], ptp, ptpSize);
    MobilePut32(&data[0x14], ~MobileCrc(&data[kMobileHeader], dldSize + ptpSize));
    std::string error;
    if (!Port::WriteProtectedSave(std::filesystem::u8path(gCarts[channel].savePath + ".mobile"), data.data(), data.size(), error)) {
        Port::ReportSaveFailure(error);
        fprintf(stderr, "[gbpak] MOBILE SAVE FAILED: %s\n", error.c_str());
    }
}
} // extern "C"
