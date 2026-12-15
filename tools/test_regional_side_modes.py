"""Run the production language table patch and Tower ink conversion on synthetic data."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def definition(source, prefix):
    start = source.index(prefix)
    return source[start:source.index('\n}', start) + 2]


class RegionalSideModes(unittest.TestCase):
    def run_cpp(self, source):
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory) / 'probe'
            subprocess.run(['c++', '-std=c++17', '-x', 'c++', '-', '-o', exe],
                           input=source, text=True, check=True)
            subprocess.run([exe], check=True)

    def test_language_archives(self):
        code = (ROOT / 'src/port/language_rom.cpp').read_text()
        header = (ROOT / 'src/port/language_rom.h').as_posix()
        entries = next(line for line in code.splitlines() if line.startswith('constexpr int kRomTableEntries'))
        self.run_cpp(f'#include "{header}"\n' + """
#include <cassert>
#include <cstring>
std::vector<uint8_t> gLangRom(8192), base(8192), gTextArchive;
struct Language { const char* code; uint32_t romTable; };
Language info = {"jp", 0};
Language* gLang = &info;
namespace Port { const uint8_t* RomData() { return base.data(); } }
""" + entries + '\n' + definition(code, 'uint32_t Be32(') + '\n'
                      + definition(code, 'void PutBe32(') + '\n'
                      + definition(code, 'extern "C" void Port_LangRomPatchRomTable(') + """
int main() {
    PutBe32(gLangRom, 4, 512);
    PutBe32(gLangRom, 12 * 4, 2048);
    for (int file : {125, 126, 322}) {
        int slot = 16 * (file + 1);
        PutBe32(base, 256 + slot, 6000 + file);
        PutBe32(base, 256 + slot + 4, 60 + file);
        PutBe32(gLangRom, 512 + slot, 7000 + file);
    }
    auto original = gLangRom;
    for (auto language : {"de", "jp"}) {
        info.code = language;
        int32_t table[19] = {};
        table[1] = 256;
        table[12] = 1024;
        Port_LangRomPatchRomTable(table, 19);
        assert(table[12] == 1024);
        assert(table[1] == PORT_LANGUAGE_ROM_BASE + 512);
        if (strcmp(language, "de") == 0) assert(original == gLangRom);
    }
    for (int file : {125, 322}) {
        auto slot = gLangRom.data() + 512 + 16 * (file + 1);
        uint32_t location = PORT_LANGUAGE_ROM_BASE + 512 + Be32(slot);
        assert(location == 256 + 6000 + file);
        assert(Be32(slot + 4) == 60 + file);
    }
    assert(Be32(gLangRom.data() + 512 + 16 * 127) == 7126);
}
""")

    def test_tower_palette(self):
        code = (ROOT / 'game/src/fragments/gb_tower_emulator/gb_tower_emulator_15877C0.c').read_text()
        self.run_cpp("""
#include <cassert>
using s32 = int;
using u8 = unsigned char;
""" + definition(code, 'static s32 TowerGlyphInk(') + """
int main() {
    for (int i = 0; i < 256; ++i) assert(TowerGlyphInk(i, 0) == (i & 15));
    assert(TowerGlyphInk(0x0F, 1) == 0);
    assert(TowerGlyphInk(0xF0, 1) == 0);
    assert(TowerGlyphInk(0xFF, 1) == 15);
    assert(TowerGlyphInk(0x88, 1) == 4);
}
""")


if __name__ == '__main__':
    unittest.main()
