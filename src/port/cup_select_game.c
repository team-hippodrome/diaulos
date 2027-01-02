// The select screens for custom cups, as the Custom Cups menu shows them (cup_select.h; mod_cup_game.c has the menu).
#include <math.h>
#include <stdio.h>

#include "global.h"
#include "controller.h"
#include "44E70.h"
#include "67F00.h"
#include "71E10.h"

#include "DiaulosPort.h"
#include "cup_select.h"
#include "language_rom.h"
#include "mod_cups.h"

#define BAR_HEIGHT 32     // the title's
#define PANEL_HEIGHT 128  // what is at the cursor: four lines
#define PANEL_LOW 352     // the panel's place, and that
#define PANEL_HIGH 40     // for a cursor it would cover
#define WINDOW_WIDTH 400  // the divisions'
#define WINDOW_MIDDLE 192 // between the title and the panel
#define WINDOW_ROW 30
#define FADE 5
#define BANNER_FADE 8
#define PULSE 40          // updates from one swell of the cursor to the next

extern void BgStage_AdvanceFrame(void);
extern void BgStage_DrawFrame(void);
extern u8 StageContext_GetFadeMode(void);
extern void StageFade_StartFromOpaque(s32);
extern void StageFade_StartFromTransparent(s32);
extern void Audio_PlayCue(u32 sound);
extern void Audio_FadeOutMusic(s32 frames);
extern void Font_DrawAlignedText(s32 x, s32 y, s32 mode, const char* text);
extern void Font_SetActive(s32 a0, s32 a1);
extern void Font_SetEnvColor(s32 r, s32 g, s32 b, s32 a);
extern void Font_SetPrimColor(s32 r, s32 g, s32 b, s32 a);
extern void Font_ResetDrawState(void);
extern void Font_EndDraw(void);

enum { HERE, LEAVING, ENTERING };

static s32 sSelect = -1, sScreen, sPlace;
static s32 sNextScreen, sNextPlace, sState; // another screen comes in from black
static s32 sDivision = -1; // the cursor in the window of the place's divisions. -1: it is closed
static s32 sTimer;

// Where the picture is on the 640 x 480 of the menu, and how large its pixels are there
static f32 sX, sY, sSize;

static s32 MusicOf(s32 index) {
    CupSelectScreen screen;
    Port_CupSelect_Screen(sSelect, index, &screen);
    return screen.music;
}

void CupSelect_StartMusic(void) {
    CupMenu_SetMusic(MusicOf(sScreen));
}

void CupSelect_Open(int select) {
    if (select != sSelect) {
        sScreen = sPlace = 0;
        sDivision = -1;
    }
    sSelect = select;
    sState = HERE;
    sTimer = 0;
}

static void GoTo(s32 screen, s32 place) {
    if (screen == sScreen) {
        sPlace = place;
        return;
    }
    sNextScreen = screen;
    sNextPlace = place;
    sState = LEAVING;
    if (MusicOf(screen) != MusicOf(sScreen)) {
        Audio_FadeOutMusic(FADE);
    }
    StageFade_StartFromTransparent(FADE);
}

// B on a screen that another one opens goes back there. 0: none does
static s32 GoBack(void) {
    CupSelectScreen screen;
    CupSelectPlace place;
    s32 s, p;

    for (s = 0; s < sScreen; s++) {
        Port_CupSelect_Screen(sSelect, s, &screen);
        for (p = 0; p < screen.places; p++) {
            Port_CupSelect_Place(sSelect, s, p, &place);
            if (place.screen == sScreen) {
                GoTo(s, p);
                return 1;
            }
        }
    }
    return 0;
}

static int UpdateDivisions(int* cup) {
    CupSelectPlace place;
    CupSelectDivision division;
    const s32 before = sDivision;

    Port_CupSelect_Place(sSelect, sScreen, sPlace, &place);
    if (D_80087200->buttonsRepeat & U_JPAD) {
        sDivision = sDivision > 0 ? sDivision - 1 : place.divisions - 1;
    } else if (D_80087200->buttonsRepeat & D_JPAD) {
        sDivision = sDivision + 1 < place.divisions ? sDivision + 1 : 0;
    }
    if (sDivision != before) {
        Audio_PlayCue(1);
    } else if (D_80087200->buttonsPressed & B_BUTTON) {
        sDivision = -1;
        Audio_PlayCue(3);
    } else if (D_80087200->buttonsPressed & A_BUTTON) {
        Port_CupSelect_Division(sSelect, sScreen, sPlace, sDivision, &division);
        *cup = division.cup;
        return CUP_SELECT_CUP;
    }
    return CUP_SELECT_STAYS;
}

