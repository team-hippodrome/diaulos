#include "229E0.h"
#include "3FBE0.h"
#include "4C2E0.h"
#include "615D0.h"
#include "C180.h"
#include "enhancements/hue_choice.h" // PORT: hue choice hook
#include "enhancements/gags.h" // PORT: the gags (joke enhancements, off by default)


void ModelRenderer_InitDisplayRoots(void) {
    GeoNode_CreateContainer(0, D_80126420);
    GeoNode_CreateContainer(0, &D_80126438);
}

// PORT: the model object is a host pointer (was s32); field accesses typed
void ModelRenderer_AttachDisplayObject(S1_unk_D_86002F58_004_000 *arg0) {
    ModelRenderer_AttachDisplayObjectTo(arg0, D_80126420);
}

void ModelRenderer_AttachDisplayObjectTo(S1_unk_D_86002F58_004_000 *arg0, void *arg1) {
    GeoNode_CreateModelPart(NULL, arg0, -1, &D_800948D0, &D_800948DC, &D_800948E4);
    GraphNode_AppendChild(arg1, arg0);
    arg0->unk_000.unk_01 &= ~1;
}

void ModelRenderer_AttachSecondaryDisplayObject(void *arg0) {
    GeoNode_CreateModelPart(NULL, arg0, 0, &D_800948D0, &D_800948DC, &D_800948E4);
    GraphNode_AppendChild(&D_80126438, arg0);
    ((S1_unk_D_86002F58_004_000 *)arg0)->unk_000.unk_01 &= ~1; // PORT: typed (was a raw +1 byte)
}

void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data) {
    GraphNode_AppendChild(node, data);
    MtxF_Identity((f32 *)&((S1_unk_D_86002F58_004_000 *)node)->unk_060.mf);
    ((S1_unk_D_86002F58_004_000 *)node)->animType = animation;
    ((S1_unk_D_86002F58_004_000 *)node)->modelId = model;
    ((S1_unk_D_86002F58_004_000 *)node)->materialAlpha = 0xFF;
    ((S1_unk_D_86002F58_004_000 *)node)->textureMode = 0;
    ((S1_unk_D_86002F58_004_000 *)node)->unk_000.unk_01 |= 1;
    ((S1_unk_D_86002F58_004_000 *)node)->unk_000.unk_02 &= ~4;
    ((S1_unk_D_86002F58_004_000 *)node)->unk_000.unk_02 |= 0x20;
    ((S1_unk_D_86002F58_004_000 *)node)->unk_000.unk_02 |= 0x40;
    ((S1_unk_D_86002F58_004_000 *)node)->unk_000.unk_02 &= ~2;
    ((S1_unk_D_86002F58_004_000 *)node)->unk_0A0.rgba = 0xFFFFFF00U;
    ((S1_unk_D_86002F58_004_000 *)node)->unk_03C.rgba = 0xFFFFFF00U;
    ((S1_unk_D_86002F58_004_000 *)node)->poolIndex = 0;
    ((S1_unk_D_86002F58_004_000 *)node)->unk_040.unk_00 = -1;
    ((S1_unk_D_86002F58_004_000 *)node)->unk_040.unk_04 = NULL;
    ((S1_unk_D_86002F58_004_000 *)node)->unk_054.unk_00 = -1;
    ((S1_unk_D_86002F58_004_000 *)node)->unk_054.unk_04 = NULL;
    ((S1_unk_D_86002F58_004_000 *)node)->unk_000.unk_02 &= ~8;
    if (model >= 0) ModelRenderer_ResetModelState(node);
    func_8006D430(node); // PORT: a pointer (was cast to s32)
}

void ModelRenderer_ClearDisplayObject(void *arg0) {
    func_8006D438(arg0);
    ((S1_unk_D_86002F58_004_000 *)arg0)->unk_000.unk_0C = NULL; // PORT: typed (was a raw s32 store at +0xC)
    ((S1_unk_D_86002F58_004_000 *)arg0)->unk_000.unk_01 &= ~1;
}

