#include "229E0.h"
#include "41B60.h"
#include "4420.h" // PORT: S1_BinArchive
#include "mods.h" // PORT: Pokémon from outside the game
#include "4C2E0.h"
#include "enhancements/gags.h" // PORT: the gags (joke enhancements, off by default)

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: Memmap_RelocateFragment is declared in memmap.h



// PORT (from Stadion's func_80018C40): a model loaded from ROM keeps its texture and palette tables in the blob as
// big-endian records (0xC bytes, 32-bit addresses), and the texels they point at are big-endian too. The node is the
// type 0xE node (GeoShadowContextNode); SceneTextureModel's host layout does not match it.
static void Port_AdjustBlobTextureColors(GeoShadowContextNode *node, S1_arg1_func_80010CA8 adjustment) {
    const u8 *t = node->table0;
    const u8 *c = node->table1;
    s32 i;
    s32 j;

    for (i = 0; t != NULL && i < node->count0; i++, t += 0xC) {
        u8 *tex = (u8 *)Util_ConvertAddrToVirtAddr(Port_ReadBE32(t + 8));
        s32 n = (s16)Port_ReadBE16(t + 6);
        if (t[0] != 0 || tex == NULL) {
            continue;
        }
        if (Port_Gags_IsGlitch(adjustment.raw)) { // the Missingno Rental
            s32 width = (s16)Port_ReadBE16(t + 2);
            if ((t[1] == 2 || t[1] == 3) && width > 0) {
                Port_Gags_GlitchTexture(tex, width, n / width, t[1] == 2 ? 2 : 4);
            }
            continue;
        }
        if (t[1] == 2) {
            for (j = 0; j < n; j++, tex += 2) {
                u16 v = Color_AdjustRGB5551(Port_ReadBE16(tex), adjustment);
                tex[0] = v >> 8;
                tex[1] = v;
            }
        } else if (t[1] == 3) {
            for (j = 0; j < n; j++, tex += 4) {
                u32 v = Color_AdjustRGBA8(Port_ReadBE32(tex), adjustment);
                tex[0] = v >> 24;
                tex[1] = v >> 16;
                tex[2] = v >> 8;
                tex[3] = v;
            }
        }
    }
    for (i = 0; c != NULL && i < node->count1; i++, c += 0xC) {
        u8 *tex = (u8 *)Util_ConvertAddrToVirtAddr(Port_ReadBE32(c + 4));
        s32 n = (s32)Port_ReadBE32(c);
        if (tex == NULL) {
            continue;
        }
        for (j = 0; j < n; j++, tex += 2) {
            u16 v = Color_AdjustRGB5551(Port_ReadBE16(tex), adjustment);
            tex[0] = v >> 8;
            tex[1] = v;
        }
    }
}

void Model_AdjustTextureColors(SceneTextureModel *model, S1_arg1_func_80010CA8 adjustment) {
    s32 i;
    s32 j;
    if (Port_VIsRaw(((GeoShadowContextNode *)model)->table0) || Port_VIsRaw(((GeoShadowContextNode *)model)->table1)) {
        Port_AdjustBlobTextureColors((GeoShadowContextNode *)model, adjustment); // PORT: see above
        return;
    }
    SceneTextureData *texture = model->textures;
    ScenePaletteData *palette = model->palettes;
    for (i = 0; i < model->textureCount; i++, texture++) {
        if (texture != NULL && texture->texture != NULL && texture->mode == 0) {
            if (texture->type == 2) {
                u16 *pixel = texture->texture;
                for (j = 0; j < texture->numTexels; j++, pixel++) {
                    *pixel = Color_AdjustRGB5551(*pixel, adjustment);
                }
            } else if (texture->type == 3) {
                u32 *pixel = texture->texture;
                for (j = 0; j < texture->numTexels; j++, pixel++) {
                    *pixel = Color_AdjustRGBA8(*pixel, adjustment);
                }
            }
        }
    }
    for (i = 0; i < model->paletteCount; i++, palette++) {
        if (palette != NULL && palette->colors != NULL) {
            u16 *pixel = palette->colors;
            for (j = 0; j < palette->count; j++, pixel++) {
                *pixel = Color_AdjustRGB5551(*pixel, adjustment);
            }
        }
    }
}

/* Decodes the PRESJPEG image arg3 into arg1, or into a new block from sub-pool arg0 when arg1 is NULL.
 * On failure the pool is reset to its previous size and NULL is returned. */
void *Jpeg_AllocAndDecodeImage(void *arg0, void *arg1, s32 arg2, CandidateJpegHeader *arg3) {
    void *sp1C;
    s32 sp18;
    s32 result;
    sp18 = 0;
    if (arg1 == NULL) {
        sp18 = ((s32 *)arg0)[1];
        sp1C = MainPool_AllocAligned(arg0, arg3->size + 0x100, 0x10);
    } else {
        sp1C = arg1;
    }
    if (sp1C != NULL) {
            result = Jpeg_DecodeImage(sp1C, arg3->size + 0x100, (u8 *)arg3 + arg3->offset);
        if (arg1 == NULL) {
            if (result == 0) {
                MainPool_ResetStateToOffset(arg0, sp18);
                sp1C = NULL;
            } else {
                MainPool_ResetStateToOffset(arg0, sp18 + result);
            }
        }
    }
    return sp1C;
}

/* Decompresses the PERS-SZP (Yay0) file arg3 into arg1, or into a new block from sub-pool arg0
 * when arg1 is NULL. Returns the destination. */
u8 *Yay0_AllocAndDecompressFragment(void *arg0, u8 *arg1, s32 arg2, u8 *arg3) {
    u8 *var_a1;
    u8 *sp1C;

    if (arg1 == NULL) {
        var_a1 = MainPool_AllocAligned(arg0, ((unk_func_800411F0 *)arg3)->unk_10, 0x10);
    } else {
        var_a1 = arg1;
    }
    if (var_a1 != NULL) {
        sp1C = var_a1;
        Yay0_DecompressAndRelocate(arg3, var_a1);
    }
    return var_a1;
}

/* Copies arg4 bytes from arg2 + arg3 into arg1, or into a new block from sub-pool arg0 when arg1 is NULL.
 * Returns the destination. */
void *Asset_AllocAndCopyFragment(void *arg0, void *arg1, u8 *arg2, s32 arg3, u32 arg4) { // PORT: arg2 is the buffer (was s32)
    void *var_a0;
    void *sp1C;

    if (arg1 == NULL) {
        var_a0 = MainPool_AllocAligned(arg0, arg4, 0x10);
    } else {
        var_a0 = arg1;
    }
    if (var_a0 != NULL) {
        sp1C = var_a0;
        Util_Memcpy(var_a0, (u32 *)(arg2 + arg3), arg4 >> 2);
    }
    return var_a0;
}

