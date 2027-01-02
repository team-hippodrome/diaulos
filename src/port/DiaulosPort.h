#ifndef DIAULOS_PORT_H
#define DIAULOS_PORT_H

// The boundary between the vendored game (game/) and the port (src/port/, the libultraship fork).
//
// Every function that crosses that boundary is declared here, once, in both directions:
//   - the port's services the game calls (most of this file), and
//   - the hooks the game implements for the port (the last section).
// Game files that use any of it include this header ("DiaulosPort.h"); the port files that implement it include it
// too, so the compiler checks each definition against the declaration the other side sees.
//
// Rules for this header:
//   - Declare a boundary function here instead of with a local `extern` in a .c/.cpp file.
//   - Use only <stdint.h>/<stddef.h> types: the game sees its SDK shim (src/port/sdk) and the port sees
//     libultraship's headers, and both must be able to include this file.
//   - Port-internal functions (called only between files in src/port/) belong in the port's own headers.
//   - The libultra replacements the game reaches through SDK names (port_osGetTime and the like) stay in
//     src/port/sdk/port_compat.h, next to the #defines that route the SDK names to them.

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

// ---------------------------------------------------------------------------------------------------------------------
// Timing and pacing (src/port/os_devices.cpp)
// ---------------------------------------------------------------------------------------------------------------------

// Retraces (N64 vertical blanks) since boot, on the port's clock: virtual in lockstep mode.
uint64_t Port_ViTick(void);
// For a game loop that spins until another thread finishes (Audio_WaitForIdle): lets the other threads run. In
// lockstep mode it waits for the next retrace, since a spinning thread keeps the virtual clock (and so the audio
// thread's frames) from advancing.
void Port_SpinWait(void);
// The GB Player's busy waits for its Transfer Pak thread (gb_pak.c, gb_emu_frame.c, gb_emu_draw.c): with the Transfer
// Pak at the console's speed (Port_TpakTiming) each spin waits a little in virtual time so that thread can run.
void Port_GbIoSpin(void);
int Port_TpakTiming(void);
// The launcher's battle debug aid (Debug on): the COM side at 1 HP. Also PORT_DEBUG_WEAK_COM=1.
int Port_DebugWeakCom(void);
// Whether the N64 logo's hold is paced by retraces (PORT_PACED_LOGO_HOLD, or a replayed recording; n64_logo.c).
int Port_PacedLogoHold(void);
// Zero's N64 logo: draw it every retrace through its one-second hold (os_devices.cpp, "# zero logo hold").
int Port_ZeroLogoHold(void);
// The N64's loading time where the game's timing counts on it (the boot diorama's model loads, which the music is
// timed around), as waits; off when replaying an input recording made before them.
int Port_LoadWaits(void);
// PORT_BOOT_SCENE=<spec> (boot_scene.cpp, docs/BOOT_SCENE.md): boot straight into a scene through the game's own scene
// switch. The canonical spec ("" when unset) goes into recordings (# boot scene); a replay with another value stops.
const char* Port_BootSceneSpec(void);
void Port_BootSceneCheckReplay(const char* file, const char* header);
// The hooks in the game's scene switch (Game_State17_Boot, Game_RunTitleScreen, Game_State11_DebugMenu, Game_State10_MiniGames).
void Port_BootSceneApply(void);
int Port_BootSceneCommand(unsigned* command);
int Port_BootSceneDebugPending(void);
int Port_BootSceneDebugChoice(void);
// The debug menu's rows the port adds after the ROM's 16 (debug_menu_extras.c): fragment68 draws them, the driver
// (Game_State11_DebugMenu) runs choice 17 + index.
int Port_DebugMenu_ExtraCount(void);
const char* Port_DebugMenu_ExtraName(int index);
void Port_DebugMenu_RunExtra(int index);
// The debug menu's Battle Debug (debug_battle.c): whether its battle runs, and battle prep's table load
// (fragment20_1280F0.c), which serves the extra castle trainers' rows.
int Port_BattleDebug_Active(void);
int Port_BattleDebug_TakePlayerRoll(void);
void* Port_BattleDebug_LoadTable(void* archive, int file);
// The debug menu's Move Debug (debug_move.c): one Pokémon and one move on both sides of a classroom battle, so the
// move plays both ways (its user's animation, then the same Pokémon's hit reaction). While its battle runs, every
// move hits, no HP or PP is lost and status is cured before each action (cheats_battle.c); L + R together ends it.
int Port_MoveDebug_Active(void);
void Port_MoveDebug_WriteTeam(unsigned char* row);
int Port_MoveDebug_WantsExit(void);
void Port_BattleDebug_PlayMoveDebug(void);
int Port_BootSceneMinigame(int selectState);
// The display worker's frame buffer for the task it submits (dp_intro.c DisplayTask_Submit), so a scene's new frame
// buffer is known before its first swap.
void Port_NoteFrameBuffer(const void* fb);

