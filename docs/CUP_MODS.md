# Custom cups

> **Make sure you have the rights to use all assets in mods you intend to distribute.**

Status: a first version, on the `modding-development` branch. The keys can still change.

A cup is what the game plays a mod with: a list of rental Pokémon and up to eight trainers, made of the game's own Pokémon
and moves and of those in [other mods](MODS.md). It is a folder with a `cup.json`, and it is data: it cannot run code.
[`mods/animal-cup`](../mods/animal-cup/README.md) is a complete example, made as a demonstration of what mods can do.
Several cups can share a map or another picture to choose them on: [CUP_SELECT_SCREENS.md](CUP_SELECT_SCREENS.md).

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
- They cannot be registered in a team that is saved, and a cup or castle run with one on the team cannot be suspended, also not
  when a changed Game Boy save stops the game. If Diaulos stops in such a battle, the battle cannot be resumed.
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
| `item` | a held item that Stadium 2 has, or a Mega Stone, Z-Crystal or orb of Gen 6 and 7 |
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
| `music` | the music of its battle ([below](#music)). Left out, the Prime Cup's |
| `lines` | `before`, `win` and `lose` (the trainer's own win and loss), `sendOut`, `draw`, `gaveUp`. A text, or a list the game picks one of: up to 3 (`sendOut` 5, `draw` and `gaveUp` 1). Lines are broken to fit. Instead of a text, `{ "text": "Back to the zoo.", "face": "upset" }` also gives the face the trainer makes: `normal` (without `face`), `happy`, `upset`, or a picture file in the cup's folder. Some of the game's pictures have only one or two faces, and an own `picture` has one; the closest one is shown then |
| `team` | 3 to 6 Pokémon |
| `ai` | how it thinks ([below](#how-a-trainer-thinks)). Left out, everything has its normal weight |

A Pokémon or move the game does not have takes the number of one that is not in the cup, so a cup can use about 240 different
Pokémon, and about 70 different moves that are not the game's.

### Music

`"music": 2` is one of the game's songs, `"music": "battle.ogg"` a file in the cup's folder.

- Songs have the numbers 1 to 97. To hear them, open **Music Room** in the debug menu: 1 is the Johto Gym trainers' battle, 2 the Johto Gym
  Leaders', 37 the main menu, 61 Team Rocket's.
- Files are .ogg with Vorbis sound, mono or stereo, at any rate. They play again from the start when they end. They are turned
  down to about the level of the game's songs, which are quieter than most recordings. The player's **Music** volume counts for them too.

A file plays from the start of the battle until the game's own song would end, and fades when it would.

### How a trainer thinks

Cup trainers decide with Stadium 2's own COM. It scores every move, and every switch with each move after it, by the damage it
expects to deal and to take and by what the moves do besides, and does what scores best. `ai` has the weights and choices of
the AI editor in Stadium 2's debug menu, and weights for what newer moves do:

```json
"ai": {
  "weights": { "sleep": 200, "switching": 90, "stealthRock": 255 },
  "moves": { "explosion": 30 },
  "choices": { "readFoeMoves": true, "switchOut": false }
}
```

`weights` go from 0 (it does not count) over 128 (normal, also if left out) to 255 (twice as much):

- General: `temperament` (high: it takes the foe's Pokémon for weaker, low: for stronger than they may be), `probability`
  (high: it counts on good odds as if they were sure), `switching` (how readily it switches), `moveChange` (what the next
  Pokémon's moves do besides damage), `attack` (damage it deals), `defense` (damage it takes), `special` (all that moves do
  besides damage), `combo` (moves that help others it has).
- What its moves do to the foe: `sleep`, `poison`, `burn`, `freeze`, `paralysis`, `flinch`, `confusion`, `leechSeed`, `encore`,
  `attract`, `curse`, `disable`, `noEscape`, `spite`, `thief`, `spikes`, `perishSong`, `futureSight`, `whirlwind`, and `attackDown`,
  `defenseDown`, `speedDown`, `specialAttackDown`, `specialDefenseDown`, `accuracyDown`, `evasionDown`.
- For itself: the same seven stats with `Up`, `lightScreen`, `reflect`, `mist`, `safeguard`, `focusEnergy`, `protect`,
  `hpRecovery`, `statusCure`, `batonPass`, `lockOn`, `foresight`, `metronome`, `mimic`, `sleepTalk`, `conversion`, `conversion2`.
- Weather: `sunnyDay`, `rainDance`, `sandstorm`.
- Not in Stadium 2, for newer moves: `stealthRock`, `toxicSpikes`, `stickyWeb`, `hazardRemoval` (Defog), `tailwind`, `trickRoom`,
  `auroraVeil`, `hail` (and snow), `terrain`, `gravity` (and the Rooms), `wish`, `aquaRing`, `healingWish`, `pivot` (U-turn),
  `taunt`, `torment`, `healBlock`, `yawn`, `knockOff`, `trick`, `abilityChange` (Skill Swap), `typeChange` (Soak), `statSwap` (Power
  Swap), `stockpile`, `magnetRise`, `otherNew`. At the normal weight each counts as much as Spikes, twice that when it suits the
  battle well, and nothing when the move would fail. Newer moves that do what an old one does go by its weight: Will-O-Wisp by
  `burn`. Which goes by what is in `tools/showdown_rules/make_rules.mjs`.

`moves` are weights for single moves, old or new, on top: 255 is worth about as much as taking all of the foe's HP, and 0 as
much against it.

`choices` are `true` or `false`. These are `true` if left out:

| Choice | If it is `false` |
|---|---|
| `typeMatchups` | it does not look at types |
| `switchOut` | it never switches by itself |
| `predictSwitches` | it does not expect the foe to switch |
| `sureHits` | it does not see that some moves cannot miss |
| `strongestLeads` | its strongest Pokémon goes first less often, not more |
| `avoidSharedResistances` | it does not mind Pokémon that resist the same types |

And these `false`:

| Choice | If it is `true` |
|---|---|
| `randomAttack` | it picks its move at random |
| `firstMoveFirst` | the first move it uses in a battle is its Pokémon's first one |
| `readFoeMoves` | it knows the foe's moves before it has seen them |
| `randomEntry` | it takes three of its team at random |
| `wideEntry` | it takes one of its eight best threes, not of its four best |
| `typeTriangle` | it takes one each of its first and fourth, second and fifth, third and sixth |
| `leaveOutStrongest` | it leaves out one of its two strongest |
| `firstLeads` | the Pokémon come in the order of its team |
| `randomLead` | it sends any of the three first |

#### Which three it brings

Stadium 2's COM scores each Pokémon of its team by how its moves do against each of the player's six, adds the scores up for
every three, takes some off for types that two of them resist, and brings one of the four best threes, at random. Of those the
strongest and the fastest are likely to go first, and the more so one with Baton Pass. The choices above change that, and two
keys of a Pokémon in `team`:

```json
"team": [
  { "species": "dragonite", "moves": ["outrage"], "ace": true },
  { "species": "gyarados", "moves": ["surf"], "bring": 200 }
]
```

- `ace`: it always comes. Up to three can be. (About a quarter of the game's own AI records have this for the first or the
  last of the team.) It comes before `typeTriangle` and `leaveOutStrongest`.
- `bring`: how gladly it is brought, from 0 over 128 (normal) to 255. At 255 it nearly always comes, at 0 hardly ever.

A trainer with four or five Pokémon picks in the same way; one with three brings them all.

With `PORT_COM_SCORES=1` the log has the score of everything the COM considered, also for picking its three (`[com]`).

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
- A trophy of the cup's own: every custom cup ends with the Little Cup's trophy, under its own name.
