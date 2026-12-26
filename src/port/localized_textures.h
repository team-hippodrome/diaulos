// Pictures with words on them drawn per language in place of the ROM's: the Mobile Stadium banners, whose katakana
// every release of the game kept (assets/textures/mobile_stadium, drawn by tools/mobile_banners/make_mobile_banners.py).
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// After the game has loaded texture archive file `file` (4CC20.c ResourceManager_LoadTextureFile, every call: the file may already have
// been loaded, and the language may have changed since): its pictures that have a translation get the one for the
// current text language (Port_TextLanguageCode); Japanese gets the ROM's own back. `data` is the file as the game
// keeps it: a big-endian count and offsets, each picture's 8-byte header (host-order width and height, format, size)
// and its N64 texels.
void Port_LocalizedTextures_Apply(int file, uint8_t* data);
// Texture `entry` of texture archive file `file`, about to be handed to the game (4CC20.c ResourceManager_GetTexture): the chrome
// battle titles (VIOLET GYM BATTLE, POKé CUP...) of the port's Portuguese, Korean and (where they have kanji) Japanese
// translations in place of `texture`, else `texture` itself. The picture may be wider or narrower than the ROM's.
void* Port_LocalizedTextures_Title(int file, int entry, void* texture);
// A JPEG picture (ROM table entry 13) the game decoded into 16x16 RGBA16 tiles: How to play's blank photos get a note
// saying a Japanese ROM has them
void Port_LocalizedTextures_ApplyPhoto(int file, uint8_t* tiles);
// The name of the Gym Leader Castle's cup 0-4 in the current text language, as a picture like the ROM's gym names (its
// 8-byte header, then its texels; NULL if the file is missing). It stays valid for good.
void* Port_LocalizedTextures_CastleCupTitle(int cup);

#ifdef __cplusplus
}
#endif
