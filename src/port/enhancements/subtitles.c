// Announcer subtitles (hippodrome-utils docs/specs/SUBTITLES.md): while the announcer speaks a line, its text is drawn
// in the player's language in a translucent box above the battle message box.
//
// - Line start and identity: every announcer line the game plays goes through Audio_QueueDeferredSound (28D40.c) on
//   channel 1 of sequence player 4, as the sound id the game queued: 0x3xxx line xxx of sound font 5, 0x2xxx line xxx
//   of font 6. Port_Subtitles_OnLine records it there (the game thread).
// - Still playing: AudioThread_GetSamplePosUntilEnd(4, 1, 0), what Audio_UpdateCommandQueue (290C0.c) waits on before the next line.
// - Text: the rows SUBTITLE_ANNOUNCER_<id> of translation/port.csv (language_rom.cpp Port_SubtitleText, which also
//   applies the Options' Subtitles row, ON or OFF).
// - Drawn at the end of the frame's display list (8470.c StageLoader_SetupFrame, after the game's queued text) in the
//   Unicode glyphs (text_glyphs.h: Unifont, or Pop with the Text font setting), so every language can be shown.
//
// Timing and wrapping are hippodrome-utils' (hippodrome/subtitles.h, shared with Stadion and Plethron): a line stays up
// while it plays and HU_SUBTITLE_HOLD_FRAMES after; a new line replaces it. The box is this port's. PORT_SUBTITLE_TEST=<hex id> pins that line's subtitle on screen (checks without sound).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "global.h"
#include "DiaulosPort.h"
#include "text_glyphs.h"
#include "hippodrome/subtitles.h"
#include "hippodrome/text_font.h"

const char* Port_SubtitleText(u32 id); // language_rom.cpp
s32 Port_JapaneseKana(void);           // language_rom.cpp
s32 AudioThread_GetSamplePosUntilEnd(s32 seqPlayerIndex, s32 channelIndex, s32 layerIndex); // libaudio/thread.c: samples left of the layer's note

// 320x240 coordinates, doubled on the 640x480 screens. Stadium 2's battle message box spans x 32-288 from y 173
// (measured on Battle Now!'s "It's not very effective" box): the subtitle box sits above it, from its left edge, and
// ends at x 224, clear of 2P's card (x 230 up, from y 162) while the command menu is up.
#define SUBTITLE_BOX_X 32
#define SUBTITLE_BOX_W 192
#define SUBTITLE_BOX_BOTTOM 168
#define SUBTITLE_PAD 6
#define SUBTITLE_GLYPH_HEIGHT 12
#define SUBTITLE_MAX_LINES 6
// Kana is longer than the same line with kanji: one past the six lines takes the font's next size down, and up to nine
#define SUBTITLE_SMALL_GLYPH_HEIGHT 10
#define SUBTITLE_KANA_MAX_LINES 9

static volatile u32 sPublishedId;
static volatile u32 sPublishedSerial;
static hu_subtitle_timer sTimer; // (all zero = hu_subtitle_timer_init(&sTimer, 0): the serial starts at 0)

void Port_Subtitles_OnLine(s32 sound) {
    const u32 kind = (u32)sound & 0xF000;
    if (kind != 0x2000 && kind != 0x3000) {
        return;
    }
    sPublishedId = (u32)sound & 0xFFFF;
    sPublishedSerial = sPublishedSerial + 1;
    if (getenv("PORT_TRACE_SUBTITLES") != NULL) {
        fprintf(stderr, "[subtitles] line %04X: %s\n", (unsigned)sPublishedId,
                Port_SubtitleText(sPublishedId) != NULL ? Port_SubtitleText(sPublishedId) : "(none)");
    }
}

