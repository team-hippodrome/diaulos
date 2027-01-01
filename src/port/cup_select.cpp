// Select screens for custom cups (cup_select.h, docs/CUP_SELECT_SCREENS.md): reads the cup-select.json files of the mod folders, brings
// their pictures to 4:3 or 16:9, and knows where each direction leads.
#include "cup_select.h"
#include "language_rom.h"
#include "mod_cups.h"
#include "mod_model.h"

#include <nlohmann/json.hpp>
#include <stb_image.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace {

constexpr int kHeight = 480, kTile = 320; // pixels of the menu's screen; a tile's largest side (at 3 texels each it stays below 1024)
constexpr int kMaxImage = 8192, kMaxScale = 3;
constexpr const char* kDirections[4] = { "up", "down", "left", "right" };
constexpr const char* kFile = "cup-select.json";

// The game's own pictures a screen can have (ROM archive 8), all 4:3
const std::map<std::string, int> kGamePictures = { { "johto-castle", 0x1A }, { "elite-four", 0x1B }, { "kanto-castle", 0x0D }, { "stadium", 0x0C } };

struct Target {
    int screen = -1, place = -1;
};

struct Place {
    std::string id, name, text;
    double x = 0, y = 0; // in pixels of the picture's file, then 0 to 1
    int cup = -1, screen = -1;
    std::optional<std::array<std::string, 4>> next; // as written. none: the nearest place that way
    std::array<Target, 4> targets;
};

struct Screen {
    std::string id, title, image;
    int gamePicture = -1;
    bool wide = false;
    std::vector<Place> places;
};

struct Select {
    std::string name, description, problem;
    std::vector<Screen> screens;
    std::vector<int> cups;
};

struct Picture {
    CupSelectPicture info = {};
    std::vector<CupSelectTile> tiles;
};

std::vector<Select> gSelects;
std::set<int> gOnAScreen; // the cups that are
std::map<std::string, Picture> gPictures; // by file and shape, for good: display lists point into them
const Picture* gPicture = nullptr;

[[noreturn]] void Fail(const std::string& what) {
    throw std::runtime_error(what);
}

const json& Must(const json& at, const char* key, const std::string& where) {
    if (!at.is_object() || !at.contains(key)) Fail(where + " has no \"" + key + "\"");
    return at[key];
}

void Known(const json& at, const std::set<std::string>& keys, const std::string& where) {
    for (auto& entry : at.items())
        if (keys.count(entry.key()) == 0) Fail(where + " has the key \"" + entry.key() + "\", which is not known");
}

