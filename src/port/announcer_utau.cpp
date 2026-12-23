// Speaking with a UTAU voicebank (announcer_voice.h): a folder of sung sounds the player downloaded, with an oto.ini per
// folder that says where each one's consonant and vowel are. UTAU itself sings; here the sounds are joined at speaking
// length and given a spoken melody.
//
// - Japanese lines need a voicebank of syllables named in kana. The text comes as kana.
// - English lines need one named as the Delta English list has it: X-SAMPA, from consonant to vowel ("tSA"), vowel to
//   consonant ("A n"), and with "-" for silence. Words become phones by translation/announcer_words.txt, else by
//   spelling rules.
//
// oto.ini: "file.wav=alias,offset,consonant,cutoff,preutterance,overlap", in ms. In "tSA" the vowel starts at offset +
// preutterance, in "A n" the consonant does; the sample ends `cutoff` before the file's end, or -cutoff after the offset
// when negative.
//
// What is kept between lines is never freed: the worker can be in the middle of a line when the game exits.
#include "announcer_voice.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <sstream>
#include <vector>

#include "app_file.h"

namespace fs = std::filesystem;

namespace {

constexpr int kRate = 44100, kSavedRate = 32000; // (32000: the game's own output rate in battles)
constexpr double kPi = 3.14159265358979;

int Samples(double ms) {
    return (int)(ms * kRate / 1000);
}

std::string PathText(const fs::path& p) {
    const auto s = p.u8string();
    return std::string(s.begin(), s.end());
}

// ---- text ----

void AppendUtf8(std::string& out, uint32_t cp) {
    if (cp < 0x80) {
        out += (char)cp;
    } else if (cp < 0x800) {
        out += { (char)(0xC0 | cp >> 6), (char)(0x80 | (cp & 0x3F)) };
    } else {
        out += { (char)(0xE0 | cp >> 12), (char)(0x80 | (cp >> 6 & 0x3F)), (char)(0x80 | (cp & 0x3F)) };
    }
}

std::string Utf8(uint32_t cp) {
    std::string s;
    AppendUtf8(s, cp);
    return s;
}

// UTF-8 to code points (none past 0xFFFF matter here), katakana as hiragana
std::vector<uint32_t> Codepoints(const std::string& s) {
    std::vector<uint32_t> out;
    for (size_t i = 0; i < s.size();) {
        const unsigned char c = s[i];
        const int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        uint32_t cp = n == 1 ? c : c & (0x3F >> (n - 1));
        for (int k = 1; k < n && i + k < s.size(); k++) cp = cp << 6 | (s[i + k] & 0x3F);
        i += n;
        out.push_back(cp >= 0x30A1 && cp <= 0x30F6 ? cp - 0x60 : cp);
    }
    return out;
}

std::string Hiragana(const std::string& s) {
    std::string out;
    for (const uint32_t cp : Codepoints(s)) AppendUtf8(out, cp);
    return out;
}

bool ValidUtf8(const std::string& s) {
    for (size_t i = 0; i < s.size(); i++) {
        const unsigned char c = s[i];
        const int more = c < 0x80 ? 0 : c >= 0xC2 && c < 0xE0 ? 1 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xF0 && c < 0xF5 ? 3 : -1;
        if (more < 0) return false;
        for (int k = 0; k < more; k++) {
            if (++i >= s.size() || ((unsigned char)s[i] & 0xC0) != 0x80) return false;
        }
    }
    return true;
}

// Voicebanks are in Shift-JIS as a rule. Only kana matter; anything else is '?'.
std::string FromShiftJis(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); i++) {
        const unsigned char c = s[i];
        if (c < 0x80 || (c >= 0xA1 && c <= 0xDF)) {
            out += c < 0x80 ? (char)c : '?';
            continue;
        }
        const unsigned char d = ++i < s.size() ? s[i] : 0;
        if (c == 0x82 && d >= 0x9F && d <= 0xF1) AppendUtf8(out, 0x3041 + d - 0x9F);
        else if (c == 0x83 && d >= 0x40 && d <= 0x96 && d != 0x7F) AppendUtf8(out, 0x30A1 + d - 0x40 - (d > 0x7F));
        else out += '?';
    }
    return out;
}

// ---- the voicebank ----

struct Sample {
    fs::path file;
    double offset, consonant, cutoff, preutterance, overlap;
};