// PORT: pool, destination and buffer are host pointers (were s32); start and end are ROM addresses. The file headers
// are big-endian (as in 4420.c's loaders).
void *Fragment_LoadResourceFromRomRange(void *pool, void *destination, u32 start, u32 end, u8 *buffer, s32 capacity) {
    u32 size = (end - start + 0xF) & ~0xF;
    void *result = NULL;
    u32 *header;
    if ((u32)capacity >= size) {
        header = (u32 *)buffer;
        Dma_ReadRomChunks(buffer, (u8 *)(uintptr_t)start, (u8 *)(uintptr_t)end, 0);
        if (PORT_BE32(header[0]) == 0x50455253 && PORT_BE32(header[1]) == 0x2D535A50) {
            Port_FixPersHeader(buffer);
            result = Yay0_AllocAndDecompressFragment(pool, destination, 0, buffer);
        } else if (PORT_BE32(header[0]) == 0x50524553 && PORT_BE32(header[1]) == 0x4A504547) {
            Port_FixPresJpegHeader(buffer);
            result = Jpeg_AllocAndDecodeImage(pool, destination, 0, (CandidateJpegHeader *)buffer);
        } else {
            result = Asset_AllocAndCopyFragment(pool, destination, buffer, 0, size);
        }
    }
    return result;
}

/* Relocates fragment arg2 with id arg1 inside sub-pool arg0, then sets the pool's used size to end
 * just past the fragment's sizeInRam. Same body as Fragment_RelocateAndCommit in //@src/4420.c */
// PORT: a model blob's pointer words are rewritten to its pseudo base (Port_RelocateDataBlob) before the relocation
// table is released by the pool reset, as in Stadion's Fragment_RelocateAndCommit
void Fragment_RelocateAndCommitResource(S1_MainPoolState* arg0, u32 arg1, S1_Fragment* arg2) {
    Memmap_NormalizeFragmentHeader((struct Fragment *)arg2);
    arg1 = Port_FragmentSlotOf(arg2, arg1);
    Memmap_RelocateFragment(arg1, arg2);
    Port_RelocateDataBlob((struct Fragment *)arg2);
    MainPool_ResetStateToOffset(arg0, ((uintptr_t)arg2 + arg2->sizeInRam) - (uintptr_t)arg0->listHeadR);
}

/* Loads archive entry `arg3` of archive header `arg2` into sub-pool `arg0`/`arg1` with Fragment_LoadResourceFromRomRange: the ROM range starts at
 * the entry offset (arg3[0]) plus the archive ROM base (arg2[1]) and spans the entry size (arg3[1]).
 * Called by BinArchive_LoadFileToPool when the entry is not resident or cached. */
void *BinArchive_LoadEntryFromRom(void *arg0, void *arg1, S1_BinArchive *arg2, S1_BinArchiveFile4420 *arg3, u8 *arg4, s32 arg5) {
    u32 sum1 = arg3->offset + arg2->romStart;
    u32 sum2 = sum1 + arg3->size;
    return Fragment_LoadResourceFromRomRange(arg0, arg1, sum1, sum2, arg4, arg5);
}

/* Returns file arg3 of the BinArchive at arg2: its address when the archive is resident in RAM,
 * its cached copy if it has one, or loads it into sub-pool arg0 (or arg1) and caches it.
 * Loaded "FRAGMENT" files are relocated with Fragment_RelocateAndCommitResource. */
// PORT: typed through S1_BinArchive and its file table (were raw offsets from s32 addresses). The file's cached copy
// is a handle (Port_PtrToHandle), as in 4420.c's func_80004A40.
void *BinArchive_LoadFileToPool(void *arg0, void *arg1, void *arg2, s32 arg3, u8 *arg4, s32 arg5) {
    S1_BinArchive *base = arg2;
    void *result = NULL;
    S1_BinArchiveFile4420 *entry;
    if ((u32)arg3 < base->num_files) {
        entry = (S1_BinArchiveFile4420 *)((u8 *)base + 0x10 + arg3 * 0x10);
        if (base->flags & 1) {
            result = (u8 *)base + entry->offset;
        } else {
            if (!(base->flags & 4)) {
                if (entry->cachedPtr != 0) {
                    result = Port_HandleToPtr(entry->cachedPtr);
                    goto done;
                }
            }
            result = BinArchive_LoadEntryFromRom(arg0, arg1, base, entry, arg4, arg5);
            if (result != NULL && arg1 == NULL) {
                if (PORT_BE32(((u32 *)result)[2]) == 0x46524147 && PORT_BE32(((u32 *)result)[3]) == 0x4D454E54) {
                    Fragment_RelocateAndCommitResource((S1_MainPoolState *)arg0, base->fragmentModuleId, (S1_Fragment *)result);
                }
                entry->cachedPtr = Port_PtrToHandle(result);
            }
        }
    }
done:
    return result;
}

#ifdef PORT_STATIC_FRAGMENTS
// PORT (from Stadion's Fragment_ProcessGeoLayout): a model is a data blob whose entry is a small MIPS function that
// returns the model's table (`lui; addiu; ... jr ra`). It cannot run on the host, so the table's address is decoded
// from those instructions. The table and the lists it points at stay big-endian with 32-bit addresses in the blob;
// this builds the host SceneProcessedModel the game then uses, and remembers it for the blob (Port_SceneModelOf), since
// the game later asks the blob's entry for the same table (ModelAnim_SetAnimation and the like).
#define PORT_SCENE_MODELS 128 // (the summary cards keep twelve models of their own loaded in battle)
static struct {
    void *blob;
    SceneProcessedModel *model;
} sPortSceneModels[PORT_SCENE_MODELS];
static s32 sPortSceneModelNext;

SceneProcessedModel *Port_SceneModelOf(void *blob) {
    s32 i;

    for (i = 0; i < PORT_SCENE_MODELS; i++) {
        if (sPortSceneModels[i].blob == blob && blob != NULL) {
            return sPortSceneModels[i].model;
        }
    }
    return NULL;
}

static void Port_RememberSceneModel(void *blob, SceneProcessedModel *model) {
    s32 i;

    for (i = 0; i < PORT_SCENE_MODELS; i++) {
        if (sPortSceneModels[i].blob == blob) {
            sPortSceneModels[i].model = model;
            return;
        }
    }
    sPortSceneModels[sPortSceneModelNext].blob = blob;
    sPortSceneModels[sPortSceneModelNext].model = model;
    sPortSceneModelNext = (sPortSceneModelNext + 1) % PORT_SCENE_MODELS;
}

