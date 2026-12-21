#include "global.h"
#include "fragment7.h"
#include "port_endian.h" // PORT
#include <stdlib.h>
#include <stdio.h>

// PORT: Mobile Stadium's widget data (the definitions, resources, selection scripts, frames, text and texture records
// of fragment 7's .data) is N64 data: big-endian, with 32-bit pointers. The widget library reads it through the host
// types of fragment4.h, so it is built here from the fragment's image the first time it is asked for: each structure is
// read at its N64 address (Lift_ImageData) and rebuilt with host fields and host pointers, memoized by address. Function
// pointers are mapped to the statically linked functions; styles (bytes only) point at the lifted data as they are.
extern const u8 *Lift_ImageData(u32 addr, u32 len);
extern void *Lift_Resolve(u32 addr);
extern void *Lift_ResolveCode(u32 addr);

enum { F7K_DEFINITION, F7K_RESOURCE, F7K_FRAME, F7K_SELECTION, F7K_TEXTS, F7K_TEXTURES, F7K_LIST, F7K_RECT, F7K_ID, F7K_SETTINGS };

typedef struct {
    u32 addr;
    s32 kind;
    void *host;
} F7Memo;

#define F7_MEMO_SIZE 1024
static F7Memo sMemo[F7_MEMO_SIZE];

static F7Memo *F7Memo_Slot(u32 addr, s32 kind) {
    u32 i = (addr * 2654435761u + (u32)kind * 40503u) % F7_MEMO_SIZE;

    while (sMemo[i].addr != 0 && !(sMemo[i].addr == addr && sMemo[i].kind == kind)) {
        i = (i + 1) % F7_MEMO_SIZE;
    }
    return &sMemo[i];
}

static const u8 *F7_Bytes(u32 addr, u32 len) {
    const u8 *bytes = Lift_ImageData(addr, len);

    if (bytes == NULL) {
        fprintf(stderr, "mobile stadium: no image data at 0x%08X (%u bytes)\n", addr, len);
        abort();
    }
    return bytes;
}

static s16 F7_S16(const u8 *base, u32 off) { return (s16)Port_ReadBE16(base + off); }
static u32 F7_U32(const u8 *base, u32 off) { return Port_ReadBE32(base + off); }

static void *F7_Code(u32 addr) {
    void *fn;

    if (addr == 0) {
        return NULL;
    }
    fn = Lift_ResolveCode(addr);
    if (fn == NULL) {
        fprintf(stderr, "mobile stadium: no host function for 0x%08X\n", addr);
    }
    return fn;
}

static WidgetStyle *F7_Style(u32 addr) {
    return addr != 0 ? (WidgetStyle *)Lift_Resolve(addr) : NULL;
}

static Rect818017A8 F7_Rect818017A8(const u8 *base, u32 off) {
    Rect818017A8 rect;

    rect.x = F7_S16(base, off);
    rect.y = F7_S16(base, off + 2);
    rect.w = F7_S16(base, off + 4);
    rect.h = F7_S16(base, off + 6);
    return rect;
}

static WidgetFrameInsets F7_Insets(const u8 *base, u32 off) {
    WidgetFrameInsets insets;

    insets.left = F7_S16(base, off);
    insets.top = F7_S16(base, off + 2);
    insets.right = F7_S16(base, off + 4);
    insets.bottom = F7_S16(base, off + 6);
    return insets;
}

static void F7_TextureRef(WidgetTextureRef *out, const u8 *base, u32 off) {
    out->archive = F7_S16(base, off);
    out->entry = F7_S16(base, off + 2);
    out->insets = F7_Insets(base, off + 4);
    out->style = F7_Style(F7_U32(base, off + 0xC));
}

