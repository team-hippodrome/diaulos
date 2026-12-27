// The download of Showdown's simulator (simulator_setup.h). It needs no git, Node or npm on the computer:
//   1. Node.js from nodejs.org, a fixed version whose SHA-256 is below (npm comes with it)
//   2. the simulator's source from GitHub, at the commit of the pokemon-showdown-stateful submodule
//   3. npm ci: the packages it needs, at the versions and hashes in its package-lock.json, without their install scripts
//   4. node build, then a trial run
// All of it is made in <data folder>/showdown-simulator.part, which becomes showdown-simulator when everything has worked. So
// what is there is always complete, and a stopped or failed download leaves nothing that counts. Folders the player made
// (pokemon-showdown-stateful) are not touched. When the submodule moves, the old download no longer counts either and the
// game offers the new one. What the programs said is in <data folder>/showdown-setup.log.
//
// The downloads go through `curl` and `tar`, which Windows 10 and later, macOS and Linux have.
#include "simulator_setup.h"

#include <SDL3/SDL.h>
#include <ship/core/Context.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>

#include "showdown_battle.h"

namespace fs = std::filesystem;

namespace {

#define NODE_VERSION "v24.24.0"
// https://nodejs.org/dist/<version>/SHASUMS256.txt
struct NodePackage {
    const char *name, *sha256;
    int megabytes;
};
#if defined(__ANDROID__)
constexpr NodePackage kNode = { nullptr, nullptr, 0 };
#elif defined(_WIN32) && (defined(__aarch64__) || defined(_M_ARM64))
constexpr NodePackage kNode = { "win-arm64.zip", "e182bd1026a6811c5ef22d8380dcc0bbb78006f752ee911f830f9b418e0da22f", 34 };
#elif defined(_WIN32)
constexpr NodePackage kNode = { "win-x64.zip", "97cde0e6f2bfc44422cdb37ea507ca06f257b8bd70852ee532d44684e46561fc", 38 };
#elif defined(__APPLE__) && defined(__aarch64__)
constexpr NodePackage kNode = { "darwin-arm64.tar.gz", "a729e07b7a04780eaf657544ab0a6d6c25a64a06f835cbc4caf50d9fe4126e14", 53 };
#elif defined(__APPLE__)
constexpr NodePackage kNode = { "darwin-x64.tar.gz", "584e8ea7a28ae61bd74d550c23883026b6febf7c0def35588a0ff62128875272", 55 };
#elif defined(__linux__) && defined(__x86_64__)
constexpr NodePackage kNode = { "linux-x64.tar.gz", "dde10a3a9dc4b3a942ecd0aef322dd9ed3ad869eebe7988cfba8101efd6ea937", 59 };
#elif defined(__linux__) && defined(__aarch64__)
constexpr NodePackage kNode = { "linux-arm64.tar.gz", "b6f6681e3560e4d61ffbcd6686e25640624276f4b6b28015647bbeee0fb9a5a8", 58 };
#else
constexpr NodePackage kNode = { nullptr, nullptr, 0 };
#endif
#ifdef _WIN32
constexpr const char* kNodeProgram = "node.exe";
constexpr const char* kNpm = "node_modules/npm/bin/npm-cli.js";
#else
constexpr const char* kNodeProgram = "bin/node";
constexpr const char* kNpm = "lib/node_modules/npm/bin/npm-cli.js";
#endif
constexpr int kSourceMegabytes = 6, kPackagesMegabytes = 5, kDiskMegabytes = 300;
constexpr int kDiskNeededMegabytes = 700; // while it is made, archives and npm's cache included
// (PORT_SIMULATOR_COMMIT: the submodule's, from CMakeLists.txt)
constexpr const char* kSource = "https://codeload.github.com/bike-noonwood/pokemon-showdown-stateful/tar.gz/" PORT_SIMULATOR_COMMIT;

std::string Utf8(const fs::path& path) {
    const auto text = path.u8string();
    return std::string(text.begin(), text.end());
}

[[noreturn]] void Fail(const std::string& why) {
    throw std::runtime_error(why);
}

const fs::path& DataFolder() {
    static const fs::path folder = fs::absolute(fs::u8path(Ship::Context::GetAppDirectoryPath()));
    return folder;
}

// ---- SHA-256 (FIPS 180-4) ----

class Sha256 {
  public:
    void Update(const uint8_t* data, size_t size) {
        for (size_t i = 0; i < size; i++) {
            mBlock[mTotal++ % 64] = data[i];
            if (mTotal % 64 == 0) Block();
        }
    }
    std::string Hex() {
        const uint64_t bits = mTotal * 8;
        const uint8_t one = 0x80, zero = 0;
        Update(&one, 1);
        while (mTotal % 64 != 56) Update(&zero, 1);
        for (int i = 7; i >= 0; i--) {
            const uint8_t byte = (uint8_t)(bits >> (i * 8));
            Update(&byte, 1);
        }
        char out[65];
        for (int i = 0; i < 8; i++) snprintf(out + i * 8, 9, "%08x", mState[i]);
        return out;
    }