// ---------------------------------------------------------------------------------------------------------------------
// Audio (src/port/os_devices.cpp, sound_settings.cpp, audio_hle.cpp, gb_audio_out.cpp)
// ---------------------------------------------------------------------------------------------------------------------

// The game's sound engine runs unless switched off (PORT_GAME_AUDIO=0, or replaying an input recording made before
// the engine was ported). Off, its entry points return at once as they did then.
int Port_GameAudio(void);
#define PORT_AUDIO_OFF() (!Port_GameAudio())
// The launcher's Sound volumes for the parts of the mix (src/port/sound_settings.cpp).
#define PORT_SOUND_MUSIC 0
#define PORT_SOUND_EFFECTS 1
#define PORT_SOUND_VOICES 2
// One part's gain in Q15 (32768: as the game plays it).
// Called by the game's mixer. For music and effects it scales the music player's voice volume (which the synthesizer
// squares), for voices the samples: the result is the same amplitude curve, (slider/100)^2.
int Port_SoundPartGainQ15(int part);
// Records an audio command's full host pointer in a side table keyed by the command's slot; returns the 32-bit value
// the command carries (game/src/libnaudio/n_abi.h PORT_ACMD_ADDR).
unsigned int Port_AcmdAddr(void* cmd, uintptr_t addr, int kind);
// One mixed Game Boy Tower buffer: 16-bit stereo samples in host byte order.
void Port_GbAudioSubmit(const void* samples, uint32_t bytes);
// Bytes still queued in the host's Game Boy Tower sound output.
uint32_t Port_GbAudioQueuedBytes(void);

// ---------------------------------------------------------------------------------------------------------------------
// Input and saves (src/port/os_devices.cpp)
// ---------------------------------------------------------------------------------------------------------------------

// The controllers plugged in, as osContInit's controller bits: 1 always, 2-4 as the launcher's Controls panel,
// PORT_CONTROLLERS or a replayed recording say.
int Port_ControllerBits(void);
// LZ (hippodrome-utils docs/specs/LZ_BUTTON.md): a button the N64 pad does not have, on the left trigger (Z is on the
// right one). libultraship sets it in the pad's spare bit 0x0040; osContGetReadData takes it out again, so the game never
// sees it as LZ: it reads as a second Z everywhere, except where an enhancement claims it (Port_LZClaim, every frame
// it wants it: the hue choice's Pokémon card, where LZ toggles shiny). Port_LZPressed: 1 when LZ went down on
// controller `pad` (0-3) between the game's last two pad reads (the game's own "pressed" edge for its buttons).
#define PORT_BTN_LZ 0x0040
int Port_LZPressed(int pad);
void Port_LZClaim(void);
// The combo button (hippodrome-utils docs/specs/COMBO_BUTTON.md, hippodrome/combo_button.h): osContGetReadData passes
// every read through hu_combo_update. The battle says where controller `pad` (0-3) is, every frame (`context`: an
// hu_combo_context), and draws the combo's glyphs while Port_ComboActive(pad) is 1 (Map, a pick menu, LZ held).
void Port_ComboContext(int pad, int context);
int Port_ComboActive(int pad);
// Analog to digital (hippodrome-utils docs/specs/ANALOG_TO_DIGITAL.md, enhancements.h): the stick also works as the
// D-pad. The game has this itself (ControllerState.flags bit 0: past half tilt the stick sets the D-pad bits, in
// Cont_ReadInputs) but turns it on only on some screens (the debug menu, My Room's menus, some mini-games); the port turns
// it on everywhere else. Code that reads the stick itself (a mini-game, My Room's cursor, a camera, the hue choice's
// card) claims its axes every frame it reads them (Port_StickClaim), and there the stick stays the game's own.
// Port_StickDpadAxes: the axes to fold into the D-pad at this pad read (0 when the setting is off); Cont_ReadInputs calls
// it once per read.
// The claims are hippodrome/analog_dpad.h's (hu_input_claims, which keeps LZ's too): Port_InputClaimsRead is called
// once per controller read (osContGetReadData) and returns 1 while LZ is claimed; Port_StickDpadAxes then gives that
// read's axes, so Cont_ReadInputs calls it after osContGetReadData.
#define PORT_STICK_X 1  // HU_STICK_X
#define PORT_STICK_Y 2  // HU_STICK_Y
#define PORT_STICK_XY (PORT_STICK_X | PORT_STICK_Y)
void Port_StickClaim(int axes);
int Port_StickDpadAxes(void);
int Port_InputClaimsRead(void);
// Bracket a multi-page flash write (save_data.c): the save file is written once, at the end, if anything changed.
void Port_BeginFlashBankWrite(void);
void Port_EndFlashBankWrite(void);
void Port_BeginSramWrite(void); // brackets one chunked SRAM transfer: the save file is written once, at the end
void Port_EndSramWrite(void);
// The flash save's path (UTF-8): enhancements keep their side files beside it (<save>.hue).
const char* Port_FlashFilePath(void);
// Whether another program changed the save of the Game Boy game on controller `port` (0-3) since the game started
// (src/port/transfer_pak.cpp): its cartridge reports errors until the next start.
int Port_GbSaveDisturbed(int port);
// The cup or castle run that is suspended when that stops the game (enhancements/suspend_on_changed_save.c).
// RunState: the cup's or castle's driver enters this state (0: it ends). BattleResult: its result screen comes up, with
// this battle prep block. ForChangedSave: the Transfer Pak error for `port` comes up (does nothing for a real one).
void Port_SuspendRunState(int state);
void Port_SuspendBattleResult(const unsigned char* prep);
void Port_SuspendForChangedSave(int port);

