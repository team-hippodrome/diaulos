// GSC shiny colours (test): Stadium 2 colours a shiny Pokémon by turning the hue of its whole model by the amount in
// the species table (D_801270B0 +4, SpeciesTable_GetShinyColorAdjustment; Scyther -110°: green to red), so most shinies differ from Gold,
// Silver and Crystal, whose shinies have their own two-colour palette. With this on, a shiny is recoloured from the
// Game Boy palettes instead: each texel near one of the species' two normal GBC colours is moved the way that colour
// moves to its shiny counterpart (hue turned, saturation scaled, lightness shifted), texels far from both stay.
//
// No Nintendo data is kept in the repository: the palettes (PokemonPalettes, 8 bytes per Pokémon: the normal pair,
// then the shiny pair, RGB555) are read from a Gold, Silver or Crystal ROM the player already gives the port, the
// Transfer Pak carts (PORT_GB_ROM..4) or PORT_GSC_SHINY_ROM. Without one the game's own shiny hue stays.
//
// The species reaches the texel functions inside the colour adjustment itself (Port_GscShinyAdjustment): hue = the
// species, saturation step -128 (the game never uses it; its steps are small) and brightness step 'G'. So every path
// that recolours with SpeciesTable_GetShinyColorAdjustment's value (models, icons, mini-games) takes it without further hooks.
// The species whose shiny has its own textures (Clefairy, Gyarados, ...: table value -1) keep them.
#include "gsc_shiny.h"
#include "enhancements.h"
#include "gb_cart_art.h"
#include "file_io.h"

#include <libultraship/libultraship.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

namespace {

constexpr int kSpecies = 251;

struct Hsl {
    float h, s, l; // h in degrees [0, 360), s and l in [0, 1]
};

struct SpeciesMap {
    bool valid = false;
    Hsl normal[2];
    Hsl shiny[2];
};

SpeciesMap gMaps[kSpecies + 1];
bool gLoaded = false;
bool gHave = false;
std::once_flag gOnce;

Hsl ToHsl(float r, float g, float b) {
    const float mx = std::fmax(r, std::fmax(g, b));
    const float mn = std::fmin(r, std::fmin(g, b));
    Hsl o;
    o.l = (mx + mn) * 0.5f;
    const float d = mx - mn;
    if (d <= 1e-6f) {
        o.h = 0;
        o.s = 0;
        return o;
    }
    o.s = d / (1.0f - std::fabs(2.0f * o.l - 1.0f));
    if (o.s > 1) o.s = 1;
    if (mx == r) {
        o.h = 60.0f * std::fmod((g - b) / d + 6.0f, 6.0f);
    } else if (mx == g) {
        o.h = 60.0f * ((b - r) / d + 2.0f);
    } else {
        o.h = 60.0f * ((r - g) / d + 4.0f);
    }
    return o;
}

void FromHsl(const Hsl& c, float& r, float& g, float& b) {
    const float ch = (1.0f - std::fabs(2.0f * c.l - 1.0f)) * c.s;
    float hp = std::fmod(c.h, 360.0f);
    if (hp < 0) hp += 360.0f;
    hp /= 60.0f;
    const float x = ch * (1.0f - std::fabs(std::fmod(hp, 2.0f) - 1.0f));
    float r1 = 0, g1 = 0, b1 = 0;
    if (hp < 1) { r1 = ch; g1 = x; }
    else if (hp < 2) { r1 = x; g1 = ch; }
    else if (hp < 3) { g1 = ch; b1 = x; }
    else if (hp < 4) { g1 = x; b1 = ch; }
    else if (hp < 5) { r1 = x; b1 = ch; }
    else { r1 = ch; b1 = x; }
    const float m = c.l - ch * 0.5f;
    r = r1 + m;
    g = g1 + m;
    b = b1 + m;
}

Hsl FromRgb555(uint16_t v) {
    return ToHsl((v & 31) / 31.0f, ((v >> 5) & 31) / 31.0f, ((v >> 10) & 31) / 31.0f);
}

float HueDelta(float from, float to) { // the shortest turn, (-180, 180]
    float d = std::fmod(to - from, 360.0f);
    if (d > 180) d -= 360;
    if (d <= -180) d += 360;
    return d;
}

float Smooth(float a, float b, float x) {
    float t = (x - a) / (b - a);
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    return t * t * (3 - 2 * t);
}

bool ReadFile(const char* path, std::vector<uint8_t>& out) {
    FILE* f = Port::OpenFileUtf8(path, "rb");
    if (f == nullptr) return false;
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0 || n > (8 << 20)) {
        fclose(f);
        return false;
    }
    out.resize((size_t)n);
    const bool ok = fread(out.data(), 1, out.size(), f) == out.size();
    fclose(f);
    return ok;
}

