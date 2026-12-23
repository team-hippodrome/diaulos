#include "Engine.h"
#include "rom_check.h"
#include "language_rom.h"
#include <libultraship/bridge/consolevariablebridge.h>
#include "interp.h"
#include "port_platform.h"
#include "launcher.h"
#include "launcher_reliability.h"
#include "launcher_files.h"
#ifdef ENABLE_VULKAN
#include <fast/backends/gfx_vulkan.h>
#endif
#include <fast/Fast3dWindow.h>

#include <SDL3/SDL_messagebox.h>

#include <string>
#include <filesystem>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <cstring>
#include <thread>
#include <csignal>
#include "DiaulosPort.h"
#include "enhancements/enhancements.h"
#if defined(_WIN32)
#include <exception>
#include <io.h>
#include <spdlog/spdlog.h>
#else
#include <sys/ucontext.h>
#include <unistd.h>
#endif
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

extern "C" void Main(void); // game entry (game/src/main.c): starts libultra and the idle thread
extern "C" void Port_InputFinish();
extern "C" void Lift_LoadImage(int image);
extern "C" void Lift_AuditAll(void);
extern "C" void Port_ReserveLowAddressSpace(void);

// The launcher's Restart button (a new renderer, which the window only picks when it is created): starts this program
// again on its launcher and ends this process. The settings are already saved. Returns only when it could not.
static void RelaunchToLauncher() {
    fflush(nullptr);
#if defined(_WIN32)
    _putenv_s("PORT_SAFE_MODE", ""); // (--safe-mode would select the safe renderer again over the one just chosen)
    wchar_t exe[32768];
    const DWORD n = GetModuleFileNameW(nullptr, exe, (DWORD)(sizeof(exe) / sizeof(exe[0])));
    if (n == 0 || n >= sizeof(exe) / sizeof(exe[0])) {
        return;
    }
    std::wstring commandLine = L"\"" + std::wstring(exe, n) + L"\" --launcher";
    STARTUPINFOW startup{ sizeof(startup) };
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(exe, commandLine.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process)) {
        fprintf(stderr, "[launcher] restart failed (error %lu)\n", GetLastError());
        return;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    _exit(0);
#elif defined(__ANDROID__)
    // (an app cannot start itself again: the renderer applies the next time it is opened)
#else
    unsetenv("PORT_SAFE_MODE");
    std::string exe;
#if defined(__APPLE__)
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    exe.resize(size);
    if (_NSGetExecutablePath(exe.data(), &size) != 0) {
        return;
    }
    exe.resize(strlen(exe.c_str()));
#else
    std::error_code error;
    exe = std::filesystem::read_symlink("/proc/self/exe", error).string();
    if (error) {
        exe = "/proc/self/exe";
    }
#endif
    char* args[] = { exe.data(), const_cast<char*>("--launcher"), nullptr };
    execv(exe.c_str(), args);
    fprintf(stderr, "[launcher] restart failed: %s\n", strerror(errno));
#endif
}

#if defined(_WIN32)
// diaulos.exe is a window-only program (no console window of its own); stdout/stderr (logs, crash reports) still
// reach a console when there is one. Output redirected to a file or pipe (diaulos.exe 2> log.txt) is kept as is;
// otherwise the program writes to the console of the shell it was started from, or to a console of its own with
// PORT_CONSOLE=1.
static void AttachToConsole() {
    DWORD type = GetFileType(GetStdHandle(STD_ERROR_HANDLE));
    if (type == FILE_TYPE_DISK || type == FILE_TYPE_PIPE) {
        // High-detail model test: three lines per picture. Unbuffered (the default for stderr), each one waited for the
        // disk; the file now gets them 1 MB at a time and when the window closes.
        if (getenv("PORT_TRACE_RENDER_TIMING") != nullptr) setvbuf(stderr, nullptr, _IOFBF, 1 << 20);
        return;
    }
    const char* want = getenv("PORT_CONSOLE");
    if (!AttachConsole(ATTACH_PARENT_PROCESS) && !(want != nullptr && strcmp(want, "1") == 0 && AllocConsole())) {
        return;
    }
    FILE* f;
    freopen_s(&f, "CONOUT$", "w", stdout);
    freopen_s(&f, "CONOUT$", "w", stderr);
    setvbuf(stderr, nullptr, _IONBF, 0);
    // for code that writes to the handles directly (spdlog's console sink)
    SetStdHandle(STD_OUTPUT_HANDLE, (HANDLE)_get_osfhandle(_fileno(stdout)));
    SetStdHandle(STD_ERROR_HANDLE, (HANDLE)_get_osfhandle(_fileno(stderr)));
}

