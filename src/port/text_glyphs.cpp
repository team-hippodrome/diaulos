// Unicode glyphs for translated text (text_glyphs.h), built by hippodrome-utils' text_font.h (shared with Plethron and
// Stadion) in the style of the game's own font: white fill, a one-pixel dark outline from 16 pixels up, resampled to
// the height of the font the game draws with. 47580.c draws them. Taken from Plethron's src/port/unicode_font.cpp.
// The fonts come from hippodrome-utils/assets/font, packed into diaulos.o2r at fonts/ (tools/make_o2r.py); a copy next
// to the executable wins (app_file.h):
//   - GNU Unifont 16-pixel bitmaps (unifont_subset.hex): the default, and the fallback for any character Pop lacks.
//   - Plethron Pop (pop_subset.ttf), the prototype rounded font, picked by the launcher's "Text font" setting
//     (gPort.TextFont 1; PORT_TEXT_FONT=pop|unifont).
// Text under 16 pixels (the game's 10 and 12 pixel fonts: the battle message box, the HUD names) is drawn plain white
// with a dark one-pixel edge all round, as the game's own small letters are (HU_GLYPH_EDGED): plain white alone was
// hard to read on the translucent boxes (bike, 2026-12-11), an outline at that size ate the letters' fill and the
// bold style filled an m into a block.
#include "text_glyphs.h"
#include "app_file.h"
#include "language_rom.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>

#include <libultraship/libultraship.h>

#include "hippodrome/text_font.h"

namespace {

// A built glyph; the texture never moves or goes away.
struct Glyph {
    hu_glyph g = {};
    ~Glyph() { hu_glyph_free(&g); }
};
using GlyphCache = std::map<std::pair<uint32_t, int>, std::unique_ptr<Glyph>>; // (codepoint, height)

struct Unifont {
    bool loaded = false;
    hu_unifont* font = nullptr;
    GlyphCache glyphs;
};

Unifont& GetUnifont() {
    static Unifont font;
    if (!font.loaded) {
        font.loaded = true;
        std::string hex, path;
        if (!Port::ReadAppFile("fonts/unifont_subset.hex", hex, &path)) {
            fprintf(stderr, "[font] %s not found: translated text past the game font will not draw\n", path.c_str());
        }
        font.font = hu_unifont_parse(hex.data(), hex.size());
    }
    return font;
}

struct PopFont {
    bool loaded = false;
    hu_pop* font = nullptr;
    GlyphCache glyphs;
};

PopFont& GetPopFont() {
    static PopFont font;
    if (!font.loaded) {
        font.loaded = true;
        std::string bytes, path;
        Port::ReadAppFile("fonts/pop_subset.ttf", bytes, &path);
        font.font = bytes.empty() ? nullptr : hu_pop_load(bytes.data(), bytes.size());
        if (font.font == nullptr) {
            fprintf(stderr, "[font] %s not loaded: translated text uses Unifont\n", path.c_str());
        }
    }
    return font;
}

bool UsePop() {
    static int env = -1;
    if (env < 0) {
        const char* e = getenv("PORT_TEXT_FONT");
        env = (e == nullptr) ? 2 : (strcmp(e, "pop") == 0 ? 1 : 0);
    }
    const int choice = (env != 2) ? env : (CVarGetInteger("gPort.TextFont", 0) == 1 ? 1 : 0);
    return choice == 1 && GetPopFont().font != nullptr;
}

template <typename BuildFn> const Glyph* CachedGlyph(GlyphCache& cache, uint32_t cp, int height, BuildFn build) {
    auto& slot = cache[{ cp, height }];
    if (!slot) {
        auto built = std::make_unique<Glyph>();
        if (!build(&built->g)) {
            cache.erase({ cp, height });
            return nullptr;
        }
        slot = std::move(built);
    }
    return slot.get();
}

} // namespace

extern "C" const unsigned char* Port_Font_Glyph(uint32_t cp, int height, int* tex_width, int* draw_width,
                                                int* advance) {
    if (height <= 0 || height > HU_GLYPH_MAX_HEIGHT) {
        return nullptr;
    }
    if (const unsigned char* own = Port_LangRomGlyph(cp, height, tex_width, draw_width, advance)) {
        return own;
    }
    const hu_glyph_style style = hu_glyph_style_for(height, HU_GLYPH_EDGED);
    const Glyph* g = nullptr;
    if (UsePop()) {
        PopFont& font = GetPopFont();
        if (hu_pop_has(font.font, cp)) {
            g = CachedGlyph(font.glyphs, cp, height, [&](hu_glyph* out) {
                return hu_pop_glyph(font.font, cp, height, style, out);
            });
        }
    }
    if (g == nullptr) {
        Unifont& font = GetUnifont();
        if (!hu_unifont_has(font.font, cp)) {
            return nullptr;
        }
        g = CachedGlyph(font.glyphs, cp, height, [&](hu_glyph* out) {
            return hu_unifont_glyph(font.font, cp, height, style, out);
        });
        if (g == nullptr) {
            return nullptr;
        }
    }
    *tex_width = g->g.tex_width;
    *draw_width = g->g.draw_width;
    *advance = g->g.advance;
    return g->g.tex;
}