static WidgetFrameNineSlicePrefix *F7_Frame(u32 addr) {
    F7Memo *slot;
    const u8 *raw;
    WidgetFrameNineSlicePrefix *frame;
    s32 i;

    if (addr == 0) {
        return NULL;
    }
    slot = F7Memo_Slot(addr, F7K_FRAME);
    if (slot->host != NULL) {
        return slot->host;
    }
    raw = F7_Bytes(addr, 0x50);
    frame = calloc(1, sizeof(*frame));
    F7_TextureRef(&frame->border, raw, 0);
    for (i = 0; i < 4; i++) {
        frame->corners[i].s = F7_S16(raw, 0x10 + i * 8);
        frame->corners[i].t = F7_S16(raw, 0x12 + i * 8);
        frame->corners[i].scale = F7_S16(raw, 0x14 + i * 8);
        frame->corners[i].unk_06 = F7_S16(raw, 0x16 + i * 8);
    }
    F7_TextureRef(&frame->center, raw, 0x30);
    frame->center_s = F7_S16(raw, 0x40);
    frame->center_t = F7_S16(raw, 0x42);
    frame->center_width = F7_S16(raw, 0x44);
    frame->center_height = F7_S16(raw, 0x46);
    frame->clip = F7_Insets(raw, 0x48);
    slot->addr = addr;
    slot->kind = F7K_FRAME;
    slot->host = frame;
    return frame;
}

// A list of 0x20-byte records that ends at archive < 0 (the terminator record is kept).
static u32 F7_RecordCount(u32 addr) {
    u32 count = 0;

    while (F7_S16(F7_Bytes(addr + count * 0x20, 4), 0) >= 0) {
        count++;
    }
    return count + 1;
}

Fragment4TextRecordView *F7Data_Texts(u32 addr) {
    F7Memo *slot;
    Fragment4TextRecordView *list;
    u32 count;
    u32 i;
    s32 k;

    if (addr == 0) {
        return NULL;
    }
    slot = F7Memo_Slot(addr, F7K_TEXTS);
    if (slot->host != NULL) {
        return slot->host;
    }
    count = F7_RecordCount(addr);
    list = calloc(count, sizeof(*list));
    for (i = 0; i < count; i++) {
        const u8 *raw = F7_Bytes(addr + i * 0x20, 0x20);

        list[i].archive = F7_S16(raw, 0);
        list[i].entry = F7_S16(raw, 2);
        list[i].x = F7_S16(raw, 4);
        list[i].y = F7_S16(raw, 6);
        list[i].text_settings.unk_00 = (s32)F7_U32(raw, 8);
        list[i].text_settings.unk_04 = (s8)raw[0xC];
        list[i].text_settings.unk_05 = (s8)raw[0xD];
        list[i].text_settings.unk_06 = (s8)raw[0xE];
        list[i].text_settings.unk_07 = (s8)raw[0xF];
        list[i].blend = (s32)F7_U32(raw, 0x10);
        for (k = 0; k < 3; k++) {
            list[i].styles[k] = F7_Style(F7_U32(raw, 0x14 + k * 4));
        }
    }
    slot->addr = addr;
    slot->kind = F7K_TEXTS;
    slot->host = list;
    return list;
}

WidgetTextureRecord *F7Data_Textures(u32 addr) {
    F7Memo *slot;
    WidgetTextureRecord *list;
    u32 count;
    u32 i;
    s32 k;

    if (addr == 0) {
        return NULL;
    }
    slot = F7Memo_Slot(addr, F7K_TEXTURES);
    if (slot->host != NULL) {
        return slot->host;
    }
    count = F7_RecordCount(addr);
    list = calloc(count, sizeof(*list));
    for (i = 0; i < count; i++) {
        const u8 *raw = F7_Bytes(addr + i * 0x20, 0x20);

        list[i].archive = F7_S16(raw, 0);
        list[i].entry = F7_S16(raw, 2);
        list[i].dest = F7_Rect818017A8(raw, 4);
        list[i].source = F7_Rect818017A8(raw, 0xC);
        for (k = 0; k < 3; k++) {
            list[i].styles[k] = F7_Style(F7_U32(raw, 0x14 + k * 4));
        }
    }
    slot->addr = addr;
    slot->kind = F7K_TEXTURES;
    slot->host = list;
    return list;
}

