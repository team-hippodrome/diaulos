#include "gb_kr_names.h"
#include <algorithm>
#include <cstring>
#include <vector>

namespace Port {
namespace {
#include "gb_kr_charset.inc"

constexpr uint8_t kEnd = 0x50;

// ---- Hangul jamo (Unicode syllable order) ----
enum Initial { G, KK, N, D, TT, R, M, B, PP, S, SS, NG_SILENT, J, JJ, CH, K, T, P, H };
// Revised Romanization of the 19 initials and 21 vowels; the compact form of each.
const char* const kInitialRR[19] = {"G", "KK", "N", "D", "TT", "R", "M", "B", "PP", "S", "SS", "", "J", "JJ", "CH", "K", "T", "P", "H"};
const char* const kInitialCompact[19] = {"G", "K", "N", "D", "T", "R", "M", "B", "P", "S", "S", "", "J", "J", "CH", "K", "T", "P", "H"};
const char* const kVowelRR[21] = {"A", "AE", "YA", "YAE", "EO", "E", "YEO", "YE", "O", "WA", "WAE", "OE", "YO", "U", "WO", "WE", "WI", "YU", "EU", "UI", "I"};
const char* const kVowelCompact[21] = {"A", "E", "YA", "YE", "O", "E", "YO", "YE", "O", "WA", "WE", "OE", "YO", "U", "WO", "WE", "WI", "YU", "U", "I", "I"};
constexpr int kVowelI = 20;

// Sound of a final consonant (the 27 finals of Unicode order, 1-27) at the end of a syllable.
enum class Coda { None, K, N, T, L, M, P, Ng };
Coda CodaOf(int t) {
    switch (t) {
        case 0: return Coda::None;
        case 1: case 2: case 3: case 9: case 24: return Coda::K;      // ㄱ ㄲ ㄳ ㄺ ㅋ
        case 4: case 5: case 6: return Coda::N;                         // ㄴ ㄵ ㄶ
        case 7: case 19: case 20: case 22: case 23: case 25: case 27: return Coda::T; // ㄷ ㅅ ㅆ ㅈ ㅊ ㅌ ㅎ
        case 8: case 11: case 12: case 13: case 15: return Coda::L;    // ㄹ ㄼ ㄽ ㄾ ㅀ
        case 10: case 16: return Coda::M;                               // ㄻ ㅁ
        case 14: case 17: case 18: case 26: return Coda::P;             // ㄿ ㅂ ㅄ ㅍ
        case 21: return Coda::Ng;                                       // ㅇ
        default: return Coda::None;
    }
}
const char* CodaText(Coda c) {
    switch (c) {
        case Coda::K: return "K";
        case Coda::N: return "N";
        case Coda::T: return "T";
        case Coda::L: return "L";
        case Coda::M: return "M";
        case Coda::P: return "P";
        case Coda::Ng: return "NG";
        default: return "";
    }
}
// Before a vowel (next initial ㅇ) a final moves over to the next syllable: what stays as the final, and the initial it
// becomes (-1: none, the consonant is silent).
struct Liaison { Coda stays; int moves; };
Liaison LiaisonOf(int t) {
    switch (t) {
        case 1: return {Coda::None, G};
        case 2: return {Coda::None, KK};
        case 3: return {Coda::K, S};
        case 4: return {Coda::None, N};
        case 5: return {Coda::N, J};
        case 6: return {Coda::None, N};
        case 7: return {Coda::None, D};
        case 8: return {Coda::None, R};
        case 9: return {Coda::L, G};
        case 10: return {Coda::L, M};
        case 11: return {Coda::L, B};
        case 12: return {Coda::L, S};
        case 13: return {Coda::L, T};
        case 14: return {Coda::L, P};
        case 15: return {Coda::None, R};
        case 16: return {Coda::None, M};
        case 17: return {Coda::None, B};
        case 18: return {Coda::P, S};
        case 19: return {Coda::None, S};
        case 20: return {Coda::None, SS};
        case 21: return {Coda::Ng, -1};
        case 22: return {Coda::None, J};
        case 23: return {Coda::None, CH};
        case 24: return {Coda::None, K};
        case 25: return {Coda::None, T};
        case 26: return {Coda::None, P};
        case 27: return {Coda::None, -1};
        default: return {Coda::None, -1};
    }
}

struct Syllable { int initial, vowel, final; };
bool SplitHangul(char32_t c, Syllable& s) {
    if (c < 0xAC00 || c > 0xD7A3) return false;
    const int index = static_cast<int>(c - 0xAC00);
    s = {index / (21 * 28), (index / 28) % 21, index % 28};
    return true;
}

// Compatibility jamo (ㄱ-ㅣ, the Korean set's page 0x0B) on their own.
std::string JamoText(char32_t c, bool compact) {
    static const struct { char32_t c; int initial; } consonants[] = {
        {0x3131, G}, {0x3132, KK}, {0x3134, N}, {0x3137, D}, {0x3138, TT}, {0x3139, R}, {0x3141, M}, {0x3142, B},
        {0x3143, PP}, {0x3145, S}, {0x3146, SS}, {0x3147, NG_SILENT}, {0x3148, J}, {0x3149, JJ}, {0x314A, CH},
        {0x314B, K}, {0x314C, T}, {0x314D, P}, {0x314E, H}};
    for (const auto& k : consonants)
        if (k.c == c) return k.initial == NG_SILENT ? "NG" : (compact ? kInitialCompact : kInitialRR)[k.initial];
    if (c >= 0x314F && c <= 0x3163) return (compact ? kVowelCompact : kVowelRR)[c - 0x314F];
    return "";
}

// ASCII for a character that is not Hangul ('\x01' ♂, '\x02' ♀), empty when the western set has no such letter.
std::string OtherText(char32_t c) {
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' ||
        c == '?' || c == '!' || c == '.' || c == '/')
        return std::string(1, static_cast<char>(c));
    if (c >= 0xFF10 && c <= 0xFF19) return std::string(1, static_cast<char>('0' + (c - 0xFF10)));
    switch (c) {
        case 0x3000: return " ";
        case 0x2642: return "\x01";
        case 0x2640: return "\x02";
        case 0x00D7: return "x";
        case 0x2026: return "...";
        case 0x2014: case 0x005F: case 0x007E: return "-";
        case ',': return ".";
        default: return "";
    }
}

// Romanizes the text. level 0: Revised Romanization; 1: compact; 2: compact with ch -> c.
std::string Render(const std::u32string& text, int level) {
    const bool compact = level >= 1;
    const char* const* initials = compact ? kInitialCompact : kInitialRR;
    const char* const* vowels = compact ? kVowelCompact : kVowelRR;
    std::string out;
    // An initial changed by the syllable before it (liaison, nasal or ㄹ sound changes); -2: as written.
    int nextInitial = -2;
    std::string nextInitialText;
    bool haveNextText = false;
    bool wordStart = true;
    for (size_t i = 0; i < text.size(); i++) {
        Syllable s;
        if (!SplitHangul(text[i], s)) {
            const std::string jamo = JamoText(text[i], compact);
            out += jamo.empty() ? OtherText(text[i]) : jamo;
            wordStart = true;
            nextInitial = -2;
            haveNextText = false;
            continue;
        }
        // initial
        if (haveNextText) {
            out += nextInitialText;
        } else {
            const int initial = nextInitial != -2 ? nextInitial : s.initial;
            if (initial >= 0) out += initials[initial];
        }
        haveNextText = false;
        nextInitial = -2;
        out += vowels[s.vowel];
        // final, which depends on the next syllable's initial
        Syllable next;
        const bool hasNext = i + 1 < text.size() && SplitHangul(text[i + 1], next);
        if (s.final == 0) {
            wordStart = false;
            continue;
        }
        const Coda coda = CodaOf(s.final);
        if (!hasNext) {
            out += CodaText(coda);
        } else if (next.initial == NG_SILENT) {
            const Liaison l = LiaisonOf(s.final);
            out += CodaText(l.stays);
            int moves = l.moves;
            if (next.vowel == kVowelI && moves == D) moves = J;   // 굳이 gu-ji
            if (next.vowel == kVowelI && moves == T) moves = CH;  // 같이 ga-chi
            nextInitial = moves;
            if (moves < 0) { nextInitialText.clear(); haveNextText = true; }
        } else if (next.initial == N || next.initial == M) {
            // nasalization: k/t/p before n/m become ng/n/m; l + n is ll
            switch (coda) {
                case Coda::K: out += "NG"; break;
                case Coda::T: out += "N"; break;
                case Coda::P: out += "M"; break;
                case Coda::L:
                    out += "L";
                    if (next.initial == N) { nextInitialText = "L"; haveNextText = true; }
                    break;
                default: out += CodaText(coda); break;
            }
        } else if (next.initial == R) {
            // l + r and n + r are ll; after other finals r is pronounced n (and k/t/p turn nasal)
            switch (coda) {
                case Coda::L: case Coda::N: out += "L"; nextInitialText = "L"; break;
                case Coda::K: out += "NG"; nextInitialText = "N"; break;
                case Coda::T: out += "N"; nextInitialText = "N"; break;
                case Coda::P: out += "M"; nextInitialText = "N"; break;
                default: out += CodaText(coda); nextInitialText = "N"; break;
            }
            haveNextText = true;
        } else if ((s.final == 27 || s.final == 6 || s.final == 15) && (next.initial == G || next.initial == D || next.initial == J)) {
            // ㅎ before g/d/j makes them aspirated: k/t/ch
            if (s.final == 6) out += "N";
            if (s.final == 15) out += "L";
            nextInitial = next.initial == G ? K : next.initial == D ? T : CH;
        } else {
            out += CodaText(coda);
        }
        wordStart = false;
    }
    (void)wordStart;
    if (level >= 2) {
        std::string shortened;
        for (size_t i = 0; i < out.size(); i++) {
            if (out[i] == 'C' && i + 1 < out.size() && out[i + 1] == 'H') { shortened += 'C'; i++; }
            else shortened += out[i];
        }
        out = shortened;
    }
    return out;
}

uint8_t EncodeWestern(char c) {
    if (c >= 'A' && c <= 'Z') return static_cast<uint8_t>(0x80 + (c - 'A'));
    if (c >= 'a' && c <= 'z') return static_cast<uint8_t>(0xA0 + (c - 'a'));
    if (c >= '0' && c <= '9') return static_cast<uint8_t>(0xF6 + (c - '0'));
    switch (c) {
        case ' ': return 0x7F;
        case '-': return 0xE3;
        case '?': return 0xE6;
        case '!': return 0xE7;
        case '.': return 0xE8;
        case '/': return 0xF3;
        case '\x01': return 0xEF;
        case '\x02': return 0xF5;
        default: return 0;
    }
}

} // namespace

