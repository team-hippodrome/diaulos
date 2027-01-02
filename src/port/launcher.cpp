// Launcher shown inside the game window when the port is started without a ROM argument (macOS, Linux, Windows). From
// Stadion's launcher: four player cards with the Game Boy cartridge of each Transfer Pak (picture drawn from the
// cartridge ROM, gb_cart_art.h; game, trainer from the save, save file) and a bar with the Stadium 2 ROM, its save and
// PLAY. The choices are remembered in diaulos.cfg.json and passed to the game the way the command line does
// (PORT_FLASH_FILE, PORT_GB_ROM*, PORT_GB_SAVE*). Its text is translated (launcher_text.h, translation/launcher.csv):
// in the system's language, or the one chosen in the header. Auto-play skips it next time (hold Shift while starting to see it
// again); Debug adds the battle debug aids (Files & help). Language picks the game's text: English, an AI translation
// of the US text (translation/en.csv, gPort.TextLanguage, also the game's Options) or a European ROM beside the US one (language_rom.h,
// PORT_LANGUAGE_ROM). The first time a Stadium 2 ROM is in, TRANSLATION.md's language prompt offers the AI translation
// in the system language and the game's. Not carried
// over from Stadion yet: the save editor and the Stadium save repair (Stadium 1's save layout), cheats and Stadion's
// enhancements. Controls
// swaps the player cards for the key and controller bindings of each player (libultraship's ControlDeck mappings).
// Renderer picks libultraship's window backend (Window.Backend.Id); the window takes it only when it is created, so a
// change shows a Restart button that starts the program again on the launcher (main.cpp RelaunchToLauncher).
// Graphics swaps the player cards for the drawing settings (resolution scale, anti-aliasing, VSync, Smooth motion,
// frame skipping when the graphics chip falls behind), with a preset for slow ones such as an Intel HD 520; they apply
// at once and are kept in diaulos.cfg.json.
// Android (or PORT_LAUNCHER_HANDHELD=1) shows a handheld layout instead: the Stadium cartridge and a big PLAY, the
// Transfer Pak cards and the controls on pages of their own, everything reachable with the gamepad (D-pad or stick
// moves the focus, A presses, B goes back) as well as by touch.
#include "launcher.h"
#include "app_file.h"
#include "launcher_files.h"
#include "launcher_text.h"
#include "announcer_voice.h"
#include "mods.h"
#include "system_language.h"
#include "gb_cart_art.h"
#include "enhancements/gsc_shiny.h"
#include "launcher_reliability.h"
#include "graphics_advisor.h"
#include "port_platform.h"
#include "save_file.h"
#include "Engine.h"
#include "DiaulosPort.h" // PORT_BTN_LZ
#include "rom_check.h"
#include "language_rom.h"
#include "pad_assign.h"
#include "enhancements/enhancements.h"
#include "enhancements/gags.h"
#include "enhancements/uber_rentals.h"
#include "mod_rentals.h"
#include "enhancements/easy_rentals.h"
#include "rules/rules.h"
#include "simulator_setup.h"
#include "cheats.h"
#include "save_editor/stadium2_progress.h"
#include "save_editor/save_editor_ui.h"
#include "hippodrome/language_prompt.h"

#include <chrono>
#include <libultraship/libultraship.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <imgui.h>
#include <imgui_internal.h> // BringWindowToDisplayFront
#include <libultraship/bridge/consolevariablebridge.h>
#include <libultraship/bridge/controllerbridge.h>
#include <libultraship/bridge/resourcebridge.h>
#include <ship/controller/controldeck/ControlDeck.h>
#include <ship/controller/controldevice/controller/Controller.h>
#include <ship/controller/controldevice/controller/mapping/factories/AxisDirectionMappingFactory.h>
#include <ship/controller/controldevice/controller/mapping/factories/ButtonMappingFactory.h>
#include <ship/controller/controldevice/controller/mapping/keyboard/KeyboardKeyToAxisDirectionMapping.h>
#include <ship/controller/controldevice/controller/mapping/keyboard/KeyboardKeyToButtonMapping.h>
#include <ship/window/gui/IconsFontAwesome4.h>
#include <ship/core/Context.h>
#include <ship/config/Config.h>
#include <ship/resource/ResourceManager.h>
#include <ship/resource/archive/ArchiveManager.h>
#include <ship/window/gui/GuiWindow.h>
#include <fast/Fast3dGui.h>
#include <fast/Fast3dWindow.h>

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#if defined(__ANDROID__)
#include <jni.h>
#endif
#include <fstream>
#include <mutex>
#include <random>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
using Port::Tr;
using Port::TrC;
using Port::TrF;

// ---- choices, stored as CVars (gLauncher.*) -------------------------------------------------------------------------

struct GbSlot {
    bool enabled = false;
    std::string rom, save;
};

struct State {
    std::string rom, save;
    std::string languageRom;       // a European ROM beside the US one (language_rom.h), "" for English
    std::string textLanguage;      // an AI translation of the US ROM's text (es, pt, de, fr, it), "" for none
    bool languagePrompted = false; // the first-boot language prompt was answered
    int japaneseText = 0;          // the Japanese ROM's text: 0 kana in the game's font, 1 with kanji (language_rom.cpp)
    bool japanesePrompted = false; // JapanesePrompt was answered
    std::string launcherLanguage;  // the launcher's own text (translation/launcher.csv), "" for the system's language
    std::array<GbSlot, 4> gb;
    bool autoPlay = false, debug = false;
    bool smooth = false; // frame interpolation (interp.cpp)
    int aspect = 0;      // the game picture: 0 = 4:3, 1 = 16:9 (Engine.cpp, AspectSetting)
    int renderer = 0;    // the requested window backend (Fast::WindowBackend), used from the next start
};

std::string Key(const char* name) {
    return std::string("gLauncher.") + name;
}
std::string GbKey(int i, const char* name) {
    return "gLauncher.Gb" + std::to_string(i + 1) + "." + name;
}

std::string DefaultSave() {
    return Ship::Context::GetPathRelativeToAppDirectory("saves/diaulos.flash");
}

// the Game Boy save next to the cartridge unless one was chosen
std::string GbSave(const GbSlot& g) {
    if (!g.save.empty() || g.rom.empty()) {
        return g.save;
    }
    return fs::path(g.rom).replace_extension(".sav").string();
}

std::array<Port::LauncherSlot, 4> PreflightSlots(const State& s) {
    std::array<Port::LauncherSlot, 4> slots;
    for (size_t i = 0; i < slots.size(); i++) slots[i] = {s.gb[i].enabled, s.gb[i].rom, GbSave(s.gb[i])};
    return slots;
}
std::string CheckText(const Port::LauncherCheck& check) {
    std::string text;
    for (const auto& e : check.errors) text += TrF("Error: {0}", e) + "\n\n";
    for (const auto& w : check.warnings) text += TrF("Notice: {0}", w) + "\n\n";
    return text.empty() ? Tr("All selected files and save locations are ready.") : text;
}
bool ReadyToPlay(const State& s) {
    const auto check = Port::CheckLauncherFiles(fs::u8path(Ship::Context::GetAppDirectoryPath()), s.save, PreflightSlots(s));
    if (check.errors.empty() && check.warnings.empty()) return true;
    const auto text = CheckText(check);
    if (!check.errors.empty()) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, Tr("Check launcher settings"), text.c_str(), nullptr);
        return false;
    }
    const SDL_MessageBoxButtonData buttons[] = {{SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, Tr("Back")},
                                               {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, Tr("Play anyway")}};
    SDL_MessageBoxData box{}; box.flags = SDL_MESSAGEBOX_WARNING; box.title = Tr("Check cartridge saves");
    box.message = text.c_str(); box.numbuttons = 2; box.buttons = buttons;
    int selected = 0;
    return SDL_ShowMessageBox(&box, &selected) && selected == 1;
}
void OpenFolder(const fs::path& path) {
    std::error_code ec; fs::create_directories(path, ec);
#if !defined(__ANDROID__)
    if (!ec) {
        std::string url = "file://";
        const auto value = Port::PathUtf8(fs::absolute(path));
#ifdef _WIN32
        url += "/";
#endif
        const char hex[] = "0123456789ABCDEF";
        for (unsigned char c : value) {
            if (c == '\\') url += '/';
            else if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                      c == '/' || c == ':' || c == '-' || c == '_' || c == '.' || c == '~') url += c;
            else { url += '%'; url += hex[c >> 4]; url += hex[c & 15]; }
        }
        if (SDL_OpenURL(url.c_str())) return;
    }
#endif
    const auto text = TrF("Folder: {0}\nOpen this location in your system's file browser. On Android, use your file manager's app-files view.",
                          Port::PathUtf8(path));
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, Tr("Launcher files"), text.c_str(), nullptr);
}

// ---- the renderer: libultraship's window backends ------------------------------------------------------------------

// short (the launcher's button); config: libultraship's own name, as Fast3dWindow::GetWindowBackendName writes it
const char* RendererName(int id, bool config = false) {
    switch (id) {
        case Fast::FAST3D_DXGI_DX11:
            return config ? "DirectX 11" : "DX11";
        case Fast::FAST3D_SDL_OPENGL:
            return "OpenGL";
        case Fast::FAST3D_SDL_METAL:
            return "Metal";
        case Fast::FAST3D_SDL_VULKAN:
            return "Vulkan";
    }
    return "?";
}

// the backends this build has; Vulkan is listed when built in (whether a driver is installed is only checked when the
// game starts with it: without one the game starts with the default renderer)
std::vector<int> Renderers() {
    std::vector<int> ids;
    if (auto list = Port::GetWindow()->GetAvailableWindowBackends()) {
        ids = *list;
    }
#ifdef ENABLE_VULKAN
    if (std::find(ids.begin(), ids.end(), (int)Fast::FAST3D_SDL_VULKAN) == ids.end()) {
        ids.push_back(Fast::FAST3D_SDL_VULKAN);
    }
#endif
    return ids;
}

// Why a requested renderer did not start, for the launcher. Vulkan: an SDL built without Vulkan (vcpkg's sdl3 needs
// its "vulkan" feature) cannot load any driver, which is told apart from a computer without a Vulkan driver.
std::string RendererUnavailableReason(int id) {
#ifdef ENABLE_VULKAN
    if (id == Fast::FAST3D_SDL_VULKAN) {
        if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
            return TrF("{0} could not start on this computer.", RendererName(id));
        }
        std::string reason;
        if (SDL_Vulkan_LoadLibrary(nullptr)) {
            SDL_Vulkan_UnloadLibrary();
            reason = Tr("Vulkan could not start: the Vulkan driver lists no graphics device.");
        } else if (strstr(SDL_GetError(), "not configured") != nullptr) {
            reason = Tr("This build has no Vulkan support (SDL was built without it: rebuild with vcpkg's sdl3[vulkan]).");
        } else {
            reason = Tr("Vulkan could not start: no Vulkan driver is installed.");
        }
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return reason;
    }
#endif
    return TrF("{0} could not start on this computer.", RendererName(id));
}

int ActiveRenderer() {
    return Port::GetWindow()->GetWindowBackend();
}

State Load() {
    State s;
    const auto directory = fs::u8path(Ship::Context::GetAppDirectoryPath());
    s.rom = Port::ResolveLauncherPath(CVarGetString(Key("Rom").c_str(), ""), directory);
    s.save = Port::ResolveLauncherPath(CVarGetString(Key("Save").c_str(), DefaultSave().c_str()), directory);
    s.languageRom = Port::ResolveLauncherPath(CVarGetString(Key("LanguageRom").c_str(), ""), directory);
    s.textLanguage = CVarGetString("gPort.TextLanguage", "");
    s.launcherLanguage = CVarGetString(Key("Language").c_str(), "");
    s.languagePrompted = CVarGetInteger(Key("LanguagePrompted").c_str(), 0) != 0;
    s.japaneseText = CVarGetInteger("gPort.JapaneseText", 0) == 1 ? 1 : 0;
    s.japanesePrompted = CVarGetInteger(Key("JapaneseTextPrompted").c_str(), 0) != 0;
    for (int i = 0; i < 4; i++) {
        s.gb[i].rom = Port::ResolveLauncherPath(CVarGetString(GbKey(i, "Rom").c_str(), ""), directory);
        s.gb[i].enabled = !s.gb[i].rom.empty() && CVarGetInteger(GbKey(i, "Enabled").c_str(), 0) != 0;
        s.gb[i].save = Port::ResolveLauncherPath(CVarGetString(GbKey(i, "Save").c_str(), ""), directory);
    }
    s.autoPlay = CVarGetInteger(Key("AutoPlay").c_str(), 0) != 0;
    s.debug = CVarGetInteger(Key("Debug").c_str(), 0) != 0;
    if (!s.debug && Port::AnyCheatSet()) Port::ClearCheats(); // cheats only ever run with Debug on
    s.smooth = CVarGetInteger("gPort.Interpolate", 0) != 0;
    s.aspect = Port::AspectSetting();
    s.renderer = CVarGetInteger(Key("Renderer").c_str(), ActiveRenderer());
    const std::vector<int> renderers = Renderers();
    if (std::find(renderers.begin(), renderers.end(), s.renderer) == renderers.end()) {
        s.renderer = ActiveRenderer();
    }
    return s;
}

void Store(const State& s) {
    const auto directory = fs::u8path(Ship::Context::GetAppDirectoryPath());
    CVarSetString(Key("Rom").c_str(), Port::StoreLauncherPath(s.rom, directory).c_str());
    CVarSetString(Key("Save").c_str(), Port::StoreLauncherPath(s.save, directory).c_str());
    CVarSetString(Key("LanguageRom").c_str(), Port::StoreLauncherPath(s.languageRom, directory).c_str());
    CVarSetString("gPort.TextLanguage", s.textLanguage.c_str());
    CVarSetString(Key("Language").c_str(), s.launcherLanguage.c_str());
    CVarSetInteger(Key("LanguagePrompted").c_str(), s.languagePrompted ? 1 : 0);
    CVarSetInteger("gPort.JapaneseText", s.japaneseText);
    CVarSetInteger(Key("JapaneseTextPrompted").c_str(), s.japanesePrompted ? 1 : 0);
    for (int i = 0; i < 4; i++) {
        CVarSetInteger(GbKey(i, "Enabled").c_str(), s.gb[i].enabled ? 1 : 0);
        CVarSetString(GbKey(i, "Rom").c_str(), Port::StoreLauncherPath(s.gb[i].rom, directory).c_str());
        CVarSetString(GbKey(i, "Save").c_str(), Port::StoreLauncherPath(s.gb[i].save, directory).c_str());
    }
    CVarSetInteger(Key("AutoPlay").c_str(), s.autoPlay ? 1 : 0);
    CVarSetInteger(Key("Debug").c_str(), s.debug ? 1 : 0);
    CVarSetInteger("gPort.Interpolate", s.smooth ? 1 : 0);
    CVarSetInteger("gPort.Aspect", s.aspect);
    Port::ApplyAspect();
    // the window reads Window.Backend.Id when it starts (and writes the backend it got: the request is kept apart)
    CVarSetInteger(Key("Renderer").c_str(), s.renderer);
    auto config = Port::GetWindow()->GetContext()->GetChildren().GetFirst<Ship::Config>();
    if (config != nullptr && config->GetInt("Window.Backend.Id", -1) != s.renderer) {
        config->SetInt("Window.Backend.Id", s.renderer);
        config->SetString("Window.Backend.Name", RendererName(s.renderer, true));
        config->Save();
    }
    CVarSave();
}

void SetEnv(const char* name, const std::string& value) {
#ifdef _WIN32
    _putenv_s(name, value.c_str());
#else
    setenv(name, value.c_str(), 1);
#endif
}

std::vector<uint8_t> ReadFile(const std::string& path, size_t maxBytes = SIZE_MAX) {
    std::vector<uint8_t> d;
    std::ifstream f(fs::u8path(path), std::ios::binary);
    if (!f) {
        return d;
    }
    f.seekg(0, std::ios::end);
    size_t n = std::min((size_t)f.tellg(), maxBytes);
    f.seekg(0);
    d.resize(n);
    f.read((char*)d.data(), (std::streamsize)n);
    return d;
}

// ---- checks and cartridge information --------------------------------------------------------------------------------

// "" when the file is a Pokémon Stadium 2 ROM the game runs from, USA or Europe (rom_check.h), in .z64 byte order, else
// what is wrong with it
std::string CheckRom(const std::string& path) {
    if (path.empty()) {
        return Tr("No ROM loaded");
    }
    std::vector<uint8_t> h = ReadFile(path, 0x40);
    if (h.empty()) {
        return Tr("Cannot open the file");
    }
    if (h.size() < 0x40) {
        return Tr("Not an N64 ROM");
    }
    if (h[0] == 0x37 && h[1] == 0x80) {
        return Tr("Byte-swapped (.v64): use .z64");
    }
    if (h[0] == 0x40 && h[1] == 0x12) {
        return Tr("Little-endian (.n64): use .z64");
    }
    if (h[0] != 0x80 || h[1] != 0x37) {
        return Tr("Not an N64 ROM");
    }
    if (memcmp(h.data() + 0x20, "POKEMON STADIUM 2", 17) != 0) {
        return Tr("Not Pokémon Stadium 2");
    }
    // the whole file: the original dump's SHA-1 (rom_check.h). Hashed once per file version (this runs every frame).
    static std::string sPath, sResult;
    static uintmax_t sSize = 0;
    static fs::file_time_type sTime;
    std::error_code ec;
    const fs::path p = fs::u8path(path);
    const uintmax_t size = fs::file_size(p, ec);
    const fs::file_time_type time = ec ? fs::file_time_type() : fs::last_write_time(p, ec);
    if (path != sPath || size != sSize || time != sTime) {
        sPath = path;
        sSize = size;
        sTime = time;
        sResult = Port::CheckRomDumpFile(path);
    }
    // (Port::CheckRomDumpFile's answers)
    static const char* const kAnswers[] = { PORT_TR_NOOP("Not the original dump"), PORT_TR_NOOP("Cannot open the file") };
    for (const char* answer : kAnswers) {
        if (sResult == answer) return Tr(answer);
    }
    return sResult;
}

// ---- language: the language ROM and the first-boot prompt (hippodrome-utils docs/specs/TRANSLATION.md) ------------

// The language ROM's code (es, fr, de, it, jp; language_rom.h), "" when none is chosen or the port does not know the file.
// Hashed once per file version (this runs every frame).
std::string LanguageRomCode(const std::string& path) {
    if (path.empty()) return "";
    static std::string sPath, sCode;
    static uintmax_t sSize = 0;
    static fs::file_time_type sTime;
    std::error_code ec;
    const fs::path p = fs::u8path(path);
    const uintmax_t size = fs::file_size(p, ec);
    const fs::file_time_type time = ec ? fs::file_time_type() : fs::last_write_time(p, ec);
    if (path != sPath || size != sSize || time != sTime) {
        sPath = path;
        sSize = size;
        sTime = time;
        sCode = ec ? "" : Port::IdentifyLanguageRom(path);
    }
    return sCode;
}

// The AI translations of translation/en.csv: es, fr, de and it are drawn in the game's font, pt, jp and ko in the
// Unicode glyphs (text_glyphs.h, Unifont or Pop: the game font has no Ã/Õ, kana, kanji or Hangul)
bool HasAiTranslation(const std::string& code) {
    return code == "es" || code == "pt" || code == "de" || code == "fr" || code == "it" || code == "jp" ||
           code == "ko";
}

// The language the game's text is in: the language ROM's (the official script comes first), else the AI
// translation's, else the US ROM's
std::string GameLanguage(const State& s) {
    const std::string code = LanguageRomCode(s.languageRom);
    if (!code.empty()) return code;
    return HasAiTranslation(s.textLanguage) ? s.textLanguage : "en";
}

// The launcher's text (translation/launcher.csv) in the language chosen for it, else the system's
void ApplyLauncherLanguage(const State& s) {
    Port::SetLauncherLanguage(s.launcherLanguage.empty() ? Port::SystemLanguage() : s.launcherLanguage);
}

// The name of the language `code` in itself (LANGUAGE_NATIVE_*), for menus
std::string NativeLanguageName(const std::string& code) {
    std::string id = "LANGUAGE_NATIVE_";
    for (char c : code) id += (char)toupper((unsigned char)c);
    return Port::PortString(id.c_str(), "en");
}

// The first-boot prompt (TRANSLATION.md, Language Selection Procedure) for the system language `locale` while the
// game is in `game` (hippodrome/language_prompt.h): the official-language prompt for Spanish, French, German and
// Italian (an AI translation now, the official script with that region's ROM: language_rom.h), the unofficial one for
// Portuguese and Korean, and for Japanese the AI translation only (the Japanese ROM's text does not load yet). None for
// an English system: the US ROM is English, and a language ROM beside it was chosen in the launcher.
hu_language_prompt_kind LanguagePromptKind(const std::string& locale, const std::string& game) {
    if (locale == "en") return HU_LANGUAGE_PROMPT_NONE;
    return hu_language_prompt_kind_for(locale.c_str(), game.c_str(), locale != "jp");
}

// The language `code`'s name inside a sentence in the language of column `lang` (LANGUAGE_NAME_*)
std::string LanguageName(const std::string& code, const std::string& lang) {
    std::string id = "LANGUAGE_NAME_";
    for (char c : code) id += (char)toupper((unsigned char)c);
    return Port::PortString(id.c_str(), lang.c_str());
}

// Port string `id` in language `lang` with {locale}, {rom} and {a_rom} (the English "a"/"an" form) filled in
std::string PromptText(const char* id, const std::string& lang, const std::string& locale, const std::string& game) {
    const std::string t = Port::PortString(id, lang.c_str());
    const std::string rom = LanguageName(game, lang), loc = LanguageName(locale, lang);
    std::string out(hu_language_prompt_format(t.c_str(), rom.c_str(), loc.c_str(), nullptr, 0) + 1, '\0');
    out.resize(hu_language_prompt_format(t.c_str(), rom.c_str(), loc.c_str(), out.data(), out.size()));
    return out;
}

// the label for a ROM CheckRom accepted
std::string RomLabel(const std::string& path) {
    static std::string sPath;
    static bool sEuropean = false;
    if (path != sPath) { // (this runs every frame)
        sPath = path;
        const std::vector<uint8_t> h = ReadFile(path, 0x40);
        sEuropean = h.size() >= 0x40 && memcmp(h.data() + 0x3B, "NP3P", 4) == 0;
    }
    return sEuropean ? "Pokémon Stadium 2 (Europe)" : "Pokémon Stadium 2 (USA)";
}

struct CartInfo {
    std::string kind;  // "yellow" | "red" | "blue" | "green" | "gold" | "silver" | "crystal" | "": the shell color
    std::string label; // e.g. "Pokémon Gelb"
    std::string trainer, trainerId; // from the save, when its main-data checksum is right
};

const char* Gen1Char(uint8_t b, char* buf) {
    if (b >= 0x80 && b <= 0x99) { buf[0] = (char)('A' + (b - 0x80)); buf[1] = 0; return buf; }
    if (b >= 0xA0 && b <= 0xB9) { buf[0] = (char)('a' + (b - 0xA0)); buf[1] = 0; return buf; }
    if (b >= 0xF6) { buf[0] = (char)('0' + (b - 0xF6)); buf[1] = 0; return buf; }
    switch (b) { // German charmap extras
        case 0x7F: return " ";
        case 0xC0: return "Ä";
        case 0xC1: return "Ö";
        case 0xC2: return "Ü";
        case 0xC3: return "ä";
        case 0xC4: return "ö";
        case 0xC5: return "ü";
        default: return "";
    }
}

// as Stadion's InspectCart (Launcher.swift's inspectCart), with the Gen 2 games
CartInfo InspectCart(const std::string& rom, const std::string& save) {
    CartInfo info;
    std::vector<uint8_t> r = ReadFile(rom, 0x150);
    if (r.size() < 0x150) {
        info.label = rom.empty() ? "" : Tr("Not a Game Boy ROM");
        return info;
    }
    std::string title;
    for (int i = 0x134; i < 0x144; i++) {
        title += (r[i] < 0x20 || r[i] > 0x7E) ? ' ' : (char)r[i];
    }
    info.kind = Port::GbCartVersion(r);
    const bool gen2 = info.kind == "gold" || info.kind == "silver" || info.kind == "crystal";
    // Gen 2's product code ends in the region (0x142): E (Americas, Europe), U (Australia), D/F/I/S, J, K
    const char region = gen2 ? (char)r[0x142] : 0;
    const bool german = gen2 ? region == 'D' : rom.find("Germany") != std::string::npos || rom.find("(G)") != std::string::npos;
    if (info.kind == "yellow") info.label = german ? "Pokémon Gelb" : "Pokémon Yellow";
    else if (info.kind == "red") info.label = german ? "Pokémon Rot" : "Pokémon Red";
    else if (info.kind == "blue") info.label = german ? "Pokémon Blau" : "Pokémon Blue";
    else if (info.kind == "green") info.label = "Pokémon Green";
    else if (info.kind == "gold") info.label = german ? "Pokémon Gold (DE)" : "Pokémon Gold";
    else if (info.kind == "silver") info.label = german ? "Pokémon Silber" : "Pokémon Silver";
    else if (info.kind == "crystal") info.label = german ? "Pokémon Kristall" : "Pokémon Crystal";
    else {
        size_t end = title.find_last_not_of(' ');
        info.label = end == std::string::npos ? Tr("Unknown cartridge") : title.substr(0, end + 1);
    }
    if (region == 'J') info.label += " (Japan)";
    if (region == 'K') info.label += " (Korea)";
    const bool japaneseGen1 = !gen2 && !info.kind.empty() && r[0x14A] == 0; // destination code 0: Japan
    if (japaneseGen1) info.label += " (Japan)"; // (its save is laid out differently: no trainer shown)
    std::vector<uint8_t> s = ReadFile(save);
    char buf[2];
    auto name = [&](size_t at, size_t len) {
        std::string n;
        for (size_t i = at; i < at + len && s[i] != 0x50 && s[i] != 0; i++) n += Gen1Char(s[i], buf);
        return n;
    };
    if (gen2) {
        // the international layout (pret/pokegold, pokecrystal sram.asm): player ID at 0x2009, name at 0x200B; the
        // checksum (16-bit sum, little-endian) of 0x2009..0x2D68 at 0x2D69 (Gold/Silver), of 0x2009..0x2B82 at 0x2D0D
        // (Crystal). The Japanese and Korean saves are laid out differently: no trainer shown for those.
        if (region != 'J' && region != 'K' && s.size() >= 0x8000) {
            const bool crystal = info.kind == "crystal";
            const size_t end = crystal ? 0x2B82 : 0x2D68, at = crystal ? 0x2D0D : 0x2D69;
            uint16_t sum = 0;
            for (size_t i = 0x2009; i <= end; i++) sum = (uint16_t)(sum + s[i]);
            if (sum == (uint16_t)(s[at] | (s[at + 1] << 8))) {
                info.trainer = name(0x200B, 11);
                char id[8];
                snprintf(id, sizeof id, "%05d", (s[0x2009] << 8) | s[0x200A]);
                info.trainerId = id;
            }
        }
    } else if (!japaneseGen1 && s.size() >= 0x3524) {
        uint32_t sum = 0;
        for (int i = 0x2598; i <= 0x3522; i++) {
            sum += s[i];
        }
        if ((uint8_t)~sum == s[0x3523]) {
            info.trainer = name(0x2598, 11);
            char id[8];
            snprintf(id, sizeof id, "%05d", (s[0x2605] << 8) | s[0x2606]);
            info.trainerId = id;
        }
    }
    return info;
}

// Easter egg: a Gen 2 cartridge's Pokémon (Ho-Oh, Lugia, Suicune) shows its shiny colors one time in 8192, the
// game's own odds. Rolled once per cartridge file when the launcher first draws it (so at start for the cartridges
// already chosen), and kept for the rest of the run. PORT_LAUNCHER_SHINY=1 makes every roll shiny (tests).
bool RollShiny() {
    static std::mt19937 rng(std::random_device{}());
    static const bool forced = getenv("PORT_LAUNCHER_SHINY") && std::string(getenv("PORT_LAUNCHER_SHINY")) != "0"; // test hook
    return forced || std::uniform_int_distribution<int>(0, 8191)(rng) == 0;
}

// the cartridge's label Pokémon, decoded from the ROM (gb_cart_art.h); read again only when the file changes
const Port::GbCartArt& CartArt(const std::string& rom) {
    struct Entry {
        uintmax_t size = 0;
        fs::file_time_type time;
        Port::GbCartArt art;
        bool shiny = RollShiny();
    };
    static std::vector<std::pair<std::string, Entry>> sCache; // one per player slot in practice
    std::error_code ec;
    const fs::path p = fs::u8path(rom);
    const uintmax_t size = rom.empty() ? 0 : fs::file_size(p, ec);
    const fs::file_time_type time = ec || rom.empty() ? fs::file_time_type() : fs::last_write_time(p, ec);
    for (auto& [path, e] : sCache) {
        if (path == rom) {
            if (e.size != size || e.time != time) {
                e.size = size;
                e.time = time;
                e.art = {};
                if (size > 0 && size <= 8u << 20) Port::DecodeGbCartArt(ReadFile(rom), e.art, e.shiny);
            }
            return e.art;
        }
    }
    if (sCache.size() >= 8) sCache.erase(sCache.begin());
    Entry e;
    e.size = size;
    e.time = time;
    if (size > 0 && size <= 8u << 20) Port::DecodeGbCartArt(ReadFile(rom), e.art, e.shiny);
    sCache.emplace_back(rom, std::move(e));
    return sCache.back().second.art;
}

// `s` cut to `columns` characters, "..." at the end; a Japanese or Korean character counts as two
std::string Clip(const std::string& s, int columns) {
    int used = 0;
    size_t keep = 0; // the bytes that leave room for the dots
    for (size_t i = 0; i < s.size();) {
        const unsigned char c = (unsigned char)s[i];
        const size_t n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        used += n >= 3 ? 2 : 1;
        i += n;
        if (used <= columns - 3) keep = std::min(i, s.size());
    }
    return used <= columns ? s : s.substr(0, keep) + "...";
}

std::string FileName(const std::string& path) {
    return path.empty() ? std::string("-") : fs::u8path(path).filename().string();
}

// ---- native file dialogs (SDL); they report back through a callback, possibly on another thread ----------------------

std::mutex gPickLock;
std::string* gPickTarget = nullptr;
std::string gPickResult, gPickError;
bool gPickDone = false;
bool gPickStadiumSave = false;
std::string gPickExportSource;

#if defined(__ANDROID__)
// Android's file picker returns content:// URIs, which the game's file functions cannot open: copy the picked file into
// the app's files (a separate imported/pick-N/<name> for each selection) and use that. The name comes from the URI's last part, e.g.
// ".../document/primary%3ADownload%2FPokemon%20Stadium.z64" -> "Pokemon Stadium.z64".
// the picked file's name as the file picker shows it (the Android activity's displayName); "" if Android does not say
std::string ContentDisplayName(const std::string& uri) {
    auto* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    auto activity = static_cast<jobject>(SDL_GetAndroidActivity());
    if (env == nullptr || activity == nullptr) return "";
    std::string name;
    jclass cls = env->GetObjectClass(activity);
    jmethodID method = env->GetMethodID(cls, "displayName", "(Ljava/lang/String;)Ljava/lang/String;");
    if (method != nullptr) {
        jstring juri = env->NewStringUTF(uri.c_str());
        auto result = static_cast<jstring>(env->CallObjectMethod(activity, method, juri));
        if (result != nullptr) {
            if (const char* chars = env->GetStringUTFChars(result, nullptr)) {
                name = chars;
                env->ReleaseStringUTFChars(result, chars);
            }
            env->DeleteLocalRef(result);
        }
        env->DeleteLocalRef(juri);
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
    return name.find('/') == std::string::npos ? name : "";
}

std::string ImportPicked(const std::string& uri, std::string& error) {
    if (uri.rfind("content://", 0) != 0) {
        return uri;
    }
    std::string decoded;
    for (size_t i = 0; i < uri.size(); i++) {
        if (uri[i] == '%' && i + 2 < uri.size()) {
            decoded += (char)strtol(uri.substr(i + 1, 2).c_str(), nullptr, 16);
            i += 2;
        } else {
            decoded += uri[i];
        }
    }
    // the link's last part, unless Android knows the name (the Downloads folder's links end in a number)
    std::string name = ContentDisplayName(uri);
    if (name.empty()) name = decoded.substr(decoded.find_last_of("/:") + 1);
    if (name.empty() || name == "." || name == "..") name = "picked";
    std::error_code ec;
    const auto root = fs::u8path(Ship::Context::GetPathRelativeToAppDirectory("imported"));
    fs::create_directories(root, ec);
    if (ec) { error = Tr("Cannot create the app's imported-files folder."); return ""; }
    fs::path dir;
    for (int n = 1; n <= 10000; n++) {
        const auto candidate = root / ("pick-" + std::to_string(n));
        if (fs::create_directory(candidate, ec)) { dir = candidate; break; }
        if (ec) break;
    }
    if (dir.empty()) { error = Tr("Cannot create a separate copy of the selected file."); return ""; }
    const auto destination = dir / fs::u8path(name);
    const std::string dst = Port::PathUtf8(destination);
    SDL_IOStream* in = SDL_IOFromFile(uri.c_str(), "rb");
    SDL_IOStream* out = in != nullptr ? SDL_IOFromFile(dst.c_str(), "wb") : nullptr;
    bool copied = in != nullptr && out != nullptr;
    if (copied) {
        char chunk[65536];
        size_t n;
        while ((n = SDL_ReadIO(in, chunk, sizeof chunk)) > 0) {
            if (SDL_WriteIO(out, chunk, n) != n) { copied = false; break; }
        }
        copied = copied && SDL_GetIOStatus(in) == SDL_IO_STATUS_EOF;
    }
    if (out != nullptr && !SDL_CloseIO(out)) copied = false;
    if (in != nullptr) SDL_CloseIO(in);
    if (!copied) {
        fs::remove(destination, ec);
        fs::remove(dir, ec);
        error = Tr("Could not copy the complete selected file into the app's files.");
        return "";
    }
    return dst;
}
#endif

void PickCallback(void*, const char* const* files, int) {
    std::string picked = files != nullptr && files[0] != nullptr ? files[0] : "";
    std::string error;
#if defined(__ANDROID__)
    picked = ImportPicked(picked, error);
#endif
    std::lock_guard<std::mutex> g(gPickLock);
    gPickResult = picked;
    gPickError = error;
    gPickDone = true;
}

SDL_Window* MainWindow() {
    int count = 0;
    SDL_Window* w = nullptr;
    if (SDL_Window** ws = SDL_GetWindows(&count)) {
        if (count > 0) {
            w = ws[0];
        }
        SDL_free(ws);
    }
    return w;
}

void Pick(std::string* target, bool save, const SDL_DialogFileFilter* filters, int nfilters,
          const std::string& suggested = "", bool stadiumSave = false) {
    {
        std::lock_guard<std::mutex> g(gPickLock);
        if (gPickTarget != nullptr || !gPickExportSource.empty()) {
            return; // one dialog at a time
        }
        gPickTarget = target;
        gPickDone = false;
        gPickError.clear();
        gPickStadiumSave = stadiumSave;
    }
    std::string start = !target->empty() ? *target : suggested;
    // the filters with their names translated; SDL keeps the pointer until the dialog closes (one dialog at a time)
    static std::vector<SDL_DialogFileFilter> translated;
    translated.assign(filters, filters + nfilters);
    for (SDL_DialogFileFilter& f : translated) f.name = Tr(f.name);
    filters = translated.data();
#if defined(__ANDROID__)
    save = false; // saves stay in the app's files: "Change" imports an existing one (ImportPicked)
#endif
    if (save) {
        SDL_ShowSaveFileDialog(PickCallback, nullptr, MainWindow(), filters, nfilters, start.empty() ? nullptr : start.c_str());
    } else {
        std::string dir = start.empty() ? "" : fs::u8path(start).parent_path().string();
        SDL_ShowOpenFileDialog(PickCallback, nullptr, MainWindow(), filters, nfilters, dir.empty() ? nullptr : dir.c_str(),
                               false);
    }
}

#if !defined(__ANDROID__)
void PickFolder(std::string* target) {
    {
        std::lock_guard<std::mutex> g(gPickLock);
        if (gPickTarget != nullptr || !gPickExportSource.empty()) return; // one dialog at a time
        gPickTarget = target;
        gPickDone = false;
        gPickError.clear();
        gPickStadiumSave = false;
    }
    SDL_ShowOpenFolderDialog(PickCallback, nullptr, MainWindow(), target->empty() ? nullptr : target->c_str(), false);
}
#endif

// a dialog that finished since the last frame: store its file
bool ApplyPick(State& state) {
    std::lock_guard<std::mutex> g(gPickLock);
    if (!gPickExportSource.empty() && gPickDone) {
        if (!gPickError.empty())
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, Tr("Could not export document"), gPickError.c_str(), MainWindow());
        else if (!gPickResult.empty())
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, Tr("Export complete"), Tr("The document was saved to the selected location. The local copy and active save were kept."), MainWindow());
        gPickExportSource.clear();
        return false;
    }
    if (gPickTarget == nullptr || !gPickDone) {
        return false;
    }
    if (!gPickError.empty()) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, Tr("Could not import selected file"), gPickError.c_str(), MainWindow());
    } else if (!gPickResult.empty()) {
        if (gPickStadiumSave) {
            std::string imported, error;
            if (Port::ImportStadiumSave(fs::u8path(gPickResult), fs::u8path(Ship::Context::GetAppDirectoryPath()),
                                       imported, error)) {
                *gPickTarget = imported;
            } else {
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, Tr("Could not import Stadium 2 save"), error.c_str(), MainWindow());
            }
        } else {
            // Only the first cartridge selection turns a slot on. Replacing a disabled cartridge keeps it off.
            for (GbSlot& slot : state.gb) {
                if (gPickTarget == &slot.rom && slot.rom.empty()) {
                    slot.enabled = true;
                }
            }
            *gPickTarget = gPickResult;
        }
    }
    gPickTarget = nullptr;
    return true;
}