bool LoadFrom(const char* path) {
    std::vector<uint8_t> rom;
    if (path == nullptr || *path == 0 || !ReadFile(path, rom)) return false;
    const std::string version = Port::GbCartVersion(rom);
    if (version != "gold" && version != "silver" && version != "crystal") return false;
    // PokemonPalettes starts with entry 000 (RGB 30,22,17 / 16,14,19, normal and shiny alike)
    static const uint8_t kPal000[] = { 0xDE, 0x46, 0xD0, 0x4D, 0xDE, 0x46, 0xD0, 0x4D };
    size_t at = SIZE_MAX;
    for (size_t i = 0; i + sizeof kPal000 <= rom.size(); i++) {
        if (memcmp(&rom[i], kPal000, sizeof kPal000) == 0) {
            at = i;
            break;
        }
    }
    if (at == SIZE_MAX || at + (size_t)(kSpecies + 1) * 8 > rom.size()) return false;
    for (int sp = 1; sp <= kSpecies; sp++) {
        const uint8_t* e = &rom[at + (size_t)sp * 8];
        SpeciesMap& m = gMaps[sp];
        for (int i = 0; i < 2; i++) {
            m.normal[i] = FromRgb555((uint16_t)(e[i * 2] | (e[i * 2 + 1] << 8)));
            m.shiny[i] = FromRgb555((uint16_t)(e[4 + i * 2] | (e[4 + i * 2 + 1] << 8)));
        }
        m.valid = memcmp(e, e + 4, 4) != 0; // identical pairs: nothing to change
    }
    fprintf(stderr, "[gsc-shiny] palettes from %s (%s)\n", path, version.c_str());
    return true;
}

void Load() {
    std::call_once(gOnce, [] {
        static const char* vars[] = { "PORT_GSC_SHINY_ROM", "PORT_GB_ROM", "PORT_GB_ROM2", "PORT_GB_ROM3",
                                      "PORT_GB_ROM4" };
        for (const char* v : vars) {
            if (LoadFrom(getenv(v))) {
                gHave = true;
                break;
            }
        }
        if (!gHave) {
            fprintf(stderr, "[gsc-shiny] no Gold/Silver/Crystal ROM given: the game's own shiny colours stay\n");
        }
        gLoaded = true;
    });
}

// How close a texel is to one palette colour: 1 on it, falling to 0 away from it. Chromatic palette colours are
// matched by hue first (the textures are shaded, so lightness counts only loosely, enough to tell a light colour
// from a dark one); a grey palette colour by saturation and lightness.
float Closeness(const Hsl& t, const Hsl& p) {
    if (p.s < 0.2f) {
        const float ds = (t.s - p.s) / 0.35f;
        const float dl = (t.l - p.l) / 0.5f;
        return std::exp(-(ds * ds + dl * dl));
    }
    const float dh = HueDelta(t.h, p.h) / 40.0f;
    const float ds = (t.s - p.s) / 0.9f;
    const float dl = (t.l - p.l) / 0.45f; // the light colour vs the dark one, loosely
    return std::exp(-(dh * dh + ds * ds + dl * dl)) * Smooth(0.06f, 0.22f, t.s);
}