WidgetSelectionScript *F7Data_Selection(u32 addr) {
    F7Memo *slot;
    const u8 *raw;
    WidgetSelectionScript *script;
    WidgetSelectionNode *nodes;
    u32 nodesAddr;
    u32 i;
    s32 k;

    if (addr == 0) {
        return NULL;
    }
    slot = F7Memo_Slot(addr, F7K_SELECTION);
    if (slot->host != NULL) {
        return slot->host;
    }
    raw = F7_Bytes(addr, 0x18);
    script = calloc(1, sizeof(*script));
    slot->addr = addr;
    slot->kind = F7K_SELECTION;
    slot->host = script;
    nodesAddr = F7_U32(raw, 0);
    script->count = raw[4];
    script->initial = raw[5];
    script->valueOffset = (s32)F7_U32(raw, 8);
    script->maskOffset = (s32)F7_U32(raw, 0xC);
    script->flags = F7_U32(raw, 0x10);
    script->callback = F7_Code(F7_U32(raw, 0x14));
    nodes = calloc(script->count + 1, sizeof(*nodes));
    for (i = 0; i < script->count; i++) {
        const u8 *node = F7_Bytes(nodesAddr + i * 0x18, 0x18);

        nodes[i].unk_00 = node[0];
        for (k = 0; k < 4; k++) {
            nodes[i].neighbors[k] = node[1 + k];
        }
        nodes[i].unk_05 = node[5];
        nodes[i].rect = F7_Rect818017A8(node, 6);
        nodes[i].texts = F7Data_Texts(F7_U32(node, 0x10));
        nodes[i].textures = F7Data_Textures(F7_U32(node, 0x14));
    }
    script->nodes = nodesAddr != 0 ? nodes : NULL; // a script without nodes (a panel with no selection) stays NULL
    return script;
}

static void F7_Resource(Fragment4ResourceView *out, const u8 *raw) {
    out->activate = F7_Code(F7_U32(raw, 0));
    out->update = F7_Code(F7_U32(raw, 4));
    out->draw = F7_Code(F7_U32(raw, 8));
    out->bounds = F7_Code(F7_U32(raw, 0xC));
    out->rect = F7_Rect818017A8(raw, 0x10);
    out->comparison_key = (s32)F7_U32(raw, 0x18);
    out->unk_1C = F7_Frame(F7_U32(raw, 0x1C));
    out->unk_20 = F7Data_Selection(F7_U32(raw, 0x20));
    out->unk_24 = F7Data_Texts(F7_U32(raw, 0x24));
    out->unk_28 = F7Data_Textures(F7_U32(raw, 0x28));
}

static Fragment4ResourceView *F7_VariantResource(u32 addr) {
    F7Memo *slot;
    Fragment4ResourceView *resource;

    slot = F7Memo_Slot(addr, F7K_RESOURCE);
    if (slot->host != NULL) {
        return slot->host;
    }
    resource = calloc(1, sizeof(*resource));
    slot->addr = addr;
    slot->kind = F7K_RESOURCE;
    slot->host = resource;
    F7_Resource(resource, F7_Bytes(addr, 0x2C));
    if (addr == 0x8300DE94) {
        // PORT: Battle Data's "Crystal version / N64 Game Pak" box also explains how Showdown replays get to the N64
        // Game Pak (fragment7_BA250.c)
        resource->draw = Fragment7_DrawBattleDataSources;
    }
    if (addr == 0x8300E520) {
        // PORT: How to play's topic list also says, in a box below it, that the pages are an archive (fragment7_BA250.c)
        resource->draw = Fragment7_DrawHowToPlayList;
    }
    return resource;
}

