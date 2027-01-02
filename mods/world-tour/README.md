# World Tour: a select screen with nine places

> **Make sure you have the rights to use all assets in mods you intend to distribute.**

A mock-up of what [select screens](../../docs/CUP_SELECT_SCREENS.md) can do. The cups of each region are at the place it is based on:

| Region | Place |
|---|---|
| Kanto | Kanto, Japan |
| Johto | Kansai, Japan |
| Hoenn | Okinawa, Japan |
| Sinnoh | Hokkaido, Japan |
| Unova | New York City |
| Kalos | France |
| Alola | Hawaii |
| Galar | England |
| Paldea | Spain |

Japan is enlarged in a box, as its three places would otherwise be on top of each other.

Kanto has two divisions, which A opens in a window: Poké Ball, and Great Ball with the evolved Pokémon. The other regions have one cup each.
The Great Ball trainer's battle has the Johto Gym Leaders' song (`music`).
A banner with the region's name shows while the cursor is on it.

Each cup has one trainer, with the region's first starter, an early bug and bird, and its electric rodent. The rentals are the same and the other
two starters. Battles go by the rules of the region's generation. Pokémon that Stadium 2 does not have are shown as the Substitute doll
([why](../../docs/SHOWDOWN_BATTLES.md#pokémon-and-moves-that-stadium-2-does-not-have)).

To play, copy the `world-tour` folder into the
`mods` folder of Diaulos's data folder and press C-Left on the main menu. The battles need
[Showdown's simulator](../../docs/SHOWDOWN_BATTLES.md), which the game offers to download.

## Credits

The map's music is not under Diaulos's MIT license. It is
["Rhapsody in B minor, Op. 79 No. 1"](https://commons.wikimedia.org/wiki/File:Muriel-Nguyen-Xuan-Brahms-rhapsody-opus79-1.ogg)
by Johannes Brahms, played by Muriel Nguyen Xuan and recorded by [Stéphane Magnenat](https://commons.wikimedia.org/wiki/User:Stephane.magnenat),
under the [Creative Commons Attribution-ShareAlike 4.0](https://creativecommons.org/licenses/by-sa/4.0/deed.en) license. The file in `music`
is unchanged. Whoever passes it on has to keep this credit, and share changed versions under the same license.

`tools/cup_select/make_world_map.py` draws the map from the coasts of [Natural Earth](https://www.naturalearthdata.com), which are
in the public domain. `tools/cup_select/make_banners.py` draws the banners.