struct Voicebank {
    fs::path folder;
    std::map<std::string, Sample> samples; // by alias, in hiragana
    std::string prefix, suffix;            // of the aliases at a middle pitch (prefix.map)
    bool kana = false, english = false;    // what it can say
    std::map<fs::path, std::vector<float>> audio;

    const Sample* Find(const std::string& alias) const {
        auto it = samples.find(prefix + alias + suffix);
        if (it == samples.end()) it = samples.find(alias);
        return it != samples.end() ? &it->second : nullptr;
    }

    const std::vector<float>& Audio(const fs::path& file) {
        if (const auto it = audio.find(file); it != audio.end()) return it->second;
        if (audio.size() >= 200) audio.clear(); // (long files in some banks: do not keep a whole one in memory)
        std::vector<float>& out = audio[file];
        SDL_AudioSpec spec;
        Uint8 *data = nullptr, *mono = nullptr;
        Uint32 size = 0;
        int monoSize = 0;
        if (!SDL_LoadWAV(PathText(file).c_str(), &spec, &data, &size)) return out;
        const SDL_AudioSpec want = { SDL_AUDIO_F32, 1, kRate };
        if (SDL_ConvertAudioSamples(&spec, data, (int)size, &want, &mono, &monoSize)) {
            out.assign((const float*)mono, (const float*)mono + monoSize / sizeof(float));
        }
        SDL_free(data);
        SDL_free(mono);
        return out;
    }
};

std::string ReadText(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(in)), {});
    if (s.rfind("\xEF\xBB\xBF", 0) == 0) s.erase(0, 3);
    return s;
}

void ReadOto(Voicebank& bank, const fs::path& oto) {
    const fs::path folder = oto.parent_path();
    // The files by their name in kana: an unpacker may have left the names in Shift-JIS bytes.
    std::map<std::string, fs::path> files;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(folder, ec)) {
        const std::string name = PathText(entry.path().filename());
        files[name] = entry.path();
        if (!ValidUtf8(name)) files[FromShiftJis(name)] = entry.path();
    }
    std::istringstream lines(ReadText(oto));
    for (std::string line; std::getline(lines, line);) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (!ValidUtf8(line)) line = FromShiftJis(line);
        const size_t equals = line.find('=');
        if (equals == std::string::npos) continue;
        const std::string name = line.substr(0, equals);
        std::vector<std::string> cells;
        std::istringstream rest(line.substr(equals + 1));
        for (std::string cell; std::getline(rest, cell, ',');) cells.push_back(cell);
        cells.resize(6);
        const auto file = files.find(name);
        if (file == files.end()) continue;
        const auto number = [&](int i) { return strtod(cells[i].c_str(), nullptr); };
        const std::string alias = Hiragana(cells[0].empty() ? name.substr(0, name.rfind('.')) : cells[0]);
        bank.samples.emplace(alias, Sample{ file->second, number(1), number(2), number(3), number(4), number(5) });
    }
}

std::string Load(Voicebank& bank, const fs::path& folder) {
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) return "the voicebank's folder is not there";
    std::vector<fs::path> otos;
    for (fs::recursive_directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
        if (it.depth() > 3) it.disable_recursion_pending();
        std::string name = PathText(it->path().filename());
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return (char)tolower(c); });
        if (name == "oto.ini") otos.push_back(it->path());
    }
    std::sort(otos.begin(), otos.end());
    for (const fs::path& oto : otos) ReadOto(bank, oto);
    std::istringstream lines(ReadText(folder / "prefix.map")); // "C4<tab>prefix<tab>suffix"
    for (std::string line; std::getline(lines, line);) {
        while (!line.empty() && line.back() == '\r') line.pop_back();
        if (!ValidUtf8(line)) line = FromShiftJis(line);
        const size_t tab = line.find('\t', 3);
        if (line.rfind("C4\t", 0) != 0 || tab == std::string::npos) continue;
        bank.prefix = line.substr(3, tab - 3);
        bank.suffix = line.substr(tab + 1);
    }
    if (bank.samples.empty()) return otos.empty() ? "the folder has no oto.ini" : "the voicebank's oto.ini has no sounds";
    bank.kana = bank.english = true;
    for (const char* kana : { "か", "し", "と", "に", "は", "む", "れ", "ん" }) {
        bank.kana &= bank.Find(kana) != nullptr || bank.Find("- " + std::string(kana)) != nullptr;
    }
    for (const char* sound : { "- D@", "tSI", "neI", "{ t", "aI z", "I N-", "str" }) bank.english &= bank.Find(sound) != nullptr;
    if (!bank.kana && !bank.english) return "the voicebank's sounds are named neither in kana nor as Delta English";
    bank.folder = folder;
    return "";
}

