# Using Diaulos

Detailed setup, configuration and recovery notes. For the overview, see the [README](../README.md).

## Quick start

Diaulos does not include game data. You must provide your own ROM dump. Transfer Pak and Game Boy Tower features
also require your own Game Boy ROMs and saves.

### 1. Verify your ROM

Diaulos runs on the **US release** or the **European English release** of Pokémon Stadium 2, in **big-endian `.z64`
format**, 64 MiB (67,108,864 bytes). You need one of them:

| Release | SHA-1 |
| --- | --- |
| USA | `d8343e69a7dc63b869cf6361d87cde64444281d3` |
| Europe (English) | `f6a7e8146433a48bf101722e30bf86311a641f7b` |

The game is the same with either: the European release runs at 60 Hz, at the US release's speed. It keeps its own sound
sequences, which were timed for 50 Hz, so some sound effects come up to about a third of a second later.

The US dump with jrra's Debug Menu Patch v1 is accepted too. The launcher verifies the dump before starting.
Other revisions and regions, other patched ROMs, and byte-swapped `.n64` or `.v64` files are not accepted.

#### Language ROMs (optional)

The game's text can come from another official Stadium 2 ROM you own, side-loaded beside the US or European
English ROM. That ROM still runs the game; the language ROM supplies its text, the pictures with words on them and its
announcer:

| Release | SHA-1 |
| --- | --- |
| Spain | `ab1cdf753bed70487923ea3129278e45d6325773` |
| France | `d7e13535b671024a92822db01507e87bd42f68ec` |
| Germany | `6de05180d77e73dcf32d57af7c8c1529c7acda59` |
| Italy | `4926db649c76521f61ae51c13e452a2c8001354c` |
| Japan | `05682e60b13479ca1c54656e5a5b1ee6d099c1a4` |

Put the ROM in the same folder as the ROM the game runs from, then pick it from **Language** in the launcher. The same
menu offers AI translations of the US text (Spanish, Japanese, Portuguese, German, Korean, French and Italian) when no language
ROM is chosen. **Sound > Announcer language** picks the announcer apart from the text, from any of these ROMs in that folder.
The game's own Options menu can switch the text language and the announcer in game.

The launcher itself is in your system's language when it is one of the eight (English, Spanish, Japanese, Portuguese,
German, Korean, French and Italian): it takes the first of your preferred languages that it has, then a close one
(Spanish for Catalan, for example), then English. **Launcher** in its header picks another; on a handheld it is on the
**Language** page.

### 2. Download and launch