Fragment4DefinitionView *F7Data_Definition(u32 addr) {
    F7Memo *slot;
    const u8 *raw;
    Fragment4DefinitionView *definition;
    u32 variants;
    u32 count;

    if (addr == 0) {
        return NULL;
    }
    slot = F7Memo_Slot(addr, F7K_DEFINITION);
    if (slot->host != NULL) {
        return slot->host;
    }
    raw = F7_Bytes(addr, 0x34);
    definition = calloc(1, sizeof(*definition));
    slot->addr = addr;
    slot->kind = F7K_DEFINITION;
    slot->host = definition;
    definition->initialize = F7_Code(F7_U32(raw, 0));
    F7_Resource(&definition->resources, raw + 4);
    variants = F7_U32(raw, 0x30);
    if (variants != 0) {
        WidgetVariant *list;

        count = 0;
        while (F7_S16(F7_Bytes(variants + count * 8, 8), 0) >= 0) {
            count++;
        }
        list = calloc(count + 1, sizeof(*list));
        for (u32 i = 0; i < count; i++) {
            const u8 *entry = F7_Bytes(variants + i * 8, 8);

            list[i].id = F7_S16(entry, 0);
            list[i].resource = F7_VariantResource(F7_U32(entry, 4));
        }
        list[count].id = -1;
        definition->variants = list;
    }
    return definition;
}

// The N64 index of a definition in the array that starts at base (0x34 bytes each).
s32 F7Data_DefinitionIndex(const void *definition, u32 base) {
    s32 i;

    for (i = 0; i < F7_MEMO_SIZE; i++) {
        if (sMemo[i].addr != 0 && sMemo[i].kind == F7K_DEFINITION && sMemo[i].host == definition) {
            return (s32)(sMemo[i].addr - base) / 0x34;
        }
    }
    return -1;
}

// A NULL-terminated list of definitions (the N64's pointer array at addr).
Fragment4DefinitionView **F7Data_DefinitionList(u32 addr, u32 count) {
    F7Memo *slot = F7Memo_Slot(addr, F7K_LIST);
    Fragment4DefinitionView **list;
    u32 i;

    if (slot->host != NULL) {
        return slot->host;
    }
    list = calloc(count + 1, sizeof(*list));
    for (i = 0; i < count; i++) {
        list[i] = F7Data_Definition(F7_U32(F7_Bytes(addr + i * 4, 4), 0));
    }
    slot->addr = addr;
    slot->kind = F7K_LIST;
    slot->host = list;
    return list;
}

// Small N64 values as host copies that stay valid: a rect (4 s16), an (archive, entry) id (2 s16), and a text
// settings record (an s32 and four s8).
const Rect818017A8 *F7Data_Rect(u32 addr) {
    F7Memo *slot = F7Memo_Slot(addr, F7K_RECT);

    if (slot->host == NULL) {
        Rect818017A8 *rect = calloc(1, sizeof(*rect));

        *rect = F7_Rect818017A8(F7_Bytes(addr, 8), 0);
        slot->addr = addr;
        slot->kind = F7K_RECT;
        slot->host = rect;
    }
    return slot->host;
}

const s16 *F7Data_Id(u32 addr) {
    F7Memo *slot = F7Memo_Slot(addr, F7K_ID);

    if (slot->host == NULL) {
        const u8 *raw = F7_Bytes(addr, 4);
        s16 *id = calloc(2, sizeof(*id));

        id[0] = F7_S16(raw, 0);
        id[1] = F7_S16(raw, 2);
        slot->addr = addr;
        slot->kind = F7K_ID;
        slot->host = id;
    }
    return slot->host;
}

const WidgetTextSettings *F7Data_TextSettings(u32 addr) {
    F7Memo *slot = F7Memo_Slot(addr, F7K_SETTINGS);

    if (slot->host == NULL) {
        const u8 *raw = F7_Bytes(addr, 8);
        WidgetTextSettings *settings = calloc(1, sizeof(*settings));

        settings->unk_00 = (s32)F7_U32(raw, 0);
        settings->unk_04 = (s8)raw[4];
        settings->unk_05 = (s8)raw[5];
        settings->unk_06 = (s8)raw[6];
        settings->unk_07 = (s8)raw[7];
        slot->addr = addr;
        slot->kind = F7K_SETTINGS;
        slot->host = settings;
    }
    return slot->host;
}
