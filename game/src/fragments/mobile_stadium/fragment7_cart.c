#include "global.h"
#include "fragment7.h"
#include "615D0.h"
#include "585D0.h"
#include "71E10.h"
#include "enhancements/enhancements.h"
#include <stdlib.h>
#include <string.h>

// PORT: the first Mobile Stadium data of a US Crystal cartridge. The Japanese cartridge got its battle data from the
// Mobile Adapter; a US one has none, so when the cart's file (585D0.c: <save>.mobile) does not exist yet it is filled from
// what the cart does have, its own party:
//   Dld team 0 (Battle Data): the party against itself under rule 5 (mode 0x20), both sides built as Fragment7_BuildControllerTeam
//                             builds the controller's team for a Battle Data fight;
//   Ptp profile (Friend's Data): the party in reverse order, the trainer's name and ID.
// Nothing is written to the cart.
extern s32 GbSave_GetTrainerId(s32);
extern s8 *GbSave_GetPlayerName(s32, void *);
extern u8 func_8005D8CC(s32);
extern s32 GbSave_MobileNeedsSeed(s32 port);
extern void func_80051864(void *, void *);
extern s8 *HAL_Strcpy(s8 *, s8 *);

#define MOBILE_TEAM_SIZE 1168
#define MOBILE_TEAM_PART_SIZE 476
#define MOBILE_TEAM_RULE 0x424
#define MOBILE_TEAM_MODE 0x488
#define MOBILE_TEAM_VARIANT 0x48A
#define MOBILE_SEED_RULE 5

// Fragment7_BuildControllerTeam without its label (text 41, which is not loaded while the banks are read): the part is
// named and labelled with the trainer's name.
static void Mobile_BuildPart(Fragment7ExportTeam *part, s32 port, Fragment7DeckEntry *party, s32 count) {
    s8 name[11];
    s32 i;

    part->trainer_id = GbSave_GetTrainerId(port);
    GbSave_GetPlayerName(port, name);
    GbText_EncodeString(part->name, name);
    for (i = 0; i < count; i++) {
        func_80051864((void *)&party[i], (void *)&part->entries[i]);
    }
    for (; i < 6; i++) {
        part->entries[i].species = 0;
        // the nickname of an empty slot is still converted for the team's list view: end it (0x50), as an empty
        // slot of a downloaded team does, or the conversion runs on through the record
        ((u8 *)&part->entries[i])[0x24] = 0x50;
    }
    part->active = 1;
    part->flags = 0x40;
    HAL_Strcpy((s8 *)part->label, name);
}

// up to 6 valid Pokemon of the cart's party (88-byte deck entries, as Fragment7_LoadControllerDeck reads them)
static s32 Mobile_ReadParty(s32 port, Fragment7DeckEntry *out) {
    Fragment7DeckEntry entry;
    u8 *handle;
    s32 count = 0;

    if (func_8005D8CC(port) != 0) {
        return 0;
    }
    handle = Deck_Open(0x20, port, 0, 0);
    if (handle == NULL) {
        return 0;
    }
    while (count < 6 && Deck_ReadEntries((u8 *)&entry, 1, handle) != 0) {
        Pokemon_HealFully((u8 *)&entry);
        if ((entry.flags & 1) == 0 && entry.species > 0 && entry.species < 252) {
            out[count++] = entry;
        }
    }
    Deck_Close(handle);
    return count;
}

void Fragment7_SeedMobileFromCart(s32 port) {
    Fragment7DeckEntry party[6];
    u8 team[MOBILE_TEAM_SIZE];
    Fragment7ProfileRecord profile;
    BattleRules *rule;
    s8 name[11];
    s32 count;
    s32 i;

    if (!Port_Enh_MobileStadiumEnabled() || !GbSave_MobileNeedsSeed(port)) {
        return;
    }
    count = Mobile_ReadParty(port, party);
    if (count == 0) {
        return; // nothing to build from: ask again the next time
    }
    memset(team, 0, sizeof(team));
    Mobile_BuildPart((Fragment7ExportTeam *)team, port, party, count);
    Mobile_BuildPart((Fragment7ExportTeam *)(team + MOBILE_TEAM_PART_SIZE), port, party, count);
    rule = BattleRules_GetPreset(MOBILE_SEED_RULE);
    if (rule != NULL) {
        memcpy(team + MOBILE_TEAM_RULE, rule, sizeof(*rule));
    }
    *(u16 *)(team + MOBILE_TEAM_MODE) = 0x20; // Fragment7's rule code for rule 5 (BattleSetup_GetRulesForRoom)
    *(u16 *)(team + MOBILE_TEAM_VARIANT) = 0;
    GbSave_WriteRecord(39, port, 0, 0, team);

    memset(&profile, 0, sizeof(profile));
    GbSave_GetPlayerName(port, name);
    // a profile's name is the text itself, as func_83008290 writes the controller's
    HAL_Strcpy((s8 *)profile.name, name);
    profile.trainer_id = (u16)GbSave_GetTrainerId(port);
    for (i = 0; i < count; i++) {
        memcpy(&profile.pokemon[i], &party[count - 1 - i], sizeof(profile.pokemon[i]));
    }
    GbSave_WriteRecord(40, port, 0, 0, (u8 *)&profile);
}