const SDL_DialogFileFilter kRomFilter[] = { { PORT_TR_NOOP("N64 ROM (.z64)"), "z64" }, { PORT_TR_NOOP("All files"), "*" } };
const SDL_DialogFileFilter kSaveFilter[] = { { PORT_TR_NOOP("N64 cartridge save"), "flash;fla;sra;sav;bin" }, { PORT_TR_NOOP("All files"), "*" } };
const SDL_DialogFileFilter kGbRomFilter[] = { { PORT_TR_NOOP("Game Boy ROM"), "gb;gbc" }, { PORT_TR_NOOP("All files"), "*" } };
const SDL_DialogFileFilter kGbSaveFilter[] = { { PORT_TR_NOOP("Game Boy save (.sav)"), "sav" }, { PORT_TR_NOOP("All files"), "*" } };

// Android's app-files directory is restricted in system file browsers. Export through the
// Storage Access Framework rather than requiring broad storage permissions or a share provider.
#if defined(__ANDROID__)
void ExportPicked(void*, const char* const* files, int) {
    std::string source;
    { std::lock_guard<std::mutex> guard(gPickLock); source = gPickExportSource; }
    std::string result, error;
    if (files == nullptr) {
        error = Tr("Could not open the system Save as picker. The local export was kept.");
    } else if (files[0] != nullptr) {
        std::ifstream input(fs::u8path(source), std::ios::binary | std::ios::ate);
        const auto length = input ? input.tellg() : std::streampos(-1);
        std::vector<uint8_t> data;
        bool readable = length > 0 && length <= 1024 * 1024;
        if (readable) {
            data.resize(static_cast<size_t>(length)); input.seekg(0);
            readable = bool(input.read(reinterpret_cast<char*>(data.data()), data.size()));
        }
        SDL_IOStream* output = readable ? SDL_IOFromFile(files[0], "wb") : nullptr;
        bool ok = output != nullptr && SDL_WriteIO(output, data.data(), data.size()) == data.size();
        if (output != nullptr && !SDL_CloseIO(output)) ok = false;
        if (ok) result = files[0];
        else error = Tr("The selected document could not be completely written; it may be incomplete. The local export and active save were kept. Try another location.");
    }
    std::lock_guard<std::mutex> guard(gPickLock);
    gPickError = error; gPickResult = result; gPickDone = true;
}
#endif
void OfferExport(const std::string& path) {
#if defined(__ANDROID__)
    bool busy;
    {
        std::lock_guard<std::mutex> guard(gPickLock);
        busy = gPickTarget != nullptr || !gPickExportSource.empty();
        if (!busy) { gPickExportSource = path; gPickResult.clear(); gPickError.clear(); gPickDone = false; }
    }
    if (busy) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, Tr("Export saved locally"), Tr("Close the existing file picker before exporting another document. The local export was kept."), MainWindow());
        return;
    }
    const SDL_DialogFileFilter saveFilter[] = {{Tr("N64 save (.fla)"), "fla"}};
    const SDL_DialogFileFilter reportFilter[] = {{Tr("Diagnostic report (.txt)"), "txt"}};
    const bool report = fs::u8path(path).extension() == ".txt";
    static SDL_DialogFileFilter filter; // SDL keeps the pointer until the dialog closes
    filter = report ? reportFilter[0] : saveFilter[0];
    SDL_ShowSaveFileDialog(ExportPicked, nullptr, MainWindow(), &filter, 1, path.c_str());
#else
    (void)path;
#endif
}

// ---- Game Boy save editor (debug option) ----------------------------------------------------------------------------

Port::SaveEditor gSaveEditor; // Stadion's editor in Game Boy mode, drawn in place of the launcher's panels while open

// A cartridge whose save the editor knows: western Red/Blue/Green/Yellow/Gold/Silver/Crystal (Japanese carts, header
// destination byte 0x14A = 0, and Korean Gold/Silver, game code ending in K, lay their saves out differently).
bool EditableGbCart(const std::string& rom, const std::string& kind) {
    static const std::set<std::string> kinds = { "red", "blue", "green", "yellow", "gold", "silver", "crystal" };
    if (!kinds.count(kind)) return false;
    std::ifstream f(fs::u8path(rom), std::ios::binary);
    char head[0x150] = {};
    return f.read(head, sizeof(head)) && head[0x14A] != 0 && head[0x142] != 'J' && head[0x142] != 'K';
}

// Opens the save editor on the Game Boy save of the player card gbSlot (Stadium 2's own progress is the Save editor
// panel's job: the Stadium save codec here is Stadium 1's).
void OpenGbSaveEditor(const State& s, int gbSlot) {
    std::vector<Port::SaveEditorGb> gbs;
    for (int i = 0; i < 4; i++) {
        const GbSlot& g = s.gb[i];
        gbs.push_back({ TrF("Player {0}", i + 1), i == gbSlot ? GbSave(g) : "", g.rom });
    }
    std::string error;
    if (!gSaveEditor.Open("", gbs, gbSlot, &error)) {
        SDL_Log("save editor: cannot open the Game Boy save: %s", error.c_str());
    }
}

// ---- look: Launcher.swift's Theme and fonts --------------------------------------------------------------------------

ImU32 Hex(uint32_t rgb, float a = 1.0f) {
    return IM_COL32((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, (int)(a * 255));
}
ImVec4 HexV(uint32_t rgb) {
    return ImGui::ColorConvertU32ToFloat4(Hex(rgb));
}
namespace Theme {
constexpr uint32_t window = 0x12161D, card = 0x1A1F27, cardBorder = 0x2A313C, text = 0xE6E9EE, dim = 0x8B95A3,
                   green = 0x2EA043, red = 0xE5484D, button = 0x2A313C, buttonHover = 0x353D4A;
constexpr uint32_t players[4] = { 0xF0B429, 0xE5484D, 0x3B82F6, 0x8E7FD3 };
} // namespace Theme

// ImGui's built-in font in the sizes the design uses; no external font files needed
struct Fonts {
    ImFont* body = nullptr;  // 13
    ImFont* small = nullptr; // 11
    ImFont* game = nullptr;  // 16
    ImFont* title = nullptr; // 20
    ImFont* play = nullptr;  // 32
} gFonts;
// ImGui 1.91 rasterizes its atlas once. Keep a small bank of native pixel
// sizes so a resized window can switch fonts without rebuilding GPU textures.
struct FontSet {
    float rasterScale;
    Fonts fonts;
};
std::vector<FontSet> gFontSets;

void LoadFonts(const State&) {
    ImGuiIO& io = ImGui::GetIO();
    // The game size also draws the summary bars' cards (Port::CardFont): Nidoran's ♂ / ♀, which the built-in font
    // lacks, come from hippodrome-utils' Unifont subset (fonts/unifont_subset.otf in diaulos.o2r), merged in.
    static std::string unifont;
    if (unifont.empty() && !Port::ReadAppFile("fonts/unifont_subset.otf", unifont)) unifont.clear();
    // ♂ / ♀, the letters past Latin-1 of the language prompt in the system language (Japanese, Korean) and of the
    // languages' own names (the Language menu): only the ones these strings use, so the atlas stays small
    static ImVector<ImWchar> kSymbols;
    if (kSymbols.empty()) {
        ImFontGlyphRangesBuilder builder;
        builder.AddChar(0x2640);
        builder.AddChar(0x2642);
        // (the prompt has a second language, the ROM's: the Japanese one's is the one past Latin-1)
        for (const std::string& locale : { Port::SystemLanguage(), std::string("jp") }) {
            if (locale.empty()) continue;
            for (const char* id : { "LANGUAGE_PROMPT_OFFICIAL", "LANGUAGE_PROMPT_OFFICIAL_UNSUPPORTED",
                                    "LANGUAGE_PROMPT_UNOFFICIAL", "LANGUAGE_PROMPT_QUESTION", "LANGUAGE_PROMPT_NO",
                                    "LANGUAGE_PROMPT_YES", "LANGUAGE_PROMPT_AFTER", "LANGUAGE_PROMPT_OK" }) {
                builder.AddText(Port::PortString(id, locale.c_str()));
            }
            for (const char* code : { "en", "es", "jp", "pt", "de", "ko", "fr", "it" }) {
                builder.AddText(LanguageName(code, locale).c_str());
            }
        }
        for (const char* id : { "LANGUAGE_NATIVE_JP", "LANGUAGE_NATIVE_KO" }) {
            builder.AddText(Port::PortString(id, "en"));
        }
        // the launcher in Japanese and Korean (it can change to them while it runs; the other languages are Latin-1,
        // which the built-in font has)
        for (const char* lang : { "jp", "ko" }) {
            builder.AddText(Port::LauncherTextColumn(lang).c_str());
            for (const char* code : hu_language_codes) builder.AddText(LanguageName(code, lang).c_str());
        }
        for (ImWchar c = 0; c < 0x100; c++) { // (the built-in font has Latin-1)
            builder.UsedChars[c >> 5] &= ~(1u << (c & 31));
        }
        builder.BuildRanges(&kSymbols);
    }
    static ImVector<ImWchar> kPlay; // the big font only writes PLAY
    if (kPlay.empty()) {
        ImFontGlyphRangesBuilder builder;
        for (const char* lang : { "jp", "ko" }) builder.AddText(Port::LauncherText("PLAY", lang).c_str());
        builder.BuildRanges(&kPlay);
    }
    auto add = [&](float size, float rasterScale, const ImVector<ImWchar>* merged = nullptr) {
        ImFontConfig cfg;
        cfg.SizePixels = size * rasterScale;
        ImFont* font = io.Fonts->AddFontDefault(&cfg);
        if (merged != nullptr && !unifont.empty()) {
            ImFontConfig merge;
            merge.MergeMode = true;
            merge.FontDataOwnedByAtlas = false;
            io.Fonts->AddFontFromMemoryTTF(unifont.data(), (int)unifont.size(), cfg.SizePixels, &merge, merged->Data);
        }
        font->Scale = 1.0f / rasterScale;
        return font;
    };
    for (float scale : { 0.625f, 0.75f, 1.0f, 1.25f, 1.5f, 2.0f, 2.5f, 3.0f }) {
        gFontSets.push_back(
            { scale, { add(13, scale), add(11, scale), add(16, scale), add(20, scale), add(32, scale, &kPlay) } });
    }
    // The symbols are hundreds of characters: rasterized for each size of the bank they would need a 4096x8192 atlas
    // (128 MB of video memory, more than some GPUs' largest texture). They are drawn at a few sizes instead, and the
    // text fonts' glyphs point at the nearest one above their own.
    if (unifont.empty()) return;
    std::vector<ImFont*> sources;
    for (float size : { 11.0f, 13.0f, 16.0f, 24.0f, 32.0f, 48.0f }) {
        ImFontConfig cfg;
        cfg.FontDataOwnedByAtlas = false;
        cfg.OversampleH = 1;
        sources.push_back(
            io.Fonts->AddFontFromMemoryTTF(unifont.data(), (int)unifont.size(), size, &cfg, kSymbols.Data));
    }
    io.Fonts->Build();
    for (const FontSet& set : gFontSets) {
        for (ImFont* font : { set.fonts.body, set.fonts.small, set.fonts.game }) {
            const ImFont* source = sources.back();
            for (size_t i = sources.size(); i-- > 0;) {
                if (sources[i]->FontSize >= font->FontSize) source = sources[i];
            }
            const float k = font->FontSize / source->FontSize;
            for (const ImFontGlyph& g : source->Glyphs) {
                if (font->FindGlyphNoFallback((ImWchar)g.Codepoint) != nullptr) continue;
                font->AddGlyph(nullptr, (ImWchar)g.Codepoint, g.X0 * k, font->Ascent + (g.Y0 - source->Ascent) * k,
                               g.X1 * k, font->Ascent + (g.Y1 - source->Ascent) * k, g.U0, g.V0, g.U1, g.V1,
                               g.AdvanceX * k);
            }
            font->BuildLookupTable();
        }
    }
}


// the N64 picture (tools/launcher/assets, packed into diaulos.o2r); Game Boy cartridges are drawn by
// Cartridge() from the ROM
ImTextureID Picture(Fast::Fast3dGui* gui, const char* name) {
    if (gui == nullptr) {
        return nullptr;
    }
    std::string key = std::string("launcher_") + name;
    if (!gui->HasTextureByName(key)) {
        try {
            gui->LoadTextureFromRawImage(key, std::string("textures/launcher/") + name + ".png");
        } catch (...) {
            return nullptr;
        }
    }
    return gui->GetTextureByName(key);
}

// ---- controls: libultraship's ControlDeck mappings (gControllers.* in diaulos.cfg.json) --------------------------

// one N64 input: a button, or a direction of the stick (button == 0)
struct Input {
    const char* name;
    CONTROLLERBUTTONS_T button;
    Ship::Direction dir;
};
const Input kInputs[] = {
    { "A", BTN_A, Ship::UP },           { "B", BTN_B, Ship::UP },
    { "Z", BTN_Z, Ship::UP },           { "LZ", PORT_BTN_LZ, Ship::UP }, // LZ: the port's extra button (Engine.cpp)
    { PORT_TR_NOOP("Start"), BTN_START, Ship::UP },   { "L", BTN_L, Ship::UP },
    { "R", BTN_R, Ship::UP },
    { PORT_TR_NOOP("D-Pad Up"), BTN_DUP, Ship::UP },  { PORT_TR_NOOP("D-Pad Down"), BTN_DDOWN, Ship::UP },
    { PORT_TR_NOOP("D-Pad Left"), BTN_DLEFT, Ship::UP }, { PORT_TR_NOOP("D-Pad Right"), BTN_DRIGHT, Ship::UP },
    { PORT_TR_NOOP("C Up"), BTN_CUP, Ship::UP },      { PORT_TR_NOOP("C Down"), BTN_CDOWN, Ship::UP },
    { PORT_TR_NOOP("C Left"), BTN_CLEFT, Ship::UP },  { PORT_TR_NOOP("C Right"), BTN_CRIGHT, Ship::UP },
    { PORT_TR_NOOP("Stick Up"), 0, Ship::UP },        { PORT_TR_NOOP("Stick Down"), 0, Ship::DOWN },
    { PORT_TR_NOOP("Stick Left"), 0, Ship::LEFT },    { PORT_TR_NOOP("Stick Right"), 0, Ship::RIGHT },
};
constexpr int kInputCount = sizeof(kInputs) / sizeof(kInputs[0]);

struct Binding {
    std::string id, name;
    bool pad; // a controller binding (else keyboard or mouse)
};

std::shared_ptr<Ship::Controller> PortController(int port) {
    auto deck = ControllerGetControlDeck();
    return deck ? deck->GetControllerByPort((uint8_t)port) : nullptr;
}

// libultraship's names use Font Awesome arrows, which the launcher's font does not have
std::string InputName(std::string s) {
    const std::pair<const char*, const char*> words[] = {
        { ICON_FA_ARROW_UP, Tr("Up") }, { ICON_FA_ARROW_DOWN, Tr("Down") }, { ICON_FA_ARROW_LEFT, Tr("Left") },
        { ICON_FA_ARROW_RIGHT, Tr("Right") }, { ICON_FA_BARS, "Start" }, { ICON_FA_PLUS, "+" },
        { ICON_FA_MINUS, "-" }, { "Left Stick", "LS" }, { "Right Stick", "RS" },
    };
    for (auto [from, to] : words) {
        for (size_t at; (at = s.find(from)) != std::string::npos;) {
            s.replace(at, strlen(from), to);
        }
    }
    return s;
}

std::vector<Binding> Bindings(int port, const Input& in) {
    std::vector<Binding> list;
    auto c = PortController(port);
    if (c == nullptr) {
        return list;
    }
    auto add = [&](const std::string& id, const auto& m) {
        const bool pad = m->GetPhysicalDeviceType() == Ship::PhysicalDeviceType::SDLGamepad;
        std::string name = InputName(m->GetPhysicalInputName());
        if (pad) { // as the player's controller labels it ("Cross", "L1"; "D-Pad Up" and sticks stay)
            const size_t sp = name.find(' ');
            const std::string head = name.substr(0, sp), label = Port::PadInputLabel(port, head);
            if (label != head) name = label + (sp == std::string::npos ? "" : name.substr(sp));
        }
        // the names that are words ("D-Pad Up" of kInputs, a PlayStation controller's shapes); the rest stay as printed
        static const char* const kShapes[] = { PORT_TR_NOOP("Cross"), PORT_TR_NOOP("Circle"), PORT_TR_NOOP("Square"),
                                               PORT_TR_NOOP("Triangle") };
        for (const char* shape : kShapes) {
            if (name == shape) name = Tr(shape);
        }
        if (name.rfind("D-Pad ", 0) == 0) name = Tr(name.c_str());
        list.push_back({ id, name, pad });
    };
    if (in.button != 0) {
        for (auto& [id, m] : c->GetButton(in.button)->GetAllButtonMappings()) add(id, m);
    } else {
        for (auto& [id, m] : c->GetLeftStick()->GetAllAxisDirectionMappingByDirection(in.dir)) add(id, m);
    }
    // keyboard first, then the controller; stable order (the mappings live in unordered maps)
    std::sort(list.begin(), list.end(),
              [](const Binding& a, const Binding& b) { return a.pad != b.pad ? b.pad : a.id < b.id; });
    return list;
}

void RemoveBinding(int port, const Input& in, const std::string& id) {
    auto c = PortController(port);
    if (c == nullptr) {
        return;
    }
    if (in.button != 0) {
        c->GetButton(in.button)->ClearButtonMapping(id);
    } else {
        c->GetLeftStick()->ClearAxisDirectionMapping(in.dir, id);
    }
    CVarSave();
}

// Binds the key or controller input held right now to `in` (replacing binding `replaceId`, when set) and returns true
// when one is held; with save false it only reports that, for waiting until the inputs are released. Keyboard keys
// come from the window's last key-down scancode, controller buttons and axes from libultraship's factories (they poll
// SDL).
bool CaptureBinding(int port, const Input& in, const std::string& replaceId,
                    const std::shared_ptr<Ship::Window>& window, bool save) {
    auto deck = ControllerGetControlDeck();
    auto c = PortController(port);
    auto cvars = CVarGetConsoleVariable();
    if (deck == nullptr || c == nullptr || cvars == nullptr) {
        return false;
    }
    int32_t scancode = window->GetLastScancode();
    if (scancode == Ship::KbScancode::LUS_KB_ESCAPE) {
        return true; // Esc cancels (the launcher window handles it)
    }
    auto key = (Ship::KbScancode)scancode;
    bool isKey = scancode > 0;
    if (in.button != 0) {
        std::shared_ptr<Ship::ControllerButtonMapping> m =
            isKey ? std::make_shared<Ship::KeyboardKeyToButtonMapping>(port, in.button, key, deck, window, cvars)
                  : Ship::ButtonMappingFactory::CreateButtonMappingFromSDLInput(port, in.button, cvars, deck);
        if (m == nullptr || !save) {
            return m != nullptr;
        }
        auto button = c->GetButton(in.button);
        if (!replaceId.empty() && replaceId != m->GetButtonMappingId()) {
            button->ClearButtonMapping(replaceId);
        }
        button->AddButtonMapping(m);
        m->SaveToConfig();
        button->SaveButtonMappingIdsToConfig();
    } else {
        std::shared_ptr<Ship::ControllerAxisDirectionMapping> m =
            isKey ? std::make_shared<Ship::KeyboardKeyToAxisDirectionMapping>(port, Ship::LEFT_STICK, in.dir, key,
                                                                              deck, window, cvars)
                  : Ship::AxisDirectionMappingFactory::CreateAxisDirectionMappingFromSDLInput(port, Ship::LEFT_STICK,
                                                                                              in.dir, cvars, deck);
        if (m == nullptr || !save) {
            return m != nullptr;
        }
        auto stick = c->GetLeftStick();
        if (!replaceId.empty() && replaceId != m->GetAxisDirectionMappingId()) {
            stick->ClearAxisDirectionMapping(in.dir, replaceId);
        }
        stick->AddAxisDirectionMapping(in.dir, m);
        m->SaveToConfig();
        stick->SaveAxisDirectionMappingIdsToConfig();
    }
    CVarSetInteger(("gControllers.Port" + std::to_string(port + 1) + ".HasConfig").c_str(), 1);
    CVarSave();
    return true;
}

// the defaults (Engine.cpp, the same as pokemonStadiumRecomp's): keyboard and controller for player 1, the controller
// only for the others
void ResetBindings(int port) {
    auto c = PortController(port);
    if (c == nullptr) {
        return;
    }
    c->ClearAllMappings();
    if (port == 0) {
        c->AddDefaultMappings(Ship::PhysicalDeviceType::Keyboard);
    }
    c->AddDefaultMappings(Ship::PhysicalDeviceType::SDLGamepad);
    CVarSave();
}

// ---- the launcher window ---------------------------------------------------------------------------------------------

constexpr float kDesktopW = 1060, kH = 556; // the design size (the simpler macOS Launcher.swift stays 960 wide)
constexpr float kHandheldW = 960;           // the handheld layout's design width
constexpr float kHandheldH = 540;   // the handheld layout's design height (16:9, the Thor's and most phones' shape)

bool Handheld() {
#if defined(__ANDROID__)
    return true;
#else
    static const bool on = getenv("PORT_LAUNCHER_HANDHELD") != nullptr;
    return on;
#endif
}

float DesignW() {
    return Handheld() ? kHandheldW : kDesktopW;
}

// The gamepads' navigation inputs (all connected pads; the left stick counts as the D-pad), plus the keyboard's.
struct NavInput {
    bool up = false, down = false, left = false, right = false, accept = false, back = false;
};

NavInput ReadNavInput() {
    NavInput in;
    int n = 0;
    if (SDL_JoystickID* ids = SDL_GetGamepads(&n)) {
        for (int i = 0; i < n; i++) {
            SDL_Gamepad* g = SDL_GetGamepadFromID(ids[i]);
            if (g == nullptr) {
                g = SDL_OpenGamepad(ids[i]); // stays open (libultraship's deck opens them too)
            }
            if (g == nullptr) {
                continue;
            }
            const int x = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY);
            in.up |= SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_UP) || y < -20000;
            in.down |= SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_DOWN) || y > 20000;
            in.left |= SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_LEFT) || x < -20000;
            in.right |= SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_RIGHT) || x > 20000;
            in.accept |= SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_SOUTH) || SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_START);
            in.back |= SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_EAST);
        }
        SDL_free(ids);
    }
    in.up |= ImGui::IsKeyDown(ImGuiKey_UpArrow);
    in.down |= ImGui::IsKeyDown(ImGuiKey_DownArrow);
    in.left |= ImGui::IsKeyDown(ImGuiKey_LeftArrow);
    in.right |= ImGui::IsKeyDown(ImGuiKey_RightArrow);
    in.accept |= ImGui::IsKeyDown(ImGuiKey_Enter) || ImGui::IsKeyDown(ImGuiKey_Space);
    in.back |= ImGui::IsKeyDown(ImGuiKey_Escape) || ImGui::IsKeyDown(ImGuiKey_AppBack); // (Android's back button)
    return in;
}

class LauncherWindow : public Ship::GuiWindow {
  public:
    LauncherWindow(State* state, bool* play, bool* quit, bool* restart, Fast::Fast3dGui* gui, std::shared_ptr<Ship::Window> window)
        : GuiWindow("gLauncherWindowOpen", "Diaulos Launcher", ImVec2(DesignW(), kH)), mState(state), mPlay(play),
          mQuit(quit), mRestart(restart), mGui(gui), mWindow(std::move(window)) {
        // requested before, but the game started with another one: that renderer could not start here
        mRendererFailed = state->renderer != ActiveRenderer() ? state->renderer : 0;
        if (mRendererFailed != 0) {
            mRendererFailedReason = RendererUnavailableReason(mRendererFailed);
            fprintf(stderr, "[launcher] %s\n", mRendererFailedReason.c_str());
        }
    }

    void Draw() override {
        // The launcher does its own scaling (mScale, the font sets). libultraship doubles ImGui's sizes and fonts on
        // Android for its own menus (Gui.cpp: ScaleAllSizes(2), FontGlobalScale = 2); on top of mScale that drew every
        // label twice too large for its button. Undo it for the launcher's frame and put it back after.
        ImGuiIO& io = ImGui::GetIO();
        ImGuiStyle& style = ImGui::GetStyle();
        const float globalScale = io.FontGlobalScale;
        const ImGuiStyle savedStyle = style;
        if (globalScale != 1.0f) {
            style.ScaleAllSizes(1.0f / globalScale);
            io.FontGlobalScale = 1.0f;
        }
        DrawLauncher();
        if (globalScale != 1.0f) {
            io.FontGlobalScale = globalScale;
            style = savedStyle;
        }
    }

