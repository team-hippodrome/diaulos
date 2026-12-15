// Checks the Japanese and Korean Game Boy name romanization (src/port/gb_jp_save.cpp, src/port/gb_kr_names.cpp).
// Build and run from the repository root:
//   clang++ -std=c++17 -Isrc/port tools/test_gb_names.cpp src/port/gb_jp_save.cpp src/port/gb_kr_names.cpp \
//       src/port/gb_mon_origin.cpp -o /tmp/test_gb_names && /tmp/test_gb_names
#include "gb_jp_save.h"
#include "gb_kr_names.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {
int gFailures = 0;

std::string DecodeWestern(const std::array<uint8_t, 11>& s) {
    std::string out;
    for (uint8_t c : s) {
        if (c == 0x50) break;
        if (c >= 0x80 && c <= 0x99) out += static_cast<char>('A' + (c - 0x80));
        else if (c >= 0xA0 && c <= 0xB9) out += static_cast<char>('a' + (c - 0xA0));
        else if (c >= 0xF6) out += static_cast<char>('0' + (c - 0xF6));
        else if (c == 0xE8) out += '.';
        else if (c == 0x7F) out += ' ';
        else if (c == 0xE3) out += '-';
        else out += '?';
    }
    return out;
}

void Expect(const char* what, const std::string& got, const char* want) {
    if (got != want) {
        printf("FAIL %s: got \"%s\", want \"%s\"\n", what, got.c_str(), want);
        gFailures++;
    } else {
        printf("ok   %s -> %s\n", what, got.c_str());
    }
}

// UTF-8 -> UTF-32 (enough for the Hangul in the tests)
std::u32string U32(const char* s) {
    std::u32string out;
    const auto* p = reinterpret_cast<const unsigned char*>(s);
    while (*p) {
        char32_t c;
        if (*p < 0x80) c = *p++;
        else if ((*p & 0xE0) == 0xC0) { c = ((p[0] & 0x1F) << 6) | (p[1] & 0x3F); p += 2; }
        else { c = ((p[0] & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); p += 3; }
        out += c;
    }
    return out;
}

void Korean(const char* hangul, int maxChars, const char* want) {
    Expect(hangul, Port::RomanizeKorean(U32(hangul), maxChars), want);
}

void Japanese(const char* what, std::vector<uint8_t> kana, int maxChars, const char* want) {
    kana.resize(6, 0x50);
    Expect(what, DecodeWestern(Port::JapaneseNameToWestern(kana.data(), maxChars)), want);
}
} // namespace

int main() {
    // Korean, the examples of the rule: tier 1 fits; 이상해씨 is 11 letters in RR and 9 in compact RR.
    Korean("피카츄", 10, "PIKACHYU");
    Korean("리자몽", 10, "RIJAMONG");
    Korean("이상해씨", 10, "ISANGHESI");
    // tier 1 with sound changes: liaison, nasalization, l + r, palatalization
    Korean("꼬부기", 10, "KKOBUGI");
    Korean("독침붕", 10, "DOKCIMBUNG");       // 11 in RR and compact RR; ch -> c fits
    Korean("신라", 10, "SILLA");
    Korean("종로", 10, "JONGNO");
    Korean("백마", 10, "BAENGMA");
    Korean("같이", 10, "GACHI");
    Korean("깨비드릴조", 10, "KEBIDURIL.");   // RR 14 (KKAEBIDEURILJO), compact 11 (KEBIDURILJO): cut
    // compact: eo -> o, eu -> u
    Korean("어니부기", 10, "EONIBUGI");
    // trainer names: 7 letters
    Korean("김민수", 7, "GIMMIN.");
    Korean("홍길동", 7, "HONGGI.");
    // Korean-set bytes: 이상해씨 = 07 9C 05 C3 0A 78 06 BE (Korean Gold's species name 1)
    {
        const uint8_t name[11] = {0x07, 0x9C, 0x05, 0xC3, 0x0A, 0x78, 0x06, 0xBE, 0x50, 0x50, 0x50};
        Expect("Korean bytes 이상해씨", DecodeWestern(Port::KoreanNameToWestern(name, 11, 10)), "ISANGHESI");
        const uint8_t latin[11] = {0x80, 0xA1, 0xA2, 0xF7, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50, 0x50};
        Expect("Korean bytes Abc1", DecodeWestern(Port::KoreanNameToWestern(latin, 11, 10)), "Abc1");
        const auto back = Port::WesternNameToKorean(latin);
        Expect("western Abc1 -> Korean", DecodeWestern(back), "Abc1");
    }

    // Japanese: Hepburn, then Nihon-shiki for shi/chi/tsu, then 9 (or 6) letters + "."
    Japanese("ピカチュウ", {0x41, 0x85, 0x90, 0xAE, 0x82}, 10, "PIKACHUU");
    Japanese("シシシシシ", {0x8B, 0x8B, 0x8B, 0x8B, 0x8B}, 10, "SISISISISI");
    Japanese("シシシシシ (trainer)", {0x8B, 0x8B, 0x8B, 0x8B, 0x8B}, 7, "SISISI.");
    Japanese("サトシ (trainer)", {0x8A, 0x93, 0x8B}, 7, "SATOSHI");
    Japanese("ツツツツツ (trainer)", {0x91, 0x91, 0x91, 0x91, 0x91}, 7, "TUTUTU.");
    Japanese("キョキョキョキョ", {0x86, 0xAF, 0x86, 0xAF}, 10, "KYOKYO"); // 2 kana per syllable

    printf(gFailures ? "%d FAILED\n" : "all passed\n", gFailures);
    return gFailures ? 1 : 0;
}