// PORT: the decomp calls the type 0xE node's getAnimationBank (N64 +0x2C). On the host that field is
// GeoShadowContextNode.entry and holds the model blob, whose MIPS entry cannot run: arg 0 returns the host
// SceneProcessedModel Fragment_ProcessGeoLayout built for the blob (the same host layout as SceneAnimationBank's counts
// and track lists), and other args the blob's big-endian table (Port_CallBlobEntry). A model built in C keeps a host
// function there.
_Static_assert(offsetof(SceneAnimationBank, transformCount) == offsetof(SceneProcessedModel, transformCount), "");
_Static_assert(offsetof(SceneAnimationBank, eventCount) == offsetof(SceneProcessedModel, eventCount), "");
_Static_assert(offsetof(SceneAnimationBank, transformTracks) == offsetof(SceneProcessedModel, transformTracks), "");
_Static_assert(offsetof(SceneAnimationBank, eventTracks) == offsetof(SceneProcessedModel, eventTracks), "");
static void *Port_SceneAnimationBank(void *assetArg, s32 arg) {
    SceneAnimationAsset *asset = assetArg;

    if (asset == NULL || asset->entry == NULL) {
        return NULL;
    }
    if (Port_VIsRaw(asset->entry)) {
        if (arg == 0 && Port_SceneModelOf(asset->entry) != NULL) {
            return Port_SceneModelOf(asset->entry);
        }
        return (void *)Util_ConvertAddrToVirtAddr(Port_CallBlobEntry(asset->entry, arg, 0));
    }
    return ((SceneAnimationBankGetter)asset->entry)(arg, 0);
}

// PORT: stores the model blob in a type 0xE node's getAnimationBank slot (N64 +0x2C; ModelLibrary_BuildModel does it on the N64)
void Model_SetAnimationBlob(void *node, void *blob) {
    ((SceneAnimationAsset *)node)->entry = blob;
}

// PORT: the node's getAnimationBank call for code outside this file (the model callback library calls it through
// D_80094920, the type 0xE node: N64 +0x2C); arg 0 gives the host SceneProcessedModel
void *Port_ModelAnimationBank(void *asset, s32 arg) {
    return Port_SceneAnimationBank(asset, arg);
}

s32 ModelAnim_SetAnimation(S1_unk_D_86002F58_004_000 *object, s32 animation) {
    s32 result = 0;
    SceneAnimationBank *bank;
    if (object->unk_000.unk_0C != NULL) {
        if (((SceneAnimationAsset *)object->unk_000.unk_0C)->entry != NULL) {
            bank = Port_SceneAnimationBank(object->unk_000.unk_0C, 0);
            if (bank != NULL) {
                if (animation == -1) {
                    ModelAnim_ClearTransformChannel((u8 *)object);
                } else if (animation < bank->transformCount) {
                    ModelAnim_BindTransformCurve(object, (s16)animation, bank->transformTracks[animation], 0x10000);
                    result = 1;
                }
            }
        }
    }
    return result;
}

// PORT: resource is the SceneLoadContext (the decomp's SceneAnimationResource view put loadedCurve at N64 +0x40)
s32 ModelAnim_SetResourceAnimation(SceneLoadContext *resource, u8 *object, s32 animation) {
    s32 result = 0;
    SceneAnimationAsset *asset;
    SceneAnimationBank *bank;
    S1_unk_D_86002F58_004_000_040 *channel;
    asset = (SceneAnimationAsset *)((S1_unk_D_86002F58_004_000 *)object)->unk_000.unk_0C;
    bank = Port_SceneAnimationBank(asset, 0);
    channel = &((S1_unk_D_86002F58_004_000 *)object)->unk_040;
    if (animation == -1) {
        ModelAnim_ClearTransformChannel((u8 *)object);
    } else if (animation < bank->transformCount) {
        if (channel->unk_04 != resource->loadedCurve || animation != channel->unk_00) {
            s32 format;
            format = SceneLoader_GetModelBufferIndex((u8 *)bank);
            if (format >= 0) {
                if (!SceneLoader_RequestAnimationLoad(resource, format, *(u16 *)bank, (u16)(uintptr_t)bank->transformTracks[animation]) &&
                    !(resource->pending & 4)) {
                    fprintf(stderr, "[animation-load] rejected model=%u animation=%d format=%d flags=%u pending=%u modelSize=%d capacity=%d curveCapacity=%d\n",
                            *(u16 *)bank, animation, format, resource->flags, resource->pending,
                            resource->modelSize, resource->modelBufferSize,
                            format < 2 ? resource->animationBufferSizes[format] : 0);
                    return 0; // No request was queued, so there is no completion message to wait for.
                }
                SceneLoader_WaitAnimationLoad(resource);
            }
        }
        ModelAnim_BindTransformCurve(object, (s16)animation, resource->loadedCurve, 0x10000);
        result = 1;
    }
    return result;
}