// ---------------------------------------------------------------------------------------------------------------------
// Graphics and data translation (src/port/gfx_translate.cpp, interp.cpp, gb_core.c, libultraship fork)
// ---------------------------------------------------------------------------------------------------------------------

// Whether p points into raw ROM-loaded data (N64 byte order, 32-bit addresses) rather than a host-converted copy.
int Port_IsRawData(const void* p);
// A texture/palette descriptor in model data, converted to the host layout (pointer-sized address field).
void* Port_ConvertDesc(void* link);
// Element idx of an array of texture descriptors: 12 bytes apart in ROM data, hostStride apart in host copies.
void* Port_DescAt(void* base, int idx, size_t hostStride);
// Element idx of an array of Stadium Zero GeoPalette descriptors, in the host layout.
void* Port_PaletteDescAt(void* base, int idx);
// The game's segment or fragment maps changed: drop translated display lists, vertices and matrices.
void Port_GfxFlushCache(void);
// A RAM range was freed: forget render targets that lived in it (libultraship fork, interpreter.cpp).
void Port_GfxForgetRenderTargets(const void* start, size_t size);
// Frame interpolation (src/port/interp.cpp): a new frame's display-list buffer, the scene-graph node being drawn.
void Port_InterpBeginFrame(const void* dlStart);
void Port_InterpNode(const void* node);
void Port_InterpSubject(const void* object, const void* kind, unsigned int id);
// The same nodes are drawn again in this frame (an arena mod's mirror image, pass 1): their matrices are matched with that
// pass's of the frame before. 0: the ordinary drawing.
void Port_InterpPass(unsigned int pass);

// ---------------------------------------------------------------------------------------------------------------------
// Widescreen (src/port/Engine.cpp, os_devices.cpp, libultraship fork interpreter.cpp)
// ---------------------------------------------------------------------------------------------------------------------

// A horizontal view half-angle (binary angle, 0x10000 = 360 degrees) widened for the picture's shape: unchanged at
// 4:3, wider at 16:9. For game checks of what the camera sees, which assume the N64's 4:3 picture.
int16_t Port_WidenViewAngle(int16_t angle);
// Show the game 4:3 (bars at the sides) while on is set, whatever the Screen setting: for scenes made only for the 4:3
// picture (69F70.c, the ending's parade and credits). Nothing changes at 4:3.
void Port_ForceClassicAspect(int on);
// Horizontal camera spans follow the projection's width relative to the original 4:3 view.
float Port_WidenViewSpan(float span);
// N64 pixels beside the 4:3 frame on each side of a widescreen picture (0 at 4:3).
int Port_WideMarginN64(void);
float Port_WideMarginN64Exact(void); // the same, not rounded up
// The x of a node of the battle's camera-facing effect grids (Hypnosis' swirl: RippleGrid16, PhaseGrid16,
// FlatGrid16) for the picture's shape: unchanged at 4:3, wider in widescreen so the grid covers the whole picture.
float Port_WidenEffectGridX(float x);
// The battle's two portrait cameras (CameraNode*): their portraits are anchored like the HUD when drawn
// (battle_engine_main.c Battle_FillActivePokemonThumbnail); set by the battle every frame it draws its HUD; a
// registration older than a few frames no longer counts.
void Port_SetHudAnchorCameras(const void* left, const void* right);
int Port_HudAnchorSide(const void* camera); // -1 left, 1 right, 0 none