// The pen advance of a character (hu_subtitle_wrap_utf8's callback; `user` is the glyph height)
static int Subtitles_Advance(int index, uint32_t cp, void* user) {
    const s32 height = *(const s32*)user;
    int texWidth, drawWidth, advance;

    (void)index;
    if (Port_Font_Glyph(cp, height, &texWidth, &drawWidth, &advance) == NULL &&
        Port_Font_Glyph('?', height, &texWidth, &drawWidth, &advance) == NULL) {
        return height / 2;
    }
    return advance;
}

typedef struct KanaWrap {
    s32 height;
    u32 cps[HU_SUBTITLE_MAX_CHARS];
    s32 offsets[HU_SUBTITLE_MAX_CHARS + 1];
} KanaWrap;

static int Subtitles_KanaAdvance(int index, uint32_t cp, void* user) {
    KanaWrap* wrap = user;
    (void)cp;
    return Subtitles_Advance(index, wrap->cps[index], &wrap->height);
}

// hu_subtitle_wrap_utf8 for kana with spaces between its phrases (translation/port_kana.csv): it breaks Japanese
// between any two characters, which splits words nobody can tell apart without kanji. Here only a space or the
// punctuation ends a line.
static s32 Subtitles_WrapKana(const char* text, s32 maxWidth, s32 height, hu_subtitle_line* lines, s32 maxLines) {
    static KanaWrap wrap;
    u32 letters[HU_SUBTITLE_MAX_CHARS];
    const char* p = text;
    s32 count = 0, n, i;

    wrap.height = height;
    while (*p != '\0' && count < HU_SUBTITLE_MAX_CHARS) {
        wrap.offsets[count] = (s32)(p - text);
        wrap.cps[count] = hu_utf8_next(&p);
        // the wrapping takes a Latin letter as part of a word
        letters[count] = (wrap.cps[count] >= 0x3041 && wrap.cps[count] <= 0x30FF) ? 'a' : wrap.cps[count];
        count++;
    }
    wrap.offsets[count] = (s32)(p - text);
    n = hu_subtitle_wrap(letters, count, maxWidth, Subtitles_KanaAdvance, &wrap, lines, maxLines);
    for (i = 0; i < n; i++) {
        lines[i].start = wrap.offsets[lines[i].start];
        lines[i].end = wrap.offsets[lines[i].end];
    }
    return n;
}

// x, y in 640x480 units; `shift` turns them into texture-rectangle coordinates (2 on the 640x480 screens, 1 on the
// 320x240 ones, where a 640 unit is half a pixel) and `step` is the texture step per screen pixel to match (1.0, 2.0)
static void Subtitles_DrawLine(Gfx** gfx, const char* text, const hu_subtitle_line* line, s32 x, s32 y, s32 height,
                               s32 shift, s32 step) {
    const char* p = text + line->start;
    const char* end = text + line->end;

    while (p < end) {
        int texWidth, drawWidth, advance;
        u32 cp = hu_utf8_next(&p);
        const unsigned char* tex = Port_Font_Glyph(cp, height, &texWidth, &drawWidth, &advance);

        if (tex == NULL) {
            tex = Port_Font_Glyph('?', height, &texWidth, &drawWidth, &advance);
            if (tex == NULL) {
                x += height / 2;
                continue;
            }
        }
        if (cp != ' ' && drawWidth > 0) {
            gDPLoadTextureBlock((*gfx)++, tex, G_IM_FMT_IA, G_IM_SIZ_8b, texWidth, height, 0,
                                G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                G_TX_NOLOD, G_TX_NOLOD);
            gSPTextureRectangle((*gfx)++, x << shift, y << shift, (x + drawWidth) << shift, (y + height) << shift,
                                G_TX_RENDERTILE, 0, 0, step, step);
        }
        x += advance;
    }
}

