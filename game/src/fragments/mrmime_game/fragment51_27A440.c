#include "global.h"
#include "fragment51.h"
#include "36300.h"
#include "3EA20.h"
#include "3FBE0.h"


// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
extern s32 ModelAnim_SetAnimation(S1_unk_D_86002F58_004_000 *object, s32 animation); // PORT: as defined in src/3FBE0.c
#include "fragment64_shared.h"
extern s32 func_8003F210(void *, s32);
void func_86304620(void) {
    if (*(s32 *)D_863075D8 == 2) {
        ModelAnim_SetSpeed(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 0x20000);
        // FAKE: the comma expression only reorders the loads to match.
        if (((MinigameModelSlot *)D_87F119DC)->model.unk_040.unk_00 == (0, D_8630745D)) {
            if (Math_NextLcg() % 6 == 0) {
                Math_NextLcg();
                ModelRenderer_ClearDisplayObject((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00);
                Model_InitDisplayObject(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 0, -1,
                              MM_HOST->playerResources[((MinigameModelSlot *)D_87F119DC)->dataIndex][D_8630745E]);
                ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), D_8630745F);
            }
        }
    }
}

/* mkdraft:func_8630470C begin */
// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
extern s32 ModelAnim_SetAnimation(S1_unk_D_86002F58_004_000 *object, s32 animation); // PORT: as defined in src/3FBE0.c
extern s32 func_87F06430(void *, s32);


void func_8630470C(void) {
    // FAKE: these two pointer locals only force the D_8630745D/D_8630745C loads back
    // into the loop body; using the globals directly scores 2221.
    u8 *D_8630745D_ptr = &D_8630745D;
    u8 *D_8630745C_ptr = &D_8630745C;
    s32 slot;
    MinigameModelSlot *node;
    S1_unk_D_86002F58_004_000 *anim;

    for (slot = 0; slot != 4; slot++) {
        node = func_87F025B8(&MM_HOST->pool88DC, func_86304620);
        anim = &node->model;
        ModelRenderer_ClearDisplayObject(anim);
        Model_InitDisplayObject((u8 *)anim, 0, -1, MM_HOST->playerResources[slot][*D_8630745C_ptr]);
        ModelAnim_SetAnimation(anim, *D_8630745D_ptr);
        ModelAnim_SetFrame((u8 *)anim, (s16) (Math_NextLcg() % 41));
        ModelAnim_SetSpeed((u8 *)anim, 0x17FFE);
        func_87F06430(&node->model.unk_024, slot);
        node->dataIndex = slot;
        node->model.unk_030.z = 0.1f;
        node->model.unk_030.y = 0.1f;
        node->model.unk_030.x = 0.1f;
        node->model.unk_024.y = node->model.unk_024.y - 30.0f;
    }
}
/* mkdraft:func_8630470C end */

// PORT: func_87F02684 is declared in port_types.h
// PORT: func_87F0277C is declared in port_types.h
void func_8630487C(void) {
    func_87F02684(&MM_HOST->pool88DC);
}

void func_863048A8(void) {
    func_87F0277C(&MM_HOST->pool88DC);
}


// PORT: func_87F0252C is declared in port_types.h
void func_863048D4(void) {
    func_87F0252C(D_87F15B70, &MM_HOST->pool88DC, MM_HOST->pool88DCSlots, 4);
}
