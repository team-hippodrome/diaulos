// The tech demo's program (demo.h): opens a window on libultraship, sets up its fonts and runs the demo.
//
// It is its own small program, not a way to start the port: none of the game's code is in it, and it reads no ROM. The
// files it shares with the port (mods.cpp, arena.cpp, announcer_voice.cpp and what they need) call a few functions that
// belong to battles; the stand-ins for those are at the end of this file.
#include "demo.h"

#include "Engine.h"
#include "announcer_recordings.h"
#include "app_file.h"
#include "interp.h"
#include "language_rom.h"
#include "launcher_text.h"
#include "move_effects.h"
#include "showdown_replay.h"
#include "showdown_rules.h"
#include "system_language.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <fast/Fast3dWindow.h>
#include <imgui.h>
#include <libultraship/bridge/consolevariablebridge.h>
#include <libultraship/bridge/controllerbridge.h>
#include <libultraship/bridge/crashhandlerbridge.h>
#include <libultraship/bridge/eventsbridge.h>
#include <libultraship/bridge/gfxbridge.h>
#include <libultraship/bridge/resourcebridge.h>
#include <libultraship/bridge/windowbridge.h>
#include <libultraship/controller/controldeck/ControlDeck.h>
#include <libultraship/libultraship.h>
#include <ship/config/Config.h>
#include <ship/config/ConsoleVariable.h>
#include <ship/debug/Console.h>
#include <ship/debug/CrashHandler.h>
#include <ship/events/Events.h>
#include <ship/log/Logger.h>
#include <ship/resource/ResourceManager.h>
#include <ship/resource/archive/ArchiveManager.h>
#include <ship/thread/ThreadPool.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>

#include "windows_console.h"

extern "C" const unsigned char gPortO2r[]; // generated/tech_demo_o2r.c (tools/make_o2r.py --tech-demo)
extern "C" const size_t gPortO2rSize;

namespace {

constexpr const char* kName = "Diaulos Tech Demo";
std::vector<std::pair<float, ImFont*>> gFonts; // by the size in pixels they were made for

// The program is in the port's mods folder: the player's mods are beside it, and the voice's lines and the log go where the
// port keeps its own, one folder up
void UsePortFolder() {
    const char* const base = SDL_GetBasePath();
    if (base == nullptr || SDL_GetEnvironmentVariable(SDL_GetEnvironment(), "SHIP_HOME") != nullptr) return;
    std::filesystem::path folder((const char8_t*)base);
    if (!folder.has_filename()) folder = folder.parent_path(); // (it ends with a separator)
    if (folder.filename() != "mods") return;
    SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "SHIP_HOME", (const char*)folder.parent_path().u8string().c_str(), true);
}

void LoadFonts() {
    static std::string unifont;
    static ImVector<ImWchar> letters; // the ones past Latin-1, which ImGui's own font has
    const std::string language = Port::LauncherLanguage();
    if ((language == "jp" || language == "ko") && Port::ReadAppFile("fonts/unifont_subset.otf", unifont)) {
        ImFontGlyphRangesBuilder builder;
        for (const char* text : Port::DemoTexts()) builder.AddText(Port::Tr(text));
        for (ImWchar c = 0; c < 0x100; c++) builder.UsedChars[c >> 5] &= ~(1u << (c & 31));
        builder.BuildRanges(&letters);
    }
    ImFontAtlas* const atlas = ImGui::GetIO().Fonts;
    for (float size : { 12.0f, 16.0f, 24.0f, 32.0f, 48.0f }) {
        ImFontConfig config;
        config.SizePixels = size;
        ImFont* const font = atlas->AddFontDefault(&config);
        if (!unifont.empty()) {
            ImFontConfig merged;
            merged.MergeMode = true;
            merged.FontDataOwnedByAtlas = false;
            atlas->AddFontFromMemoryTTF(unifont.data(), (int)unifont.size(), size, &merged, letters.Data);
        }
        gFonts.push_back({ size, font });
    }
}

