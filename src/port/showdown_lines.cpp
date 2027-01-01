#include "showdown_lines.h"

#include <algorithm>
#include <iterator>

namespace ShowdownLines {
namespace {

constexpr size_t kWidth = 36; // letters in a line of the message box

// by key, in order
constexpr struct {
    const char *key, *line;
} kLines[] = {
#include "showdown_lines.inc"
};

} // namespace

std::string Find(const std::string& effect, const std::string& key) {
    const std::string wanted = effect + " " + key;
    const auto at = std::lower_bound(std::begin(kLines), std::end(kLines), wanted, [](const auto& entry, const std::string& k) { return k > entry.key; });
    return at != std::end(kLines) && wanted == at->key ? at->line : "";
}

std::string Fill(const std::string& line, const Words& words) {
    std::string text;
    for (size_t at = 0; at < line.size();) {
        const size_t end = line[at] == '{' ? line.find('}', at) : std::string::npos;
        if (end == std::string::npos) {
            text += line[at++];
            continue;
        }
        const auto word = words.find(line.substr(at + 1, end - at - 1));
        if (word != words.end()) text += word->second;
        at = end + 1;
    }
    std::string out;
    size_t width = 0;
    for (size_t at = 0; at < text.size();) {
        const size_t end = std::min(text.find(' ', at), text.size());
        const size_t letters = (size_t)std::count_if(text.begin() + at, text.begin() + end, [](char c) { return (c & 0xC0) != 0x80; });
        const bool breaks = width > 0 && width + 1 + letters > kWidth;
        if (width > 0) out += breaks ? '\n' : ' ';
        width = breaks || width == 0 ? letters : width + 1 + letters;
        out.append(text, at, end - at);
        at = end + 1;
    }
    return out;
}

} // namespace ShowdownLines