    void DrawLauncher() {
        Port::UpdatePadAssignment(); // (a controller connected or disconnected: each its own player)
        ImGuiViewport* vp = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(vp->Pos);
        ImGui::SetNextWindowSize(vp->Size);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, HexV(Theme::window));
        ImGui::Begin("##launcher", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                         ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollWithMouse);
        // above libultraship's game view window ("Main Game"), which would otherwise cover it (and take the mouse)
        ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
        // the 1060x556 design (960x540 handheld), scaled to the window and centered
        const float designH = Handheld() ? kHandheldH : kH;
        mScale = std::min(vp->Size.x / DesignW(), vp->Size.y / designH);
        mOrigin = ImVec2(vp->Pos.x + (vp->Size.x - DesignW() * mScale) / 2, vp->Pos.y + (vp->Size.y - designH * mScale) / 2);
        mPixelDensity = 1.0f;
        if (SDL_Window* sdl = MainWindow()) {
            mPixelDensity = std::max(1.0f, SDL_GetWindowPixelDensity(sdl));
        }
        const float target = std::max(0.01f, mScale * mPixelDensity);
        if (!gFontSets.empty()) {
            const auto nearest = std::min_element(gFontSets.begin(), gFontSets.end(), [target](const FontSet& a, const FontSet& b) {
                return std::abs(std::log(a.rasterScale / target)) < std::abs(std::log(b.rasterScale / target));
            });
            gFonts = nearest->fonts;
        }
        if (gFonts.body) ImGui::PushFont(gFonts.body);
        ImGui::PushStyleColor(ImGuiCol_Text, HexV(Theme::text));
        ImGui::PushStyleColor(ImGuiCol_Button, HexV(Theme::button));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, HexV(Theme::buttonHover));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, HexV(Theme::cardBorder));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, HexV(Theme::button));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, HexV(Theme::buttonHover));
        ImGui::PushStyleColor(ImGuiCol_CheckMark, HexV(Theme::text));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 5 * mScale);
        DrawElement();
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(7);
        if (gFonts.body) ImGui::PopFont();
        ImGui::End();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar(2);
    }

  protected:
    void UpdateElement() override {
    }

    // the Recommended settings for this machine, worked out again when the game window's size or shape changes
    const Port::GraphicsPick& Recommended() {
        if (!mGpuKnown) {
            mGpu = Port::QueryGpuFacts();
            mGpuKnown = true;
        }
        mPick = Port::RecommendedGraphics();
        return mPick;
    }
    // A new configuration starts with the Recommended settings of this machine (Engine.cpp marks it): set them the
    // first time the launcher is up, when the renderer can say which graphics chip it has.
    void ApplyFirstRunGraphics() {
        if (CVarGetInteger("gPort.Graphics.TunePending", 0) == 0) return;
        CVarClear("gPort.Graphics.TunePending");
        const Port::GraphicsPick& pick = Recommended();
        SetResolution({ pick.resMode, pick.resValue });
        SetUpscale(Port::kUpscaleSmooth);
        SetMsaa(pick.msaa);
        mState->smooth = pick.smooth;
        mChanged = true;
        SPDLOG_INFO("Graphics for this computer: {}", Port::DescribePick(mGpu, pick));
        fprintf(stderr, "[graphics] for this computer: %s (graphics memory %.1f GB, system %.1f GB)\n",
                Port::DescribePick(mGpu, pick).c_str(), mGpu.memoryBytes / 1073741824.0, mGpu.systemRamBytes / 1073741824.0);
        CVarSave();
    }

    void DrawElement() override {
        State& s = *mState;
        mChanged = ApplyPick(s);
        ApplyFirstRunGraphics();
        if (Handheld()) {
            if (PromptOpen(s)) {
                NavBeginFrame();
                mDefaultFocus = 0;
                Prompt(s);
                NavEndFrame();
            } else {
                if (mChanged && mPage == kPageLanguage) mRomsBeside = Port::FindLanguageRomsBeside(s.rom);
                DrawHandheld();
            }
            if (mChanged) {
                Store(s);
            }
            return;
        }
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const bool prompt = PromptOpen(s);
        ImGui::BeginDisabled(prompt);

        // header: title | subtitle, line
        Text(16, 10, "diaulos", gFonts.title);
        Text(190, 11, "|", gFonts.title, Theme::cardBorder);
        Fit(206, 14, 262, Tr("PC port · Transfer Pak"), gFonts.body, Theme::dim);
        LauncherLanguageButton(s, 480, 8, 170, 30);
        dl->AddRectFilled(P(0, 44), P(DesignW(), 45), Hex(Theme::cardBorder));
        Tools();
        if (getenv("PORT_LAUNCHER_OPEN_GRAPHICS") != nullptr && !mGraphicsTestOpened) { // test hook (as OPEN_TOOLS)
            mGraphicsTestOpened = mGraphics = true;
        }
        if (getenv("PORT_LAUNCHER_OPEN_SOUND") != nullptr && !mSoundTestOpened) { // test hook (as OPEN_TOOLS)
            mSoundTestOpened = mSound = true;
        }
        if (getenv("PORT_LAUNCHER_OPEN_ENHANCEMENTS") != nullptr && !mEnhancementsTestOpened) { // test hook
            mEnhancementsTestOpened = mEnhancements = true;
        }
        if (getenv("PORT_LAUNCHER_OPEN_CHEATS") != nullptr && !mCheatsTestOpened) { // test hook (as OPEN_TOOLS)
            mCheatsTestOpened = mCheats = true;
        }
        if (getenv("PORT_LAUNCHER_OPEN_SAVE_EDITOR") != nullptr && !mSaveEditorTestOpened) { // test hook (as OPEN_TOOLS)
            mSaveEditorTestOpened = mSaveEditor = true;
        }
        if (gSaveEditor.IsOpen()) {
            EditorPanel(16, 58, DesignW() - 32, kH - 58 - 16);
        } else if (mTools) {
            ToolsPanel(16, 58, DesignW() - 32, 366);
        } else if (mSaveEditor) {
            SaveEditorPanel(16, 58, DesignW() - 32, 366);
        } else if (mCheats) {
            CheatsPanel(16, 58, DesignW() - 32, 366);
        } else if (mControls) {
            ControlsPanel(16, 58, DesignW() - 32, 366);
        } else if (mEnhancements) {
            EnhancementsPanel(16, 58, DesignW() - 32, 366);
        } else if (mGraphics) {
            GraphicsPanel(16, 58, DesignW() - 32, 366);
        } else if (mSound) {
            SoundPanel(16, 58, DesignW() - 32, 366);
        } else {
            for (int i = 0; i < 4; i++) {
                const float cardW = (DesignW() - 32 - 3 * 14) / 4;
                PlayerCard(i, 16 + i * (cardW + 14), 58, cardW, 366);
            }
        }
        if (!gSaveEditor.IsOpen()) { // (the editor takes the whole page under the header)
            ImGui::BeginDisabled(mCapture >= 0);
            BottomBar(0, 440, DesignW(), 116);
            ImGui::EndDisabled();
        }
        ImGui::EndDisabled();
        if (prompt) {
            Prompt(s);
        }
        if (mChanged) {
            Store(s);
        }
    }

  private:
    // PLAY: once the files check out
    void RequestPlay(State& s) {
        if (!ReadyToPlay(s)) {
            return;
        }
        *mPlay = true;
    }

    // a paragraph wrapped to `w` design units at (x, y); returns its height in design units
    float Paragraph(float x, float y, float w, const std::string& t, ImFont* font, uint32_t color = Theme::text) {
        ImFont* f = font != nullptr ? font : ImGui::GetFont();
        const float size = (font != nullptr ? font->FontSize * font->Scale : ImGui::GetFontSize()) * mScale;
        const std::string lines = Wrap(f, w, t);
        ImGui::GetWindowDrawList()->AddText(f, size, P(x, y), Hex(color), lines.c_str());
        return f->CalcTextSizeA(size, FLT_MAX, 0, lines.c_str()).y / mScale;
    }

    std::string mToolsStatus;
    bool mToolsTestOpened = false, mTools = false;
    void Tools() {
        const bool testOpen = getenv("PORT_LAUNCHER_OPEN_TOOLS") != nullptr && !mToolsTestOpened;
        ImGui::BeginDisabled(mCapture >= 0 || (gSaveEditor.IsOpen() && !Handheld()));
        const bool opened = Button(Tr("Files & help"), DesignW() - 160, 8, 144, 30);
        // Cheats (Debug only, beside Files & help: turning Debug off clears them; on handhelds: Files & help > Cheats)
        const bool cheatsSet = Port::AnyCheatSet();
        if (!Handheld() && mState->debug) {
            const uint32_t on = cheatsSet ? 0x8A5A12 : Theme::button; // amber while a cheat is set
            if (ColorButton(mCheats ? Tr("Players") : Tr("Cheats"), DesignW() - 270, 8, 100, 30, mCheats ? Theme::button : on,
                            mCheats || !cheatsSet ? Theme::buttonHover : 0xA06A1A) && mCapture < 0) {
                mCheats = !mCheats;
                mCheatsLoaded = false;
                mGraphics = mControls = mTools = mSound = mEnhancements = mSaveEditor = false;
            }
            if (ImGui::IsItemHovered()) {
                Tip(cheatsSet ? Tr("Cheats are on (they are kept for the next start). Click to see or turn them off.")
                              : Tr("Battle cheats for each player and Game Boy GameShark codes (all off)"));
            }
        }
        // Save editor (Debug, beside Cheats; on handhelds: Files & help > Save editor)
        if (!Handheld() && mState->debug) {
            if (Button(mSaveEditor ? Tr("Players") : Tr("Save editor"), DesignW() - 390, 8, 110, 30) && mCapture < 0) {
                mSaveEditor = !mSaveEditor;
                mSaveEditorLoaded = false;
                mGraphics = mControls = mTools = mSound = mEnhancements = mCheats = false;
            }
            if (ImGui::IsItemHovered()) {
                Tip(Tr("Stadium 2 progress in the active save: castle, cups, Rival, round, Free Battle stages"));
            }
        }
        ImGui::EndDisabled();
        if ((opened && mCapture < 0) || testOpen) {
            mToolsTestOpened = true;
            mTools = !mTools;
            mCheats = mSaveEditor = false;
            mCheckFresh = false; // (the setup check runs again when the page opens)
            mToolsStatus.clear();
            if (Handheld()) GoToPage(mTools ? kPageTools : kPageHome);
        }
    }
    // ---- Files & help: the setup check, the Stadium save, troubleshooting and where the files are ----
    Port::LauncherCheck mCheck;
    std::string mCheckRom; // CheckRom's answer when the check ran
    bool mCheckFresh = false;
    void RunCheck() {
        const auto directory = fs::u8path(Ship::Context::GetAppDirectoryPath());
        mCheck = Port::CheckLauncherFiles(directory, mState->save, PreflightSlots(*mState));
        mCheckRom = CheckRom(mState->rom);
        mCheckFresh = true;
    }
    // "3 min ago" for a file's last change, "" if it is not there
    static std::string Age(const fs::path& path) {
        std::error_code ec;
        const auto when = fs::last_write_time(path, ec);
        if (ec) return "";
        const auto secs = std::chrono::duration_cast<std::chrono::seconds>(fs::file_time_type::clock::now() - when).count();
        if (secs < 60) return Tr("just now");
        if (secs < 3600) return TrF("{0} min ago", (long long)(secs / 60));
        if (secs < 86400) return TrF("{0} h ago", (long long)(secs / 3600));
        return TrF("{0} days ago", (long long)(secs / 86400));
    }
    // a small gray section title with a line under it
    void Section(float x, float y, float w, const char* title) {
        Fit(x, y, w, title, gFonts.small, Theme::dim);
        ImGui::GetWindowDrawList()->AddRectFilled(P(x, y + 18), P(x + w, y + 19), Hex(Theme::cardBorder));
    }
    // a status line: colored dot and wrapped text; returns its height
    float StatusLine(float x, float y, float w, uint32_t color, const std::string& t) {
        ImGui::GetWindowDrawList()->AddCircleFilled(P(x + 5, y + 8), 4 * mScale, Hex(color));
        return std::max(18.0f, Paragraph(x + 16, y, w - 16, t, gFonts.small, Theme::text)) + 4;
    }

    void ToolsPanel(float x, float y, float w, float h) {
        State& s = *mState;
        const auto directory = fs::u8path(Ship::Context::GetAppDirectoryPath());
        const bool hh = Handheld();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(P(x, y), P(x + w, y + h), Hex(Theme::card), 8 * mScale);
        dl->AddRect(P(x, y), P(x + w, y + h), Hex(Theme::cardBorder), 8 * mScale);
        PanelTitle(x, y, x + w - 108, Tr("FILES & HELP"), Tr("Check your setup, manage the Stadium 2 save, get help."));
        if (Button(Tr("Done"), x + w - 108, y + 9, 94, 26)) {
            mTools = false;
            if (hh) GoToPage(kPageHome);
        }
        dl->AddRectFilled(P(x, y + 44), P(x + w, y + 45), Hex(Theme::cardBorder));
        if (!mCheckFresh || mChanged) RunCheck();

        const float colW = (w - 42) / 2, lx = x + 14, rx = x + 28 + colW;
        const float bh = hh ? 34 : 26; // (fingers)

        // left: setup check
        float ly = y + 56;
        Section(lx, ly, colW, Tr("SETUP"));
        ly += 26;
        if (mCheckRom.empty()) ly += StatusLine(lx, ly, colW, Theme::green, TrF("Stadium 2 ROM: {0}, the expected dump.", RomLabel(s.rom)));
        else ly += StatusLine(lx, ly, colW, Theme::red, TrF("Stadium 2 ROM: {0}", s.rom.empty() ? std::string(Tr("none chosen yet.")) : mCheckRom));
        int shown = 0;
        for (const auto& e : mCheck.errors) if (shown++ < 3) ly += StatusLine(lx, ly, colW, Theme::red, e);
        for (const auto& wn : mCheck.warnings) if (shown++ < 3) ly += StatusLine(lx, ly, colW, 0xE0A030, wn);
        if (shown > 3) ly += StatusLine(lx, ly, colW, Theme::dim, TrF("{0} more: press Check again after fixing these.", shown - 3));
        if (mCheck.errors.empty() && mCheck.warnings.empty()) {
            int paks = 0;
            for (const GbSlot& g : s.gb) paks += g.enabled && !g.rom.empty();
            ly += StatusLine(lx, ly, colW, Theme::green,
                             paks == 0   ? Tr("Save folder ready. No Transfer Pak in use.")
                             : paks == 1 ? Tr("Save folder and 1 Game Boy cartridge ready.")
                                         : TrF("Save folder and {0} Game Boy cartridges ready.", paks));
        }
        if (Button(Tr("Check again"), lx, ly + 4, 120, bh)) {
            RunCheck();
            mToolsStatus = mCheckRom.empty() && mCheck.errors.empty() && mCheck.warnings.empty() ? Tr("Checked: everything is ready.") : Tr("Checked.");
        }
        ly += bh + 18;

        // left: the Stadium save
        Section(lx, ly, colW, Tr("STADIUM 2 SAVE"));
        ly += 26;
        {
            const fs::path save = fs::u8path(s.save);
            std::error_code ec;
            const auto size = fs::file_size(save, ec);
            std::string line = FileName(s.save);
            if (!ec) line += TrF("  ·  {0} KB  ·  changed {1}", (long long)(size / 1024), Age(save));
            else line += Tr("  ·  not created yet");
            ly += Paragraph(lx, ly, colW, line, gFonts.body) + 4;
            int backups = 0;
            for (fs::directory_iterator it(fs::u8path(s.save + ".backups"), ec), end; !ec && it != end; it.increment(ec)) backups++;
            ly += 4 + Paragraph(lx, ly, colW, ec && backups == 0 ? Tr("The game creates it the first time it saves.")
                                     : backups == 0 ? Tr("A copy of the save is kept each time the game starts (the last five).")
                                     : backups == 1 ? Tr("1 earlier copy kept (one per game start, the last five).")
                                                    : TrF("{0} earlier copies kept (one per game start, the last five).", backups),
                      gFonts.small, Theme::dim);
            ly += 6;
        }
        float bx = lx;
        if (Button(Tr("Export save"), bx, ly, 110, bh)) {
            std::string path, error;
            if (Port::ExportStadiumSave(fs::u8path(s.save), directory, path, error)) {
                mToolsStatus = hh ? Tr("Exported. Choose where to keep the copy. The active save is unchanged.")
                                  : TrF("Exported to {0} The active save is unchanged.", path);
                OfferExport(path);
            } else mToolsStatus = error;
        }
        bx += 116;
        if (!hh && Button(Tr("Show in folder"), bx, ly, 120, bh)) OpenFolder(save_parent(s.save));
        ly += bh + 8;
        if (s.debug) {
            // battle debug aids (read by the game through Port_DebugWeakCom, os_devices.cpp), as in Plethron
            ly += 10;
            Section(lx, ly, colW, Tr("DEBUG"));
            ly += 26;
            bool weak = CVarGetInteger("gLauncher.DebugWeakCom", 0) != 0;
            if (Check(Tr("COM Pokémon at 1 HP (one hit wins a round)"), &weak, lx, ly)) {
                CVarSetInteger("gLauncher.DebugWeakCom", weak ? 1 : 0);
            }
            ly += bh + 4;
            if (hh && Button(Port::AnyCheatSet() ? Tr("Cheats (on)") : Tr("Cheats"), lx, ly, 120, bh)) { // (desktop: the header)
                mTools = false;
                GoToPage(kPageCheats);
            }
            if (hh && Button(Tr("Save editor"), lx + 126, ly, 120, bh)) {
                mTools = false;
                GoToPage(kPageSaveEditor);
            }
            if (hh) ly += bh + 4;
            // (Port_DebugMenuEnabled: with Debug checked, the main menu's Options opens the game's debug menu)
            Fit(lx, ly + 4, colW, Tr("Main menu > Options opens the debug menu (Battle Debug: its last row)"), gFonts.small, Theme::dim);
            ly += bh + 4;
        }

        // right: troubleshooting
        float ry = y + 56;
        Section(rx, ry, colW, Tr("TROUBLESHOOTING"));
        ry += 26;
        auto action = [&](const char* label, float bw, const std::string& hint) {
            const bool clicked = Button(label, rx, ry, bw, bh);
{
                const float hw = colW - bw - 10;
                const std::string lines = Wrap(gFonts.small, hw, hint);
                Hint(rx + bw + 10, ry + (lines.find('\n') == std::string::npos ? (bh - 14) / 2 : 0), hw, bh + 4, hint);
            }
            ry += bh + 8;
            return clicked;
        };
        if (action(Tr("Export diagnostics"), 170, Tr("A report on this setup for a bug report.\nRead it before you share it."))) {
            std::string path, error;
            if (Port::ExportLauncherDiagnostics(directory, PORT_BUILD_VERSION, RendererName(s.renderer),
                                                RendererName(ActiveRenderer()), path, error)) {
                mToolsStatus = hh ? Tr("Report written. Choose where to keep it.") : TrF("Report written: {0}", path);
                OfferExport(path);
            } else mToolsStatus = error;
        }
        if (!hh) {
            if (s.autoPlay && action(Tr("Turn off Auto-play"), 170, Tr("Auto-play skips this launcher.\nHold Shift while starting to see it."))) {
                s.autoPlay = false;
                mChanged = true;
                mToolsStatus = Tr("Auto-play is off: the launcher shows at every start.");
            }
            if (Renderers().size() > 1 &&
                action(Tr("Use the safe renderer"), 170, Tr("If the game window stays black or crashes:\nswitches to the most compatible one."))) {
#ifdef __APPLE__
                s.renderer = Fast::FAST3D_SDL_METAL;
#else
                s.renderer = Fast::FAST3D_SDL_OPENGL;
#endif
                s.autoPlay = false; mChanged = true;
                mToolsStatus = TrF("Next start uses {0}. Auto-play is off.", RendererName(s.renderer));
            }
        }
        ry += 6;

        // right: where things are
        Section(rx, ry, colW, Tr("WHERE YOUR FILES ARE"));
        ry += 26;
        if (hh) {
            ry += Paragraph(rx, ry, colW, Tr("Android/data/com.teamhippodrome.diaulos/files on the device: reach it over USB "
                                          "or with a file manager that shows app files."), gFonts.small) + 6;
            ry += Paragraph(rx, ry, colW, Tr("saves/ the Stadium 2 and Game Boy saves   imported/ the files you picked   "
                                          "exports/ and diagnostics/ what Export wrote"), gFonts.small, Theme::dim) + 6;
        } else {
            ry += Paragraph(rx, ry, colW, Port::PathUtf8(directory), gFonts.small) + 6;
            ry += Paragraph(rx, ry, colW, Tr("saves/ the Stadium 2 and Game Boy saves   exports/ and diagnostics/ what Export "
                                          "wrote   diaulos.cfg.json the settings"), gFonts.small, Theme::dim) + 6;
            if (Button(Tr("Open folder"), rx, ry, 110, bh)) OpenFolder(directory);
            Paragraph(rx + 120, ry + 6, colW - 120, Tr("Start with --launcher to skip Auto-play, --safe-mode to reset the renderer."),
                      gFonts.small, Theme::dim);
        }

        // the last action's result, along the bottom
        if (!mToolsStatus.empty()) {
            const float sy = y + h - 30;
            dl->AddRectFilled(P(x, sy - 6), P(x + w, sy - 5), Hex(Theme::cardBorder));
            std::string status = mToolsStatus;
            std::replace(status.begin(), status.end(), '\n', ' ');
            Paragraph(lx, sy, w - 28, status, gFonts.small, Theme::text);
        }
    }
    static fs::path save_parent(const std::string& save) { return fs::u8path(save).parent_path(); }

    int mRendererFailed = 0; // the requested renderer, when the game started with another (it could not start)
    std::string mRendererFailedReason; // why, for the renderer button's tooltip
    // design coordinates -> screen
    ImVec2 P(float x, float y) const {
        return ImVec2(std::round((mOrigin.x + x * mScale) * mPixelDensity) / mPixelDensity,
                      std::round((mOrigin.y + (y - mScrollOffset) * mScale) * mPixelDensity) / mPixelDensity);
    }

    // ---- scrolling: a panel's rows that outgrow it ----
    // BeginScroll(id, x, y, w, h) ... EndScroll(bottom) draws what lies between them moved up by the area's offset and
    // clipped to the area, in the same design coordinates as anywhere else. EndScroll takes the design y where the
    // content ends (unscrolled); when it reaches past the area, a scroll bar shows at its right edge (drag it, click its
    // track, or turn the mouse wheel over the area; the handheld focus scrolls its item into view, NavItem).
    struct ScrollArea {
        float offset = 0;  // design px scrolled
        float content = 0; // the content's height, last frame
        bool dragging = false;
        float grab = 0; // where the thumb was taken, from its top (design px)
    };
    static constexpr float kScrollBarW = 6, kScrollWheelStep = 48;
    std::map<std::string, ScrollArea> mScrollAreas;
    ScrollArea* mScroll = nullptr; // the area being drawn
    float mScrollX = 0, mScrollY = 0, mScrollW = 0, mScrollH = 0;
    float mScrollOffset = 0; // design px P() moves everything up by (the area's offset while it is drawn)

    void BeginScroll(const std::string& id, float x, float y, float w, float h) {
        ScrollArea& a = mScrollAreas[id];
        mScroll = &a;
        mScrollX = x, mScrollY = y, mScrollW = w, mScrollH = h;
        const float max = std::max(0.0f, a.content - h);
        if (ImGui::IsMouseHoveringRect(P(x, y), P(x + w, y + h)) && ImGui::IsWindowHovered() && !ImGui::IsAnyItemActive()) {
            a.offset -= ImGui::GetIO().MouseWheel * kScrollWheelStep;
        }
        a.offset = std::clamp(a.offset, 0.0f, max);
        ImGui::PushClipRect(P(x, y), P(x + w, y + h), true);
        mScrollOffset = a.offset;
    }

    void EndScroll(float bottom) {
        ScrollArea& a = *mScroll;
        mScrollOffset = 0;
        ImGui::PopClipRect();
        mScroll = nullptr;
        a.content = bottom - mScrollY;
        const float x = mScrollX + mScrollW - kScrollBarW - 4, y = mScrollY, h = mScrollH;
        if (a.content <= h + 0.5f) {
            a.offset = 0;
            return;
        }
        const float max = a.content - h;
        a.offset = std::min(a.offset, max);
        const float thumbH = std::max(24.0f, h * h / a.content);
        const float thumbY = y + (h - thumbH) * (a.offset / max);
        // the track takes the mouse: drag the thumb, or click the track to jump there
        ImGui::SetCursorScreenPos(P(x - 2, y));
        ImGui::PushID(&a);
        ImGui::InvisibleButton("##scroll", ImVec2((kScrollBarW + 4) * mScale, h * mScale));
        ImGui::PopID();
        const float mouseY = (ImGui::GetIO().MousePos.y - mOrigin.y) / mScale; // design y
        if (ImGui::IsItemActivated()) {
            a.dragging = true;
            a.grab = (mouseY >= thumbY && mouseY <= thumbY + thumbH) ? mouseY - thumbY : thumbH / 2;
        }
        if (!ImGui::IsItemActive()) a.dragging = false;
        if (a.dragging) {
            a.offset = std::clamp((mouseY - a.grab - y) / (h - thumbH) * max, 0.0f, max);
        }
        const bool lit = a.dragging || ImGui::IsItemHovered();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(P(x, y), P(x + kScrollBarW, y + h), Hex(Theme::window), kScrollBarW / 2 * mScale);
        const float ty = y + (h - thumbH) * (a.offset / max);
        dl->AddRectFilled(P(x, ty), P(x + kScrollBarW, ty + thumbH), Hex(lit ? Theme::dim : Theme::buttonHover),
                          kScrollBarW / 2 * mScale);
    }

    // (handheld) brings the focused item into the area being drawn, from next frame on
    void ScrollToItem(ImVec2 min, ImVec2 max) {
        if (mScroll == nullptr) return;
        const float top = (min.y - mOrigin.y) / mScale + mScrollOffset, bottom = (max.y - mOrigin.y) / mScale + mScrollOffset;
        const float pad = 8;
        if (top - pad < mScrollY + mScroll->offset) {
            mScroll->offset = top - pad - mScrollY;
        } else if (bottom + pad > mScrollY + mScrollH + mScroll->offset) {
            mScroll->offset = bottom + pad - mScrollY - mScrollH;
        }
        mScroll->offset = std::max(0.0f, mScroll->offset);
    }

    void Text(float x, float y, const std::string& t, ImFont* font = nullptr, uint32_t color = Theme::text) {
        ImFont* f = font != nullptr ? font : ImGui::GetFont();
        float size = (font != nullptr ? font->FontSize * font->Scale : ImGui::GetFontSize()) * mScale;
        ImGui::GetWindowDrawList()->AddText(f, size, P(x, y), Hex(color), t.c_str());
    }

    // ---- translated text in the design's boxes: a language's words are longer than the English ones they replace ----

    // `font` at `ratio` of its size, from the set rasterized nearest to that (a bitmap font scaled down loses strokes)
    ImFont* FontAt(ImFont* font, float ratio) {
        ImFont* const Fonts::*roles[] = { &Fonts::body, &Fonts::small, &Fonts::game, &Fonts::title, &Fonts::play };
        for (auto role : roles) {
            if (font == nullptr || gFonts.*role != font) continue;
            const float target = std::max(0.01f, mScale * mPixelDensity * ratio);
            const FontSet* best = nullptr;
            for (const FontSet& set : gFontSets) {
                if (best == nullptr || std::abs(std::log(set.rasterScale / target)) < std::abs(std::log(best->rasterScale / target))) best = &set;
            }
            if (best != nullptr) return best->fonts.*role;
        }
        return font;
    }
    static float FontUnits(const ImFont* font) { return font->FontSize * font->Scale; }
    // the design width of `t` (its widest line)
    static float TextWidth(ImFont* font, const std::string& t) {
        return font->CalcTextSizeA(FontUnits(font), FLT_MAX, 0, t.c_str()).x;
    }
    // test aid: PORT_LAUNCHER_FIT_LOG=1 names the texts drawn at less than 80% of their size to fit
    static void LogFit(const std::string& t, float ratio) {
        static const bool on = getenv("PORT_LAUNCHER_FIT_LOG") != nullptr;
        static std::set<std::string> seen;
        if (on && ratio < 0.8f && seen.insert(t).second) {
            fprintf(stderr, "[launcher fit] %s %d%% %s\n", Port::LauncherLanguage(), (int)(ratio * 100), t.c_str());
        }
    }
    // one line (or lines broken by hand) at most `w` wide: drawn smaller when it is wider
    void Fit(float x, float y, float w, const std::string& t, ImFont* font, uint32_t color = Theme::text) {
        const float ratio = std::min(1.0f, w / std::max(1.0f, TextWidth(font, t)));
        LogFit(t, ratio);
        ImFont* f = FontAt(font, ratio);
        const float units = FontUnits(font);
        ImGui::GetWindowDrawList()->AddText(f, units * ratio * mScale, P(x, y + units * (1 - ratio) / 2), Hex(color), t.c_str());
    }
    // `t` with line breaks where it reaches `w` design units: at spaces, and between Japanese characters (not before
    // closing punctuation or small kana, nor after an opening bracket)
    static std::string Wrap(ImFont* font, float w, const std::string& t) {
        static const std::set<unsigned> noStart = {
            0x3001, 0x3002, 0xFF0C, 0xFF0E, 0x30FB, 0xFF1A, 0xFF1B, 0xFF1F, 0xFF01, 0xFF09, 0x300D, 0x300F, 0x30FC, 0x2026,
            0x3041, 0x3043, 0x3045, 0x3047, 0x3049, 0x3063, 0x3083, 0x3085, 0x3087,
            0x30A1, 0x30A3, 0x30A5, 0x30A7, 0x30A9, 0x30C3, 0x30E3, 0x30E5, 0x30E7,
        };
        static const std::set<unsigned> noEnd = { 0xFF08, 0x300C, 0x300E };
        auto japanese = [](unsigned c) { return (c >= 0x3000 && c < 0xAC00) || (c >= 0xFF00 && c < 0xFFF0); };
        std::string out;
        size_t lineStart = 0, breakAt = 0; // offsets in out: the line's start, its last place to break (0: none)
        unsigned before = 0;
        for (const char* p = t.c_str(); *p != '\0';) {
            unsigned c = 0;
            const int n = std::max(1, ImTextCharFromUtf8(&c, p, nullptr));
            if (c == '\n') {
                out += '\n';
                lineStart = out.size();
                breakAt = 0;
            } else {
                if (out.size() > lineStart && (japanese(c) || japanese(before)) && !noStart.count(c) && !noEnd.count(before) && c != ' ') {
                    breakAt = out.size();
                }
                out.append(p, n);
                if (c == ' ') {
                    breakAt = out.size();
                } else if (breakAt > lineStart && TextWidth(font, out.substr(lineStart)) > w) {
                    size_t end = breakAt; // the spaces at the break go
                    while (end > lineStart && out[end - 1] == ' ') end--;
                    out.replace(end, breakAt - end, "\n");
                    lineStart = end + 1;
                    breakAt = 0;
                }
            }
            before = c;
            p += n;
        }
        return out;
    }
    // a hint wrapped into a box of w x h: drawn smaller when it has too many lines; returns its height
    float Hint(float x, float y, float w, float h, const std::string& t, uint32_t color = Theme::dim, ImFont* font = nullptr) {
        if (font == nullptr) font = gFonts.small;
        const float units = FontUnits(font);
        for (float ratio = 1.0f;; ratio -= 0.05f) {
            const std::string lines = Wrap(font, w / ratio, t);
            const float height = units * ratio * (float)(1 + std::count(lines.begin(), lines.end(), '\n'));
            if (height > h && ratio > 0.6f) continue;
            LogFit(t, ratio);
            ImGui::GetWindowDrawList()->AddText(FontAt(font, ratio), units * ratio * mScale, P(x, y), Hex(color), lines.c_str());
            return height;
        }
    }
    // a panel's title and, after it, what the panel is for; `right`: where the buttons at its right start
    void PanelTitle(float x, float y, float right, const char* title, const std::string& hint) {
        Text(x + 14, y + 14, title, gFonts.body, Theme::text);
        const float hx = x + 14 + TextWidth(gFonts.body, title) + 24;
        Fit(hx, y + 15, right - 10 - hx, hint, gFonts.small, Theme::dim);
    }
    // the last item's tooltip, wrapped
    void Tip(const std::string& t) {
        ImGui::SetTooltip("%s", Wrap(gFonts.body, 640, t).c_str());
    }

    // a button at design coordinates; true when clicked. A label wider than the button is drawn smaller. The item is
    // known by its place as well as its label: two labels can be the same word in some language.
    bool Button(const char* label, float x, float y, float w, float h, ImFont* font = nullptr) {
        ImGui::SetCursorScreenPos(P(x, y));
        ImFont* base = font != nullptr ? font : gFonts.body;
        const std::string shown(label, ImGui::FindRenderedTextEnd(label));
        const float ratio = base != nullptr ? std::min(1.0f, (w - 6) / std::max(1.0f, TextWidth(base, shown))) : 1.0f;
        LogFit(shown, ratio);
        if (base != nullptr) ImGui::PushFont(FontAt(base, ratio));
        ImGui::SetWindowFontScale(mScale * ratio);
        ImGui::PushID((int)x);
        ImGui::PushID((int)y);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(1, 1)); // (it clips the label)
        bool clicked = ImGui::Button(label, ImVec2(w * mScale, h * mScale));
        ImGui::PopStyleVar();
        ImGui::PopID();
        ImGui::PopID();
        ImGui::SetWindowFontScale(1.0f);
        if (base != nullptr) ImGui::PopFont();
        return NavItem() || clicked;
    }

    // `w`: the room for the box and its label (0: as wide as they are)
    bool Check(const char* label, bool* v, float x, float y, float w = 0) {
        ImGui::SetCursorScreenPos(P(x, y));
        float ratio = 1.0f;
        if (w > 0 && gFonts.body != nullptr) {
            const std::string shown(label, ImGui::FindRenderedTextEnd(label));
            ratio = std::min(1.0f, (w - 24) / std::max(1.0f, TextWidth(gFonts.body, shown)));
            LogFit(shown, ratio);
        }
        if (gFonts.body != nullptr) ImGui::PushFont(FontAt(gFonts.body, ratio));
        ImGui::SetWindowFontScale(mScale * ratio);
        // (the box keeps its size: the padding makes up for the smaller label)
        const float pad = 2 + (gFonts.body != nullptr ? FontUnits(gFonts.body) * (1 - ratio) / 2 : 0);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(pad * mScale, pad * mScale));
        ImGui::PushID((int)x);
        ImGui::PushID((int)y);
        bool changed = ImGui::Checkbox(label, v);
        ImGui::PopID();
        ImGui::PopID();
        if (NavItem()) {
            *v = !*v;
            changed = true;
        }
        ImGui::PopStyleVar();
        ImGui::SetWindowFontScale(1.0f);
        if (gFonts.body != nullptr) ImGui::PopFont();
        mChanged |= changed;
        return changed;
    }

    void Image(const char* name, float x, float y, float w, float h, float alpha = 1.0f) {
        ImTextureID tex = Picture(mGui, name);
        if (tex == nullptr) {
            return;
        }
        // keep the picture's aspect ratio inside the box
        ImVec2 size = mGui->GetTextureSize(std::string("launcher_") + name);
        float sc = std::min(w / std::max(1.0f, size.x), h / std::max(1.0f, size.y));
        float iw = size.x * sc, ih = size.y * sc;
        ImGui::GetWindowDrawList()->AddImage(tex, P(x + (w - iw) / 2, y + (h - ih) / 2), P(x + (w + iw) / 2, y + (h + ih) / 2),
                                             ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, (int)(alpha * 255)));
    }

    // a Game Boy Game Pak drawn in code: the shell in the game's color, and on the label the Pokémon that
    // gb_cart_art.cpp rebuilt from the ROM (no picture files: nothing of the games is bundled)
    void Cartridge(const std::string& kind, const Port::GbCartArt* art, float x, float y, float w, float h, float alpha) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const uint32_t shell = kind == "red" ? 0xC4323A : kind == "blue" ? 0x3456C0 : kind == "green" ? 0x3A9446
                               : kind == "yellow" ? 0xEDC232 : kind == "gold" ? 0xC9A13B : kind == "silver" ? 0xA7ADB6
                               : kind == "crystal" ? 0x74B9D8 : 0x7B8089;
        auto shade = [](uint32_t c, float f) {
            auto ch = [&](int s) { return (uint32_t)std::min(255.0f, ((c >> s) & 0xFF) * f) << s; };
            return ch(16) | ch(8) | ch(0);
        };
        const uint32_t dark = shade(shell, 0.72f), light = shade(shell, 1.18f);
        // shell, with the Game Pak's cut top-right corner
        const float cut = 12, r = 6;
        dl->PathLineTo(P(x + r, y));
        dl->PathLineTo(P(x + w - cut, y));
        dl->PathLineTo(P(x + w, y + cut));
        dl->PathArcTo(P(x + w - r, y + h - r), r * mScale, 0.0f, IM_PI * 0.5f);
        dl->PathArcTo(P(x + r, y + h - r), r * mScale, IM_PI * 0.5f, IM_PI);
        dl->PathArcTo(P(x + r, y + r), r * mScale, IM_PI, IM_PI * 1.5f);
        dl->PathFillConvex(Hex(shell, alpha));
        dl->PathLineTo(P(x + r, y));
        dl->PathLineTo(P(x + w - cut, y));
        dl->PathLineTo(P(x + w, y + cut));
        dl->PathArcTo(P(x + w - r, y + h - r), r * mScale, 0.0f, IM_PI * 0.5f);
        dl->PathArcTo(P(x + r, y + h - r), r * mScale, IM_PI * 0.5f, IM_PI);
        dl->PathArcTo(P(x + r, y + r), r * mScale, IM_PI, IM_PI * 1.5f);
        dl->PathStroke(Hex(dark, alpha), ImDrawFlags_Closed, 1.5f * mScale);
        // grip: the recessed bar along the top and ridges down both sides
        dl->AddRectFilled(P(x + 16, y + 7), P(x + w - 22, y + 19), Hex(dark, alpha), 6 * mScale);
        dl->AddRectFilled(P(x + 17, y + 8), P(x + w - 23, y + 12), Hex(light, alpha * 0.35f), 4 * mScale);
        for (int i = 0; i < 5; i++) {
            const float ry = y + 9 + i * 4.0f;
            dl->AddLine(P(x + 4, ry), P(x + 11, ry), Hex(dark, alpha), 1.5f * mScale);
            dl->AddLine(P(x + w - 9, ry + 6), P(x + w - 3, ry + 6), Hex(dark, alpha), 1.5f * mScale);
        }
        // label recess, then the label: SGB color 0 (white) behind the Pokémon, as on the title screen
        const float lx = x + 10, ly = y + 25, lw = w - 20, lh = h - 46;
        dl->AddRectFilled(P(lx - 2, ly - 2), P(lx + lw + 2, ly + lh + 2), Hex(dark, alpha), 4 * mScale);
        const bool hasArt = art != nullptr && art->width > 0;
        dl->AddRectFilled(P(lx, ly), P(lx + lw, ly + lh), Hex(hasArt ? art->rgb[0] : shade(shell, 0.88f), alpha),
                          3 * mScale);
        if (hasArt) {
            // as large as fits; every edge snapped to the device pixel grid so the pixels stay sharp (whole device
            // pixels per GB pixel when the window is large enough, else a nearest-neighbor look)
            const float dens = mScale * mPixelDensity;
            float n = std::min((lw - 6) / art->width, (lh - 6) / art->height) * dens; // device pixels per GB pixel
            if (n >= 2) n = std::floor(n);
            const float px = n / mPixelDensity; // one GB pixel in ImGui screen units
            const ImVec2 o = P(lx + (lw - art->width * n / dens) / 2, ly + (lh - art->height * n / dens) / 2);
            auto snap = [&](float v) { return std::round(v * mPixelDensity) / mPixelDensity; };
            // Crystal's Suicune moves: its front pic animation from the ROM (anim.asm), on a loop with the still
            // picture held for two seconds between plays, at the Game Boy's 60 frames a second
            constexpr uint64_t kHold = 120;
            const uint64_t tick = (uint64_t)(ImGui::GetTime() * 60.0);
            const uint64_t cycle = kHold + (uint64_t)art->timelineTicks;
            const std::vector<uint8_t>& shade =
                art->timelineTicks > 0 && tick % cycle >= kHold ? art->FrameAt(tick % cycle - kHold) : art->shade;
            for (int yy = 0; yy < art->height; yy++) {
                const uint8_t* row = &shade[(size_t)yy * art->width];
                for (int xx = 0; xx < art->width;) {
                    const uint8_t c = row[xx];
                    int run = 1;
                    while (xx + run < art->width && row[xx + run] == c) run++;
                    if (c != 0) {
                        dl->AddRectFilled(ImVec2(snap(o.x + xx * px), snap(o.y + yy * px)),
                                          ImVec2(snap(o.x + (xx + run) * px), snap(o.y + (yy + 1) * px)),
                                          Hex(art->rgb[c], alpha));
                    }
                    xx += run;
                }
            }
        }
        // the arrow pressed into the bottom of the shell
        const float ax = x + w / 2, ay = y + h - 17;
        dl->AddTriangleFilled(P(ax - 8, ay), P(ax + 8, ay), P(ax, ay + 8), Hex(dark, alpha));
    }

    void PlayerCard(int i, float x, float y, float w, float h) {
        State& s = *mState;
        GbSlot& g = s.gb[i];
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImGui::PushID(i);
        uint32_t accent = Theme::players[i];
        dl->AddRectFilled(P(x, y), P(x + w, y + h), Hex(Theme::card), 8 * mScale);
        dl->AddRect(P(x, y), P(x + w, y + h), Hex(Theme::cardBorder), 8 * mScale);
        dl->AddRectFilled(P(x, y), P(x + w, y + 3), Hex(accent), 8 * mScale, ImDrawFlags_RoundCornersTop);

        Text(x + 12, y + 14, TrF("PLAYER {0}", i + 1), gFonts.body, accent);
        bool enabled = g.enabled;
        if (Check(TrC("slot", "On"), &enabled, x + w - 62, y + 11, 58)) {
            if (enabled && g.rom.empty()) {
                Pick(&g.rom, false, kGbRomFilter, 2);
            } else {
                g.enabled = enabled;
            }
        }

        CartInfo info = InspectCart(g.rom, GbSave(g));
        Cartridge(g.rom.empty() ? "" : info.kind, g.rom.empty() ? nullptr : &CartArt(g.rom), x + (w - 128) / 2, y + 40,
                  128, 134, g.enabled || g.rom.empty() ? 1.0f : 0.45f);

        if (g.rom.empty()) {
            if (Button(Tr("Load ROM"), x + w / 2 - 45, y + 182, 90, 26)) {
                Pick(&g.rom, false, kGbRomFilter, 2);
            }
        } else {
            if (Button(Tr("Change ROM"), x + w / 2 - 70, y + 182, 100, 26)) {
                Pick(&g.rom, false, kGbRomFilter, 2);
            }
            if (Button("x", x + w / 2 + 36, y + 182, 34, 26)) {
                g = GbSlot();
                mChanged = true;
            }
        }

        if (!g.rom.empty()) {
            ImDrawList* d = ImGui::GetWindowDrawList();
            d->AddCircleFilled(P(x + 17, y + 225), 4 * mScale, Hex(g.enabled ? Theme::green : Theme::dim));
            Fit(x + 26, y + 214, w - 38, info.label, gFonts.game);
        } else {
            Fit(x + 12, y + 214, w - 24, Tr("No cartridge"), gFonts.game, Theme::dim);
        }
        Fit(x + 12, y + 246, 56, Tr("Trainer"), gFonts.body, Theme::dim);
        Text(x + 72, y + 246, info.trainer.empty() ? "-" : info.trainer, gFonts.body);
        Text(x + 12, y + 266, Tr("ID"), gFonts.body, Theme::dim);
        Text(x + 72, y + 266, info.trainerId.empty() ? "-" : info.trainerId, gFonts.body);

        Fit(x + 12, y + 300, 38, TrC("file", "Save"), gFonts.body, Theme::dim);
        std::string save = GbSave(g);
        std::string saveName = FileName(save);
        saveName = Clip(saveName, 18);
        Text(x + 52, y + 300, saveName, gFonts.small);
        if (Button(Tr("Change"), x + w - 76, y + 294, 66, 26)) {
            if (g.save.empty()) g.save = save;
            Pick(&g.save, false, kGbSaveFilter, 2, save);
        }

        // Debug: edit the Game Boy save (western carts); the footer gets shorter
        const bool editable = s.debug && !save.empty() && EditableGbCart(g.rom, info.kind);
        Fit(x + 12, y + h - 26, editable ? w - 106 : w - 24, editable ? TrF("Controller {0}", i + 1) : TrF("Transfer Pak · controller {0}", i + 1),
             gFonts.small, Theme::dim);
        if (editable && Button(Tr("Edit save"), x + w - 90, y + h - 33, 80, 26)) {
            OpenGbSaveEditor(s, i);
        }
        ImGui::PopID();
    }

    // a button in the given color
    bool ColorButton(const char* label, float x, float y, float w, float h, uint32_t color, uint32_t hover) {
        ImGui::PushStyleColor(ImGuiCol_Button, HexV(color));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, HexV(hover));
        bool clicked = Button(label, x, y, w, h);
        ImGui::PopStyleColor(2);
        return clicked;
    }

    // Controls: the bindings of one player's N64 inputs (keyboard gray, controller blue); click a binding to change
    // it, right-click to remove it, + adds one. Shown in place of the player cards.
    void ControlsPanel(float x, float y, float w, float h) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(P(x, y), P(x + w, y + h), Hex(Theme::card), 8 * mScale);
        dl->AddRect(P(x, y), P(x + w, y + h), Hex(Theme::cardBorder), 8 * mScale);
        if (mCapture >= 0) {
            UpdateCapture();
        }
        if (mSetup != nullptr) {
            UpdateSetup();
        }
        const auto pads = Port::ConnectedPads();
        const Port::PadInfo* mine = nullptr;
        for (const auto& pd : pads) {
            if (pd.port == mPort) mine = &pd;
        }
        ImGui::BeginDisabled(mCapture >= 0 || mSetup != nullptr);

        Fit(x + 14, y + 14, 90, Tr("CONTROLS"), gFonts.body, Theme::players[mPort]);
        for (int i = 0; i < 4; i++) {
            ImGui::PushID(i);
            bool on = i == mPort;
            if (ColorButton(TrF("Player {0}", i + 1).c_str(), x + 110 + i * 84, y + 9, 78, 26,
                            on ? Theme::cardBorder : Theme::card, Theme::buttonHover)) {
                mPort = i;
            }
            if (on) {
                dl->AddRectFilled(P(x + 110 + i * 84, y + 35), P(x + 188 + i * 84, y + 37), Hex(Theme::players[i]));
            }
            // a dot on the tab when the player has a controller; bright while it is pressed
            if (Port::PadPortBits() & (1 << i)) {
                dl->AddCircleFilled(P(x + 181 + i * 84, y + 15), 3 * mScale,
                                    Hex(Port::PadActive(i) ? 0x7CFC9A : Theme::green, Port::PadActive(i) ? 1.0f : 0.6f));
            }
            ImGui::PopID();
        }
        // the player's controller (pad_assign.h: each connected controller gets a player, in the order they were
        // connected); Change gives the player the next one. A player with a controller is plugged in for the game
        // (Port_ControllerBits); without one, players 2-4 can still be plugged in by hand.
        {
            const float hx = x + 458, hw = (x + w - 252) - hx;
            if (mine != nullptr) {
                dl->AddCircleFilled(P(hx + 5, y + 22), 4 * mScale, Hex(Port::PadActive(mPort) ? 0x7CFC9A : Theme::green));
                std::string name = mine->name;
                name = Clip(name, 20);
                const float tw = hw - 14 - 64; // (left of Change)
                Fit(hx + 14, y + 8, tw, name, gFonts.small, Theme::text);
                Fit(hx + 14, y + 23, tw, Port::PadActive(mPort) ? Tr("input coming in") : Tr("press a button to test"),
                     gFonts.small, Theme::dim);
            } else if (mPort == 0) {
                Fit(hx, y + 8, hw - 132, Tr("Keyboard"), gFonts.small, Theme::text);
                Fit(hx, y + 23, pads.empty() ? hw : hw - 132, Tr("no controller connected"), gFonts.small, Theme::dim);
            } else {
                std::string key = "gPort.Controller" + std::to_string(mPort + 1) + ".PluggedIn";
                bool plugged = CVarGetInteger(key.c_str(), 0) != 0;
                if (Check(Tr("Plugged in"), &plugged, hx, y + 11, hw - 132)) {
                    CVarSetInteger(key.c_str(), plugged ? 1 : 0);
                    CVarSave();
                }
                if (ImGui::IsItemHovered()) {
                    Tip(TrF("No controller: the game sees controller {0} anyway (for 2-4 player battles)", mPort + 1));
                }
            }
            // the next connected controller in connection order (another player's gives up its place)
            if (!pads.empty() && !(pads.size() == 1 && mine != nullptr)) {
                std::vector<Port::PadInfo> byId = pads;
                std::sort(byId.begin(), byId.end(), [](const auto& a, const auto& b) { return a.id < b.id; });
                size_t next = 0;
                if (mine != nullptr) {
                    for (size_t k = 0; k < byId.size(); k++) {
                        if (byId[k].id == mine->id) next = (k + 1) % byId.size();
                    }
                }
                const float bw = mine != nullptr ? 58 : 126;
                if (Button(mine != nullptr ? Tr("Change") : Tr("Use a controller"), hx + hw - bw, y + 9, bw, 26, gFonts.small)) {
                    Port::SetPadPort(byId[next].id, mPort);
                }
                if (ImGui::IsItemHovered()) {
                    Tip(TrF("Give player {0} {1} (the player who had it gets this one's place)", mPort + 1, byId[next].name));
                }
            }
        }
        if (Button(Tr("Reset to defaults"), x + w - 246, y + 9, 130, 26)) {
            ResetBindings(mPort);
        }
        if (ImGui::IsItemHovered()) {
            Tip(mPort == 0 ? Tr("Keyboard and controller defaults")
                           : Tr("Controller defaults (the keyboard plays player 1)"));
        }
        if (Button(Tr("Done"), x + w - 108, y + 9, 94, 26)) {
            mControls = false;
        }
        dl->AddRectFilled(P(x, y + 44), P(x + w, y + 45), Hex(Theme::cardBorder));

        constexpr int kRows = 10;
        for (int i = 0; i < kInputCount; i++) {
            float cx = x + 14 + (i / kRows) * 466, cy = y + 56 + (i % kRows) * 29;
            InputRow(i, cx, cy);
        }
        // a connected controller SDL does not know (no mapping): offer to set it up, else the usual hint
        const auto unknown = Port::UnknownJoysticks();
        if (!unknown.empty()) {
            dl->AddCircleFilled(P(x + 19, y + h - 15), 4 * mScale, Hex(0xE0A030));
            Fit(x + 30, y + h - 22, w - 170, TrF("\"{0}\" is connected but not recognized: its buttons are unknown.", unknown[0].name),
                 gFonts.small, Theme::text);
            if (Button(Tr("Set it up"), x + w - 124, y + h - 28, 110, 24, gFonts.small)) {
                StartSetup(unknown[0]);
            }
        } else if (!mSetupResult.empty()) {
            Fit(x + 14, y + h - 22, w - 28, mSetupResult, gFonts.small, Theme::green);
        } else {
            Fit(x + 14, y + h - 22, w - 28,
                 Tr("Click a binding to change it, right-click to remove it, + to add one. Gray: keyboard, blue: controller."),
                 gFonts.small, Theme::dim);
        }
        ImGui::EndDisabled();
        if (mSetup != nullptr) {
            SetupOverlay(x, y, w, h);
        }

        if (mCapture >= 0) {
            dl->AddRectFilled(P(x, y + 45), P(x + w, y + h), Hex(Theme::window, 0.75f), 8 * mScale,
                              ImDrawFlags_RoundCornersBottom);
            float bw = 380, bh = 84, bx = x + (w - bw) / 2, by = y + (h - bh) / 2;
            dl->AddRectFilled(P(bx, by), P(bx + bw, by + bh), Hex(Theme::card), 8 * mScale);
            dl->AddRect(P(bx, by), P(bx + bw, by + bh), Hex(Theme::players[mPort]), 8 * mScale);
            Fit(bx + 20, by + 18, bw - 40, TrF("Press a key or controller input for {0}", Tr(kInputs[mCapture].name)),
                 gFonts.body);
            Text(bx + 20, by + 48, Tr("Esc cancels"), gFonts.small, Theme::dim);
        }
    }

    void InputRow(int i, float x, float y) {
        const Input& in = kInputs[i];
        ImGui::PushID(i);
        Fit(x, y + 5, 92, Tr(in.name), gFonts.body, Theme::dim);
        auto list = Bindings(mPort, in);
        constexpr size_t kShown = 3;
        float bx = x + 96;
        for (size_t n = 0; n < list.size() && n < kShown; n++) {
            const Binding& b = list[n];
            std::string label = Clip(b.name, 12);
            label += "##" + b.id;
            if (ColorButton(label.c_str(), bx, y, 92, 24, b.pad ? 0x23406B : Theme::button,
                            b.pad ? 0x2D528A : Theme::buttonHover)) {
                StartCapture(i, b.id);
            }
            if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
                RemoveBinding(mPort, in, b.id);
            }
            if (ImGui::IsItemHovered()) {
                Tip(TrF(b.pad ? PORT_TR_NOOP("{0} (controller)") : PORT_TR_NOOP("{0} (keyboard)"), b.name));
            }
            bx += 98;
        }
        if (list.size() > kShown) {
            Text(bx, y + 6, "+" + std::to_string(list.size() - kShown), gFonts.small, Theme::dim);
        }
        if (Button("+", x + 96 + kShown * 98 + 22, y, 26, 24)) {
            StartCapture(i, "");
        }
        ImGui::PopID();
    }

    // ---- setting up a controller SDL does not know: press each button in turn, giving an SDL mapping ----
    // (saved to gamecontrollerdb.txt, Port::AddPadMapping). Buttons, hats and axes are read from the raw joystick;
    // each step waits until everything is released again.
    struct SetupStep {
        const char* key;   // SDL's mapping name
        const char* prompt;
        bool stick;        // an axis pushed right/down (else a button, maybe an axis or hat standing in for one)
    };
    static constexpr SetupStep kSetupSteps[] = {
        { "a", PORT_TR_NOOP("Press the bottom face button (N64 A)"), false },
        { "b", PORT_TR_NOOP("Press the right face button (N64 B)"), false },
        { "x", PORT_TR_NOOP("Press the left face button"), false },
        { "y", PORT_TR_NOOP("Press the top face button"), false },
        { "start", PORT_TR_NOOP("Press Start"), false },
        { "back", PORT_TR_NOOP("Press Select / Back / Share"), false },
        { "leftshoulder", PORT_TR_NOOP("Press the left shoulder button (L)"), false },
        { "rightshoulder", PORT_TR_NOOP("Press the right shoulder button (R)"), false },
        { "lefttrigger", PORT_TR_NOOP("Press the left trigger (Z)"), false },
        { "righttrigger", PORT_TR_NOOP("Press the right trigger"), false },
        { "dpup", PORT_TR_NOOP("Press D-pad up"), false },
        { "dpdown", PORT_TR_NOOP("Press D-pad down"), false },
        { "dpleft", PORT_TR_NOOP("Press D-pad left"), false },
        { "dpright", PORT_TR_NOOP("Press D-pad right"), false },
        { "leftx", PORT_TR_NOOP("Push the left stick to the right"), true },
        { "lefty", PORT_TR_NOOP("Push the left stick down"), true },
        { "rightx", PORT_TR_NOOP("Push the right stick to the right (C-buttons)"), true },
        { "righty", PORT_TR_NOOP("Push the right stick down"), true },
    };
    SDL_Joystick* mSetup = nullptr;
    Port::UnknownJoystick mSetupPad;
    int mSetupStep = 0;
    bool mSetupArmed = false;
    std::vector<int16_t> mSetupRest; // each axis at rest
    std::string mSetupMap, mSetupResult;

    void StartSetup(const Port::UnknownJoystick& pad) {
        mSetup = SDL_OpenJoystick(pad.id);
        if (mSetup == nullptr) return;
        mSetupPad = pad;
        mSetupStep = 0;
        mSetupArmed = false;
        mSetupMap.clear();
        mSetupResult.clear();
        mSetupRest.assign(SDL_GetNumJoystickAxes(mSetup), 0);
        for (int a = 0; a < (int)mSetupRest.size(); a++) mSetupRest[a] = SDL_GetJoystickAxis(mSetup, a);
    }
    void EndSetup() {
        if (mSetup != nullptr) SDL_CloseJoystick(mSetup);
        mSetup = nullptr;
    }
    // what is held on the joystick, in SDL's mapping words ("b3", "h0.1", "a2", "-a1"...), or "" when nothing is
    std::string SetupInput(bool stick) {
        for (int b = 0; b < SDL_GetNumJoystickButtons(mSetup); b++) {
            if (SDL_GetJoystickButton(mSetup, b)) return "b" + std::to_string(b);
        }
        for (int hh = 0; hh < SDL_GetNumJoystickHats(mSetup); hh++) {
            const Uint8 v = SDL_GetJoystickHat(mSetup, hh);
            if (v == SDL_HAT_UP || v == SDL_HAT_DOWN || v == SDL_HAT_LEFT || v == SDL_HAT_RIGHT) {
                return "h" + std::to_string(hh) + "." + std::to_string(v);
            }
        }
        for (int a = 0; a < (int)mSetupRest.size(); a++) {
            const int rest = mSetupRest[a], v = SDL_GetJoystickAxis(mSetup, a), d = v - rest;
            if (std::abs(d) < 20000) continue;
            const std::string n = std::to_string(a);
            if (stick) return d > 0 ? "a" + n : "a" + n + "~"; // ~: the axis runs the other way
            if (rest < -16000) return "a" + n;                 // a trigger resting at one end
            return (d > 0 ? "+a" : "-a") + n;                  // half an axis as a button
        }
        return "";
    }
    void SetupNext(const std::string& input) {
        if (!input.empty()) mSetupMap += std::string(kSetupSteps[mSetupStep].key) + ":" + input + ",";
        mSetupArmed = false;
        if (++mSetupStep < (int)std::size(kSetupSteps)) return;
        std::string name = mSetupPad.name;
        std::replace(name.begin(), name.end(), ',', ' ');
        const std::string mapping = mSetupPad.guid + "," + name + "," + mSetupMap + "platform:" + SDL_GetPlatform() + ",";
        std::string error;
        mSetupResult = Port::AddPadMapping(mapping, error) ? TrF("{0} is set up: it now plays like any other controller.", name)
                                                           : error;
        EndSetup();
    }
    void UpdateSetup() {
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            EndSetup();
            return;
        }
        if (!SDL_JoystickConnected(mSetup)) {
            mSetupResult = Tr("The controller was disconnected.");
            EndSetup();
            return;
        }
        const std::string input = SetupInput(kSetupSteps[mSetupStep].stick);
        if (!mSetupArmed) {
            mSetupArmed = input.empty(); // (the last step's input released)
            return;
        }
        if (!input.empty()) SetupNext(input);
    }
    void SetupOverlay(float x, float y, float w, float h) {
        if (mSetup == nullptr) return;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(P(x, y + 45), P(x + w, y + h), Hex(Theme::window, 0.8f), 8 * mScale, ImDrawFlags_RoundCornersBottom);
        const float bw = 460, bh = 150, bx = x + (w - bw) / 2, by = y + (h - bh) / 2;
        dl->AddRectFilled(P(bx, by), P(bx + bw, by + bh), Hex(Theme::card), 8 * mScale);
        dl->AddRect(P(bx, by), P(bx + bw, by + bh), Hex(Theme::players[mPort]), 8 * mScale);
        Fit(bx + 20, by + 14, bw - 40, TrF("Set up {0}", mSetupPad.name), gFonts.small, Theme::dim);
        Fit(bx + 20, by + 40, bw - 40, Tr(kSetupSteps[mSetupStep].prompt), gFonts.game);
        const std::string step = TrF("Step {0} of {1}", mSetupStep + 1, std::size(kSetupSteps));
        Text(bx + 20, by + 76, mSetupArmed ? step : std::string(Tr("Release all buttons...")), gFonts.small, Theme::dim);
        dl->AddRectFilled(P(bx + 20, by + 96), P(bx + bw - 20, by + 99), Hex(Theme::button));
        dl->AddRectFilled(P(bx + 20, by + 96), P(bx + 20 + (bw - 40) * mSetupStep / (float)std::size(kSetupSteps), by + 99),
                          Hex(Theme::players[mPort]));
        if (Button(Tr("Skip"), bx + bw - 214, by + bh - 40, 90, 28)) SetupNext("");
        if (Button(Tr("Cancel"), bx + bw - 114, by + bh - 40, 94, 28)) EndSetup();
    }

    void StartCapture(int input, const std::string& replaceId) {
        mCapture = input;
        mCaptureId = replaceId;
        mArmed = false; // the click (or key) that started it must be released first
    }

    void UpdateCapture() {
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            mCapture = -1;
            return;
        }
        if (!mArmed) {
            mArmed = !CaptureBinding(mPort, kInputs[mCapture], mCaptureId, mWindow, false) &&
                     !ImGui::IsAnyMouseDown();
            return;
        }
        if (CaptureBinding(mPort, kInputs[mCapture], mCaptureId, mWindow, true)) {
            mCapture = -1;
        }
    }

    // ---- graphics settings ----
    // (the port's internal resolution, Port::ResolutionSetting in Engine.h (gPort.Resolution.*); libultraship's
    // gMSAAValue and gVsyncEnabled; the config's Window.Fullscreen.Enabled, applied on Play; gPort.Interpolate and
    // gPort.FrameSkip, read by os_devices.cpp). Layout after the usual PC-game and emulator settings pages: one
    // Internal resolution list (Dolphin, DuckStation), Scaling next to it, two presets that light up when they match.
    struct ResEntry {
        int mode, value;
    };
    static constexpr ResEntry kResEntries[] = {
        { Port::kResWindow, 0 }, { Port::kResN64, 1 },     { Port::kResN64, 2 },     { Port::kResN64, 3 },
        { Port::kResN64, 4 },    { Port::kResN64, 5 },     { Port::kResN64, 6 },     { Port::kResHeight, 480 },
        { Port::kResHeight, 720 }, { Port::kResHeight, 1080 }, { Port::kResHeight, 1440 }, { Port::kResHeight, 2160 },
    };
    static constexpr int kMsaa[] = { 1, 2, 4, 8 };

    static int ResIndex(const Port::ResolutionSetting& r) {
        for (int i = 0; i < (int)std::size(kResEntries); i++) {
            const ResEntry& e = kResEntries[i];
            if (e.mode == r.mode && (e.mode == Port::kResWindow || e.value == (e.mode == Port::kResN64 ? r.multiple : r.height))) {
                return i;
            }
        }
        return -1;
    }
    static void SetResolution(const ResEntry& e) {
        Port::ResolutionSetting r = Port::GetResolutionSetting();
        // the N64's own sizes look their best with Integer scaling: picking one from another kind switches Scaling to
        // it (it can be changed back); leaving them goes back to Smooth
        if (e.mode == Port::kResN64 && r.mode != Port::kResN64) r.upscale = Port::kUpscaleExact;
        else if (e.mode != Port::kResN64 && r.mode == Port::kResN64 && r.upscale == Port::kUpscaleExact) {
            r.upscale = Port::kUpscaleSmooth;
        }
        r.mode = e.mode;
        if (e.mode == Port::kResN64) r.multiple = e.value;
        if (e.mode == Port::kResHeight) r.height = e.value;
        Port::SetResolutionSetting(r);
    }
    static void SetUpscale(int upscale) {
        Port::ResolutionSetting r = Port::GetResolutionSetting();
        r.upscale = upscale;
        Port::SetResolutionSetting(r);
    }
    static void SetMsaa(int level) {
        CVarSetInteger("gMSAAValue", level);
        Port::GetWindow()->SetMsaaLevel(level);
    }
    static std::shared_ptr<Ship::Config> WindowConfig() {
        return Port::GetWindow()->GetContext()->GetChildren().GetFirst<Ship::Config>();
    }

    // The Internal resolution list: a combo the width of four buttons, entries named with their pixel size for the
    // current shape. Left/Right on the closed list step to the previous/next entry (keyboard and gamepad, like the
    // button rows); A/Enter opens it on the current entry, B/Escape closes it unchanged.
    void ResolutionCombo(float x, float y, float w) {
        const Port::ResolutionSetting r = Port::GetResolutionSetting();
        const int cur = ResIndex(r);
        ImGui::SetCursorScreenPos(P(x, y));
        ImGui::SetWindowFontScale(mScale);
        const float fh = ImGui::GetFontSize();
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8 * mScale, std::max(0.0f, (26 * mScale - fh) / 2)));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, ImGui::GetStyle().FrameRounding);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, HexV(Theme::button));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, HexV(Theme::buttonHover));
        ImGui::PushStyleColor(ImGuiCol_Button, HexV(Theme::button));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, HexV(Theme::buttonHover));
        ImGui::PushStyleColor(ImGuiCol_PopupBg, HexV(Theme::card));
        ImGui::PushStyleColor(ImGuiCol_Header, HexV(0x23406B));
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, HexV(Theme::buttonHover));
        ImGui::SetNextItemWidth(w * mScale);
        const std::string preview = cur >= 0 ? Port::ResolutionLabel(kResEntries[cur].mode, kResEntries[cur].value, true) : Tr("Custom");
        static int sOpenForTest = getenv("PORT_LAUNCHER_OPEN_RESOLUTION") != nullptr ? 2 : 0; // test hook: the list open
        if (sOpenForTest > 0 && --sOpenForTest == 0) {
            ImGui::OpenPopupEx(ImHashStr("##ComboPopup", 0, ImGui::GetID("##internalres")));
        }
        const bool open = ImGui::BeginCombo("##internalres", preview.c_str(), ImGuiComboFlags_HeightLargest);
        const bool focused = ImGui::IsItemFocused();
        int pick = -1;
        if (open) {
            // (the launcher brings its own window to the front every frame, Draw: the list goes above it)
            ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
            ImGui::SetWindowFontScale(mScale);
            for (int i = 0; i < (int)std::size(kResEntries); i++) {
                const ResEntry& e = kResEntries[i];
                if (i == 1 || i == 7) ImGui::Separator();
                const std::string label = Port::ResolutionLabel(e.mode, e.value, true);
                const size_t sp = e.mode == Port::kResWindow ? std::string::npos : label.find(' ');
                const std::string name = label.substr(0, sp), size = sp == std::string::npos ? "" : label.substr(sp + 1);
                ImGui::PushID(i);
                if (ImGui::Selectable(name.c_str(), i == cur)) pick = i;
                if (i == cur && ImGui::IsWindowAppearing()) ImGui::SetItemDefaultFocus();
                if (!size.empty()) {
                    ImGui::SameLine(ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(size.c_str()).x);
                    ImGui::TextColored(HexV(Theme::dim), "%s", size.c_str());
                }
                ImGui::PopID();
            }
            ImGui::EndCombo();
        } else if (focused && cur >= 0) {
            const bool left = ImGui::IsKeyPressed(ImGuiKey_GamepadDpadLeft) || ImGui::IsKeyPressed(ImGuiKey_LeftArrow);
            const bool right = ImGui::IsKeyPressed(ImGuiKey_GamepadDpadRight) || ImGui::IsKeyPressed(ImGuiKey_RightArrow);
            if (left && cur > 0) pick = cur - 1;
            if (right && cur + 1 < (int)std::size(kResEntries)) pick = cur + 1;
        }
        ImGui::PopStyleColor(7);
        ImGui::PopStyleVar(2);
        ImGui::SetWindowFontScale(1.0f);
        if (pick >= 0 && pick != cur) SetResolution(kResEntries[pick]);
    }

    // Internal resolution for the D-pad: < the size >, stepping through the same list as ResolutionCombo
    void ResolutionStepper(float x, float y, float w) {
        const int cur = ResIndex(Port::GetResolutionSetting());
        const int n = (int)std::size(kResEntries);
        if (Button("<##res", x, y, 34, 26) && cur > 0) SetResolution(kResEntries[cur - 1]);
        if (Button(">##res", x + w - 34, y, 34, 26)) SetResolution(kResEntries[cur < 0 ? 0 : std::min(cur + 1, n - 1)]);
        const std::string label = cur >= 0 ? Port::ResolutionLabel(kResEntries[cur].mode, kResEntries[cur].value, true) : Tr("Custom");
        ImGui::GetWindowDrawList()->AddRectFilled(P(x + 40, y), P(x + w - 40, y + 26), Hex(Theme::button), 5 * mScale);
        const float tw = gFonts.body->CalcTextSizeA(gFonts.body->FontSize * gFonts.body->Scale, FLT_MAX, 0, label.c_str()).x;
        Text(x + (w - tw) / 2, y + 5, label, gFonts.body);
    }

    // the pixel height of the display the window is on (a Retina display's pixels, not its points); 0 if unknown
    static int DisplayPixelHeight() {
        SDL_Window* sdl = MainWindow();
        if (sdl == nullptr) return 0;
        const SDL_DisplayMode* mode = SDL_GetDesktopDisplayMode(SDL_GetDisplayForWindow(sdl));
        if (mode == nullptr || mode->h <= 0) return 0;
        return (int)std::lround(mode->h * std::max(1.0f, mode->pixel_density));
    }

    // a row of buttons, the chosen one highlighted; returns the index clicked, or -1
    int Choice(const char* id, const std::vector<std::string>& labels, int chosen, float x, float y, float bw = 64) {
        int clicked = -1;
        ImGui::PushID(id);
        for (int i = 0; i < (int)labels.size(); i++) {
            ImGui::PushID(i);
            const bool on = i == chosen;
            if (ColorButton(labels[i].c_str(), x + i * (bw + 4), y, bw, 26, on ? 0x23406B : Theme::button,
                            on ? 0x23406B : Theme::buttonHover)) {
                clicked = i;
            }
            ImGui::PopID();
        }
        ImGui::PopID();
        return clicked;
    }

    void GraphicsPanel(float x, float y, float w, float h) {
        State& s = *mState;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(P(x, y), P(x + w, y + h), Hex(Theme::card), 8 * mScale);
        dl->AddRect(P(x, y), P(x + w, y + h), Hex(Theme::cardBorder), 8 * mScale);
        PanelTitle(x, y, x + w - 288, Tr("GRAPHICS"), Tr("Changes apply at once and are kept for the next start."));
        if (Button(Tr("Done"), x + w - 108, y + 9, 94, 26)) {
            mGraphics = false;
            mGraphicsTab = 0;
        }
        // tabs left of Done: the picture settings and their presets, or the text font (it had no room above the presets)
        if (getenv("PORT_LAUNCHER_GRAPHICS_TAB") != nullptr && !mGraphicsTabTestSet) { // test hook
            mGraphicsTabTestSet = true;
            mGraphicsTab = atoi(getenv("PORT_LAUNCHER_GRAPHICS_TAB")) != 0 ? 1 : 0;
        }
        {
            const uint32_t lit = 0x23406B;
            const char* tabs[] = { Tr("Picture"), Tr("Font") };
            for (int i = 0; i < 2; i++) {
                const bool on = mGraphicsTab == i;
                if (ColorButton(tabs[i], x + w - 108 - (2 - i) * 90, y + 9, 84, 26, on ? lit : Theme::button,
                                on ? lit : Theme::buttonHover)) {
                    mGraphicsTab = i;
                }
            }
        }
        dl->AddRectFilled(P(x, y + 44), P(x + w, y + 45), Hex(Theme::cardBorder));

        const float lx = x + 14, cx = x + 190, tx = x + 560, pitch = 37;
        float ry = y + 58;
        auto label = [&](const char* name, const std::string& hint) {
            Fit(lx, ry + 5, cx - lx - 8, name, gFonts.body);
            Hint(tx, ry + 1, x + w - 14 - tx, pitch - 4, hint);
        };
        if (mGraphicsTab == 1) {
            // the glyphs of the Portuguese, Japanese and Korean translations (src/port/text_glyphs.cpp): Unifont by
            // default, or the prototype Pop font (as Plethron's "Text font")
            label(Tr("Text font"), Tr("Letters of the Portuguese, Japanese and Korean translations. Pop is a prototype."));
            int c = Choice("textfont", { "Unifont", "Pop" }, CVarGetInteger("gPort.TextFont", 0) == 1 ? 1 : 0, cx, ry, 84);
            if (c >= 0) CVarSetInteger("gPort.TextFont", c);
            CVarSave();
            ry += pitch;
            label(Tr("Japanese ROM text"), Tr("Kana: the game's own font. Kanji: the text font above (AI-generated spellings)."));
            c = Choice("japanesetext", { Tr("Kana"), Tr("Kanji") }, s.japaneseText, cx, ry, 84);
            if (c >= 0) {
                s.japaneseText = c;
                s.japanesePrompted = mChanged = true;
            }
            return;
        }
        auto onOff = [&](const char* id, bool on) { return Choice(id, { Tr("On"), Tr("Off") }, on ? 0 : 1, cx, ry); };

        // Display: windowed or (borderless) fullscreen; the launcher keeps its own window, the game gets this on Play.
        // A handheld is always full screen: there it is the picture's shape instead (the desktop's bottom bar has that).
        if (Handheld()) {
            label(Tr("Screen"), s.aspect == 1 ? Tr("16:9: 3D scenes show more at the sides.") : Tr("4:3: the N64's picture shape."));
            int c = Choice("aspect", { "4:3", "16:9" }, s.aspect, cx, ry);
            if (c >= 0 && c != s.aspect) {
                s.aspect = c;
                mChanged = true;
            }
        } else {
            auto config = WindowConfig();
            const bool full = config != nullptr && config->GetBool("Window.Fullscreen.Enabled", false);
            label(Tr("Display"), Tr("Fullscreen is borderless;\nF11 switches in-game."));
            int c = Choice("display", { Tr("Windowed"), Tr("Fullscreen") }, full ? 1 : 0, cx, ry, 96);
            if (c >= 0 && config != nullptr && (c == 1) != full) {
                config->SetBool("Window.Fullscreen.Enabled", c == 1);
                config->Save();
            }
        }
        ry += pitch;
        const Port::ResolutionSetting r = Port::GetResolutionSetting();
        // Internal resolution: how many pixels the game is drawn with (Port::ResolutionSetting)
        {
            int rw = 0, rh = 0;
            Port::RenderSize(&rw, &rh);
            std::string hint;
            // a fixed size taller than the display is drawn and then shrunk to the display (or the window): it costs
            // the work of the larger picture (2160p is four times the pixels of 1080p; on an M5 MacBook Air's GPU a
            // menu picture took 4.6 ms at 2160p, 1.6 ms at 1080p) for little sharpness
            const int lines = r.mode == Port::kResN64 ? 240 * r.multiple : r.mode == Port::kResHeight ? r.height : 0;
            const int displayLines = DisplayPixelHeight();
            if (lines > 0 && displayLines > 0 && lines > displayLines) {
                hint = TrF("Taller than this display ({0} lines):\nslower, hardly sharper. Try {1}p.", displayLines,
                           displayLines >= 1440 ? 1440 : displayLines >= 1080 ? 1080 : 720);
            } else if (rw > 0) {
                hint = TrF("Draws {0} x {1}.\nLower it if the game is slow.", rw, rh);
            } else {
                hint = Tr("Lower it if the game is slow.");
            }
            label(Tr("Internal resolution"), hint);
            if (Handheld()) ResolutionStepper(cx, ry, 4 * 64 + 3 * 4);
            else ResolutionCombo(cx, ry, 4 * 64 + 3 * 4);
        }
        ry += pitch;
        // Scaling: how a fixed resolution's picture is stretched to the window (not used by Match window)
        {
            const bool used = r.mode != Port::kResWindow;
            label(Tr("Scaling"), used ? Tr("How the picture is stretched to the window.\nInteger: largest whole multiple, black borders.")
                                  : Tr("Not used: the picture already\nmatches the window."));
            ImGui::BeginDisabled(!used);
            int c = Choice("scaling", { Tr("Integer"), Tr("Sharp"), Tr("Smooth") }, used ? r.upscale : Port::kUpscaleSmooth, cx, ry, 84);
            ImGui::EndDisabled();
            if (c >= 0 && used) SetUpscale(c);
        }
        ry += pitch;
        // anti-aliasing (MSAA)
        const int msaa = CVarGetInteger("gMSAAValue", 1);
        {
            int chosen = 0;
            for (int i = 0; i < (int)std::size(kMsaa); i++) {
                if (msaa == kMsaa[i]) chosen = i;
            }
            label(Tr("Anti-aliasing"), Tr("Smooths jagged edges.\nCosts speed on weak chips."));
            int c = Choice("msaa", { Tr("Off"), "2x", "4x", "8x" }, chosen, cx, ry);
            if (c >= 0) SetMsaa(kMsaa[c]);
        }
        ry += pitch;
        const bool vsync = CVarGetInteger("gVsyncEnabled", 1) != 0;
        {
            label(Tr("VSync"), Tr("Stops tearing."));
            int c = onOff("vsync", vsync);
            if (c >= 0) CVarSetInteger("gVsyncEnabled", c == 0 ? 1 : 0);
        }
        ry += pitch;
        // Smooth motion (frame interpolation)
        {
            label(Tr("Smooth motion"), Tr("In-between frames for the 3D scenes the game\ndraws at 30 or 20 per second."));
            int c = onOff("smooth", s.smooth);
            if (c >= 0) {
                s.smooth = c == 0;
                mChanged = true;
            }
        }
        ry += pitch;
        // frame skipping when drawing falls behind (os_devices.cpp, WantSkipWhileBehind)
        const bool skip = CVarGetInteger("gPort.FrameSkip", 1) != 0;
        {
            label(Tr("Keep full speed"), Tr("Skips frames rather than\nslowing the game down."));
            int c = onOff("skip", skip);
            if (c >= 0) CVarSetInteger("gPort.FrameSkip", c == 0 ? 1 : 0);
        }


        // presets: lit when the settings match one (Display is not part of them). Recommended is picked for this
        // machine's graphics chip and the game window's size (graphics_advisor.h).
        const Port::GraphicsPick& pick = Recommended();
        const bool pickedRes = r.mode == pick.resMode && (pick.resMode == Port::kResWindow ||
                                                          (pick.resMode == Port::kResN64 && r.multiple == pick.resValue) ||
                                                          (pick.resMode == Port::kResHeight && r.height == pick.resValue));
        const bool recommended = pickedRes && msaa == pick.msaa && vsync && s.smooth == pick.smooth && skip;
        const bool lowPower = r.mode == Port::kResN64 && r.multiple == 2 && r.upscale == Port::kUpscaleSmooth &&
                              msaa == 1 && vsync && !s.smooth && skip;
        auto apply = [&](const ResEntry& e, int msaaLevel, bool smooth) {
            SetResolution(e);
            SetUpscale(Port::kUpscaleSmooth);
            SetMsaa(msaaLevel);
            CVarSetInteger("gVsyncEnabled", 1);
            CVarSetInteger("gPort.FrameSkip", 1);
            s.smooth = smooth;
            mChanged = true;
        };
        const float by = y + h - 40;
        dl->AddRectFilled(P(x, by - 8), P(x + w, by - 7), Hex(Theme::cardBorder));
        Fit(lx, by + 6, 62, Tr("Preset:"), gFonts.body);
        const uint32_t lit = 0x23406B;
        if (ColorButton(Tr("Recommended"), lx + 66, by, 120, 28, recommended ? lit : Theme::button,
                        recommended ? lit : Theme::buttonHover)) {
            apply({ pick.resMode, pick.resValue }, pick.msaa, pick.smooth);
        }
        if (ImGui::IsItemHovered()) {
            Tip(TrF("Picked for this computer: {0}.\nVSync and Keep full speed on.", Port::DescribePick(mGpu, pick, true)));
        }
        if (ColorButton(Tr("Low-power"), lx + 192, by, 110, 28, lowPower ? lit : Theme::button,
                        lowPower ? lit : Theme::buttonHover)) {
            apply({ Port::kResN64, 2 }, 1, false);
        }
        if (ImGui::IsItemHovered()) {
            Tip(Tr("For integrated graphics such as Intel HD 520: 2x (640 x 480), Smooth scaling,\n"
                              "anti-aliasing and Smooth motion off, VSync and Keep full speed on."));
        }
        const std::string current =
            TrF("Current: {0}", recommended ? Tr("Recommended") : lowPower ? Tr("Low-power") : Tr("Custom"));
        const float currentW = std::min(246.0f, TextWidth(gFonts.small, current));
        Fit(x + w - 14 - currentW, by + 7, 246, current, gFonts.small, Theme::dim);
        CVarSave();
    }

    // launcher > Sound: CVars gSound.*, handed to the audio paths at once (Port::ApplySoundSettings, sound_settings.h)
    // launcher > Enhancements: the hippodrome-utils options (enhancements/enhancements.h), on by default (Diaulos is an
    // enhancement port), as Stadion's panel
    void EnhancementsPanel(float x, float y, float w, float h) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(P(x, y), P(x + w, y + h), Hex(Theme::card), 8 * mScale);
        dl->AddRect(P(x, y), P(x + w, y + h), Hex(Theme::cardBorder), 8 * mScale);
        PanelTitle(x, y, x + w - 108, Tr("ENHANCEMENTS"), Tr("Additions to the original game. Turn off any you do not want."));
        if (Button(Tr("Done"), x + w - 108, y + 9, 94, 26)) {
            mEnhancements = false;
            mContinueWarning = false;
        }
        dl->AddRectFilled(P(x, y + 44), P(x + w, y + 45), Hex(Theme::cardBorder));
        const float lx = x + 14, cx = x + 190, tx = x + 370;
        if (mContinueWarning) {
            ContinueGlitchWarning(x, y + 45, w, h - 45);
            return;
        }
        if (getenv("PORT_LAUNCHER_ENHANCEMENTS_PAGE") != nullptr && !mEnhancementsPageTestSet) { // test hook
            mEnhancementsPageTestSet = true;
            mEnhancementsPage = std::clamp(atoi(getenv("PORT_LAUNCHER_ENHANCEMENTS_PAGE")), 0, 5);
        }
        {
            const int p = Choice("enh-page", { Tr("Quality of Life"), Tr("Gameplay"), Tr("Stat Exp"), Tr("Aesthetics"), Tr("Gags"), Tr("Battle rules") }, mEnhancementsPage, lx, y + 56, 110);
            if (p >= 0) mEnhancementsPage = p;
        }
        // the page's rows scroll under the page tabs once they outgrow the panel
        BeginScroll("enhancements-" + std::to_string(mEnhancementsPage), x, y + 86, w, h - 90);
        EndScroll(mEnhancementsPage == 2 ? StatExpPanel(x, y + 86, w, h - 86) : EnhancementRows(y, lx, cx, tx) + 4);
    }

    // the rows of the Enhancements panel's page (all but Stat Exp); returns the design y under the last row
    float EnhancementRows(float y, float lx, float cx, float tx) {
        float ry = y + 98;
        const float step = 52, right = DesignW() - 16 - 20; // (the panel's right edge, less the scroll bar)
        auto row = [&](const char* name, const char* id, const char* hint, bool on) {
            const float nameH = Hint(lx, ry + 5, cx - lx - 8, 40, name, Theme::text, gFonts.body);
            const float hintH = Hint(tx, ry + 1, right - tx, 88, hint);
            const int c = Choice(id, { Tr("On"), Tr("Off") }, on ? 0 : 1, cx, ry);
            ry += std::max({ step, nameH + 14, hintH + 14 });
            return c;
        };
        int c;
        if (mEnhancementsPage == 5) return BattleRuleRows(lx, ry, cx, right);
        if (mEnhancementsPage == 4) { // Gags (GAGS.md's text): all off by default
            ry += Hint(lx, ry + 1, right - lx, 40, Tr("Joke \"enhancements\" that lighten up the mood."), Theme::text, gFonts.body) + 18;
            c = row(Tr("Baldtres"), "baldtres", Tr("Gives Moltres a clean shave. \"Oh god, why am I so bald\""),
                    Port_Enh_BaldtresEnabled() != 0);
            if (c >= 0) Port_Enh_SetBaldtresEnabled(c == 0);
            c = row(Tr("Metronome Mode"), "metronome-mode", Tr("The kids call this a \"randomizer\" I think."),
                    Port_Enh_MetronomeModeEnabled() != 0);
            if (c >= 0) Port_Enh_SetMetronomeModeEnabled(c == 0);
            c = row(Tr("Missingno Rental"), "missingno-rental", Tr("Pdana eo jk WNC dana ck dkia"), // (as the spec has it)
                    Port_Enh_MissingnoRentalEnabled() != 0);
            if (c >= 0) Port_Enh_SetMissingnoRentalEnabled(c == 0);
            return ry;
        }
        if (mEnhancementsPage == 3) { // Aesthetics: how the Pokémon look
            {
                // three wider choices (CVar gEnhancements.HueChoice: 2 restricted, 1 unrestricted, 0 off; hue_choice.c)
                static const int kModes[3] = { 2, 1, 0 };
                const int mode = CVarGetInteger("gEnhancements.HueChoice", 2);
                int chosen = 2;
                for (int i = 0; i < 3; i++) {
                    if (kModes[i] == mode) chosen = i;
                }
                Fit(lx, ry + 5, cx - lx - 8, Tr("Hue choice"), gFonts.body);
                c = Choice("hue", { Tr("Restricted"), Tr("Unrestricted"), Tr("Off") }, chosen, cx, ry, 96);
                // the hint beside the three wider choices (they reach past tx)
                const float hintH = Hint(cx + 3 * 96 + 24, ry + 1, right - (cx + 3 * 96 + 24), 88,
                     Tr("Pick each Pokémon's color on its card in the team entry screens:\n"
                     "L / R (15° steps), the stick (smooth) or the D-pad (1°), Z for the game's own.\n"
                     "Restricted: only the hues a nickname can give that species.\n"
                     "Kept in a file beside the save."));
                if (c >= 0) {
                    CVarSetInteger("gEnhancements.HueChoice", kModes[c]);
                    CVarSave();
                }
                ry += std::max(72.0f, hintH + 14); // its hint has four lines
            }
            {
                // three wider choices (CVar gEnhancements.ReplayHues: 0 off, 1 not nicknamed only, 2 all; hue_choice.c)
                const int mode = std::clamp(CVarGetInteger("gEnhancements.ReplayHues", 0), 0, 2);
                Fit(lx, ry + 5, cx - lx - 8, Tr("Replay hues"), gFonts.body);
                c = Choice("replay-hues", { Tr("Off"), Tr("Non-nicknamed"), Tr("All") }, mode, cx, ry, 96);
                const float hintH = Hint(cx + 3 * 96 + 24, ry + 1, right - (cx + 3 * 96 + 24), 88,
                     Tr("Random colors for the Pokémon of Showdown replays (Mobile Stadium's Battle Data):\n"
                     "Non-nicknamed: only the ones without a nickname. Each keeps its color every time.\n"
                     "The hues follow Hue choice: any with Unrestricted, else the species' own range."));
                if (c >= 0) {
                    CVarSetInteger("gEnhancements.ReplayHues", c);
                    CVarSave();
                }
                ry += std::max(58.0f, hintH + 14); // its hint has three lines
            }
            c = row(Tr("Sharp portraits"), "sharp-portraits",
                    Tr("Draws the Pokémon pictures beside the battle status cards (and the game's other small live "
                    "pictures) at the window's resolution instead of the N64's 32x32 pixels, so they stay sharp."),
                    CVarGetInteger("gEnhancements.SharpPortraits", 1) != 0);
            if (c >= 0) {
                CVarSetInteger("gEnhancements.SharpPortraits", c == 0 ? 1 : 0);
                CVarSave();
            }
            {
                // four choices (hu_glyph_style; COMBO_BUTTON.md)
                Fit(lx, ry + 5, cx - lx - 8, Tr("Combo button glyphs"), gFonts.body);
                c = Choice("combo-glyphs", { Tr("C-button"), "Nintendo", "Xbox", "PlayStation" }, Port_Enh_ComboGlyphs(), cx, ry, 84);
                const float hx = cx + 4 * 84 + 24;
                const float hintH = Hint(hx, ry + 1, right - hx, 88,
                     Tr("The buttons the battle menus show while LZ is held, with Combo button on Map (Quality of Life)."));
                if (c >= 0) Port_Enh_SetComboGlyphs(c);
                ry += std::max(step, hintH + 14);
            }
            {
                // which console models (gEnhancements.MyRoomConsoleJapanese; japanese_decor.c)
                Fit(lx, ry + 5, cx - lx - 8, Tr("My Room console"), gFonts.body);
                c = Choice("my-room-console", { Tr("NES"), Tr("Famicom") }, Port_Enh_MyRoomConsoleJapanese() ? 1 : 0, cx, ry, 72);
                const float hintH = Hint(tx, ry + 1, right - tx, 88,
                     Tr("In My Room, the NES and Super NES become the Famicom and Super Famicom. Only Stadium 2 changes: "
                     "the Game Boy games keep their own consoles. Needs a Japanese ROM beside the game's. NES by default."));
                if (c >= 0) Port_Enh_SetMyRoomConsoleJapanese(c == 1);
                ry += std::max(step, hintH + 14);
            }
            c = row(Tr("GSC shiny colors\n(experimental)"), "gsc-shiny",
                    Tr("EXPERIMENTAL: shinies are recolored from their Gold, Silver and Crystal shiny palettes "
                    "instead of Stadium 2's hue turn (a red Scyther). Some look wrong: a GB palette has two colors.\n"
                    "Needs a Gold, Silver or Crystal cart in a Transfer Pak slot. Off by default."),
                    Port_Enh_GscShinyEnabled() != 0);
            if (c >= 0) Port_Enh_SetGscShinyEnabled(c == 0);
            c = row(Tr("Delibird's Game Boy\nAdvance"), "delibird-gba",
                    Tr("In the mini-game Delibird's Delivery, the Game Boy present becomes a Game Boy Advance, for the "
                    "same points. It was only ever unlocked by Japan's Mobile Stadium. Off by default."),
                    Port_Enh_DelibirdGbaEnabled() != 0);
            if (c >= 0) Port_Enh_SetDelibirdGbaEnabled(c == 0);
            c = row(Tr("Delibird's GameCube"), "delibird-gamecube",
                    Tr("In the mini-game Delibird's Delivery, the Nintendo 64 present becomes a GameCube, for the same "
                    "points and less weight to carry. It was only ever unlocked by Japan's Mobile Stadium. Off by default."),
                    Port_Enh_DelibirdGameCubeEnabled() != 0);
            if (c >= 0) Port_Enh_SetDelibirdGameCubeEnabled(c == 0);
            c = row(Tr("Rocket Executive's\nbattle music"), "rocket-executive-music",
                    Tr("In the Gym Leader Castle, the male Team Rocket Executive's battle plays Team Rocket's battle music, "
                    "like the other Rockets' battles, instead of the Johto Gym Leaders'. Off by default."),
                    Port_Enh_RocketExecutiveMusicEnabled() != 0);
            if (c >= 0) Port_Enh_SetRocketExecutiveMusicEnabled(c == 0);
            return ry;
        }
        if (mEnhancementsPage == 1) {
            {
                // three choices (CVar gEnhancements.GlcContinues: 0 Off, 1 On, 2 Cup; CONTINUES_IN_GLC.md's text)
                Fit(lx, ry + 5, cx - lx - 8, Tr("Continues in castle"), gFonts.body);
                c = Choice("glc-continues", { Tr("Off"), Tr("On"), Tr("Cup") }, Port_Enh_GlcContinuesMode(), cx, ry, 50);
                const float hintH = Hint(tx, ry + 1, right - tx, 88,
                     Tr("Rewards continues for clearing Gym Leader Castle fights without a single Pokémon fainting. \"On\" keeps "
                     "the current format, while \"Cup\" redesigns the castle to behave like the Stadium Cups, where players "
                     "fight trainers in sets of 8 in a row. Additional trainers are added so each cup has 8 trainers."));
                if (c >= 0) Port_Enh_SetGlcContinuesMode(c);
                ry += std::max(step, hintH + 14);
            }
            if (Port_Enh_GlcContinuesMode() == 2) {
                // only with Cup (CVar gEnhancements.GlcKantoBalanced: 0 Raw, 1 Balanced; CONTINUES_IN_GLC.md's text)
                Fit(lx, ry + 5, cx - lx - 8, Tr("Kanto Cup difficulty"), gFonts.body);
                c = Choice("glc-kanto", { Tr("Raw"), Tr("Balanced") }, Port_Enh_GlcKantoBalanced() != 0 ? 1 : 0, cx, ry, 72);
                const float hintH = Hint(tx, ry + 1, right - tx, 88,
                     Tr("\"Raw\" keeps the Kanto Gym Leaders' teams as they are. \"Balanced\" makes the Kanto Gym Leaders use "
                     "Pokémon of their own type and gives them Stat Exp. and DVs at Elite Four levels, so the 4th Cup is "
                     "no harder than the 5th."));
                if (c >= 0) Port_Enh_SetGlcKantoBalanced(c == 1);
                ry += std::max(step, hintH + 14);
            }
            {
                // three choices (CVar gEnhancements.ModRentals: 0 Off, 1 Free Battle, 2 all rental screens; mod_rentals.h)
                Hint(lx, ry + 5, cx - lx - 8, 40, Tr("Custom cup Pokémon\nas rentals"), Theme::text, gFonts.body);
                c = Choice("mod-rentals", { Tr("Off"), Tr("Free Battle"), Tr("All") }, Port_Enh_ModRentalsMode(), cx, ry, 80);
                const float hx = cx + 3 * 84 + 12; // (the choices reach past tx)
                const float hintH = Hint(hx, ry + 1, right - hx, 100,
                     Tr("Adds the new Pokémon of your custom cups to the rental Pokémon: in Free Battle only, or on every "
                     "rental screen. Battles with them follow their cup's rules and need what custom cups need. Off by default."));
                if (c >= 0) Port_Enh_SetModRentalsMode(c);
                ry += std::max(step, hintH + 14);
                if (Port_Enh_ModRentalsMode() != 0 && SimulatorRow(lx, ry, cx, right)) ry += step;
            }
            c = row(Tr("Harder vs Rival"), "rival",
                    Tr("The Rival brings six Pokémon instead of three: Gengar, Celebi and Magneton join him in round 1, "
                    "Mew, Snorlax and Tyranitar in round 2. Off by default."),
                    Port_Enh_HarderRivalEnabled() != 0);
            if (c >= 0) Port_Enh_SetHarderRivalEnabled(c == 0);
            c = row(Tr("Uber rentals"), "uber-rentals",
                    Tr("Mewtwo, Mew, Lugia, Ho-Oh and Celebi can be rented in Free Battle, the Prime Cup, vs Rival and "
                    "the Gym Leader Castle, with poor moves to balance them. Mew and Celebi keep their own sets in "
                    "Prime Cup round 2. Off by default."),
                    Port_Enh_UberRentalsEnabled() != 0);
            if (c >= 0) Port_Enh_SetUberRentalsEnabled(c == 0);
            c = row(Tr("Easy rentals"), "easy-rentals",
                    Tr("Every rental Pokémon knows good moves, the uber rentals too. Only their moves change. Off by "
                    "default: the original's rentals have odd moves on purpose, and winning with them is the challenge."),
                    Port_Enh_EasyRentalsEnabled() != 0);
            if (c >= 0) Port_Enh_SetEasyRentalsEnabled(c == 0);
            c = row(Tr("Level adjustment"), "level-adjustment",
                    Tr("On the team entry screen, your Game Boy Pokémon that are outside a cup's levels are leveled to "
                    "fit: up, or down as far as their moves and the lowest level they can be obtained at allow. Your "
                    "Game Boy save never changes. Off by default."),
                    Port_Enh_LevelAdjustmentEnabled() != 0);
            if (c >= 0) Port_Enh_SetLevelAdjustmentEnabled(c == 0);
            c = row(Tr("Seeded Challenge Cup"), "seeded-cup",
                    Tr("Press Z on the Challenge Cup's division screen to type a seed: the same seed gives the same "
                    "teams, yours and every trainer's. Without one, a division gets a random seed. Off by default."),
                    Port_Enh_SeededCupEnabled() != 0);
            if (c >= 0) Port_Enh_SetSeededCupEnabled(c == 0);
            c = row(Tr("More Delibird presents"), "more-delibird-presents",
                    Tr("Delibird's Delivery also drops a computer, a Christmas tree, a bat and glove, a trainer doll and a "
                    "food can, cut from the original, plus the Game Boy Advance and the GameCube. The chances, points and "
                    "weights are new. Off by default."),
                    Port_Enh_MoreDelibirdPresentsEnabled() != 0);
            if (c >= 0) Port_Enh_SetMoreDelibirdPresentsEnabled(c == 0);
            c = row(Tr("Mobile Stadium"), "mobile-stadium",
                    Tr("Restores the main menu's MOBILE STADIUM (cut from the US release) for a Pokémon Crystal cart: "
                    "edit teams, rules and a profile and battle with them. Its data is kept in <save>.mobile, "
                    "starting from your party; the save itself is never touched. Off by default."),
                    Port_Enh_MobileStadiumEnabled() != 0);
            if (c >= 0) Port_Enh_SetMobileStadiumEnabled(c == 0);
            c = row(Tr("Focus Band-Future Sight\ninteraction fix"), "focus-band-future-sight",
                    Tr("When Future Sight lands, the Focus Band check uses the target's own item, as in Gold, Silver "
                    "and Crystal. The original checks the item of the last move's target that turn instead."),
                    Port_Enh_FocusBandFutureSightFixEnabled() != 0);
            if (c >= 0) Port_Enh_SetFocusBandFutureSightFixEnabled(c == 0);
            c = row(Tr("Sleep Clause ignores\nRest"), "sleep-clause-rest",
                    Tr("A Pokémon that put itself to sleep with Rest no longer counts for the Sleep Clause, as in "
                    "Showdown: a sleep move still works on its team. The original counts any sleeping Pokémon."),
                    Port_Enh_SleepClauseIgnoresRestEnabled() != 0);
            if (c >= 0) Port_Enh_SetSleepClauseIgnoresRestEnabled(c == 0);
            c = row(Tr("Mystery Gift rare gifts\nfix"), "mystery-gift-rolls",
                    (std::string(Tr("Mystery Gift rolls its gifts with the full random number, so every gift can come up at its "
                    "intended odds. The original only ever reaches 256 outcomes: the Tentacool Doll and the Pikachu "
                    "Bed can never be received. Also enables the Unown doll.")) + " " +
                     Tr("With a Japanese ROM beside the game's, two Japanese posters can come up too.")).c_str(),
                    Port_Enh_MysteryGiftRollFixEnabled() != 0);
            if (c >= 0) Port_Enh_SetMysteryGiftRollFixEnabled(c == 0);
            // last on the page: turning it off brings back the infinite continues glitch (ContinueGlitchWarning)
            c = row(Tr("Continues glitch fix"), "continues",
                    Tr("In a Stadium cup, \"Continue w/o suspending\" uses up a continue as Continue does, so a "
                    "lost battle can no longer be retried for free (the infinite continues glitch)."),
                    Port_Enh_ContinueGlitchFixEnabled() != 0);
            if (c == 0) Port_Enh_SetContinueGlitchFixEnabled(1);
            if (c == 1 && Port_Enh_ContinueGlitchFixEnabled()) {
                if (CVarGetInteger("gEnhancements.ContinueGlitchWarned", 0) != 0) {
                    Port_Enh_SetContinueGlitchFixEnabled(0);
                } else {
                    mContinueWarning = true;
                }
            }
            return ry;
        }
        c = row(Tr("Order queueing"), "queue",
                    Tr("Against the COM, press Z while the turn plays out to pick your next order (A / B, then its "
                    "button). It is entered as soon as your menu comes up; Z takes it back, L goes back a step."),
                    Port_Enh_OrderQueueEnabled() != 0);
        if (c >= 0) Port_Enh_SetOrderQueueEnabled(c == 0);
        c = row(Tr("Summary bars"), "bars",
                Tr("During a battle, a card for each Pokémon of both sides beside the picture (in the room a "
                "wider window leaves): its model, HP, status, the moves seen so far and the Speed estimate."),
                Port_Enh_SummaryBarsEnabled() != 0);
        if (c >= 0) Port_Enh_SetSummaryBarsEnabled(c == 0);
        c = row(Tr("Trainer memory"), "memory",
                Tr("On a cup's or the castle's \"Choose from which entry?\", press a C button to see what you have "
                "learned about its trainers: their teams, the moves seen and Speed estimates. Kept beside the save."),
                Port_Enh_TrainerMemoryEnabled() != 0);
        if (c >= 0) Port_Enh_SetTrainerMemoryEnabled(c == 0);
        c = row(Tr("Better rental\nnavigation"), "rental-navigation",
                Tr("On the rental list, Z moves along your party: A replaces and B removes the Pokémon there, LZ edits "
                "its held item. Start goes on with enough for a battle, C-Up / C-Down turn a page and C-Left opens "
                "the trainer memory."),
                Port_Enh_RentalNavigationEnabled() != 0);
        if (c >= 0) Port_Enh_SetRentalNavigationEnabled(c == 0);
        c = row(Tr("Stick as D-pad"), "analog-to-digital",
                Tr("The analog stick also works as the D-pad in the menus, except where the game uses the stick "
                "itself (mini-games, My Room's cursor) and on the hue choice card."),
                Port_Enh_AnalogToDigitalEnabled() != 0);
        if (c >= 0) Port_Enh_SetAnalogToDigitalEnabled(c == 0);
        {
            // three choices (hu_combo_mode; COMBO_BUTTON.md)
            Fit(lx, ry + 5, cx - lx - 8, Tr("Combo button"), gFonts.body);
            c = Choice("combo-button", { Tr("Off"), Tr("Map"), Tr("Guard") }, Port_Enh_ComboMode(), cx, ry, 54);
            const float hintH = Hint(tx, ry + 1, right - tx, 100,
                 Tr("Map: in a battle's move and Pokémon menus, hold LZ to use the face buttons as the C buttons "
                 "and Z as R (Z still cancels a queued order). With more than three Pokémon, L is B, R is A and Start is L.\n"
                 "Guard: in a battle, the C buttons only work while LZ is held.\n"
                 "With either, LZ is not a second Z in a battle. Off by default."));
            if (c >= 0) Port_Enh_SetComboMode(c);
            ry += std::max(step, hintH + 14);
        }
        return ry;
    }

    static constexpr float kRuleNameWidth = 236; // the first column, with its gap

    // a battle rule's name and, below it, the question it answers; returns their height
    float RuleName(const Port::Rule& info, float x, float y, float w) {
        const float nameH = Hint(x, y + 4, w, 44, TrC("rule", info.title), Theme::text, gFonts.body);
        return 4 + nameH + 2 + Hint(x, y + nameH + 6, w, 58, TrC("rule", info.question));
    }

    // Battle rules > Custom, laid out as Stadion's: every rule with its answers one below the other, the rule sets that
    // have each beside it, and at the bottom what the chosen one means.
    float CustomRuleRows(float lx, float ry, float cx, float right) {
        auto rule = [](const char* text) { return TrC("rule", text); };
        std::vector<std::string> sets;
        for (const Port::RuleSet& set : Port::RuleSets()) sets.push_back(rule(set.name));
        Fit(lx, ry + 5, cx - lx - 8, Tr("Set all rules to"), gFonts.body);
        if (const int c = Choice("rule-all", sets, -1, cx, ry, 120); c >= 0) Port::SetAllRules(c);
        ry += 42;
        const float ox = lx + kRuleNameWidth, sx = right - 212;
        std::string category;
        for (int r = 0; r < (int)Port::Rules().size(); r++) {
            const Port::Rule& info = Port::Rules()[r];
            if (category != info.category) {
                category = info.category;
                ImGui::GetWindowDrawList()->AddRectFilled(P(lx, ry), P(right, ry + 1), Hex(Theme::cardBorder));
                Text(lx, ry + 9, rule(info.category), gFonts.body, Theme::dim);
                ry += 36;
            }
            const float nameH = RuleName(info, lx, ry, kRuleNameWidth - 16);
            const int chosen = Port::ChosenOption(r);
            const auto options = Port::RuleOptions(r);
            float oy = ry;
            ImGui::PushID(info.id);
            for (int o = 0; o < (int)options.size(); o++) {
                ImGui::PushID(o);
                if (ColorButton(rule(options[o].label), ox, oy, sx - 10 - ox, 26, o == chosen ? 0x23406B : Theme::button,
                                o == chosen ? 0x23406B : Theme::buttonHover)) {
                    Port::ChooseOption(r, o);
                }
                ImGui::PopID();
                std::string from;
                for (int s = 0; s < (int)sets.size(); s++) {
                    if (options[o].In(s)) from += (from.empty() ? "" : ", ") + sets[s];
                }
                const std::string lines = Wrap(gFonts.small, right - sx, from);
                Hint(sx, oy + (lines.find('\n') == std::string::npos ? 7 : 1), right - sx, 26, from);
                oy += 30;
            }
            ImGui::PopID();
            oy += 1 + Hint(ox, oy + 1, right - ox, 44, rule(options[chosen].detail));
            ry = std::max(ry + nameH, oy) + 18;
        }
        return ry;
    }

    // Enhancements > Battle rules (rules/rules.h): the rule sets, and what the chosen one changes. Its texts are
    // rules.json's, translated in translation/rules.csv.
    float BattleRuleRows(float lx, float ry, float cx, float right) {
        auto rule = [](const char* text) { return TrC("rule", text); };
        const int chosen = Port::ChosenRuleSet();
        ry += Hint(lx, ry + 1, right - lx, 60,
                   Tr("The games disagree on many small battle rules: pick whose rules your battles follow. The computer "
                      "keeps its usual strategies. The Pokémon Academy, Mobile Stadium and replays always keep "
                      "Stadium 2's.")) + 14;
        Fit(lx, ry + 5, cx - lx - 8, Tr("Rules of"), gFonts.body);
        std::vector<std::string> names;
        for (const Port::RuleSet& set : Port::RuleSets()) names.push_back(rule(set.name));
        const int sets = (int)names.size();
        names.push_back(Tr("Custom"));
        if (const int c = Choice("rule-set", names, chosen >= 0 ? chosen : sets, cx, ry, 120); c >= 0) {
            if (c < sets) Port::ChooseRuleSet(c);
            else Port::ChooseCustomRules();
        }
        ry += 36;
        ry += Hint(cx, ry, right - cx, 40, chosen >= 0 ? rule(Port::RuleSets()[chosen].about) : Tr("Your own mix. Pick an answer for every rule below.")) + 16;
        if (chosen < 0) return CustomRuleRows(lx, ry, cx, right);
        // the Fairy type, for any rule set
        std::vector<std::string> fairies = { Tr("As the rules") };
        for (const Port::RuleOption& o : Port::RuleOptions(Port::FairyRule())) fairies.push_back(rule(o.label));
        Fit(lx, ry + 5, cx - lx - 8, rule(Port::Rules()[Port::FairyRule()].title), gFonts.body);
        if (const int c = Choice("rule-fairy", fairies, Port::ChosenFairy() + 1, cx, ry, 120); c >= 0) Port::ChooseFairy(c - 1);
        ry += 36;
        const int fairy = Port::ChosenFairy() >= 0 ? Port::ChosenFairy() : Port::RuleOptionOf(Port::FairyRule(), chosen);
        std::string about = rule(Port::RuleOptions(Port::FairyRule())[fairy].detail);
        if (fairy != 0) { // (its first option: none)
            const int chart = Port::FairyChartRule();
            about += " " + std::string(rule(Port::RuleOptions(chart)[Port::RuleOptionOf(chart, chosen)].detail));
        }
        ry += Hint(cx, ry, right - cx, 70, about) + 16;
        bool headed = false;
        for (int r = 0; r < (int)Port::Rules().size(); r++) {
            const int option = chosen >= 0 ? Port::RuleOptionOf(r, chosen) : 0;
            if (option == Port::RuleOptionOf(r, 0) || r == Port::FairyRule() || r == Port::FairyChartRule()) continue;
            if (!headed) {
                ImGui::GetWindowDrawList()->AddRectFilled(P(lx, ry), P(right, ry + 1), Hex(Theme::cardBorder));
                Text(lx, ry + 10, Tr("What changes from Stadium 2"), gFonts.body, Theme::text);
                ry += 40;
                headed = true;
            }
            const Port::RuleOption& o = Port::RuleOptions(r)[option];
            const float ox = lx + kRuleNameWidth, dx = ox + 180;
            const float nameH = RuleName(Port::Rules()[r], lx, ry - 4, kRuleNameWidth - 16);
            const float labelH = Hint(ox, ry + 2, dx - ox - 12, 40, rule(o.label), Theme::text);
            const float detailH = Hint(dx, ry + 2, right - dx, 60, rule(o.detail));
            ry += std::max({ nameH, labelH, detailH }) + 14;
        }
        return ry;
    }

    // ---- Stat Exp difficulty (hippodrome-utils docs/specs/STATEXP_DIFFICULTY.md) ----
    // Four bounds: the rental Pokémon's Minimum and Maximum, the opponents' Minimum and Maximum. Each is a list of
    // Vanilla, the five presets and Custom (a slider, 0-65535). A Minimum above its Maximum moves the other bound
    // (hu_se_bounds_fix). Saved at once (gEnhancements.StatExp.*, Port_Enh_SetStatExpBounds).
    static std::string StatExpModeName(int mode) {
        static const char* const kNames[] = { // hu_se_mode_name's
            PORT_TR_NOOP("Vanilla"), PORT_TR_NOOP("Casual"), PORT_TR_NOOP("Easy"), PORT_TR_NOOP("Medium"),
            PORT_TR_NOOP("Hard"), PORT_TR_NOOP("Kaizo"), PORT_TR_NOOP("Custom"),
        };
        const std::string name = hu_se_mode_name(mode);
        for (const char* known : kNames) {
            if (name == known) return Tr(known);
        }
        return name;
    }
    static std::string StatExpBoundText(const hu_se_bound& b, hu_se_side side, bool isMin) {
        uint16_t v;
        if (!hu_se_bound_value(&b, side, &v)) return isMin ? Tr("no floor") : Tr("no ceiling");
        return std::to_string(v);
    }
    // one bound's list (a dropdown) and, for Custom, its slider; returns true when the bound changed
    bool StatExpBoundControl(const char* id, hu_se_bound& b, hu_se_side side, bool isMin, float x, float y) {
        bool changed = false;
        const float fh = ImGui::GetFontSize();
        ImGui::SetCursorScreenPos(P(x, y));
        // the list's text at the size of the labels beside it ("Minimum", "no floor"): the small font, scaled
        if (gFonts.small != nullptr) ImGui::PushFont(gFonts.small);
        ImGui::SetWindowFontScale(mScale);
        const float cfh = ImGui::GetFontSize();
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8 * mScale, std::max(0.0f, (26 * mScale - cfh) / 2)));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, HexV(Theme::button));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, HexV(Theme::buttonHover));
        ImGui::PushStyleColor(ImGuiCol_Button, HexV(Theme::button));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, HexV(Theme::buttonHover));
        ImGui::PushStyleColor(ImGuiCol_PopupBg, HexV(Theme::card));
        ImGui::PushStyleColor(ImGuiCol_Header, HexV(0x23406B));
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, HexV(Theme::buttonHover));
        ImGui::SetNextItemWidth(120 * mScale);
        const std::string comboId = std::string("##se-") + id;
        if (ImGui::BeginCombo(comboId.c_str(), StatExpModeName(b.mode).c_str(), ImGuiComboFlags_HeightLargest)) {
            ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
            ImGui::SetWindowFontScale(mScale);
            for (int m = 0; m < HU_SE_MODE_COUNT; m++) {
                ImGui::PushID(m);
                if (ImGui::Selectable(StatExpModeName(m).c_str(), m == b.mode) && m != b.mode) {
                    b.mode = (uint8_t)m;
                    changed = true;
                }
                if (m == b.mode && ImGui::IsWindowAppearing()) ImGui::SetItemDefaultFocus();
                if (m >= HU_SE_CASUAL && m <= HU_SE_KAIZO) {
                    const std::string v = std::to_string(hu_se_preset_value(m, side));
                    ImGui::SameLine(ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(v.c_str()).x);
                    ImGui::TextColored(HexV(Theme::dim), "%s", v.c_str());
                }
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }
        ImGui::PopStyleColor(7);
        ImGui::PopStyleVar(1);
        ImGui::SetWindowFontScale(1.0f);
        if (gFonts.small != nullptr) ImGui::PopFont();
        const float sx = x + 132, sw = 300;
        if (b.mode == HU_SE_CUSTOM) {
            int v = b.custom;
            const std::string sid = std::string("##se-slider-") + id;
            if (Handheld()) { // the D-pad cannot drag a slider: - and + in steps of 1024
                if (Button(("-" + sid).c_str(), sx, y, 34, 26)) v = std::max(0, v - 1024);
                if (Button(("+" + sid).c_str(), sx + sw - 34, y, 34, 26)) v = std::min((int)HU_STAT_EXP_MAX, v + 1024);
                ImGui::GetWindowDrawList()->AddRectFilled(P(sx + 40, y), P(sx + sw - 40, y + 26), Hex(Theme::button),
                                                          5 * mScale);
                Text(sx + sw / 2 - 20, y + 5, std::to_string(v), gFonts.body);
            } else {
                ImGui::SetCursorScreenPos(P(sx, y));
                ImGui::SetNextItemWidth(sw * mScale);
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8 * mScale, std::max(0.0f, (26 * mScale - fh) / 2)));
                ImGui::PushStyleColor(ImGuiCol_FrameBg, HexV(Theme::button));
                ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, HexV(Theme::buttonHover));
                ImGui::PushStyleColor(ImGuiCol_FrameBgActive, HexV(Theme::buttonHover));
                ImGui::PushStyleColor(ImGuiCol_SliderGrab, HexV(0x4A6FB8));
                ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, HexV(0x6E95E6));
                ImGui::SetWindowFontScale(mScale);
                ImGui::SliderInt(sid.c_str(), &v, 0, HU_STAT_EXP_MAX, "%d", ImGuiSliderFlags_AlwaysClamp);
                ImGui::SetWindowFontScale(1.0f);
                ImGui::PopStyleColor(5);
                ImGui::PopStyleVar(1);
            }
            if (v != b.custom) {
                b.custom = (uint16_t)v;
                changed = true;
            }
        } else {
            Text(sx, y + 5, StatExpBoundText(b, side, isMin), gFonts.small, Theme::dim);
        }
        return changed;
    }

    // returns the design y under its last control
    float StatExpPanel(float x, float y, float w, float h) {
        const float lx = x + 14;
        float ty = y + 12;
        Hint(lx, ty, w - 28, 38,
             Tr("Holds each Pokémon's Stat Exp (0-65535 per stat, Gen 2's EVs) between a Minimum and a Maximum.\n"
             "Vanilla leaves the game's own values. Not used in Free Battle."));
        ty += 42;
        struct Group {
            hu_se_side side;
            const char* title;
            const char* hint;
        };
        static const Group kGroups[2] = {
            { HU_SE_RENTAL, PORT_TR_NOOP("Rental Pokémon"),
              PORT_TR_NOOP("Your rentals: higher is easier.\nYour own Game Boy Pokémon keep theirs.") },
            { HU_SE_OPPONENT, PORT_TR_NOOP("Opponent Pokémon"),
              PORT_TR_NOOP("The COM trainers' Pokémon:\nhigher is harder.") },
        };
        for (const Group& g : kGroups) {
            hu_se_bounds b;
            Port_Enh_StatExpBounds(g.side, &b);
            Fit(lx, ty + 5, 152, Tr(g.title), gFonts.body);
            Hint(lx + 700, ty + 1, x + w - 14 - (lx + 700), 78, Tr(g.hint));
            const std::string base = g.side == HU_SE_RENTAL ? "rental" : "opponent";
            Fit(lx + 160, ty + 5, 66, Tr("Minimum"), gFonts.small, Theme::dim);
            const bool minChanged = StatExpBoundControl((base + "-min").c_str(), b.min, g.side, true, lx + 230, ty);
            Fit(lx + 160, ty + 45, 66, Tr("Maximum"), gFonts.small, Theme::dim);
            const bool maxChanged = StatExpBoundControl((base + "-max").c_str(), b.max, g.side, false, lx + 230, ty + 40);
            if (minChanged || maxChanged) {
                hu_se_bounds_fix(&b, g.side, minChanged);
                Port_Enh_SetStatExpBounds(g.side, &b);
            }
            ty += 90;
        }
        if (Button(Tr("All Vanilla"), lx, ty, 120, 26)) {
            const hu_se_bounds v = hu_se_bounds_vanilla();
            Port_Enh_SetStatExpBounds(HU_SE_RENTAL, &v);
            Port_Enh_SetStatExpBounds(HU_SE_OPPONENT, &v);
        }
        return ty + 26 + 12;
    }

    // Asked once before the infinite continues glitch fix is turned off (INFINITE_COUNTINUE_GLITCH_FIX.md's text);
    // Yes turns it off and is remembered (gEnhancements.ContinueGlitchWarned), No leaves it on.
    void ContinueGlitchWarning(float x, float y, float w, float h) {
        const float lx = x + 24;
        float ty = y + 18;
        ty += Hint(lx, ty, w - 48, 190,
                   Tr("The continue system is one of the most memorable things in the Stadium games. It gives a tangible reward for "
                      "superior play through risk management and hedging so that players optimize for completing a stadium battle "
                      "without having any of their Pokémon faint. The existence of this glitch undermines this critical feature of "
                      "the game and was clearly an oversight by the developers. We strongly encourage you to engage with the "
                      "continue system and bet that you will find it a joy to work with that allows for greater player expression."),
                   Theme::text);
        ty += 16;
        Fit(lx, ty, w - 48, Tr("Are you sure you want to re-enable the infinite continues glitch?"), gFonts.body);
        ty += 40;
        if (Button(Tr("Yes"), lx, ty, 94, 28)) {
            CVarSetInteger("gEnhancements.ContinueGlitchWarned", 1);
            Port_Enh_SetContinueGlitchFixEnabled(0); // (saves the CVars)
            mContinueWarning = false;
        }
        if (Button(Tr("No"), lx + 104, ty, 94, 28)) {
            mContinueWarning = false;
        }
    }

    // ---- Save editor (Debug): Stadium 2's progress record in the active save (save_editor/stadium2_progress.h), the
    // fields the debug ROM's Back Up Editor sets. Edits are kept in the panel until Save writes them (the previous file
    // goes to <save>.backups). Shown in place of the player cards.
    Port::Stadium2Save::File mSaveFile;
    Port::Stadium2Save::Progress mSaveEdit, mSaveLoaded;
    bool mSaveEditorLoaded = false, mSaveEditorOk = false, mSaveEditorTestOpened = false;
    std::string mSaveEditorStatus;
    bool mSaveEditorSaved = false; // the status says the save was written (green)
    void LoadSaveEditor() {
        std::string error;
        mSaveEditorOk = mSaveFile.Load(mState->save, &error);
        mSaveEditorLoaded = true;
        mSaveEditorSaved = false;
        if (mSaveEditorOk) {
            mSaveEdit = mSaveLoaded = mSaveFile.Get();
            mSaveEditorStatus = mSaveFile.HadRecord() ? "" : Tr("No progress yet in this save: you start from a new game's.");
        } else {
            mSaveEditorStatus = error;
        }
    }
    static bool SameProgress(const Port::Stadium2Save::Progress& a, const Port::Stadium2Save::Progress& b) {
        if (a.round2 != b.round2 || a.stages != b.stages) return false;
        for (int i = 0; i < 2; i++) {
            const auto &x = a.rounds[i], &y = b.rounds[i];
            if (x.johto != y.johto || x.kanto != y.kanto || x.elite4 != y.elite4 || x.littleCup != y.littleCup ||
                x.pokeCup != y.pokeCup || x.challengeCup != y.challengeCup || x.primeCup != y.primeCup ||
                x.rivalDefeated != y.rivalDefeated || x.rivalArrives != y.rivalArrives || x.castleIntros != y.castleIntros ||
                x.glcCup != y.glcCup) {
                return false;
            }
        }
        return true;
    }
    // a hexadecimal value field; true when it changed
    bool HexField(const char* id, uint16_t* v, float x, float y, float w) {
        ImGui::SetCursorScreenPos(P(x, y));
        ImGui::SetNextItemWidth(w * mScale);
        if (gFonts.body != nullptr) ImGui::PushFont(gFonts.body);
        ImGui::SetWindowFontScale(mScale);
        const bool changed = ImGui::InputScalar(id, ImGuiDataType_U16, v, nullptr, nullptr, "%04X",
                                                ImGuiInputTextFlags_CharsHexadecimal);
        ImGui::SetWindowFontScale(1.0f);
        if (gFonts.body != nullptr) ImGui::PopFont();
        NavItem();
        return changed;
    }
    void SaveEditorRound(int i, float x, float y, float w) {
        using namespace Port::Stadium2Save;
        Round& r = mSaveEdit.rounds[i];
        Section(x, y, w, i == 0 ? Tr("ROUND 1") : Tr("ROUND 2"));
        float ry = y + 28;
        const std::string n = std::to_string(i);
        // castle rooms: the value as bits (the Back Up Editor sets them all at once)
        struct Castle {
            const char* label;
            uint16_t* value;
            uint16_t all;
            const char* hint;
        };
        const Round full = ClearedRound();
        const Castle castles[] = {
            { PORT_TR_NOOP("Castle: Johto"), &r.johto, full.johto, PORT_TR_NOOP("GYM LEADER-JYOTO: one bit per Johto castle room beaten (bit 8 opens the Elite Four)") },
            { PORT_TR_NOOP("Castle: Kanto"), &r.kanto, full.kanto, PORT_TR_NOOP("GYM LEADER-KANTO: one bit per Kanto castle room beaten") },
            { PORT_TR_NOOP("Elite Four"), &r.elite4, full.elite4, PORT_TR_NOOP("ELITE FOUR: one bit per Elite Four battle won") },
        };
        for (const Castle& c : castles) {
            Fit(x, ry + 4, 122, Tr(c.label), gFonts.body);
            ImGui::SetCursorScreenPos(P(x, ry));
            ImGui::InvisibleButton((std::string(c.label) + "##tip" + n).c_str(), ImVec2(120 * mScale, 26 * mScale));
            if (ImGui::IsItemHovered()) Tip(Tr(c.hint));
            HexField(("##" + std::string(c.label) + n).c_str(), c.value, x + 126, ry, 70);
            if (Button(TrC("castle", "All"), x + 204, ry, 46, 26)) *c.value = c.all;
            if (Button(TrC("castle", "None"), x + 256, ry, 52, 26)) *c.value = 0;
            ry += 32;
        }
        // cups: four bits each, as the Back Up Editor sets them
        struct Cup {
            const char* label;
            uint8_t* value;
        };
        const Cup cups[] = { { PORT_TR_NOOP("Little Cup"), &r.littleCup }, { PORT_TR_NOOP("Poké Cup"), &r.pokeCup },
                             { PORT_TR_NOOP("Prime Cup"), &r.primeCup }, { PORT_TR_NOOP("Challenge Cup"), &r.challengeCup } };
        for (int c = 0; c < 4; c++) {
            const float cx = x + (c % 2) * (w / 2), cy = ry + (c / 2) * 30;
            Fit(cx, cy + 5, 78, Tr(cups[c].label), gFonts.small);
            // Little Cup and Prime Cup have one division: the game checks only bit 0 (Save_IsRivalUnlocked)
            const int divisions = (cups[c].value == &r.littleCup || cups[c].value == &r.primeCup) ? 1 : 4;
            for (int b = 0; b < divisions; b++) {
                bool on = (*cups[c].value >> b) & 1;
                if (Check(("##cup" + n + std::to_string(c) + std::to_string(b)).c_str(), &on, cx + 80 + b * 19, cy)) {
                    *cups[c].value = (uint8_t)(on ? (*cups[c].value | (1 << b)) : (*cups[c].value & ~(1 << b)));
                }
                if (ImGui::IsItemHovered()) {
                    if (divisions == 1) Tip(TrF("{0}: cleared (one division)", Tr(cups[c].label)));
                    else Tip(TrF("{0}: cleared bit {1}, one per division", Tr(cups[c].label), b));
                }
            }
        }
        ry += 64;
        bool defeated = r.rivalDefeated != 0, arrives = r.rivalArrives != 0, intros = r.castleIntros != 0;
        if (Check(Tr("Rival defeated"), &defeated, x, ry, 132)) r.rivalDefeated = defeated ? 1 : 0;
        if (Check(Tr("Rival waiting"), &arrives, x + 136, ry, w - 136)) r.rivalArrives = arrives ? 1 : 0;
        if (ImGui::IsItemHovered()) Tip(Tr("RIVAL ARRIVES: the Rival waits in White City"));
        ry += 28;
        if (Check(Tr("Intros seen"), &intros, x, ry, 114)) r.castleIntros = intros ? 0xFF : 0;
        if (ImGui::IsItemHovered()) Tip(Tr("GYMLEADER-DEMO: the castle's Team Rocket and Elite Four intros are skipped"));
        // the castle's Cup format (Continues in the Gym Leader Castle = Cup): its own progress, beside the save; shown
        // only while that format is chosen (the castle's Off / On formats use the save's own progress above)
        if (CVarGetInteger("gEnhancements.GlcContinues", 1) == 2) {
        Fit(x + 118, ry + 5, 68, Tr("Cup format"), gFonts.small);
        ImGui::SetCursorScreenPos(P(x + 118, ry));
        ImGui::InvisibleButton(("Cup format##tip" + n).c_str(), ImVec2(66 * mScale, 26 * mScale));
        if (ImGui::IsItemHovered()) {
            Tip(TrF("Continues in the Gym Leader Castle = Cup: the cups cleared in this round (kept in {0}.glccup).\n"
                    "The castle's scenes up to there count as seen. In the Cup format the Rival and Round 2 "
                    "come only after all 5.", FileName(mState->save)));
        }
        const int cupsNow = GlcCupCount(r.glcCup);
        const int cupsPick = Choice(("cups" + n).c_str(), { "0", "1", "2", "3", "4", "5" }, cupsNow, x + 188, ry, 18);
        if (cupsPick >= 0 && cupsPick != cupsNow) r.glcCup = GlcCupProgress(cupsPick);
        }
        ry += 34;
        if (Button(Tr("Clear the round"), x, ry, 130, 26)) {
            const uint8_t defeatedNow = r.rivalDefeated;
            r = full;
            r.rivalDefeated = defeatedNow;
            r.glcCup = GlcCupProgress(5);
        }
        if (ImGui::IsItemHovered()) Tip(Tr("Every castle room and cup cleared; the Rival comes on the next White City visit"));
        if (Button(Tr("Rival waiting"), x + 136, ry, 116, 26)) {
            r = full;
            r.rivalArrives = 1;
            r.rivalDefeated = 0;
            r.glcCup = GlcCupProgress(5);
        }
        if (Button(Tr("Reset"), x + 258, ry, 56, 26)) r = Round{};
    }
    void SaveEditorPanel(float x, float y, float w, float h) {
        using namespace Port::Stadium2Save;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(P(x, y), P(x + w, y + h), Hex(Theme::card), 8 * mScale);
        dl->AddRect(P(x, y), P(x + w, y + h), Hex(Theme::cardBorder), 8 * mScale);
        PanelTitle(x, y, x + w - 308, Tr("SAVE EDITOR"), TrF("Progress in {0} (the debug ROM's Back Up Editor fields)", FileName(mState->save)));
        if (!mSaveEditorLoaded) LoadSaveEditor();
        const bool dirty = mSaveEditorOk && !SameProgress(mSaveEdit, mSaveLoaded);
        ImGui::BeginDisabled(!dirty);
        if (Button(Tr("Revert"), x + w - 308, y + 9, 94, 26)) {
            mSaveEdit = mSaveLoaded;
            mSaveEditorStatus.clear();
        }
        if (Button(TrC("verb", "Save"), x + w - 208, y + 9, 94, 26)) {
            std::string error;
            mSaveFile.Set(mSaveEdit);
            if (mSaveFile.Save(mState->save, &error)) {
                mSaveLoaded = mSaveEdit;
                mSaveEditorStatus = TrF("Saved. The previous save is kept in {0}.backups.", FileName(mState->save));
                mSaveEditorSaved = true;
            } else {
                mSaveEditorStatus = error;
                mSaveEditorSaved = false;
            }
        }
        ImGui::EndDisabled();
        if (Button(Tr("Done"), x + w - 108, y + 9, 94, 26)) {
            mSaveEditor = false;
            mSaveEditorLoaded = false;
        }
        dl->AddRectFilled(P(x, y + 44), P(x + w, y + 45), Hex(Theme::cardBorder));
        if (!mSaveEditorOk) {
            Paragraph(x + 14, y + 60, w - 28, mSaveEditorStatus, gFonts.body, Theme::red);
            return;
        }
        const float colW = (w - 28 - 2 * 24) / 3;
        SaveEditorRound(0, x + 14, y + 56, colW);
        SaveEditorRound(1, x + 14 + colW + 24, y + 56, colW);

        // the save as a whole: the round switch and the Free Battle stages
        const float gx = x + 14 + 2 * (colW + 24);
        Section(gx, y + 56, colW, Tr("WHOLE SAVE"));
        float gy = y + 84;
        Fit(gx, gy + 4, 112, Tr("Round played"), gFonts.body);
        const int round = Choice("round", { Tr("Round 1"), Tr("Round 2") }, mSaveEdit.round2 ? 1 : 0, gx + 120, gy, 84);
        if (round >= 0) mSaveEdit.round2 = round == 1;
        gy += 40;
        int stages = 0;
        for (int b = 0; b < 30; b++) stages += (mSaveEdit.stages >> b) & 1;
        Fit(gx, gy + 4, colW, TrF("Free Battle stages: {0} of 30", stages), gFonts.body);
        gy += 30;
        if (Button(Tr("All stages"), gx, gy, 110, 26)) mSaveEdit.stages = kAllStages;
        if (Button(Tr("As loaded"), gx + 116, gy, 100, 26)) mSaveEdit.stages = mSaveLoaded.stages;
        gy += 44;
        Paragraph(gx, gy, colW, Tr("Close the game before editing: the game writes the save itself. The values are the "
                                "game's own bits; All sets what the Back Up Editor sets."), gFonts.small, Theme::dim);
        if (!mSaveEditorStatus.empty()) {
            Paragraph(x + 14, y + h - 30, w - 28, mSaveEditorStatus, gFonts.small,
                      mSaveEditorSaved ? Theme::green : Theme::dim);
        } else if (dirty) {
            Text(x + 14, y + h - 30, Tr("Not saved yet."), gFonts.small, Theme::dim);
        }
    }

    // Cheats (cheats.h, as in Stadion and Plethron): battle cheats ticked per player, GameShark codes per Transfer Pak.
    // All off by default; kept as port settings (gCheats.*), never in the N64 save. Shown in place of the player cards.
    void CheatsPanel(float x, float y, float w, float h) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(P(x, y), P(x + w, y + h), Hex(Theme::card), 8 * mScale);
        dl->AddRect(P(x, y), P(x + w, y + h), Hex(Theme::cardBorder), 8 * mScale);
        PanelTitle(x, y, x + w - 208, Tr("CHEATS"), Tr("All off unless ticked. Kept for the next start; never written to the N64 save."));
        if (!mCheatsLoaded) {
            for (int p = 0; p < 4; p++) {
                const char* codes = CVarGetString(Port::GbCheatKey(p).c_str(), "");
                snprintf(mGbCodes[p].data(), mGbCodes[p].size(), "%s", codes != nullptr ? codes : "");
            }
            mCheatsLoaded = true;
        }
        bool changed = false;
        if (Button(Tr("All off"), x + w - 208, y + 9, 94, 26)) {
            Port::ClearCheats();
            for (auto& codes : mGbCodes) codes[0] = '\0';
            changed = true;
        }
        if (Button(Tr("Done"), x + w - 108, y + 9, 94, 26)) {
            mCheats = false;
            mCheatsLoaded = false;
        }
        dl->AddRectFilled(P(x, y + 44), P(x + w, y + 45), Hex(Theme::cardBorder));

        // battle cheats (left): one row per cheat, a box per player
        const float lx = x + 14, cx = x + 268;
        Fit(lx, y + 56, cx - lx - 8, Tr("Stadium 2 battles"), gFonts.body);
        for (int p = 0; p < 4; p++) {
            Text(cx + p * 44 + 2, y + 58, std::to_string(p + 1) + "P", gFonts.small, Theme::dim);
        }
        float ry = y + 80;
        for (int c = 0; c < PORT_CHEAT_COUNT; c++) {
            const Port::CheatInfo& info = Port::Cheat(c);
            const std::string key = std::string("gCheats.") + info.key;
            Fit(lx, ry + 4, cx - lx - 8, Tr(info.label), gFonts.body);
            ImGui::SetCursorScreenPos(P(lx, ry));
            ImGui::InvisibleButton((key + "##tip").c_str(), ImVec2(240 * mScale, 26 * mScale));
            if (ImGui::IsItemHovered()) Tip(Tr(info.hint));
            int mask = CVarGetInteger(key.c_str(), 0);
            for (int p = 0; p < 4; p++) {
                bool on = (mask >> p) & 1;
                const std::string id = "##" + key + std::to_string(p);
                if (Check(id.c_str(), &on, cx + p * 44, ry)) {
                    mask = on ? (mask | (1 << p)) : (mask & ~(1 << p));
                    if (mask != 0) CVarSetInteger(key.c_str(), mask);
                    else CVarClear(key.c_str());
                    changed = true;
                }
                if (ImGui::IsItemHovered()) Tip(TrF("{0} for player {1}", Tr(info.label), p + 1));
            }
            ry += 28;
        }
        Fit(lx, ry + 6, 480, Tr("Players by controller port. The COM never gets them."), gFonts.small, Theme::dim);

        // Game Boy cheats (right): GameShark codes per Transfer Pak
        const float gx = x + 520, gw = w - 520 - 14;
        dl->AddRectFilled(P(gx - 14, y + 52), P(gx - 13, y + h - 12), Hex(Theme::cardBorder));
        Fit(gx, y + 56, gw, Tr("Game Boy (GameShark codes)"), gFonts.body);
        float gy = y + 82;
        for (int p = 0; p < 4; p++) {
            std::vector<std::string> errors;
            const auto codes = Port::ParseGbCheats(mGbCodes[p].data(), &errors);
            Fit(gx, gy + 4, 52, TrF("Pak {0}", p + 1), gFonts.body);
            ImGui::SetCursorScreenPos(P(gx + 56, gy));
            ImGui::SetNextItemWidth((gw - 56) * mScale);
            if (gFonts.body != nullptr) ImGui::PushFont(gFonts.body);
            ImGui::SetWindowFontScale(mScale);
            const std::string id = "##gbcodes" + std::to_string(p);
            if (ImGui::InputTextWithHint(id.c_str(), Tr("01VVLLHH codes, separated by spaces"), mGbCodes[p].data(), mGbCodes[p].size(),
                                         ImGuiInputTextFlags_CharsUppercase)) {
                if (mGbCodes[p][0] != '\0') CVarSetString(Port::GbCheatKey(p).c_str(), mGbCodes[p].data());
                else CVarClear(Port::GbCheatKey(p).c_str());
                changed = true;
            }
            ImGui::SetWindowFontScale(1.0f);
            if (gFonts.body != nullptr) ImGui::PopFont();
            NavItem();
            std::string status;
            uint32_t color = Theme::dim;
            if (!errors.empty()) {
                status = TrF("Not used: {0}. Codes are 01VVLLHH, address C000-DFFF.",
                             errors[0] + (errors.size() > 1 ? " (+" + std::to_string(errors.size() - 1) + ")" : ""));
                color = Theme::red;
            } else if (!codes.empty()) {
                status = codes.size() == 1 ? TrF("1 code for the cartridge in Transfer Pak {0}", p + 1)
                                           : TrF("{0} codes for the cartridge in Transfer Pak {1}", codes.size(), p + 1);
            }
            if (!status.empty()) Fit(gx + 56, gy + 30, gw - 56, status, gFonts.small, color);
            gy += 52;
        }
        Hint(gx, gy + 2, gw, y + h - 6 - gy,
             Tr("Written to the Game Boy's work RAM every frame while the GB Tower runs that cartridge. If you save in the "
                "Game Boy game, what they changed (money, items, badges...) is kept in its cartridge save."),
             Theme::red);
        if (changed) CVarSave();
    }

