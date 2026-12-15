# diaulos

> diaulos (Δίαυλος, meaning "double pipe") - a footrace in Ancient Greece measuring **two [stadia](https://github.com/team-hippodrome/stadion)** in length.

Diaulos is a native PC and Android port of the sequel to an N64 game, built on a fork of [libultraship](https://github.com/team-hippodrome/libultraship) and our decomp [pokestadiumgs](https://github.com/team-hippodrome/pokestadiumgs). The game is now available to be played on:
- Windows (x64 and ARM64)
- macOS (Apple Silicon)
- Linux (x86_64 AppImage)
- Android (ARM64, Android 10 or newer)

To download the game, please see the [latest release](https://github.com/team-hippodrome/diaulos/releases/latest).

> **Note:** You must supply your own big-endian `.z64` ROM (64 MiB) US rom (SHA-1: `d8343e69a7dc63b869cf6361d87cde64444281d3`) to play Diaulos. Non-US ROMs still require a US to play the port but can be sideloaded to use their localizations.

- [**Join our Discord server**](https://discord.com/invite/8EvuQxbxu8)
- [**Report an issue**](https://github.com/team-hippodrome/diaulos/issues/new/choose)
- [**Building Instructions**](docs/BUILDING.md)
- [**Setup, settings and troubleshooting**](docs/USAGE.md)

## Features
- Full Transfer Pak support with your own Game Boy ROMs and saves from any region, including the rare Korean Gold and Silver.
- Built-in Game Boy Tower and trading with cross-regional support.
- Local multiplayer for up to 4 players, with keyboard and controller mapping.
- Widescreen support.
- High internal resolutions, up to 2160p or your window's full size.
- Anti-aliasing.
- Frame interpolation for smooth motion.
- DirectX 11, OpenGL, Metal and Vulkan renderers.
- AI Translations in Korean and Portuguese. AI translation and official ROM-side-loading support for Spanish, Japanese, German, French, And Italian.
- A launcher that checks your ROM and save files, imports existing N64 saves and backs them up automatically.
- Continues in the Gym Leader Castle.
- Harder Vs Rival Fight.
- Trainer Memory: have a record of what moves and held items opponent trainers have used.
- Move Queuing: Press Z during move animations to queue a move.
- Hue editor to change your Pokemon's hue without changing its nickname or make it shiny without changing its IVs.
- Bug fixes.
- GSC-accurate Shiny colors.
- Mobile Stadium restored.
- Seeded Challenge Cup.
- Debug Menu Access.

## Acknowledgments
- The [decompilation contributors](https://github.com/team-hippodrome/pokestadiumgs).
- The [libultraship contributors](https://github.com/Kenix3/libultraship).
- [Harbour Masters](https://github.com/HarbourMasters) for the porting framework and tooling used by this project.

---

Part of the [R.A.I.D. (Retro AI Development) Community](https://discord.gg/tCpZzcFwv8)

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
