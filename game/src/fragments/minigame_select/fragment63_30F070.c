#include "global.h"
#include "fragment63.h"
#include "3280.h"
#include "3D630.h"
#include "3FBE0.h"
#include "3A00.h"
#include "40600.h"
#include "4CC20.h"
#include "geo.h"
#include "fragment64_shared.h"


extern void func_87F0B4AC(void *, f32 *, f32 *, s16 *);
extern void func_87F0B1A4(u8 *, f32 *, f32, f32, f32, s32, s32);
extern void func_87F0B2F4(u8 *, s16 *, f32, f32, f32, s32, s32);
extern void func_87F0B24C(u8 *, f32 *, f32, f32, f32, s32, s32);
extern s32 func_87F0AFD0(u8 *, f32 *, f32 *, s16 *);
extern void GeoRender_ApplyMaterialState();
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script); // PORT: as defined in game/src/40600.c

// PORT: the card a slot shows (slot model.unk_000.unk_14 -> render data -> data; N64 slot 0x38, then 0xC)
#define CARD(slot) ((MinigameResultCard *)((MinigameRenderData *)(slot)->model.unk_000.unk_14)->data)

void func_87E0B700(void) {
    MinigameModelSlot *state = D_87F119DC;
    func_87F0B4AC(CARD(state)->motion, &state->model.unk_024.x, &state->model.unk_030.x, &state->model.unk_01E.x);
}

void func_87E0B73C(s32 arg0, s32 arg1) {
    MinigameRenderData *context;

    if (arg0 == 5) {
        gDPPipeSync(D_800D0510++);
        gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF238);
        context = (MinigameRenderData *)D_8009491C->unk_000.unk_14; // PORT: typed
        gSPSegment(D_800D0510++, 0xF, context->image->img_p);
        gSPDisplayList(D_800D0510++, context->displayList);
        GeoRender_ApplyMaterialState();
    }
}

void func_87E0B7F4(void) {
    ResourceManager_LoadTextureFile(0x15E);
    ResourceManager_LoadTextureFile(0x15F);
    ResourceManager_LoadTextureFile(0x160);
    ResourceManager_LoadTextureFile(0x162);
    ResourceManager_LoadTextureFile(0x163);
}

void func_87E0B834(MinigameResultCards *arg0) {
    void *temp = MainPool_AllocState(main_pool_get_available(), 0); // PORT: a pool (was s32)
    arg0->geo = process_geo_layout(temp, D_87E1A2C0);
    MainPool_FinalizeAllocation(temp);
}

void func_87E0B884(MinigameResultCards *arg0) {
    MinigameResultCard *base;
    MinigameModelSlot *node;
    s32 i;

    base = main_pool_alloc(6 * sizeof(MinigameResultCard), 0); // PORT: host size (was 936)
    func_87F0ADE0(&arg0->panel, 6);
    for (i = 0; i < 6; i++) {
        node = func_87F0AEC0(&arg0->panel, func_87E0B700, 0x0F000000, 124, 28, func_87E0C6CC, &base[i]);
        if (node != NULL) {
            ModelRenderer_ClearDisplayObject(&node->model);
            Model_InitDisplayObject(&node->model, 0, -1, arg0->geo);
            // D_87E1A3B4 holds six rows of three floats
            node->model.unk_024.x = ((f32 (*)[3])D_87E1A3B4)[i][0];
            node->model.unk_024.y = ((f32 (*)[3])D_87E1A3B4)[i][1];
            node->model.unk_024.z = ((f32 (*)[3])D_87E1A3B4)[i][2];
            node->model.unk_01E.y = (i < 3) ? -0x4000 : 0x4000;
            func_87F0AFD0(base[i].motion, &node->model.unk_024.x, &node->model.unk_030.x, &node->model.unk_01E.x);
            node->model.unk_000.unk_01 &= ~1;
        }
    }
}

