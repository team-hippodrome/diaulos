// Pictures with words on them drawn per language in place of the ROM's (localized_textures.h).
//
// Mobile Stadium was made for Japan only, and every release kept its pictures as they were: the welcome sign beside
// the mode's menu, the plate over its Battle Data screens and the title on the VS screen before its battles all say
// モバイルスタジアム. assets/textures/mobile_stadium holds them in each language the port offers but Japanese (drawn
// by tools/mobile_banners/make_mobile_banners.py); when the game loads one of these pictures, it is overwritten with the
// current text language's, converted to the picture's own N64 format. The welcome sign's Pikachu is not in the drawn
// pictures: it is taken from the ROM's picture as the game loaded it and laid over the translation. Japanese keeps the
// ROM's pictures, the English lines on the welcome sign included.
#include "localized_textures.h"

#include "app_file.h"
#include "language_rom.h"

#include <stb_image.h>

#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace {

enum TexFormat : uint8_t { kRgba16, kIa8 };

struct Rect {
    int left, top, right, bottom; // right and bottom excluded
    bool Contains(int x, int y) const { return x >= left && x < right && y >= top && y < bottom; }
};

struct Banner {
    int file, entry;        // texture archive file and its picture
    uint16_t width, height; // as the ROM has it: anything else (another ROM) is left alone
    TexFormat format;
    const char* name;       // assets/textures/mobile_stadium/<name>_<language>.png
    bool pikachu;           // the welcome sign: Pikachu comes from the ROM's picture
};

constexpr Banner kBanners[] = {
    { 0xFD, 0, 160, 142, kRgba16, "welcome", true },  // beside the Mobile Stadium menu
    { 0xFE, 0, 152, 44, kRgba16, "header", false },   // over Battle Data and the screens after it (entry 1: its end)
    { 0x63, 0, 320, 37, kIa8, "vs_title", false },    // the VS screen before a Mobile Stadium battle, over the rule
};

// Pikachu on the welcome sign (with its "!" lines and its shadow): the ROM picture's texels in this area that are not
// the plate's flat yellow. The lower left corner is left out: the shadow of the katakana line beside Pikachu reaches
// into it. The drawn pictures keep this area free of text.
constexpr Rect kWelcomePikachu = { 98, 8, 149, 73 };
constexpr Rect kWelcomeNotPikachu = { 98, 38, 113, 73 };
constexpr uint16_t kPlateYellow = 0xFE41; // RGBA16 of the plate (255, 205, 0)

constexpr const char* kLanguages[] = { "en", "es", "pt", "de", "fr", "it", "ko" };

// What was done to one loaded picture
struct Loaded {
    uint8_t* texels = nullptr;
    std::vector<uint8_t> original; // the ROM's texels as loaded
    std::vector<uint8_t> written;  // what this file wrote over them (empty: the ROM's are there)
};
std::map<int, Loaded> gLoaded; // by kBanners index

int BytesPerTexel(TexFormat format) {
    return format == kRgba16 ? 2 : 1;
}

// Byte offset of texel (x, y): the texels are stored as the game loads them into TMEM, the odd rows with each pair of
// 4-byte words swapped
size_t TexelOffset(int width, TexFormat format, int x, int y) {
    const int bpt = BytesPerTexel(format);
    size_t off = (size_t)y * width * bpt + (size_t)x * bpt;
    return (y & 1) ? off ^ 4 : off;
}

// A w x h RGBA picture as N64 texels
std::vector<uint8_t> EncodeTexels(const stbi_uc* rgba, int w, int h, TexFormat format) {
    std::vector<uint8_t> texels((size_t)w * h * BytesPerTexel(format));
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const stbi_uc* p = rgba + ((size_t)y * w + x) * 4;
            uint8_t* out = texels.data() + TexelOffset(w, format, x, y);
            if (format == kRgba16) {
                const uint16_t v = (uint16_t)(((p[0] * 31 + 127) / 255) << 11 | ((p[1] * 31 + 127) / 255) << 6 |
                                              ((p[2] * 31 + 127) / 255) << 1 | (p[3] >= 128 ? 1 : 0));
                out[0] = (uint8_t)(v >> 8);
                out[1] = (uint8_t)v;
            } else { // IA8: intensity (the red channel; the pictures are grey) and alpha, 4 bits each
                out[0] = (uint8_t)(((p[0] * 15 + 127) / 255) << 4 | ((p[3] * 15 + 127) / 255));
            }
        }
    }
    return texels;
}

