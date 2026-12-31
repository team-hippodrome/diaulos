# Your own Pokémon from any main game

Status: a first version, on the `modding-development` branch.

In a [custom cup](CUP_MODS.md) you can battle with Pokémon out of a save file of any main game, from Red to Legends: Z-A, beside
the cup's rentals. The save files are only read, never written. The game's own modes and the GB Tower still take a Game Pak
in the Transfer Pak and nothing else.

## Bringing them

Drop a save file onto the window: Diaulos copies it into the `pokemon_saves` folder beside your settings. You can also put
files there yourself, in folders of any name, which helps as many saves are all called `main`. `PORT_POKEMON_SAVES` names
more files or folders, separated by `;`. A newer save of the same game is kept beside the older one; delete the older from the
folder to take it off the list.

After you choose a cup, a list of the saves it takes comes up. A opens a save, and A on a Pokémon chooses it, up to six and
from several saves if you like. C-Left and C-Right go to another box, Left and Right move eight rows. START goes on to the
rental screen, where your Pokémon come first. "Rentals only", or a cup that takes no saves, goes there at once.

| Generation | Games | In `"saves"` |
|---|---|---|
| 1 | Red, Blue, Yellow | `rby` |
| 2 | Gold, Silver / Crystal | `gs`, `crystal` |
| 3 | Ruby, Sapphire / Emerald / FireRed, LeafGreen / Colosseum / XD | `rs`, `emerald`, `frlg`, `colosseum`, `xd` |
| 4 | Diamond, Pearl / Platinum / HeartGold, SoulSilver | `dp`, `platinum`, `hgss` |
| 5 | Black, White / Black 2, White 2 | `bw`, `b2w2` |
| 6 | X, Y / Omega Ruby, Alpha Sapphire | `xy`, `oras` |
| 7 | Sun, Moon / Ultra Sun, Ultra Moon / Let's Go | `sm`, `usum`, `lgpe` |
| 8 | Sword, Shield / Brilliant Diamond, Shining Pearl / Legends: Arceus | `swsh`, `bdsp`, `pla` |
| 9 | Scarlet, Violet / Legends: Z-A | `sv`, `za` |

A file has to be the save itself, as an emulator or a save manager writes it: a cartridge's `.sav`, a GameCube game's `.gci`,
`main` on the 3DS and the Switch (`savedata.bin` for Let's Go, `SaveData.bin` for Brilliant Diamond and Shining Pearl). A
whole GameCube memory card is not read. What a file is called does not matter.

## What comes along

- A Pokémon battles at the cup's level, whatever its own, unless the cup has level limits.
- Its species, form, nickname, gender, color, nature, ability, IVs, EVs, moves and PP Ups count, as far as the
  [cup's rules](SHOWDOWN_BATTLES.md#other-rules) have them. A Pokémon the rules do not have, or none of whose moves they have,
  is gray in the list, and so is one that the cup's [limits](CUP_MODS.md#limits) or [legality check](CUP_MODS.md#legality) keep out, with
  the reason below. Let's Go's and Legends: Arceus' own kinds of training have no counterpart and are left out.
- Items and moves that stay behind are named below the list. An item has to be one Stadium 2 has.
- The rental screen's rules hold for them too: a species once, and an item once (a second one is swapped for another).
- DVs count as IVs twice as large plus one, stat exp as the EV that adds the same. Rules older than Generation 3 have no natures.
- A nickname can have ten Latin letters, or five characters of another script. One with a character that has no glyph is
  left out, and the species' name is shown.
- A Pokémon that Stadium 2 does not have is drawn as the Substitute doll, unless a mod brings a model.
- Eggs and damaged entries are not listed.

If a battle has to stop, resuming it has the same Pokémon, even if the save file is gone or has changed.

## For cup makers

`"saves"` in [`cup.json`](CUP_MODS.md#cupjson) lists the saves a cup takes, by the names in the table or by generation:

```json
"saves": ["gen3", "gen4", "hgss", "sv"]
```

Left out, a cup takes every save. An empty list, `[]`, makes it a cup of rentals only.

## In the code

`src/port/saved_mons.cpp` reads the files, and `src/port/cup_saves.cpp` makes a Pokémon one of the cup's.
`tools/saves/make_tables.mjs` writes the tables of numbers, from the simulator's data and `tools/saves/game_numbers.json`.
`tools/saves/dump_saved_mons.cpp` prints what is in a save as JSON. That was compared, value by value, with
[PKHeX](https://github.com/kwsch/PKHeX) on more than fifty saves, at least one of every game above. The numbers and growth
tables in `game_numbers.json` come from PKHeX too, so that check would not show a mistake in those. Japanese and Korean saves are
not tested.
