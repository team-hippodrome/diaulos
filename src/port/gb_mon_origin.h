#pragma once
// Which Game Boy cartridge a Pokémon that Stadium holds came from, so that a Pokémon traded between two Japanese or
// two Korean cartridges keeps its own names, and one arriving from elsewhere gets the trade rules below.
//
// Stadium only ever sees the western layout: a Japanese or Korean cartridge's Pokémon reach it with romanized names
// (gb_jp_save.h, gb_gen2_save.h). Each conversion records here the Pokémon it presented, with the cartridge's own
// nickname and OT bytes. Writing a Pokémon back into a cartridge that didn't present it:
//   - same script (Japanese -> Japanese, Korean -> Korean): the recorded names, unchanged;
//   - Korean cartridge, from a western or Japanese one: the western (romanized) names as they are; the Korean
//     character set has the Latin letters, though the Korean game's screens show only the first 5 to 7 of a
//     10-letter nickname;
//   - Japanese cartridge, from a western or Korean one: the Japanese set has no Latin letters, so the nickname
//     becomes the Japanese species name, and the OT says where the Pokémon came from: セイヨウ ("the West") or
//     カンコク ("Korea").
// The record lives as long as the process: a Pokémon left in a Stadium box across sessions counts as western.
#include <cstdint>
#include <string>
#include <vector>

namespace Port {

enum class GbScript : uint8_t { Western, Japanese, Korean };

struct GbMonOrigin {
    GbScript script = GbScript::Western;
    std::vector<uint8_t> nick, ot; // the cartridge's own name bytes (6 for Japanese, 11 for Korean)
};

// 'key' identifies the Pokémon as presented (its data and romanized names); generation 1 and 2 keys must differ.
void RecordGbMonOrigin(const std::string& key, GbScript script, const std::vector<uint8_t>& nick,
                       const std::vector<uint8_t>& ot);
// The recorded origin, or Western when the Pokémon wasn't presented by a Japanese or Korean cartridge.
GbMonOrigin FindGbMonOrigin(const std::string& key);
void ClearGbMonOrigins(); // tests

} // namespace Port