#if !defined(__ANDROID__)
    // What speaks the replaced lines and mods' lines. Opened from the Sound page, in its place
    void AnnouncerPanel(float x, float y, float w, float h) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(P(x, y), P(x + w, y + h), Hex(Theme::card), 8 * mScale);
        dl->AddRect(P(x, y), P(x + w, y + h), Hex(Theme::cardBorder), 8 * mScale);
        PanelTitle(x, y, x + w - 108, Tr("ANNOUNCER VOICE"), Tr("Says every line when the original announcer is replaced, and the lines of mods."));
        if (Button(Tr("Done"), x + w - 108, y + 9, 94, 26)) mAnnouncer = false;
        dl->AddRectFilled(P(x, y + 44), P(x + w, y + 45), Hex(Theme::cardBorder));
        bool changed = false;
        if (!mAnnouncerRead) {
            mAnnouncerRead = true;
            mAnnouncerFiles = mAnnouncerFilesSeen = CVarGetString("gAnnouncer.Files", "");
            mAnnouncerCount = (int)Port::AnnouncerFiles(fs::u8path(mAnnouncerFiles)).size();
            snprintf(mVoiceId.data(), mVoiceId.size(), "%s", CVarGetString("gAnnouncer.ElevenLabsVoice", ""));
            mHasKey = !Port::ElevenLabsKey().empty();
        }
        if (mAnnouncerFiles != mAnnouncerFilesSeen) { // a folder was just picked
            mAnnouncerFilesSeen = mAnnouncerFiles;
            mAnnouncerCount = (int)Port::AnnouncerFiles(fs::u8path(mAnnouncerFiles)).size();
            CVarSetString("gAnnouncer.Files", mAnnouncerFiles.c_str());
            changed = true;
        }
        mGameLanguage = GameLanguage(*mState);
        const float lx = x + 14, cx = x + 150, tw = w - 28;
        const int engine = std::clamp(CVarGetInteger("gAnnouncer.Engine", Port::kAnnouncerSystem), 0, 2);
        Fit(lx, y + 65, cx - lx - 8, Tr("Voice"), gFonts.body);
        const int c = Choice("announcer-voice", { Tr("Computer"), Tr("Recordings"), "ElevenLabs" }, engine, cx, y + 60, 120);
        if (c >= 0) {
            CVarSetInteger("gAnnouncer.Engine", c);
            changed = true;
        }
        const auto field = [&](const char* id, const char* hint, std::array<char, 128>& text, ImGuiInputTextFlags flags, float fy) {
            ImGui::SetCursorScreenPos(P(cx, fy));
            ImGui::SetNextItemWidth(372 * mScale);
            if (gFonts.body != nullptr) ImGui::PushFont(gFonts.body);
            ImGui::SetWindowFontScale(mScale);
            const bool edited = ImGui::InputTextWithHint(id, hint, text.data(), text.size(), flags);
            ImGui::SetWindowFontScale(1.0f);
            if (gFonts.body != nullptr) ImGui::PopFont();
            NavItem();
            return edited;
        };
        bool ready = true;
        float ry = y + 98;
        const Port::AnnouncerRecordingsState recordings = Port::AnnouncerRecordingsStateNow();
        std::string warning;
        if (engine == Port::kAnnouncerSystem) {
            Hint(lx, ry, tw, 60, Tr("Your computer's own speech engine. Free, and needs no internet."), Theme::dim);
        } else if (engine == Port::kAnnouncerFiles) {
            Fit(lx, ry + 5, cx - lx - 8, Tr("Folder"), gFonts.body);
            if (Button((std::string(Tr("Change")) + "##announcer-files").c_str(), cx, ry, 120, 26)) PickFolder(&mAnnouncerFiles);
            Fit(cx + 134, ry + 6, x + w - 14 - cx - 134, mAnnouncerFiles, gFonts.small);
            ready = mAnnouncerCount > 0;
            Fit(lx, ry + 38, tw, TrF("Recordings found: {0}. Lines without one keep the original.", mAnnouncerCount), gFonts.small,
                ready || mAnnouncerFiles.empty() ? Theme::dim : Theme::red);
            Hint(lx, ry + 58, tw, 60, Tr("A folder of .wav files, each named by its line's number, such as 3158.wav. The numbers are in docs/USAGE.md."), Theme::dim);
        } else {
            Fit(lx, ry + 5, cx - lx - 8, Tr("API key"), gFonts.body);
            if (field("##elevenlabs-key", mHasKey ? Tr("Saved. Type to replace it.") : Tr("Paste your key"), mKey, ImGuiInputTextFlags_Password, ry)) mKeyEdited = true;
            if (mKeyEdited && !ImGui::IsItemActive()) {
                Port::SetElevenLabsKey(mKey.data());
                mHasKey = !Port::ElevenLabsKey().empty();
                mKey.fill(0);
                mKeyEdited = false;
            }
            if (mHasKey && Button(Tr("Forget"), cx + 382, ry, 90, 26)) {
                Port::SetElevenLabsKey("");
                mHasKey = false;
            }
            ry += 32;
            Fit(lx, ry + 5, cx - lx - 8, Tr("Voice ID"), gFonts.body);
            if (field("##elevenlabs-voice", Tr("From the voice's page on elevenlabs.io"), mVoiceId, 0, ry)) {
                std::string id = mVoiceId.data();
                std::erase_if(id, [](unsigned char ch) { return ch >= 0x80 || !isalnum(ch); });
                CVarSetString("gAnnouncer.ElevenLabsVoice", id.c_str());
                changed = true;
            }
            ready = mHasKey && CVarGetString("gAnnouncer.ElevenLabsVoice", "")[0] != '\0';
            ry += 32;
            Fit(lx, ry + 5, cx - lx - 8, Tr("Method"), gFonts.body);
            const bool voiceToVoice = CVarGetInteger("gAnnouncer.ElevenLabsFrom", 0) != 0;
            if (const int from = Choice("elevenlabs-from", { Tr("Text to voice"), Tr("Voice to voice") }, voiceToVoice ? 1 : 0, cx, ry, 184); from >= 0) {
                CVarSetInteger("gAnnouncer.ElevenLabsFrom", from);
                changed = true;
            }
            FindRecordings();
            if (voiceToVoice && recordings == Port::kRecordingsNone) {
                const std::string language = NativeLanguageName(mGameLanguage);
                if (mGameLanguage == "en") {
                    warning = Tr("Voice to voice needs the original recordings: choose the game's ROM first.");
                    ready = false;
                } else if (mGameLanguage == "pt" || mGameLanguage == "ko") { // (Stadium 2 was never released in these)
                    warning = TrF("The original announcer never spoke this language ({0}), so ElevenLabs reads the text aloud instead.", language);
                } else {
                    warning = TrF("No original recordings for the game's language ({0}): they need that Stadium 2 ROM next to the US one. Until then ElevenLabs reads the text aloud.", language);
                }
            }
            if (recordings == Port::kRecordingsLoading) ready = false;
            Hint(lx, ry + 32, tw, 40,
                 std::string(Tr("Uses credits of your own ElevenLabs account, once for each voice and language. The key is saved only on this computer.")) +
                     (recordings == Port::kRecordingsReady ? std::string(" ") + Tr("Voice to voice follows the original recordings, which are sent to ElevenLabs.") : ""),
                 Theme::red);
        }

        AnnouncerGenerate(lx, y + 230, cx, x + w - 14, engine, ready, recordings, warning);

        // one line, to hear the voice or what is wrong with it
        const float by = y + h - 40;
        dl->AddRectFilled(P(x, by - 8), P(x + w, by - 7), Hex(Theme::cardBorder));
        std::string error;
        const Port::AnnouncerTry state = Port::AnnouncerTryState(&error);
        if (ready && state != Port::kAnnouncerTryBusy && Button(Tr("Listen"), lx, by, 90, 28)) Port::TryAnnouncerVoice(mGameLanguage);
        if (state == Port::kAnnouncerTryBusy) Fit(lx + 104, by + 7, w - 132, Tr("One moment..."), gFonts.small, Theme::dim);
        if (state == Port::kAnnouncerTryFailed) Fit(lx + 104, by + 7, w - 132, TrF("It did not work: {0}", error), gFonts.small, Theme::red);
        if (changed) {
            Port::StopAnnouncerLines(); // (they were for the voice before)
            mLinesCounted = false;
            CVarSave();
        }
    }

    // Three digits that count, in groups the way the launcher's language writes them: 45711 is 45,700
    static std::string Approximate(int value) {
        int step = 1;
        while (value / step >= 1000) step *= 10;
        std::string digits = std::to_string((value + step / 2) / step * step);
        const std::string language = Port::LauncherLanguage();
        const char* group = language == "fr" ? "\u00A0" : language == "de" || language == "it" || language == "pt" ? "." : ",";
        for (int at = (int)digits.size() - 3; at > 0; at -= 3) digits.insert((size_t)at, group);
        return digits;
    }

    // Has the original announcer read from the ROM that speaks the game's language, if the player has it
    void FindRecordings() {
        const std::array<std::string, 3> of{ mGameLanguage, mState->rom, mState->languageRom };
        if (of == mRecordingsOf) return;
        mRecordingsOf = of;
        std::string rom = mGameLanguage == "en" ? mState->rom : LanguageRomCode(mState->languageRom) == mGameLanguage ? mState->languageRom : "";
        if (rom.empty()) {
            for (const auto& [code, path] : Port::FindLanguageRomsBeside(mState->rom)) {
                if (code == mGameLanguage) rom = path;
            }
        }
        Port::SetAnnouncerRecordings(mGameLanguage, rom);
    }

    // Making the lines before the game starts: the game's, and those of mods
    // The download of Showdown's simulator, as long as it is missing (simulator_setup.h). Whether there was a row to draw
    bool SimulatorRow(float x, float y, float cx, float right) {
        SimulatorSetupStatus status;
        Port_SimulatorSetup_Status(&status);
        if (status.state != SIMULATOR_SETUP_RUNNING && !Port_SimulatorSetup_Needed()) return false;
        Fit(x, y + 5, cx - x - 8, Tr("Showdown's simulator"), gFonts.body);
        std::string text;
        if (status.state == SIMULATOR_SETUP_RUNNING) {
            if (Button((std::string(Tr("Cancel")) + "##simulator").c_str(), cx, y, 120, 26)) Port_SimulatorSetup_Cancel();
            text = TrF("Setting it up: step {0} of {1}...", status.step + 1, (int)SIMULATOR_STEPS) + " " + Tr("You can start playing meanwhile.");
        } else {
            if (Button((std::string(Tr("Download")) + "##simulator").c_str(), cx, y, 120, 26)) Port_SimulatorSetup_Begin();
            text = status.state == SIMULATOR_SETUP_FAILED
                       ? TrF("It could not be set up: {0}", status.error)
                       : TrF("Decides these battles and is not here yet. About {0} MB, from github.com/bike-noonwood and nodejs.org.",
                             Port_SimulatorSetup_DownloadMegabytes());
        }
        Hint(cx + 134, y + 1, right - cx - 134, 34, text, status.state == SIMULATOR_SETUP_FAILED ? Theme::red : Theme::dim);
        return true;
    }

    void AnnouncerGenerate(float x, float y, float cx, float right, int engine, bool ready, Port::AnnouncerRecordingsState recordings,
                           const std::string& warning) {
        const Port::AnnouncerProgress progress = Port::AnnouncerLinesProgress();
        const bool replace = CVarGetInteger("gAnnouncer.ReplaceAll", 0) != 0;
        if (!mLinesCounted || mLinesLanguage != mGameLanguage || mLinesRunning != progress.running || mLinesReplace != replace || mLinesRecordings != recordings) {
            mModLines = Mods::AnnouncerLines();
            mGameCount = Port::CountAnnouncerLines(nullptr, mGameLanguage);
            mModCount = Port::CountAnnouncerLines(&mModLines, mGameLanguage);
            mLinesCounted = true;
            mLinesLanguage = mGameLanguage;
            mLinesRunning = progress.running;
            mLinesReplace = replace;
            mLinesRecordings = recordings;
        }
        const auto row = [&](const char* name, const char* id, const std::vector<Port::AnnouncerModLine>* mods,
                             const Port::AnnouncerCount& count, float ry) {
            Fit(x, ry + 5, cx - x - 8, name, gFonts.body);
            if (count.total == 0) {
                Fit(cx, ry + 6, right - cx, Tr("No mod has lines to make."), gFonts.small, Theme::dim);
                return;
            }
            std::string status = TrF("{0} of {1} ready", count.ready, count.total);
            if (count.ready < count.total && engine == Port::kAnnouncerElevenLabs) {
                // the chosen method's cost, and the other's to compare
                const bool both = count.credits[1] != 0, recordings = both && CVarGetInteger("gAnnouncer.ElevenLabsFrom", 0) != 0;
                std::string cost = TrF("~{0} credits", Approximate(count.credits[recordings]));
                if (both) cost += " (" + TrF("{0}: ~{1}", recordings ? Tr("Text to voice") : Tr("Voice to voice"), Approximate(count.credits[!recordings])) + ")";
                status = cost + ". " + status;
            }
            const bool can = ready && !progress.running && count.ready < count.total;
            if (can && Button((std::string(Tr("Generate")) + "##" + id).c_str(), cx, ry, 120, 26)) {
                mGeneratingMods = mods != nullptr;
                Port::GenerateAnnouncerLines(mods, mGameLanguage);
            }
            if (progress.running && mGeneratingMods == (mods != nullptr)) {
                if (Button((std::string(Tr("Stop")) + "##" + id).c_str(), cx, ry, 120, 26)) Port::StopAnnouncerLines();
                status = TrF("Making line {0} of {1}...", std::min(progress.done + 1, progress.total), progress.total) + " " +
                         Tr("You can start playing: the rest is made meanwhile.");
            }
            Fit(cx + 134, ry + 6, right - cx - 134, status, gFonts.small, Theme::dim);
        };
        if (engine != Port::kAnnouncerFiles) row(Tr("Game lines"), "game-lines", nullptr, mGameCount, y);
        row(Tr("Mod lines"), "mod-lines", &mModLines, mModCount, y + 30);
        if (!progress.running && !progress.error.empty()) {
            Fit(x, y + 60, right - x, TrF("Not every line could be made: {0}", progress.error), gFonts.small, Theme::red);
        } else if (!warning.empty()) {
            Hint(x, y + 60, right - x, 28, warning, Theme::red);
        } else if (!replace) {
            Fit(x, y + 60, right - x, Tr("To hear the game lines, set Original announcer to Replace on the Sound page."), gFonts.small, Theme::dim);
        }
    }