Hsl Move(const Hsl& t, const Hsl& n, const Hsl& s) {
    Hsl o = t;
    if (n.s < 0.2f) {
        // a grey turned into a colour (or another grey): take the shiny hue, add its saturation
        o.h = s.h;
        o.s = t.s + (s.s - n.s);
    } else {
        // the shiny hue, keeping part of the texel's own offset from the palette colour: a full turn kept it
        // whole, and Steelix's blue-grey (30° off its lavender) came out salmon instead of gold
        o.h = s.h + HueDelta(n.h, t.h) * 0.4f;
        float k = s.s / n.s;
        k = k < 0.4f ? 0.4f : k > 2.5f ? 2.5f : k;
        o.s = t.s * k;
    }
    o.s = o.s < 0 ? 0 : o.s > 1 ? 1 : o.s;
    o.l = t.l + (s.l - n.l) * 0.5f;
    o.l = o.l < 0 ? 0 : o.l > 1 ? 1 : o.l;
    return o;
}

void Recolor(int species, float& r, float& g, float& b) {
    const SpeciesMap& m = gMaps[species];
    const Hsl t = ToHsl(r, g, b);
    const float w0 = Closeness(t, m.normal[0]);
    const float w1 = Closeness(t, m.normal[1]);
    const float sum = w0 + w1;
    if (sum < 1e-3f) return;
    const Hsl a = Move(t, m.normal[0], m.shiny[0]);
    const Hsl c = Move(t, m.normal[1], m.shiny[1]);
    // blend the two moves by closeness (hue along the shorter turn), then fade by how close the texel is at all
    Hsl o;
    const float f = w1 / sum;
    o.h = a.h + HueDelta(a.h, c.h) * f;
    o.s = a.s + (c.s - a.s) * f;
    o.l = a.l + (c.l - a.l) * f;
    const float strength = std::fmin(1.0f, std::fmax(w0, w1) * 1.6f);
    float r2, g2, b2;
    FromHsl(o, r2, g2, b2);
    r += (r2 - r) * strength;
    g += (g2 - g) * strength;
    b += (b2 - b) * strength;
}

int Round(float v, int max) {
    int i = (int)(v * max + 0.5f);
    return i < 0 ? 0 : i > max ? max : i;
}

} // namespace

extern "C" int Port_Enh_GscShinyEnabled(void) {
    const char* v = getenv("PORT_GSC_SHINY");
    if (v != nullptr && *v != '\0') return atoi(v) != 0;
    return CVarGetInteger("gEnhancements.GscShinyColors", 0) != 0; // off by default (a test)
}

extern "C" void Port_Enh_SetGscShinyEnabled(int on) {
    CVarSetInteger("gEnhancements.GscShinyColors", on ? 1 : 0);
    CVarSave();
}

extern "C" uint32_t Port_GscShinyAdjustment(int species, uint32_t original) {
    if (species < 1 || species > kSpecies || !Port_Enh_GscShinyEnabled()) return original;
    Load();
    if (!gHave || !gMaps[species].valid) return original;
    // ColorAdjustment's word: hue (s16) in the high half, then the saturation and brightness steps
    return ((uint32_t)(uint16_t)species << 16) | ((uint32_t)0x80 << 8) | (uint32_t)'G';
}

extern "C" int Port_GscShinySpecies(uint32_t adjustment) {
    if ((adjustment & 0xFFFF) != ((0x80 << 8) | 'G')) return 0;
    const int species = (int)(adjustment >> 16);
    return (species >= 1 && species <= kSpecies && gMaps[species].valid) ? species : 0;
}

extern "C" uint16_t Port_GscShinyRGB5551(uint16_t color, int species) {
    if (!(color & 1)) return color;
    float r = ((color >> 11) & 31) / 31.0f, g = ((color >> 6) & 31) / 31.0f, b = ((color >> 1) & 31) / 31.0f;
    Recolor(species, r, g, b);
    return (uint16_t)((Round(r, 31) << 11) | (Round(g, 31) << 6) | (Round(b, 31) << 1) | 1);
}

extern "C" uint32_t Port_GscShinyRGBA8(uint32_t rgba, int species) {
    if ((rgba & 0xFF) == 0) return rgba;
    float r = ((rgba >> 24) & 255) / 255.0f, g = ((rgba >> 16) & 255) / 255.0f, b = ((rgba >> 8) & 255) / 255.0f;
    Recolor(species, r, g, b);
    return ((uint32_t)Round(r, 255) << 24) | ((uint32_t)Round(g, 255) << 16) | ((uint32_t)Round(b, 255) << 8) |
           (rgba & 0xFF);
}