// libultraship's handler, replaced by CrashHandler below: it writes the registers and a traceback to the log file
static LPTOP_LEVEL_EXCEPTION_FILTER sShipCrashHandler = nullptr;

// Prints the crash address and the unwound frames plus the image base; resolve with the PDB/map file. Then lets
// libultraship's handler write the crash to the log: without a console, stderr goes nowhere.
static LONG WINAPI CrashHandler(EXCEPTION_POINTERS* ep) {
    void* frames[48];
    int n = Port_Backtrace(frames, 48);
    fprintf(stderr, "\n*** crash: exception 0x%08lx at %p, image base 0x%lx, game frame %llu\n",
            (unsigned long)ep->ExceptionRecord->ExceptionCode, ep->ExceptionRecord->ExceptionAddress, Port_ImageSlide(),
            (unsigned long long)Port_ViTick());
    Port_InputFinish();
    for (int i = 0; i < n; i++) {
        fprintf(stderr, "  %p\n", frames[i]);
    }
    fflush(stderr);
    if (sShipCrashHandler != nullptr) {
        sShipCrashHandler(ep);
    }
    _exit(3);
    return EXCEPTION_EXECUTE_HANDLER;
}

// An uncaught C++ exception (a failed D3D call, for one) ends in std::terminate, which no exception filter sees
static void TerminateHandler() {
    const char* what = "unknown exception";
    try {
        if (std::exception_ptr e = std::current_exception()) {
            std::rethrow_exception(e);
        }
    } catch (const std::exception& e) {
        what = e.what();
    } catch (...) {
    }
    fprintf(stderr, "\n*** terminate: %s\n", what);
    SPDLOG_CRITICAL("Uncaught exception: {}", what);
    spdlog::shutdown();
    _exit(3);
}
#else
// Prints the crashing thread's stack as raw addresses plus the image slide; resolve with tools/symbolize.sh.
// Game threads are host threads, so this is the only crash report there is.
static void CrashHandler(int sig, siginfo_t* info, void* uctx) {
    // header first: backtrace() itself can fault when the crash corrupted the heap or stack
    dprintf(2, "\n*** crash: signal %d, fault address %p, image slide 0x%lx, game frame %llu\n", sig,
            info ? info->si_addr : nullptr, Port_ImageSlide(), (unsigned long long)Port_ViTick());
    auto* uc = static_cast<ucontext_t*>(uctx);
    if (uc) {
        // the faulting pc first (and the link register on arm64), then the unwound frames
#if defined(__APPLE__) && defined(__aarch64__)
        dprintf(2, "  0x%llx\n  0x%llx\n", (unsigned long long)__darwin_arm_thread_state64_get_pc(uc->uc_mcontext->__ss),
                (unsigned long long)__darwin_arm_thread_state64_get_lr(uc->uc_mcontext->__ss));
#elif defined(__APPLE__) && defined(__x86_64__)
        dprintf(2, "  0x%llx\n", (unsigned long long)uc->uc_mcontext->__ss.__rip);
#elif defined(__linux__) && defined(__aarch64__)
        dprintf(2, "  0x%llx\n  0x%llx\n", (unsigned long long)uc->uc_mcontext.pc,
                (unsigned long long)uc->uc_mcontext.regs[30]);
#elif defined(__linux__) && defined(__x86_64__)
        dprintf(2, "  0x%llx\n", (unsigned long long)uc->uc_mcontext.gregs[REG_RIP]);
#endif
    }
    void* frames[48];
    int n = Port_Backtrace(frames, 48);
    for (int i = 0; i < n; i++) {
        dprintf(2, "  %p\n", frames[i]);
    }
    Port_InputFinish(); // the input recording now ends at the crash: replay it with PORT_REPLAY
#if defined(__ANDROID__)
    usleep(300000); // let ForwardStdioToLogcat pass the stack on before the process ends
#endif
    _exit(128 + sig);
}
#endif