#endif

    // < label >: steps through n choices, round at the ends; returns the new choice (`cur` when none was picked)
    int Stepper(const char* id, const std::string& label, int n, int cur, float x, float y, float w, float h, ImFont* font,
                float textH, uint32_t color = Theme::text) {
        int pick = cur;
        if (Button((std::string("<##") + id).c_str(), x, y, h, h, font)) pick = (cur + n - 1) % n;
        if (Button((std::string(">##") + id).c_str(), x + w - h, y, h, h, font)) pick = (cur + 1) % n;
        ImGui::GetWindowDrawList()->AddRectFilled(P(x + h + 6, y), P(x + w - h - 6, y + h), Hex(Theme::button), 5 * mScale);
        const float room = w - 2 * h - 24, tw = std::min(room, TextWidth(font, label));
        Fit(x + (w - tw) / 2, y + (h - textH) / 2, room, label, font, color);
        return pick;
    }

    // The announcer's language, apart from the text's (gPort.Announcer, which the game's Options > VOICE changes too):
    // "" follows the language ROM, else one of the languages whose ROM the game will find
    void AnnouncerLanguage(float lx, float sx, float y, float sw) {
        const State& s = *mState;
        const std::string languageCode = LanguageRomCode(s.languageRom);
        const std::string languageRom = languageCode.empty() ? "" : s.languageRom; // (the game leaves an unknown one out)
        const int frame = ImGui::GetFrameCount();
        if (frame > mAnnouncerFrame + 1 || mAnnouncerRoms != std::make_pair(s.rom, languageRom)) {
            mAnnouncerRoms = { s.rom, languageRom }; // (looked for when the panel opens, not every frame)
            mAnnouncerCodes = Port::AnnouncerLanguages(s.rom, languageRom);
        }
        mAnnouncerFrame = frame;
        std::vector<std::string> codes = { "" };
        codes.insert(codes.end(), mAnnouncerCodes.begin(), mAnnouncerCodes.end());
        const std::string chosen = CVarGetString("gPort.Announcer", "");
        auto at = std::find(codes.begin(), codes.end(), chosen);
        const bool missing = at == codes.end(); // its ROM was moved away: the game speaks English
        if (missing) at = codes.insert(codes.end(), chosen);
        const int cur = (int)(at - codes.begin());
        const std::string name = NativeLanguageName(!chosen.empty() ? chosen : languageCode.empty() ? "en" : languageCode);
        Fit(lx, y + 4, sx - lx - 8, Tr("Announcer language"), gFonts.body);
        const int pick = Stepper("announcer-language", chosen.empty() ? TrF("Automatic ({0})", name) : name, (int)codes.size(),
                                 cur, sx, y, sw, 26, gFonts.body, 16, missing ? Theme::red : Theme::text);
        if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && ImGui::IsMouseHoveringRect(P(lx, y), P(sx + sw, y + 26))) {
            Tip(missing ? Tr("The ROM with this announcer was not found: the game's announcer speaks English.")
                        : Tr("Automatic: the language ROM's announcer, else English. The other languages come from the Stadium 2 "
                             "ROMs next to the US ROM or the language ROM. The game's Options > VOICE changes it too."));
        }
        if (pick != cur) {
            CVarSetString("gPort.Announcer", codes[pick].c_str());
            CVarSave();
        }
    }
    std::vector<std::string> mAnnouncerCodes;                // the announcers found (Port::AnnouncerLanguages)
    std::pair<std::string, std::string> mAnnouncerRoms;      // for this US ROM and language ROM
    int mAnnouncerFrame = -2;                                // the last frame the row was drawn

    void SoundPanel(float x, float y, float w, float h) {
#if !defined(__ANDROID__)
        if (mAnnouncer) return AnnouncerPanel(x, y, w, h);
#endif
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(P(x, y), P(x + w, y + h), Hex(Theme::card), 8 * mScale);
        dl->AddRect(P(x, y), P(x + w, y + h), Hex(Theme::cardBorder), 8 * mScale);
        PanelTitle(x, y, x + w - 108, Tr("SOUND"), Tr("Changes apply at once and are kept for the next start."));
        if (Button(Tr("Done"), x + w - 108, y + 9, 94, 26)) {
            mSound = false;
        }
        dl->AddRectFilled(P(x, y + 44), P(x + w, y + 45), Hex(Theme::cardBorder));
        bool changed = false;

        // volumes (left column)
        const float lx = x + 14, sx = x + 150, sw = 250;
        float ry = y + 60;
        auto volume = [&](const char* name, const char* cvar, const char* hint) {
            Fit(lx, ry + 4, sx - lx - 8, name, gFonts.body);
            int v = std::clamp(CVarGetInteger(cvar, 100), 0, 100);
            ImGui::SetCursorScreenPos(P(sx, ry));
            ImGui::SetNextItemWidth(sw * mScale);
            ImGui::PushStyleColor(ImGuiCol_SliderGrab, HexV(0x4C7BD9));
            ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, HexV(0x6E95E6));
            const std::string id = std::string("##") + cvar;
            if (Handheld()) { // the D-pad cannot drag a slider: - and + in steps of 10
                ImGui::PopStyleColor(2);
                const auto set = [&](int nv) { nv = std::clamp(nv, 0, 100); if (nv != v) { CVarSetInteger(cvar, nv); changed = true; } };
                if (Button(("-" + id).c_str(), sx, ry, 34, 26)) set(v - 10);
                if (Button(("+" + id).c_str(), sx + sw - 34, ry, 34, 26)) set(v + 10);
                ImDrawList* d = ImGui::GetWindowDrawList();
                d->AddRectFilled(P(sx + 40, ry), P(sx + sw - 40, ry + 26), Hex(Theme::button), 5 * mScale);
                d->AddRectFilled(P(sx + 40, ry), P(sx + 40 + (sw - 80) * v / 100.0f, ry + 26), Hex(0x2C4C80), 5 * mScale);
                Text(sx + sw / 2 - 14, ry + 5, v == 0 ? Tr("off") : (std::to_string(v) + "%").c_str(), gFonts.body);
                ry += 34;
                return;
            }
            if (ImGui::SliderInt(id.c_str(), &v, 0, 100, v == 0 ? Tr("off") : "%d%%", ImGuiSliderFlags_AlwaysClamp)) {
                CVarSetInteger(cvar, v);
                changed = true;
            }
            ImGui::PopStyleColor(2);
            if (ImGui::IsItemHovered() && hint != nullptr) Tip(hint);
            ry += 34;
        };
        volume(Tr("Master"), "gSound.Master", Tr("All sound, the Game Boy included"));
        volume(Tr("Music"), "gSound.Music", Tr("The game's songs"));
        volume(Tr("Sound effects"), "gSound.Effects", Tr("Menus, moves and the other effects"));
        volume(Tr("Voices"), "gSound.Voices", Tr("Pokémon cries and the announcer"));
        volume(Tr("Game Boy"), "gSound.GameBoy", Tr("The Game Boy games in the GB Tower"));
        AnnouncerLanguage(lx, sx, ry, sw);
        ry += 34;

