// Pokémon Gold / Silver / Crystal saves (western, 32 KiB) for the launcher's Game Boy save editor (save_editor_ui.cpp).
//
// The same model as stadium_save.h's Gen 1 GBSave: a save decodes to a JSON document, the editor changes the
// document, and Apply writes back only what changed (every byte no field covers stays as it was). The layout comes
// from the pret/pokegold and pret/pokecrystal disassemblies (their SRAM and WRAM labels, as
// tools/gb_layout/rgbds_layout.py reads them); the tables in gen2data.h are generated from pret/pokecrystal.
//
// A Pokémon is a JSON object: species (name), egg, item, level, moves [{move, pp, pp_up} | null] x4, ot_id, exp,
// stat_exp {hp, atk, def, spd, spc}, dvs {atk, def, spd, spc}, happiness, pokerus, caught, nickname, ot_name; in the
// party also hp and status. "_raw" (hex of the structure and both names) keeps a Pokémon nobody edited byte for
// byte, also when it moves to another box.
#pragma once

#include "stadium_save.h"

namespace stadium_save::gen2 {

extern const char* const BADGE_NAMES[16]; // Johto 0-7, Kanto 8-15

int SpeciesCount();                         // 251
const char* SpeciesName(int dex);           // "" outside 1..251
int SpeciesLookup(const json& v);           // a name or a number; 0 when unknown
const char* MoveName(int id);               // "" outside 1..251
int MoveLookup(const json& v);              // 0 when unknown / none
const char* MoveType(int id);
int MovePower(int id);
int MaxPp(int move, int ppUp = 0);
const char* TypeName(int type);             // nullptr for none
void Types(int dex, const char** t1, const char** t2);
const char* ItemName(int id);               // "" for no item / unused ids
bool IsTmHm(int item);
int ItemPocket(int item);                   // 0 items, 1 balls, 2 key items, 3 TM/HM, -1 none
const char* TmHmLabel(int slot);            // "TM01 DYNAMICPUNCH" ... "HM07 WATERFALL"
void StartingMoves(int dex, int level, int out[4]); // the last four moves learned by that level

// the editor's Pokémon dialog: {"mon": the new Pokémon, "warnings": [...]}; request like gen 1's MakeMonRequest,
// plus item, happiness, pokerus, caught and egg (kept from the Pokémon being edited)
json MakeMonRequest(const json& request);

class Save {
  public:
    Bytes data;
    bool crystal;
    Save(Bytes bytes, bool isCrystal); // throws Error unless 32 KiB
    bool MainValid() const;
    json ToDict() const;
    Save& Apply(const json& base, const json& edited);
    void FixChecksums();               // main checksum, and the backup copy when the cartridge keeps one
};

// "gold", "silver" or "crystal" from the ROM header ("" when none of them)
std::string CartKind(const std::string& romPath);

} // namespace stadium_save::gen2
