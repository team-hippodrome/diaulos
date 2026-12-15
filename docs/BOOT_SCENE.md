# PORT_BOOT_SCENE: boot straight into a scene

Input replays (`PORT_REPLAY`, `tools/screen_diff` routes) normally start at power-on and walk the menus from the title
screen. `PORT_BOOT_SCENE=<spec>` replaces that walk: the game runs its normal boot (the N64 logo and the boot diorama,
which do not depend on input) and then, where it would show the title screen, enters the requested scene through the
game's own scene switch. Nothing calls a fragment's entry point directly, so a scene gets the same setup
(`main_pool_push_state`, audio mode, preceding fragment loads) as when a menu starts it, and when it returns the game
goes on as it does after a scene entered by menu.

```sh
PORT_BOOT_SCENE=state:8 build/diaulos rom.z64                       # the cup select screen
PORT_BOOT_SCENE=scene:1:3 PORT_REPLAY=battle.rec build/diaulos rom.z64
```

Every jump logs on stderr, with the frame (VI retrace) it happened at:

```
[boot-scene] frame 1500: entering scene:1:0
[boot-scene] frame 1526: title command 0x000102 = func_80065220(1, 0)
```

`PORT_TRACE_FRAGMENTS=1` lists the fragments the scene loads. A bad spec stops the run at start.

## Spec

| Spec | What it does | Game code it goes through |
|---|---|---|
| `state:<n>` | Sets top-level state `n` (1-19 except 12 and 17) | `Game_SetState(n)`, then `Game_Thread` (`65820.c`) runs the state's handler |
| `scene:<case>[:<arg>]` | The command the title screen returns: `2 \| case << 8 \| arg << 16`, taken by the command loop | `func_80065A18` -> `func_80065220(case, arg)` (`65E20.c`) |
| `debug:<n>` | The debug menu's choice `n` (1-16, 17 on: the port's own rows) | `Game_State11_DebugMenu` (`65820.c`), the driver that runs the chosen tool |
| `minigame:<id>` | Mini-Game `id` (0-11) instead of the Mini-Game select screen | `func_800727D4(0)` (`72C30.c`) |
| `credits` | The ending: the cup states' `func_800697B8` (demo scene, then the credits) | `func_800697B8` (`69F70.c`) |

The hooks are marked `// PORT:` in `65820.c`, `65E20.c` and `72C30.c`; the rest is `src/port/boot_scene.cpp`.
`state:1` is the default (the title screen).

### Determinism

The jump happens once, at the same retrace on every run: the boot does not read the pads, and the hook adds no
frames of its own. An input recording made with `PORT_BOOT_SCENE` set holds a `# boot scene <spec>` line, and replaying
it with another value, or none, stops the run (`PORT_BOOT_SCENE_CHECK=0` only warns). A recording without the line
cannot be replayed with a scene set either. The recording's inputs start after the jump; frame numbers (`PORT_STOP_AT`,
`PORT_SHOT_AT`, `PORT_SYNC`) are the same retrace counts as without it. The jump frame depends on the behaviour
switches in the recording (`# load waits` and the like), so take it from the log, not from this document (1500 for a
recording without any switch).

### Scenes that need more than the spec