// ---- what to say, as the voicebank's sounds ----

struct Unit {
    std::vector<std::string> names; // the first the voicebank has
    double hold = 0;                // ms after the point where the vowel, or in "A n" the consonant, starts
    double lead = 0;                // at most this many ms before it
    double pitch = 0;               // semitones above the melody
    char vowel = 0;                 // kana: the one it ends in (a i u e o n)
    double pause = 0;               // ms of silence instead of a sound
    char end = 0;                   // for a pause: the punctuation
    bool melody = false;            // a point of the melody
};

// ARPAbet as Delta English has it, with what else a voicebank may call it
const std::vector<std::string>* SoundOf(const std::string& phone) {
    static const auto& kSounds = *new std::map<std::string, std::vector<std::string>>{
        { "AA", { "A", "a" } }, { "AE", { "{" } },      { "AH", { "V", "@" } }, { "AH0", { "@", "V" } }, { "AO", { "O", "o" } },
        { "AW", { "aU" } },     { "AY", { "aI" } },     { "EH", { "E", "e" } }, { "ER", { "3" } },       { "EY", { "eI" } },
        { "IH", { "I" } },      { "IY", { "i" } },      { "OW", { "oU" } },     { "OY", { "OI" } },      { "UH", { "U" } },
        { "UW", { "u" } },      { "B", { "b" } },       { "CH", { "tS" } },     { "D", { "d" } },        { "DH", { "D" } },
        { "F", { "f" } },       { "G", { "g" } },       { "HH", { "h" } },      { "JH", { "dZ" } },      { "K", { "k" } },
        { "L", { "l" } },       { "M", { "m" } },       { "N", { "n" } },       { "NG", { "N" } },       { "P", { "p" } },
        { "R", { "r" } },       { "S", { "s" } },       { "SH", { "S" } },      { "T", { "t" } },        { "TH", { "T" } },
        { "V", { "v" } },       { "W", { "w" } },       { "Y", { "j" } },       { "Z", { "z" } },        { "ZH", { "Z" } },
    };
    const auto it = kSounds.find(phone);
    return it != kSounds.end() ? &it->second : nullptr;
}

bool IsVowel(const std::string& phone) {
    return !phone.empty() && strchr("AEIOU", phone[0]) != nullptr;
}

