# Animal Cup: a demonstration of what mods can do

> **Make sure you have the rights to use all assets in mods you intend to distribute.**

This cup is here to show what mods are about. It is not part of the original game, and it is meant to be opened, read and
changed.

You pick six of ten rental Pokémon, six of which are real animals, and meet two trainers, a zookeeper and a diver.

| What a mod can bring | Where to see it |
|---|---|
| A new Pokémon with its own model, clips, stats and types | [armadillo](../realistic-armadillo/mod.json), [chimpanzee](../realistic-chimpanzee/mod.json), [hawk](../realistic-hawk/mod.json), [Hercules beetle](../realistic-hercules-beetle/mod.json), [king cobra](../realistic-king-cobra/mod.json), [octopus](../realistic-octopus/mod.json) |
| A new move, made from the effects of existing ones | the armadillo's Shell Roll |
| A cup: its rentals, trainers, their lines and teams | [cup.json](cup.json) |
| An arena | the [reflective water](../reflective-water/README.md) the battles are on |
| IVs and EVs, or DVs and stat exp, held items and abilities | the armadillo and the hawk among the rentals, Marlo's octopus |

## Playing it

1. Copy `animal-cup`, `reflective-water` and the six `realistic-*` folders into the `mods` folder of Diaulos's data folder.
2. On the main menu, press C-Left for Custom Cups.
3. Say yes when the game offers to download Showdown's simulator, which decides the battles
   ([docs/SHOWDOWN_BATTLES.md](../../docs/SHOWDOWN_BATTLES.md)).

## Making your own

[docs/CUP_MODS.md](../../docs/CUP_MODS.md) explains cups, [docs/MODS.md](../../docs/MODS.md) Pokémon and moves, and
[docs/ARENA_MODS.md](../../docs/ARENA_MODS.md) arenas. The animals were made by the scripts in `tools/animal_models`, with nothing
taken from the game or from anyone else's work.