#if !defined(__ANDROID__)
        Fit(lx, ry + 4, sx - lx - 8, Tr("Announcer voice"), gFonts.body);
        const std::string voices[] = { Tr("Computer"), Tr("Recordings"), "ElevenLabs" };
        const std::string voice = voices[std::clamp(CVarGetInteger("gAnnouncer.Engine", Port::kAnnouncerSystem), 0, 2)];
        if (Button((voice + "...##announcer").c_str(), sx, ry, 160, 26)) mAnnouncer = true;
#endif

        // switches (right column)
        const float cx = x + 470, ox = x + 640;
        float oy = y + 60;
        auto option = [&](const char* name, const char* hint, const char* id, const std::vector<std::string>& labels,
                          int chosen, float bw) {
            Fit(cx, oy + 5, ox - cx - 8, name, gFonts.body);
            const int c = Choice(id, labels, chosen, ox, oy, bw);
            Hint(cx, oy + 30, x + w - 14 - cx, 40, hint);
            oy += 68;
            return c;
        };
        {
            const int c = option(Tr("Sound"), Tr("Off silences everything (the game runs as before)."), "snd-on", { Tr("On"), Tr("Off") },
                                 CVarGetInteger("gSound.On", 1) != 0 ? 0 : 1, 64);
            if (c >= 0) {
                CVarSetInteger("gSound.On", c == 0 ? 1 : 0);
                changed = true;
            }
        }
        {
            const int c = option(Tr("In the background"), Tr("Silent while another window is in front."), "snd-bg",
                                 { Tr("Play"), Tr("Mute") }, CVarGetInteger("gSound.MuteInBackground", 0) != 0 ? 1 : 0, 64);
            if (c >= 0) {
                CVarSetInteger("gSound.MuteInBackground", c);
                changed = true;
            }
        }
        {
            const int c = option(Tr("Sound delay"), Tr("Long helps when the sound crackles on a slow PC.\nApplies when the game starts."),
                                 "snd-delay", { Tr("Short"), Tr("Normal"), Tr("Long") }, std::array<int, 3>{ 1, 0, 2 }[std::clamp(
                                                                               CVarGetInteger("gSound.Delay", 0), 0, 2)],
                                 72);
            if (c >= 0) {
                CVarSetInteger("gSound.Delay", std::array<int, 3>{ 1, 0, 2 }[c]); // buttons: short, normal, long
                changed = true;
            }
        }
        {
            const int c = option(Tr("Original announcer"), Tr("Replace: the announcer voice says every line."), "snd-announcer",
                                 { Tr("Keep"), Tr("Replace") }, CVarGetInteger("gAnnouncer.ReplaceAll", 0) != 0 ? 1 : 0, 72);
            if (c >= 0) {
                CVarSetInteger("gAnnouncer.ReplaceAll", c); // (applied when the game starts: ApplyAnnouncerVoice)
                changed = true;
            }
        }

        // defaults
        const float by = y + h - 40;
        dl->AddRectFilled(P(x, by - 8), P(x + w, by - 7), Hex(Theme::cardBorder));
        if (Button(Tr("Defaults"), lx, by, 90, 28)) {
            for (const char* cvar : { "gSound.Master", "gSound.Music", "gSound.Effects", "gSound.Voices", "gSound.GameBoy" }) {
                CVarSetInteger(cvar, 100);
            }
            CVarSetInteger("gSound.On", 1);
            CVarSetInteger("gSound.MuteInBackground", 0);
            CVarSetInteger("gSound.Delay", 0);
            CVarSetInteger("gAnnouncer.ReplaceAll", 0);
            CVarSetInteger("gAnnouncer.Engine", Port::kAnnouncerSystem);
            CVarSetString("gPort.Announcer", "");
            changed = true;
        }
        Fit(lx + 104, by + 7, w - 132, Tr("Stereo or mono: the game's own Options menu."), gFonts.small, Theme::dim);
        if (changed) {
            Port::ApplySoundSettings();
            CVarSave();
        }
    }

    // Language: the game's text (and with a language ROM its announcer and signs): English (the US ROM), a European
    // ROM loaded beside it (the official script), or an AI translation of the US text (translation/en.csv)
    void LanguageButton(State& s, float x, float y) {
        Fit(x, y + 6, 48, Tr("Language"), gFonts.small, Theme::dim);
        const std::string code = LanguageRomCode(s.languageRom);
        const auto native = NativeLanguageName;
        std::string label = "English";
        if (!code.empty()) {
            label = TrF("{0} (ROM)", native(code));
        } else if (!s.languageRom.empty()) {
            label = Tr("Unknown ROM");
        } else if (HasAiTranslation(s.textLanguage)) {
            label = TrF("{0} (AI)", native(s.textLanguage));
        }
        label += "##language";
        if (Button(label.c_str(), x + 58, y, 150, 26)) {
            mRomsBeside = Port::FindLanguageRomsBeside(s.rom); // (looked for when the menu opens, not every frame)
            ImGui::OpenPopup("##language-menu");
        }
        if (ImGui::IsItemHovered()) {
            Tip(!s.languageRom.empty() && code.empty()
                    ? Tr("This ROM is not one the port knows: the game stays in English. Use the original Spanish, French, "
                         "German, Italian or Japanese Stadium 2 dump (.z64).")
                    : Tr("ROM: the official text, signs and announcer from that country's Stadium 2 ROM (the game still runs "
                         "from the US ROM; the menu lists those next to the US ROM). AI: an AI translation of the US text. "
                         "Sound > Announcer language picks the announcer apart from the text."));
        }
        if (!s.languageRom.empty() && code.empty()) {
            ImGui::GetWindowDrawList()->AddCircleFilled(P(x + 52, y + 13), 3 * mScale, Hex(Theme::red));
        }
        ImGui::SetNextWindowPos(P(x + 58, y - 4), ImGuiCond_Always, ImVec2(0, 1)); // (upward: the bar is at the bottom)
        if (ImGui::BeginPopup("##language-menu")) {
            // (the launcher brings its own window to the front every frame, Draw: the menu goes above it)
            ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
            ImGui::SetWindowFontScale(mScale);
            const bool english = s.languageRom.empty() && !HasAiTranslation(s.textLanguage);
            if (ImGui::MenuItem("English", nullptr, english)) {
                s.languageRom.clear();
                s.textLanguage.clear();
                mChanged = true;
            }
            ImGui::Separator();
            for (const char* c : { "es", "fr", "de", "it", "pt", "jp", "ko" }) {
                const bool on = s.languageRom.empty() && s.textLanguage == c;
                if (ImGui::MenuItem(TrF("{0} (AI translation)", native(c)).c_str(), nullptr, on)) {
                    s.languageRom.clear();
                    s.textLanguage = c;
                    mChanged = true;
                }
            }
            ImGui::Separator();
            // the language ROMs in the US ROM's folder, then any other file (the same choices the VOICE row offers)
            bool listed = false;
            for (const auto& [c, path] : mRomsBeside) {
                const bool on = !code.empty() && fs::u8path(s.languageRom) == fs::u8path(path);
                listed = listed || on;
                if (ImGui::MenuItem((TrF("{0} (ROM)", native(c)) + "##" + path).c_str(), nullptr, on)) {
                    s.languageRom = path;
                    mChanged = true;
                }
                if (ImGui::IsItemHovered()) {
                    Tip(path);
                }
            }
            const std::string romItem = code.empty() || listed ? std::string(Tr("Load a language ROM..."))
                                                               : TrF("{0} (ROM): change...", native(code));
            if (ImGui::MenuItem(romItem.c_str(), nullptr, !code.empty() && !listed)) {
                Pick(&s.languageRom, false, kRomFilter, 2);
            }
            ImGui::SetWindowFontScale(1.0f);
            ImGui::EndPopup();
        }
    }

    // The launcher's own language (the bottom bar's Language is the game's): the system's, or one of the eight
    void LauncherLanguageButton(State& s, float x, float y, float w, float h) {
        ImGui::BeginDisabled(mCapture >= 0);
        if (Button(TrF("Launcher: {0}", NativeLanguageName(Port::LauncherLanguage())).c_str(), x, y, w, h,
                   Handheld() ? gFonts.game : gFonts.body)) {
            ImGui::OpenPopup("##launcher-language");
        }
        if (ImGui::IsItemHovered()) Tip(Tr("The language of this launcher. The game's own is Language, beside the ROM."));
        ImGui::EndDisabled();
        ImGui::SetNextWindowPos(P(x, y + h + 4), ImGuiCond_Always);
        if (ImGui::BeginPopup("##launcher-language")) {
            ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow()); // (as LanguageButton's menu)
            ImGui::SetWindowFontScale(mScale);
            auto item = [&](const std::string& label, const std::string& code) {
                if (ImGui::MenuItem(label.c_str(), nullptr, s.launcherLanguage == code)) {
                    s.launcherLanguage = code;
                    ApplyLauncherLanguage(s);
                    mChanged = true;
                    mCheckFresh = false; // (Files & help's messages, in the new language)
                    mToolsStatus.clear();
                    mSetupResult.clear();
                }
            };
            const std::string system = Port::SystemLanguage();
            item(TrF("System ({0})", NativeLanguageName(system.empty() ? "en" : system)), "");
            ImGui::Separator();
            for (const char* code : hu_language_codes) item(NativeLanguageName(code), code);
            ImGui::SetWindowFontScale(1.0f);
            ImGui::EndPopup();
        }
    }
    // the same for the D-pad: < the language >, stepping through the system's and the eight
    void LauncherLanguageStepper(State& s, float x, float y, float w, float h) {
        std::vector<std::string> codes = { "" };
        codes.insert(codes.end(), std::begin(hu_language_codes), std::end(hu_language_codes));
        const int n = (int)codes.size();
        int cur = 0;
        for (int i = 0; i < n; i++) {
            if (codes[i] == s.launcherLanguage) cur = i;
        }
        const std::string name = NativeLanguageName(Port::LauncherLanguage());
        const int pick = Stepper("launcher-language", cur == 0 ? TrF("System ({0})", name) : name, n, cur, x, y, w, h,
                                 gFonts.game, 16);
        if (pick != cur) {
            s.launcherLanguage = codes[pick];
            ApplyLauncherLanguage(s);
            mChanged = true;
        }
    }

    std::vector<std::pair<std::string, std::string>> mRomsBeside; // the language ROMs beside the US ROM (code, path)

    // The first-boot language prompt (TRANSLATION.md, Language Selection Procedure), in the system language and the
    // game's: once the Stadium 2 ROM is loaded, when the system language differs from the game's and the port has
    // something for it. Stage 1 asks, stage 2 says where to change it.
    int mPromptStage = -1; // -1 not worked out yet, 0 none
    bool LanguagePromptOpen(const State& s) {
        if (mPromptStage < 0 && !s.languagePrompted && CheckRom(s.rom).empty()) {
            mPromptStage = LanguagePromptKind(Port::SystemLanguage(), GameLanguage(s)) != HU_LANGUAGE_PROMPT_NONE ? 1 : 0;
        }
        return mPromptStage > 0;
    }

    // design height of `t` wrapped to w
    float TextHeight(float w, const std::string& t, ImFont* font) {
        return font->CalcTextSizeA(FontUnits(font), FLT_MAX, 0, Wrap(font, w, t).c_str()).y;
    }

    void LanguagePrompt(State& s) {
        const std::string locale = Port::SystemLanguage(), game = GameLanguage(s);
        const hu_language_prompt_kind kind = mPromptStage == 2 ? mPromptKind : LanguagePromptKind(locale, game);
        if (kind == HU_LANGUAGE_PROMPT_NONE) {
            mPromptStage = 0;
            return;
        }
        mPromptKind = kind;
        // (after Yes the game is in the locale's language: the closing text still names the ROM's)
        const std::string rom = mPromptStage == 2 ? mPromptRom : game;
        mPromptRom = rom;
        auto in = [&](const char* id, const std::string& lang) { return PromptText(id, lang, locale, rom); };
        std::vector<std::string> paragraphs;
        std::vector<std::pair<std::string, int>> buttons; // label, what it does: 0 no, 1 yes, 2 OK
        auto both = [&](const char* id) { // the button in both languages (once when they say the same)
            const std::string first = in(id, locale), second = in(id, rom);
            return first == second ? first : first + "\n" + second;
        };
        if (mPromptStage == 1) {
            const char* id = hu_language_prompt_text_id(kind);
            for (const auto& lang : { locale, rom }) {
                paragraphs.push_back(in(id, lang) + "\n" + in("LANGUAGE_PROMPT_QUESTION", lang));
            }
            buttons = { { both("LANGUAGE_PROMPT_NO"), 0 }, { both("LANGUAGE_PROMPT_YES"), 1 } };
        } else {
            for (const auto& lang : { locale, rom }) paragraphs.push_back(in("LANGUAGE_PROMPT_AFTER", lang));
            buttons = { { both("LANGUAGE_PROMPT_OK"), 2 } };
        }
        const int pressed = PromptBox(paragraphs, buttons);
        if (pressed < 0) return;
        if (pressed == 1) {
            s.textLanguage = locale; // the AI translation (the language ROM, if any, is left as it was)
        }
        s.languagePrompted = true;
        mChanged = true;
        mPromptStage = pressed == 2 ? 0 : 2;
        mFocusReset = true;
    }
    hu_language_prompt_kind mPromptKind = HU_LANGUAGE_PROMPT_NONE;
    std::string mPromptRom;

    // How the Japanese ROM's text is shown, asked once in the launcher's language and in Japanese when that ROM is the
    // game's language: the ROM is all kana, and kanji needs the port's own font. Graphics > Font has the setting.
    bool JapanesePromptOpen(const State& s) {
        return !s.japanesePrompted && CheckRom(s.rom).empty() && LanguageRomCode(s.languageRom) == "jp";
    }
    void JapanesePrompt(State& s) {
        auto both = [](const char* english, const char* between) {
            const std::string first = Tr(english), second = Port::LauncherText(english, "jp");
            return first == second ? first : first + between + second;
        };
        std::vector<std::string> paragraphs;
        const char* question = PORT_TR_NOOP("The Japanese game writes everything in kana, and its font has no kanji. Would you like "
                                            "kanji, drawn in a custom font, or only kana, in the game's own font?");
        const char* later = PORT_TR_NOOP("The kanji spellings are AI-generated. You can change this later under Graphics > Font.");
        paragraphs.push_back(std::string(Tr(question)) + "\n" + Tr(later));
        const std::string japanese = Port::LauncherText(question, "jp") + "\n" + Port::LauncherText(later, "jp");
        if (japanese != paragraphs[0]) paragraphs.push_back(japanese);
        const int pressed = PromptBox(paragraphs, { { both(PORT_TR_NOOP("Kanji, in a custom font"), "\n"), 1 },
                                                    { both(PORT_TR_NOOP("Only kana, in the game's font"), "\n"), 0 } });
        if (pressed < 0) return;
        s.japaneseText = pressed;
        s.japanesePrompted = true;
        mChanged = true;
        mFocusReset = true;
    }

    // One prompt at a time, the language first
    bool PromptOpen(const State& s) {
        return LanguagePromptOpen(s) || JapanesePromptOpen(s);
    }
    void Prompt(State& s) {
        if (LanguagePromptOpen(s)) {
            LanguagePrompt(s);
        } else {
            JapanesePrompt(s);
        }
    }

    // A box over the launcher: the paragraphs (the first bright), then the buttons (label, value). The value of the
    // button pressed this frame, -1 for none.
    int PromptBox(const std::vector<std::string>& paragraphs, const std::vector<std::pair<std::string, int>>& buttons) {
        int pressed = -1;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(P(0, 0), P(DesignW(), kH), 0xB0000000);
        // the buttons one under the other at full width: the spec's Yes is long in some languages
        const float w = 660, x = (DesignW() - w) / 2, pad = 24, textW = w - 2 * pad, bh = 42;
        const float bw = buttons.size() == 1 ? 160 : textW;
        float h = pad + buttons.size() * (bh + 10) - 10 + pad;
        for (const auto& t : paragraphs) h += TextHeight(textW, t, gFonts.game) + 18;
        const float y = std::max(12.0f, (kH - h) / 2);
        dl->AddRectFilled(P(x, y), P(x + w, y + h), Hex(Theme::card), 8 * mScale);
        dl->AddRect(P(x, y), P(x + w, y + h), Hex(Theme::cardBorder), 8 * mScale);
        float ty = y + pad;
        for (size_t i = 0; i < paragraphs.size(); i++) {
            ty += Paragraph(x + pad, ty, textW, paragraphs[i], gFonts.game, i == 0 ? Theme::text : Theme::dim) + 18;
        }
        const float bx = buttons.size() == 1 ? x + w - pad - bw : x + pad;
        for (size_t i = 0; i < buttons.size(); i++) {
            const std::string label = buttons[i].first + "##language-prompt" + std::to_string(i);
            if (Button(label.c_str(), bx, ty, bw, bh, gFonts.body)) {
                pressed = buttons[i].second;
            }
            ty += bh + 10;
        }
        return pressed;
    }

    void BottomBar(float x, float y, float w, float h) {
        State& s = *mState;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(P(x, y), P(x + w, y + h), Hex(Theme::card));
        dl->AddRectFilled(P(x, y), P(x + w, y + 1), Hex(Theme::cardBorder));
        Image("n64", x + 24, y + 20, 124, 80);

        std::string romError = CheckRom(s.rom);
        Fit(x + 168, y + 22, 230, romError.empty() ? RomLabel(s.rom) : (s.rom.empty() ? Tr("No Stadium 2 ROM") : FileName(s.rom)),
             gFonts.game);
        if (romError.empty()) {
            dl->AddCircleFilled(P(x + 406, y + 33), 4 * mScale, Hex(Theme::green));
            Text(x + 414, y + 26, Tr("ROM OK"), gFonts.body, Theme::green);
        } else {
            dl->AddCircleFilled(P(x + 406, y + 33), 4 * mScale, Hex(Theme::red));
            Fit(x + 414, y + 26, 296, romError, gFonts.body, Theme::red);
        }
        if (Button(s.rom.empty() ? Tr("Load ROM") : Tr("Change"), x + 164, y + 56, 76, 26)) {
            Pick(&s.rom, false, kRomFilter, 2);
        }
        std::string saveName = TrF("Save: {0}", FileName(s.save));
        saveName = Clip(saveName, 30);
        Fit(x + 250, y + 61, 194, saveName, gFonts.small, Theme::dim);
        if (Button(Tr("Import save"), x + 450, y + 56, 100, 26)) {
            Pick(&s.save, false, kSaveFilter, 2, s.save, true);
        }
        if (ImGui::IsItemHovered()) Tip(Tr("Import a raw 128 KiB Stadium 2 cartridge save (FlashRAM). A working copy is saved beside the launcher; the original is kept."));
        LanguageButton(s, x + 562, y + 56);
        if (Check(Tr("Debug"), &s.debug, x + 164, y + 88, 68) && !s.debug) {
            Port::ClearCheats(); // turning Debug off turns every cheat off (battle cheats and GameShark codes)
            mCheatsLoaded = false;
            mCheats = mSaveEditor = false;
            mChanged = true;
        }
        if (Button(mSound ? Tr("Players") : Tr("Sound"), x + 234, y + 86, 96, 26)) {
            mSound = !mSound;
            mCheats = mSaveEditor = false;
            mGraphics = mControls = mTools = mEnhancements = false;
        }
        if (ImGui::IsItemHovered()) {
            Tip(Tr("Volume of music, sound effects, voices and the Game Boy; the announcer's language; mute in the background"));
        }
        if (Button(mGraphics ? Tr("Players") : Tr("Graphics"), x + 340, y + 86, 100, 26)) {
            mGraphics = !mGraphics;
            mCheats = mSaveEditor = false;
            mControls = mTools = mSound = mEnhancements = false;
        }
        if (ImGui::IsItemHovered()) {
            Tip(Tr("Resolution, anti-aliasing, VSync, Smooth motion; a preset for slow graphics chips"));
        }
        if (Button(mControls ? Tr("Players") : Tr("Controls"), x + 450, y + 86, 100, 26)) {
            mControls = !mControls;
            mCheats = mSaveEditor = false;
            mGraphics = mTools = mSound = mEnhancements = false;
        }
        if (Button(mEnhancements ? Tr("Players") : Tr("Enhancements"), x + 560, y + 86, 124, 26)) {
            mEnhancements = !mEnhancements;
            mCheats = mSaveEditor = false;
            mGraphics = mControls = mTools = mSound = false;
        }
        if (ImGui::IsItemHovered()) {
            Tip(Tr("Optional additions to the game from hippodrome-utils (on by default; each can be turned off)"));
        }
        // the game picture's shape (the rest of the window gets black bars)
        Fit(x + 696, y + 91, 46, Tr("Screen"), gFonts.small, Theme::dim);
        for (int a = 0; a < 2; a++) {
            const bool on = s.aspect == a;
            if (ColorButton(a == 0 ? "4:3" : "16:9", x + 744 + a * 56, y + 86, 52, 26, on ? 0x23406B : Theme::button,
                            on ? 0x23406B : Theme::buttonHover)) {
                s.aspect = a;
                mChanged = true;
            }
            if (ImGui::IsItemHovered()) {
                Tip(a == 0 ? Tr("The N64's picture shape") : Tr("Widescreen: 3D scenes show more at the sides"));
            }
        }

        // the renderer (from the next start): cycles through the ones this build has
        {
            const int active = ActiveRenderer();
            const bool pending = s.renderer != active;
            const std::string label = TrF("Renderer: {0}", RendererName(s.renderer));
            if (ColorButton(label.c_str(), x + 716, y + 16, 128, 24, pending ? 0x23406B : Theme::button,
                            pending ? 0x23406B : Theme::buttonHover)) {
                const std::vector<int> ids = Renderers();
                auto it = std::find(ids.begin(), ids.end(), s.renderer);
                s.renderer = it == ids.end() || it + 1 == ids.end() ? ids.front() : *(it + 1);
                mChanged = true;
            }
            const bool failed = mRendererFailed != 0 && s.renderer == mRendererFailed;
            if (ImGui::IsItemHovered()) {
                std::string tip = Tr("The graphics API the game draws with. A change applies when the game restarts.");
                if (failed) {
                    tip = mRendererFailedReason + "\n" + TrF("The game uses {0}.", RendererName(active));
                } else if (pending) {
                    tip += "\n" + TrF("Now: {0}.", RendererName(active));
                }
                Tip(tip);
            }
            if (failed) {
                Fit(x + 716, y + 43, 128, TrF("{0} unavailable", RendererName(s.renderer)), gFonts.small, Theme::dim);
                const std::string status = TrF("Active: {0}", RendererName(active));
                Fit(x + 716, y + 63, 128, status, gFonts.small, Theme::dim);
            } else if (pending) {
#ifdef __ANDROID__
                const std::string status = TrF("Active: {0}", RendererName(active));
                Fit(x + 716, y + 43, 128, status, gFonts.small, Theme::dim);
#else
                // the window picks its renderer only when it is created: Restart starts the launcher again with it
                if (ColorButton(Tr("Restart"), x + 716, y + 46, 128, 24, Theme::green, 0x37B24D)) {
                    *mRestart = true;
                }
                if (ImGui::IsItemHovered()) {
                    Tip(TrF("Restarts Diaulos with {0} (your settings are kept).", RendererName(s.renderer)));
                }
#endif
            }
        }

        // PLAY: green, rounded, white border
        ImGui::BeginDisabled(!romError.empty());
        ImGui::PushStyleColor(ImGuiCol_Button, HexV(Theme::green));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::ColorConvertU32ToFloat4(Hex(0x37B24D)));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImGui::ColorConvertU32ToFloat4(Hex(0x268A39)));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 1, 1, 1));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8 * mScale);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 2 * mScale);
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(1, 1, 1, 0.85f));
        if (Button(Tr("PLAY"), x + w - 206, y + 12, 182, 66, gFonts.play)) {
            RequestPlay(s);
        }
        ImGui::PopStyleColor(5);
        ImGui::PopStyleVar(2);
        ImGui::EndDisabled();
        Check(Tr("Auto-play"), &s.autoPlay, x + w - 158, y + 86, 146);
        if (ImGui::IsItemHovered()) {
            Tip(Tr("Start the game directly next time (hold Shift while starting to see this launcher)"));
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Enter) && romError.empty() && !mControls && !mTools && !mGraphics && !mSound &&
            !mEnhancements && !mCheats && !mSaveEditor) {
            RequestPlay(s);
        }
        (void)mQuit;
    }

    // ---- handheld layout ----

    // The last ImGui item as a gamepad focus target: true when it has the focus and A was pressed this frame.
    bool NavItem() {
        if (!Handheld()) {
            return false;
        }
        const int index = (int)mNavItems.size();
        mNavItems.push_back({ ImGui::GetItemRectMin(), ImGui::GetItemRectMax() });
        if (index != mFocus || mCapture >= 0) {
            return false;
        }
        if ((ImGui::GetCurrentWindow()->Flags & ImGuiWindowFlags_ChildWindow) && !ImGui::IsItemVisible())
            ImGui::SetScrollHereY(0.5f);
        ScrollToItem(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        const float pad = 3 * mScale;
        ImGui::GetWindowDrawList()->AddRect(ImVec2(a.x - pad, a.y - pad), ImVec2(b.x + pad, b.y + pad),
                                            Hex(Theme::players[0]), 8 * mScale, 0, 3 * mScale);
        return mNavAccept;
    }

    // Moves the focus to the nearest item in the pressed direction (last frame's item rectangles); presses repeat
    // while held. A presses the focused item (NavItem), B leaves the page.
    void NavBeginFrame() {
        NavInput in = ReadNavInput();
        if (in.up || in.down || in.left || in.right || in.accept || in.back || ImGui::IsMouseDown(0) ||
            ImGui::IsMouseClicked(0)) {
            mAutoPlayDeadline = 0;
        }
        auto edge = [](bool now, bool& was) {
            bool pressed = now && !was;
            was = now;
            return pressed;
        };
        mNavAccept = edge(in.accept, mWasAccept) && mCapture < 0;
        mNavBack = edge(in.back, mWasBack) && mCapture < 0;
        int dx = in.left ? -1 : in.right ? 1 : 0, dy = in.up ? -1 : in.down ? 1 : 0;
        auto now = std::chrono::steady_clock::now();
        bool move = false;
        if (dx != 0 || dy != 0) {
            if (dx != mHeldDx || dy != mHeldDy) {
                move = true;
                mRepeatAt = now + std::chrono::milliseconds(400);
            } else if (now >= mRepeatAt) {
                move = true;
                mRepeatAt = now + std::chrono::milliseconds(130);
            }
        }
        mHeldDx = dx;
        mHeldDy = dy;
        if (mFocusReset) { // no focus this frame; NavEndFrame picks the default the new view named
            mFocusReset = false;
            mFocus = -1;
            mNavPrev.clear();
            move = false;
        }
        if (mNavPrev.empty()) {
            mFocus = -1; // (the page's items are not known before its first frame)
        } else if (mFocus < 0 || mFocus >= (int)mNavPrev.size()) {
            mFocus = mDefaultFocus;
        }
        if (move && mCapture < 0 && mFocus >= 0 && mFocus < (int)mNavPrev.size()) {
            auto center = [](const NavRect& r) { return ImVec2((r.min.x + r.max.x) / 2, (r.min.y + r.max.y) / 2); };
            ImVec2 c = center(mNavPrev[mFocus]);
            float best = 1e30f;
            int bestIndex = -1;
            for (int i = 0; i < (int)mNavPrev.size(); i++) {
                ImVec2 o = center(mNavPrev[i]);
                float along = dx != 0 ? (o.x - c.x) * dx : (o.y - c.y) * dy;
                float across = dx != 0 ? std::fabs(o.y - c.y) : std::fabs(o.x - c.x);
                if (i == mFocus || along <= 1.0f) {
                    continue;
                }
                float score = along + 2.0f * across; // straight ahead first
                if (score < best) {
                    best = score;
                    bestIndex = i;
                }
            }
            if (bestIndex >= 0) {
                mFocus = bestIndex;
            }
        }
        mNavItems.clear();
    }

    void NavEndFrame() {
        mNavPrev = mNavItems;
        if (mFocus < 0 && !mNavPrev.empty()) {
            mFocus = mDefaultFocus;
        }
    }

    // the Game Boy save editor in the rectangle (design coordinates), with the launcher's scale, fonts and focus
    void EditorPanel(float x, float y, float w, float h) {
        Port::SaveEditorStyle style;
        style.scale = mScale;
        style.body = gFonts.body;
        style.small = gFonts.small;
        style.game = gFonts.game;
        style.title = gFonts.title;
        style.handheld = Handheld();
        style.navItem = [this] { return NavItem(); };
        style.setDefaultFocus = [this] { mDefaultFocus = (int)mNavItems.size(); };
        style.resetFocus = [this] { mFocusReset = true; };
        gSaveEditor.Draw(style, P(x, y), P(x + w, y + h));
    }

    void GoToPage(int page) {
        mPage = page;
        mControls = page == kPageControls;
        mGraphics = page == kPageGraphics;
        mSound = page == kPageSound;
        mEnhancements = page == kPageEnhancements;
        mCheats = page == kPageCheats;
        mCheatsLoaded = false;
        mSaveEditor = page == kPageSaveEditor;
        mSaveEditorLoaded = false;
        mFocus = -1; // the page's default item
        mNavItems.clear();
    }

    // Touch devices need a way back to settings without holding Shift at startup.
    // A negative deadline marks the first launcher frame. Zero cancels this launch only.
    double mAutoPlayDeadline = -1;

    void DrawHandheld() {
        NavBeginFrame();
        if (mAutoPlayDeadline < 0) {
            mAutoPlayDeadline = 0;
            const State& s = *mState;
            if (s.autoPlay && !getenv("PORT_FORCE_LAUNCHER") && !ImGui::GetIO().KeyShift && CheckRom(s.rom).empty()) {
                const auto check = Port::CheckLauncherFiles(fs::u8path(Ship::Context::GetAppDirectoryPath()),
                                                           s.save, PreflightSlots(s));
                if (check.errors.empty() && check.warnings.empty()) mAutoPlayDeadline = ImGui::GetTime() + 3.0;
            }
        }
        Tools();
        if (mNavBack && mPage != kPageHome && mPage != kPageGbSaveEditor) {
            mTools = false;
            GoToPage(kPageHome);
            mNavBack = false;
        }
        if ((mPage == kPageControls && !mControls) || (mPage == kPageGraphics && !mGraphics) ||
            (mPage == kPageSound && !mSound) || (mPage == kPageEnhancements && !mEnhancements) ||
            (mPage == kPageCheats && !mCheats) || (mPage == kPageSaveEditor && !mSaveEditor)) { // the panel's Done button
            GoToPage(kPageHome);
        }
        if (mPage == kPageGbSaveEditor) {
            if (mNavBack) { // B: out of a picker or the Pokémon dialog first, then close (asking about unsaved edits)
                gSaveEditor.Back();
                mNavBack = false;
            }
            if (!gSaveEditor.IsOpen()) {
                GoToPage(kPageTransferPak);
            }
        } else if (gSaveEditor.IsOpen()) { // opened from a Transfer Pak card
            GoToPage(kPageGbSaveEditor);
            mFocusReset = true;
        }
        ImDrawList* dl = ImGui::GetWindowDrawList();
        Text(24, 14, "diaulos", gFonts.title);
        const char* pageName = mPage == kPageTransferPak ? Tr("Transfer Pak") : mPage == kPageControls ? Tr("Controls")
                               : mPage == kPageGraphics ? Tr("Graphics") : mPage == kPageSound ? Tr("Sound")
                               : mPage == kPageEnhancements ? Tr("Enhancements") : mPage == kPageCheats ? Tr("Cheats")
                               : mPage == kPageSaveEditor ? Tr("Save editor")
                               : mPage == kPageLanguage ? Tr("Language")
                               : mPage == kPageGbSaveEditor ? Tr("Game Boy save")
                               : mPage == kPageTools ? Tr("Files & help") : "";
        Text(220, 17, pageName, gFonts.body, Theme::dim);
        dl->AddRectFilled(P(0, 50), P(DesignW(), 51), Hex(Theme::cardBorder));

        if (mPage == kPageGbSaveEditor) {
            mDefaultFocus = 0; // (the editor names its own: the current section)
            EditorPanel(16, 62, DesignW() - 32, 438);
        } else if (mPage == kPageLanguage) {
            HandheldLanguage();
        } else if (mPage == kPageTools) {
            ToolsPanel(16, 62, DesignW() - 32, 430);
            mDefaultFocus = 2; // Check again (0: the header's Files & help, 1: Done)
        } else if (mPage == kPageTransferPak) {
            for (int i = 0; i < 4; i++) {
                PlayerCard(i, 16 + i * (222 + 14), 62, 222, 366);
            }
            mDefaultFocus = 0;
            if (Button(Tr("Back"), 16, 444, 160, 48, gFonts.game)) {
                GoToPage(kPageHome);
            }
        } else if (mPage == kPageGraphics || mPage == kPageSound || mPage == kPageEnhancements || mPage == kPageCheats ||
                   mPage == kPageSaveEditor) {
            if (mPage == kPageGraphics) GraphicsPanel(16, 62, DesignW() - 32, 366);
            else if (mPage == kPageSound) SoundPanel(16, 62, DesignW() - 32, 366);
            else if (mPage == kPageCheats) CheatsPanel(16, 62, DesignW() - 32, 366);
            else if (mPage == kPageSaveEditor) SaveEditorPanel(16, 62, DesignW() - 32, 366);
            else EnhancementsPanel(16, 62, DesignW() - 32, 366);
            mDefaultFocus = 2; // the first setting (0: the header's Files & help, 1: Done)
            if (Button(Tr("Back"), 16, 444, 160, 48, gFonts.game)) {
                GoToPage(kPageHome);
            }
        } else if (mPage == kPageControls) {
            ControlsPanel(16, 62, DesignW() - 32, 366);
            mDefaultFocus = 0;
            ImGui::BeginDisabled(mCapture >= 0);
            if (Button(Tr("Back"), 16, 444, 160, 48, gFonts.game)) {
                GoToPage(kPageHome);
            }
            ImGui::EndDisabled();
        } else {
            HandheldHome();
        }
        Fit(24, 512, 910, mPage == kPageHome ? Tr("A  select     D-pad  move     touch works too")
                                         : Tr("A  select     D-pad  move     B  back"),
             gFonts.small, Theme::dim);
        NavEndFrame();
    }

    void HandheldLanguage() {
        State& s = *mState;
        const std::string code = LanguageRomCode(s.languageRom);
        const bool unknown = !s.languageRom.empty() && code.empty();
        const std::string active = GameLanguage(s);
        const std::string name = LanguageName(active, Port::LauncherLanguage());
        const std::string current = !code.empty() ? TrF("{0} (ROM)", name) : active == "en" ? name : TrF("{0} (AI)", name);
        Fit(24, 76, 910, unknown ? Tr("Unknown language ROM. Select another file.") :
             TrF("Current language: {0}", current), gFonts.body, unknown ? Theme::red : Theme::text);
        Fit(24, 114, 910, Tr("US ROM and built-in AI translations"), gFonts.body, Theme::dim);
        int i = 0;
        for (const char* c : { "en", "es", "fr", "de", "it", "pt", "jp", "ko" }) {
            const bool selected = s.languageRom.empty() && active == c;
            if (selected) mDefaultFocus = (int)mNavItems.size();
            if (ColorButton(LanguageName(c, Port::LauncherLanguage()).c_str(), 24 + (i % 4) * 230, 144 + (i / 4) * 62,
                            218, 50, selected ? Theme::green : Theme::button, Theme::buttonHover)) {
                s.languageRom.clear();
                s.textLanguage = i == 0 ? "" : c;
                mChanged = true;
            }
            ++i;
        }
        Fit(24, 284, 910, Tr("Regional Stadium 2 ROMs supply official text, signs and commentary."), gFonts.body, Theme::dim);
        i = 0;
        for (const auto& [c, path] : mRomsBeside) {
            const bool selected = s.languageRom == path;
            if (selected) mDefaultFocus = (int)mNavItems.size();
            if (ColorButton((LanguageName(c, Port::LauncherLanguage()) + "##" + path).c_str(), 24 + i * 184, 320, 172, 48,
                            selected ? Theme::green : Theme::button, Theme::buttonHover)) {
                s.languageRom = path;
                mChanged = true;
            }
            ++i;
        }
        Fit(24, 393, 200, Tr("Language of this launcher"), gFonts.body, Theme::dim);
        LauncherLanguageStepper(s, 240, 380, 380, 44);
        if (Button(Tr("Back"), 24, 444, 160, 48, gFonts.game)) GoToPage(kPageHome);
        if (Button(Tr("Load language ROM"), 630, 444, 306, 48, gFonts.game)) Pick(&s.languageRom, false, kRomFilter, 2);
    }

    void HandheldHome() {
        State& s = *mState;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        if (Check(Tr("Debug"), &s.debug, 672, 14, 122) && !s.debug) {
            Port::ClearCheats();
            mCheatsLoaded = false;
        }
        Check(Tr("Auto-play"), &s.autoPlay, 534, 14, 134);
        if (mAutoPlayDeadline > 0) {
            const double remaining = mAutoPlayDeadline - ImGui::GetTime();
            if (remaining <= 0) {
                mAutoPlayDeadline = 0;
                RequestPlay(s);
            } else {
                Fit(216, 16, 310, TrF("Play in {0}s  ·  Tap to cancel", (int)std::ceil(remaining)),
                     gFonts.body, Theme::green);
            }
        }
        const float cx = 24, cy = 66, cw = 440, ch = 426;
        dl->AddRectFilled(P(cx, cy), P(cx + cw, cy + ch), Hex(Theme::card), 10 * mScale);
        dl->AddRect(P(cx, cy), P(cx + cw, cy + ch), Hex(Theme::cardBorder), 10 * mScale);
        Image("n64", cx + (cw - 190) / 2, cy + 50, 190, 134);
        std::string romError = CheckRom(s.rom);
        Fit(cx + 24, cy + 228, cw - 48, romError.empty() ? RomLabel(s.rom) : (s.rom.empty() ? Tr("No Stadium 2 ROM") : FileName(s.rom)),
             gFonts.title);
        dl->AddCircleFilled(P(cx + 30, cy + 272), 5 * mScale, Hex(romError.empty() ? Theme::green : Theme::red));
        Fit(cx + 42, cy + 263, cw - 60, romError.empty() ? Tr("ROM OK") : romError, gFonts.game, romError.empty() ? Theme::green : Theme::red);
        std::string saveName = TrF("Save: {0}", FileName(s.save));
        saveName = Clip(saveName, 40);
        Text(cx + 24, cy + 296, saveName, gFonts.body, Theme::dim);
        const int romFocus = (int)mNavItems.size();
        if (Button(s.rom.empty() ? Tr("Load ROM") : Tr("Change ROM"), cx + 24, cy + 340, 190, 56, gFonts.game)) {
            Pick(&s.rom, false, kRomFilter, 2);
        }
        if (Button(Tr("Import save"), cx + cw - 214, cy + 340, 190, 56, gFonts.game)) {
            Pick(&s.save, false, kSaveFilter, 2, s.save, true);
        }

        // PLAY (the default focus: A starts the game right away)
        const float rx = 488, rw = DesignW() - 24 - rx;
        ImGui::BeginDisabled(!romError.empty());
        ImGui::PushStyleColor(ImGuiCol_Button, HexV(Theme::green));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::ColorConvertU32ToFloat4(Hex(0x37B24D)));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImGui::ColorConvertU32ToFloat4(Hex(0x268A39)));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 1, 1, 1));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 10 * mScale);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 2 * mScale);
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(1, 1, 1, 0.85f));
        mDefaultFocus = (int)mNavItems.size();
        if (Button(Tr("PLAY"), rx, cy, rw, 150, gFonts.play) && romError.empty()) {
            RequestPlay(s);
        }
        ImGui::PopStyleColor(5);
        ImGui::PopStyleVar(2);
        ImGui::EndDisabled();
        if (!romError.empty()) {
            mDefaultFocus = -1; // (set below: the ROM button)
        }

        // options, two per row
        const float bw = (rw - 14) / 2, bh = 60;
        float y = cy + 170;
        int on = 0;
        for (const GbSlot& g : s.gb) on += g.enabled && !g.rom.empty();
        const std::string pak = on == 0 ? Tr("Transfer Pak · off") : TrF("Transfer Pak · {0} on", on);
        if (Button(pak.c_str(), rx, y, bw, bh, gFonts.game)) {
            GoToPage(kPageTransferPak);
        }
        if (Button(Tr("Controls"), rx + bw + 14, y, bw, bh, gFonts.game)) {
            GoToPage(kPageControls);
        }
        y += bh + 14;
        if (Button(Tr("Graphics"), rx, y, bw, bh, gFonts.game)) {
            GoToPage(kPageGraphics);
        }
        if (Button(CVarGetInteger("gSound.On", 1) != 0 ? Tr("Sound") : Tr("Sound · off"), rx + bw + 14, y, bw, bh, gFonts.game)) {
            GoToPage(kPageSound);
        }
        y += bh + 14;
        if (Button(Tr("Enhancements"), rx, y, bw, bh, gFonts.game)) {
            GoToPage(kPageEnhancements);
        }
        if (Button(Tr("Language"), rx + bw + 14, y, bw, bh, gFonts.game)) {
            mRomsBeside = Port::FindLanguageRomsBeside(s.rom);
            GoToPage(kPageLanguage);
        }
        y += bh + 14;
        // what Graphics is set to, at a glance
        const Port::ResolutionSetting r = Port::GetResolutionSetting();
        const int cur = ResIndex(r);
        const std::string res = cur >= 0 ? Port::ResolutionLabel(kResEntries[cur].mode, kResEntries[cur].value, true) : Tr("Custom");
        Fit(rx + 4, y + 8, rw - 8, TrF(s.smooth ? PORT_TR_NOOP("Screen {0}  ·  {1}  ·  Smooth motion on")
                                         : PORT_TR_NOOP("Screen {0}  ·  {1}  ·  Smooth motion off"),
                                s.aspect == 1 ? "16:9" : "4:3", res), gFonts.small, Theme::dim);
        Fit(rx + 4, y + 28, rw - 8, Tr("Setup check and exports: Files & help."), gFonts.small, Theme::dim);
        if (mDefaultFocus < 0) {
            mDefaultFocus = romFocus;
        }
    }

    struct NavRect {
        ImVec2 min, max;
    };
    static constexpr int kPageHome = 0, kPageTransferPak = 1, kPageControls = 2, kPageTools = 3, kPageGraphics = 5,
                         kPageSound = 6, kPageEnhancements = 7, kPageCheats = 8, kPageSaveEditor = 9,
                         kPageGbSaveEditor = 10, kPageLanguage = 11;
    int mPage = kPageHome;
    std::vector<NavRect> mNavItems, mNavPrev; // this frame's and last frame's focus targets, in drawing order
    int mFocus = -1, mDefaultFocus = 0;
    bool mFocusReset = false; // the view changed: the new view's default focus
    bool mNavAccept = false, mNavBack = false, mWasAccept = true, mWasBack = true; // (held at start: not a press)
    int mHeldDx = 0, mHeldDy = 0;
    std::chrono::steady_clock::time_point mRepeatAt;

    State* mState;
    bool* mPlay;
    bool* mQuit;
    bool* mRestart;
    Fast::Fast3dGui* mGui;
    std::shared_ptr<Ship::Window> mWindow;
    bool mControls = false; // the controls panel instead of the player cards
    bool mCheats = false;   // the cheats panel instead of the player cards
    bool mSaveEditor = false; // the save editor instead of the player cards
    bool mCheatsTestOpened = false;
    bool mCheatsLoaded = false; // the code fields hold the settings (read when the panel opens)
    std::array<std::array<char, 512>, 4> mGbCodes{};
    bool mGraphics = false; // the graphics panel instead of the player cards
    Port::GpuFacts mGpu;     // the graphics chip (Recommended)
    bool mGpuKnown = false;
    Port::GraphicsPick mPick;
    bool mSound = false;    // the sound panel instead of the player cards
    bool mEnhancements = false; // the enhancements panel instead of the player cards
    bool mEnhancementsTestOpened = false;
    int mGraphicsTab = 0;                // the Graphics panel's tab: 0 Picture, 1 Font
    bool mGraphicsTabTestSet = false;
    int mEnhancementsPage = 0;           // the Enhancements panel's page: 0 quality of life, 1 gameplay, 2 Stat Exp, 3 aesthetics
    bool mEnhancementsPageTestSet = false;
    bool mContinueWarning = false;       // the continues glitch warning replaces the panel's rows
    bool mSoundTestOpened = false;
    bool mAnnouncer = getenv("PORT_LAUNCHER_OPEN_ANNOUNCER") != nullptr; // the announcer's voice instead of the sound panel
    bool mAnnouncerRead = false, mHasKey = false, mKeyEdited = false;
    std::string mAnnouncerFiles, mAnnouncerFilesSeen; // the folder of recordings, and as of the last frame
    int mAnnouncerCount = 0;
    std::string mGameLanguage = "en", mLinesLanguage; // the game's text language, and when the lines were counted
    std::vector<Port::AnnouncerModLine> mModLines;
    Port::AnnouncerCount mGameCount, mModCount;
    std::array<std::string, 3> mRecordingsOf; // the game's language, its ROM and its language ROM
    Port::AnnouncerRecordingsState mLinesRecordings = Port::kRecordingsNone;
    bool mLinesCounted = false, mLinesRunning = false, mLinesReplace = false, mGeneratingMods = false;
    std::array<char, 128> mKey{}, mVoiceId{};
    bool mGraphicsTestOpened = false;
    int mPort = 0;          // whose controls it shows
    int mCapture = -1;      // the input (kInputs) waiting for a key or controller input, -1: none
    std::string mCaptureId; // the binding it replaces ("": adds one)
    bool mArmed = false;    // the inputs held when the capture started were released
    float mScale = 1.0f, mPixelDensity = 1.0f;
    ImVec2 mOrigin;
    bool mChanged = false;
};