// The address list at `list` (count big-endian words) as host words: addresses stay 32-bit (Util_ConvertAddrToVirtAddr resolves
// them), and the resource-animation lists hold two u16 per word.
static void **Port_SceneModelList(S1_MemoryBlock *pool, u32 list, s32 count) {
    const u8 *src = (const u8 *)Util_ConvertAddrToVirtAddr(list);
    void **out;
    s32 i;

    if (src == NULL || count == 0) {
        return NULL;
    }
    out = MainPool_AllocAligned(pool, count * sizeof(void *), 8);
    if (out != NULL) {
        for (i = 0; i < count; i++) {
            out[i] = (void *)(uintptr_t)Port_ReadBE32(src + i * 4);
        }
    }
    return out;
}

// PORT: the animation bank of an archive-8 model blob (ModelLibrary_BuildModel builds the model's layouts itself): the blob's
// descriptor holds the track counts and big-endian address lists, which Port_SceneAnimationBank must hand out as host
// lists. Remembered for the blob like Fragment_ProcessGeoLayout's models.
void Port_BuildModelAnimationBank(S1_MemoryBlock *pool, void *blob) {
    const u8 *code = (const u8 *)blob;
    u32 tableLink = 0;
    const u8 *table;
    SceneProcessedModel *model;
    u32 pseudo;
    s32 i;

    if (blob == NULL) {
        return;
    }
    for (i = 0; i < 12 && tableLink == 0; i++) {
        u32 w = Port_ReadBE32(code + 0x20 + i * 4);
        if ((w >> 26) == 0x0F) {
            u32 next = Port_ReadBE32(code + 0x24 + i * 4);
            if ((next >> 26) == 0x09 && ((next >> 21) & 31) == ((w >> 16) & 31)) {
                tableLink = (w << 16) + (s32)(s16)(next & 0xFFFF);
            }
        }
    }
    if (tableLink == 0) {
        return;
    }
    pseudo = Port_VAddrOfLink(blob, tableLink);
    table = (const u8 *)Util_ConvertAddrToVirtAddr(pseudo != 0 ? pseudo : tableLink);
    model = table != NULL ? MainPool_AllocAligned(pool, sizeof(SceneProcessedModel), 8) : NULL;
    if (model == NULL) {
        return;
    }
    bzero(model, sizeof(*model));
    model->species = Port_ReadBE16(table);
    model->geometryCount = table[3];
    model->transformCount = table[4];
    model->eventCount = table[5];
    model->transformTracks = Port_SceneModelList(pool, Port_ReadBE32(table + 0xC), model->transformCount);
    model->eventTracks = Port_SceneModelList(pool, Port_ReadBE32(table + 0x10), model->eventCount);
    model->entry = (SceneModelEntry)blob;
    Port_RememberSceneModel(blob, model);
}

SceneProcessedModel *Fragment_ProcessGeoLayout(S1_MemoryBlock *pool, void *blob, S1_arg1_func_80010CA8 adjustment,
                                               u8 format, s32 special) {
    const u8 *code = (const u8 *)blob;
    u32 tableLink = 0;
    u32 pseudo;
    const u8 *table;
    SceneProcessedModel *model;
    void **geometry;
    s32 i;

    for (i = 0; i < 12 && tableLink == 0; i++) {
        u32 w = Port_ReadBE32(code + 0x20 + i * 4);
        if ((w >> 26) == 0x0F) { // lui
            u32 next = Port_ReadBE32(code + 0x24 + i * 4);
            if ((next >> 26) == 0x09 && ((next >> 21) & 31) == ((w >> 16) & 31)) { // addiu on the same register
                tableLink = (w << 16) + (s32)(s16)(next & 0xFFFF);
            }
        }
    }
    if (tableLink == 0) {
        return NULL;
    }
    pseudo = Port_VAddrOfLink(blob, tableLink);
    table = (const u8 *)Util_ConvertAddrToVirtAddr(pseudo != 0 ? pseudo : tableLink);
    if (table == NULL) {
        return NULL;
    }
    model = MainPool_AllocAligned(pool, sizeof(SceneProcessedModel), 8);
    if (model == NULL) {
        return NULL;
    }
    bzero(model, sizeof(*model));
    model->species = Port_ReadBE16(table);
    model->geometryCount = table[3];
    model->transformCount = table[4];
    model->eventCount = table[5];
    model->unknown06[0] = table[6];
    model->unknown06[1] = table[7];
    geometry = Port_SceneModelList(pool, Port_ReadBE32(table + 8), model->geometryCount);
    model->transformTracks = Port_SceneModelList(pool, Port_ReadBE32(table + 0xC), model->transformCount);
    model->eventTracks = Port_SceneModelList(pool, Port_ReadBE32(table + 0x10), model->eventCount);
    model->geometry = geometry;
    model->entry = (SceneModelEntry)blob;
    for (i = 0; i < model->geometryCount; i++) {
        SceneGeometryNode *node;
        node = process_geo_layout(pool, model->geometry[i]);
        if (node != NULL && node->node.unk_00 == 14) {
            node->entry = blob;
            if (adjustment.raw != 0) {
                Model_AdjustTextureColors((SceneTextureModel *)node, adjustment);
            }
        }
        model->geometry[i] = node;
    }
    model->format = format & 0xF;
    if (special != 0) {
        model->format |= 0x80;
    }
    Port_RememberSceneModel(blob, model);
    return model;
}
#else
SceneProcessedModel *Fragment_ProcessGeoLayout(pool, entry, adjustment, format, special)
S1_MemoryBlock *pool;
SceneModelEntry entry;
S1_arg1_func_80010CA8 adjustment;
u8 format;
s32 special;
{
    SceneProcessedModel *model;
    s32 i;
    model = entry(0, 0);
    model->entry = entry;
    for (i = 0; i < model->geometryCount; i++) {
        SceneGeometryNode *node;
        node = process_geo_layout(pool, model->geometry[i]);
        if (node->node.unk_00 == 14) {
            node->entry = entry;
            if (adjustment.raw != 0) {
                Model_AdjustTextureColors((SceneTextureModel *)node, adjustment);
            }
        }
        model->geometry[i] = node;
    }
    model->format = format & 0xF;
    if (special != 0) {
        model->format |= 0x80;
    }
    return model;
}
#endif

void Fragment_ProcessGeoLayoutList(S1_MemoryBlock* arg0, S1_arg1_func_80019420* arg1) {
    while (arg1->unk_00) {
        if (arg1->unk_00 == 3) {
            arg1->unk_04 = process_geo_layout(arg0, arg1->unk_04);
        }

        arg1++;
    }
}

/* Loader thread request kind 1: loads model file message->id from the model archive into the request's
 * buffer and processes its geo layout. Stores the result in message->data. */