std::string ReadBytes(const std::string& file) {
    std::ifstream in(fs::u8path(file), std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

// A file in the mod's folder, as a full path
std::string OwnFile(const std::string& folder, const std::string& name) {
    const fs::path file = fs::u8path(name);
    if (name.empty() || file.is_absolute() || file.has_root_name() || std::find(file.begin(), file.end(), "..") != file.end()) Fail("the file \"" + name + "\" is not in the mod's folder");
    const auto path = (fs::u8path(folder) / file).u8string();
    return std::string(path.begin(), path.end());
}

Place ReadPlace(const json& entry, const std::string& where) {
    static const std::set<std::string> kKeys = { "id", "x", "y", "cup", "screen", "name", "text", "next" };
    Place place;
    place.id = Must(entry, "id", where);
    const std::string what = where + "'s \"" + place.id + "\"";
    Known(entry, kKeys, what);
    place.x = Must(entry, "x", what);
    place.y = Must(entry, "y", what);
    if (entry.contains("cup") == entry.contains("screen")) Fail(what + " has to have either a \"cup\" or a \"screen\"");
    place.name = Port::GameText(entry.value("name", entry.contains("screen") ? place.id : ""));
    if (entry.contains("text")) place.text = Port_GameTextWrapped(entry["text"].get<std::string>().c_str(), 48);
    if (entry.contains("next")) {
        Known(entry["next"], { "up", "down", "left", "right" }, what + "'s \"next\"");
        place.next.emplace();
        for (int i = 0; i < 4; i++) (*place.next)[i] = entry["next"].value(kDirections[i], "");
    }
    return place;
}

Screen ReadScreen(const json& entry, const std::string& folder, int index) {
    static const std::set<std::string> kKeys = { "id", "title", "picture", "gamePicture", "shape", "places" };
    Screen screen;
    screen.id = Must(entry, "id", "screen " + std::to_string(index + 1));
    const std::string what = "the screen \"" + screen.id + "\"";
    Known(entry, kKeys, what);
    screen.title = Port::GameText(entry.value("title", ""));
    if (entry.contains("picture") == entry.contains("gamePicture")) Fail(what + " has to have either a \"picture\" or a \"gamePicture\"");
    int w = 640, h = kHeight; // what x and y count in
    if (entry.contains("gamePicture")) {
        const auto picture = kGamePictures.find(entry["gamePicture"]);
        if (picture == kGamePictures.end()) Fail(what + " has the \"gamePicture\" \"" + entry["gamePicture"].get<std::string>() + "\", which the game does not have");
        if (entry.contains("shape")) Fail(what + " has a \"shape\", which is only for a picture of its own");
        screen.gamePicture = picture->second;
    } else {
        screen.image = OwnFile(folder, entry["picture"]);
        const std::string bytes = ReadBytes(screen.image);
        int channels = 0;
        if (!stbi_info_from_memory((const stbi_uc*)bytes.data(), (int)bytes.size(), &w, &h, &channels) || w > kMaxImage || h > kMaxImage)
            Fail(what + "'s picture is no PNG or JPEG of at most 8192 x 8192");
        const std::string shape = entry.value("shape", w * 9 > h * 14 ? "16:9" : "4:3"); // (14:9 is between the two)
        if (shape != "16:9" && shape != "4:3") Fail(what + "'s \"shape\" has to be \"4:3\" or \"16:9\"");
        screen.wide = shape == "16:9";
    }
    std::set<std::string> ids;
    for (const json& place : Must(entry, "places", what)) {
        Place& read = screen.places.emplace_back(ReadPlace(place, what));
        if (!ids.insert(read.id).second) Fail(what + " has two places \"" + read.id + "\"");
        if (read.x < 0 || read.y < 0 || read.x > w || read.y > h) Fail(what + "'s \"" + read.id + "\" is not on its picture, which is " + std::to_string(w) + " x " + std::to_string(h));
        read.x /= w;
        read.y /= h;
    }
    if (screen.places.empty()) Fail(what + " has no places");
    return screen;
}

int ScreenOf(const Select& select, const std::string& id) {
    for (size_t i = 0; i < select.screens.size(); i++)
        if (select.screens[i].id == id) return (int)i;
    return -1;
}

// "place" on the same screen, or "screen/place"
Target Find(const Select& select, int screen, const std::string& name, const std::string& whose) {
    const size_t slash = name.find('/');
    const int on = slash == std::string::npos ? screen : ScreenOf(select, name.substr(0, slash));
    const std::string id = slash == std::string::npos ? name : name.substr(slash + 1);
    if (on >= 0)
        for (size_t i = 0; i < select.screens[on].places.size(); i++)
            if (select.screens[on].places[i].id == id) return { on, (int)i };
    Fail(whose + " leads to \"" + name + "\", which there is not");
}

// The nearest place in a direction, for one without "next": what is off to the side counts double
Target Nearest(const Screen& screen, int index, int from, int direction) {
    const double width = screen.wide ? 16.0 / 9 : 4.0 / 3;
    const Place& place = screen.places[from];
    Target best;
    double least = 1e9;
    for (size_t i = 0; i < screen.places.size(); i++) {
        const double dx = (screen.places[i].x - place.x) * width, dy = screen.places[i].y - place.y;
        const double ahead = direction == 0 ? -dy : direction == 1 ? dy : direction == 2 ? -dx : dx, aside = std::abs(direction < 2 ? dx : dy);
        if ((int)i == from || ahead <= 0 || aside > ahead * 2 || ahead + aside * 2 >= least) continue;
        least = ahead + aside * 2;
        best = { index, (int)i };
    }
    return best;
}

// Places the player cannot get to are most likely a slip in "next": for the maker, in the log
void NoteUnreachable(const Select& select, const std::string& folder) {
    std::set<std::pair<int, int>> seen = { { 0, 0 } };
    std::vector<std::pair<int, int>> open = { { 0, 0 } };
    while (!open.empty()) {
        const auto [screen, place] = open.back();
        open.pop_back();
        const Place& at = select.screens[screen].places[place];
        const auto reach = [&](int s, int p) {
            if (s >= 0 && seen.insert({ s, p }).second) open.push_back({ s, p });
        };
        for (const Target& target : at.targets) reach(target.screen, target.place);
        reach(at.screen, 0);
    }
    for (size_t s = 0; s < select.screens.size(); s++)
        for (size_t p = 0; p < select.screens[s].places.size(); p++)
            if (seen.count({ (int)s, (int)p }) == 0)
                fprintf(stderr, "[cups] %s: nothing leads to \"%s/%s\"\n", folder.c_str(), select.screens[s].id.c_str(), select.screens[s].places[p].id.c_str());
}

void ReadSelect(Select& select, const std::string& folder, const std::function<int(const std::string&, const std::string&)>& cupOf) {
    static const std::set<std::string> kKeys = { "format", "type", "id", "name", "version", "description", "screens" };
    const json file = json::parse(ReadBytes(OwnFile(folder, kFile)));
    if (file.value("format", 0) != 1) Fail("\"format\" is not 1");
    Must(file, "id", "the select screen");
    select.name = Port::GameText(Must(file, "name", "the select screen"));
    select.description = Port_GameTextWrapped(file.value("description", "").c_str(), 48);
    Known(file, kKeys, "the select screen");
    const json& screens = Must(file, "screens", "the select screen");
    for (const json& entry : screens) {
        select.screens.push_back(ReadScreen(entry, folder, (int)select.screens.size()));
        if (ScreenOf(select, select.screens.back().id) != (int)select.screens.size() - 1) Fail("there are two screens \"" + select.screens.back().id + "\"");
    }
    if (select.screens.empty()) Fail("it has no screens");
    for (size_t s = 0; s < select.screens.size(); s++) {
        Screen& screen = select.screens[s];
        for (size_t p = 0; p < screen.places.size(); p++) {
            Place& place = screen.places[p];
            const json& entry = screens[s]["places"][p];
            const std::string whose = "\"" + screen.id + "/" + place.id + "\"";
            if (entry.contains("cup")) {
                place.cup = cupOf(entry["cup"], folder);
                if (place.cup < 0) Fail(whose + " needs the cup \"" + entry["cup"].get<std::string>() + "\", which there is not");
                if (std::find(select.cups.begin(), select.cups.end(), place.cup) == select.cups.end()) select.cups.push_back(place.cup);
            } else {
                place.screen = ScreenOf(select, entry["screen"]);
                if (place.screen < 0) Fail(whose + " opens the screen \"" + entry["screen"].get<std::string>() + "\", which there is not");
            }
            for (int d = 0; d < 4; d++) {
                if (!place.next) place.targets[d] = Nearest(screen, (int)s, (int)p, d);
                else if (!(*place.next)[d].empty()) place.targets[d] = Find(select, (int)s, (*place.next)[d], whose);
            }
        }
    }
    if (select.cups.empty()) Fail("it has no cups");
    NoteUnreachable(select, folder);
}

// What the n texels of a row or column of the new picture take from the old one's `from`: a triangle as wide as the step
// from one to the next, which is the mean of what it covers going down and a blend going up
std::vector<std::vector<std::pair<int, float>>> Weights(int from, int n) {
    std::vector<std::vector<std::pair<int, float>>> all(n);
    const double step = (double)from / n, reach = std::max(1.0, step);
    for (int i = 0; i < n; i++) {
        const double middle = (i + 0.5) * step - 0.5;
        double sum = 0;
        for (int at = (int)std::ceil(middle - reach); at <= (int)std::floor(middle + reach); at++) {
            const double weight = 1 - std::abs(at - middle) / reach;
            if (weight <= 0) continue;
            all[i].emplace_back(std::clamp(at, 0, from - 1), (float)weight);
            sum += weight;
        }
        for (auto& entry : all[i]) entry.second /= (float)sum;
    }
    return all;
}

std::vector<uint8_t> Scale(const stbi_uc* rgb, int w, int h, int nw, int nh) {
    const auto across = Weights(w, nw), down = Weights(h, nh);
    std::vector<float> rows((size_t)nw * h * 3);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < nw; x++)
            for (const auto& [from, weight] : across[x])
                for (int c = 0; c < 3; c++) rows[((size_t)y * nw + x) * 3 + c] += rgb[((size_t)y * w + from) * 3 + c] * weight;
    std::vector<uint8_t> out((size_t)nw * nh * 3);
    std::vector<float> row((size_t)nw * 3);
    for (int y = 0; y < nh; y++) {
        std::fill(row.begin(), row.end(), 0.0f);
        for (const auto& [from, weight] : down[y])
            for (int i = 0; i < nw * 3; i++) row[i] += rows[(size_t)from * nw * 3 + i] * weight;
        for (int i = 0; i < nw * 3; i++) out[(size_t)y * nw * 3 + i] = (uint8_t)std::clamp(row[i] + 0.5f, 0.0f, 255.0f);
    }
    return out;
}

Picture MakePicture(const std::string& file, bool wide) {
    Picture picture;
    const std::string bytes = ReadBytes(file);
    int w = 0, h = 0, channels = 0;
    std::unique_ptr<stbi_uc, void (*)(void*)> rgb(stbi_load_from_memory((const stbi_uc*)bytes.data(), (int)bytes.size(), &w, &h, &channels, 3), stbi_image_free);
    if (rgb == nullptr) {
        fprintf(stderr, "[cups] %s is not a picture\n", file.c_str());
        return picture;
    }
    const int width = wide ? 854 : 640, scale = std::clamp((h + kHeight - 1) / kHeight, 1, kMaxScale);
    const int nw = width * scale, nh = kHeight * scale;
    const std::vector<uint8_t> scaled = Scale(rgb.get(), w, h, nw, nh);
    picture.info = { wide, scale, 0 };
    for (int y = 0; y < kHeight; y += kTile) {
        for (int x = 0; x < width; x += kTile) {
            CupSelectTile tile = { nullptr, 0, 0, x, y, std::min(kTile, width - x), std::min(kTile, kHeight - y) };
            tile.width = tile.w * scale + 2;
            tile.height = tile.h * scale + 2;
            auto* image = new Mods::Image{ tile.width, tile.height, std::vector<uint8_t>((size_t)tile.width * tile.height * 4, 0xFF) }; // (for good)
            for (int ty = 0; ty < tile.height; ty++)
                for (int tx = 0; tx < tile.width; tx++) {
                    const int fx = std::clamp(x * scale + tx - 1, 0, nw - 1), fy = std::clamp(y * scale + ty - 1, 0, nh - 1);
                    std::copy_n(&scaled[((size_t)fy * nw + fx) * 3], 3, &image->rgba[((size_t)ty * tile.width + tx) * 4]);
                }
            tile.texture = Mods::TextureOf(*image);
            picture.tiles.push_back(tile);
        }
    }
    picture.info.tiles = (int)picture.tiles.size();
    return picture;
}

} // namespace

