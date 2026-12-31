# Custom cups

> **Make sure you have the rights to use all assets in mods you intend to distribute.**

Status: a first version, on the `modding-development` branch. The keys can still change.

A cup is what the game plays a mod with: a list of rental Pokémon and up to eight trainers, made of the game's own Pokémon
and moves and of those in [other mods](MODS.md). It is a folder with a `cup.json`, and it is data: it cannot run code.
[`mods/animal-cup`](../mods/animal-cup/README.md) is a complete example, made as a demonstration of what mods can do.

## Playing one

Put the cup's folder, and those of the mods it needs, in `mods` inside Diaulos's data folder, or name them all in `PORT_MODS`
(separated by `;`). On the main menu, C-Left opens Custom Cups. (The switch between Stadium rounds is above the Slowking doll.)

The battles are [decided by Showdown](SHOWDOWN_BATTLES.md), so Node, the built simulator and the rules files
(`tools/showdown_rules`, or a `showdown_rules` folder in the data folder) have to be there. The game offers to download the first two. On Android
they cannot be played yet. A cup that cannot be played is gray in the list, with the reason below it.

You pick six of the cup's rentals, or of [your own Pokémon out of save files](POKEMON_SAVES.md), and meet its trainers one after another. Continues work as in the Stadium. Which cups you
have won is kept in `cups_cleared.json` in the data folder; nothing goes to the game's save. If the simulator does something
the game cannot show, Diaulos stops, and START in the list resumes the battle from that turn.

## Its Pokémon on the rental screens

"Custom cup Pokémon as rentals", on the launcher's Gameplay page (off by default), adds the new Pokémon of your cups' rentals to
the game's own list: in Free Battle only, or on every screen with rentals. `PORT_MOD_RENTALS=1` and `=2` do the same.
A Pokémon in several cups comes as the first of them has it, with its moves, item and stats, at the level of the list.
A battle with one of them on either team is decided by Showdown with the cup's rules, and needs what a custom cup needs. Any
other battle stays the game's own.

- Every Pokémon of the game stays where it is, in the list and on a Game Pak. The new ones come after them in both Pokédex orders,
  numbered from 252, and in their place in the A to Z.
- They cannot be registered in a team that is saved, and a cup or castle run with one on the team cannot be suspended. If
  Diaulos stops in such a battle, the battle cannot be resumed.
- The "Uber rentals" can be on at the same time: Mewtwo, Mew, Lugia, Ho-Oh and Celebi are then in the list too, and can share
  a team with the new ones.
- With cups of different rules files, only the Pokémon of the first such cup's rules are added.
- The rental Missingno. of the gags is not in the list at the same time.

## cup.json

```json
{
  "format": 1, "type": "cup", "id": "my-cup", "name": "MY CUP", "version": "1.0.0",
  "description": "Two lines at most.",
  "rules": "gen7",
  "mods": ["realistic-hawk"],
  "arena": "reflective-water",
  "level": 50,
  "rentals": [
    { "species": "hawk", "moves": ["drillpeck", "slash", "quickattack", "leer"],
      "item": "Sharp Beak", "ivs": 31, "evs": { "atk": 252, "spe": 252 } }
  ],
  "trainers": [
    { "class": "ZOOKEEPER", "name": "WREN", "picture": 1,
      "lines": { "before": "Mind your fingers!", "win": "Feeding time is over.", "lose": "Back to the zoo." },
      "team": [ { "species": "arcanine", "moves": ["flamethrower", "crunch"] } ] }
  ]
}
```

(A real cup has at least six rentals, and three to six Pokémon in each team.)

