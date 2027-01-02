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
#include <utility>
#include <vector>

namespace Port {
// Loads `path` as the language ROM. "" when it is one the port knows (Spanish, French, German, Italian), else a short
// reason; the language ROM is then left out.
std::string LoadLanguageRom(const char* path);
// The two-letter code (es, fr, de, it) of the language ROM at `path`, "" when it is not one the port knows (it reads
// the whole file for its SHA-1)
const char* IdentifyLanguageRom(const std::string& path);
// The US ROM's text in `lang`: "" or "en" English, es, fr, de, it, pt, jp, ko an AI translation (translation/en.csv's
// columns; its empty cells keep the English string; pt, jp and ko are drawn in the Unicode glyphs). The text archive is rebuilt with it, every file in a
// slot as large as its largest language (so the layout never changes and the Options can switch it in game), and the
// game reads it at PORT_TEXT_ARCHIVE_BASE. "" when done, else why not. Only without a language ROM (an official ROM
// comes first).
std::string LoadTextTranslation(const char* lang);
// The European and Japanese Stadium 2 ROMs in the US ROM `usRom`'s folder, as (code, path) in the project's language
// order (es, jp, de, fr, it): told apart by their headers' game codes, not hashed (LoadLanguageRom checks the SHA-1).
// The launcher offers them as language ROMs, as the Options' VOICE row offers them as announcers.
std::vector<std::pair<std::string, std::string>> FindLanguageRomsBeside(const std::string& usRom);
// The announcers a game started with these ROMs offers, as language codes: "en", then those of the European and Japanese
// ROMs found as LoadAnnouncer finds them (`languageRom` "" for none). For the launcher's Sound panel.
std::vector<std::string> AnnouncerLanguages(const std::string& usRom, const std::string& languageRom);
// Finds the announcers the player provided (the language ROM, European ROMs beside it or the US ROM `usRom`) and
// loads the chosen one (gPort.Announcer; PORT_ANNOUNCER=<en|es|de|fr|it>). After LoadLanguageRom.
void LoadAnnouncer(const std::string& usRom);
// What the announcer says in line `id` (Port_SubtitleText below), in the text's language and whatever the subtitles
// setting; "" for a silent one. `kana`: Japanese without kanji. And that language's code.
std::string AnnouncerScript(uint32_t id, const std::string& language, bool kana);
std::string AnnouncerScriptLanguage();
// The ROM with the original announcer in `language` ("en": the US one), "" for none. After LoadAnnouncer.
std::string AnnouncerRomFor(const std::string& language);
// The sound fonts and sample banks of an announcer's lines (sound fonts 5 and 6) as they are in a ROM file
struct AnnouncerSounds {
    std::vector<uint8_t> font[2], bank[2];
    int count[2]; // lines
};
std::string ReadAnnouncerSounds(const std::string& language, const std::string& rom, AnnouncerSounds& out); // "" when done
// Mobile Stadium's How to play photos, blank in the US and European ROMs, from a Japanese ROM beside the US one
// `usRom` (unless the Japanese ROM is the language ROM: its own are used). After LoadLanguageRom; "" when loaded,
// else why not
std::string LoadHowToPlayPictures(const std::string& usRom);
// My Room's Famicom, Super Famicom, PIPPI and PURIN poster models, which only the Japanese ROM has, from the Japanese
// language ROM or one beside the US ROM `usRom`. After LoadLanguageRom; "" when loaded, else why not
std::string LoadJapaneseDecorations(const std::string& usRom);
// UTF-8 as the game's text bytes in the language in use, for texts from outside (a mod's)
std::string GameText(const std::string& utf8);
// A nickname out of another game as the ten bytes the game keeps for one, with characters its texts do not use. "" when
// there is no glyph for one of them
std::string GameName(const std::string& utf8);
} // namespace Port