// Display-list markers the libultraship fork reads (no-op tags on the N64's microcode). They expand to gDPNoOpTag3,
// so they need the game's GBI headers where they are used.
// Full-screen 2D effects made for the 4:3 picture (the battle's strip wipe): the textured rectangles between these
// markers are stretched over the whole width of a widescreen picture (interpreter.cpp sWideRects).
#define gDPPortWideRectsBegin(pkt) gDPNoOpTag3(pkt, 0x50, 0, 1)
#define gDPPortWideRectsEnd(pkt) gDPNoOpTag3(pkt, 0x50, 0, 0)
// Preserve the CPU pixels of the next color image before a GPU blend (interpreter.cpp RttInitialize).
#define gDPPortPreserveColorImage(pkt) gDPNoOpTag3(pkt, 0x51, 0, 1)
// The battle HUD in a widescreen picture: what is drawn between these markers moves to the left or right edge of the
// picture (by the margin beside the 4:3 frame) and is not cut at the 4:3 sides (interpreter.cpp sAnchor), so the
// status boxes, portraits and menus slide in from the screen's edges. Nothing changes at 4:3.
#define gDPPortAnchorLeft(pkt) gDPNoOpTag3(pkt, 0x52, 0, 1)
#define gDPPortAnchorRight(pkt) gDPNoOpTag3(pkt, 0x52, 0, 2)
#define gDPPortAnchorEnd(pkt) gDPNoOpTag3(pkt, 0x52, 0, 0)
// Not moved, only not cut at the 4:3 sides (what runs off the N64 screen's edge runs on to the picture's edge); end it
// with gDPPortAnchorEnd.
#define gDPPortNoCut(pkt) gDPNoOpTag3(pkt, 0x52, 0, 3)
// The main picture is a 3D scene's even where 2D drawing comes first: a backdrop of full-screen rectangles drawn
// before any 3D (the Elite Four room's sky, battle_engine_main.c Battle_DrawStageBackdrop) must not make the frame a
// 2D screen, which widescreen keeps inside the 4:3 area (interpreter.cpp s2DRectArea). Nothing changes at 4:3.
#define gDPPort3DScene(pkt) gDPNoOpTag3(pkt, 0x53, 0, 1)

// ---------------------------------------------------------------------------------------------------------------------
// Code and fragments (src/port/port_platform.c, generated by tools/gen_frag_sections.py and gen_fragment_thunks.py)
// ---------------------------------------------------------------------------------------------------------------------

// Web build: whether addr is a WebAssembly function-table index rather than an N64 address.
int Port_IsHostFunction(uintptr_t addr);
// Restores a fragment's .data/.bss as the N64 did on every load (generated frag_sections.c).
void Port_FragmentResetData(void* entry);
// Web build: a thunk of FragmentEntry's type for a fragment entry (generated fragment_thunks.c).
void* Port_FragmentCallable(void* entry);

// ---------------------------------------------------------------------------------------------------------------------
// Debug logging and tracing (src/port/stubs.c, xcheck.cpp); all off unless their PORT_* environment switch is set
// ---------------------------------------------------------------------------------------------------------------------

void Port_LogAlloc(void* p, int n, void* caller);
void Port_LogF2L(float mf[4][4], void* m);
void Port_TraceState(int state);
void Port_TraceJpeg(const char* what, int a, int b, int c);
// Camera log (PORT_CAMLOG): the game frame number, and frames since the current move animation started.
unsigned long long Port_CamlogGameFrameNo(void);
unsigned long long Port_CamlogAnimFrame(void);

// A debug switch from the environment, read once per call site: getenv scans the whole environment, and the port's
// debug checks sit in per-frame and per-draw code (Font_DrawChar, the geo renderer, the battle HUD). The switches
// are set before launch and never change while the game runs. (Statement expression: the game builds with clang.)
#define PORT_GETENV_ONCE(name)                                                  \
    ({                                                                          \
        static const char* sPortEnvValue_ = (const char*)1; /* 1: not read */   \
        if (sPortEnvValue_ == (const char*)1) sPortEnvValue_ = getenv(name);    \
        sPortEnvValue_;                                                         \
    })

// Draw the frame the game is building now even when frames are being skipped (running fast, or catching up after a
// slow frame). For screens that draw part of the picture only on some frames and keep it from the frame buffer on the
// N64 afterward (the main menu's top bar): skipping the frames that draw it leaves an old picture there for good.
void Port_MustDrawThisFrame(void);

