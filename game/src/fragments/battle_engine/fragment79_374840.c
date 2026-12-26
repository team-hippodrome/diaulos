#include "global.h"
#include "fragment79.h"
#include "geo.h"


intptr_t BattleAnim_GetDisplayObjectParticle(u8 *arg0) { // PORT: unk_000.unk_14 is pointer-sized (the shape's particle)
    return ((S1_unk_D_86002F58_004_000 *)arg0)->unk_000.unk_14;
}

// PORT: D_8009491C is declared in a header
extern GfxImage *BattleActor_GetThumbnailImage(ActivePokemon *arg0); // PORT: as defined in src/fragments/battle_engine/fragment79_38D510.c
Gfx *BattleAnim_LoadOwnerPortraitTexture(Gfx *gfx, s32 frame) {
    u8 *tex = (u8 *)BattleActor_GetThumbnailImage(((BattleParticle *)BattleAnim_GetDisplayObjectParticle(D_8009491C))->owner) /* PORT: typed */;
    u32 width = *(u16 *)(tex + 4);
    u32 height = *(u16 *)(tex + 6);

    gDPLoadTextureTile(gfx++, *(u16 **)(tex + 8) + frame * width * height, G_IM_FMT_RGBA, G_IM_SIZ_16b, width,
                       height, 0, 0, width - 1, height - 1, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                       G_TX_NOLOD, G_TX_NOLOD);
    return gfx;
}

extern Gfx *BattleAnim_LoadOwnerPortraitTexture(Gfx *, s32);
void BattleAnim_OwnerPortraitGeoCallback(s32 arg0, S1_GraphNode *arg1) {
    if (arg0 == 5) {
        D_800D0510 = BattleAnim_LoadOwnerPortraitTexture(D_800D0510, ((S1_unk_D_86002F58_004_000 *)arg1)->unk_000.unk_14); // PORT: typed
    }
}