void SceneLoader_LoadModel(SceneWorkerMessageLoad *message) {
    void *fragment; // PORT: a pointer (was s32)
    s32 buffer;
    S1_MemoryBlock *pool;
    s32 used;

    buffer = message->buffer;
    pool = (S1_MemoryBlock *)MainPool_InitState(message->destination, message->size);
    fragment = BinArchive_LoadFileToPool(pool, NULL, D_80126F18, message->id,
                             D_80126F2C, 0xF000);
    if (fragment != NULL) {
        message->data = Fragment_ProcessGeoLayout(pool, fragment, message->adjustment, buffer, message->variant);
    } else {
        message->data = NULL;
    }
    used = pool->size;
    // PORT: 1039 = 0x3FF + the N64's 0x10-byte pool header; the host header (BumpState3A00) is larger. With the N64
    // size the animation pool that SceneLoader_LoadAnimation sets up right after the model (animationBuffers) put its header over
    // the model's last allocation whenever the size rounded up by less than the host header: Moltres's ground shadow
    // node (its last geo node) read size 0, so Moltres had no shadow.
    message->size = (used + (s32)sizeof(BumpState3A00) + 0x3FF) & ~0x3FF;
    MainPool_FinalizeAllocation(pool);
}

S1_arg1_func_80019420 *Port_ConvertResourceTable(S1_MemoryBlock *pool, const void *data);
void PokeIcon_LoadResourceList(SceneWorkerMessageLoad *message) {
    u8 *fragment; // PORT: a pointer (was s32)
    S1_MemoryBlock *pool;
    s32 count = 0;
    S1_arg1_func_80019420 **output = message->data;
    s16 *ids;
    pool = (S1_MemoryBlock *)MainPool_InitState(message->destination, message->size);
    ids = (s16 *)message->source;
    while (*ids != -1) {
        fragment = BinArchive_LoadFileToPool(pool, NULL, D_80126F24, *ids,
                                 D_80126F2C, 0xF000);
        if (fragment == NULL) {
            break;
        }
        // PORT: a host-layout copy of the fragment's big-endian resource table (was fragment + 0x20 in place)
        output[count] = Port_ConvertResourceTable(pool, fragment + 0x20);
        Fragment_ProcessGeoLayoutList(pool, output[count]);
        ids++;
        count++;
    }
    output[count] = NULL;
    message->size = pool->size + sizeof(BumpState3A00); // PORT: the host pool header (was 0x10, the N64's)
}

/* mkdraft:SceneLoader_LoadAnimation begin */

/* Loader thread request kind 4: DMAs animation record message->id from the animation archive, then loads
 * and decompresses its curves into the request's animation buffer. */
// Loads an animation file. D_80126F1C is an archive (header and table only) whose files are archives themselves; the
// request's id picks the nested archive and its buffer field the file in it. The file starts with the offset of its
// curve header (unk_func_8004186C), whose words at +0xC..+0x18 are file-relative offsets that become addresses here.
// PORT: typed archive accesses (were s32 addresses and raw offsets). The nested archive's header and table are read
// big-endian from ROM and swapped (BinArchive_SwapHeaderAndTable), as BinArchive_Open does. The file stays
// big-endian: it is registered as a data blob (Port_VAlloc) so the animation reader (3EA20.c) reads it as ROM data,
// and the header's offsets are rewritten (big-endian) to the blob's pseudo addresses, which Util_ConvertAddrToVirtAddr resolves.
void SceneLoader_LoadAnimation(void *arg0)
{
    S1_BinArchive *base;
    S1_BinArchiveFile4420 *table;
    u8 *temp;
    S1_MemoryBlock *pool;
    u32 record; // PORT: a ROM offset (was u8 *)
    unk_func_8004186C *result;
    u8 *aligned;
    S1_BinArchive *node;
    u8 *fragment;
    s32 count;
    s32 size;
    s32 used;
    // SceneLoader_ThreadMain receives an OSMesg and passes it through this void*
    // parameter; name the SceneWorkerMessageLoad layout for the field accesses.
    SceneWorkerMessageLoad *message = (SceneWorkerMessageLoad *)arg0;

    base = (S1_BinArchive *)D_80126F1C;
    table = (S1_BinArchiveFile4420 *)((u8 *)base + 0x10) + message->id;
    pool = (S1_MemoryBlock *)MainPool_InitState(message->destination, message->size);
    result = NULL;
    temp = Util_Malloc(47);
    if (temp != NULL) {
        record = table->offset + base->romStart;
        aligned = (u8 *)(((uintptr_t)temp + 0xF) & ~(uintptr_t)0xF);
        Dma_ReadRomChunks(aligned, (u8 *)(uintptr_t)record, (u8 *)(uintptr_t)record + 0x20, 0);
        count = Port_ReadBE32(aligned + 0xC); // PORT: big-endian num_files
        Util_Free(temp);
        size = count << 4;
        node = MainPool_AllocAligned(pool, size + 0x10, 0x10);
        if (node != NULL) {
            Dma_ReadRomChunks((u8 *)node, (u8 *)(uintptr_t)record, (u8 *)(uintptr_t)record + size + 0x10, 0);
            BinArchive_SwapHeaderAndTable(node); // PORT
            node->romStart = record;
            node->flags |= 2;
            node->flags |= 4;
            fragment = BinArchive_LoadFileToPool(pool, NULL, node, message->buffer, D_80126F2C, 0xF000);
            if (fragment != NULL) {
                u32 vbase;
                u32 i;

                result = (unk_func_8004186C *)(fragment + Port_ReadBE32(fragment));
                vbase = Port_VAlloc(fragment, (u32)((u8 *)message->destination + message->size - fragment), 0);
                for (i = 0; i < 4; i++) {
                    u8 *w = (u8 *)&result->unk_0C + i * 4;
                    u32 v = vbase + Port_ReadBE32(w);
                    w[0] = v >> 24;
                    w[1] = v >> 16;
                    w[2] = v >> 8;
                    w[3] = v;
                }
            }
        }
    }
    if (result != 0) {
        message->data = result;
    } else {
        message->data = NULL;
        // PORT: the caller keeps the previous curve (the actor then plays the wrong animation): say so
        fprintf(stderr, "[animation-load] curve %d of model %d did not fit in %d bytes\n", message->buffer, message->id,
                message->size);
    }
    used = pool->size;
    message->size = (used + (s32)sizeof(BumpState3A00) + 0x40F) & ~0x3FF; // PORT: 1055 = 0x40F + the N64's 0x10-byte header
    MainPool_FinalizeAllocation(pool);
}
/* mkdraft:SceneLoader_LoadAnimation end */

/* Loader thread request kind 8: loads file `id` of the image archive (D_80126F28) through its 0xF000-byte
 * buffer into the request's destination; sets data, or NULL.
 * Unreachable in US: kind-8 image requests are only queued by SceneLoader_RequestImageLoad, which has no static callers. */
