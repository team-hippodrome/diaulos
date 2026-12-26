// Stadium 2's progress record (stadium2_progress.h): the C++ side of tools/save_editor.py.
#include "save_editor/stadium2_progress.h"

#include "launcher_text.h"
#include "save_file.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace Port {
namespace Stadium2Save {
namespace {

constexpr size_t kRecord = 3 * 0x4000 + 0x1A0; // bank 3 (Save_GetRecordBank(0x14)), record at +0x1A0 (Save_GetProgressRecord)
constexpr size_t kBackup = 0x10000;            // Save_FlushBank writes the backup copy 0x200 pages later
constexpr size_t kSize = 0x60;
constexpr size_t kRoundBase[2] = { 0x1C, 0x34 };

// host (little-endian) order, as the port's flash file holds the game's records
uint16_t Get16(const uint8_t* p) { return (uint16_t)(p[0] | p[1] << 8); }
uint32_t Get32(const uint8_t* p) { return (uint32_t)Get16(p) | (uint32_t)Get16(p + 2) << 16; }
void Put16(uint8_t* p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
void Put32(uint8_t* p, uint32_t v) { Put16(p, (uint16_t)v); Put16(p + 2, (uint16_t)(v >> 16)); }

uint16_t Checksum(const uint8_t* rec) {
    uint32_t sum = 0;
    for (size_t i = 0; i < kSize - 2; i++) sum += rec[i]; // Save_Checksum: every byte but the checksum's own two
    return (uint16_t)sum;
}

bool Valid(const uint8_t* rec) {
    return Get16(rec + kSize - 6) == 0x5033 && Get16(rec + kSize - 4) == 0x7630 && Get16(rec + kSize - 2) == Checksum(rec);
}

// the game's reset of the record (Save_ResetTypedRecord case 20): the six stages a new save has
void Reset(uint8_t* rec) {
    std::memset(rec, 0, kSize);
    rec[5] |= 1;
    uint32_t flags = 0;
    for (int bit : { 0x1C, 0x19, 0x18, 0x17, 0x1A, 0x1B }) flags |= 1u << bit; // Save_UnlockStage
    Put32(rec + 0x0C, flags);
    rec[0] |= 1;
}

void Seal(uint8_t* rec) {
    Put16(rec + kSize - 6, 0x5033); // Save_WriteFooter: "P3" "v0"
    Put16(rec + kSize - 4, 0x7630);
    Put16(rec + kSize - 2, Checksum(rec));
}

} // namespace

Round ClearedRound() {
    Round r;
    r.johto = 0xFFFF;
    r.kanto = 0x1FF;
    r.elite4 = 0xFFFF;
    r.littleCup = r.pokeCup = r.challengeCup = r.primeCup = 15;
    r.castleIntros = 0xFF;
    return r;
}

uint16_t GlcCupProgress(int cups) {
    cups = cups < 0 ? 0 : cups > 5 ? 5 : cups;
    const int demo = 0x8 | (cups >= 3 ? 0x1 : 0) | (cups >= 4 ? 0x4 : 0) | (cups >= 5 ? 0x2 : 0);
    return (uint16_t)(((1 << cups) - 1) | demo << 8);
}

int GlcCupCount(uint16_t progress) {
    int n = 0;
    while (n < 5 && (progress >> n & 1)) n++;
    return n;
}

namespace {
// <save>.glccup: "round1 0x...." / "round2 0x...." lines, as enhancements.cpp reads and writes them
std::string GlcCupPath(const std::string& save) { return save + ".glccup"; }

void LoadGlcCup(const std::string& save, uint16_t out[2]) {
    out[0] = out[1] = 0;
    FILE* f = fopen(GlcCupPath(save).c_str(), "r");
    if (f == nullptr) return;
    char key[16];
    int value;
    while (fscanf(f, "%15s %i", key, &value) == 2) {
        if (std::strcmp(key, "round1") == 0) out[0] = (uint16_t)value;
        else if (std::strcmp(key, "round2") == 0) out[1] = (uint16_t)value;
    }
    fclose(f);
}
} // namespace

bool File::Load(const std::string& path, std::string* error) {
    std::error_code ec;
    const auto p = std::filesystem::u8path(path);
    if (!std::filesystem::exists(p, ec)) {
        mImage.assign(kFlashSize, 0xFF); // an erased chip: the game makes its records at boot
    } else {
        std::ifstream f(p, std::ios::binary);
        mImage.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        if (!f && !f.eof()) {
            if (error) *error = TrF("Could not read {0}", path);
            return false;
        }
        if (mImage.size() != kFlashSize) {
            if (error) *error = TrF("Not a Stadium 2 save: it must be 128 KiB (this file is {0} bytes)", mImage.size());
            return false;
        }
    }
    mHadRecord = false;
    for (size_t off : { kRecord, kRecord + kBackup }) {
        if (Valid(mImage.data() + off)) {
            std::memcpy(mRec, mImage.data() + off, kSize);
            mHadRecord = true;
            break;
        }
    }
    if (!mHadRecord) Reset(mRec);
    LoadGlcCup(path, mGlcCup);
    return true;
}

Progress File::Get() const {
    Progress p;
    for (int i = 0; i < 2; i++) {
        const uint8_t* b = mRec + kRoundBase[i];
        Round& r = p.rounds[i];
        r.johto = Get16(b + 0);
        r.kanto = Get16(b + 2);
        r.elite4 = Get16(b + 4);
        r.littleCup = b[6];
        r.pokeCup = b[7];
        r.challengeCup = b[8];
        r.primeCup = b[9];
        r.rivalDefeated = b[0xA];
        r.rivalArrives = b[0xB];
        r.castleIntros = b[0xC];
        r.glcCup = mGlcCup[i];
    }
    p.round2 = (Get16(mRec + 6) & 1) != 0;
    p.stages = Get32(mRec + 0x0C);
    return p;
}

void File::Set(const Progress& p) {
    for (int i = 0; i < 2; i++) {
        uint8_t* b = mRec + kRoundBase[i];
        const Round& r = p.rounds[i];
        Put16(b + 0, r.johto);
        Put16(b + 2, r.kanto);
        Put16(b + 4, r.elite4);
        b[6] = r.littleCup;
        b[7] = r.pokeCup;
        b[8] = r.challengeCup;
        b[9] = r.primeCup;
        b[0xA] = r.rivalDefeated;
        b[0xB] = r.rivalArrives;
        b[0xC] = r.castleIntros;
        mGlcCup[i] = r.glcCup;
    }
    const uint16_t sw = Get16(mRec + 6);
    Put16(mRec + 6, p.round2 ? (uint16_t)(sw | 1) : (uint16_t)(sw & ~1));
    Put32(mRec + 0x0C, p.stages);
    Seal(mRec);
    std::memcpy(mImage.data() + kRecord, mRec, kSize);
    std::memcpy(mImage.data() + kRecord + kBackup, mRec, kSize);
}

bool File::Save(const std::string& path, std::string* error) {
    std::string e;
    if (!WriteProtectedSave(std::filesystem::u8path(path), mImage.data(), mImage.size(), e)) {
        if (error) *error = e;
        return false;
    }
    // the Cup format progress: no file while there is none, as the game leaves it
    uint16_t had[2];
    LoadGlcCup(path, had);
    if (mGlcCup[0] != had[0] || mGlcCup[1] != had[1]) {
        FILE* f = fopen(GlcCupPath(path).c_str(), "w");
        if (f == nullptr) {
            if (error) *error = TrF("Saved the save, but could not write {0}", GlcCupPath(path));
            return false;
        }
        fprintf(f, "round1 0x%04X\nround2 0x%04X\n", mGlcCup[0], mGlcCup[1]);
        fclose(f);
    }
    return true;
}

} // namespace Stadium2Save
} // namespace Port
