/* PORT: not part of the decomp. Statically linked fragments (after Plethron's game/src/port_fragments.c).
 *
 * The table maps a fragment's ROM offset to the function its header jumps to (src/port/generated/
 * port_fragment_entries.c, tools/gen_fragment_entries.py). Loading still brings the fragment's image into memory: data
 * blobs are read from it, and code fragments keep the N64's block in the pool. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "global.h"
#include "../../src/port/DiaulosPort.h"
#include "../../src/port/data_lift.h"

struct PortFragmentEntry {
    unsigned romStart;
    unsigned textStart;
    void* entry;
    const char* name;
};
extern const struct PortFragmentEntry gPortFragmentEntries[];
static unsigned sPortSlotRom[240];

struct PortFuncEntry {
    unsigned rom;
    unsigned addr;
    void* fn;
};
extern const struct PortFuncEntry gPortFuncTable[];
extern const unsigned gPortFuncTableCount;

// Whether the fragment at romStart has statically linked functions. A code fragment without a header entry (the model
// callback library, fragment26, starts with a jump table that model data calls into) has none in
// gPortFragmentEntries, but is code all the same: its data is lifted and its addresses are not a data blob's.
static int Port_RomHasCode(uintptr_t romStart) {
    unsigned lo = 0;
    unsigned hi = gPortFuncTableCount;

    while (lo < hi) {
        unsigned mid = (lo + hi) / 2;
        if (gPortFuncTable[mid].rom < romStart) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo < gPortFuncTableCount && gPortFuncTable[lo].rom == romStart;
}

static const struct PortFragmentEntry* Port_FindFragment(uintptr_t romStart) {
    const struct PortFragmentEntry* e;

    for (e = gPortFragmentEntries; e->name != NULL; e++) {
        if (e->romStart == romStart) {
            return e;
        }
    }
    return NULL;
}

// PORT: the loaded image of each fragment by ROM start: Fragment_Load returns the static C entry, so the callers that
// free the image they got back (Fragment_LoadAndCall) free it through here
static void* sPortFragmentBlock[0x100];
static uintptr_t sPortFragmentRom[0x100];

void Port_FragmentRemember(uintptr_t romStart, void* block) {
    int i;
    for (i = 0; i < 0x100; i++) {
        if (sPortFragmentBlock[i] == NULL || sPortFragmentRom[i] == romStart) {
            sPortFragmentBlock[i] = block;
            sPortFragmentRom[i] = romStart;
            return;
        }
    }
}

void Port_FragmentFree(uintptr_t romStart) {
    int i;
    for (i = 0; i < 0x100; i++) {
        if (sPortFragmentBlock[i] != NULL && sPortFragmentRom[i] == romStart) {
            main_pool_try_free(sPortFragmentBlock[i]);
            sPortFragmentBlock[i] = NULL;
            return;
        }
    }
}

// Code fragments that are loaded as libraries rather than run: no header entry is expected, so their load is not worth
// a log line. fragment26 (ROM 0x15E8B0, yamls/us/rom.yaml "model_callback_library") is the model callback library:
// model data calls into its jump table (gPortFuncTable), never through an entry.
static const unsigned sPortLibraryFragmentRoms[] = {
    0x15E8B0, // fragment26: model callback library
};

static int Port_IsLibraryFragment(uintptr_t romStart) {
    size_t i;

    for (i = 0; i < sizeof(sPortLibraryFragmentRoms) / sizeof(sPortLibraryFragmentRoms[0]); i++) {
        if (sPortLibraryFragmentRoms[i] == romStart) {
            return 1;
        }
    }
    return 0;
}

void* Port_FragmentEntry(uintptr_t romStart) {
    const struct PortFragmentEntry* e = Port_FindFragment(romStart);

    if (e == NULL && !Port_IsLibraryFragment(romStart)) {
        fprintf(stderr, "[fragment] no statically linked fragment at ROM 0x%X\n", (unsigned)romStart);
    }
    return e ? e->entry : NULL;
}

unsigned Port_SlotRom(u32 slot) {
    return slot < 240 ? sPortSlotRom[slot] : 0;
}

// The slot a fragment image is linked in, from its entry `j target`. Callers compute the slot from a fragment symbol's
// address ((&D_81000000 & 0x0FF00000) >> 20) - 0x10, which works with the absolute symbols but not with host storage.
s32 Port_FragmentSlotOf(void* image, s32 fallback) {
    u32 insn = Port_ReadBE32(image);
    u32 link = (((insn & 0x03FFFFFF) << 2) | 0x80000000) & 0xFFF00000;

    if ((insn >> 26) == 2 && link >= 0x81000000 && link < 0x90000000) {
        return ((link & 0x0FF00000) >> 0x14) - 0x10;
    }
    return fallback;
}

// Called once a fragment image is in memory: its data starts fresh, as the N64 reloads it from ROM on every load (the
// asm-side data through the data lifter, src/port/data_lift.c).
// The ROM address, name and retrace of the last code fragment loaded (the player bot's "which scene is this": src/port/bot_state_game.c).
unsigned gPortLastFragmentRom;
const char* gPortLastFragmentName;
unsigned long long gPortLastFragmentTick;

void Port_FragmentLoaded(u32 slot, uintptr_t romStart) {
    static int sTrace = -1;
    const struct PortFragmentEntry* e = Port_FindFragment(romStart);
    u32 i;

    if (sTrace < 0) {
        sTrace = getenv("PORT_TRACE_FRAGMENTS") != NULL;
    }
    if (sTrace) {
        fprintf(stderr, "[fragment] slot %u: %s (ROM 0x%X) @frame %llu\n", (unsigned)slot, e && e->name ? e->name : "?",
                (unsigned)romStart, (unsigned long long)Port_ViTick());
    }
    if (slot < 240) {
        sPortSlotRom[slot] = (unsigned)romStart;
    }
    if (e != NULL && e->name != NULL) { // (data-only fragments, loaded inside a scene, do not count)
        gPortLastFragmentRom = (unsigned)romStart;
        gPortLastFragmentName = e->name;
        gPortLastFragmentTick = (unsigned long long)Port_ViTick();
    }
    for (i = 0; i < gLiftImageCount; i++) {
        if (gLiftImages[i].rom == romStart && (e != NULL || Port_RomHasCode(romStart))) {
            size_t len = strlen(gLiftImages[i].name);
            u32 j;

            Lift_LoadImage((int)i);
            // The fragment's extra data segments (fragment25_data2) load with it: the same ROM image, split in the
            // decomp's yaml.
            for (j = i + 1; j < gLiftImageCount && strncmp(gLiftImages[j].name, gLiftImages[i].name, len) == 0 &&
                            strncmp(gLiftImages[j].name + len, "_data", 5) == 0;
                 j++) {
                Lift_LoadImage((int)j);
            }
            break;
        }
    }
    // TODO(port): reset the fragment's C statics too (tools/gen_frag_sections.py, as Plethron does)
}

// A slot holding a data-only fragment (one with no statically linked code): its link addresses are read from the loaded
// image, not from the lifted copy of its data.
int Port_SlotIsDataBlob(u32 slot) {
    unsigned rom = Port_SlotRom(slot);

    return rom != 0 && Port_FindFragment(rom) == NULL && !Port_RomHasCode(rom);
}

// PORT (from Stadion's Port_ResolveCode): the N64 address of a function to its host C function, through the table of
// every decompiled function by fragment ROM and link address (src/port/generated/port_func_table.c,
// tools/gen_func_table.py). Geo layouts in ROM data (model blobs) name their node callbacks this way. A trampoline
// ("j target") is followed to its target. MIPS code with no C counterpart resolves to NULL, and the callback is dropped.
void* Port_ResolveCode(uintptr_t addr) {
    static int depth;
    unsigned rom = 0;
    unsigned lo = 0;
    unsigned hi = gPortFuncTableCount;
    uintptr_t orig = addr;

    if (addr > 0xFFFFFFFFu || addr == 0) {
        return (void*)addr; // already a host pointer
    }
    if (Port_VLinkOf(addr) != 0) {
        addr = Port_VLinkOf(addr); // a data blob's pointer (Port_RelocateDataBlob): look up its link address
    }
    if (addr >= 0x81000000 && addr < 0x90000000) {
        rom = Port_SlotRom(((addr & 0x0FF00000) >> 20) - 0x10);
    }
    while (lo < hi) {
        unsigned mid = (lo + hi) / 2;
        const struct PortFuncEntry* e = &gPortFuncTable[mid];
        if (e->rom < rom || (e->rom == rom && e->addr < addr)) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    if (lo < gPortFuncTableCount && gPortFuncTable[lo].rom == rom && gPortFuncTable[lo].addr == addr) {
        return gPortFuncTable[lo].fn;
    }
    if (depth < 4) {
        const u8* p = (const u8*)Util_ConvertAddrToVirtAddr(orig);
        if (p != NULL && (uintptr_t)p > 0xFFFFFFFFu) {
            u32 insn = Port_ReadBE32(p);
            if ((insn >> 26) == 2) { // j target
                u32 target = (u32)((addr & 0xF0000000) | ((insn & 0x03FFFFFF) << 2));
                void* fn;
                depth++;
                fn = Port_ResolveCode(target);
                depth--;
                if (fn != NULL) {
                    return fn;
                }
            }
        }
    }
    if (PORT_GETENV_ONCE("PORT_TRACE_GEO")) {
        fprintf(stderr, "[code] unresolved %08lx (link %08lx, slot rom 0x%x)\n", (unsigned long)orig,
                (unsigned long)addr, rom);
    }
    return NULL; // MIPS code with no host counterpart
}
