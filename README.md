
# diaulos

> diaulos (Δίαυλος, meaning "double pipe", plural diauloi) - a **double-[stadion](https://github.com/team-hippodrome/stadion)** footrace of approximately 400 meters (1,300 feet) in the ancient Olympic Games.

Diaulos is a native PC and Android port of the sequel to an N64 game, built on a fork of [libultraship](https://github.com/team-hippodrome/libultraship) and our decomp [pokestadiumgs](https://github.com/team-hippodrome/pokestadiumgs). The game is now available to be played on:
- Windows (x64 and ARM64)
- macOS (Apple Silicon)
- Linux (x86_64 AppImage)
- Android (ARM64, Android 10 or newer)

To download the game, please see the [latest release](https://github.com/team-hippodrome/diaulos/releases/latest).

> **Note:** You must supply your own big-endian `.z64` ROM (64 MiB) of the US release (SHA-1: `d8343e69a7dc63b869cf6361d87cde64444281d3`) or the European English release (SHA-1: `f6a7e8146433a48bf101722e30bf86311a641f7b`) to play Diaulos. ROMs in other languages still require one of these to play the port but can be sideloaded to use their localizations.

<a href="https://quiverlauncher.com/apps/pokemon-stadium-2-diaulos">
  <img src="https://cdn.quiverlauncher.com/v1/badges/pokemon-stadium-2-diaulos/installs.svg" alt="Quiver Launcher installs" height="26" />
</a>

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
- Mewtwo, Mew, Lugia, Ho-Oh, Celebi and Missingno as rentals.
- Easy rentals: an option that gives every rental Pokémon good moves.
- Level adjustment: an option that levels your Game Boy Pokémon to fit a cup when you enter it. Your save never changes.
- Stat Exp difficulty settings for rentals and COM trainers.
- Trainer Memory: have a record of what moves and held items opponent trainers have used.
- Move Queuing: Press Z during move animations to queue a move.
- Combo button: hold LZ in battle to pick moves and Pokémon with the face buttons instead of the C buttons.
- Hue editor to change your Pokemon's hue without changing its nickname or make it shiny without changing its DVs.
- Deeply Customizable Battle mechanics.
- Bug fixes.
- GSC-accurate Shiny colors.
- Mobile Stadium restored; with Pokemon Showdown replay support.
- Seeded Challenge Cup.
- More presents in Delibird's Delivery, five of them cut from the original game.
- Mods, an early version: new Pokémon, moves, arenas and cups. The [Animal Cup](mods/animal-cup/README.md) is a demonstration of what they can do, and the [World Tour](mods/world-tour/README.md) of cups on a map.
- Debug Menu Access.

## Acknowledgments
- The [decompilation contributors](https://github.com/team-hippodrome/pokestadiumgs).
- The [libultraship contributors](https://github.com/Kenix3/libultraship).
- [Harbour Masters](https://github.com/HarbourMasters) for the porting framework and tooling used by this project.

## License

Diaulos's own code is under the [MIT license](LICENSE). The music of the World Tour mod is not: see [its credits](mods/world-tour/README.md#credits).

---

Part of the [R.A.I.D. (Retro AI Development) Community](https://discord.gg/tCpZzcFwv8)

## Verify a release download

For a release with [Minisign](https://jedisct1.github.io/minisign/) signatures, download the package and its matching `.minisig` file into the same directory. Replace `PACKAGE` with the package filename and run the following command.

```sh
minisign -Vm PACKAGE -P RWRr+rK0dKvxwhsCRkosXJqlMER9uDB+5PtCH8ZYp/sZpaWb7y9DpPmi
```

The [Team Hippodrome public key](team-hippodrome.pub) verifies release packages for Stadion, Plethron, and Diaulos. Check that the filename in the verified comment matches the package and version you intended to download.