// The picture `b` in `lang` as N64 texels (empty when it is missing or not the expected size)
const std::vector<uint8_t>& Translation(const Banner& b, const std::string& lang) {
    static std::map<std::string, std::vector<uint8_t>> cache;
    const std::string path = std::string("textures/mobile_stadium/") + b.name + "_" + lang + ".png";
    auto found = cache.find(path);
    if (found != cache.end()) return found->second;
    std::vector<uint8_t>& texels = cache[path];
    std::string png;
    if (!Port::ReadAppFile(path, png)) {
        fprintf(stderr, "[localized textures] %s is missing\n", path.c_str());
        return texels;
    }
    int w = 0, h = 0, channels = 0;
    stbi_uc* rgba = stbi_load_from_memory((const stbi_uc*)png.data(), (int)png.size(), &w, &h, &channels, 4);
    if (rgba == nullptr || w != b.width || h != b.height) {
        fprintf(stderr, "[localized textures] %s: not a %dx%d picture\n", path.c_str(), b.width, b.height);
        stbi_image_free(rgba);
        return texels;
    }
    texels = EncodeTexels(rgba, w, h, b.format);
    stbi_image_free(rgba);
    return texels;
}

// The translation with the ROM picture's Pikachu over it
std::vector<uint8_t> WithPikachu(const Banner& b, std::vector<uint8_t> texels, const std::vector<uint8_t>& rom) {
    for (int y = kWelcomePikachu.top; y < kWelcomePikachu.bottom; y++) {
        for (int x = kWelcomePikachu.left; x < kWelcomePikachu.right; x++) {
            if (kWelcomeNotPikachu.Contains(x, y)) continue;
            const size_t off = TexelOffset(b.width, b.format, x, y);
            if ((rom[off] << 8 | rom[off + 1]) != kPlateYellow) {
                texels[off] = rom[off];
                texels[off + 1] = rom[off + 1];
            }
        }
    }
    return texels;
}

// The language whose pictures are wanted, "" for the ROM's own (Japanese, or one there are none for)
std::string WantedLanguage() {
    const std::string lang = Port_TextLanguageCode();
    for (const char* known : kLanguages) {
        if (lang == known) return lang;
    }
    return "";
}

} // namespace

extern "C" void Port_LocalizedTextures_Apply(int file, uint8_t* data) {
    if (data == nullptr) return;
    const uint32_t count = (uint32_t)data[0] << 24 | data[1] << 16 | data[2] << 8 | data[3];
    for (size_t i = 0; i < sizeof(kBanners) / sizeof(kBanners[0]); i++) {
        const Banner& b = kBanners[i];
        if (b.file != file || (uint32_t)b.entry >= count) continue;
        const uint8_t* word = data + 4 + 4 * b.entry;
        uint8_t* header = data + ((uint32_t)word[0] << 24 | word[1] << 16 | word[2] << 8 | word[3]) - 8;
        uint16_t width, height;
        memcpy(&width, header, 2); // host order (func_8004C8C0 swapped them)
        memcpy(&height, header + 2, 2);
        const uint8_t format = header[4], size = header[5];
        const bool expected = b.format == kRgba16 ? (format == 0 && size == 2) : (format == 3 && size == 1);
        if (width != b.width || height != b.height || !expected) continue;
        uint8_t* texels = header + 8;
        const size_t bytes = (size_t)width * height * BytesPerTexel(b.format);

        // A fresh load (another place, or the ROM's texels again where ours were): remember the ROM's
        Loaded& loaded = gLoaded[(int)i];
        if (loaded.texels != texels || loaded.written.empty() || memcmp(texels, loaded.written.data(), bytes) != 0) {
            loaded.texels = texels;
            loaded.original.assign(texels, texels + bytes);
            loaded.written.clear();
        }
        const std::string lang = WantedLanguage();
        std::vector<uint8_t> wanted;
        if (!lang.empty()) {
            const std::vector<uint8_t>& translation = Translation(b, lang);
            if (translation.size() == bytes) {
                wanted = b.pikachu ? WithPikachu(b, translation, loaded.original) : translation;
            }
        }
        if (wanted.empty()) { // the ROM's own
            if (!loaded.written.empty()) {
                memcpy(texels, loaded.original.data(), bytes);
                loaded.written.clear();
            }
        } else if (wanted != loaded.written) {
            memcpy(texels, wanted.data(), bytes);
            loaded.written = std::move(wanted);
        }
    }
}

// ---- the names of the Gym Leader Castle's cups ----------------------------------------------------------------------
//
// The battle prep screen's metal plates name a castle battle with a picture of its gym's name (fragment20_12C460.c).
// The Cup format's cups hold several gyms, and the ROM has no pictures of their names: assets/textures/castle_cups
// has them (drawn from fonts by tools/mobile_banners/make_castle_cup_titles.py), as IA8 like the ROM's.