// PORT: typed through SceneAnimationAsset/SceneAnimationBank (were raw +0xC, +0x2C, +5 and +0x10 reads)
s32 ModelAnim_SetEventTrack(void *arg0, s32 arg1) {
    SceneAnimationAsset *data;
    SceneAnimationBank *result;
    data = (SceneAnimationAsset *)((S1_unk_D_86002F58_004_000 *)arg0)->unk_000.unk_0C;
    result = Port_SceneAnimationBank(data, 0);
    if (arg1 == -1) {
        ModelAnim_ClearEventTrack(arg0);
    } else if (arg1 < result->eventCount) {
        ModelAnim_BindEventTrack(arg0, (s16)arg1, (uintptr_t)result->eventTracks[arg1]);
        return 1;
    }
    return 0;
}

void Model_SetFogBlendColor(void *arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4) { // PORT: a host pointer (was s32)
    // PORT: set by name (Color_SetRGBA wrote the bytes in memory order, which a little-endian Color_RGBA8_u32 reverses)
    Color_RGBA8_u32 *color = &((S1_unk_D_86002F58_004_000 *)arg0)->unk_0A0;
    color->r = arg1 & 0xFF;
    color->g = arg2 & 0xFF;
    color->b = arg3 & 0xFF;
    color->a = (u8)(s32)arg4;
}

void Model_SetFogBlendColorAlt(void *arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4) { // PORT: a host pointer (was s32)
    // PORT: set by name (Color_SetRGBA wrote the bytes in memory order, which a little-endian Color_RGBA8_u32 reverses)
    Color_RGBA8_u32 *color = &((S1_unk_D_86002F58_004_000 *)arg0)->unk_0A0;
    color->r = arg1 & 0xFF;
    color->g = arg2 & 0xFF;
    color->b = arg3 & 0xFF;
    color->a = (u8)(s32)arg4;
}

void SceneObject_SetMaterialAlpha(u8 *arg0, u8 value) { ((S1_unk_D_86002F58_004_000 *)arg0)->materialAlpha = value; } // PORT: typed (was arg0[0x1D])

void Model_SetEnvMapMode(u8 *arg0, u8 value) { ((S1_unk_D_86002F58_004_000 *)arg0)->textureMode = value; } // PORT: typed (was arg0[0x1C])

s32 ModelAnim_GetAnimationRecord(void *arg0, s32 arg1) {
    s32 result = 0;
    void *entry;
    if (arg0 == NULL) arg0 = D_8009491C;
    if (arg0 != NULL) {
        entry = ((S1_unk_D_86002F58_004_000 *)arg0)->unk_000.unk_0C; // PORT: typed (were raw +0xC and +0x2C reads)
        result = (s32)(intptr_t)Port_SceneAnimationBank(entry, arg1); // PORT: callers read it as a flag
    }
    return result;
}

