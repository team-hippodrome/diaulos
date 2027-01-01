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
#define FADE 5
#define PULSE 40          // updates from one swell of the cursor to the next

extern void BgStage_AdvanceFrame(void);
extern void BgStage_DrawFrame(void);
extern u8 StageContext_GetFadeMode(void);
extern void StageFade_StartFromOpaque(s32);
extern void StageFade_StartFromTransparent(s32);
extern void Audio_PlayCue(u32 sound);
extern void Font_DrawAlignedText(s32 x, s32 y, s32 mode, const char* text);
extern void Font_SetActive(s32 a0, s32 a1);
extern void Font_SetEnvColor(s32 r, s32 g, s32 b, s32 a);
extern void Font_SetPrimColor(s32 r, s32 g, s32 b, s32 a);
extern void Font_ResetDrawState(void);
extern void Font_EndDraw(void);

enum { HERE, LEAVING, ENTERING };

static s32 sSelect = -1, sScreen, sPlace;
static s32 sNextScreen, sNextPlace, sState; // another screen comes in from black
static s32 sTimer;

// Where the picture is on the 640 x 480 of the menu, and how large its pixels are there
static f32 sX, sY, sSize;

void CupSelect_Open(int select) {
    if (select != sSelect) {
        sScreen = sPlace = 0;
    }
    sSelect = select;
    sState = HERE;
}

static void GoTo(s32 screen, s32 place) {
    if (screen == sScreen) {
        sPlace = place;
        return;
    }
    sNextScreen = screen;
    sNextPlace = place;
    sState = LEAVING;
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

int CupSelect_Update(int* cup) {
    static const u16 kPads[4] = { U_JPAD, D_JPAD, L_JPAD, R_JPAD };
    CupSelectPlace place;
    s32 i;

    sTimer++;
    if (sState != HERE) {
        if (sState == LEAVING && StageContext_GetFadeMode() == 1) {
            sScreen = sNextScreen;
            sPlace = sNextPlace;
            sState = ENTERING;
            StageFade_StartFromOpaque(FADE);
        } else if (sState == ENTERING && StageContext_GetFadeMode() == 0) {
            sState = HERE;
        }
        return CUP_SELECT_STAYS;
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

// A place's middle on the menu's 640 x 480
static void PlaceAt(const CupSelectPlace* place, f32* x, f32* y) {
    const f32 width = sX < 0.0f || sSize < 1.0f ? 854.0f : 640.0f;
    *x = sX + place->x * width * sSize;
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

// Red: a cup to win. Gold: one that is won. Gray: one that cannot be played. Blue: another screen. The cursor is a yellow ring
static void DrawPlaces(void) {
    CupSelectScreen screen;
    CupSelectPlace place;
    ModCupInfo cup;
    s32 i, pass, size;
    const void* marker = Port_CupSelect_Marker(&size);

    Port_CupSelect_Screen(sSelect, sScreen, &screen);
    Begin2D();
    gDPSetRenderMode(D_800D0510++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gDPSetCombineLERP(D_800D0510++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, 0, 0, 0, TEXEL0, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, 0, 0, 0, TEXEL0);
    LoadTexture(marker, size, size);
    for (pass = 0; pass < 2; pass++) { // the one at the cursor over the others
        for (i = 0; i < screen.places; i++) {
            u32 color = 0x3070F0;
            if ((i == sPlace) != pass) {
                continue;
            }
            Port_CupSelect_Place(sSelect, sScreen, i, &place);
            if (place.cup >= 0) {
                Port_ModCups_Info(place.cup, &cup);
                color = cup.problem[0] != '\0' ? 0x808080 : cup.cleared ? 0xF0B820 : 0xE03028;
            }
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

// Dark glass behind text
static void DrawShade(s32 y, s32 height) {
    const s32 left = sX < 0.0f ? (s32)sX : 0; // as wide as the picture
    gDPPipeSync(D_800D0510++);
    gDPSetCycleType(D_800D0510++, G_CYC_1CYCLE);
    gDPSetRenderMode(D_800D0510++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gDPSetCombineMode(D_800D0510++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetPrimColor(D_800D0510++, 0, 0, 8, 12, 40, 0xB8);
    gDPFillWideRectangle(D_800D0510++, left, y, 640 - left, y + height);
    gDPPipeSync(D_800D0510++);
}

void CupSelect_Draw(void) {
    CupSelectScreen screen;
    CupSelectPlace place;
    ModCupInfo cup = { "", "", "", 0, 0, 0, 0 };
    char text[256];
    f32 x, y;
    s32 panel;

    BgStage_DrawFrame();
    Port_CupSelect_Screen(sSelect, sScreen, &screen);
    Port_CupSelect_Place(sSelect, sScreen, sPlace, &place);
    if (place.cup >= 0) {
        Port_ModCups_Info(place.cup, &cup);
    }
    gDPPortNoCut(D_800D0510++);
    DrawPicture();
    DrawPlaces();
    PlaceAt(&place, &x, &y);
    panel = y > PANEL_LOW - 24 ? PANEL_HIGH : PANEL_LOW;
    DrawShade(0, BAR_HEIGHT);
    DrawShade(panel, PANEL_HEIGHT);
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
        CupMenu_DrawLines(panel + (place.cup >= 0 ? 62 : 36), place.text[0] != '\0' ? place.text : cup.description);
    }
    Font_EndDraw();
    BgStage_AdvanceFrame();
}
