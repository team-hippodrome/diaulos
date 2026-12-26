#include "global.h"
#include "fragment26.h"


extern void ModelRenderer_UpdateModel(void);
extern Gfx *ModelRenderer_Draw(Gfx *);
#define Func810059D0_LoadTextureBlock(pkt, timg) { \
    gDPSetTextureImage((pkt), G_IM_FMT_IA, G_IM_SIZ_16b, 1, (timg)); \
    gDPSetTile((pkt), G_IM_FMT_IA, G_IM_SIZ_16b, 0, 0, G_TX_LOADTILE, 0, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD); \
    gDPLoadSync((pkt)); \
    gDPLoadBlock((pkt), G_TX_LOADTILE, 0, 0, 0x3FF, 0x200); \
    gDPPipeSync((pkt)); \
    gDPSetTile((pkt), G_IM_FMT_IA, G_IM_SIZ_8b, 4, 0, G_TX_RENDERTILE, 0, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD); \
    gDPSetTileSize((pkt), G_TX_RENDERTILE, 0, 0, 0x7C, 0xFC); \
}
Gfx *DisplayList_BuildAnimatedModelTexture(Gfx *gfx, DisplayListAddresses26 *addresses, s32 index) {
    Func810059D0_LoadTextureBlock(gfx++, addresses->textures[index]);
    ModelRenderer_UpdateModel();
    gfx = ModelRenderer_Draw(gfx);
    gSPSetGeometryMode(gfx++, 0x00020000);
    gSPEndDisplayList(gfx++);
    return gfx;
}

// PORT: D_8009491C and D_80094904 are declared in 229E0.h, Gfx_AllocDisplayList in port_types.h
extern void *ModelAnim_GetAnimatedModelState(void *);
/**
 * Geo callback for the animated flame textures (Charmander's line, Magmar, Moltres, ...): when the current part's model
 * has a flame header (ModelAnim_GetAnimatedModelState), builds DisplayList_BuildAnimatedModelTexture with frame D_80094904 % 8.
 */
void func_81005AC0(s32 phase, DisplayListState26 *state) {
    Gfx *gfx;
    DisplayListAddresses26 addresses;
    u16 index;
    if (phase == 2) {
        if (ModelAnim_GetAnimatedModelState(D_8009491C) != NULL) {
            index = D_80094904;
            addresses = Port_PdlAddresses(state->addresses); // PORT: N64 address list in the model data
            gfx = (Gfx *)Gfx_AllocDisplayList(40 * sizeof(Gfx)); // PORT: 40 commands (was 320 N64 bytes)
            state->gfx = gfx;
            DisplayList_BuildAnimatedModelTexture(gfx, &addresses, index % 8);
        }
    }
}