void *ModelAnim_GetAnimatedModelState(void *arg0) {
    void *result = NULL;
    void *entry;
    void *value;

    entry = ((S1_unk_D_86002F58_004_000 *)arg0)->unk_000.unk_0C; // PORT: typed (were raw +0xC and +0x2C reads)
    if (entry != NULL) {
        // PORT: the table's word at +0x18 is past SceneProcessedModel's fields: read it from the blob's table
        if (Port_VIsRaw(((SceneAnimationAsset *)entry)->entry)) {
            const u8 *table = (const u8 *)Util_ConvertAddrToVirtAddr(Port_CallBlobEntry(((SceneAnimationAsset *)entry)->entry, 0, 0));
            if (table != NULL && Port_ReadBE32(table + 0x18) != 0) {
                result = (void *)Util_ConvertAddrToVirtAddr(Port_ReadBE32(table + 0x18));
            }
        } else {
            value = Port_SceneAnimationBank(entry, 0);
            if (*(void **)((u8 *)value + 0x18) != NULL) {
                result = (void *)Util_ConvertAddrToVirtAddr((uintptr_t)*(void **)((u8 *)value + 0x18));
            }
        }
    }
    return result;
}

/* mkdraft:Model_ComputeNicknameColorVariant begin */
extern char *func_80060F68(char *arg0, char *arg1);
extern char *Text_CopySpeciesName(char *arg0, s32 arg1);


// The tint for a Pokemon's icon: a hue shift from its species, nickname and trainer name. PORT: returns the struct by
// value; IDO passes the result through a hidden pointer, which the callers' by-value declarations did not.
ColorAdjustment Model_ComputeNicknameColorVariant(unk_func_8003F5AC_arg1 *arg1) {
    char sp50[0x10];
    char sp40[0x10];
    ColorAdjustment sp3C;
    s16 sp3A;
    s16 sp38;
    u8 var_a0;
    UNUSED s32 pad; // FAKE: 4-byte hole between var_a0 and var_v1 keeps the frame at 0x60; without it: 120.
    s8 *var_v1;

    if (Port_Gags_IsMissingno(arg1->species)) { // PORT: the Missingno Rental's glitched textures
        sp3C.raw = Port_Gags_GlitchAdjustment();
        return sp3C;
    }
    sp3A = SpeciesTable_GetNicknameHueLimit(arg1->species, 0);
    sp38 = SpeciesTable_GetNicknameHueLimit(arg1->species, 1);
    sp3C.raw = 0;
    Text_CopySpeciesName((char *)sp50, arg1->species);
    func_80060F68(sp40, (char *)arg1->unk_34);
    if (arg1->species != 0xEB && HAL_Strcmp((const s8 *)sp40, (const s8 *)sp50) != 0) {
        var_a0 = ((arg1->unk_06 >> 8) & 0xFF) + (arg1->unk_06 & 0xFF);
        if (1) {} // FAKE: empty statement closes the sum before the pointers go live, which is what
                  // keeps var_a0 in a0 and var_v1 in v1; without it the two swap registers: 110.

        var_v1 = arg1->unk_34;
        while (*var_v1) {
            var_a0 += *var_v1++ & 0xFF;
            var_a0 += 0; // FAKE: no-op add; places `andi a0,a0,0xFF` in the loop delay slot. Without it: 120.
        }
        var_v1 = arg1->unk_40;
        while (*var_v1) {
            var_a0 += *var_v1++ & 0xFF;
            var_a0 += 0; // FAKE: same delay-slot filler for the second loop. Without both: 240.
        }
        sp3C.unk_00 = ((((sp38 - sp3A) << 6) * var_a0) / 255) + (sp3A << 6);
    }
    // PORT: the player's hue choice (an enhancement, on by default; src/port/enhancements/hue_choice.c)
    sp3C.unk_00 = Port_HueShift((const u8 *)arg1, arg1->species, sp3C.unk_00);
    return sp3C;
}
/* mkdraft:Model_ComputeNicknameColorVariant end */

/* mkdraft:Model_ComputeNicknameColorForSpecies begin */
extern char *func_80060F68(char *arg0, char *arg1);
extern char *Text_CopySpeciesName(char *arg0, s32 arg1);
extern s32 HAL_Strcmp(const s8 *a, const s8 *b);