std::shared_ptr<Fast::Fast3dWindow> gWindow;
std::shared_ptr<Ship::Context> gContext;

// As Port::Init in Engine.cpp, for the parts the demo has. "" when done, else what went wrong
std::string Open() {
    gContext = Ship::Context::CreateInstance(kName, "diaulos");
    gContext->Init();
    auto& parts = gContext->GetChildren();
    const auto in = [](const char* name) { return Ship::Context::GetPathRelativeToAppDirectory(name); };
    auto logger = std::make_shared<Ship::Logger>(kName, in("logs/diaulos-tech-demo.log"));
    parts.Add(logger);
    logger->Init();
    auto config = std::make_shared<Ship::Config>(in("diaulos-tech-demo.cfg.json"), nullptr); // (the port's own stays as it is)
    parts.Add(config);
    auto settings = std::make_shared<Ship::ConsoleVariable>(config);
    parts.Add(settings);
    CVarSetConsoleVariable(settings);
    if (settings->GetInteger("gMSAAValue", 0) == 0) settings->SetInteger("gMSAAValue", 4);
    settings->SetInteger("gSdlWindowedFullscreen", 1);
    settings->SetInteger("gEnableMultiViewports", 0);
    settings->SetInteger("gAdvancedResolution.Enabled", 1); // a 16:9 picture with the window's own pixels
    settings->SetFloat("gAdvancedResolution.AspectRatioX", 16);
    settings->SetFloat("gAdvancedResolution.AspectRatioY", 9);
    settings->SetInteger("gAdvancedResolution.MatchPixels", 1);

    if (config->GetInt("Window.Width", 0) == 0) {
        config->SetInt("Window.Width", 1280);
        config->SetInt("Window.Height", 720);
    }
    gWindow = std::make_shared<Fast::Fast3dWindow>(std::vector<std::shared_ptr<Ship::GuiWindow>>(), config, settings);
    auto threads = std::make_shared<Ship::ThreadPool>(1);
    parts.Add(threads);
    auto resources = std::make_shared<Ship::ResourceManager>(threads);
    parts.Add(resources);
    ResourceSetResourceManager(resources);
    auto controls = std::make_shared<LUS::ControlDeck>(gWindow, settings);
    parts.Add(controls);
    ControllerSetControlDeck(controls);
    try {
        resources->SetBuiltInArchive("diaulos-tech-demo.o2r (built in)", gPortO2r, gPortO2rSize);
        resources->Init({ { "archivePaths", std::vector<std::string>() }, { "validHashes", std::vector<uint32_t>() } });
    } catch (const std::exception& e) {
        return e.what();
    }
    auto console = std::make_shared<Ship::Console>();
    parts.Add(console);
    console->Init();
    auto crashes = std::make_shared<Ship::CrashHandler>();
    parts.Add(crashes);
    CrashHandlerSetComponent(crashes);
    parts.Add(gWindow);
    WindowSetWindowComponent(gWindow);
    GfxSetFast3dWindow(gWindow);
    gWindow->Init();
    gWindow->SetForceCursorVisibility(true);
    auto events = std::make_shared<Ship::Events>();
    parts.Add(events);
    EventSystemSetEvents(events);
    SDL_InitSubSystem(SDL_INIT_GAMEPAD);
    int count = 0;
    if (SDL_Window** const windows = SDL_GetWindows(&count)) {
        for (int i = 0; i < count; i++) SDL_SetWindowTitle(windows[i], kName);
        SDL_free(windows);
    }
    return "";
}

} // namespace

ImFont* Port::DemoFont(float pixels) {
    ImFont* best = gFonts.front().second; // (text drawn smaller than its font was made for loses thin strokes)
    for (const auto& [size, font] : gFonts)
        if (size <= pixels * 1.05f) best = font;
    return best;
}