void func_87E0B9F0(MinigameResultCards *arg0) {
    s32 i;
    MinigameResultCard *card;

    for (i = 0; i < 6; i++) {
        card = arg0->panel.data[i].data;
        card->row = arg0->table + i * 3;
        card->label = ResourceManager_GetTexture(0x162, i);
        switch ((s8)card->row[1]) {
        case 0:
            card->frame = ResourceManager_GetTexture(0x15E, 1);
            card->badge = NULL;
            break;
        case 1:
            card->frame = ResourceManager_GetTexture(0x15E, 0);
            card->badge = ResourceManager_GetTexture(0x15F, 0);
            break;
        case 2:
            card->frame = ResourceManager_GetTexture(0x15E, 2);
            card->badge = ResourceManager_GetTexture(0x15F, 1);
            break;
        }
        switch ((s8)card->row[2]) {
        case 0:
            card->mark = ResourceManager_GetTexture(0x163, 0);
            break;
        case 1:
            card->mark = ResourceManager_GetTexture(0x163, 1);
            break;
        }
    }
}

// Picks the result comment from the four players' scores (session 0x2190 + i * 0x18).
void func_87E0BB5C(MinigameResultCards *arg0) {
    f32 ratio;
    s32 i;
    s32 arr[4];
    s32 j;
    s32 tmp;
    s32 count;
    u8 *session = arg0->session;

    for (i = 0; i < 4; i++) {
        arr[i] = *(s32 *)(session + 0x2190 + i * 0x18);
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 3 - i; j++) {
            if (arr[j] < arr[j + 1]) {
                tmp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = tmp;
            }
        }
    }
    if (*(u8 *)(session + 0x21F6) >= 2) {
        arg0->table = D_87E1A358;
        arg0->messageId = 0x10;
    } else if ((ratio = (f32)(arr[0] - arr[1]) / (f32)*(s32 *)(session + 0x2188)) >= 0.4f) {
        arg0->table = D_87E1A330;
        arg0->messageId = 0xE;
    } else {
        count = 0;
        tmp = func_87E07F4C(session);
        for (i = 0; i < 4; i++) {
            if (arr[i] == tmp) {
                count++;
            }
        }
        if (tmp > 0 && count >= 3) {
            arg0->table = D_87E1A344;
            arg0->messageId = 0xF;
        } else if ((ratio = (f32)arr[0] / (f32)*(s32 *)(session + 0x2188)) <= 0.3f) {
            arg0->table = D_87E1A2F4;
            arg0->messageId = 0xB;
        } else if (ratio <= 0.6f) {
            arg0->table = D_87E1A308;
            arg0->messageId = 0xC;
        } else {
            arg0->table = D_87E1A31C;
            arg0->messageId = 0xD;
        }
    }
    func_87E0B9F0(arg0);
}

void func_87E0BE28(MinigameResultCards *arg0) {
    func_87F02684(&arg0->panel.pool);
}

void func_87E0BE48(MinigameResultCards *arg0) {
    MinigameModelSlot *node;

    for (node = arg0->panel.pool.head; node != NULL; node = node->next) {
        node->model.unk_000.unk_01 &= ~1;
    }
}

// Returns 1 once no card is moving.
s32 func_87E0BE78(MinigameResultCards *arg0) {
    MinigameModelSlot *node;
    s32 result = 1;

    for (node = arg0->panel.pool.head; node != NULL; node = node->next) {
        if (*(s32 *)(CARD(node)->motion + 0x84) != 0) {
            result = 0;
        }
    }
    return result;
}