// The same icon tint as Model_ComputeNicknameColorVariant, with the species given separately: Transform (BattleEffect_ApplyTransform) recolours the
// user's form with the target's species and the user's own nickname and trainer. Returns the struct by value like
// Model_ComputeNicknameColorVariant (IDO passed the result through a hidden pointer in a0; was typed SizeResult).
ColorAdjustment Model_ComputeNicknameColorForSpecies(u8 *arg1, s32 arg2)
{
    char speciesName[16];
    char nickname[16];
    ColorAdjustment result;
    s16 low;
    s16 high;
    s8 *storedName;
    s8 *p;
    u8 sum;
    if (Port_Gags_IsMissingno(arg2)) { // PORT: as in Model_ComputeNicknameColorVariant
        result.raw = Port_Gags_GlitchAdjustment();
        return result;
    }
    low = SpeciesTable_GetNicknameHueLimit(arg2, 0);
    high = SpeciesTable_GetNicknameHueLimit(arg2, 1);
    result.raw = 0;
    Text_CopySpeciesName((char *)speciesName, arg1[0]);
    storedName = (s8 *)(arg1 + 0x34);
    func_80060F68(nickname, storedName);
    if (arg1[0] != 0xEB && HAL_Strcmp(nickname, speciesName) != 0) {
        sum = ((u8)*((u16 *)(arg1 + 6))) + ((u8)((*((u16 *)(arg1 + 6))) >> 8));
        for (p = (s8 *)(arg1 + 0x34); *p; p++) {
            sum += *p & 0xff;
        }
        for (p = ((unk_func_8003F5AC_arg1 *)arg1)->unk_40; *p; p++) {
            sum += *p & 0xff;
        }
        result.unk_00 = (s16)(((high - low) << 6) * sum / 255 + (low << 6));
    }
    // PORT: the player's hue choice for the user, held in the target species' range (hue_choice.c)
    result.unk_00 = Port_HueShift(arg1, arg2, result.unk_00);
    return result;
}
/* mkdraft:Model_ComputeNicknameColorForSpecies end */

// PORT: the request is typed (SceneBackgroundRequest; were raw N64 offsets and s32 pointers)
void SceneLoader_InitResourceListRequest(SceneBackgroundRequest *arg0, void *arg1) {
    _bzero(arg0, sizeof(SceneBackgroundRequest)); // PORT: was 0x10, the N64 size
    arg0->context = arg1;
}

void func_8003F84C(SceneBackgroundRequest *arg0, void *value1, void *value2) { arg0->flags |= 0x80; arg0->source = (intptr_t)value1; arg0->background = value2; }

void func_8003F864(SceneBackgroundRequest *arg0) { arg0->flags = (u8)(arg0->flags & ~0x10); }

void PokeIcon_RequestBackgroundForObject(SceneBackgroundRequest *request) {
    if (!(request->flags & 0x40) && (request->flags & 0x80)) {
        SceneLoader_RequestResourceListLoad(request->context, request->source, request->background);
        request->flags |= 0x40;
        request->flags &= ~0x10;
        if (request->flags & 0x20) {
            PokeIcon_WaitBackgroundLoad((SceneLoadContext *)request->context); // PORT: a pointer (was cast to s32)
            request->background = ((SceneLoadContext *)request->context)->loadedBackground; // PORT: typed (N64 +0x3C)
            request->flags &= ~0xE0;
        }
    }
}

void SceneLoader_PollResourceListRequest(SceneBackgroundRequest *arg0) { // PORT: typed (were raw offsets and s32 pointers)
    if (SceneLoader_PollResourceListLoad((SceneLoadContext *)arg0->context)) {
        arg0->background = ((SceneLoadContext *)arg0->context)->loadedBackground, arg0->flags = (arg0->flags & ~0xE0), arg0->flags |= 0x10;
    }
}

s32 func_8003F954(u16 value) { return value % 9; }

s32 Pokemon_GetSmeargleVariant(s32 arg0, u16 arg1) {
    s32 result = 0;
    if (arg0 == 0xEB) {
        result = func_8003F954(arg1);
    }
    return result;
}

s32 SceneObject_SetModelVariant(u8 *object, s32 kind, u16 value) {
    s32 result = 0;
    if (object != NULL) {
        ((S1_unk_D_86002F58_004_000 *)object)->poolIndex = Pokemon_GetSmeargleVariant(kind, value); // PORT: typed (was N64 offset 0xA6)
        result = 1;
    }
    return result;
}