int main(int argc, char** argv) {
#if defined(_WIN32)
    Port::AttachToConsole();
#endif
    if (argc > 1 && std::string(argv[1]) == "--help") {
        printf("diaulos-tech-demo: two mod Pokemon, a stage and a spoken announcer, without a ROM.\n"
               "This is a tech demo, not the game: Diaulos itself plays Pokemon Stadium 2 from your own ROM.\n");
        return 0;
    }
    UsePortFolder();
    std::string error = Open();
    if (error.empty()) {
        Port::SetLauncherLanguage(Port::SystemLanguage());
        LoadFonts();
        if (!Port::RunDemo(gWindow)) error = Port::Tr("The demo's files could not be read.");
    }
    if (!error.empty()) {
        fprintf(stderr, "%s\n", error.c_str());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, kName, error.c_str(), nullptr);
    }
    fflush(nullptr);
    std::_Exit(error.empty() ? 0 : 1); // (as the port: the worker that makes the voice's lines may still be running)
}

// ---- stand-ins for what the shared files ask of the port and the game ----

std::string Port::AppPath(const char* name) {
    return Ship::Context::GetPathRelativeToAppDirectory(name);
}

// The game's own announcer lines: there are none here
std::string Port::AnnouncerScript(uint32_t, const std::string&, bool) {
    return "";
}
std::string Port::AnnouncerRomFor(const std::string&) {
    return "";
}
std::shared_ptr<const Port::AnnouncerRecordings> Port::AnnouncerRecordings::Read(const std::string&, const std::string&, std::string&) {
    return nullptr;
}
std::vector<int16_t> Port::AnnouncerRecordings::Line(uint32_t) const {
    return {};
}
double Port::AnnouncerRecordings::Seconds(uint32_t) const {
    return 0;
}
std::string Port::AnnouncerScriptLanguage() {
    return "en";
}

// Which of the game's Pokémon and moves a mod borrows from: only battles ask
int ShowdownReplay::FindSpecies(const std::string&) {
    return 0;
}
int ShowdownReplay::FindMove(const std::string&) {
    return 0;
}
int ShowdownRules::TypeId(const std::string&) {
    return 0;
}
MoveEffects::Shows MoveEffects::Read(const std::string&) {
    return {};
}

extern "C" {
uint32_t Port_TextWideCodepoint(uint8_t, uint8_t) { return 0; } // (language_rom.cpp's: the demo has no game text)
unsigned char Move_GetEffect(unsigned char) { return 0; }
unsigned char Move_GetPower(unsigned char) { return 0; }
unsigned char Move_GetType(unsigned char) { return 0; }
unsigned char Move_GetAccuracy(unsigned char) { return 0; }
unsigned char Move_GetBasePp(unsigned char) { return 0; }
unsigned char Move_GetEffectChance(unsigned char) { return 0; }

const char* Port_ModCup_Arena(void) { // (the demo has no cups, and names its arena itself)
    return nullptr;
}

float Port_AnnouncerFade(void) {
    return 1;
}

// Display lists and matrices are made here, with real addresses: there are none of the console's to translate
void* Port_GfxPrepareDL(uintptr_t list) {
    return (void*)list;
}
void* Port_GfxPrepareMtx(void* matrix) {
    return matrix;
}

// The demo poses its models for each picture, so nothing is drawn between two of them. The models' vertices are kept by
// this count
static uint64_t gPictures;
void Port_InterpBeginFrame(const void*) {
    gPictures++;
}
uint64_t Port_InterpFramesBuilt(void) {
    return gPictures;
}
uint64_t Port_ViTick(void) { // (libultraship asks for the time in its logs, and whether an address was on the console's screen)
    return gPictures;
}
int Port_ViFrameBufferState(const void*) {
    return -1; // nothing was
}
void Port_InterpMorph(const void*, unsigned, void*, int) {
}
void Port_InterpSubject(const void*, const void*, uint32_t) { // (this and the next: a move's effects are drawn in battles)
}
void guMtxF2L(float[4][4], Mtx*) {
}
}