| Key | Meaning |
|---|---|
| `rules` | the rules file its battles are fought with, by its name in `tools/showdown_rules`: `stadium2`, or `gen1` to `gen9` ([what they are](SHOWDOWN_BATTLES.md#other-rules)). A mod works only in a cup with the mod's rules; one for `gen2` works with `stadium2` too |
| `mods` | the `id`s of the mods it needs |
| `arena` | the `id` of the [arena mod](ARENA_MODS.md) its battles are in. Left out, or when that mod is not there, the game's own stage |
| `level` | of every Pokémon that has none of its own (50) |
| `rentals` | 6 to 254 Pokémon |
| `saves` | the games whose save files a player can [bring Pokémon from](POKEMON_SAVES.md), such as `["gen3", "hgss"]`. Left out, all of them; `[]`, none |
| `limits` | what a Pokémon from a save has to be to enter ([below](#limits)) |
| `enforceLegality` | `"off"` (also if left out), `"on"` or `"strict"` ([below](#legality)) |
| `trainers` | 1 to 8, in the order they are met |

### A Pokémon

`species` and `moves` (one to four) are required. Names can be written as in Showdown or as ids (`"Sharp Beak"`, `"sharpbeak"`).

| Key | Meaning |
|---|---|
| `item` | a held item that Stadium 2 has |
| `ability` | the species's first one if left out |
| `level` | 1 to 100 |
| `ivs` | 0 to 31, for `hp`, `atk`, `def`, `spa`, `spd`, `spe` (31) |
| `evs` | 0 to 255, for the same six (0) |
| `dvs` | instead of `ivs`: 0 to 15, for `atk`, `def`, `spe`, `spc`. The one for HP follows from them |
| `statExp` | instead of `evs`: 0 to 65535, for `hp`, `atk`, `def`, `spe`, `spc` |

The last four take one number for every stat, or an object. A stat it leaves out keeps the value in parentheses. The
simulator gets a DV as the IV twice as large plus one, and stat exp as the EV that adds the same.

### A trainer

| Key | Meaning |
|---|---|
| `class`, `name` | as shown in the game |
| `picture` | one of the game's trainer pictures, 0 to 66, or a picture file in the cup's folder (.png or .jpg, square; the game shows 58x58 pixels). Shown with its normal face |
| `lines` | `before`, `win` and `lose` (the trainer's own win and loss), `sendOut`, `draw`, `gaveUp`. A text, or a list the game picks one of: up to 3 (`sendOut` 5, `draw` and `gaveUp` 1). Lines are broken to fit. Instead of a text, `{ "text": "Back to the zoo.", "face": "upset" }` also gives the face the trainer makes: `normal` (without `face`), `happy`, `upset`, or a picture file in the cup's folder. Some of the game's pictures have only one or two faces, and an own `picture` has one; the closest one is shown then |
| `team` | 3 to 6 Pokémon |

A Pokémon or move the game does not have takes the number of one that is not in the cup, so a cup can use about 240 different
Pokémon, and about 70 different moves that are not the game's.

### Limits

`limits` says which of a player's own Pokémon can enter. The cup's rentals and trainers are not held to it.

```json
"limits": {
  "pokemon": ["ivysaur", "haunter"], "moves": ["surf", "gigadrain"],
  "minLevel": 50, "maxLevel": 55, "adjustLevels": true
}
```

| Key | Meaning |
|---|---|
| `pokemon` | the only Pokémon that can enter. A form that battles differently is one of its own (`raichualola`) |
| `moves` | the only moves they can have. A Pokémon with any other cannot enter |
| `minLevel`, `maxLevel` | 1 to 100. With either, a Pokémon battles at its own level, which has to be from `minLevel` to `maxLevel`. With neither, all battle at the cup's `level` |
| `adjustLevels` | `true`: a level outside those is raised or lowered to the nearest one allowed, for this cup only. Otherwise the Pokémon cannot enter |

Each can be left out. A move the cup's rules do not have stays behind and does not count.

### Legality

`enforceLegality` is for every Pokémon: rentals, trainers' teams and those from saves.

- `"on"`: it has to be able to learn its moves in some way, in any game. Nothing else is checked.
- `"strict"`: Showdown's team validator has to accept its moves, level, IVs, EVs (DVs, stat exp), gender, color, nature and ability
  together. The cup's own Pokémon are checked as ones of the generation of its rules, those from a save as ones of
  the save's game, at the level they have there. The item is not checked.

A mod's Pokémon can learn what its `learnset` lists. A cup with a Pokémon of its own that is not legal cannot be played: the menu
shows the first, the log (`[cups]`) all of them.

## Not there yet

- The small icons on the entry screens are those of the mod Pokémon's `basis`.
- On those screens a mod Pokémon has the Pokédex number of the Pokémon it stands in for.
- Music or a trophy of the cup's own: every custom cup ends with the Little Cup's trophy, under its own name.
