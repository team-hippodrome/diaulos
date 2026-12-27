// PORT_BOOT_SCENE=<spec>: boot straight into a game scene (docs/BOOT_SCENE.md).
//
// A route (tools/screen_diff, PORT_REPLAY) that needs a scene deep in the menus would otherwise replay every menu press
// from the title screen. With this the game runs its normal boot (the N64 logo and the boot diorama, which are input
// independent) and then, where Game_State17_Boot hands over to the title screen, enters the requested scene through
// the game's own scene switch:
//   state:<n>             Game_SetState(n): the top-level state machine (Game_Thread, 65820.c) runs state n's handler
//   scene:<case>[:<arg>]  the title screen's command word 2 | case << 8 | arg << 16, which the command loop
//                         (Game_State01_TitleLoop) hands to Title_RunSceneCommand(case, arg), the dispatcher that starts a scene
//   debug:<n>             the debug menu's choice n (1-16; 17 on: the port's rows, debug_menu_extras.c), run by its driver (Game_State11_DebugMenu, 65820.c)
//   minigame:<id>         the Mini-Game Select's choice id (0-11), run by Game_State10_MiniGames instead of the select screen
//   credits               the ending: Game_RunEnding, which the cup states (Game_State15_Run) run when a cup is won: the
//                         demo scene (fragment 67, mode 2) that loads the resources the credits (fragment 66) read,
//                         then the credits. (scene:13 starts the credits alone; see docs/BOOT_SCENE.md)
// Nothing is entered by calling a fragment's entry point directly, and when the scene returns the game goes on as it
// does after a scene entered by menu (back to the command loop, the main menu or the debug menu).
//
// The jump happens once, at the same retrace on every run (the boot does not depend on input), so an input recording
// made with PORT_BOOT_SCENE set replays in sync with the same value. New recordings get a "# boot scene <spec>" line;
// replaying one with another value (or none, or a recording without the line with a value) stops the run.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "DiaulosPort.h"

extern "C" {
// (the game's, game/src/65820.c; only the names are needed, so no game header)
int Game_SetState(int value);
int Game_RunEnding(void); // the ending (69F70.c)
}

namespace {
enum class Kind { None, State, Scene, Debug, Minigame, Credits };

struct Spec {
    Kind kind = Kind::None;
    int a = 0;   // state / case / debug choice / minigame id
    int arg = 0; // scene: the dispatcher's argument
    std::string text; // canonical spelling (what a recording's header holds)
};

bool ParseInt(const char* s, int* out, int lo, int hi) {
    char* end = nullptr;
    long v = strtol(s, &end, 0);
    if (end == s || *end != '\0' || v < lo || v > hi) return false;
    *out = (int)v;
    return true;
}

Spec Parse(const char* env) {
    Spec s;
    std::string e(env);
    std::string head = e.substr(0, e.find(':'));
    std::string rest = e.find(':') == std::string::npos ? "" : e.substr(e.find(':') + 1);
    bool ok = false;
    char buf[64];
    if (head == "state") {
        // 17 is the boot itself, 12 is an empty handler that never leaves (Game_State12_Nop), 0 and above 19 are not
        // states (Game_Thread's switch ignores them and spins)
        ok = ParseInt(rest.c_str(), &s.a, 1, 19) && s.a != 17 && s.a != 12;
        s.kind = Kind::State;
        snprintf(buf, sizeof buf, "state:%d", s.a);
    } else if (head == "scene") {
        std::string c = rest.substr(0, rest.find(':'));
        std::string a = rest.find(':') == std::string::npos ? "0" : rest.substr(rest.find(':') + 1);
        ok = ParseInt(c.c_str(), &s.a, 0, 255) && ParseInt(a.c_str(), &s.arg, 0, 255);
        s.kind = Kind::Scene;
        snprintf(buf, sizeof buf, "scene:%d:%d", s.a, s.arg);
    } else if (head == "debug") {
        ok = ParseInt(rest.c_str(), &s.a, 1, 16 + Port_DebugMenu_ExtraCount()); // 17+: the port's rows
        s.kind = Kind::Debug;
        snprintf(buf, sizeof buf, "debug:%d", s.a);
    } else if (head == "credits") {
        ok = rest.empty() && e == "credits";
        s.kind = Kind::Credits;
        snprintf(buf, sizeof buf, "credits");
    } else if (head == "minigame") {
        ok = ParseInt(rest.c_str(), &s.a, 0, 11);
        s.kind = Kind::Minigame;
        snprintf(buf, sizeof buf, "minigame:%d", s.a);
    }
    if (!ok) {
        fprintf(stderr,
                "[boot-scene] cannot use PORT_BOOT_SCENE=%s (state:<1-19 but 12 and 17>, scene:<case 0-255>[:<arg>], "
                "debug:<1-16, 17+ the port's rows>, minigame:<0-11>, credits)\n",
                env);
        exit(2);
    }
    s.text = buf;
    return s;
}

const Spec& Requested() {
    static const Spec spec = [] {
        const char* e = getenv("PORT_BOOT_SCENE");
        return e != nullptr && *e != '\0' ? Parse(e) : Spec();
    }();
    return spec;
}

// what the game still has to do for the spec; each is taken once, by the game thread
bool gCommandPending = false;
bool gDebugPending = false;
bool gMinigamePending = false;
bool gApplied = false;
} // namespace

