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
#define TEAM_RECORD 0x180 // a registered team: its six Pokémon are from 0x10, 0x3C bytes each (func_8160A438, fragment11)
#define FREE_BATTLE 0x200

extern s32 func_8006A388(void);
extern s32 func_800356CC(s32 archive);
extern s32 func_80055A74(s32 box);
extern s32 func_80055A9C(void* record, s32 team);
extern s32 Deck_FindFirstFreeTeamSlot(void);
extern void func_80051830(void* mon, void* packed);

static void UseRow(ModRentalsUse* use, const u8* row) {
    s32 i;
    use->species[row[1]] = 1;
    for (i = 0; i < 4; i++) {
        use->moves[row[4 + i]] = 1;
    }
}

// The teams of the mode's trainers
static void UseTrainers(ModRentalsUse* use) {
    const s32 file = func_8006A73C(D_8009DF70->unk_00, D_8009DF70->unk_02, func_8006A388());
    void* archive;
    u8* table;
    s32 i, m;

    if (file < 0) {
        return;
    }
    main_pool_push_state(0x4D52454E); // 'MREN'
    archive = BinArchive_Open((void*)(uintptr_t)(u32)func_800356CC(TRAINER_TABLES), 0, 1, 0);
    table = archive != NULL ? Port_BattleDebug_LoadTable(archive, file) : NULL;
    if (table != NULL) {
        Port_Enh_HarderRivalPatchTable(table, D_8009DF70->unk_00, func_8006A388());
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

// The registered teams that can be chosen on the screen
static void UseTeams(ModRentalsUse* use, const unk_D_8009DF70_24* setup) {
    u8 record[TEAM_RECORD], mon[0x60];
    s32 team, i, m, count;

    if ((s8)setup->unk_944 < 0) {
        return;
    }
    func_80055A74((s8)setup->unk_944);
    count = Deck_FindFirstFreeTeamSlot();
    for (team = 0; team < count; team++) {
        func_80055A9C(record, team);
        for (i = 0; i < 6; i++) {
            func_80051830(mon, record + 0x10 + i * 0x3C);
            use->species[mon[0]] = 1;
            for (m = 0; m < 4; m++) {
                use->moves[mon[2 + m]] = 1;
            }
        }
    }
}

uint8_t* Port_ModRentals_Table(uint8_t* own, void* record) {
    const unk_D_8009DF70_24* setup = record;
    const s32 mode = Port_Enh_ModRentalsMode();
    ModRentalsUse use = { 0 };

    if (Port_ModCup_Active()) {
        return own;
    }
    if (own == NULL || D_8009DF70 == NULL || Port_BattleDebug_Active() || mode == MOD_RENTALS_OFF ||
        (mode == MOD_RENTALS_FREE_BATTLE && (setup->unk_950 & 0xFF00) != FREE_BATTLE)) {
        Port_ModRentals_End();
        return own;
    }
    UseTrainers(&use);
    UseTeams(&use, setup);
    return Port_ModRentals_Fill(own, &use);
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