// Spelling rules for words the table lacks (names in mods): the longest pattern that fits, '$' at its end for the end of
// the word. A mod can give an exact spelling in `say`.
std::vector<std::string> Guess(const std::string& word) {
    static const auto& kRules = *new std::map<std::string, const char*>{
        { "a", "AE" }, { "ai", "EY" }, { "ay", "EY" }, { "au", "AO" }, { "aw", "AO" }, { "ar", "AA R" }, { "air", "EH R" },
        { "all", "AO L" }, { "a$", "AH" }, { "b", "B" }, { "bb", "B" }, { "c", "K" }, { "ce", "S EH" }, { "ce$", "S" },
        { "ci", "S IH" }, { "cy", "S AY" }, { "ch", "CH" }, { "ck", "K" }, { "cc", "K" }, { "d", "D" }, { "dd", "D" },
        { "dge", "JH" }, { "e", "EH" }, { "e$", "" }, { "ea", "IY" }, { "ee", "IY" }, { "ei", "EY" }, { "er", "ER" },
        { "ew", "UW" }, { "ey", "IY" }, { "es$", "Z" }, { "ed$", "D" }, { "f", "F" }, { "ff", "F" }, { "g", "G" }, { "gg", "G" },
        { "ge$", "JH" }, { "gi", "JH IH" }, { "gh", "" }, { "h", "HH" }, { "i", "IH" }, { "ie", "IY" }, { "igh", "AY" },
        { "ir", "ER" }, { "i$", "IY" }, { "j", "JH" }, { "k", "K" }, { "kn", "N" }, { "l", "L" }, { "ll", "L" }, { "le$", "AH L" },
        { "m", "M" }, { "mm", "M" }, { "n", "N" }, { "nn", "N" }, { "ng", "NG" }, { "o", "AA" }, { "oa", "OW" }, { "oh", "OW" },
        { "oi", "OY" }, { "oy", "OY" }, { "oo", "UW" }, { "ou", "AW" }, { "ow", "OW" }, { "or", "AO R" }, { "o$", "OW" },
        { "p", "P" }, { "pp", "P" }, { "ph", "F" }, { "q", "K" }, { "qu", "K W" }, { "r", "R" }, { "rr", "R" }, { "s", "S" },
        { "ss", "S" }, { "sh", "SH" }, { "sch", "SH" }, { "t", "T" }, { "tt", "T" }, { "tch", "CH" }, { "th", "TH" },
        { "tion", "SH AH N" }, { "u", "AH" }, { "ur", "ER" }, { "u$", "UW" }, { "v", "V" }, { "w", "W" }, { "wh", "W" }, { "x", "K S" },
        { "y", "Y" }, { "y$", "IY" }, { "z", "Z" }, { "zz", "Z" },
        // a vowel, a consonant and a silent e
        { "ake$", "EY K" }, { "ale$", "EY L" }, { "ame$", "EY M" }, { "ane$", "EY N" }, { "ape$", "EY P" }, { "ate$", "EY T" },
        { "ave$", "EY V" }, { "ade$", "EY D" }, { "ide$", "AY D" }, { "ike$", "AY K" }, { "ile$", "AY L" }, { "ime$", "AY M" },
        { "ine$", "AY N" }, { "ire$", "AY R" }, { "ite$", "AY T" }, { "ive$", "AY V" }, { "one$", "OW N" }, { "oke$", "OW K" },
        { "ole$", "OW L" }, { "ome$", "OW M" }, { "ore$", "AO R" }, { "ose$", "OW Z" }, { "ude$", "UW D" }, { "une$", "UW N" },
        { "ute$", "UW T" },
    };
    std::string phones;
    for (size_t i = 0; i < word.size();) {
        size_t used = 1;
        const char* say = "";
        for (size_t n = std::min<size_t>(4, word.size() - i); n > 0; n--) {
            const std::string part = word.substr(i, n);
            auto it = i + n == word.size() ? kRules.find(part + "$") : kRules.end();
            if (it == kRules.end() || (part == "e" && phones.find_first_of("AEIOU") == std::string::npos)) it = kRules.find(part);
            if (it == kRules.end()) continue;
            say = it->second;
            used = n;
            break;
        }
        phones += std::string(say) + " ";
        i += used;
    }
    std::vector<std::string> out;
    bool stressed = false;
    std::istringstream in(phones);
    for (std::string p; in >> p;) {
        const bool vowel = IsVowel(p);
        out.push_back(vowel ? p + (stressed ? "0" : "1") : p); // (the first vowel: right more often than not)
        stressed |= vowel;
    }
    return out;
}

std::vector<std::string> PhonesOf(const std::string& word) {
    static const auto& table = *[] {
        auto& t = *new std::map<std::string, std::string>;
        std::string text;
        Port::ReadAppFile("translation/announcer_words.txt", text);
        std::istringstream lines(text);
        for (std::string line; std::getline(lines, line);) {
            const size_t space = line.find(' ');
            if (line.empty() || line[0] == '#' || space == std::string::npos) continue;
            t[line.substr(0, space)] = line.substr(space + 1);
        }
        return &t;
    }();
    const auto it = table.find(word);
    if (it == table.end()) return Guess(word);
    std::vector<std::string> out;
    std::istringstream in(it->second);
    for (std::string p; in >> p;) out.push_back(p);
    return out;
}

struct Phone {
    std::vector<std::string> sounds;
    std::string name; // ARPAbet without the stress
    int stress = 0;   // 0 none, 1 main, 2 lesser
};

void AddWord(std::vector<Phone>& phrase, const std::string& word) {
    // small words are said lightly
    static const char* kLight[] = { "a", "an", "the", "of", "to", "in", "is", "it", "and", "at", "for", "with", "that", "has", "be" };
    const bool light = std::any_of(std::begin(kLight), std::end(kLight), [&](const char* w) { return word == w; });
    for (const std::string& phone : PhonesOf(word)) {
        const std::string name = phone.substr(0, phone.find_first_of("012"));
        const auto* sounds = SoundOf(phone == "AH0" ? phone : name);
        if (sounds == nullptr) continue;
        phrase.push_back({ *sounds, name, IsVowel(name) && !light ? phone.back() - '0' : 0 });
    }
}

// Every way to name a sound made of these parts ("A", " ", "n")
std::vector<std::string> Names(const std::vector<std::vector<std::string>>& parts) {
    std::vector<std::string> names{ "" };
    for (const auto& part : parts) {
        std::vector<std::string> longer;
        for (const std::string& p : part) {
            for (const std::string& n : names) longer.push_back(n + p);
        }
        names = std::move(longer);
    }
    return names;
}