// Test hook: PORT_LAUNCHER_SCRIPT=<file> drives the launcher with ImGui input, one command per line:
//   <frame> click <x> <y>   left click at design coordinates (the 1060x556 layout; 960x540 handheld)
//   <frame> move <x> <y>    <frame> wheel <dy>
//   <frame> text <string>   typed characters      <frame> key <name>   Enter, Escape, Tab, Backspace, Up, Down,
//                                                                       Left, Right, Ctrl+S, Ctrl+A
//   <frame> shot <file.ppm> the picture (saved twice: Metal reads the screen back a frame late)
//   <frame> quit
// It goes through ImGui's input queue like the mouse and keyboard, so it checks the real controls (also under Wine).
struct ScriptStep {
    int frame;
    std::string cmd, arg;
};

std::vector<ScriptStep> LoadScript(const char* path) {
    std::vector<ScriptStep> steps;
    std::ifstream f(fs::u8path(path));
    std::string line;
    while (std::getline(f, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        ScriptStep st{};
        size_t a = line.find(' ');
        if (a == std::string::npos) continue;
        st.frame = atoi(line.substr(0, a).c_str());
        size_t b = line.find(' ', a + 1);
        st.cmd = line.substr(a + 1, b == std::string::npos ? std::string::npos : b - a - 1);
        st.arg = b == std::string::npos ? "" : line.substr(b + 1);
        steps.push_back(st);
    }
    return steps;
}

// returns true for quit
bool RunScriptStep(const ScriptStep& st) {
    ImGuiIO& io = ImGui::GetIO();
    ImGuiViewport* vp = ImGui::GetMainViewport();
    const float designH = Handheld() ? kHandheldH : kH;
    const float scale = std::min(vp->Size.x / DesignW(), vp->Size.y / designH);
    auto pos = [&](const std::string& arg) {
        float x = 0, y = 0;
        sscanf(arg.c_str(), "%f %f", &x, &y);
        return ImVec2(vp->Pos.x + (vp->Size.x - DesignW() * scale) / 2 + x * scale, vp->Pos.y + (vp->Size.y - designH * scale) / 2 + y * scale);
    };
    if (st.cmd == "click" || st.cmd == "move") {
        ImVec2 p = pos(st.arg);
        io.AddMousePosEvent(p.x, p.y);
        if (st.cmd == "click") {
            io.AddMouseButtonEvent(0, true);
            io.AddMouseButtonEvent(0, false);
        }
    } else if (st.cmd == "wheel") {
        io.AddMouseWheelEvent(0, (float)atof(st.arg.c_str()));
    } else if (st.cmd == "text") {
        io.AddInputCharactersUTF8(st.arg.c_str());
    } else if (st.cmd == "key") {
        static const std::pair<const char*, ImGuiKey> keys[] = {
            { "Enter", ImGuiKey_Enter }, { "Escape", ImGuiKey_Escape }, { "Tab", ImGuiKey_Tab },
            { "Backspace", ImGuiKey_Backspace }, { "Up", ImGuiKey_UpArrow }, { "Down", ImGuiKey_DownArrow },
            { "Left", ImGuiKey_LeftArrow }, { "Right", ImGuiKey_RightArrow }, { "S", ImGuiKey_S }, { "A", ImGuiKey_A },
        };
        std::string name = st.arg;
        const bool ctrl = name.rfind("Ctrl+", 0) == 0;
        if (ctrl) name = name.substr(5);
        for (auto [n, k] : keys) {
            if (name == n) {
                if (ctrl) io.AddKeyEvent(ImGuiMod_Ctrl, true);
                io.AddKeyEvent(k, true);
                io.AddKeyEvent(k, false);
                if (ctrl) io.AddKeyEvent(ImGuiMod_Ctrl, false);
            }
        }
    } else if (st.cmd == "vpad") { // the test pad (PORT_TEST_UNKNOWN_PAD): press button N, "-" releases
        Port::PressTestPad(st.arg == "-" ? -1 : atoi(st.arg.c_str()));
    } else if (st.cmd == "quit") {
        return true;
    }
    return false;
}

} // namespace