std::u32string DecodeKoreanName(const uint8_t* kr, size_t bytes) {
    std::u32string out;
    for (size_t i = 0; i < bytes && kr[i] != kEnd; i++) {
        const uint8_t c = kr[i];
        if (c >= 0x01 && c <= 0x0B) {
            if (i + 1 >= bytes) break;
            const uint16_t u = kKoreanPages[c - 1][kr[++i]];
            if (u) out += static_cast<char32_t>(u);
            continue;
        }
        if (c >= 0x80 && c <= 0x99) out += static_cast<char32_t>('A' + (c - 0x80));
        else if (c >= 0xA0 && c <= 0xB9) out += static_cast<char32_t>('a' + (c - 0xA0));
        else if (c >= 0xF6) out += static_cast<char32_t>('0' + (c - 0xF6));
        else if (c == 0x7F) out += U' ';
        else if (c == 0xEF) out += U'♂';
        else if (c == 0xF5) out += U'♀';
        else if (c == 0xF1) out += U'×';
        else if (c == 0xF3) out += U'/';
    }
    return out;
}

std::string RomanizeKorean(const std::u32string& text, int maxChars) {
    const size_t limit = static_cast<size_t>(maxChars > 0 ? maxChars : 1);
    std::string s = Render(text, 0);
    if (s.size() <= limit) return s;
    s = Render(text, 1);
    if (s.size() <= limit) return s;
    s = Render(text, 2);
    if (s.size() <= limit) return s;
    return s.substr(0, limit - 1) + ".";
}