// One phrase, said without a break between its words
void AddPhrase(std::vector<Unit>& units, const std::vector<Phone>& phrase, const Voicebank& bank) {
    using Parts = std::vector<std::vector<std::string>>;
    const auto has = [&](const Parts& parts) {
        for (const std::string& n : Names(parts)) {
            if (bank.Find(n) != nullptr) return true;
        }
        return false;
    };
    const auto add = [&](const Parts& parts, double lead, double hold) {
        Unit unit;
        unit.names = Names(parts);
        unit.lead = lead;
        unit.hold = hold;
        units.push_back(unit);
    };
    const auto oneOf = [](const std::string& name, const char* list) { // (names in the list are between spaces)
        return strstr(list, (" " + name + " ").c_str()) != nullptr;
    };
    // ms of a consonant before its vowel
    const auto onsetOf = [&](const std::string& c) {
        return oneOf(c, " S SH CH TH F ") ? 90.0 : oneOf(c, " Z ZH JH HH V P T K ") ? 70.0 : 50.0;
    };
    const std::vector<std::string> rest{ "-" }, gap{ " " };
    size_t i = 0;
    while (i < phrase.size()) {
        size_t v = i; // the next vowel; i is the first consonant after the last one
        while (v < phrase.size() && !IsVowel(phrase[v].name)) v++;
        const bool first = i == 0, last = v == phrase.size();
        const size_t count = v - i;
        const auto sounds = [&](size_t from, size_t to) {
            Parts parts;
            for (size_t k = from; k < to; k++) parts.push_back(phrase[k].sounds);
            return parts;
        };
        const auto joined = [&](Parts before, size_t from, size_t to, bool end) {
            for (const auto& p : sounds(from, to)) before.push_back(p);
            if (end) before.push_back(rest);
            return before;
        };
        // out of the last vowel
        size_t c = i;
        if (!first) {
            const auto& from = phrase[i - 1].sounds;
            if (last && count == 0) {
                add({ from, gap, rest }, 60, 80);
            } else if (last && count == 1) {
                add(joined({ from, gap }, i, i + 1, true), 50, 260);
            } else if (count > 0 && phrase[i].name != "HH") {
                const bool hiss = oneOf(phrase[i].name, " S SH Z ZH F V TH DH ");
                add(joined({ from, gap }, i, i + 1, false), 50, count > 1 ? (hiss ? 130 : 90) : 40);
            }
        }
        if (last) { // the consonants that end the phrase: "n ts-" if there is such a sound, else one by one
            if (count > 1) {
                if (!first && has(joined({ phrase[i].sounds, gap }, i + 1, v, true))) {
                    add(joined({ phrase[i].sounds, gap }, i + 1, v, true), 30, 340);
                } else {
                    for (c = first ? i : i + 1; c < v; c++) add(sounds(c, c + 1), 60, 80);
                }
            }
            break;
        }
        // into the next vowel: the longest cluster the voicebank has ("str"), the consonants before it on their own
        const Phone& vowel = phrase[v];
        if (count > 1) {
            size_t k = i;
            while (v - k > 1 && !has(sounds(k, v))) k++;
            for (c = i; c < k; c++) {
                const bool stop = oneOf(phrase[c].name, " P T K B D G CH JH ");
                if (c == i && !first && !stop) continue; // (heard in "A n" already)
                if (c + 1 < v && has({ phrase[c].sounds, gap, phrase[c + 1].sounds })) {
                    add({ phrase[c].sounds, gap, phrase[c + 1].sounds }, 40, 50);
                } else {
                    add(sounds(c, c + 1), stop ? 45 : 60, stop ? 20 : 40);
                }
            }
            if (v - k > 1) add(first && k == i ? joined({ rest, gap }, k, v, false) : sounds(k, v), 90, 50);
        }
        const double hold = vowel.stress == 1 ? 105 : vowel.stress == 2 ? 75 : first ? 65 : 42;
        const bool wide = oneOf(vowel.name, " AW AY EY OW OY ER AO IY ");
        if (count == 0) {
            if (first) add({ rest, gap, vowel.sounds }, 40, hold);
            else add({ phrase[i - 1].sounds, gap, vowel.sounds }, 50, hold);
        } else {
            const Phone& onset = phrase[v - 1];
            const bool aspirated = onset.name == "HH" && !first && count == 1;
            if (aspirated) add({ phrase[i - 1].sounds, gap, onset.sounds, vowel.sounds }, 90, hold);
            else if (first && count == 1) add({ rest, gap, onset.sounds, vowel.sounds }, onsetOf(onset.name) + 40, hold);
            else add({ onset.sounds, vowel.sounds }, count > 1 ? std::min(onsetOf(onset.name), 50.0) : onsetOf(onset.name), hold);
        }
        units.back().hold += wide ? 35 : 0;
        units.back().pitch = vowel.stress == 1 ? 1.5 : vowel.stress == 2 ? 0.5 : 0;
        units.back().melody = true;
        i = v + 1;
        if (i == phrase.size()) { // ends on the vowel
            units.back().hold += 55;
            add({ vowel.sounds, gap, rest }, 60, 80);
        }
    }
}

