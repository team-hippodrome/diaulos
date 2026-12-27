// The new Pokémon of the custom cups on the game's rental screens (mod_rentals.h): what of it reads the game's structs.
#include <string.h>

#include "global.h"
#include "main_pool.h"
#include "6AA80.h"

#include "DiaulosPort.h"
#include "enhancements/enhancements.h"
#include "mod_cups.h"
#include "mod_rentals.h"

#define TRAINER_TABLES 0xB // the archive of the rental and trainer tables (func_82600020, fragment20)
#define TRAINER_ROW 0x98
#define TRAINER_MONS 8
#define RENTAL_ROW 0x18
#define FREE_BATTLE 0x200

extern s32 BattleSetup_IsRound2(void);
extern s32 RomTable_GetArchiveAddress(s32 archive);

static void UseRow(ModRentalsUse* use, const u8* row) {
    s32 i;
    use->species[row[1]] = 1;
    for (i = 0; i < 4; i++) {
        use->moves[row[4 + i]] = 1;
    }
}

// The teams of the mode's trainers
static void UseTrainers(ModRentalsUse* use) {
    const s32 file = BattleSetup_GetTrainerSetForRoom(D_8009DF70->unk_00, D_8009DF70->unk_02, BattleSetup_IsRound2());
    void* archive;
    u8* table;
    s32 i, m;

    if (file < 0) {
        return;
    }
    main_pool_push_state(0x4D52454E); // 'MREN'
    archive = BinArchive_Open((void*)(uintptr_t)(u32)RomTable_GetArchiveAddress(TRAINER_TABLES), 0, 1, 0);
    table = archive != NULL ? Port_BattleDebug_LoadTable(archive, file) : NULL;
    if (table != NULL) {
        Port_Enh_HarderRivalPatchTable(table, D_8009DF70->unk_00, BattleSetup_IsRound2());
        Port_GlcExtra_TestPatchTable(table, file);
        for (i = 0; i < table[0]; i++) {
            const u8* row = table + 4 + i * TRAINER_ROW;
            for (m = 0; m < row[4] && m < 6; m++) {
                UseRow(use, row + TRAINER_MONS + m * RENTAL_ROW);
            }
        }
    }
    main_pool_pop_state(0x4D52454E);
}

uint8_t* Port_ModRentals_Table(uint8_t* own, void* record) {
    unk_D_8009DF70_24* setup = record;
    const s32 mode = Port_Enh_ModRentalsMode();
    s32 slot, i;

    if (Port_ModCup_Active()) {
        return own;
    }
    if (own != NULL && D_8009DF70 != NULL && !Port_BattleDebug_Active() &&
        (mode == MOD_RENTALS_ALL || (mode == MOD_RENTALS_FREE_BATTLE && (setup->unk_950 & 0xFF00) == FREE_BATTLE))) {
        own = Port_ModRentals_Open(own, (u8*)setup->unk_000, 4 * 6, sizeof(setup->unk_000[0][0]));
    } else {
        Port_ModRentals_End();
    }
    if (Port_ModRentals_Count() == 0) { // (the option was turned off: a team with one of them is gone)
        for (slot = 0; slot < 4; slot++) {
            for (i = 0; i < 6; i++) {
                const u8* mon = (const u8*)&setup->unk_000[slot][i];
                if (mon[0] != 0 && (mon[0x1E] & MOD_RENTAL_FLAG)) {
                    memset(setup->unk_000[slot], 0, sizeof(setup->unk_000[slot]));
                    break;
                }
            }
        }
    }
    return own;
}

void Port_ModRentals_Leave(void* record) {
    unk_D_8009DF70_24* setup = record;
    ModRentalsUse trainers = { 0 };
    if (Port_ModRentals_Count() == 0 || D_8009DF70 == NULL) {
        return;
    }
    UseTrainers(&trainers);
    Port_ModRentals_Close((u8*)setup->unk_000, 4 * 6, sizeof(setup->unk_000[0][0]), &trainers);
}

int Port_ModRentals_OnTeam(void) {
    s32 i;
    if (D_8009DF70 == NULL || D_8009DF70->unk_24 == NULL) {
        return 0;
    }
    for (i = 0; i < 6; i++) {
        if (Port_ModRentals_Is(*(const u8*)&D_8009DF70->unk_24->unk_000[0][i])) {
            return 1;
        }
    }
    return 0;
}