extern "C" {

// The canonical spelling of PORT_BOOT_SCENE ("" when unset), for the recording's header.
const char* Port_BootSceneSpec(void) {
    return Requested().text.c_str();
}

// InputInit's check of a replayed recording: its "# boot scene" line (NULL when it has none) against PORT_BOOT_SCENE.
// A recording made with a scene jump starts its inputs after the jump, so playing it without the jump (or with a
// different one) puts them into the wrong screens.
void Port_BootSceneCheckReplay(const char* file, const char* header) {
    const std::string have = header != nullptr ? header : "";
    const std::string want = Requested().text;
    if (have == want) {
        return;
    }
    const char* off = getenv("PORT_BOOT_SCENE_CHECK");
    bool warnOnly = off != nullptr && atoi(off) == 0;
    fprintf(stderr, "[boot-scene] %s: %s recorded with PORT_BOOT_SCENE=%s but this run has %s%s\n", warnOnly ? "WARNING" : "ERROR", file,
            have.empty() ? "(none)" : have.c_str(), want.empty() ? "(none)" : want.c_str(),
            warnOnly ? " (PORT_BOOT_SCENE_CHECK=0: going on, expect the replay to be out of sync)" : ": set PORT_BOOT_SCENE to the recorded value (or PORT_BOOT_SCENE_CHECK=0 to ignore)");
    if (!warnOnly) {
        exit(2);
    }
}

// Game_State17_Boot's last step, after the logos and the diorama and right after it set state 1 (the title screen).
void Port_BootSceneApply(void) {
    const Spec& s = Requested();
    if (s.kind == Kind::None || gApplied) {
        return; // (Game_State17_Boot also runs after the attract-mode battles: only the first time counts)
    }
    gApplied = true;
    fprintf(stderr, "[boot-scene] frame %llu: entering %s\n", (unsigned long long)Port_ViTick(), s.text.c_str());
    switch (s.kind) {
        case Kind::State:
            if (s.a != 1) Game_SetState(s.a);
            break;
        case Kind::Scene:
            gCommandPending = true; // the command loop (state 1) takes it instead of running the title screen
            break;
        case Kind::Debug:
            gDebugPending = true;
            Game_SetState(11); // Game_State11_Options: the debug menu's driver
            break;
        case Kind::Minigame:
            gMinigamePending = true;
            Game_SetState(10); // Game_State10_MiniGames: Mini-Game Select
            break;
        case Kind::Credits:
            Game_RunEnding(); // (then the title screen, as after the cup states)
            break;
        case Kind::None:
            break;
    }
}

// Game_RunTitleScreen (the title screen): the command word to return instead of running the title, once.
int Port_BootSceneCommand(unsigned* command) {
    if (!gCommandPending) return 0;
    gCommandPending = false;
    const Spec& s = Requested();
    *command = 2u | ((unsigned)s.a << 8) | ((unsigned)s.arg << 16);
    fprintf(stderr, "[boot-scene] frame %llu: title command 0x%06x = Title_RunSceneCommand(%d, %d)\n", (unsigned long long)Port_ViTick(), *command,
            s.a, s.arg);
    return 1;
}

// Game_State11_Options: whether the debug menu's driver is to run for the jump (it does so without the debug menu patch).
int Port_BootSceneDebugPending(void) {
    return gDebugPending ? 1 : 0;
}

// Game_State11_DebugMenu: the choice to run before the debug menu first comes up (-1: none).
int Port_BootSceneDebugChoice(void) {
    if (!gDebugPending) return -1;
    gDebugPending = false;
    fprintf(stderr, "[boot-scene] frame %llu: debug menu choice %d\n", (unsigned long long)Port_ViTick(), Requested().a);
    return Requested().a;
}

// Game_State10_MiniGames: the state to start the mini-game loop in instead of the select screen (-1).
int Port_BootSceneMinigame(int selectState) {
    if (!gMinigamePending) return selectState;
    gMinigamePending = false;
    fprintf(stderr, "[boot-scene] frame %llu: mini-game %d\n", (unsigned long long)Port_ViTick(), Requested().a);
    return Requested().a;
}

} // extern "C"