// Installed after Port::Init: libultraship's own crash handler (Linux, Windows) replaces earlier handlers. On Windows
// it is kept and called after ours, so crashes still reach the log file.
static void InstallSignalHandlers() {
#if defined(_WIN32)
    LPTOP_LEVEL_EXCEPTION_FILTER previous = SetUnhandledExceptionFilter(CrashHandler);
    if (previous != CrashHandler) {
        sShipCrashHandler = previous;
    }
    std::set_terminate(TerminateHandler);
#else
    struct sigaction sa = {};
    sa.sa_sigaction = CrashHandler;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigaction(SIGSEGV, &sa, nullptr);
    sigaction(SIGBUS, &sa, nullptr);
    sigaction(SIGABRT, &sa, nullptr);
    sigaction(SIGTRAP, &sa, nullptr); // __builtin_trap (clang emits it for some undefined behaviour)
    sigaction(SIGILL, &sa, nullptr);
#endif
    // A plain SIGTERM (scripts, Ctrl-C) ends the process at once: normal teardown would destroy state that game threads still use.
    signal(SIGTERM, [](int) { _exit(0); });
    signal(SIGINT, [](int) { _exit(0); });
}

// The loaded ROM must be an original dump (rom_check.h): any other starts and then crashes in the middle of the game.
// The message goes to stderr and, as there is no console on Windows or in the macOS app, to a message box.
static bool RomIsOriginal(const std::string& path) {
    const std::string error = Port::CheckRomDump(Port::RomData(), Port::RomSize());
    if (error.empty()) {
        if (Port::UseUsRomLayout()) {
            fprintf(stderr, "[rom] European English ROM: read in the US ROM's layout\n");
        }
        return true;
    }
    const std::string sha1 = Port::Sha1Hex(Port::RomData(), Port::RomSize());
    char message[1024];
    snprintf(message, sizeof message,
             "%s is not the original Pokemon Stadium 2 (USA) or (Europe) ROM.\n\nSHA-1 %s (%zu bytes)\n"
             "expected %s (USA)\nor %s (Europe), %zu bytes, .z64\n\n"
             "A different revision, a patched or translated ROM or a damaged dump does not work with the port.",
             path.c_str(), sha1.c_str(), Port::RomSize(), Port::kRomSha1, Port::kEuropeanRomSha1,
             Port::kRomSize);
    fprintf(stderr, "%s\n", message);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Diaulos: wrong ROM", message, nullptr);
    return false;
}