int CupSelect_Update(int* cup) {
    static const u16 kPads[4] = { U_JPAD, D_JPAD, L_JPAD, R_JPAD };
    CupSelectPlace place;
    s32 i;

    sTimer++;
    if (sState != HERE) {
        if (sState == LEAVING && StageContext_GetFadeMode() == 1) {
            sScreen = sNextScreen;
            sPlace = sNextPlace;
            CupSelect_StartMusic();
            sState = ENTERING;
            StageFade_StartFromOpaque(FADE);
        } else if (sState == ENTERING && StageContext_GetFadeMode() == 0) {
            sState = HERE;
        }
        return CUP_SELECT_STAYS;
    }
    if (sDivision >= 0) {
        return UpdateDivisions(cup);
    }
    for (i = 0; i < 4; i++) {
        if (D_80087200->buttonsRepeat & kPads[i]) {
            s32 screen = sScreen, at = sPlace;
            if (Port_CupSelect_Move(sSelect, &screen, &at, i)) {
                Audio_PlayCue(1);
                sTimer = 0;
                GoTo(screen, at);
            }
            return CUP_SELECT_STAYS;
        }
    }
    if (D_80087200->buttonsPressed & B_BUTTON) {
        if (!GoBack()) {
            return CUP_SELECT_BACK;
        }
        Audio_PlayCue(3);
    } else if (D_80087200->buttonsPressed & A_BUTTON) {
        Port_CupSelect_Place(sSelect, sScreen, sPlace, &place);
        if (place.divisions > 0) {
            sDivision = 0;
            Audio_PlayCue(2);
            return CUP_SELECT_STAYS;
        }
        if (place.screen < 0) {
            *cup = place.cup;
            return CUP_SELECT_CUP;
        }
        Audio_PlayCue(2);
        GoTo(place.screen, 0);
    }
    return CUP_SELECT_STAYS;
}

// ---- drawing ----

// 1-cycle drawing of a texture of the port's; the caller sets the combiner
static void LoadTexture(const void* texture, s32 width, s32 height) {
    const s32 line = (width * 2 + 7) >> 3;
    gDPSetTextureImage(D_800D0510++, G_IM_FMT_RGBA, G_IM_SIZ_32b, width, texture);
    gDPSetTile(D_800D0510++, G_IM_FMT_RGBA, G_IM_SIZ_32b, line, 0, G_TX_LOADTILE, 0, G_TX_CLAMP, G_TX_NOMASK, 0, G_TX_CLAMP, G_TX_NOMASK, 0);
    gDPLoadSync(D_800D0510++);
    gDPLoadTile(D_800D0510++, G_TX_LOADTILE, 0, 0, (width - 1) << 2, (height - 1) << 2);
    gDPPipeSync(D_800D0510++);
    gDPSetTile(D_800D0510++, G_IM_FMT_RGBA, G_IM_SIZ_32b, line, 0, G_TX_RENDERTILE, 0, G_TX_CLAMP, G_TX_NOMASK, 0, G_TX_CLAMP, G_TX_NOMASK, 0);
    gDPSetTileSize(D_800D0510++, G_TX_RENDERTILE, 0, 0, (width - 1) << 2, (height - 1) << 2);
}