std::vector<std::string> CupSelect::CupFolders(const std::string& folder) {
    std::vector<std::string> found;
    std::error_code error;
    if (!fs::exists(fs::u8path(folder) / kFile, error)) return found;
    for (auto& entry : fs::directory_iterator(fs::u8path(folder) / "cups", error)) {
        if (!entry.is_directory(error)) continue;
        const auto path = entry.path().u8string();
        found.emplace_back(path.begin(), path.end());
    }
    std::sort(found.begin(), found.end());
    return found;
}

void CupSelect::Load(const std::vector<std::string>& folders, const std::function<int(const std::string&, const std::string&)>& cupOf) {
    gSelects.clear();
    gOnAScreen.clear();
    for (const std::string& folder : folders) {
        std::error_code error;
        if (!fs::exists(fs::u8path(folder) / kFile, error)) continue;
        Select select;
        const auto name = fs::u8path(folder).filename().u8string();
        select.name = std::string(name.begin(), name.end());
        try {
            ReadSelect(select, folder, cupOf);
            gOnAScreen.insert(select.cups.begin(), select.cups.end());
            fprintf(stderr, "[cups] %s: %zu screens, %zu cups\n", folder.c_str(), select.screens.size(), select.cups.size());
        } catch (const std::exception& e) { // (its cups are in the list themselves then)
            fprintf(stderr, "[cups] %s cannot be shown: %s\n", folder.c_str(), e.what());
            select.problem = Port_GameTextWrapped(e.what(), 48);
        }
        gSelects.push_back(std::move(select));
    }
}

