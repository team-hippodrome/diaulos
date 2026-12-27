#include "global.h"
#include "fragment52.h"
#include "fragments/minigame_actor_framework/fragment48.h"
#include "fragments/minigame_shared_library/fragment64.h"
#include "36300.h"
#include "3EA20.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void* Vec3f_Normalize(void*);
void Model_InitDisplayObject(u8*, s16, s16, void*);
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h



/* mkdraft:func_86406EF0 begin */
extern void ModelAnim_SetAnimation(void *, s32);
#include "fragment64_shared.h"
extern void func_8003F210(void *, s32);
extern void Audio_PlaySoundForPlayer(s32, u8, void *);


extern s32 ModelAnim_HasCrossedFrame(u8 *, s16); // PORT: called undeclared by the decomp (IDO declares it implicitly)
void func_86406EF0(void) {
    u8 *node;

    node = ((MinigameModelSlot *)D_87F119DC)->data;
    switch (D_86416C00->state) {
    case 1:
        break;
    case 2:
        if (((MinigameModelSlot *)D_87F119DC)->model.unk_040.unk_00 != 1) {
            ModelAnim_SetAnimation(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 1);
            ModelAnim_SetFrame(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), (s16)(Math_NextLcg() % 7U));
        }
        *(f32 *)(node + 0x18) += 3.5f;
        ((MinigameModelSlot *)D_87F119DC)->model.unk_024.x += ((MinigameModelSlot *)D_87F119DC)->unk_10.x * *(f32 *)(node + 0x18);
        ((MinigameModelSlot *)D_87F119DC)->model.unk_024.y += ((MinigameModelSlot *)D_87F119DC)->unk_10.y * *(f32 *)(node + 0x18);
        ((MinigameModelSlot *)D_87F119DC)->model.unk_024.z += ((MinigameModelSlot *)D_87F119DC)->unk_10.z * *(f32 *)(node + 0x18);
        if (ModelAnim_HasCrossedFrame(((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_000.unk_00), 1) != 0) {
            func_87C03B60((u8 *)D_86416C00->matrix, ((u8 *)&((MinigameModelSlot *)D_87F119DC)->model.unk_024.x), node + 0x58);
            Audio_PlaySoundForPlayer(0x5F00, *(u8 *)(node + 3), node + 0x58);
        }
        break;
    }
}
/* mkdraft:func_86406EF0 end */

// PORT: func_87F026E8 is declared in port_types.h
void func_86407034(void) {
    MinigameModelSlot *entry = D_86416C00->pool0.head;

    if (entry != NULL) {
        do {
            func_87F026E8(&D_86416C00->pool0, entry);
            entry = entry->next;
        } while (entry != NULL);
    }
}

// PORT: func_87F025B8 is declared in port_types.h
void func_8640708C(void) {
    s32 i;
    MinigameModelSlot *node;
    u8 *rec;

    for (i = 0; i < D_86416C00->pool0.count; i++) {
        node = func_87F025B8(&D_86416C00->pool0, func_86406EF0);
        if (node != NULL) {
            ModelRenderer_ClearDisplayObject(&node->model);
            Model_InitDisplayObject((u8 *)&node->model, 0, -1, D_86416C00->tintA[i]);
            ModelAnim_SetAnimation(&node->model, 0);
            ModelAnim_SetFrame((u8 *)&node->model, (s16)(Math_NextLcg() & 0xF));
            rec = D_86416C00->records[i];
            node->data = rec;
            func_87F06430(&node->model.unk_024, i);
            node->model.unk_030.z = 0.04f;
            node->model.unk_030.y = 0.04f;
            node->model.unk_030.x = 0.04f;
            node->model.unk_024.y -= 17.0f;
            node->model.unk_01E.x = 0x71C;
            node->unk_10.x = 0.0f - D_80088014 / D_80089014 * 1000.0f * 1.3333334f * -0.465625f;
            node->unk_10.y = -100.0f - node->model.unk_024.y;
            node->unk_10.z = 1000.0f - node->model.unk_024.z;
            Vec3f_Normalize(&node->unk_10);
            *(f32 *)(rec + 0x18) = 0.0f;
        }
    }
}