- Save progress (cups, Gym Leader Castle stage, Mini-Game unlocks): `PORT_FLASH_FILE=<flash image>`, edited with
  `tools/save_editor.py` (the routes' `@save` / `@flash` lines do this).
- Transfer Pak scenes (`state:4`, `5`, `7`, `19`; `scene:2`, `6`, `9`): `PORT_GB_ROM` and `PORT_GB_SAVE`
  (`PORT_GB_ROM2` / `PORT_GB_SAVE2` for a second pak, with `PORT_PADS=2`). Without a pak they stop at the pak select
  screen ("No Game Pak can be selected").
- Two-player scenes (`state:13` Event Battle) need controller 2 plugged in: `PORT_PADS=2` (or `PORT_CONTROLLERS=12`).

## Targets

"Verified" means a headless run on the US ROM entered the scene (screenshot and `PORT_TRACE_FRAGMENTS`); "replay"
means an input recording made inside it replayed in sync (identical final picture and identical re-recorded file).
Fragment numbers are the decomp's.

### `state:<n>`

| n | Scene | Fragments | Needs | Status |
|---|---|---|---|---|
| 1 | Title screen (default) | 16 | | |
| 2 | Main menu (Game Pak Check first) | 11, 17 | | verified |
| 3 | Stadium island menu | 25 | | verified |
| 4 | GB Tower, Transfer Pak select first | 10 | Transfer Pak | pak select verified |
| 5 | Pokemon Lab (and Lab PC), pak select first | 10 | Transfer Pak | pak select verified |
| 6 | Earl's Pokemon Academy | 43, 44 | | verified |
| 7 | My Room, pak select first | 10 | Transfer Pak | pak select verified |
| 8 | Cups (Little, Poke, Prime, Challenge) | 18, 19 | flash progress | verified, replay |
| 9 | Gym Leader Castle | 18, 21 | flash progress (stage) | verified |
| 10 | Mini-Game menu | 63 | flash (unlocks) | verified |
| 11 | Options (the debug menu with the patched ROM or the Debug menu enhancement) | 22 | | verified |
| 13 | Event Battle | 18, 24 | controller 2 | verified (shows "controller is not connected") |
| 14 | Team select against a preset rival | 20, 80 | | verified |
| 15 | Rival and cup chain, starts with the rival's speech; ends in `credits` when a cup is won | 67 | | speech verified |
| 16 | Free Battle rule select | 6, 18 | | verified |
| 18 | Empty handler, goes to state 2 | 17 | | verified |
| 19 | Pak select, then Mystery Gift | 10, 40 | Transfer Pak | pak select verified |

12 is an empty handler that never leaves (the dispatcher's case 0 spins there too), 17 is the boot.

### `scene:<case>[:<arg>]`

`arg` is the high byte of the command word. Only case 1 uses it: the battle stage (0-29, anything above is 14).

| case | Scene | Fragments | Status |
|---|---|---|---|
| 0 | `Game_SetState(12)`: hangs | | hangs |
| 1 | Battle with an empty record (default Charizard v Blastoise, `arg` = stage) | 27, 79 | verified, replay |
| 2, 3, 4, 5, 6, 8, 9 | `state:5`, `6`, `8`, `9`, `19`, `10`, `4` | | as the states |
| 7 | Pokedex area map | 43, 46 | verified |
| 10 | "You got the DODUO GB" (demo scene mode 4) | 67 | verified; the game then blocks, see below |
| 11 | Prize Pokemon award | 64, 58 | verified (waits at the award message) |
| 12 | Hall of Fame, then the cup CLEAR! shot | 67 | verified (waits on the CLEAR! shot) |
| 13 | Credits alone | 66 | verified (ends on the Nintendo logo) |
| 14 | `state:18`, back to the main menu | | verified |
| 15 | Demo scene mode 2 (the cups' ending scene); returns to the title screen | 67 | verified, returns |
| 16 | Rival's speech (demo scene mode 3); returns to the title screen | 67 | verified, returns |
| 17 | Move Relearner | 3, 64, 57 | crashes |
| 18 | Gym Leader Castle clear | 64, 1 | crashes (frame 2122) |

### `debug:<n>`

Runs the tool before the debug menu first appears; when the tool ends the debug menu (fragment 68) is shown, as after
choosing it. Works on the retail ROM. Choices 4 and 16 need a Transfer Pak on controller 1, otherwise nothing runs and
the menu shows.

| n | Tool | Fragment |
|---|---|---|
| 1 | Model viewer | 69 |
| 2 | Screen viewer | 70 |
| 3 | Pokemon editor | 77 |
| 4 | GB SRAM editor (pak) | 78 |
| 5 | Ogawa no Yu | 75 |
| 6 | AI editor | 76 |
| 7 | Backup editor | 71 |
| 8 | Creating icon | 72 |
| 9 | Music room | 73 |
| 10 | Trainer viewer | 74 |
| 11 | Registered Pokemon editor | 9 |
| 12 | Making VS | 84 |
| 13 | Message debug | 85 |
| 14 | none (Room of Legend) | |
| 15 | Clock editor | 41 |
| 16 | Item editor (pak) | 42 |
| 17 | Battle Debug (the port's row: a battle against any castle trainer, Cal or Earl) | `src/port/debug_battle.c` |
| 18 | Move Debug (the port's row: one species and one move on both sides) | `src/port/debug_move.c` |
| 19 | Credits (the port's row: the ending scene, then the credits) | 67, 66 (`src/port/debug_credits.c`) |

Verified: 1-3, 5-13, 15 loaded their fragment.

### `minigame:<id>`

Starts the Mini-Game loop in game `id` instead of the select screen; when the game ends the loop goes to the select
screen as usual. Players and mode are the select screen's defaults.

| id | Game | Fragment | Status |
|---|---|---|---|
| 0 | Gutsy Golbat | 49 | verified, replay |
| 1 | Hitmontop | 47 | verified |
| 2 | Scyther | 53 | verified |
| 3 | Furret | 50 | crashes (`SceneModels_CreatePairs`) |
| 4 | Mr. Mime | 51 | verified |
| 5 | Pichu | 54 | verified |
| 6 | Donphan | 52 | verified |
| 7 | Cleffa | 59 | verified |
| 8 | Togepi | 55 | verified |
| 9 | Delibird | 60 | verified |
| 10 | Chansey | 56 | verified |
| 11 | Eevee | 61 | verified |

"Verified" for a Mini-Game other than Golbat is that its fragment loaded and the run reached the stop frame.

### `credits`

Runs `func_800697B8` as the cup states do: demo scene mode 2, then the credits (fragment 66). Verified: the credits
start at frame 22235 and run to the Nintendo logo.

## Crashes and hangs under a made-up state

The scene switch is entered with the state the boot leaves, not the one a menu would have built. These crash or hang;
they were not investigated further, and some are probably the missing state rather than bugs.

| Target | What happens |
|---|---|
| `scene:17` | `func_80041FD0` from `func_83301C60` (fragment 57, reads an unset Pokemon record) |
| `scene:18` | call through a null pointer in `Port_SceneAnimationBank` (`func_8003F54C`, from `Geo_NodeModelPart`), at frame 2122, a second after the scene starts |
| `minigame:3` Furret | null in `SceneModels_CreatePairs` from `func_86202AC4` |
| `scene:0` | state 12 never leaves: hang |
| `scene:10` | the scene works, but when it returns the game thread blocks in `Audio_SetModeBlocking(1, 0, 0)` at the top of the command loop (`func_800657B0`); the picture stays black |

## Which cases real play and the debug menu use

- Real play never reaches `func_80065220`. The command loop's only source is the title screen (fragment 16), which in the
  retail game returns 0, 1 or -1 (start the main menu, or demo battles). The title screen has a 19-entry scene list
  (entries are cases 0-18; only case 1 asks for the stage), but nothing in the decomp sets the flag that shows it
  (`D_82001EC4`), so it is a development leftover. The cases that exist as real scenes are reached by the states
  (cases 2-6, 8, 9, 14 call `Game_SetState` for 5, 6, 8, 9, 19, 10, 4, 18).
- Prefer `state:<n>` for routes that should look like play: the states build the battle record, rules and cup
  context from menus and the flash save. The dispatcher's battle (`scene:1`) uses an all-zero record, and cases 10-13
  and 15-18 run a fragment without the setup a cup or menu does.
- The debug menu (jrra's driver, `Game_State11_DebugMenu`) does not use the dispatcher at all: it maps its choice
  to a tool fragment itself (`sDebugMenuChoices`), which is what `debug:<n>` calls.
- `func_800697B8` (`credits`) and `func_80069868` (prize award) are real play's route to the ending and the award; they
  run inside the cup states (`state:15`).
