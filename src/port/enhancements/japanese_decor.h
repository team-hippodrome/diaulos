// The Japanese My Room decorations: the PIPPI and PURIN posters, the Famicom and the Super Famicom, whose models are only
// in the Japanese Stadium 2 ROM (language_rom.h LoadJapaneseDecorations).
// In every Gold, Silver and Crystal they are the same decorations as the Clefairy and Jigglypuff posters, the NES and the
// Super NES: a Game Boy save cannot tell them apart.
// - The posters are rare Mystery Gifts. The save gets the ordinary poster, and <flash save>.jpdecor keeps, for each Game
//   Boy save, which ones the Mystery Gift girl gave as the Japanese version and which are in the room.
// - The consoles are a setting (Port_Enh_MyRoomConsoleJapanese): My Room draws every NES as a Famicom and every Super NES
//   as a Super Famicom. Nothing is kept for them.
#ifndef PORT_JAPANESE_DECOR_H
#define PORT_JAPANESE_DECOR_H

#ifdef __cplusplus
extern "C" {
#endif

#define JP_DECOR_COUNT 2 // the posters: PIPPI, PURIN
#define JP_DECOR_REWARD(which) (0x125 + (which)) // Mystery Gift rewards (0x100-0x123 the game's, 0x124 the Unown Doll)
#define JP_DECOR_ITEM 0x100                      // labelIndex of their My Room items: JP_DECOR_ITEM + which (2 and 3: the consoles)

typedef struct JpDecor {
    unsigned char decoFlag; // Gold/Silver/Crystal DECOFLAG_*
    unsigned char value;    // DECO_* (the byte in the room's save data)
    const char* name;       // translation/port.csv
} JpDecor;

const JpDecor* Port_JpDecor_Get(int which);
const char* Port_JpDecor_Name(int which); // in the game's text language

// Whether the Mystery Gift girl can give them: the roll fix is on and a Japanese ROM is there
int Port_JpDecor_CanDrop(void);

// Whether the Game Boy save in port `slot` has the Japanese version
int Port_JpDecor_Owned(int slot, int which);
void Port_JpDecor_SetOwned(int slot, int which);

// Whether the decoration `value` in the room is the Japanese version
int Port_JpDecor_Placed(int slot, int value);
void Port_JpDecor_SetPlaced(int slot, int value, int japanese);

// My Room opens for the save in `slot`: puts the Japanese posters it has in the furniture table (each after its western
// one) and the Japanese consoles in place of the western ones, and loads their models into the room's model table
void Port_JpDecor_EnterRoom(int slot, void* models);

// 4CC20.c
void* Port_JapaneseDecor_Picture(int set, int index);

#ifdef __cplusplus
}
#endif

#endif