  private:
    void Block() {
        static constexpr uint32_t k[64] = {
            0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be,
            0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa,
            0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85,
            0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
            0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f,
            0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };
        const auto turn = [](uint32_t v, int n) { return v >> n | v << (32 - n); };
        uint32_t w[64];
        for (int i = 0; i < 16; i++)
            w[i] = (uint32_t)mBlock[i * 4] << 24 | mBlock[i * 4 + 1] << 16 | mBlock[i * 4 + 2] << 8 | mBlock[i * 4 + 3];
        for (int i = 16; i < 64; i++)
            w[i] = w[i - 16] + (turn(w[i - 15], 7) ^ turn(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] +
                   (turn(w[i - 2], 17) ^ turn(w[i - 2], 19) ^ w[i - 2] >> 10);
        auto [a, b, c, d, e, f, g, h] = mState;
        for (int i = 0; i < 64; i++) {
            const uint32_t t1 = h + (turn(e, 6) ^ turn(e, 11) ^ turn(e, 25)) + ((e & f) ^ (~e & g)) + k[i] + w[i];
            const uint32_t t2 = (turn(a, 2) ^ turn(a, 13) ^ turn(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
            h = g, g = f, f = e, e = d + t1, d = c, c = b, b = a, a = t1 + t2;
        }
        const uint32_t add[8] = { a, b, c, d, e, f, g, h };
        for (int i = 0; i < 8; i++) mState[i] += add[i];
    }

    std::array<uint32_t, 8> mState = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    uint8_t mBlock[64];
    uint64_t mTotal = 0;
};

std::string Sha256File(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::vector<char> chunk(1 << 16);
    Sha256 sha;
    while (in.read(chunk.data(), (std::streamsize)chunk.size()), in.gcount() > 0) sha.Update((const uint8_t*)chunk.data(), (size_t)in.gcount());
    return sha.Hex();
}

// ---- the work ----

std::atomic<int> gState = SIMULATOR_SETUP_IDLE, gStep = 0;
std::atomic<bool> gCancel = false;
bool gAgain = false;    // the player said yes again while the cancelled one was still ending (gMutex)
std::mutex gMutex;
std::string gError;     // (gMutex)
fs::path gDownload;     // the file being downloaded (gMutex)

struct Cancelled {};

class Setup {
  public:
    explicit Setup(const fs::path& data) : mData(data), mPart(data / "showdown-simulator.part"), mLog(data / "showdown-setup.log", std::ios::binary | std::ios::trunc) {}

    void Run() {
        std::error_code error;
        Remove(mPart);
        fs::create_directories(mPart / "node", error);
        fs::create_directories(mPart / "simulator", error);
        if (!fs::is_directory(mPart / "simulator", error)) Fail("the data folder cannot be written to");
        if (const auto space = fs::space(mPart, error); !error && space.available < (uintmax_t)kDiskNeededMegabytes << 20)
            Fail("there is not enough free disk space (" + std::to_string(kDiskNeededMegabytes) + " MB)");

        gStep = SIMULATOR_STEP_NODE;
        const std::string archive = std::string("node-" NODE_VERSION "-") + kNode.name;
        Download("https://nodejs.org/dist/" NODE_VERSION "/" + archive, archive);
        if (Sha256File(mPart / archive) != kNode.sha256) Fail("the download of Node.js was damaged");
        Unpack(archive, "node");
        const std::string node = Utf8(mPart / "node" / kNodeProgram);
        if (!fs::exists(mPart / "node" / kNpm, error)) Fail("Node.js could not be unpacked");

        gStep = SIMULATOR_STEP_SOURCE;
        Download(kSource, "simulator.tar.gz");
        Unpack("simulator.tar.gz", "simulator");
        if (!fs::exists(mPart / "simulator" / "package-lock.json", error)) Fail("the simulator could not be unpacked");

        gStep = SIMULATOR_STEP_PACKAGES;
        Program({ node, Utf8(mPart / "node" / kNpm), "ci", "--omit=dev", "--ignore-scripts", "--no-audit", "--no-fund", "--no-update-notifier",
                  "--cache", Utf8(mPart / "npm-cache") }, "simulator");
        if (!fs::exists(mPart / "simulator" / "node_modules" / "esbuild", error)) Fail("the simulator's packages could not be downloaded");

        gStep = SIMULATOR_STEP_BUILD;
        Program({ node, "build" }, "simulator");
        const std::string trial = Program({ node, "-e", "if (require('./dist/sim').Dex.mod('gen2stadium2').species.get('mew').exists) console.log('it works')" }, "simulator");
        if (trial.find("it works") == std::string::npos) Fail("the simulator could not be built");

        // only Node itself is needed from now on
        for (const char* name : { "npm-cache", "node/include", "node/share", "node/lib", "node/node_modules" }) Remove(mPart / name);
        for (const std::string& name : { archive, std::string("simulator.tar.gz") }) Remove(mPart / name);
        std::ofstream(mPart / "commit.txt", std::ios::binary) << PORT_SIMULATOR_COMMIT;
        if (gCancel) throw Cancelled();
        Remove(mData / "showdown-simulator");
        for (int attempt = 0;; attempt++) { // (on Windows a virus scanner can still be reading the new files)
            fs::rename(mPart, mData / "showdown-simulator", error);
            if (!error) break;
            if (attempt == 20) Fail("the finished folder could not be renamed: " + error.message());
            SDL_Delay(500);
        }
    }

    void CleanUp() {
        Remove(mPart);
    }

    void Note(const std::string& text) {
        mLog << text << "\n" << std::flush;
    }

  private:
    static void Remove(const fs::path& path) {
        std::error_code error;
        for (int attempt = 0; attempt < 5; attempt++) {
            fs::remove_all(path, error);
            if (!error) return;
            SDL_Delay(200);
        }
    }

    void Download(const std::string& url, const std::string& name) {
        {
            const std::lock_guard lock(gMutex);
            gDownload = mPart / name;
        }
        const std::string said = Program({ "curl", "-q", "--fail", "--location", "--silent", "--show-error", "--retry", "2", "--connect-timeout", "20",
                                           "--speed-limit", "1000", "--speed-time", "60", "--write-out", "done %{http_code}", "--output", name, url }, "");
        {
            const std::lock_guard lock(gMutex);
            gDownload.clear();
        }
        if (said.find("done 200") == std::string::npos || said.find("curl: (") != std::string::npos) {
            const size_t at = said.rfind("curl: (");
            Fail("the download failed" + (at == std::string::npos ? "" : ": " + said.substr(at, said.find_first_of("\r\n", at) - at)));
        }
    }

    void Unpack(const std::string& archive, const std::string& folder) {
        std::string tar = "tar";
#ifdef _WIN32 // Windows' own, not a GNU tar in front of it, which reads no .zip
        if (const char* root = SDL_getenv("SystemRoot"); root != nullptr) tar = std::string(root) + "\\System32\\tar.exe";
#endif
        Program({ tar, "-xf", "../" + archive, "--strip-components=1" }, folder);
    }

    // Runs a program in one of the folders until it ends; returns what it printed. (A program in the background, which has
    // no window on Windows, gives no exit code: the callers look at what it has made)
    std::string Program(const std::vector<std::string>& command, const std::string& folder) {
        std::vector<const char*> args;
        for (const std::string& arg : command) {
            args.push_back(arg.c_str());
            mLog << arg << ' ';
        }
        mLog << std::endl;
        args.push_back(nullptr);
        SDL_PropertiesID props = SDL_CreateProperties();
        SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, args.data());
        SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true);
        SDL_SetStringProperty(props, SDL_PROP_PROCESS_CREATE_WORKING_DIRECTORY_STRING, Utf8(mPart / folder).c_str());
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROCESS_STDIO_NULL);
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
        SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_TO_STDOUT_BOOLEAN, true);
        SDL_Process* process = SDL_CreateProcessWithProperties(props);
        SDL_DestroyProperties(props);
        if (process == nullptr) {
            Note(SDL_GetError());
            Fail("the program " + Utf8(fs::u8path(command[0]).filename()) + " could not be started");
        }
        std::string said;
        SDL_IOStream* out = SDL_GetProcessOutput(process);
        for (;;) {
            char chunk[4096];
            const size_t n = SDL_ReadIO(out, chunk, sizeof chunk);
            said.append(chunk, n);
            mLog.write(chunk, (std::streamsize)n) << std::flush;
            if (gCancel) {
                SDL_KillProcess(process, true);
                SDL_WaitProcess(process, true, nullptr);
                SDL_DestroyProcess(process);
                throw Cancelled();
            }
            if (n > 0) continue;
            if (SDL_GetIOStatus(out) != SDL_IO_STATUS_NOT_READY) break;
            SDL_Delay(20);
        }
        SDL_WaitProcess(process, true, nullptr);
        SDL_DestroyProcess(process);
        mLog << std::endl;
        return said;
    }