// The vowel a kana ends in, 0 if it is not a kana
char KanaVowel(uint32_t cp) {
    static const char kEnds[] = "aaiiuueeooaaiiuueeooaaiiuueeooaaiiuuueeooaiueoaaaiiiuuueeeoooaiueoaauuooaiueoaaieon";
    static_assert(sizeof kEnds == 0x3093 - 0x3041 + 2);
    if (cp == 0x3094) return 'u'; // vu
    return cp >= 0x3041 && cp <= 0x3093 ? kEnds[cp - 0x3041] : 0;
}

bool SmallKana(uint32_t cp) {
    return (cp >= 0x3041 && cp <= 0x3049 && (cp & 1) != 0) || cp == 0x3083 || cp == 0x3085 || cp == 0x3087;
}

void AddPause(std::vector<Unit>& units, char mark) {
    Unit pause;
    pause.pause = mark == ',' ? 130 : 260;
    pause.end = mark;
    if (!units.empty() && units.back().end == 0) units.push_back(pause);
}

// The punctuation a character stands for: ',' '.' '?', 0 for none
char Mark(uint32_t cp) {
    if (cp == '?' || cp == 0xFF1F) return '?';
    if (cp == '.' || cp == '!' || cp == 0x3002 || cp == 0xFF01) return '.';
    return cp == ',' || cp == ':' || cp == ';' || cp == 0x3001 || cp == 0x2026 ? ',' : 0;
}

std::vector<Unit> EnglishUnits(const std::string& text, const Voicebank& bank) {
    std::vector<Unit> units;
    std::vector<Phone> phrase;
    std::string word;
    const std::vector<uint32_t> cps = Codepoints(text);
    for (size_t i = 0; i <= cps.size(); i++) {
        const uint32_t cp = i < cps.size() ? cps[i] : '.';
        const auto letter = [](uint32_t c) { return ((c | 0x20) >= 'a' && (c | 0x20) <= 'z') || (c >= '0' && c <= '9') || c == 0xE9; };
        const bool apostrophe = (cp == '\'' || cp == 0x2019) && !word.empty() && i + 1 < cps.size() && letter(cps[i + 1]);
        if (letter(cp) || apostrophe) {
            AppendUtf8(word, apostrophe ? '\'' : cp < 0x80 ? cp | 0x20 : cp);
            continue;
        }
        if (!word.empty()) AddWord(phrase, word);
        word.clear();
        if (const char mark = Mark(cp); mark != 0 && !phrase.empty()) {
            AddPhrase(units, phrase, bank);
            AddPause(units, mark);
            phrase.clear();
        }
    }
    return units;
}

std::vector<Unit> JapaneseUnits(const std::string& text) {
    std::vector<Unit> units;
    const std::vector<uint32_t> cps = Codepoints(text);
    const auto at = [&](size_t i) { return i < cps.size() ? cps[i] : 0; };
    int phrase = 0; // syllables since the last space
    for (size_t i = 0; i < cps.size();) {
        const uint32_t cp = cps[i++];
        Unit unit;
        if (cp == 0x3063) { // a small tsu: the next consonant waits
            unit.pause = 65;
            units.push_back(unit);
        } else if (cp == 0x30FC) { // a long vowel
            if (!units.empty()) units.back().hold += 75;
        } else if (KanaVowel(cp) != 0) {
            std::string kana = Utf8(cp);
            unit.vowel = KanaVowel(cp);
            if (SmallKana(at(i))) {
                unit.vowel = KanaVowel(at(i));
                kana += Utf8(at(i++));
            }
            // the particles wa and e are written ha and he: at the end of a phrase
            const bool last = KanaVowel(at(i)) == 0 && at(i) != 0x30FC;
            if (last && phrase > 0 && cp == 0x306F) kana = "わ";
            if (last && phrase > 0 && cp == 0x3078) kana = "え";
            if (cp == 0x3092) kana = "お";
            unit.names = { kana };
            if (cp == 0x3094) unit.names.push_back("ぶ");
            unit.hold = 70;
            unit.lead = 75;
            unit.pitch = phrase == 0 ? 0 : phrase < 4 ? 1.25 : 0.5;
            unit.melody = true;
            units.push_back(unit);
            phrase++;
        } else {
            phrase = 0;
            if (Mark(cp) == 0) continue;
            if (!units.empty() && units.back().end == 0) units.back().hold += 45; // the end of a sentence is drawn out
            AddPause(units, Mark(cp));
        }
    }
    return units;
}

