// A European ROM of the game, loaded beside the US ROM the port runs: its text archive, its pictures with words on
// them (texture archives) and its announcer (voice sample banks, their sound fonts and the sequence and sample bank
// tables) take the place of the US ones, while code and every other piece of data still come from the US ROM. The European ROMs are other builds of the same game, so
// their data sits at other addresses: language_rom.cpp holds those addresses per ROM (tools/lang_rom/find_addrs.py
// finds them) and the game reaches the language ROM's bytes at cartridge offset kLanguageRomBase and up.
#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
#include <string>

namespace Port {
// Loads `path` as the language ROM. "" when it is one the port knows (Spanish, French, German, Italian), else a short
// reason; the language ROM is then left out.
std::string LoadLanguageRom(const char* path);
// The two-letter code (es, fr, de, it) of the language ROM at `path`, "" when it is not one the port knows (it reads
// the whole file for its SHA-1)
const char* IdentifyLanguageRom(const std::string& path);
// The US ROM's text in `lang`: "" or "en" English, es, fr, de, it, pt an AI translation (the Latin-script columns of
// translation/en.csv; its empty cells keep the English string). The text archive is rebuilt with it, every file in a
// slot as large as its largest language (so the layout never changes and the Options can switch it in game), and the
// game reads it at PORT_TEXT_ARCHIVE_BASE. "" when done, else why not. Only without a language ROM (an official ROM
// comes first).
std::string LoadTextTranslation(const char* lang);
} // namespace Port

extern "C" {
#endif

// Cartridge offset the language ROM is seen at (the US ROM is 64 MiB)
#define PORT_LANGUAGE_ROM_BASE 0x04000000u
// Cartridge offset the AI-translated text archive is seen at (after the language ROM's 32 MiB)
#define PORT_TEXT_ARCHIVE_BASE 0x06000000u

// Whether a language ROM is loaded (and its two-letter code, "" without one)
int Port_LangRomActive(void);
const char* Port_LangRomCode(void);
// After the resident image is lifted (main.cpp): its few language-specific values become the language ROM's
void Port_LangRomPatchResident(void);
// Copies n bytes at cartridge offset `off` (PORT_LANGUAGE_ROM_BASE and up) to dst; 0 when off is not in it
int Port_LangRomRead(uint32_t off, void* dst, size_t n);
// The 19-word ROM table (36220.c, host order): the text archive and the archives of pictures with words on them are
// pointed at the language ROM's
void Port_LangRomPatchRomTable(int32_t* table, int count);
// Before the audio tables are swapped to host order (14640.c): the sequence, sound font and sample bank tables and
// the sequence-to-font table, still big-endian, become the language ROM's
void Port_LangRomPatchAudioTables(uint8_t* seqTable, uint8_t* fontTable, uint8_t* sampleTable, uint8_t* seqFontTable);
// The cartridge address the sequence (0), sound font (1) and sample bank (2) tables count from: the US one given, or
// the language ROM's
uint32_t Port_LangRomAudioBase(int kind, uint32_t usBase);

// The Options screen's Language row (fragment22_14B090.c): the choices (the language ROM's language alone, else
// English and the AI translations), the current one, the label and names as game text in capitals, and the switch
int Port_TextLanguageCount(void);
int Port_TextLanguageChoice(void);
const char* Port_TextLanguageLabel(void);
const char* Port_TextLanguageName(int choice);
void Port_TextLanguageSet(int choice);
// Copies text file `file` of the rebuilt text archive to dst (4CC20.c Port_TextArchiveReload); 0 without one
int Port_TextFileReload(int file, void* dst);

#ifdef __cplusplus
}
#endif