// Animate each of the six layout nodes along its entry in D_87E1A36C:
// translate to the stored position, zero its rotation, and set its scale to
// 1.0, staggering the tween duration by five frames every third node.
void func_87E0BEB4(MinigameResultCards *arg0) {
    MinigameModelSlot *node;
    u8 *motion;
    s32 i;
    s32 duration;

    i = 0;
    for (node = arg0->panel.pool.head; node != NULL; node = node->next, i++) {
        motion = CARD(node)->motion;
        duration = (i % 3) * 5 + 5;
        func_87F0B1A4(motion, &node->model.unk_024.x, D_87E1A36C[i][0], D_87E1A36C[i][1], D_87E1A36C[i][2], duration, 0x5000);
        func_87F0B2F4(motion, &node->model.unk_01E.x, 0.0f, 0.0f, 0.0f, duration, 0);
        func_87F0B24C(motion, &node->model.unk_030.x, 1.0f, 1.0f, 1.0f, duration, 0);
    }
}

void func_87E0BFFC(MinigameResultCards *arg0, s32 sel, s32 mode) {
    MinigameModelSlot *node;
    u8 *motion;
    s32 i;
    f32 *p;
    f32 rot;
    s32 dur;

    i = 0;
    for (node = arg0->panel.pool.head; node != NULL; node = node->next, i++) {
        motion = CARD(node)->motion;
        if (i == sel) {
            switch (mode) {
            case 1:
                func_87F0B1A4(motion, &node->model.unk_024.x, 0, 20.0f, 150.0f, 12, 0x5000);
                func_87F0B2F4(motion, &node->model.unk_01E.x, 0.0f, 0.0f, 360.0f, 12, 0x8000);
                break;
            default:
                func_87F0B1A4(motion, &node->model.unk_024.x, -32.0f, -32.0f, 0.0f, 15, 0x2000);
                func_87F0B2F4(motion, &node->model.unk_01E.x, 0.0f, 0.0f, 0.0f, 15, 0);
                func_87F0B24C(motion, &node->model.unk_030.x, 0.7432432175f, 0.7432432175f, 0.7432432175f, 15, 0);
                break;
            }
        } else {
            p = D_87E1A3B4 + i * 3;
            if (i < 3) {
                rot = -90.0f;
            } else {
                rot = 90.0f;
            }
            dur = (i % 3) * 5 + 5;
            func_87F0B1A4(motion, &node->model.unk_024.x, p[0], p[1], p[2], dur, 0x2000);
            func_87F0B2F4(motion, &node->model.unk_01E.x, 0.0f, rot, 0.0f, dur, 0);
        }
    }
}

void func_87E0C290(MinigameResultCards *arg0, s32 selected) {
    MinigameModelSlot *node;
    s32 i;
    u8 *motion;

    i = 0;
    for (node = arg0->panel.pool.head; node != NULL; node = node->next) {
        motion = CARD(node)->motion;
        if (i == selected) {
            func_87F0B1A4(motion, &node->model.unk_024.x, node->model.unk_024.x - 160.0f, node->model.unk_024.y,
                          node->model.unk_024.z + 200.0f, 15, 0x2000);
            func_87F0B2F4(motion, &node->model.unk_01E.x, 0.0f, -90.0f, 0.0f, 15, 0);
        }
        i++;
    }
}

void func_87E0C390(MinigameResultCards *arg0) {
    f32 *row = D_87E1A3B4;
    MinigameModelSlot *node;

    for (node = arg0->panel.pool.head; node != NULL; node = node->next, row += 3) {
        node->model.unk_000.unk_01 |= 1;
        node->model.unk_024.x = row[0];
        node->model.unk_024.y = row[1];
        node->model.unk_024.z = row[2];
    }
    func_87E0BB5C(arg0); // PORT: the K&R call passed arg0 on in $a0
}

void func_87E0C3F8(MinigameResultCards *arg0) {
    f32 *row = D_87E1A3B4;
    MinigameModelSlot *node;

    for (node = arg0->panel.pool.head; node != NULL; node = node->next, row += 3) {
        node->model.unk_024.x = row[0];
        node->model.unk_024.y = row[1];
        node->model.unk_024.z = row[2];
    }
    func_87E0BEB4(arg0); // PORT: the K&R call passed arg0 on in $a0
}

