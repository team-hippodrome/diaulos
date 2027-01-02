// The moves' Portuguese names (translation/pt_moves.csv). The Portuguese text (translation/en.csv, port.csv) names the
// moves in English, as there is no official translation; these write their Portuguese names into it.
#pragma once
#include <string>
#include <vector>

namespace Port {
// Reads the names, given the moves' English ones (as the US ROM spells them, POUND first). false: no names to use
bool LoadPortugueseMoves(const std::vector<std::string>& english);
// Move `index`'s name (0 POUND), "" for none
std::string PortugueseMoveName(int index);
// Text cell `id` (such as T037_042) with its moves, which are in capitals, under their Portuguese names, and the articles
// before them to match. A line that got wider than `width` characters is broken again.
std::string PortugueseMovesInCell(const std::string& id, const std::string& text, size_t width);
// The same for an announcer subtitle, where a move's words start with a capital
std::string PortugueseMovesInSubtitle(const std::string& id, const std::string& text);
// The characters in the widest line of `text`, its <...> markup left out
size_t WidestLine(const std::string& text);
} // namespace Port
