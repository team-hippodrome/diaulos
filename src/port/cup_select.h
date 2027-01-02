#ifndef CUP_SELECT_H
#define CUP_SELECT_H
// Select screens for custom cups (docs/CUP_SELECT_SCREENS.md): a mod folder with a cup-select.json, which puts cups at places on
// pictures and says where each direction leads. cup_select.cpp reads them, cup_select_game.c shows them from the Custom Cups
// menu (mod_cup_game.c).
#ifdef __cplusplus
extern "C" {
#endif

// The rows of the Custom Cups menu: the select screens, then the cups that are on none of them
int Port_CupSelect_Rows(void);
int Port_CupSelect_Row(int row, int* select); // the row's cup, or -1 and its select screen
// Texts are the game's. problem: empty when it can be shown
typedef struct CupSelectInfo {
    const char *name, *description, *problem;
    int cups, cleared;
} CupSelectInfo;
void Port_CupSelect_Info(int select, CupSelectInfo* info);

typedef struct CupSelectScreen {
    const char* title; // the select's name if the screen has none
    int gamePicture;   // one of the game's (ResourceManager_LoadImage), or -1: its own (Port_CupSelect_Picture)
    int places;
    int music; // mod_music.h. 0: the main menu's
} CupSelectScreen;
void Port_CupSelect_Screen(int select, int screen, CupSelectScreen* info);

typedef struct CupSelectPlace {
    float x, y;       // on the picture, 0 to 1
    int cup, screen;  // what A opens: a cup, a screen (else -1),
    int divisions;    // or a window with this many cups
    const char *name, *description; // of its own, else empty
} CupSelectPlace;
void Port_CupSelect_Place(int select, int screen, int place, CupSelectPlace* info);
typedef struct CupSelectDivision {
    int cup;
    const char *name, *description; // of its own, else empty
} CupSelectDivision;
void Port_CupSelect_Division(int select, int screen, int place, int division, CupSelectDivision* info);
// Where up, down, left, right (0 to 3) lead from a place: changes both, and answers 0 if nowhere
int Port_CupSelect_Move(int select, int* screen, int* place, int direction);

// A screen's own picture, in tiles that fill it from left to right and top to bottom. A tile's texture has one texel more on
// each side than it shows, for the filter. 0: there is none
typedef struct CupSelectTile {
    const void* texture; // for gDPSetTextureImage (TextureOf, mod_model.h)
    int width, height;   // the texture's
    int x, y;            // where the tile begins on the picture, and
    int w, h;            // its size, in pixels of a screen 480 high
} CupSelectTile;
typedef struct CupSelectPicture {
    int wide;  // made for 16:9 (854 x 480), not for 4:3 (640 x 480)
    int scale; // texels to one of those pixels
    int tiles;
} CupSelectPicture;
int Port_CupSelect_Picture(int select, int screen, CupSelectPicture* picture);
void Port_CupSelect_Tile(int tile, CupSelectTile* info); // of the last picture asked for
// What shows while the cursor is on a place. The texture has a clear texel around it. 0: there is none
typedef struct CupSelectBanner {
    const void* texture;
    int width, height; // the texture's
    float x, y, w, h;  // its middle and size on the picture, 0 to 1
} CupSelectBanner;
int Port_CupSelect_Banner(int select, int screen, int place, CupSelectBanner* banner);
const void* Port_CupSelect_Marker(int* size);            // white inside a black ring, for the places

// cup_select_game.c: the screens, while the Custom Cups menu runs
enum { CUP_SELECT_STAYS, CUP_SELECT_BACK, CUP_SELECT_CUP };
void CupSelect_Open(int select);      // shows its first screen, or the one the player left last
int CupSelect_Update(int* cup);       // reads the pad. CUP_SELECT_CUP: A on a place with the cup in *cup
void CupSelect_Draw(void);
void CupSelect_StartMusic(void);      // that of the screen it is on
void CupMenu_SetMusic(int music);     // (mod_cup_game.c) plays this from now on, if it does not already. 0: the main menu's
void CupMenu_DrawLines(int y, const char* text); // (mod_cup_game.c) in the menu's panels, closer than the font has them

#ifdef __cplusplus
}

#include <functional>
#include <string>
#include <vector>

namespace CupSelect {
// The folders of a select screen's own cups: <folder>/cups/*, if it has a cup-select.json
std::vector<std::string> CupFolders(const std::string& folder);
// Reads those of the mod folders. cupOf: the index of the cup with this id, one in this folder before others; -1: none
void Load(const std::vector<std::string>& folders, const std::function<int(const std::string& id, const std::string& folder)>& cupOf);
} // namespace CupSelect
#endif
#endif