    const fs::path mData, mPart;
    std::ofstream mLog;
};

int WorkOnce(const fs::path& data) {
    Setup setup(data);
    try {
        setup.Run();
        setup.Note("done");
        return SIMULATOR_SETUP_DONE;
    } catch (const Cancelled&) {
        setup.Note("cancelled");
        setup.CleanUp();
        return SIMULATOR_SETUP_IDLE;
    } catch (const std::exception& e) {
        setup.Note(std::string("failed: ") + e.what());
        fprintf(stderr, "[showdown] the simulator could not be set up: %s\n", e.what());
        setup.CleanUp();
        const std::lock_guard lock(gMutex);
        gError = e.what();
        return SIMULATOR_SETUP_FAILED;
    }
}

void Work(fs::path data) {
    for (;;) {
        const int state = WorkOnce(data);
        const std::lock_guard lock(gMutex);
        gDownload.clear();
        if (!gAgain || state == SIMULATOR_SETUP_DONE) {
            gState = state;
            return;
        }
        gAgain = gCancel = false;
        gStep = SIMULATOR_STEP_NODE;
    }
}

} // namespace

fs::path SimulatorSetup::Simulator() {
    std::string commit;
    std::getline(std::ifstream(DataFolder() / "showdown-simulator" / "commit.txt", std::ios::binary), commit);
    return commit == PORT_SIMULATOR_COMMIT ? DataFolder() / "showdown-simulator" / "simulator" : fs::path();
}