// ---------------------------------------------------------------------------------------------------------------------
// Battle cross-check against the original game in ares, and scripted battle boot (src/port/xcheck.cpp,
// tools/battle_xcheck.py); all off unless PORT_XCHECK* / PORT_BATTLE* is set
// ---------------------------------------------------------------------------------------------------------------------

// (src/port/xcheck.c; the same rules as tools/ares_ref's xcheck section)
int Port_XcheckForcingRandom(void);
void Port_XcheckBattleStart(void);                                  // Battle_InitState's entry
void Port_XcheckBattleEnd(unsigned winner);                         // Battle_MainLoop: 0 1P, 1 2P, 2 a draw
unsigned int Port_XcheckOsGetCount(int fn, const char* name, unsigned int count); // a seeded osGetCount() caller
void Port_XcheckFragmentMapped(unsigned int id);                    // Memmap_SetFragmentMap: mini-game fragments
void Port_XcheckApplyMoves(uint8_t* const teams[2]);               // before Battle_InitState copies the active rows
void Port_XcheckCastRoll(void); // func_87F0EA40: the select screen picks each seat's Pokémon for the mini-games
void Port_XcheckPartyRoll(void);   // RecordSelection_PrepareTwoParties: Battle Now!'s random teams are drawn
void Port_XcheckGreetingRoll(void); // RecordText_SelectAndMeasure / func_82602E14: the battle-prep greetings' guRandom
unsigned char Port_ReplayRetraces(unsigned char retraces); // the display worker's frame under PORT_RETRACES
int Port_ReplayBehind(void);                                // (src/port/xcheck.c: ares's lag and load time)
void Port_XcheckMoveStart(int side1);                               // BattleAnim_SetActorCallbackSet(actor, 2): "<user> used <move>!"
void Port_XcheckMoveCommand(unsigned int move);
void Port_XcheckAnimationRecord(int side1, int index);
void Port_XcheckCamera(unsigned int side, const float* fovy, const float* eye, const float* at);
void Port_XcheckCommandStart(void);                                 // Battle_GetTurnChoicePromptMode(0): 1P's action is asked for
unsigned int Port_XcheckCriticalRoll(unsigned int roll);           // PORT_XCHECK_CRITICAL_ROLL
unsigned int Port_XcheckProtectRoll(unsigned int roll);            // PORT_XCHECK_PROTECT_ROLL
unsigned int Port_XcheckRoll(unsigned int roll);                   // PORT_XCHECK_ROLLS
unsigned int Port_XcheckAccuracyRoll(unsigned int roll);           // the hit check's accuracy roll (PORT_XCHECK_HIT)
unsigned int Port_XcheckEffectRoll(unsigned int roll);             // the effect chance roll (PORT_XCHECK_EFFECT)
void Port_SyncEvent(const char* name); // tools/screen_diff sync points (os_devices.cpp, PORT_SYNC)
// Move-animation frame capture and battle boot (Plethron's xcheck.cpp; not ported: always off, src/port/stubs.c)
int Port_XcheckWantDraw(void);
int Port_XcheckAnimActive(void);
const char* Port_XcheckFramePath(void);
int Port_BattleBootActive(void);

// ---------------------------------------------------------------------------------------------------------------------
// Hooks the game implements for the port
// ---------------------------------------------------------------------------------------------------------------------

// The size of the memory-pool block holding data (game/src/memory_main.c).
size_t Port_PoolBlockSize(void* data);
// The host pointer for a virtual N64 address, and whether p is raw ROM-loaded data (game/src/memmap.c).
void* Port_VResolve(uintptr_t addr);
uint32_t Port_VLinkOf(uintptr_t addr);
uint32_t Port_RelocateDataBlob(struct Fragment* f);
// Runs a model blob's MIPS entry function (a leaf) in a small interpreter; returns its v0 (a blob pseudo address).
uintptr_t Port_CallBlobEntry(void* frag, int32_t a0, int32_t a1);
uint32_t Port_PtrToHandle(void* p);
void* Port_HandleToPtr(uint32_t h);
void Port_FixPersHeader(void* h); // PERSSZP*
void Port_FixPresJpegHeader(void* h); // PRESJPEG*
int Port_VIsRaw(const void* p);
// Reseeds guRandom (game/lib/ultralib/src/gu/random.c), for the battle cross-check.
void Port_GuRandomSeed(unsigned int seed);
// Display-list buffer debugging (game/src/gfx_buffer.c; weak references in the libultraship fork, interpreter.cpp).
void Port_DlBufferWhere(uintptr_t p, int* which, long* off);
int Port_DlBufferActive(void);
uintptr_t Port_DlBufferBase(void);

#ifdef __cplusplus
}
#endif

#endif // DIAULOS_PORT_H