// ---- sound ----

struct Point {
    size_t at;    // sample where the vowel starts
    double pitch; // semitones
};

// Adds `source` to `out`, faded over `fade` samples; its start moves a little so that the two waves line up
void Join(std::vector<float>& out, const std::vector<float>& audio, int from, int count, int fade) {
    from = std::max(from, 0);
    fade = std::min({ fade, (int)out.size(), count });
    if (fade > 0) {
        const int range = Samples(4);
        double best = -1e30;
        int shift = 0;
        for (int s = -range; s <= range; s += 2) {
            if (from + s < 0 || from + s + fade > (int)audio.size()) continue;
            double sum = 0;
            for (int i = 0; i < fade; i += 2) sum += out[out.size() - fade + i] * audio[from + s + i];
            if (sum > best) {
                best = sum;
                shift = s;
            }
        }
        from += shift;
    }
    count = std::min(count, (int)audio.size() - from);
    const size_t base = out.size() - fade;
    if (count <= fade) return;
    out.resize(base + count);
    for (int i = 0; i < count; i++) {
        const float w = i < fade ? 0.5f - 0.5f * std::cos(kPi * (i + 0.5) / fade) : 1.0f;
        out[base + i] = (i < fade ? out[base + i] * (1 - w) : 0) + audio[from + i] * w;
    }
}

void FadeEnd(std::vector<float>& out, double ms) {
    const int n = std::min(Samples(ms), (int)out.size());
    for (int i = 0; i < n; i++) out[out.size() - 1 - i] *= (float)i / n;
}

std::vector<float> Assemble(Voicebank& bank, const std::vector<Unit>& units, std::vector<Point>& melody) {
    std::vector<float> out;
    char before = 0; // the vowel that sounds, for banks recorded in runs ("a か")
    bool sounding = false;
    size_t phraseStart = 0;
    const auto endPhrase = [&](size_t firstPoint, char mark) {
        // the voice falls over a sentence, and rises at a question's end
        for (size_t i = firstPoint; i < melody.size(); i++) {
            const double t = melody.size() - firstPoint > 1 ? (double)(i - firstPoint) / (melody.size() - firstPoint - 1) : 1;
            melody[i].pitch += 0.75 - 2.0 * t;
            if (mark == '?' && t > 0.75) melody[i].pitch += 4 * (t - 0.75) / 0.25;
        }
    };
    for (const Unit& unit : units) {
        if (unit.pause > 0) {
            FadeEnd(out, 15);
            out.resize(out.size() + Samples(unit.pause), 0.0f);
            before = 0;
            sounding = false;
            if (unit.end == 0) continue;
            endPhrase(phraseStart, unit.end);
            phraseStart = melody.size();
            continue;
        }
        const Sample* sample = nullptr;
        for (const std::string& name : unit.names) {
            if (sample == nullptr && unit.vowel != 0) sample = bank.Find((before != 0 ? std::string(1, before) : "-") + " " + name);
            if (sample == nullptr) sample = bank.Find(name);
            if (sample == nullptr && unit.vowel != 0) sample = bank.Find("- " + name);
        }
        if (sample == nullptr) {
            if (getenv("PORT_TRACE_ANNOUNCER") != nullptr && !unit.names.empty()) {
                fprintf(stderr, "[announcer] the voicebank has no \"%s\"\n", unit.names[0].c_str());
            }
            continue;
        }
        const std::vector<float>& audio = bank.Audio(sample->file);
        if (audio.empty()) continue;
        const double fileMs = audio.size() * 1000.0 / kRate;
        const double end = sample->cutoff < 0 ? sample->offset - sample->cutoff : fileMs - sample->cutoff;
        const double start = sample->offset + sample->preutterance;
        const double lead = std::min(unit.lead, sample->preutterance);
        const double fade = sounding ? std::clamp(sample->overlap, 8.0, std::max(8.0, lead * 0.5)) : 4;
        const double hold = std::min(unit.hold, std::max(end - start, 10.0));
        Join(out, audio, Samples(start - lead), Samples(lead + hold), Samples(fade));
        if (unit.melody) melody.push_back({ out.size() - std::min(out.size(), (size_t)Samples(hold)), unit.pitch });
        before = unit.vowel;
        sounding = true;
    }
    endPhrase(phraseStart, '.');
    FadeEnd(out, 40);
    return out;
}

