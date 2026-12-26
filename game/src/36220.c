#include "229E0.h"
#include "36220.h"
#include "language_rom.h" // PORT

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
u8* Asset_LoadCompressed(u8*, u8*, s32, s32);
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: main_pool_push_state is declared in main_pool.h



s32 D_80124D00[19];

extern u8 D_437670[];
/* Decompresses the 19-word ROM offset table into D_80124D00 at boot. */
void RomTable_Load(void) {
    s32 *src;
    s32 i;

    main_pool_push_state('ROMT');
    src = Asset_LoadCompressed(D_437620, D_437670, 0, 0);
    for (i = 0; i < 19; i++) {
        D_80124D00[i] = PORT_BE32(src[i]); // PORT: the ROM table is big-endian
    }
    Port_LangRomPatchRomTable(D_80124D00, 19); // PORT: the text archive of a language ROM (language_rom.h)
    main_pool_pop_state('ROMT');
}

/* Returns entry arg0 (0-18, else 0) of the 19-word ROM table D_80124D00 that RomTable_Load decompresses at boot. Every
 * caller passes the result to BinArchive_Open as the ROM address of an archive (for example entries 1, 2, 4, 8 and 0x11
 * in the resource manager). Operation fully determined by the body. */
s32 RomTable_GetArchiveAddress(s32 arg0) { s32 result = 0; if (arg0 >= 0 && arg0 < 19) result = *((s32 *)((u8 *)D_80124D00 + arg0 * 4)); return result; }

