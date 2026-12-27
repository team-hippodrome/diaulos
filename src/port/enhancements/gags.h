// The gags (hippodrome-utils docs/specs/GAGS.md): joke "enhancements", on the launcher's own Gags page and all off by
// default. gags.c has the game side. The settings are in enhancements.cpp, each with a PORT_... override for tests.
#ifndef DIAULOS_GAGS_H
#define DIAULOS_GAGS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ---- Baldtres (gEnhancements.Baldtres, PORT_BALDTRES): Moltres without the flame on its head ----
int Port_Enh_BaldtresEnabled(void);
void Port_Enh_SetBaldtresEnabled(int on);
// 1: leave out the animated flames of model `model_id`, which model_callback_library draws (func_81005AC0, through
// ModelRenderer_Draw in 6E850.c). Moltres has three, all on its head; its wings and tail are ordinary textures.
int32_t Port_Gags_HidesFlame(int32_t model_id);

// ---- Metronome Mode (gEnhancements.MetronomeMode, PORT_METRONOME_MODE): every move is Metronome, no PP is spent ----
int Port_Enh_MetronomeModeEnabled(void);
void Port_Enh_SetMetronomeModeEnabled(int on);
// 1 in a battle it applies to: not a replay, the title's demo battle or Move Debug, which play fixed moves,
// nor a battle Showdown's simulator decides (showdown_battle.cpp)
int32_t Port_Gags_MetronomeMode(void);

// ---- Missingno Rental (gEnhancements.MissingnoRental, PORT_MISSINGNO_RENTAL) ----
// Species 252 is the game's own number for a Pokémon it does not know, and its model 252 is the Substitute doll. With
// the option on, 252 is Missingno.: the functions of 641E0.c give its stats and types, and the rental list has it.
#define MISSINGNO_SPECIES 252
int Port_Enh_MissingnoRentalEnabled(void);
void Port_Enh_SetMissingnoRentalEnabled(int on);
int32_t Port_Gags_IsMissingno(int32_t species);
uint8_t Port_Gags_MissingnoBaseStat(int32_t stat); // as Pokemon_GetBaseStat
uint8_t Port_Gags_MissingnoType(int32_t slot);     // 0, 1
int32_t Port_Gags_MissingnoKnows(int32_t move);
extern const char Port_Gags_MissingnoName[];
// The rental table (func_80071B20) with Missingno. as one more row at the end; `table` itself when the option is off.
uint8_t* Port_Gags_RentalTable(uint8_t* table);
// Species_GetNameRank (a species' place in the A to Z order) for the rental list. The game's table has 252 last, where its own
// name "?????" goes; Missingno. shares the place of the name before its own, and the list's sort keeps it after that one.
uint8_t Port_Gags_NameRank(uint8_t species);

// The glitched textures. Missingno.'s colour adjustment (Model_ComputeNicknameColorVariant) is a value the game never makes, so every path
// that recolours a model or an icon takes it without further hooks (as gsc_shiny.cpp does). The Substitute move's doll
// loads without an adjustment and stays clean.
uint32_t Port_Gags_GlitchAdjustment(void);
int32_t Port_Gags_IsGlitch(uint32_t adjustment);
// Glitches a big-endian texture in place: `width` x `height` texels of `bytes` (2: RGBA5551, 4: RGBA8888)
void Port_Gags_GlitchTexture(uint8_t* texels, int32_t width, int32_t height, int32_t bytes);

#ifdef __cplusplus
}
#endif

#endif // DIAULOS_GAGS_H