std::array<uint8_t, 11> KoreanNameToWestern(const uint8_t* kr, size_t bytes, int maxChars) {
    const int limit = maxChars < 10 ? maxChars : 10;
    const std::string text = RomanizeKorean(DecodeKoreanName(kr, bytes), limit);
    std::array<uint8_t, 11> result;
    result.fill(kEnd);
    int n = 0;
    for (char c : text)
        if (uint8_t e = EncodeWestern(c); e && n < limit) result[n++] = e;
    return result;
}

std::vector<uint8_t> WesternTextToKorean(const uint8_t* western, size_t length, size_t maxBytes) {
    std::vector<uint8_t> out;
    auto put = [&](std::initializer_list<uint8_t> bytes) {
        if (out.size() + bytes.size() > maxBytes) return;
        out.insert(out.end(), bytes);
    };
    for (size_t i = 0; i < length && western[i] != kEnd; i++) {
        const uint8_t c = western[i];
        if ((c >= 0x80 && c <= 0x99) || (c >= 0xA0 && c <= 0xB9) || c >= 0xF6 || c == 0x7F || c == 0xEF || c == 0xF5 ||
            c == 0xF1 || c == 0xF3 || c == 0x4E)
            put({c});
        else if (c == 0xE3) put({0x0B, 0x68}); // -
        else if (c == 0xE6) put({0x0B, 0x67}); // ?
        else if (c == 0xE7) put({0x0B, 0x66}); // !
        else if (c == 0xE8 || c == 0xF2) put({0x0B, 0x6C}); // .
    }
    return out;
}

std::array<uint8_t, 11> WesternNameToKorean(const uint8_t* western) {
    std::array<uint8_t, 11> result;
    result.fill(kEnd);
    uint8_t name[11];
    memcpy(name, western, 11);
    for (uint8_t& c : name)
        if (c == 0x4E) c = 0x7F;
    const auto bytes = WesternTextToKorean(name, 11, 10);
    std::copy(bytes.begin(), bytes.end(), result.begin());
    return result;
}

} // namespace Port
