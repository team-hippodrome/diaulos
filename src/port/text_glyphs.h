// Unicode glyphs for translated text (src/port/text_glyphs.cpp): GNU Unifont or Plethron Pop, drawn in the game
// font's style by hippodrome-utils' text_font.h. The game's text code (47580.c) draws the Portuguese, Japanese and
// Korean AI translations with them (language_rom.h Port_TextGlyphsActive).
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// The IA8 texture of `cp` for text `height` pixels tall, or NULL when neither font has a glyph for it.
// *tex_width is the texture's row length (a multiple of 8), *draw_width the texels to draw and *advance the pen step.
// The texture stays valid for the rest of the run.
const unsigned char* Port_Font_Glyph(uint32_t cp, int height, int* tex_width, int* draw_width, int* advance);

#ifdef __cplusplus
}
#endif