// Once per drawn frame, at the end of the frame's display list (8470.c): the timing, then the box
void Port_Subtitles_Draw(Gfx** gfx, s32 highResolution) {
    static s32 sTestRead = FALSE;
    static s32 sTestId = -1;
    hu_subtitle_line lines[SUBTITLE_KANA_MAX_LINES];
    const char* text;
    // laid out in 640x480 units on every screen: the battle screens are 320x240 (the game's own text is drawn at that
    // size there), but the port's picture has the window's resolution, so the glyphs are drawn at the 640 size and
    // half-pixel steps there too, as sharp as on the 640x480 menus, instead of 12-pixel glyphs scaled up
    const s32 scale = 2;
    const s32 shift = highResolution ? 2 : 1;
    const s32 step = highResolution ? 0x400 : 0x800;
    const s32 div = highResolution ? 1 : 2;
    s32 height = SUBTITLE_GLYPH_HEIGHT * scale;
    s32 lineHeight = height + scale;
    s32 count, boxTop, boxBottom, i;
    u32 serial = sPublishedSerial;

    if (!sTestRead) {
        const char* test = getenv("PORT_SUBTITLE_TEST");
        sTestRead = TRUE;
        if (test != NULL && test[0] != '\0') sTestId = (s32)strtol(test, NULL, 16);
    }
    // the timing runs whatever the setting, so turning subtitles off mid-line does not desync it
    hu_subtitle_timer_tick(&sTimer, serial, sPublishedId, AudioThread_GetSamplePosUntilEnd(4, 1, 0) != 0);
    if (sTestId >= 0) {
        hu_subtitle_timer_pin(&sTimer, (u32)sTestId);
    }
    if (!sTimer.active) return;
    text = Port_SubtitleText(sTimer.id);
    if (text == NULL || text[0] == '\0') return;

    if (Port_JapaneseKana()) {
        count = Subtitles_WrapKana(text, (SUBTITLE_BOX_W - 2 * SUBTITLE_PAD) * scale, height, lines,
                                   SUBTITLE_KANA_MAX_LINES);
        if (count > SUBTITLE_MAX_LINES) {
            height = SUBTITLE_SMALL_GLYPH_HEIGHT * scale;
            lineHeight = height + scale;
            count = Subtitles_WrapKana(text, (SUBTITLE_BOX_W - 2 * SUBTITLE_PAD) * scale, height, lines,
                                       SUBTITLE_KANA_MAX_LINES);
        }
    } else {
        count = hu_subtitle_wrap_utf8(text, (SUBTITLE_BOX_W - 2 * SUBTITLE_PAD) * scale, Subtitles_Advance, &height,
                                      lines, SUBTITLE_MAX_LINES);
    }
    if (count == 0) return;
    boxBottom = SUBTITLE_BOX_BOTTOM * scale;
    boxTop = boxBottom - (count * lineHeight + (SUBTITLE_PAD + 2) * scale);

    gDPPipeSync((*gfx)++);
    gDPSetCycleType((*gfx)++, G_CYC_1CYCLE);
    gDPSetTexturePersp((*gfx)++, G_TP_NONE);
    gDPSetTextureLUT((*gfx)++, G_TT_NONE);
    gDPSetTextureFilter((*gfx)++, G_TF_POINT);
    gDPSetRenderMode((*gfx)++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gDPSetCombineMode((*gfx)++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetPrimColor((*gfx)++, 0, 0, 0, 0, 0, 0xA0);
    gDPFillRectangle((*gfx)++, SUBTITLE_BOX_X * scale / div, boxTop / div, (SUBTITLE_BOX_X + SUBTITLE_BOX_W) * scale / div,
                     boxBottom / div);
    gDPPipeSync((*gfx)++);
    gDPSetCombineMode((*gfx)++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
    gDPSetPrimColor((*gfx)++, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF);
    gSPTexture((*gfx)++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
    for (i = 0; i < count; i++) {
        Subtitles_DrawLine(gfx, text, &lines[i], (SUBTITLE_BOX_X + SUBTITLE_PAD) * scale,
                           boxTop + (SUBTITLE_PAD / 2) * scale + i * lineHeight, height, shift, step);
    }
    gDPPipeSync((*gfx)++);
}