static void Begin2D(void) {
    gDPPipeSync(D_800D0510++);
    gDPSetCycleType(D_800D0510++, G_CYC_1CYCLE);
    gDPSetTexturePersp(D_800D0510++, G_TP_NONE);
    gDPSetTextureLUT(D_800D0510++, G_TT_NONE);
    gDPSetTextureFilter(D_800D0510++, G_TF_BILERP);
    gSPTexture(D_800D0510++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
}

static void DrawPicture(void) {
    CupSelectScreen screen;
    CupSelectPicture picture;
    CupSelectTile tile;
    s32 i;

    sX = sY = 0.0f;
    sSize = 1.0f;
    gDPPipeSync(D_800D0510++);
    gDPSetCycleType(D_800D0510++, G_CYC_FILL);
    gDPSetRenderMode(D_800D0510++, G_RM_NOOP, G_RM_NOOP2);
    gDPSetFillColor(D_800D0510++, 0x00010001);
    gDPFillRectangle(D_800D0510++, 0, 0, 639, 479);
    gDPPipeSync(D_800D0510++);

    Port_CupSelect_Screen(sSelect, sScreen, &screen);
    if (screen.gamePicture >= 0) {
        u8* image = ResourceManager_LoadImage(screen.gamePicture);
        if (image != NULL) {
            Gfx_DrawScreenBackground(image);
        }
        return;
    }
    if (!Port_CupSelect_Picture(sSelect, sScreen, &picture)) {
        return;
    }
    if (picture.wide && Port_WideMarginN64() > 0) { // over the whole picture
        sX = -107.0f;
    } else if (picture.wide) { // between bars above and below
        sSize = 640.0f / 854.0f;
        sY = (480.0f - 480.0f * sSize) / 2.0f;
    }
    Begin2D();
    gDPSetRenderMode(D_800D0510++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    gDPSetCombineMode(D_800D0510++, G_CC_DECALRGB, G_CC_DECALRGB);
    for (i = 0; i < picture.tiles; i++) {
        const s32 step = (s32)(picture.scale * 1024 / sSize + 0.5f);
        Port_CupSelect_Tile(i, &tile);
        LoadTexture(tile.texture, tile.width, tile.height);
        gSPWideTextureRectangle(D_800D0510++, (s32)((sX + tile.x * sSize) * 4), (s32)((sY + tile.y * sSize) * 4),
                                (s32)((sX + (tile.x + tile.w) * sSize) * 4), (s32)((sY + (tile.y + tile.h) * sSize) * 4),
                                G_TX_RENDERTILE, 1 << 5, 1 << 5, step, step); // (past the texel that is there for the filter)
    }
}

static f32 PictureWidth(void) {
    return sX < 0.0f || sSize < 1.0f ? 854.0f * sSize : 640.0f;
}

// A place's middle on the menu's 640 x 480
static void PlaceAt(const CupSelectPlace* place, f32* x, f32* y) {
    *x = sX + place->x * PictureWidth();
    *y = sY + place->y * 480.0f * sSize;
}

static void DrawMarker(const CupSelectPlace* place, f32 size, s32 texture, u32 inside, u32 ring) {
    const s32 step = (s32)(texture * 1024 / size);
    f32 x, y;

    PlaceAt(place, &x, &y);
    gDPPipeSync(D_800D0510++);
    gDPSetPrimColor(D_800D0510++, 0, 0, inside >> 16 & 0xFF, inside >> 8 & 0xFF, inside & 0xFF, 0xFF);
    gDPSetEnvColor(D_800D0510++, ring >> 16 & 0xFF, ring >> 8 & 0xFF, ring & 0xFF, 0xFF);
    gSPWideTextureRectangle(D_800D0510++, (s32)((x - size / 2) * 4), (s32)((y - size / 2) * 4), (s32)((x + size / 2) * 4),
                            (s32)((y + size / 2) * 4), G_TX_RENDERTILE, 0, 0, step, step);
}

static u32 CupColor(const ModCupInfo* cup) {
    return cup->problem[0] != '\0' ? 0x808080 : cup->cleared ? 0xF0B820 : 0xE03028;
}

// A place with divisions is gray if none can be played, and gold once all that can be are won
static u32 PlaceColor(s32 index, const CupSelectPlace* place) {
    CupSelectDivision division;
    ModCupInfo cup;
    u32 color = 0x808080, one;
    s32 i;

    if (place->cup >= 0) {
        Port_ModCups_Info(place->cup, &cup);
        return CupColor(&cup);
    }
    for (i = 0; i < place->divisions; i++) {
        Port_CupSelect_Division(sSelect, sScreen, index, i, &division);
        Port_ModCups_Info(division.cup, &cup);
        one = CupColor(&cup);
        if (one == 0xE03028 || color == 0x808080) {
            color = one;
        }
    }
    return place->screen >= 0 ? 0x3070F0 : color;
}

// Red: a cup to win. Gold: one that is won. Gray: one that cannot be played. Blue: another screen. The cursor is a yellow ring
static void DrawPlaces(void) {
    CupSelectScreen screen;
    CupSelectPlace place;
    s32 i, pass, size;
    const void* marker = Port_CupSelect_Marker(&size);

    Port_CupSelect_Screen(sSelect, sScreen, &screen);
    Begin2D();
    gDPSetRenderMode(D_800D0510++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gDPSetCombineLERP(D_800D0510++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, 0, 0, 0, TEXEL0, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, 0, 0, 0, TEXEL0);
    LoadTexture(marker, size, size);
    for (pass = 0; pass < 2; pass++) { // the one at the cursor over the others
        for (i = 0; i < screen.places; i++) {
            u32 color;
            if ((i == sPlace) != pass) {
                continue;
            }
            Port_CupSelect_Place(sSelect, sScreen, i, &place);
            color = PlaceColor(i, &place);
            if (i == sPlace) {
                const f32 swell = sinf(sTimer * (6.2831853f / PULSE));
                DrawMarker(&place, 31.0f + 3.0f * swell, size, 0x000000, 0x000000);
                DrawMarker(&place, 28.0f + 3.0f * swell, size, 0xFFF040, 0xFFF040);
                DrawMarker(&place, 19.0f, size, color, 0x000000);
            } else {
                DrawMarker(&place, 18.0f, size, color, 0xFFFFFF);
            }
        }
    }
    gSPTexture(D_800D0510++, 0, 0, 0, G_TX_RENDERTILE, G_OFF);
}

// The picture of the place at the cursor
static void DrawBanner(void) {
    CupSelectBanner banner;
    CupSelectPlace middle;
    f32 x, y, w, h;

    if (!Port_CupSelect_Banner(sSelect, sScreen, sPlace, &banner)) {
        return;
    }
    middle.x = banner.x;
    middle.y = banner.y;
    PlaceAt(&middle, &x, &y);
    w = banner.w * PictureWidth();
    h = banner.h * 480.0f * sSize;
    Begin2D();
    gDPSetRenderMode(D_800D0510++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gDPSetCombineLERP(D_800D0510++, 0, 0, 0, TEXEL0, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, TEXEL0, TEXEL0, 0, PRIMITIVE, 0);
    gDPSetPrimColor(D_800D0510++, 0, 0, 0xFF, 0xFF, 0xFF, sTimer < BANNER_FADE ? sTimer * 0xFF / BANNER_FADE : 0xFF);
    LoadTexture(banner.texture, banner.width, banner.height);
    gSPWideTextureRectangle(D_800D0510++, (s32)((x - w / 2) * 4), (s32)((y - h / 2) * 4), (s32)((x + w / 2) * 4), (s32)((y + h / 2) * 4),
                            G_TX_RENDERTILE, 1 << 5, 1 << 5, (s32)((banner.width - 2) * 1024 / w), (s32)((banner.height - 2) * 1024 / h));
    gSPTexture(D_800D0510++, 0, 0, 0, G_TX_RENDERTILE, G_OFF);
}

// Glass behind text. rgba: its color
static void DrawGlass(s32 left, s32 y, s32 right, s32 height, u32 rgba) {
    gDPPipeSync(D_800D0510++);
    gDPSetCycleType(D_800D0510++, G_CYC_1CYCLE);
    gDPSetRenderMode(D_800D0510++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gDPSetCombineMode(D_800D0510++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetPrimColor(D_800D0510++, 0, 0, rgba >> 24, rgba >> 16 & 0xFF, rgba >> 8 & 0xFF, rgba & 0xFF);
    gDPFillWideRectangle(D_800D0510++, left, y, right, y + height);
    gDPPipeSync(D_800D0510++);
}

static void DrawShade(s32 y, s32 height) { // as wide as the picture
    const s32 left = sX < 0.0f ? (s32)sX : 0;
    DrawGlass(left, y, 640 - left, height, 0x080C28B8);
}

// The window of the place's divisions: its glass, then its text
#define WINDOW_LEFT (320 - WINDOW_WIDTH / 2)
#define WINDOW_TOP(rows) (WINDOW_MIDDLE - (rows) * WINDOW_ROW / 2)

static void DrawWindow(s32 rows) {
    const s32 top = WINDOW_TOP(rows);
    DrawGlass(WINDOW_LEFT - 2, top - 12, WINDOW_LEFT + WINDOW_WIDTH + 2, rows * WINDOW_ROW + 24, 0xC0C8E0FF);
    DrawGlass(WINDOW_LEFT, top - 10, WINDOW_LEFT + WINDOW_WIDTH, rows * WINDOW_ROW + 20, 0x101840FF);
    DrawGlass(WINDOW_LEFT, top + sDivision * WINDOW_ROW, WINDOW_LEFT + WINDOW_WIDTH, WINDOW_ROW, 0x304890FF);
}

static void DrawWindowText(s32 rows) {
    CupSelectDivision division;
    ModCupInfo cup;
    s32 i;

    for (i = 0; i < rows; i++) {
        const s32 y = WINDOW_TOP(rows) + i * WINDOW_ROW + 2;
        Port_CupSelect_Division(sSelect, sScreen, sPlace, i, &division);
        Port_ModCups_Info(division.cup, &cup);
        if (cup.problem[0] != '\0') {
            Font_SetEnvColor(0x90, 0x90, 0x90, 0xFF);
        } else {
            Font_SetEnvColor(0xFF, 0xFF, i == sDivision ? 0 : 0xFF, 0xFF);
        }
        Font_DrawAlignedText(WINDOW_LEFT + 16, y, 0, division.name[0] != '\0' ? division.name : cup.name);
        if (cup.cleared) {
            Font_DrawAlignedText(WINDOW_LEFT + WINDOW_WIDTH - 16, y, 2, Port_GameTextString("PORT_CUPS_CLEARED"));
        }
    }
}

void CupSelect_Draw(void) {
    CupSelectScreen screen;
    CupSelectPlace place;
    CupSelectDivision division;
    ModCupInfo cup = { "", "", "", 0, 0, 0, 0 };
    char text[256];
    f32 x, y;
    s32 panel;

    BgStage_DrawFrame();
    Port_CupSelect_Screen(sSelect, sScreen, &screen);
    Port_CupSelect_Place(sSelect, sScreen, sPlace, &place);
    if (sDivision >= 0) { // the panel tells of the division at the cursor
        Port_CupSelect_Division(sSelect, sScreen, sPlace, sDivision, &division);
        place.cup = division.cup;
        place.name = division.name;
        place.description = division.description;
    }
    if (place.cup >= 0) {
        Port_ModCups_Info(place.cup, &cup);
    }
    gDPPortNoCut(D_800D0510++);
    DrawPicture();
    DrawPlaces();
    DrawBanner();
    PlaceAt(&place, &x, &y);
    panel = y > PANEL_LOW - 24 && sDivision < 0 ? PANEL_HIGH : PANEL_LOW;
    DrawShade(0, BAR_HEIGHT);
    DrawShade(panel, PANEL_HEIGHT);
    if (sDivision >= 0) {
        DrawWindow(place.divisions);
    }
    gDPPortAnchorEnd(D_800D0510++);

    Font_ResetDrawState();
    Font_SetActive(16, 0);
    Font_SetPrimColor(0, 0, 0xFF, 0xFF);
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    Font_DrawAlignedText(40, 4, 0, screen.title);
    Font_SetEnvColor(0xC0, 0xC0, 0xC0, 0xFF);
    Font_DrawAlignedText(600, 4, 2, Port_GameTextString("PORT_CUPS_KEYS"));
    Font_SetEnvColor(0xFF, 0xFF, 0, 0xFF);
    Font_DrawAlignedText(40, panel + 8, 0, place.name[0] != '\0' ? place.name : cup.name);
    if (cup.cleared) {
        Font_DrawAlignedText(600, panel + 8, 2, Port_GameTextString("PORT_CUPS_CLEARED"));
    }
    if (cup.problem[0] != '\0') {
        Font_SetEnvColor(0xFF, 0x90, 0x90, 0xFF);
        CupMenu_DrawLines(panel + 36, cup.problem);
    } else {
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
        if (place.cup >= 0) {
            snprintf(text, sizeof text, Port_GameTextString("PORT_CUPS_INFO"), cup.level, cup.trainers, cup.rentals);
            CupMenu_DrawLines(panel + 36, text);
        }
        CupMenu_DrawLines(panel + (place.cup >= 0 ? 62 : 36), place.description[0] != '\0' ? place.description : cup.description);
    }
    if (sDivision >= 0) {
        DrawWindowText(place.divisions);
    }
    Font_EndDraw();
    BgStage_AdvanceFrame();
}