static int RunGame(int argc, char** argv) {
#if defined(_WIN32)
    AttachToConsole();
#endif
    if (argc > 1 && strcmp(argv[1], "--help") == 0) {
        printf("diaulos [path to Pokemon Stadium 2 (USA or Europe) .z64]\n"
               "Without a ROM the launcher shows (ROM, save, Transfer Pak cartridges, graphics, sound, controls).\n"
               "--launcher: show the launcher even when Auto-play is on\n"
               "--safe-mode: the launcher, with the safest renderer selected\n");
        return 0;
    }
    // --launcher: the launcher even with Auto-play on (as holding Shift); --safe-mode: that, and the safest renderer
    // (OpenGL, Metal on macOS; Engine.cpp PORT_SAFE_MODE) for a game window that stays black or crashes
    if (argc > 1 && (strcmp(argv[1], "--launcher") == 0 || strcmp(argv[1], "--safe-mode") == 0)) {
        const bool safe = strcmp(argv[1], "--safe-mode") == 0;
#ifdef _WIN32
        _putenv_s("PORT_FORCE_LAUNCHER", "1");
        if (safe) _putenv_s("PORT_SAFE_MODE", "1");
#else
        setenv("PORT_FORCE_LAUNCHER", "1", 1);
        if (safe) setenv("PORT_SAFE_MODE", "1", 1);
#endif
        argc = 1;
    }
    // The port tells N64 addresses (below 4 GB) from host pointers; keep host allocations above 4 GB (Windows).
    Port_ReserveLowAddressSpace();
    Port_AltSignalStack();
    InstallSignalHandlers();
    // With a ROM argument the game starts right away (scripts, tests, replays), its save where it always was; without
    // one, the launcher (launcher.cpp) asks for the ROM, the save and the Transfer Pak cartridges in the game window.
    std::string romPath = argc > 1 ? argv[1] : "";
    if (!romPath.empty() && !Port::LoadRom(romPath.c_str())) {
        fprintf(stderr, "Could not read ROM '%s'\nUsage: diaulos [path to Pokemon Stadium 2 (USA or Europe) .z64]\n", romPath.c_str());
        return 1;
    }
    if (!romPath.empty() && !RomIsOriginal(romPath)) {
        return 1;
    }
    if (romPath.empty()) {
        Port::UseShipHomeDefaults(); // the save in the data folder (saves/diaulos.flash), as the launcher shows it
        // An empty or cut-off config (an interrupted save) is set aside and the last good copy restored.
        const std::string recovery = Port::RecoverConfigFile(std::filesystem::u8path(Port::AppPath("diaulos.cfg.json")));
        if (!recovery.empty()) fprintf(stderr, "[config] %s\n", recovery.c_str());
    }
    if (!Port::Init()) {
        return 1;
    }
    InstallSignalHandlers();
    if (romPath.empty()) {
        bool restart = false;
        romPath = Port::RunLauncher(Port::GetWindow(), restart);
        if (romPath.empty()) { // closed, or Restart to apply a new renderer (the window only picks one when created)
            if (restart) {
                RelaunchToLauncher();
            }
            fflush(nullptr);
            _exit(0);
        }
        if (!Port::LoadRom(romPath.c_str())) {
            fprintf(stderr, "Could not read ROM '%s'\n", romPath.c_str());
            return 1;
        }
        if (!RomIsOriginal(romPath)) { // (the launcher already checked; the file may have changed since)
            return 1;
        }
    }
    // A European ROM beside the US one: its text and announcer (language_rom.h). The launcher's Language button sets
    // PORT_LANGUAGE_ROM=<path>; the command line can set it too.
    if (const char* langRom = getenv("PORT_LANGUAGE_ROM"); langRom != nullptr && langRom[0] != '\0') {
        const std::string error = Port::LoadLanguageRom(langRom);
        if (!error.empty()) {
            fprintf(stderr, "[language] %s %s: the game stays in English\n", langRom, error.c_str());
        }
    }
    // The announcer: the language ROM's, or another European ROM's the Options' VOICE row picked (language_rom.h)
    Port::LoadAnnouncer(romPath);
    // Mobile Stadium's How to play photos from a Japanese ROM beside the US one (the US ROM's are blank)
    if (const std::string why = Port::LoadHowToPlayPictures(romPath); !why.empty()) {
        fprintf(stderr, "[language] How to play pictures: %s\n", why.c_str());
    }
    // My Room's PIPPI and PURIN posters, Famicom and Super Famicom, from the same Japanese ROM
    if (const std::string why = Port::LoadJapaneseDecorations(romPath); !why.empty()) {
        fprintf(stderr, "[language] Japanese My Room decorations: %s\n", why.c_str());
    }
    // The US ROM's text: English or an AI translation (translation/en.csv), rebuilt into a text archive the Options'
    // Language row can switch in game. PORT_TEXT_LANGUAGE=<es|fr|de|it|pt|jp|ko>, else the setting gPort.TextLanguage (the
    // launcher's Language and the Options' row). A language ROM comes first: it is the official script.
    if (!Port_LangRomActive()) {
        const char* lang = getenv("PORT_TEXT_LANGUAGE");
        const std::string chosen = lang != nullptr ? lang : CVarGetString("gPort.TextLanguage", "");
        if (const std::string error = Port::LoadTextTranslation(chosen.c_str()); !error.empty()) {
            fprintf(stderr, "[language] text %s: %s; English instead\n", chosen.c_str(), error.c_str());
            Port::LoadTextTranslation("");
        }
    }
    Port::EnsureGameFonts(); // (the launcher loads them when it shows)
    Port_Enh_InstallOverlay(Port::GetWindow()->GetGui().get()); // the summary bars beside the picture
    if (!Port::RunShaderWarmup()) {
        fflush(nullptr);
        _exit(0);
    }
    // The resident image's data (asm-side data, src/port/data_lift.c) is in place before the game starts, as the N64's
    // boot code copies it from ROM; fragments are lifted as they load (Port_FragmentLoaded).
    Lift_LoadImage(0);
    Port_LangRomPatchResident();
    Lift_AuditAll();
    Main();
    // The window must be driven from the process's main thread; game threads run on host threads.
    while (Port::PumpFrame()) {
        // RSP tasks queued right after one another are run for up to 4 ms before the window's events are pumped again.
        const auto burstStart = std::chrono::steady_clock::now();
        do {
            Port::PumpRspTasks();
            Port::PumpInterpolation();
        } while (Port::WaitForRspTasks(std::chrono::milliseconds(1)) &&
                 std::chrono::steady_clock::now() - burstStart < std::chrono::milliseconds(4));
    }
    Port::StopDevices();
    // Window closed: end the process at once, as on SIGTERM (static destructors would run while game threads still run).
    Port_InputFinish();
    fflush(nullptr);
    _exit(0);
}

int main(int argc, char** argv) {
#ifdef ENABLE_VULKAN
    try {
        return RunGame(argc, argv);
    } catch (const Fast::VulkanFatalError& e) { // (a failed swapchain, or a device out of memory or lost)
        Port::ExitAfterVulkanFailure(e.what());
    }
#else
    return RunGame(argc, argv);
#endif
}