extern "C" void* Port_LocalizedTextures_CastleCupTitle(int cup) {
    static std::map<std::string, std::vector<uint8_t>> cache; // kept: the display lists point into them
    std::string lang = Port_TextLanguageCode();
    if (lang != "jp" && WantedLanguage().empty()) lang = "en";
    const std::string path = "textures/castle_cups/cup" + std::to_string(cup + 1) + "_" + lang + ".png";
    auto found = cache.find(path);
    if (found == cache.end()) {
        std::vector<uint8_t>& texture = cache[path];
        std::string png;
        int w = 0, h = 0, channels = 0;
        stbi_uc* rgba = nullptr;
        if (Port::ReadAppFile(path, png)) {
            rgba = stbi_load_from_memory((const stbi_uc*)png.data(), (int)png.size(), &w, &h, &channels, 4);
        }
        if (rgba == nullptr || w % 8 != 0) {
            fprintf(stderr, "[localized textures] %s is missing or not a picture the game can draw\n", path.c_str());
        } else {
            // the header the game keeps before a picture's texels: host-order width and height, format 3 (IA), size 1 (8b)
            const uint16_t size[2] = { (uint16_t)w, (uint16_t)h };
            const uint8_t format[4] = { 3, 1, 0, 0 };
            const std::vector<uint8_t> texels = EncodeTexels(rgba, w, h, kIa8);
            texture.resize(8);
            memcpy(texture.data(), size, 4);
            memcpy(texture.data() + 4, format, 4);
            texture.insert(texture.end(), texels.begin(), texels.end());
        }
        stbi_image_free(rgba);
        found = cache.find(path);
    }
    return found->second.empty() ? nullptr : found->second.data();
}

// ---- Mobile Stadium's How to play photos without a Japanese ROM ----------------------------------------------------
//
// ROM table entry 13's files 55-58 are blank black pictures in the US and European ROMs (only the Japanese ROM has
// the photos; language_rom.cpp LoadHowToPlayPictures takes them from a Japanese ROM beside the US one). Without one,
// each is overwritten with a note in the text language saying so (assets/textures/mobile_stadium/howto_missing_*,
// drawn by tools/mobile_banners/make_howto_placeholders.py). The game keeps these decoded as 16x16 RGBA16 tiles, row
// after row of tiles (4F800.c UiImageNode_DrawTiled).

namespace {

constexpr const char* kNoteLanguages[] = { "en", "es", "jp", "pt", "de", "ko", "fr", "it" };

// The note for a w x h picture in the text language, as tiles (empty when the file is missing or not that size)
const std::vector<uint8_t>& MissingPictureNote(int w, int h) {
    static std::map<std::string, std::vector<uint8_t>> cache;
    const std::string code = Port_TextLanguageCode();
    std::string lang = "en";
    for (const char* known : kNoteLanguages) {
        if (code == known) lang = code;
    }
    const std::string path = "textures/mobile_stadium/howto_missing_" + std::to_string(w) + "x" + std::to_string(h) +
                             "_" + lang + ".png";
    auto found = cache.find(path);
    if (found != cache.end()) return found->second;
    std::vector<uint8_t>& tiles = cache[path];
    std::string png;
    if (!Port::ReadAppFile(path, png)) {
        fprintf(stderr, "[localized textures] %s is missing\n", path.c_str());
        return tiles;
    }
    int pw = 0, ph = 0, channels = 0;
    stbi_uc* rgba = stbi_load_from_memory((const stbi_uc*)png.data(), (int)png.size(), &pw, &ph, &channels, 4);
    if (rgba == nullptr || pw != w || ph != h) {
        fprintf(stderr, "[localized textures] %s: not a %dx%d picture\n", path.c_str(), w, h);
        stbi_image_free(rgba);
        return tiles;
    }
    tiles.resize((size_t)w * h * 2);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const stbi_uc* p = rgba + ((size_t)y * w + x) * 4;
            const size_t tile = (size_t)(y / 16) * (w / 16) + x / 16;
            uint8_t* out = tiles.data() + tile * 512 + ((y % 16) * 16 + x % 16) * 2;
            const uint16_t v = (uint16_t)(((p[0] * 31 + 127) / 255) << 11 | ((p[1] * 31 + 127) / 255) << 6 |
                                          ((p[2] * 31 + 127) / 255) << 1 | 1);
            out[0] = (uint8_t)(v >> 8);
            out[1] = (uint8_t)v;
        }
    }
    stbi_image_free(rgba);
    return tiles;
}

} // namespace

extern "C" void Port_LocalizedTextures_ApplyPhoto(int file, uint8_t* tiles) {
    if (tiles == nullptr || file < 55 || file > 58 || Port_HowToPlayPicturesFromRom()) return;
    const int w = 144, h = file == 55 ? 96 : 112;
    const std::vector<uint8_t>& note = MissingPictureNote(w, h);
    if (note.size() == (size_t)w * h * 2) {
        memcpy(tiles, note.data(), note.size());
    }
}