extern "C" {

int Port_CupSelect_Rows(void) {
    const int cups = Port_ModCups_Count(); // (reads everything, the first time)
    return (int)gSelects.size() + cups - (int)gOnAScreen.size();
}

int Port_CupSelect_Row(int row, int* select) {
    *select = row < (int)gSelects.size() ? row : -1;
    if (*select >= 0) return -1;
    row -= (int)gSelects.size();
    int cup = 0;
    while (gOnAScreen.count(cup) != 0 || row-- > 0) cup++;
    return cup;
}

void Port_CupSelect_Info(int index, CupSelectInfo* info) {
    const Select& select = gSelects.at(index);
    *info = { select.name.c_str(), select.description.c_str(), select.problem.c_str(), (int)select.cups.size(), 0 };
    for (int cup : select.cups) {
        ModCupInfo own;
        Port_ModCups_Info(cup, &own);
        info->cleared += own.cleared;
    }
}

void Port_CupSelect_Screen(int select, int index, CupSelectScreen* info) {
    const Screen& screen = gSelects.at(select).screens.at(index);
    *info = { screen.title.empty() ? gSelects[select].name.c_str() : screen.title.c_str(), screen.gamePicture, (int)screen.places.size() };
}

void Port_CupSelect_Place(int select, int screen, int index, CupSelectPlace* info) {
    const Place& place = gSelects.at(select).screens.at(screen).places.at(index);
    *info = { (float)place.x, (float)place.y, place.cup, place.screen, place.name.c_str(), place.text.c_str() };
}

int Port_CupSelect_Move(int select, int* screen, int* place, int direction) {
    const Target& target = gSelects.at(select).screens.at(*screen).places.at(*place).targets.at(direction);
    if (target.screen < 0) return 0;
    *screen = target.screen;
    *place = target.place;
    return 1;
}

int Port_CupSelect_Picture(int select, int index, CupSelectPicture* picture) {
    const Screen& screen = gSelects.at(select).screens.at(index);
    if (screen.image.empty()) return 0;
    const std::string key = screen.image + (screen.wide ? "|16:9" : "|4:3");
    auto found = gPictures.find(key);
    if (found == gPictures.end()) found = gPictures.emplace(key, MakePicture(screen.image, screen.wide)).first;
    gPicture = &found->second;
    *picture = gPicture->info;
    return picture->tiles > 0;
}

void Port_CupSelect_Tile(int tile, CupSelectTile* info) {
    *info = gPicture->tiles.at(tile);
}

const void* Port_CupSelect_Marker(int* size) {
    constexpr int kSize = 128;
    static Mods::Image* image = nullptr;
    if (image == nullptr) {
        image = new Mods::Image{ kSize, kSize, std::vector<uint8_t>(kSize * kSize * 4) };
        for (int y = 0; y < kSize; y++)
            for (int x = 0; x < kSize; x++) {
                const double r = std::hypot(x + 0.5 - kSize / 2, y + 0.5 - kSize / 2);
                uint8_t* texel = &image->rgba[((size_t)y * kSize + x) * 4];
                texel[0] = texel[1] = texel[2] = (uint8_t)(std::clamp((kSize * 0.34 - r) / 2, 0.0, 1.0) * 255);
                texel[3] = (uint8_t)(std::clamp((kSize * 0.48 - r) / 2, 0.0, 1.0) * 255);
            }
    }
    *size = kSize;
    return Mods::TextureOf(*image);
}

} // extern "C"