std::string SimulatorSetup::Node() {
    return Simulator().empty() ? "" : Utf8(DataFolder() / "showdown-simulator" / "node" / kNodeProgram);
}

int SimulatorSetup::RunInConsole() {
    static const char* const steps[SIMULATOR_STEPS] = { "downloading Node.js", "downloading the simulator", "downloading its packages", "building it" };
    if (ShowdownCup::Missing().empty()) {
        printf("The simulator and Node are there already.\n");
        return 0;
    }
    Port_SimulatorSetup_Begin();
    SimulatorSetupStatus status;
    for (int step = -1; Port_SimulatorSetup_Status(&status), status.state == SIMULATOR_SETUP_RUNNING; SDL_Delay(50)) {
        if (status.step == step) continue;
        step = status.step;
        printf("%d/%d %s\n", step + 1, (int)SIMULATOR_STEPS, steps[step]);
        fflush(stdout);
    }
    const std::string missing = ShowdownCup::Missing();
    printf("%s\n", status.state != SIMULATOR_SETUP_DONE ? status.error : missing.empty() ? "The simulator is ready." : missing.c_str());
    return status.state == SIMULATOR_SETUP_DONE && missing.empty() ? 0 : 1;
}

extern "C" {

int Port_SimulatorSetup_Needed(void) {
    return kNode.name != nullptr && !ShowdownCup::Missing().empty();
}

int Port_SimulatorSetup_DownloadMegabytes(void) {
    return kNode.megabytes + kSourceMegabytes + kPackagesMegabytes;
}

int Port_SimulatorSetup_DiskMegabytes(void) {
    return kDiskMegabytes;
}

void Port_SimulatorSetup_Begin(void) {
    if (kNode.name == nullptr) return;
    const std::lock_guard lock(gMutex);
    if (gState == SIMULATOR_SETUP_RUNNING) {
        gAgain = gCancel;
        return;
    }
    gAgain = gCancel = false;
    gStep = SIMULATOR_STEP_NODE;
    gState = SIMULATOR_SETUP_RUNNING;
    std::thread(Work, DataFolder()).detach(); // (if the game is closed, the next download starts by removing the rest)
}

void Port_SimulatorSetup_Cancel(void) {
    const std::lock_guard lock(gMutex);
    gCancel = true;
    gAgain = false;
}

void Port_SimulatorSetup_Status(SimulatorSetupStatus* status) {
    const std::lock_guard lock(gMutex);
    *status = {};
    status->state = gCancel && !gAgain && gState == SIMULATOR_SETUP_RUNNING ? SIMULATOR_SETUP_IDLE : gState.load(); // (it is ending)
    status->step = gAgain ? SIMULATOR_STEP_NODE : gStep.load();
    std::error_code error;
    if (!gDownload.empty() && !gAgain)
        if (const auto size = fs::file_size(gDownload, error); !error) status->megabytes = (int)(size / 1000000);
    if (status->state == SIMULATOR_SETUP_FAILED) SDL_strlcpy(status->error, gError.c_str(), sizeof status->error);
}

} // extern "C"
