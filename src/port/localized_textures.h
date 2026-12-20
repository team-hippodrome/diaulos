// Pictures with words on them drawn per language in place of the ROM's: the Mobile Stadium banners, whose katakana
// every release of the game kept (assets/textures/mobile_stadium, drawn by tools/mobile_banners/make_mobile_banners.py).
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// After the game has loaded texture archive file `file` (4CC20.c func_8004C8C0, every call: the file may already have
// been loaded, and the language may have changed since): its pictures that have a translation get the one for the
// current text language (Port_TextLanguageCode); Japanese gets the ROM's own back. `data` is the file as the game
// keeps it: a big-endian count and offsets, each picture's 8-byte header (host-order width and height, format, size)
// and its N64 texels.
void Port_LocalizedTextures_Apply(int file, uint8_t* data);

#ifdef __cplusplus
}
#endif