void func_87E0C454(MinigameResultCards *arg0, s32 arg1) {
    MinigameModelSlot *node;

    for (node = arg0->panel.pool.head; node != NULL; node = node->next) {
        node->model.unk_024.x = 0.0f;
        node->model.unk_024.y = 240.0f;
        node->model.unk_024.z = 200.0f;
        node->model.unk_01E.z = -1; // (N64 slot 0x46)
    }
    func_87E0BFFC(arg0, arg1, 0);
}

void func_87E0C4B4(MinigameResultCards *arg0) {
    MinigameModelSlot *node;

    for (node = arg0->panel.pool.head; node != NULL; node = node->next) {
        func_87F0B1A4(CARD(node)->motion, &node->model.unk_024.x, node->model.unk_024.x - 160.0f,
                      node->model.unk_024.y, 300.0f, 15, 0x2000);
        func_87F0B2F4(CARD(node)->motion, &node->model.unk_01E.x, 0.0f, -90.0f, 0.0f, 15, 0);
    }
}

void func_87E0C590(MinigameResultCards *arg0, s32 arg1) {
    func_87E0BB5C(arg0); // PORT: the K&R call passed arg0 on in $a0
    func_87E0BFFC(arg0, arg1, 1);
}

void WidgetTree_RunMessagePanelSilent_fragment63(MinigameResultCards *arg0, s32 arg1) {
    func_87E0BFFC(arg0, arg1, 0);
}

void func_87E0C5E4(MinigameResultCards *arg0) {
    func_87E0BFFC(arg0, -1, 0);
}

void func_87E0C608(MinigameResultCards *arg0, s32 arg1) {
    func_87E0C290(arg0, arg1);
}

void func_87E0C628(MinigameResultCards *arg0, u8 *session) {
    arg0->session = session;
    arg0->phase = 1;
    func_87E0B7F4();
    func_87E0B834(arg0);
    func_87E0B884(arg0);
}

// PORT: func_87F0277C is declared in port_types.h
s32 func_87E0C664(MinigameResultCards *arg0) {
    s32 result = 1;

    if (func_87E0BE78(arg0) != 0) {
        arg0->phase = 1;
    } else {
        arg0->phase = 0;
    }
    if ((arg0->phase != 0) && (arg0->phase == 1)) {
        result = 0;
    }
    func_87F0277C(&arg0->panel.pool);
    return result;
}

extern void GfxImage_FillRectangle(Gfx **, s32, s32, s32, s32, s32);

void func_87E0C6CC(MinigameRenderData *arg0) {
    MinigameResultCard *card = arg0->data;
    s32 sp30;
    void *dot;
    s32 var_s0;

    GfxImage_FillRectangle(&D_800D0510, 0, 0, 0x7C, 0x1C, 0xFFFE);
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetTextureFilter(D_800D0510++, G_TF_POINT);
    gDPSetRenderMode(D_800D0510++, 0x0F0A7008, 0);
    gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF279);
    Texture_Draw(0, 0, card->frame, 0, 0);
    gDPPipeSync(D_800D0510++);
    gDPSetRenderMode(D_800D0510++, 0x00504340, 0);
    Texture_Draw(5, 4, card->label, 0, 0);
    Texture_Draw(0x61, 2, card->mark, 0, 0);
    if ((s8)card->row[1] == 0) {
        sp30 = 0x2E;
    } else {
        sp30 = 0x40;
        Texture_Draw(0x1E, 3, card->badge, 0, 0);
    }
    dot = ResourceManager_GetTexture(0x160, 0);
    for (var_s0 = (s8)card->row[0] - 1; var_s0 >= 0; var_s0--) {
        Texture_Draw(sp30 + var_s0 * 7, 4, dot, 0, 0);
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
}

void func_87E0C8DC(MinigameResultCards *arg0) {
    func_87F0AF4C(&arg0->panel);
}