// PORT: arg0 is a SceneLoadResult (its id at +2, data at +0xC, destination at +0x14), typed (was raw offsets)
void SceneLoader_LoadImage(void *arg0) {
    SceneLoadResult *message = arg0;
    void *temp_v0;

    temp_v0 = BinArchive_LoadFileToPool(NULL, message->destination, D_80126F28, message->id, D_80126F2C, 0xF000);
    if (temp_v0 != NULL) {
        message->data = temp_v0;
        return;
    }
    message->data = NULL;
}

/* Asset loader thread: receives load requests on D_80126F00, runs the handler for the request kind
 * (1 model, 2 resource list, 4 animation, 8 image) and replies on the request's queue. */
void SceneLoader_ThreadMain(void *arg0) {
    OSMesg msg;
    OSMesgQueue *queue;
    queue = &D_80126F00;
    __osSetFpcCsr(0x1000C01);
    for (;;) {
        osRecvMesg(queue, &msg, 1);
        switch (*(s16 *)msg) {
        case 1: SceneLoader_LoadModel(msg); break;
        case 2: PokeIcon_LoadResourceList(msg); break;
        case 4: SceneLoader_LoadAnimation(msg); break;
        case 8: SceneLoader_LoadImage(msg); break;
        }
        if (*(OSMesgQueue **)((u8 *)msg + 8) != NULL) {
            osSendMesg(*(OSMesgQueue **)((u8 *)msg + 8), msg, 1);
        }
    }
}

/* Creates the asset loader request queue and starts SceneLoader_ThreadMain at priority 10. */
void SceneLoader_StartThread(void) {
    osCreateMesgQueue(&D_80126F00, &D_80126EE0, 8);
    osCreateThread(&D_80126530, 7, SceneLoader_ThreadMain, NULL, &D_80126EE0, 0xA);
    osStartThread(&D_80126530);
}

void PokeIcon_InitLoadContext(SceneLoadContext *context, s32 flags, s32 modelBufferSize) {
    context->flags = flags;
    context->pending = 0;
    context->variant = 0;
    context->bufferCount = 0;
    context->loadedModel = NULL;
    context->modelBuffers[0] = NULL;
    context->modelBuffers[1] = NULL;
    context->backgroundBuffer = NULL;
    context->animationBuffers[0] = NULL;
    context->animationBuffers[1] = NULL;
    context->modelBufferSize = modelBufferSize;
    context->animationBufferSizes[0] = 0;
    context->animationBufferSizes[1] = 0;
    context->colorAdjust.raw = 0;
    context->unk_4C = 0;
    osCreateMesgQueue(&context->queues[0].queue, context->queues[0].messages, 2);
    osCreateMesgQueue(&context->queues[1].queue, context->queues[1].messages, 2);
    osCreateMesgQueue(&context->queues[2].queue, context->queues[2].messages, 2);
    osCreateMesgQueue(&context->queues[3].queue, context->queues[3].messages, 2);
}

// PORT: see port_types.h
void *PokeIcon_GetLoadedGeometry(SceneLoadContext *context) {
    return ((SceneProcessedModel *)context->loadedModel)->geometry[0];
}

// PORT: was 0x18000, which the game's largest move fills up to 87568 bytes. A mod's move can borrow from as many others as
// the list of files has room for (15): the 15 largest are 819600 bytes
#define EFFECT_FILES_SIZE 0xD0000

SceneLoadContext *PokeIcon_AllocLoadContext(u32 flags) {
    SceneLoadContext *context = (SceneLoadContext *)main_pool_alloc(sizeof(SceneLoadContext), 1);
    s32 doubleBuffered;
    s32 capacity = 0x26000;
#if defined(PORT_STATIC_FRAGMENTS) && UINTPTR_MAX > UINT32_MAX
    // PORT: a model buffer holds the host model (Fragment_ProcessGeoLayout's pointer-width geometry and tables) and,
    // after it, the animation curve SceneLoader_LoadAnimation decompresses into what is left (animationBuffers). The host model
    // is larger than the N64's, so the 0x26000 of the N64 left too little for long curves: Electabuzz's send-out
    // animation (track 1) did not fit in the 0x4C00 bytes left, the load returned nothing and the actor played its
    // idle curve instead (55 frames for 153), so the send-out ended early. Same headroom as
    // PokeIcon_AllocSpecialModelContext.
    capacity *= sizeof(void *) / 4;
#endif
    if (context != NULL) {
        PokeIcon_InitLoadContext(context, flags, capacity);
        if (flags & 1) {
            context->modelBuffers[0] = (void *)main_pool_alloc(capacity, 1);
            if (flags & 4) {
                context->modelBuffers[1] = (void *)main_pool_alloc(capacity, 1);
            }
        }
        if (flags & 2) {
            context->backgroundBuffer = (void *)main_pool_alloc(EFFECT_FILES_SIZE, 1);
        }
        if (flags & 0x10) {
            doubleBuffered = flags & 4;
            context->imageBuffers[0] = (void *)main_pool_alloc(0x25C00, 1);
            if (doubleBuffered) {
                context->imageBuffers[1] = (void *)main_pool_alloc(0x25C00, 1);
            }
        }
    }
    return context;
}

SceneLoadContext *PokeIcon_AllocSpecialModelContext(u16 modelId) {
    SceneLoadContext *context = NULL;
    s32 capacity = 0;
    switch (modelId) {
    case 0xFC:
        capacity = 0xF000;
        break;
    case 0x118:
        capacity = 0x4C00;
        break;
    }
#if defined(PORT_STATIC_FRAGMENTS) && UINTPTR_MAX > UINT32_MAX
    // Host geometry expands pointers and adds converted model/track tables to
    // this pool. Substitute used the entire N64-sized 0xF000 buffer, leaving
    // no space for its curve; the rejected load then waited forever. Reserve
    // the same pointer-width headroom as the converted geometry needs.
    capacity *= sizeof(void *) / 4;
#endif
    if (capacity != 0) {
        context = (SceneLoadContext *)main_pool_alloc(sizeof(SceneLoadContext), 1);
    }
    if (context != NULL) {
        PokeIcon_InitLoadContext(context, 1, capacity);
        context->bufferCount = 1;
        context->modelBuffers[0] = (void *)main_pool_alloc(capacity, 1);
    }
    return context;
}

// PORT: the archives are separate globals after D_80126F00; the decomp reached them as D_80126530 + 0x9E8..0x9FC.
// 0x80126F18 and 0x80126F20 have no symbol in the decomp's map (they are .bss), so the port defines them here.
void *D_80126F18;
void *D_80126F20;
void PokeIcon_InitResourceArchives(void) {
    D_80126F18 = BinArchive_Open(RomTable_GetArchiveAddress(6), 0, 1, 1);
    D_80126F24 = BinArchive_Open(RomTable_GetArchiveAddress(5), 0, 1, 1);
    D_80126F1C = BinArchive_Open(RomTable_GetArchiveAddress(7), 0, 1, 1);
    D_80126F20 = BinArchive_Open(RomTable_GetArchiveAddress(14), 0, 1, 1);
    D_80126F28 = 0;
    D_80126F2C = main_pool_alloc(0xF000, 1);
    Fragment_Load(((((u32)D_81000000 & 0x0FF00000) >> 20) - 0x10), fragment26_ROM_START, fragment27_ROM_START);
}

