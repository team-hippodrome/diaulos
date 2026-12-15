#pragma once
// Korean Pokémon Gold/Silver names for the US Stadium 2.
//
// Korean names are Hangul, two bytes per syllable in the Korean games' character set (gb_kr_charset.inc), at most 5
// syllables. The US Stadium shows only the western character set, so a Korean name is romanized to fit the
// western name field (10 letters for a nickname, 7 for a trainer name):
//   1. Revised Romanization (RR), with its sound changes between syllables. Used when it fits.
//   2. Compact RR: one letter per vowel or consonant sound where RR spends two (eo -> o, eu -> u, ae -> e,
//      yeo -> yo, yae -> ye, wae -> we, ui -> i, kk/tt/pp/ss/jj -> k/t/p/s/j), then ch -> c if still too long.
//   3. The compact form cut to one letter less than the field, followed by "." to show it was cut.
// Letters, digits and symbols that the Korean set shares with the western one are kept as they are.
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace Port {

// Unicode text of a Korean-set name (stops at 0x50 or after 'bytes' bytes). Characters the set doesn't have are
// skipped.
std::u32string DecodeKoreanName(const uint8_t* kr, size_t bytes);
// Romanized Korean text (ASCII, upper case; '\x01' = ♂, '\x02' = ♀) of at most maxChars characters, by the tiers above.
std::string RomanizeKorean(const std::u32string& text, int maxChars);
// A Korean-set name as a western one: at most maxChars letters, 0x50-terminated in 11 bytes.
std::array<uint8_t, 11> KoreanNameToWestern(const uint8_t* kr, size_t bytes, int maxChars);
// A western name in the Korean set: the letters, digits and symbols the Korean set has (A-Z, a-z, 0-9, space,
// ♂/♀, - ? ! .), 0x50-terminated in 11 bytes.
std::array<uint8_t, 11> WesternNameToKorean(const uint8_t* western);
// Western text (up to 'length' bytes, stops at 0x50; 0x4E line breaks are kept) in the Korean set, at most
// maxBytes bytes, without a terminator.
std::vector<uint8_t> WesternTextToKorean(const uint8_t* western, size_t length, size_t maxBytes);

} // namespace Port