// Gives the voice the melody, by playing it a little faster or slower: it stays clearer than when its waves are moved
std::vector<float> Bend(const std::vector<float>& x, const std::vector<Point>& melody) {
    if (melody.empty()) return x;
    std::vector<float> out;
    size_t next = 0; // the next point
    for (double at = 0; at + 1 < x.size();) {
        while (next < melody.size() && melody[next].at < at) next++;
        double pitch = melody[std::min(next, melody.size() - 1)].pitch;
        if (next > 0 && next < melody.size()) {
            const Point& from = melody[next - 1];
            const double t = (at - from.at) / (melody[next].at - from.at);
            pitch = from.pitch + (pitch - from.pitch) * (0.5 - 0.5 * std::cos(kPi * t));
        }
        const size_t i = (size_t)at;
        out.push_back((float)(x[i] + (x[i + 1] - x[i]) * (at - i)));
        at += std::pow(2.0, pitch / 12);
    }
    return out;
}

bool Save(const std::vector<float>& x, const fs::path& file) {
    float peak = 1e-6f;
    for (const float v : x) peak = std::max(peak, std::abs(v));
    std::vector<int16_t> loud(x.size());
    for (size_t i = 0; i < x.size(); i++) loud[i] = (int16_t)(x[i] / peak * 28000);
    const SDL_AudioSpec from = { SDL_AUDIO_S16LE, 1, kRate }, to = { SDL_AUDIO_S16LE, 1, kSavedRate };
    Uint8* data = nullptr;
    int size = 0;
    if (!SDL_ConvertAudioSamples(&from, (const Uint8*)loud.data(), (int)loud.size() * 2, &to, &data, &size)) return false;
    std::string head = "RIFF....WAVEfmt ";
    const auto put = [&](uint32_t v, int bytes) {
        for (int i = 0; i < bytes; i++) head += (char)(v >> (8 * i));
    };
    put(16, 4), put(1, 2), put(1, 2), put(kSavedRate, 4), put(kSavedRate * 2, 4), put(2, 2), put(16, 2);
    head += "data";
    put(size, 4);
    for (int i = 0; i < 4; i++) head[4 + i] = (char)((uint32_t)(size + 36) >> (8 * i));
    std::ofstream out(file, std::ios::binary);
    out.write(head.data(), (std::streamsize)head.size());
    out.write((const char*)data, size);
    SDL_free(data);
    return out.good();
}

} // namespace

std::string Port::SpeakWithUtauVoice(const std::string& text, const std::string& language, const fs::path& folder, const fs::path& out) {
    if (language != "en" && language != "jp") return "a UTAU voicebank can say English and Japanese lines only";
    static Voicebank& bank = *new Voicebank; // (one thread makes the lines: the worker, or the game's in tests)
    if (bank.folder != folder) {
        bank = {};
        if (const std::string error = Load(bank, folder); !error.empty()) return error;
    }
    if (language == "en" && !bank.english) return "the voicebank has no English sounds (Delta English)";
    if (language == "jp" && !bank.kana) return "the voicebank has no Japanese syllables (kana)";
    std::vector<Point> melody;
    const std::vector<float> plain = Assemble(bank, language == "en" ? EnglishUnits(text, bank) : JapaneseUnits(text), melody);
    if (plain.empty()) return "nothing to say";
    return Save(Bend(plain, melody), out) ? "" : "the file could not be written";
}

std::vector<std::string> Port::UtauVoicebankLanguages(const fs::path& folder) {
    std::vector<std::string> languages;
    Voicebank bank;
    if (folder.empty() || !Load(bank, folder).empty()) return languages;
    if (bank.english) languages.push_back("en");
    if (bank.kana) languages.push_back("jp");
    return languages;
}
