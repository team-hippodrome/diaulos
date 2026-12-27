// The summary cards' 3D models (card_models.c, compiled with the game code; called from battle_cards.c).
#ifndef DIAULOS_CARD_MODELS_H
#define DIAULOS_CARD_MODELS_H

#include "enhancements/enhancements.h"

// Loads (asynchronously, through the scene worker) the model of `record`, a party row, into the card's own copy.
// Nothing happens if the card already shows that record.
void PortEnh_CardModelsLoad(s32 side, s32 card, const u8 *record);
// What the battle model of a side's Pokémon in battle shows, from its species' battle cues (the actor's cue rows,
// 0x14 bytes each: [0] animation, [1] event track (the eyes' texture changes), -1 none), so the cards show the same:
// fainting (row 253: the animation, then the eyes at frame [0xA], BattleAnim_ClampFaintFinalFrame), frozen (row 254, held on frame 6,
// BattleAnim_ApplyFreezePose) and asleep (row 261: its own sleeping animation or the idle, with the closed eyes, BattleAnim_ApplySleepPose).
typedef struct PortEnhCardCues {
    s16 card;          // the card of the Pokémon in battle, -1 none
    s16 species;       // its battle model's species
    s16 battleAnim;    // the battle model's current animation
    s16 faintAnim, faintEvents, faintEyesFrame;
    s16 freezeAnim, freezeEvents, freezeFrame;
    s16 sleepAnim; // its own sleeping animation, -1: it sleeps in its idle
    s16 sleepEvents;
    u8 noEyeTrack; // one of the BattleAnim_UsesFullSleepAnim species: its animations move the eyes, and the sleeping one is restarted
} PortEnhCardCues;

// Draws the loaded models into their sides' pictures (each frame, into the frame's display list).
void PortEnh_CardModelsDraw(const hu_side sides[2], const PortEnhCardCues cues[2]);
s32 PortEnh_CardModelReady(s32 side, s32 card);
void PortEnh_CardModelsFree(void);

#endif