Choose the package for your system from the
[latest release](https://github.com/team-hippodrome/diaulos/releases/latest), extract it into a writable folder and
run `diaulos` (`diaulos.exe` on Windows). On Android, install the APK and open the app.

### 3. Select your files and play

In the launcher, select your Stadium 2 ROM. Optionally use **Import save** to bring in an existing N64 cartridge save,
and choose a Game Boy ROM and battery save for each player's Transfer Pak. Select **PLAY** to start; your choices are
remembered. Tick **Auto-play** to start the game directly next time.

**Files & help** checks your ROM, save files and Game Boy cartridges when it opens (**Check again** repeats it).
Without an imported N64 save, Diaulos creates a fresh one the first time the game saves.

## Configuration

### Controllers and local multiplayer

Controllers are detected automatically. Each one gets its own player in the order they were connected: the first is
player 1 (on a handheld such as the AYN Thor, its built-in controls), the second player 2, and so on; the keyboard
always plays player 1. Controllers SDL knows (Xbox, PlayStation, Switch Pro and most others) work with the default
buttons; the Controls panel names them as printed on the controller (Cross and L1 on a PlayStation pad, for example).

Use **Controls** in the launcher to change a player's buttons. Its header shows the player's controller with a light
that shows button presses; **Change** gives the player another connected controller (the player who had it takes
this one's place), and the choice is remembered. A player without a controller can still be marked **Plugged in**.
A connected controller that SDL does not recognize is announced at the bottom of the panel: **Set it up** asks you to
press each button in turn and saves the result to `gamecontrollerdb.txt` in the data folder, so it is recognized from
then on.

| N64 input | Keyboard | Controller |
| --- | --- | --- |
| A / B | X / Z | A / B |
| Z | Space or Right Shift | Right trigger |
| LZ | Left Shift | Left trigger |
| Start | Return | Start |
| L / R | Q / E | Shoulder buttons |
| D-pad | Arrow keys | D-pad |
| C-buttons | I / K / J / L | Right stick |
| Analog stick | W / A / S / D | Left stick |

LZ is an extra button of the port (it has no N64 counterpart). On a Pokémon's hue choice card it makes the Pokémon
shiny, or turns it back. On the rental list it opens the item list for the party slot under the cursor (on
the empty slot, for the Pokémon picked last).

With the **Better rental navigation** enhancement on (the default), the rental list also uses these buttons: Z moves
along the party's slots, A on the list replaces the Pokémon there, B takes it out, Start goes on once there are
enough Pokémon for a battle, C-Up and C-Down turn a page, and C-Left opens the trainer memory, except in Free Battle.

With the **Stick as D-pad** enhancement on (the default), the analog stick also works as the D-pad in the menus, except
where the game uses the stick itself (mini-games, My Room's cursor) and on the hue choice card.

### Display and graphics

**Screen** selects 4:3 or 16:9. Widescreen shows more of 3D scenes at the sides.

**Renderer** selects from the graphics backends included in your build: DirectX 11, OpenGL, Metal or Vulkan. A change
applies when the game starts again: **Restart** reopens Diaulos on the launcher with the selected renderer. Vulkan
requires a compatible driver; availability depends on the platform and build.

**Graphics** opens the drawing settings; changes apply at once and are kept:
- **Display**: windowed or fullscreen (borderless). F11 switches in-game.
- **Internal resolution**: the pixels the game is drawn with. **Match window** draws every pixel of the window;
  **Native** is the N64's own 320 x 240; **2x** to **6x** are multiples of it; **480p** to **2160p** are fixed
  heights. Lower is much faster on integrated graphics.
- **Scaling**: how a fixed resolution is stretched to the window. **Integer** uses the largest whole multiple that fits
  (sharp, even pixels, black borders), **Sharp** fills the window without blurring, **Smooth** fills it with linear
  filtering. Not used with Match window.
- **Anti-aliasing**: MSAA off, 2x, 4x or 8x. It costs speed on weak chips.
- **VSync**: on stops tearing.
- **Smooth motion**: in-between frames for the 3D scenes the game draws at 30 or 20 per second. Doubles the drawing
  work.
- **Keep full speed**: when the graphics chip cannot keep up, frames are skipped so the game and its sound keep their
  speed instead of slowing down.

The **Font** tab sets the **Text font** for the Portuguese, Japanese and Korean translations: Unifont, or the
prototype Pop. **Japanese ROM text** is for a game played from the Japanese ROM, which writes everything in kana:
**Kana** keeps that in the game's own font, **Kanji** shows AI-generated kanji spellings in the text font. The launcher
asks once, in its own language and in Japanese, when the Japanese ROM is first chosen.

Two presets light up when the settings match them: **Recommended**, chosen for your graphics chip and window size (the
default for a new configuration), and **Low-power** (for chips such as Intel HD 520: 2x, Smooth scaling,
anti-aliasing and Smooth motion off, VSync and Keep full speed on).

**Sound** opens the sound settings; changes apply at once and are kept:
- **Master**, **Music**, **Sound effects**, **Voices** (Pokémon cries and the announcer) and **Game Boy** (the GB
  Tower) volumes.
- **Sound**: on or off. **In the background**: keep playing or mute while another window is in front.
- **Announcer language**: the language ROM's announcer (**Automatic**), English, or the announcer of any other language
  ROM next to the ROM the game runs from.
- **Sound delay**: long helps when the sound crackles on a slow PC; it applies when the game starts.
- **Original announcer**: **Replace** has the announcer voice say every line, in the text's language. It applies when the
  game starts.
- **Announcer voice**: what says those lines, and the lines of mods. **Listen** plays one.
  - **Computer**: your computer's own speech engine. Windows and macOS have one built in, Linux needs eSpeak NG (the package
    `espeak-ng`), and Android has no support yet.
  - **Recordings**: a folder of `.wav` files that you made or downloaded. Each is named by its line's number, such as
    `3158.wav` for "Oh, it's Pikachu!". The numbers and texts are the rows `SUBTITLE_ANNOUNCER_3158` and so on in
    [`translation/port.csv`](../translation/port.csv). A line without a file plays as in the original, so a folder can hold just
    a few. To share an announcer, share its folder, and make sure you have the rights to its voice.
  - **ElevenLabs**: speech made with your own [ElevenLabs](https://elevenlabs.io) key and the ID of a voice in your account.
    It needs internet and the program `curl` (part of Windows 10 and later, macOS and most Linux systems). There are
    two methods for the game's lines, and each costs credits of your plan once for each voice and language:
    - **Text to voice** reads the lines' text aloud: about 35,000 credits for every English line.
    - **Voice to voice** sends the original recordings from your ROM to ElevenLabs, whose voice changer says them in your voice
      with the original's timing and feeling: about 46,000 credits for every English line (1,000 for each minute). In
      another language it needs that country's Stadium 2 ROM next to the US one (Spanish, Japanese, German, French or
      Italian). Without it, and for the lines of mods, the text is read aloud.

    If ElevenLabs refuses a request, Diaulos stops asking until the next start. The key is kept in `elevenlabs-key.txt` in the
    data folder: do not share that file.

  Computer and ElevenLabs lines are made once and kept in `announcer/` in the data folder (100 to 200 MB for every line).
  **Generate** makes them ahead of time, with a button for the game's lines and one for the lines of mods. Without it they are
  made in the background while you play, and a line that is not ready yet plays as in the original.

Stereo or mono is set in the game's own Options menu.

Compiled shaders are saved in `shadercache/` in the data folder. `PORT_TRACE_SHADER_CACHE=1` logs cache hits and
writes, and `PORT_NO_SHADER_DISK_CACHE=1` disables this cache. `PORT_TRACE_RENDER_SPIKES=1` reports slow frames with
their timings; `PORT_RENDER_SPIKE_MS` sets the threshold.

### Enhancements

**Enhancements** in the launcher lists the port's additions, on four pages: Quality of Life, Gameplay, Stat Exp and
Aesthetics. Each row explains what it changes. See the README for the full list.

### Transfer Pak and Game Boy Tower

Select a Game Boy cartridge ROM and battery save for each player in the launcher. Red, Blue, Yellow, Gold, Silver and
Crystal from every official region work, the Japanese and Korean releases included. Transfer Pak features use these
files for cartridge access; the Game Boy Tower runs them through the built-in Game Boy core. Use a separate save
file for each player. **Files & help** reports file and save-size problems before you start.

On desktop, Diaulos reads the linked save each time it starts, so progress you save in another emulator shows up without
linking it again. Close Diaulos before you play the Game Boy game elsewhere. If another program changes the save file
while Diaulos is running, the game stops with a message and leaves the newer save as it is. Close Diaulos and start it
again to continue with the newer save. A Stadium cup or Gym Leader Castle battle you were playing is suspended, as with
the game's own **Suspend** between battles: choose White City on the main menu to resume it from the start of the
battle. It takes the place of a battle you had suspended before.

#### Watching a Pokémon Showdown battle in Mobile Stadium

Mobile Stadium's **Watch Battle** plays back a recorded battle: both teams, the battle's random seed and every
command. Diaulos turns a Gen 2 replay from Pokémon Showdown into such a record. Download the replay (the replay page's
`.html`, or its log) and drag the file onto the Diaulos window: a message says whose battle it is, and the file is
copied into the `replays` folder beside your settings. You can also put replay files into that folder yourself (Diaulos
makes it the first time you open Mobile Stadium). With the Mobile Stadium enhancement on and a Crystal
cartridge in the Transfer Pak, choose MOBILE STADIUM > Battle Data > **N64 Game Pak**: the replays are listed there,
newest first, after your saved teams, and **Watch Battle** plays one. The N64 Game Pak holds six records, so when there
are more replays the list keeps scrolling past its last row (and back past its first) through the rest of them.
To take a replay off the list, delete its file from `replays` (and, if the game saved it to the N64 Game
Pak, delete it in Organize Data).

Showdown's random rolls are not the game's, so while a replay is watched the port steers each roll (hits, critical
hits, damage, secondary effects, sleep and confusion turns, confusion self-hits, full paralysis, love, thawing,
Protect, Focus Band, Substitute, multi-hit counts, Outrage turns, Sleep Talk, Roar, turn order) to what the log
shows. Showdown only reveals the moves and items that were used, so the record holds only those. Levels come from the
log, DVs and Stat Exp are the maximum (Showdown's Gen 2 defaults), and a Hidden Power's type is guessed from its
effectiveness messages. Battles of up to 255 command phases play (a phase is a turn, a Baton Pass, or a replacement
after a faint).

Each trainer gets the Stadium 2 portrait closest to their Showdown avatar: the trainer's own picture for a Gen 2
character or class (Camper, Lass, Red, Falkner...), a stand-in for the rest (a Ranger is a Cooltrainer, any team's
grunt is a Rocket Grunt, Dawn is the female player). An avatar with no counterpart, or a server's custom avatar, gets
the male player picture the game shows for a rental team. The table is `tools/showdown_replay/trainer_portraits.tsv`.

Showdown writes a Pokémon without a nickname as "Snorlax"; the record gets the species' own name ("SNORLAX"), as on a
Game Boy, so the game does not take it for a nickname and tint it. Launcher > Enhancements > Aesthetics > **Replay
hues** gives the replays' Pokémon random colors: Non-nicknamed (only those without a nickname) or All. Each keeps the
same color every time; the hues stay in the species' range unless Hue choice is Unrestricted.

The converter also builds on its own (`cmake --build build --target showdown_to_mobile`). It writes a cartridge
save's Mobile Stadium data, `<save>.mobile` (one Battle Data team, for **Crystal version**; it replaces the file that
is there) and `<save>.mobile.steer`, prints the types that fit each Hidden Power (`--hidden-power SIDE:NAME=TYPE`
picks one) and warns about random outcomes it does not steer yet, such as Encore's length or Present's power:

```sh
build/showdown_to_mobile replay.html "Pokemon Crystal.sav"
```

### Debug, cheats and save editors

Tick **Debug** in the launcher to show these. With Debug on, the main menu's Options opens the game's debug menu.

**Cheats** sit beside **Save editor** (on handhelds: **Files & help** > **Cheats**). All are off by default; the
button stays visible, in amber, while any cheat is set, and turning Debug off clears them.

- **Stadium battles**: Infinite HP, Infinite PP, Status always good, Your moves never miss, Opponent never hits,
  Always your turn first, Perfect stats and Opponent minimum stats. Each is ticked per player (1P to 4P, by controller
  port) and never applies to the COM. They change the running battle only, never the N64 save.
- **Any Pokémon in the party** (also per player) works on the team entry screen of the cups, the castle and the other
  modes that use it: the rules' banned Pokémon and level limits are ignored, and the same Pokémon, or the same rental,
  can be picked again. Banned Pokémon come from a Game Boy cartridge or, for the five legendaries, from the **Uber
  rentals** setting. Event Battle and Mobile Stadium keep their rules. A team registered this way is saved as usual.
- **Game Boy**: GameShark codes (`01VVLLHH`, work RAM `C000`-`DFFF`) for the cartridge in each Transfer Pak, written
  every Game Boy frame while the GB Tower runs it. If you save in the Game Boy game, what the codes changed is kept in
  its save.

**Save editor** edits Stadium 2's progress in the N64 save. **Edit save** on a Transfer Pak card edits that Game Boy
save (western cartridges only).

## Saves and settings

On desktop, `diaulos.cfg.json`, `logs/` and the default `saves/` folder live beside the launcher. Keep these in a
writable folder. Move the config and `saves/` with the launcher to keep your settings and progress. `SHIP_HOME`
overrides the data folder.

Android uses `Android/data/com.teamhippodrome.diaulos/files`. Files selected through its picker are copied into the
app's `imported/` folder.

**Import save** accepts raw 128 KiB Stadium 2 (USA) FlashRAM saves (`.flash`, `.fla`, `.sra`, `.sav` or `.bin`). It
creates a working copy in `saves/` and preserves the original. Emulator save states and Controller Pak files are not
cartridge saves.

**Files & help** shows the active N64 save (size, last change, backups kept) with **Export save**, and where the
settings and saves are; on desktop it can open those folders.

Save writes go to a temporary file first, which then replaces the save. Before the first overwrite in each run, the
previous save is backed up in `<save filename>.backups/`; the five newest are kept. To restore one, close the game,
keep a copy of your current save, then copy the chosen backup over the active save file.

## The tech demo

`mods/diaulos-tech-demo.exe` in the Windows download is a separate program and **not the game**. It is a test of what mods can
bring: two animals on a reflective stage use one move, "attack", and your system's own voice announces it in English. It
needs no ROM, and has no health, score, battle rules, music or sound effects.

They take turns until you press something. Then Left and Right make a side attack, Up and Down change the animal, and Esc
(B on a controller) quits. The Pokémon of the mods beside the program are in the list too.

On Linux and macOS it is only in a build of your own (`build/mods/diaulos-tech-demo`). Linux needs `espeak-ng` for the voice.

## Help and recovery

If **Auto-play** skips the launcher, hold **Shift** while starting, or run:

```sh
diaulos --launcher
```

If the game window stays black or crashes, run `diaulos --safe-mode` to reopen the launcher with OpenGL, or Metal on
macOS (**Files & help → Use the safe renderer** does the same). Windows commands use `diaulos.exe`.

Use **Files & help → Export diagnostics** when reporting a problem. Review the report before attaching it to an
[issue](https://github.com/team-hippodrome/diaulos/issues/new/choose), along with your version, platform, renderer
and steps to reproduce.

## Android

The ARM64 app requires Android 10 or newer and OpenGL ES 3. Initialize the submodules and install JDK 21,
Android SDK 36, NDK 29.0.14206865 and CMake 3.31.6. With the SDK on PATH and ANDROID_HOME set, run

```sh
cd android
./gradlew assembleDebug
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

The handheld launcher rotates between both landscape orientations. Select **Load ROM** and choose your own
Stadium 2 (USA) ROM. The picker copies selected files into the app's storage. Back up saves before uninstalling.
The Android workflow builds an unsigned release APK and archives native symbols separately. For an installable
local test build, use the debug command above.