namespace Port {

// The launcher's game-size font (16 px, ♀ / ♂ included) for the port's own windows during play (the summary bars,
// the trainer memory screen), in the largest raster not bigger than `pixels`, the smallest size the caller draws: text
// drawn smaller than its raster loses one-pixel strokes (a '-' vanished), drawn larger it only softens. nullptr
// before the launcher (or EnsureGameFonts) has built its fonts.
ImFont* CardFont(float pixels) {
    if (gFontSets.empty()) return nullptr;
    const FontSet* best = &gFontSets.front(); // (the smallest: the sets are in increasing order)
    for (const FontSet& set : gFontSets) {
        if (16.0f * set.rasterScale <= pixels * 1.05f && set.rasterScale > best->rasterScale) best = &set;
    }
    return best->fonts.game;
}

void EnsureGameFonts() {
    if (gFontSets.empty()) {
        LoadFonts(Load());
    }
}

std::string RunLauncher(const std::shared_ptr<Fast::Fast3dWindow>& window, bool& restart) {
    State state = Load();
    ApplyLauncherLanguage(state);
    bool play = false, quit = false;

    // start directly: the stored ROM, unless Shift is held (or it is no longer valid)
    window->HandleEvents();
    bool shift = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;
#if defined(_WIN32)
    // DirectX uses a native Win32 window, so SDL does not receive its keyboard events.
    shift = shift || (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
#endif
    // (the handheld layout has no Auto-play: without a Shift key there would be no way back to the launcher)
    if (!(state.autoPlay && !shift && getenv("PORT_FORCE_LAUNCHER") == nullptr && !Handheld() && CheckRom(state.rom).empty() &&
          [&] { const auto c = CheckLauncherFiles(fs::u8path(Ship::Context::GetAppDirectoryPath()), state.save, PreflightSlots(state));
                return c.errors.empty() && c.warnings.empty(); }())) {
        // Give the launcher its own readable window and restore the game size on Play.
        SDL_Window* sdl = MainWindow();
        int gameW = 0, gameH = 0;
        const float launcherHeight = Handheld() ? kHandheldH : kH;
        if (sdl != nullptr && !window->IsFullscreen()) {
            SDL_GetWindowSize(sdl, &gameW, &gameH);
            float scale = SDL_GetWindowDisplayScale(sdl) / std::max(1.0f, SDL_GetWindowPixelDensity(sdl));
            SDL_Rect usable{};
            if (SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(sdl), &usable)) {
                scale = std::min({scale, (usable.w - 32) / DesignW(), (usable.h - 80) / launcherHeight});
            }
            if (scale > 0) {
                SDL_SetWindowSize(sdl, int(std::round(DesignW() * scale)), int(std::round(launcherHeight * scale)));
                SDL_SetWindowPosition(sdl, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
            }
            SDL_SetWindowTitle(sdl, "Diaulos — Launcher");
        }
#ifdef _WIN32
        HWND nativeWindow = nullptr;
        RECT gameRect{};
        if (sdl == nullptr && !window->IsFullscreen()) {
            nativeWindow = static_cast<HWND>(ImGui::GetMainViewport()->PlatformHandleRaw);
            MONITORINFO monitor{sizeof(monitor)};
            if (nativeWindow && GetWindowRect(nativeWindow, &gameRect) &&
                GetMonitorInfoW(MonitorFromWindow(nativeWindow, MONITOR_DEFAULTTONEAREST), &monitor)) {
                using GetWindowDpi = UINT (WINAPI*)(HWND);
                const auto getWindowDpi = reinterpret_cast<GetWindowDpi>(
                    GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow"));
                const UINT dpi = getWindowDpi ? getWindowDpi(nativeWindow) : 96;
                RECT client{};
                GetClientRect(nativeWindow, &client);
                const int frameWidth = (gameRect.right - gameRect.left) - client.right;
                const int frameHeight = (gameRect.bottom - gameRect.top) - client.bottom;
                const RECT& work = monitor.rcWork;
                const float scale = std::min({dpi / 96.0f,
                    (work.right - work.left - frameWidth) / DesignW(),
                    (work.bottom - work.top - frameHeight) / launcherHeight});
                if (scale > 0) {
                    const int width = int(std::round(DesignW() * scale)) + frameWidth;
                    const int height = int(std::round(launcherHeight * scale)) + frameHeight;
                    SetWindowPos(nativeWindow, nullptr, work.left + (work.right - work.left - width) / 2,
                                 work.top + (work.bottom - work.top - height) / 2, width, height,
                                 SWP_NOZORDER | SWP_NOACTIVATE);
                }
            } else {
                nativeWindow = nullptr;
            }
        }
#endif
        LoadFonts(state); // add the launcher fonts before the first frame builds the atlas
        auto gui = std::dynamic_pointer_cast<Fast::Fast3dGui>(window->GetGui());
        // the controller deck, for the controls panel (the game's osContInit sets it up again, which is harmless)
        static uint8_t controllerBits;
        static OSContStatus controllerStatus[MAXCONTROLLERS];
        osContInit(nullptr, &controllerBits, controllerStatus);
        auto launcher = std::make_shared<LauncherWindow>(&state, &play, &quit, &restart, gui.get(), window);
        launcher->Init();
        launcher->Show();
        window->GetGui()->AddGuiWindow(launcher);
        static Gfx empty[1];
        gSPEndDisplayList(&empty[0]);
        // test hook: PORT_LAUNCHER_PLAY_AFTER=<frames> presses PLAY after that many frames (when the ROM is valid)
        const char* playAfter = getenv("PORT_LAUNCHER_PLAY_AFTER");
        // PORT_TRACE_PACING=1: launcher frames more than 40 ms apart
        static const bool tracePacing = getenv("PORT_TRACE_PACING") != nullptr;
        auto lastFrame = std::chrono::steady_clock::now();
        if (getenv("PORT_TEST_UNKNOWN_PAD") != nullptr) Port::AttachTestPad();
        static const char* scriptPath = getenv("PORT_LAUNCHER_SCRIPT");
        std::vector<ScriptStep> script = scriptPath != nullptr ? LoadScript(scriptPath) : std::vector<ScriptStep>{};
        for (int frame = 0; !play && !quit && !restart && window->IsRunning(); frame++) {
            window->HandleEvents();
            Port::DebugMinimize((unsigned long long)frame); // test hook: PORT_DEBUG_MINIMIZE
            for (const ScriptStep& st : script) {
                if (st.frame == frame) quit |= RunScriptStep(st);
                if (st.cmd == "shot" && (st.frame == frame - 1 || st.frame == frame - 2)) Port::SaveScreen(st.arg.c_str());
            }
            window->DrawAndRunGraphicsCommands(empty, {});
            auto now = std::chrono::steady_clock::now();
            if (tracePacing && frame > 0 && now - lastFrame > std::chrono::milliseconds(40)) {
                fprintf(stderr, "[launcher] frame %d came %.0f ms after the last\n", frame,
                        std::chrono::duration<double, std::milli>(now - lastFrame).count());
            }
            lastFrame = now;
            if (playAfter != nullptr && frame >= atoi(playAfter) && CheckRom(state.rom).empty() && ReadyToPlay(state)) {
                play = true;
            }
            // test hook: PORT_LAUNCHER_SHOT=<file.ppm> saves the launcher's picture at frame 60 and closes it
            static const char* shot = getenv("PORT_LAUNCHER_SHOT");
            if (shot != nullptr && frame >= 58) { // (Metal reads the screen back a frame late)
                Port::SaveScreen(shot);
                quit = frame >= 60;
            }
        }
        window->GetGui()->RemoveGuiWindow(launcher->GetName());
        gSaveEditor.Close(); // (unsaved edits are dropped with the window)
        Store(state);
        if (!play || restart) {
            return "";
        }
#ifdef _WIN32
        if (nativeWindow && !window->IsFullscreen()) {
            SetWindowPos(nativeWindow, nullptr, gameRect.left, gameRect.top,
                         gameRect.right - gameRect.left, gameRect.bottom - gameRect.top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
        }
#endif
        if (sdl != nullptr && gameW > 0) {
            // a window of the chosen shape (other shapes still work, with black bars)
            if (gameH > 0) {
                gameW = state.aspect == 1 ? gameH * 16 / 9 : gameH * 4 / 3;
            }
            SDL_SetWindowSize(sdl, gameW, gameH);
            SDL_SetWindowPosition(sdl, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
            SDL_SetWindowTitle(sdl, "Diaulos");
        }
        // Graphics > Display: the game window windowed or fullscreen (the launcher kept its own window)
        if (auto config = window->GetContext()->GetChildren().GetFirst<Ship::Config>()) {
            const bool full = config->GetBool("Window.Fullscreen.Enabled", false);
            if (full != window->IsFullscreen()) {
                window->SetFullscreen(full);
            }
        }
    }

    // the choices go to the game the way the command line passes them
    if (!state.save.empty()) {
        std::error_code ec;
        fs::create_directories(fs::u8path(state.save).parent_path(), ec);
        SetEnv("PORT_FLASH_FILE", state.save);
    }
    static const char* romVars[4] = { "PORT_GB_ROM", "PORT_GB_ROM2", "PORT_GB_ROM3", "PORT_GB_ROM4" };
    static const char* saveVars[4] = { "PORT_GB_SAVE", "PORT_GB_SAVE2", "PORT_GB_SAVE3", "PORT_GB_SAVE4" };
    for (int i = 0; i < 4; i++) {
        const GbSlot& g = state.gb[i];
        if (g.enabled && !g.rom.empty()) {
            SetEnv(romVars[i], g.rom);
            SetEnv(saveVars[i], GbSave(g));
        }
    }
    // the language ROM (main.cpp loads it), unless the command line already named one; the AI translation is the
    // setting gPort.TextLanguage, which main.cpp reads (and the Options' Language row changes)
    if (getenv("PORT_LANGUAGE_ROM") == nullptr && !LanguageRomCode(state.languageRom).empty()) {
        SetEnv("PORT_LANGUAGE_ROM", state.languageRom);
    }
    return state.rom;
}

void UseShipHomeDefaults() {
    if (getenv("PORT_FLASH_FILE") == nullptr) { // the launcher's default save
        std::error_code ec;
        fs::create_directories(fs::u8path(DefaultSave()).parent_path(), ec);
        SetEnv("PORT_FLASH_FILE", DefaultSave());
    }
}

} // namespace Port
