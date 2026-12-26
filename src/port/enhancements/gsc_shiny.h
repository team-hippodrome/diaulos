// GSC shiny colours (gsc_shiny.cpp): shiny Pokémon recoloured from the Gold/Silver/Crystal shiny palettes (read from
// a Game Boy ROM the player gives) instead of Stadium 2's whole-model hue turn. Setting gEnhancements.GscShinyColors
// (off by default), PORT_GSC_SHINY=0/1 overrides it; PORT_GSC_SHINY_ROM names a ROM besides the Transfer Pak carts.
#ifndef DIAULOS_GSC_SHINY_H
#define DIAULOS_GSC_SHINY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int Port_Enh_GscShinyEnabled(void);
void Port_Enh_SetGscShinyEnabled(int on);
// The colour adjustment word for a shiny of this species (SpeciesTable_GetShinyColorAdjustment's), or `original` when off / no palettes.
uint32_t Port_GscShinyAdjustment(int species, uint32_t original);
// The species an adjustment word marks for the GSC recolour, else 0.
int Port_GscShinySpecies(uint32_t adjustment);
uint16_t Port_GscShinyRGB5551(uint16_t color, int species);
uint32_t Port_GscShinyRGBA8(uint32_t rgba, int species); // 0xRRGGBBAA

#ifdef __cplusplus
}
#endif

#endif