/* Opens ROM archive 8 as the loader's image archive (used by request kind 8) and allocates its
 * 0xF000-byte file buffer.
 * No caller in the US build: no C, asm or ROM-table reference (static scan of a382167). */
void SceneLoader_OpenImageArchive(void) {
    D_80126F28 = BinArchive_Open(RomTable_GetArchiveAddress(8), 0, 1, 1);
    D_80126F2C = main_pool_alloc(0xF000, 1);
}

/* Returns 1 if pointer `arg0` points at an entry of the -1-terminated species list D_8009F428
 * (Charmander line, Magmar, Moltres, Koffing, Weezing, Ponyta, Rapidash, Articuno, Vaporeon, Gastly).
 * Compares addresses, not species values. Called by SceneLoader_RequestModelLoad.
 * pj64 (Dec 20 hunt on a382167): hit in Gym Leader Castle, Gold/Crystal trade evolution, and Debug Creating Icon. */
s32 SceneLoader_IsEffectSpecies(s16 *arg0) {
    s16 *ptr = D_8009F428;
    s32 result = 0;
    while (*ptr != -1) {
        if (ptr == arg0) {
            result = 1;
        }
        ptr++;
    }
    return result;
}

/*
 * Calls SceneLoader_RequestModelLoad with arg3 = 0 to queue a resource load for id arg1 in the SceneLoadContext arg0.
 * Called by func_800429D8 (same file), and by fragments: demo_scenes (func_82900C40, func_8290A358),
 * move_relearner_scene (func_833019CC, func_83301C60), prize_pokemon_award (func_83400B98),
 * battle_engine (BattleScene_Init), golbat_game (func_86107A20), minigame_select (func_87E05CE4, func_87E14480),
 * and debug_ogawanoyu (func_8FA00724).
 */
void func_80041FA0(SceneLoadContext *arg0, u16 arg1, Func80041FA0State arg2) {
    SceneLoader_RequestModelLoad(arg0, arg1, arg2, 0);
}

/* mkdraft:SceneLoader_RequestModelLoad begin */

/* Queues a kind 1 request to the loader thread to load 3D model arg1 into the context's free model
 * buffer. When arg3 (shiny) is set, the model gets the color variant from SpeciesTable_GetShinyModelVariant;
 * callers pass Pokemon_IsShinyDvs. Used by the battle engine, model previews and icons. Returns 1 if sent. */
s32 SceneLoader_RequestModelLoad(SceneLoadContext *arg0, u16 arg1, Func80041FA0State arg2, s32 arg3) {
    s32 result = 0;
    SceneLoadResult *msg;
    s32 slot;

    arg1 = Port_ModBasis(arg1); // PORT: a mod's Pokémon has its basis's files loaded (src/port/mods.h)
    if (arg0->bufferCount != 0 && arg1 != 0xFC && ((s32)arg1) != 0x118) {
        return 0;
    }
    if ((arg0->flags & 1) && !(arg0->pending & 1)) {
        msg = Util_Malloc(sizeof(SceneLoadResult)); // PORT: was 0x20, the N64 size
        if (msg != NULL) {
            slot = arg0->variant;
            if (arg0->flags & 4) {
                slot ^= 1;
            }
            msg->kind = 1;
            msg->id = ((s32)arg1);
            msg->buffer = slot;
            if (arg3 != 0) {
                msg->variant = SpeciesTable_GetShinyModelVariant(((s32)arg1));
            } else {
                msg->variant = 0;
            }
            msg->reply = &arg0->queues[0].queue;
            msg->data = NULL;
            msg->source = 0;
            msg->destination = arg0->modelBuffers[slot];
            msg->size = arg0->modelBufferSize;
            switch (msg->variant) {
            case 1:
                msg->adjustment.raw = 0;
                break;
            case 2:
                *(Result_8004B9E0 *)&msg->adjustment = SpeciesTable_GetShinyColorAdjustment(((s32)arg1));
                break;
            default:
                *(Func80041FA0State *)&msg->adjustment = arg2;
                break;
            }
            if (arg0->loadedModel != NULL &&
                *(u16 *)arg0->loadedModel == ((s32)arg1) &&
                msg->adjustment.raw == arg0->colorAdjust.raw &&
                msg->variant == arg0->unk_4C &&

                SceneLoader_IsEffectSpecies((s16 *)(u32)((s32)arg1)) == 0) {
                osSendMesg(msg->reply, (OSMesg)msg, 1);
            } else {
                arg0->animationBuffers[slot] = NULL;
                arg0->animationBufferSizes[slot] = 0;
                osSendMesg(&D_80126F00, (OSMesg)msg, 1);
            }
            arg0->pending |= 1;
            result = 1;
        }
    }
    return result;
}
/* mkdraft:SceneLoader_RequestModelLoad end */

/* Queues a kind 2 request to load the -1-terminated resource id list arg1 from ROM archive 5 (move effect
 * resources) into the context's resource buffer, writing the loaded entries to arg2. Returns 1 if sent. */
// PORT: typed SceneLoadContext/SceneLoadResult accesses (were raw offsets); arg2 is the request's data pointer
s32 SceneLoader_RequestResourceListLoad(SceneLoadContext *arg0, intptr_t arg1, void *arg2) { // PORT: arg1 is the s16 id list (was s32)
    s32 result = 0;
    SceneLoadResult *msg;
    if ((arg0->flags & 2) != 0) {
        if ((arg0->pending & 2) == 0) {
            msg = Util_Malloc(sizeof(SceneLoadResult)); // PORT: was 0x20, the N64 size
            if (msg != NULL) {
                msg->kind = 2;
                msg->id = 0;
                msg->buffer = 0;
                msg->variant = 0;
                msg->reply = &arg0->queues[1].queue;
                msg->data = arg2;
                msg->source = arg1;
                msg->destination = arg0->backgroundBuffer;
                msg->size = EFFECT_FILES_SIZE;
                osSendMesg(&D_80126F00, (OSMesg)msg, 1);
                arg0->pending |= 2;
                result = 1;
            }
        }
    }
    return result;
}

/* Queues a kind 4 request to load animation arg2 into the context's animation buffer arg1 (0 or 1).
 * Returns 1 if the request was sent. */