extern "C" {
#endif

// Cartridge offset the language ROM is seen at (the US ROM is 64 MiB), and the size of its window: all of its 64 MiB,
// since an archive the ROM table points at the language ROM lies past its first 32 MiB (entry 13, the JPEG pictures
// such as Mobile Stadium's How to play photos: 0x2298000 in the Japanese ROM, 0x2230000 in the European ones)
#define PORT_LANGUAGE_ROM_BASE 0x04000000u
#define PORT_LANGUAGE_ROM_SIZE 0x04000000u
// Cartridge offset the AI-translated text archive is seen at (after the language ROM and the two announcer windows,
// language_rom.cpp kAnnouncerWindow)
#define PORT_TEXT_ARCHIVE_BASE 0x0C000000u
// Cartridge offset the picture archive with the Japanese How to play photos is seen at (LoadHowToPlayPictures),
// after the text archive (well under 32 MiB)
#define PORT_PICTURE_ARCHIVE_BASE 0x0E000000u
// Cartridge offset the model archive with the Japanese My Room decorations is seen at (LoadJapaneseDecorations): the US
// ROM's 227 files, then the Japanese ones
#define PORT_MODEL_ARCHIVE_BASE 0x0F000000u
#define PORT_JP_DECOR_MODEL_FIRST 0xE3 // PIPPI poster, PURIN poster, Famicom, Super Famicom
#define PORT_JP_DECOR_PICTURES 0xE7    // My Room's list pictures: the Japanese texture files 0xE7 and 0xE9

// Whether the Japanese My Room decorations are loaded
int Port_JapaneseDecorationsFromRom(void);

// Whether How to play's photos are the Japanese ROM's (the language ROM's, or LoadHowToPlayPictures's)
int Port_HowToPlayPicturesFromRom(void);
// Whether a language ROM is loaded (and its two-letter code, "" without one)
int Port_LangRomActive(void);
const char* Port_LangRomCode(void);
// After the resident image is lifted (main.cpp): its few language-specific values become the language ROM's, and the
// name orders (74020.c) follow the text: the language ROM's, the AI translation's names in order, else the US ones
void Port_LangRomPatchResident(void);
// Copies n bytes at cartridge offset `off` (PORT_LANGUAGE_ROM_BASE and up) to dst; 0 when off is not in it
int Port_LangRomRead(uint32_t off, void* dst, size_t n);
// The 19-word ROM table (36220.c, host order): the text archive and the archives of pictures with words on them are
// pointed at the language ROM's
void Port_LangRomPatchRomTable(int32_t* table, int count);
// The announcer (the voice sample banks and sound fonts 5, 6, 8, and the comment lists) can come from any European
// ROM the player provided, apart from the text. Before the audio tables are swapped to host order (libaudio/load.c): the
// announcer's entries in the big-endian font and sample bank tables point at the chosen announcer
void Port_LangRomPatchAudioTables(uint8_t* fontTable, uint8_t* sampleTable);
// On the audio thread (libaudio/load.c): 1 when the announcer was switched, with the cartridge addresses and sizes of its
// fonts and banks 5, 6, 8 (the loaded fonts are then read again)
int Port_AnnouncerTakeSwitch(uint32_t* font, uint32_t* fontSize, uint32_t* bank, uint32_t* bankSize);
// The Options' VOICE row (fragment22_14B090.c): the announcer languages provided (1: English alone), the current
// one, a choice's name as game text in capitals, the switch; and the current one's code (en, es, de, fr, it)
int Port_AnnouncerCount(void);
int Port_AnnouncerChoice(void);
const char* Port_AnnouncerName(int choice);
void Port_AnnouncerSet(int choice);
const char* Port_AnnouncerCode(void);

// The Options screen's Language row (fragment22_14B090.c): the choices (the language ROM's language alone, else
// English and the AI translations), the current one, the label and names as game text in capitals, and the switch
int Port_TextLanguageCount(void);
int Port_TextLanguageChoice(void);
// The current text language's code: the language ROM's (es, fr, de, it, jp), else en or an AI translation's (es, jp, pt,
// de, ko, fr, it)
const char* Port_TextLanguageCode(void);
const char* Port_TextLanguageLabel(void);
const char* Port_TextLanguageName(int choice);
void Port_TextLanguageSet(int choice);
// Its Move names row, only while the text is the Portuguese translation: whether the moves keep their English names
// (gPort.EnglishMoveNames, on by default; else those of translation/pt_moves.csv), the switch, which acts at once, and the label and
// values as game text in capitals
int Port_MoveNamesRowShown(void);
int Port_MoveNamesEnglish(void);
void Port_MoveNamesSetEnglish(int english);
const char* Port_MoveNamesLabel(void);
const char* Port_MoveNamesValue(int english);
// The horizontal scale (1024: none) `text` is drawn at: less when it is a Portuguese move name too long for the places
// the game has for one, which it then fits
int Port_MoveNameScale(const char* text);
// Copies text file `file` of the rebuilt text archive to dst (4CC20.c Port_TextArchiveReload); 0 without one
int Port_TextFileReload(int file, void* dst);
// A port.csv string (translation/port.csv) as game text in the current text language
const char* Port_GameTextString(const char* id);
// The debug tools' Japanese strings (EUC-JP, which the US font draws as garbage) as their port.csv translation in the
// current text language; any other text as it is. With the Japanese ROM's font the original draws, so it stays.
const char* Port_DebugTextTranslate(const char* text);
// The debug menu's strings (text file 0x42) that the US ROM leaves in romaji ("Ogawanoyu", "BAKKATSUKUN", "JYOTO") as
// their port.csv translation in the current text language (4CC20.c Text_GetString); nullptr for any other string.
const char* Port_DebugMenuTextOverride(int file, int index);

// Whether the game's text is drawn in the Unicode glyphs (text_glyphs.h) rather than the game font: the Portuguese,
// Japanese and Korean AI translations. A character past Latin-1 is two bytes in the rebuilt text (lead 0x81-0x8F,
// trail 0x80-0xFF, in any language: the language names of the Options' Language row); Port_TextWideCodepoint gives
// its code point, 0 when the bytes are not one.
int Port_TextGlyphsActive(void);
uint32_t Port_TextWideCodepoint(uint8_t lead, uint8_t trail);
// Whether the text is the Japanese ROM's, in kana and in its own font (gPort.JapaneseText 0)
int Port_JapaneseKana(void);
// With the Japanese ROM's text spelled with kanji (gPort.JapaneseText 1), all of it is drawn in the Unicode glyphs:
// the code point of `character`, one byte of ASCII or a two-byte character (lead << 8 | trail). 0 keeps the game font:
// a character that is neither, and any text while the player has the game in kana.
uint32_t Port_JapaneseTextCodepoint(int character);
// While the Japanese ROM's text is in kana: the game font's own glyph for `cp` at `height` (10, 12, 16, 20 or 24), for
// the text the port draws itself (the subtitles), as Port_Font_Glyph (text_glyphs.h). NULL otherwise.
const uint8_t* Port_LangRomGlyph(uint32_t cp, int height, int* tex_width, int* draw_width, int* advance);

#ifdef __cplusplus
}
#endif
