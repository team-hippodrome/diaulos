// Stadium 2's progress record in the cartridge save (the launcher's save editor, Debug > Save editor): the fields the
// debug ROM's Back Up Editor (fragment71) edits, as tools/save_editor.py has them. The record is save record type 20
// (func_80051138): flash bank 3 + 0x1A0, 0x60 bytes, with a backup copy 0x10000 bytes later, sealed with the magic
// "P3" "v0" and a sum of its bytes (Save_Checksum). The port's flash file (diaulos.flash) holds it in host order.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace Port {
namespace Stadium2Save {

constexpr size_t kFlashSize = 0x20000;

// The two rounds' progress (record +0x1C / +0x34), named as the Back Up Editor's rows
struct Round {
    uint16_t johto = 0;   // GYM LEADER-JYOTO: the Johto castle rooms beaten (bit 8 opens the Elite Four)
    uint16_t kanto = 0;   // GYM LEADER-KANTO
    uint16_t elite4 = 0;  // ELITE FOUR
    uint8_t littleCup = 0, pokeCup = 0, challengeCup = 0, primeCup = 0; // the cups' cleared bits
    uint8_t rivalDefeated = 0; // RIVAL DEFEATED
    uint8_t rivalArrives = 0;  // RIVAL ARRIVES: the Rival waits in White City
    uint8_t castleIntros = 0;  // GYMLEADER-DEMO: the castle's intros already seen (bit 0 Rocket, bit 1 Elite Four)
};

struct Progress {
    Round rounds[2];
    bool round2 = false;   // the main menu's round switch (bit 0 of the u16 at +6)
    uint32_t stages = 0;   // the Free Battle stage list's unlock bits (+0x0C, one per stage id 0x00-0x1D)
};

// The Back Up Editor's "everything" values (fragment71 func_8F3003A0), with Kanto bit 8 (func_800560F0 wants it)
Round ClearedRound();
constexpr uint32_t kAllStages = 0x3FFFFFFF;

class File {
  public:
    // Reads the flash file. A missing file is a blank save (the game makes its records at boot); false and *error
    // when the file cannot be read or is not 128 KiB.
    bool Load(const std::string& path, std::string* error);
    // the record was read from the save (primary or backup copy), not made up for a blank save
    bool HadRecord() const { return mHadRecord; }
    Progress Get() const;
    void Set(const Progress& p);
    // Writes both copies, sealed, through WriteProtectedSave (the previous file goes to <save>.backups).
    bool Save(const std::string& path, std::string* error);
    const std::vector<uint8_t>& Bytes() const { return mImage; }

  private:
    std::vector<uint8_t> mImage;
    uint8_t mRec[0x60] = {};
    bool mHadRecord = false;
};

} // namespace Stadium2Save
} // namespace Port