s32 SceneLoader_RequestAnimationLoad(SceneLoadContext *arg0, s32 arg1, u16 arg2, u16 arg3) {
    s32 result = 0;
    SceneLoadResult *msg; // PORT: typed accesses (were raw offsets)
    if ((arg0->flags & 1) && !(arg0->pending & 4) && arg1 < 2 && arg0->animationBuffers[arg1] != NULL) {
        msg = Util_Malloc(sizeof(SceneLoadResult)); // PORT: was 0x20, the N64 size
        if (msg != NULL) {
            msg->kind = 4;
            msg->id = arg2;
            msg->buffer = arg3;
            msg->variant = 0;
            msg->reply = &arg0->queues[2].queue;
            msg->data = NULL;
            msg->source = 0;
            msg->destination = arg0->animationBuffers[arg1];
            msg->size = arg0->animationBufferSizes[arg1];
            osSendMesg(&D_80126F00, msg, 1);
            arg0->pending |= 4;
            result = 1;
        }
    }
    return result;
}

/* Queues a kind 8 request to load image arg1 from the image archive into the context's free 0x25C00-byte
 * image buffer. Returns 1 if the request was sent.
 * No caller in the US build: no C, asm or ROM-table reference (static scan of a382167). */
s32 SceneLoader_RequestImageLoad(SceneLoadContext *arg0, s32 arg1) {
    s32 result = 0;
    SceneLoadResult *msg; // PORT: typed accesses (were raw offsets)
    s32 index;
    if ((arg0->flags & 0x10) && !(arg0->pending & 8)) {
        msg = Util_Malloc(sizeof(SceneLoadResult)); // PORT: was 0x20, the N64 size
        if (msg != NULL) {
            index = arg0->variant;
            if (arg0->flags & 4) { index ^= 1; }
            msg->kind = 8;
            msg->id = arg1;
            msg->buffer = index;
            msg->variant = 0;
            msg->reply = &arg0->queues[3].queue;
            msg->data = NULL;
            msg->source = 0;
            msg->destination = arg0->imageBuffers[index];
            msg->size = 0x25C00;
            osSendMesg(&D_80126F00, msg, 1);
            arg0->pending |= 8;
            result = 1;
        }
    }
    return result;
}

// PORT: returns a host pointer (was u32). A model loaded from ROM keeps its texture table in the blob as big-endian
// records with 32-bit addresses (see Port_AdjustBlobTextureColors); the lowest texel address is resolved to host memory.
void *Model_FindLowestTextureAddress(SceneTextureModel *model) {
    if (model->node.unk_00 == 14 && Port_VIsRaw(((GeoShadowContextNode *)model)->table0)) {
        GeoShadowContextNode *node = (GeoShadowContextNode *)model;
        const u8 *t = node->table0;
        u32 lowest = 0xFFFFFFFF;
        s32 i;
        for (i = 0; i < node->count0; i++, t += 0xC) {
            u32 a = Port_ReadBE32(t + 8);
            if (a != 0 && a < lowest) {
                lowest = a;
            }
        }
        return (lowest != 0xFFFFFFFF) ? (void *)Util_ConvertAddrToVirtAddr(lowest) : NULL;
    }
    {
    uintptr_t result = 0;
    s32 count;
    uintptr_t minimum;
    s32 i;
    SceneTextureData *entry;
    if (model->node.unk_00 == 14) {
        count = model->textureCount;
        minimum = UINTPTR_MAX;
        for (i = 0; i < count; i++) {
            entry = &model->textures[i];
            if (entry->texture != NULL) {
                if ((uintptr_t)entry->texture < minimum) {
                    minimum = (uintptr_t)entry->texture;
                }
            }
        }
        if (minimum != UINTPTR_MAX) {
            result = minimum;
        }
    }
    return (void *)result;
    }
}

s32 PokeIcon_ApplyResourceLoadResult(SceneLoadContext *context, SceneLoadResult *message) {
    s32 result = 0;
    switch (message->kind) {
    case 1:
        context->pending &= ~1;
        if (message->data != NULL) {
            s32 buffer;
            buffer = message->buffer;
            if (context->flags & 4) {
                context->variant ^= 1;
            }
            context->loadedModel = message->data;
            context->modelSize = message->size;
            context->colorAdjust = message->adjustment;
            context->unk_4C = message->variant;
            if (message->variant == 1) {
                void *address; // PORT: a host pointer (was u32)
                address = Model_FindLowestTextureAddress(((SceneProcessedModel *)context->loadedModel)->geometry[0]);
                if (address != NULL) {
                    BinArchive_LoadFileToPool(NULL, address, D_80126F20, message->id,
                                  D_80126F2C, 0xF000);
                }
            }
            context->animationBuffers[buffer] = (u8 *)context->modelBuffers[buffer] + context->modelSize;
            if ((uintptr_t)context->animationBuffers[buffer] < (uintptr_t)context->modelBuffers[buffer] + context->modelBufferSize) { // PORT: uintptr_t (was u32)
                context->animationBufferSizes[buffer] = context->modelBufferSize - context->modelSize;
                result = 1;
                break;
            } else {
                context->animationBuffers[buffer] = NULL;
                context->animationBufferSizes[buffer] = 0;
            }
        }
        result = 1;
        break;
    case 2:
        context->pending &= ~2;
        context->loadedBackground = message->data;
        context->backgroundSize = message->size;
        result = 1;
        break;
    case 4:
        context->pending &= ~4;
        if (message->data != NULL) {
            context->loadedCurve = message->data;
            context->curveSize = message->size;
        }
        result = 1;
        break;
    case 8:
        context->pending &= ~8;
        if (message->data != NULL) {
            if (context->flags & 4) {
                context->variant ^= 1;
            }
            context->unknown44 = message->data; // PORT: a pointer (unknown44 was u32)
        }
        result = 1;
        break;
    }
    Util_Free(message);
    return result;
}

/* Applies a finished model load (kind 1) to the context if one has arrived. Returns its result, or 0. */
s32 SceneLoader_PollModelLoad(SceneLoadContext *arg0) {
    void *sp1C;
    s32 sp18 = 0;

    if (osRecvMesg(&arg0->queues[0].queue /* PORT: was arg0 + 0x50 */, &sp1C, 0) != -1) {
        sp18 = PokeIcon_ApplyResourceLoadResult(arg0, sp1C);
    }
    return sp18;
}

/* Applies a finished resource list load (kind 2) to the context if one has arrived. Returns its result,
 * or 0. */
s32 SceneLoader_PollResourceListLoad(SceneLoadContext *arg0) {
    void *sp1C;
    s32 sp18 = 0;

    if (osRecvMesg(&arg0->queues[1].queue /* PORT: was arg0 + 0x70 */, &sp1C, 0) != -1) {
        sp18 = PokeIcon_ApplyResourceLoadResult(arg0, sp1C);
    }
    return sp18;
}

