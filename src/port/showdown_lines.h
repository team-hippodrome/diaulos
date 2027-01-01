#ifndef SHOWDOWN_LINES_H
#define SHOWDOWN_LINES_H
// What the battle screen says about moves, abilities and conditions that Stadium 2 has no text for (showdown_player.cpp).
// The lines are the simulator's own (showdown_lines.inc, written by tools/showdown_rules/make_lines.mjs), in English only.
#include <map>
#include <string>

namespace ShowdownLines {

// What stands for {POKEMON}, {MOVE} and so on
using Words = std::map<std::string, std::string>;

// The line for what happens to an effect: Find("taunt", "start"). Empty: there is none
std::string Find(const std::string& effect, const std::string& key);
// With the words in it, in lines that the message box holds
std::string Fill(const std::string& line, const Words& words);

} // namespace ShowdownLines
#endif