/* Non-blocking check of the context's animation queue (queues[2]); applies the result with
 * PokeIcon_ApplyResourceLoadResult and returns it, or 0 when nothing has arrived.
 * No caller in the US build: no C, asm or ROM-table reference (static scan of a382167). */
s32 SceneLoader_PollAnimationLoad(SceneLoadContext *arg0) {
    void *sp1C;
    s32 sp18 = 0;

    if (osRecvMesg(&arg0->queues[2].queue /* PORT: was arg0 + 0x90 */, &sp1C, 0) != -1) {
        sp18 = PokeIcon_ApplyResourceLoadResult(arg0, sp1C);
    }
    return sp18;
}

/* Non-blocking check of the context's image queue (queues[3]); applies the result with
 * PokeIcon_ApplyResourceLoadResult and returns it, or 0 when nothing has arrived.
 * No caller in the US build: no C, asm or ROM-table reference (static scan of a382167). */
s32 SceneLoader_PollImageLoad(SceneLoadContext *arg0) {
    void *sp1C;
    s32 sp18 = 0;

    if (osRecvMesg(&arg0->queues[3].queue /* PORT: was arg0 + 0xB0 */, &sp1C, 0) != -1) {
        sp18 = PokeIcon_ApplyResourceLoadResult(arg0, sp1C);
    }
    return sp18;
}

/* Blocks until the pending model load (kind 1) finishes and applies it to the context. */
// PORT: returns the load result: callers (44300.c, fragment 69) use the value the N64 left in v0
s32 SceneLoader_WaitModelLoad(SceneLoadContext *arg0) {
    void *sp1C;

    osRecvMesg(&arg0->queues[0].queue /* PORT: was arg0 + 0x50 */, &sp1C, 1);
    return PokeIcon_ApplyResourceLoadResult(arg0, sp1C);
}

void PokeIcon_WaitBackgroundLoad(SceneLoadContext *arg0) {
    void *sp1C;

    osRecvMesg(&arg0->queues[1].queue /* PORT: was arg0 + 0x70 */, &sp1C, 1);
    PokeIcon_ApplyResourceLoadResult(arg0, sp1C);
}

/* Blocks until the pending animation load finishes and applies it to the context. */
void SceneLoader_WaitAnimationLoad(SceneLoadContext *arg0) {
    void *sp1C;

    osRecvMesg(&arg0->queues[2].queue /* PORT: was arg0 + 0x90 */, &sp1C, 1);
    PokeIcon_ApplyResourceLoadResult(arg0, sp1C);
}

/* Blocks on the context's image queue (queues[3]) and applies the result with
 * PokeIcon_ApplyResourceLoadResult.
 * No caller in the US build: no C, asm or ROM-table reference (static scan of a382167). */
void SceneLoader_WaitImageLoad(SceneLoadContext *arg0) {
    void *sp1C;

    osRecvMesg(&arg0->queues[3].queue /* PORT: was arg0 + 0xB0 */, &sp1C, 1);
    PokeIcon_ApplyResourceLoadResult(arg0, sp1C);
}

/*
 * Queues resource arg1 for SceneLoadContext arg0 through func_80041FA0, calls SceneLoader_WaitModelLoad on the
 * context, and returns the bank pointer computed afterwards.
 * No caller found in code or data statically.
 */
// PORT: func_80041FA0 is declared in port_types.h
// PORT: SceneLoader_RequestAnimationLoad is declared in port_types.h
// PORT: SceneLoader_WaitModelLoad is declared in port_types.h
// PORT: SceneLoader_WaitAnimationLoad is declared in port_types.h
u8 *func_800429D8(SceneLoadContext *arg0, s32 arg1) { // PORT: a host context pointer (was s32)
    u8 *bank;
    Func80041FA0State state;
    SceneLoadContext *resource;
    s32 format;
    u16 id;

    resource = arg0;
    id = arg1;
    state.word = 0;
    if (!arg0) {} // FAKE
    func_80041FA0(resource, id, state);
    SceneLoader_WaitModelLoad(resource);
    bank = (u8 *)resource->loadedModel;
    if (bank != NULL && bank[4] > 0) {
        format = SceneLoader_GetModelBufferIndex(bank);
        if (format >= 0) {
            SceneLoader_RequestAnimationLoad(resource, format, id, 0);
            SceneLoader_WaitAnimationLoad(resource);
        }
    }
    return bank;
}

/*
 * Stub that ignores arg0 and returns 0. No caller found in code or data statically.
 */
s32 func_80042A64(SceneLoadContext *arg0) { return 0; }

// PORT (from Stadion): a resource table in a ROM fragment is big-endian with 8-byte records {s8 type; s16 id; u32
// address} and a zero type at the end; returns the host-layout copy (pointer-sized address field), allocated from pool.
S1_arg1_func_80019420 *Port_ConvertResourceTable(S1_MemoryBlock *pool, const void *data) {
    const u8 *raw = (const u8 *)data;
    S1_arg1_func_80019420 *out;
    s32 n = 0;
    s32 k;

    while (raw[n * 8] != 0) {
        n++;
    }
    out = MainPool_AllocAligned((S1_MainPoolState *)pool, (n + 1) * sizeof(S1_arg1_func_80019420), 8);
    if (out != NULL) {
        for (k = 0; k <= n; k++) {
            out[k].unk_00 = (s8)raw[k * 8];
            out[k].unk_02 = (s16)((raw[k * 8 + 2] << 8) | raw[k * 8 + 3]);
            out[k].unk_04 = (void *)(uintptr_t)PORT_BE32(*(const u32 *)(raw + k * 8 + 4));
        }
    }
    return out;
}

S1_arg1_func_80019420 *BattleAnim_LoadResourceTable(s32 arg0) {
    void *sp24; // PORT: a pointer (was 32-bit)
    S1_arg1_func_80019420 *sp20;
    S1_MemoryBlock *sp1C;
    sp20 = NULL;
    sp24 = BinArchive_GetFile(D_80126F24, arg0);
    if (sp24 != 0) {
        sp1C = MainPool_AllocState(main_pool_get_available(), 0);
        sp20 = Port_ConvertResourceTable(sp1C, (u8 *)sp24 + 0x20); // PORT: a host-layout copy (was sp24 + 0x20)
        if (sp20 != NULL) {
            Fragment_ProcessGeoLayoutList(sp1C, sp20);
        }
        MainPool_FinalizeAllocation(sp1C);
    }
    return sp20;
}

/* Returns the low nibble of byte 2 of loaded model `arg0` (-1 for NULL): the model buffer it was loaded
 * into. Callers pass it as the animation buffer index (0 or 1) to SceneLoader_RequestAnimationLoad. */
s32 SceneLoader_GetModelBufferIndex(u8 *arg0) { s32 result = -1; if (arg0 != NULL) result = arg0[2] & 0xF; return result; }

