#include "global.h"
#include "6E850.h"
#include "229E0.h" // PORT: S1_unk_D_86002F58_004_000 (the model part)
#include "port_endian.h"
#include "enhancements/gags.h" // PORT: the gags (joke enhancements, off by default)
#include <stdlib.h>
#include <string.h>

/*
 * PORT: the flame meshes (Charmander's tail, Magmar, Moltres, ...). Each model with flames has a header in its data
 * (ModelAnim_GetAnimatedModelState) whose words at 0xC are the N64 addresses of up to three flame entries, also in the model data. An
 * entry is runtime state: s16 0 and 2 (set up / initialized), at 8 a copy of the shared mesh template D_8009F3B0 (a
 * ModelSegmentAnimDesc: type, counts and the N64 addresses of its tables), and from 0x40 one 0x50-byte record per
 * vertex. On the N64 the word at 4 pointed at the copy; the host leaves it alone (a pointer does not fit) and finds the
 * copy at 8 (Port_FlameSegment). The template's tables are unnamed resident data, lifted as bytes (big-endian):
 * Port_FlameDecodeTables makes host-order copies of them once, and Port_FlameTable hands those out where the code
 * resolved the table addresses with Memmap_GetSegmentVaddr.
 */
int Lift_IsRaw(const void *host);
int Lift_ScalarSize(const void *host);

static void *Port_FlameSegment(void *entry) {
    return (u8 *)entry + 8;
}

#define PORT_FLAME_TABLES 16
static struct {
    u32 addr;
    void *host;
} sPortFlameTables[PORT_FLAME_TABLES];

void *Port_FlameTable(u32 addr) { // (u32: the callers pass s32 words too)
    s32 i;

    for (i = 0; i < PORT_FLAME_TABLES; i++) {
        if (sPortFlameTables[i].host != NULL && sPortFlameTables[i].addr == addr) {
            return sPortFlameTables[i].host;
        }
    }
    return (void *)Util_ConvertAddrToVirtAddr(addr);
}

// count s16 at addr, in host order (the data is lifted as bytes, or typed as s16)
static s16 *Port_FlameS16Copy(u32 addr, s32 count) {
    const u8 *src = (const u8 *)Util_ConvertAddrToVirtAddr(addr);
    s16 *out;
    s32 i;

    if (addr == 0 || count <= 0 || (out = calloc(count, sizeof(s16))) == NULL) {
        return NULL;
    }
    for (i = 0; i < count; i++) {
        out[i] = Lift_ScalarSize(src) == 2 ? ((const s16 *)src)[i] : (s16)Port_ReadBE16(src + i * 2);
    }
    return out;
}

static void Port_FlameKeep(u32 addr, void *host) {
    s32 i;

    for (i = 0; i < PORT_FLAME_TABLES; i++) {
        if (sPortFlameTables[i].host == NULL || sPortFlameTables[i].addr == addr) {
            free(sPortFlameTables[i].host);
            sPortFlameTables[i].addr = addr;
            sPortFlameTables[i].host = host;
            return;
        }
    }
    free(host);
}

// Copies the mesh template (lifted as f32 words, host order: two u16 per word) into the entry's segment as a host
// ModelSegmentAnimDesc, and decodes its tables once (they are constant ROM data).
static void Port_FlameCopyTemplate(void *entry, const void *templ) {
    u8 *seg = Port_FlameSegment(entry);
    const u32 *w = templ;
    s32 hostWords = Lift_ScalarSize(templ) == 4;
    u32 words[8];
    s32 vertexCount;
    s32 triangleCount;
    s32 i;

    for (i = 0; i < 8; i++) {
        words[i] = hostWords ? w[i] : Port_ReadBE32((const u8 *)templ + i * 4);
    }
    *(u16 *)(seg + 0) = words[0] >> 16; // type
    *(u16 *)(seg + 2) = words[0];       // nodeCount
    *(u16 *)(seg + 4) = words[1] >> 16; // vertexCount
    *(u16 *)(seg + 6) = words[1];       // triangleCount
    for (i = 2; i < 8; i++) {
        *(u32 *)(seg + i * 4) = words[i]; // index, child lists, classes, remap, vertices, display list
    }
    if (Port_FlameTable(words[4]) != (void *)Util_ConvertAddrToVirtAddr(words[4])) {
        return; // decoded already
    }
    vertexCount = (u16)(words[1] >> 16);
    triangleCount = (u16)words[1];
    Port_FlameKeep(words[2], Port_FlameS16Copy(words[2], triangleCount * 3));
    Port_FlameKeep(words[4], Port_FlameS16Copy(words[4], vertexCount));
    Port_FlameKeep(words[5], Port_FlameS16Copy(words[5], vertexCount));
    {
        // the child lists: one -1-terminated list per vertex
        const u8 *src = (const u8 *)Util_ConvertAddrToVirtAddr(words[3]);
        s32 n = 0;
        s32 lists = 0;
        while (lists < vertexCount && n < 0x400) {
            if ((s16)Port_ReadBE16(src + n * 2) == -1) {
                lists++;
            }
            n++;
        }
        Port_FlameKeep(words[3], Port_FlameS16Copy(words[3], n));
    }
    {
        // the vertices (Vtx: s16 x, y, z, flag, s, t; then the normal and alpha bytes)
        const u8 *src = (const u8 *)Util_ConvertAddrToVirtAddr(words[6]);
        u8 *out = calloc(vertexCount, 16);
        for (i = 0; out != NULL && i < vertexCount; i++) {
            s32 j;
            for (j = 0; j < 6; j++) {
                *(s16 *)(out + i * 16 + j * 2) = (s16)Port_ReadBE16(src + i * 16 + j * 2);
            }
            memcpy(out + i * 16 + 12, src + i * 16 + 12, 4);
        }
        Port_FlameKeep(words[6], out);
    }
}


// Not referenced by code or data (debug format strings); they open this file's .rodata.
const char D_800A5900[] = "og_monster_eff_init() err!  og_init_kemuri_eff_all = NULL\n";
const char D_800A593C[] = "0x%08x ";
const char D_800A5944[] = "\n";
const char D_800A5948[] = "\n";
const char D_800A594C[] = "%10.4f  ";
const char D_800A5958[] = "\n";
const char D_800A595C[] = "\n";
/**
 * Returns arg0 * 0x50 + 0x40: the byte offset of animated vertex entry arg0 (ModelAnimVertex, size 0x50) in a model
 * whose vertex array starts at +0x40 (see Model_BuildVertexRuntimeData).
 * No caller in code or data found statically.
 * Evidence: ModelAnimVertex is 0x50 bytes (//@src/6E850.h) and Model_BuildVertexRuntimeData starts that array at model
 * + 0x40. No caller or runtime hit was found, so how the offset is used is not observed.
 */
// FAKE: derives the value from a stack-address difference instead of plain arithmetic; Stadium 1 has the same shape in //@src/33FE0.c (0x94/0x170 constants).
// No caller in the US build: no C, asm or ROM-table reference (static scan of a382167).
s32 Model_GetAnimVertexOffset(s32 arg0) {
    s32 sp4;
    return ((((u8 *)&sp4) + (arg0 * 0x50)) - ((u8 *)&sp4)) + 0x40;
}

/**
 * Returns arg0 * 0x10 (the size of a Vtx).
 * No caller in code or data found statically.
 */
// FAKE: derived from a stack-address difference. Stadium 1 has the same helper.
// No caller in the US build: no C, asm or ROM-table reference (static scan of a382167).
s32 func_8006DC78(s32 arg0) { u8 local[1]; return (local + (arg0 << 4)) - local; }

f32 Math_FAbs(f32 arg0) { if (arg0 < 0.0f) { arg0 = -arg0; } return arg0; }

/**
 * Empty function.
 * No caller in code or data found statically.
 */
void func_8006DCB8(void) {}
/**
 * Empty function that fills the alignment gap after func_8006DCB8; no references.
 * No caller in code or data found statically.
 */
void func_8006DCB8_padding(void) {}
/**
 * Empty function that fills the alignment gap after func_8006DCB8_padding; no references.
 * No caller in code or data found statically.
 */
void func_8006DCB8_padding2(void) {}

s16 Model_GetVertexClass(s16 *arg0, s32 arg1) {
    s16 index;
    s16 value;

    index = arg0[arg1];
    value = D_8009E5CC[index]; if (value > 0) return 0;
    value = ((s16 *)D_8009E3C8)[index]; if (value > 0) return 1;
    value = D_8009E7D0[index]; if (value > 0) return 2;
    value = D_8009E9D4[index]; if (value > 0) return 3;
    value = D_8009EBD8[index]; if (value > 0) return 4;
    value = D_8009EDDC[index]; if (value > 0) return 5;
    value = D_8009EFE0[index]; if (value > 0) return 6;
    return index;
}

// PORT: D_8009E1C4 is lifted as bytes (N64 byte order): its s16 entries are read big-endian
extern u8 D_8009E1C4[]; s32 Model_GetVertexThreshold(s16 *arg0,s32 arg1){s16 v=arg0[arg1]; s16 r=(s16)Port_ReadBE16(D_8009E1C4+(v<<1)); if(r>0)return r; return 0;}

/**
 * Per-vertex lookup: vertex class table entry -> D_8009DFC0[index]. The result is a joint index that Model_BuildVertexRuntimeData compares against, and for vertex class 5 in Model_UpdateAnchoredVertexPositionsWeighted it selects the blend weight D_8009F1E4[...]. Stadium 1 twin: Model_GetVertexJoint (//@src/33FE0.c in the Stadium 1 decomp).
 * Called by Model_BuildVertexRuntimeData (//@src/6E850.c), Model_UpdateAnchoredVertexPositionsWeighted (//@src/6E850.c), Model_BuildTransformCommands (//@src/6E850.c).
 */
s16 func_8006DDE8(s16 *arg0, s32 arg1) {
    s16 *table = D_8009DFC0;
    s16 value = arg0[arg1];
    s16 result = table[value];
    return result;
}

/**
 * Per-vertex lookup: D_8009E3C8[index] - 1, the weight index D_8009F1E4[...] used by vertex class 1 (blend toward the transformed position) in Model_UpdateAnchoredVertexPositions/Model_UpdateAnchoredVertexPositionsWeighted. Stadium 1 twin: Model_GetVertexMergeClass (//@src/33FE0.c in the Stadium 1 decomp).
 * Called by Model_UpdateAnchoredVertexPositions (//@src/6E850.c), Model_UpdateAnchoredVertexPositionsWeighted (//@src/6E850.c).
 */
s16 Model_GetVertexBlendWeightIndex(s16 *arg0, s32 arg1) { s16 index = arg0[arg1]; u16 *table = D_8009E3C8 + index; s16 result = (s16)(*table - 1); return result; }

/**
 * Per-vertex lookup: D_8009E7D0[index], the slot in the D_80128C78 position buffer that vertex class 2 copies its transformed position into (Model_UpdateAnchoredVertexPositions/Model_UpdateAnchoredVertexPositionsWeighted). Stadium 1 twin: Model_GetVertexTargetClass (//@src/33FE0.c in the Stadium 1 decomp).
 * Called by Model_UpdateAnchoredVertexPositions (//@src/6E850.c), Model_UpdateAnchoredVertexPositionsWeighted (//@src/6E850.c).
 */
s16 func_8006DE34(s16 *arg0, s32 arg1) {
    s16 *table = D_8009E7D0;
    s16 value = arg0[arg1];
    s16 result = table[value];
    return result;
}

/**
 * Per-vertex lookup: D_8009E9D4[index], the slot in the D_80128C78 position buffer that vertex class 3 copies its transformed position into (Model_UpdateAnchoredVertexPositions/Model_UpdateAnchoredVertexPositionsWeighted). Stadium 1 twin: Model_GetVertexSourceClass (//@src/33FE0.c in the Stadium 1 decomp).
 * Called by Model_UpdateAnchoredVertexPositions (//@src/6E850.c), Model_UpdateAnchoredVertexPositionsWeighted (//@src/6E850.c).
 */
s16 func_8006DE54(s16 *arg0, s32 arg1)
{
  s16 value = arg0[arg1];
  s16 new_var;
  new_var = D_8009E9D4[value];
  return new_var;
}

/**
 * Per-vertex lookup: D_8009EBD8[index], the matrix index (in 4-row units) that vertex class 4 uses to pick its transform in Model_InitializeVertexPositions/Model_UpdateAnchoredVertexPositions/Model_UpdateAnchoredVertexPositionsWeighted. Stadium 1 twin: Model_GetVertexMatrixClass (//@src/33FE0.c in the Stadium 1 decomp).
 * Called by Model_InitializeVertexPositions (//@src/6E850.c), Model_UpdateAnchoredVertexPositions (//@src/6E850.c), Model_UpdateAnchoredVertexPositionsWeighted (//@src/6E850.c).
 */
s16 Model_GetVertexMatrixIndex(s16 *arg0, s32 arg1)
{
  s16 new_var;
  s16 value = arg0[arg1];
  new_var = D_8009EBD8[value];
  return new_var;
}

/**
 * Empty function. Stadium 1 has an empty function at the same position (func_800338B0 in //@src/33FE0.c).
 * No caller in code or data found statically.
 */
void func_8006DE94(void) {
}

/* Returns table D_8009EFE0 at vertex class index `arg0`[`arg1`]. Model_OffsetVertexHeightsByClass and Model_OffsetVertexHeightsByClassXYZ add the full
 * Y offset to vertices whose value is 1, a quarter of it for 2, and nothing otherwise. */
s16 Model_GetVertexHeightMode(s16 *arg0, s32 arg1)
{
  s16 new_var;
  s16 value = arg0[arg1];
  new_var = D_8009EFE0[value];
  return new_var;
}

// PORT: Memmap_GetSegmentVaddr is declared in memmap.h
extern void guMtxXFMF(f32 (*arg0)[4], f32, f32, f32, f32 *, f32 *, f32 *);


/* Builds the runtime vertex records (0x50 bytes from +0x40) of soft-body model `arg0`: copies each Vtx position (transformed by `arg2` if given), normal,
 * texture coordinates and alpha, sets the initial positions from transforms `arg1` (Model_InitializeVertexPositions), orders vertices by joint
 * (func_8006DDE8) and fills the child-index offsets. Stadium 1 twin of the same name. */
void Model_BuildVertexRuntimeData(u8 *arg0, u8 *arg1, f32 (*arg2)[4]) {
    s16 *temp_s2_2;
    u8 *temp_s6;
    u8 *temp_v0;
    u8 *var_s1;
    u8 *var_v1;
    s32 var_s0;
    s16 sp7A;
    s16 temp_v0_2;
    s16 var_a1;
    u16 temp_s4;
    s32 var_s3;
    s32 var_s3_2;
    u8 *temp_s0;
    u8 *temp_s2;
    f32 sp64;
    f32 sp60;
    f32 sp5C;
    u8 *temp_p;

    temp_v0 = (u8 *)Port_FlameSegment(arg0); // PORT: the entry's own segment copy (was the address at +4)
    temp_s6 = arg0 + 0x40;
    var_s1 = temp_s6;
    var_v1 = (u8 *)Port_FlameTable(*(u32 *)(temp_v0 + 0x18));
    temp_s4 = *(u16 *)(temp_v0 + 4);
    var_s3 = 0;
    if ((s32) temp_s4 > 0) {
        do {
            temp_s2 = var_s1 + 0x14;
            temp_s0 = temp_s2;
            sp64 = (f32) *(s16 *)(var_v1 + 0);
            sp60 = (f32) *(s16 *)(var_v1 + 2);
            sp5C = (f32) *(s16 *)(var_v1 + 4);
            if (arg2 != 0) {
                guMtxXFMF(arg2, sp64, sp60, sp5C, &sp64, &sp60, &sp5C);
            }
            var_s3 += 1;
            var_s1 += 0x50;
            *(f32 *)(temp_s0 + 0) = sp64;
            var_v1 += 0x10;
            *(f32 *)(temp_s0 + 4) = sp60;
            *(f32 *)(temp_s0 + 8) = sp5C;
            *(f32 *)(temp_s0 + 0x24) = (f32) *(s8 *)(var_v1 - 4);
            *(f32 *)(temp_s0 + 0x28) = (f32) *(s8 *)(var_v1 - 3);
            *(f32 *)(temp_s0 + 0x2C) = (f32) *(s8 *)(var_v1 - 2);
            *(s16 *)(temp_s0 + 0x30) = *(s16 *)(var_v1 - 8);
            *(s16 *)(temp_s0 + 0x32) = *(s16 *)(var_v1 - 6);
            *(u8 *)(temp_s0 + 0x34) = *(u8 *)(var_v1 - 1);
            *(f32 *)(temp_s0 + 0x18) = 0.0f;
            *(f32 *)(temp_s0 + 0x1C) = 0.0f;
            *(f32 *)(temp_s2 + 0x20) = 0.0f;
            *(s16 *)(temp_s2 + 0x36) = 0;
            *(s16 *)(temp_s2 + 0x38) = 0;
        } while (var_s3 != temp_s4);
        var_s1 = temp_s6;
    }
    Model_InitializeVertexPositions(temp_v0, arg1, temp_s6);
    var_s3_2 = 0;
    var_s0 = 0;
    do {
        temp_s2_2 = (s16 *)Port_FlameTable(*(u32 *)(temp_v0 + 0x10));
        if ((s32) temp_s4 > 0) {
            do {
                if (var_s3_2 == (func_8006DDE8(temp_s2_2, var_s0) & 0xFFFF)) {
                    *(s16 *)var_s1 = var_s0;
                    var_s1 += 0x50;
                }
                var_s0 += 1;
            } while (var_s0 != temp_s4);
            var_s0 = 0;
        }
        var_s3_2 += 1;
    } while (var_s3_2 != 0x10);
    var_s1 = temp_s6;
    sp7A = 0;
    var_a1 = sp7A;
    var_v1 = (u8 *)Port_FlameTable(*(u32 *)(temp_v0 + 0xC));
    if ((s32) temp_s4 > 0) {
        do {
            *(s16 *)(var_s1 + 4) = var_a1;
loop_16:
            temp_v0_2 = *(s16 *)var_v1;
            var_v1 += 2;
            var_a1 += 1;
            if (temp_v0_2 != -1) {
                goto loop_16;
            }
            var_s0 += 1;
            var_s1 += 0x50;
        } while (var_s0 != temp_s4);
        var_s1 = temp_s6;
        var_s0 = 0;
    }
    var_s1 = temp_s6;
    for (var_s0 = 0; var_s0 < (s32) temp_s4; var_s0++) {
        temp_p = (u8 *)((*(s16 *)var_s1 * 0x50) + temp_s6);
        *(s16 *)(var_s1 + 2) = *(s16 *)(temp_p + 4);
        var_s1 += 0x50;
    }
}


// PORT: Memmap_GetSegmentVaddr is declared in memmap.h
extern VertexNormalCounter *D_80128C70;
void Model_BuildVertexRuntimeData(u8 *arg0, u8 *arg1, f32 (*arg2)[4]);
/* Resolves the segment addresses of model arg0, its vertex normal counters arg1, transforms arg2,
 * segment descriptor arg3 and optional scale arg4, then sets the initial vertex positions and
 * builds the vertex links. */
void Model_Initialize(void *arg0, void *arg1, void *arg2, void *arg3, void *arg4) {
    f32 scale;

    // PORT: the arguments are host pointers (were resolved as 32-bit addresses with Memmap_GetSegmentVaddr)
    scale = 0.1f;
    D_80128C70 = arg1;
    Port_FlameCopyTemplate(arg0, arg3); // PORT: was a raw 0x20-byte copy of the template
    *(s16 *)arg0 = 1;
    // PORT: the word at 4 pointed at the copy at 8: a host pointer does not fit, Port_FlameSegment finds it
    guScale(&D_80129038, scale, scale, scale);
    Model_BuildVertexRuntimeData(arg0, arg2, arg4);
    Model_BuildTransformCommands(arg0);
}

/* Rebuilds model `arg0`'s runtime vertices (Model_BuildVertexRuntimeData with transforms `arg1` and matrix `arg2`) and its transform commands
 * (Model_BuildTransformCommands), without the segment address resolution done by Model_Initialize. No caller found statically. */
void Model_RebuildVertexData(void *arg0, void *arg1, void *arg2) {
    Model_BuildVertexRuntimeData(arg0, arg1, arg2);
    Model_BuildTransformCommands(arg0);
}

// PORT: Memmap_GetSegmentVaddr is declared in memmap.h
extern VertexNormalCounter *D_80128C70;
/* mkdraft:Model_ComputeVertexNormals begin */
// Accumulates face normals over the segment's triangle list (indices mapped
// through remap) into the per-vertex counters behind D_80128C70, then averages
// each accumulated normal into the vertex color fields, scaled so a unit
// normal maps to 120.
/* Accumulates the face normals of the segment's triangles (indices through the remap table) into the per-vertex counters at D_80128C70, then stores
 * each vertex's averaged normal, scaled so a unit normal is 120, in its normal/color fields (the Vtx n fields copied by Model_BuildVertexRuntimeData).
 * Unused by Pokemon species models: a full 281-model (0-280) all-animations sweep in Debug Model Viewer confirmed only flame/buoyancy cases 10/11 execute, not cases 1-6 or 12-14. */
void Model_ComputeVertexNormals(ModelSegmentAnimDesc *segment, ModelAnimVertex *vertices)
{
  s32 i;
  f32 x0;
  f32 y0;
  f32 z0;
  f32 x1;
  f32 y1;
  f32 z1;
  f32 x2;
  f32 z2;
  f32 nx;
  f32 ny;
  f32 nz;
  f32 len;
  int zero; /* FAKE: always 0; comparing len against this int reproduces
               retail's zero materialization (a literal 0 compare compiles
               to different bytes; the Stadium 1 donor spells it (s32)len > 0) */
  s16 i1;
  s16 i2;
  u16 triangleCountCopy; /* FAKE: never read; using the chained assignment's
                            value keeps triangleCount's u16 field unfused
                            (lhu + sh + lh readback through its stack slot) */
  f32 scale;
  f32 y2;
  s32 pad0[5]; /* FAKE: frame pad; sizes the array region below the
                  float locals so their spill slots sit where retail puts them */
  s16 triangleCount;
  s16 *indices;
  s16 vertexCount;
  s16 i0;
  ModelAnimVertex *v0;
  ModelAnimVertex *v1;
  ModelAnimVertex *v2;
  ModelAnimVertex *vtx;
  VertexNormalCounter *counter;
  s32 pad[1]; /* FAKE: frame pad below the pointer locals */
  s16 *remap;
  triangleCountCopy = (triangleCount = segment->triangleCount);
  vertexCount = segment->vertexCount;
  indices = (s16 *) Port_FlameTable(segment->indexSegment);
  remap = (s16 *) Port_FlameTable(segment->remapSegment);
  counter = D_80128C70;
  for (i = 0; i < vertexCount; i++)
  {
    counter->x = 0.0f;
    counter->y = 0.0f;
    counter->z = 0.0f;
    counter->count = indices[0] * 0; /* FAKE: the * 0 keeps indices[0] in the
                                       software-pipelined loop preload */
    counter++;
  }

  for (i = 0; i < triangleCount; i++)
  {
    i0 = remap[indices[0]];
    v0 = &vertices[i0];
    x0 = v0->position.base.x;
    y0 = v0->position.base.y;
    z0 = v0->position.base.z;
    i1 = remap[indices[1]];
    v1 = &vertices[i1];
    x1 = v1->position.base.x;
    y1 = v1->position.base.y;
    z1 = v1->position.base.z;
    i2 = remap[indices[2]];
    v2 = &vertices[i2];
    x2 = v2->position.base.x;
    y2 = v2->position.base.y;
    z2 = v2->position.base.z;
    nx = ((y1 - y0) * (z2 - z1)) - ((z1 - z0) * (y2 - y1));
    ny = ((z1 - z0) * (x2 - x1)) - ((x1 - x0) * (z2 - z1));
    indices += 3;
    nz = ((x1 - x0) * (y2 - y1)) - ((y1 - y0) * (x2 - x1));
    scale = nx;
    len = sqrtf(((scale * scale) + (ny * ny)) + (nz * nz));
    zero = 0;
    if (len > zero)
    {
      scale = 120.0f / len;
      nx *= scale;
      ny *= scale;
      nz *= scale;
    }
    counter = &D_80128C70[i0];
    counter->x += nx;
    counter->y += ny;
    counter->z += nz;
    counter->count++;
    counter = &D_80128C70[i1];
    counter->x += nx;
    counter->y += ny;
    counter->z += nz;
    counter->count++;
    counter = &D_80128C70[i2];
    counter->x += nx;
    counter->y += ny;
    counter->z += nz;
    counter->count++;
  }

  counter = D_80128C70;
  vtx = vertices;
  for (i = 0; i < vertexCount; i++)
  {
    if (counter->count > 0)
    {
      len = 1.0f / counter->count;
      vtx->position.color.x = counter->x * len;
      if (!len)
      {
      } /* karodo */
      vtx->position.color.y = counter->y * len;
      vtx->position.color.z = counter->z * len;
    }
    counter++;
    vtx++;
  }

}
/* mkdraft:Model_ComputeVertexNormals end */

/**
 * Transforms a vertex position blend's source position (unk_00) by the matrix and stores the result in its base position. 
 * Called by Model_InitializeVertexPositions (//@src/6E850.c), Model_UpdateAnchoredVertexPositions (//@src/6E850.c), Model_UpdateAnchoredVertexPositionsWeighted (//@src/6E850.c).
 */
void Model_TransformVertexPosition(f32 (*arg0)[4], void *arg1) {
    f32 sp3C;
    f32 sp38;
    f32 sp34;

    sp3C = (*(f32 *)((u8 *)(arg1) + (0)));
    sp38 = (*(f32 *)((u8 *)(arg1) + (4)));
    sp34 = (*(f32 *)((u8 *)(arg1) + (8)));
    guMtxXFMF(arg0, sp3C, sp38, sp34, &sp3C, &sp38, &sp34);
    (*(f32 *)((u8 *)(arg1) + (0xC))) = sp3C;
    (*(f32 *)((u8 *)(arg1) + (0x10))) = sp38;
    (*(f32 *)((u8 *)(arg1) + (0x14))) = sp34;
}

/**
 * Vertex class 1 blend: transforms the source position by the matrix, moves the base position toward it by weight, and adds half of that movement to the offset.
 * Called by Model_UpdateAnchoredVertexPositions (//@src/6E850.c), Model_UpdateAnchoredVertexPositionsWeighted (//@src/6E850.c).
 */
void Model_BlendVertexPosition(f32 (*mtx)[4], void *arg1, f32 weight) {
    f32 x;
    f32 y;
    f32 z;
    f32 dx;
    f32 dy;
    f32 dz;
    s32 pad[3]; // FAKE: unused stack padding; diff score 201 without it.

    x = (*(f32 *)((u8 *)(arg1) + (0)));
    y = (*(f32 *)((u8 *)(arg1) + (4)));
    z = (*(f32 *)((u8 *)(arg1) + (8)));
    guMtxXFMF(mtx, x, y, z, &x, &y, &z);
    dx = x - (*(f32 *)((u8 *)(arg1) + (0xC)));
    dy = y - (*(f32 *)((u8 *)(arg1) + (0x10)));
    dz = z - (*(f32 *)((u8 *)(arg1) + (0x14)));
    dx *= weight;
    dy *= weight;
    dz *= weight;
    (*(f32 *)((u8 *)(arg1) + (0xC))) += dx;
    (*(f32 *)((u8 *)(arg1) + (0x10))) += dy;
    (*(f32 *)((u8 *)(arg1) + (0x14))) += dz;
    (*(f32 *)((u8 *)(arg1) + (0x18))) += dx * 0.5f;
    (*(f32 *)((u8 *)(arg1) + (0x1C))) += dy * 0.5f;
    (*(f32 *)((u8 *)(arg1) + (0x20))) += dz * 0.5f;
}

/* mkdraft:Model_AccumulateVertexOffset begin */

/**
 * Vertex class 5 blend: transforms the source position by the matrix and adds the (transformed - base) difference
 * times weight to the offset only, leaving the base position unchanged.
 * Also declared in //@src/6E850.c as func_8006E944_weight.
 * Address taken by Model_BlendVertexPosition (//@src/6E850.c:387).
 * The name restates the code: only the offset changes, by (transformed source - base) * weight.
 *
 * No caller in the US build: no C, asm or ROM-table reference (static scan of a382167).
 */
void Model_AccumulateVertexOffset(f32 (*arg0)[4], void *arg1, BlendWeight1F arg2) {
    f32 x; f32 y; f32 z;
    f32 dx; f32 dy; f32 dz;
    x = (*(f32 *)((u8 *)(arg1) + (0)));
    y = (*(f32 *)((u8 *)(arg1) + (4)));
    z = (*(f32 *)((u8 *)(arg1) + (8)));
    guMtxXFMF(arg0, x, y, z, &x, &y, &z);
    if (arg2.t == 0.0f) { dx = (f32) 1; dy = (f32) 1; dz = (f32) 1; }
    dx = x - (*(f32 *)((u8 *)(arg1) + (0xC)));
    dy = y - (*(f32 *)((u8 *)(arg1) + (0x10)));
    dz = z - (*(f32 *)((u8 *)(arg1) + (0x14)));
    dx = dx * arg2.t;
    dy = dy * arg2.t;
    dz = dz * arg2.t;
    (*(f32 *)((u8 *)(arg1) + (0x18))) += dx * (f32) 1;
    (*(f32 *)((u8 *)(arg1) + (0x1C))) += dy * (f32) 1;
    (*(f32 *)((u8 *)(arg1) + (0x20))) += dz * (f32) 1;
}
/* mkdraft:Model_AccumulateVertexOffset end */

// PORT: Memmap_GetSegmentVaddr is declared in memmap.h
extern s16 Model_GetVertexMatrixIndex(s16 *arg0, s32 arg1);
/* Sets the initial position of every vertex of a model segment from transforms `transforms`: vertex class 4 uses the
 * matrix that Model_GetVertexMatrixIndex selects, every other class the first matrix. Clears each vertex's offset. */
void Model_InitializeVertexPositions(u8 *model, u8 *transforms, u8 *out) {
    u8 *vertices;
    s32 count;
    s32 i;
    u8 *node;
    u8 *entry;

    vertices = (u8 *)Port_FlameTable(*(s32 *)(model + 0x10));
    Port_FlameTable(*(s32 *)(model + 0x14));
    count = *(u16 *)(model + 4);
    node = out;
    for (i = 0; i < count; i++, node += 0x50) {
        switch (Model_GetVertexClass(vertices, i)) {
            case 0:
            default:
                entry = node + 0x14;
                Model_TransformVertexPosition(transforms, entry);
                *(f32 *)(entry + 0x18) = 0.0f;
                *(f32 *)(entry + 0x1C) = 0.0f;
                *(f32 *)(entry + 0x20) = 0.0f;
                break;
            case 4:
                entry = node + 0x14;
                Model_TransformVertexPosition(transforms + (Model_GetVertexMatrixIndex(vertices, i) << 6), entry);
                *(f32 *)(entry + 0x18) = 0.0f;
                *(f32 *)(entry + 0x1C) = 0.0f;
                *(f32 *)(entry + 0x20) = 0.0f;
                break;
        }
    }
}

void Model_CopyPositionBuffer(void *arg0, void *arg1) {
    *(Copy60 *)arg1 = *(Copy60 *)arg0;
}
/**
 * Empty function that pads the gap after Model_CopyPositionBuffer; no real reference (//@src/fragments/move_relearner_scene/fragment57_code.c mentions it only in a comment).
 * Address taken by func_83306BF0 (//@src/fragments/move_relearner_scene/fragment57_code.c:3080).
 */
void func_8006EB14_padding(void) {}

extern Copy60 D_80128C78[];

/* Per-frame vertex update used by most cases of Model_UpdateVertexPositions: transforms the remapped
 * vertices of a segment (only the first copy of each shared vertex) by their joint, adding per-joint
 * rigid vertices (class 4), and keeps the soft-body offsets Model_InitializeVertexPositions set up. */
void Model_UpdateAnchoredVertexPositions(ModelSegmentAnimDesc *segment, f32 (*transforms)[4], ModelAnimVertex *out) {
    s16 *classes;
    s16 *remap;
    s32 count;
    s32 i;
    ModelAnimVertex *vertex;
    VertexPosBlend *blend;

    classes = (s16 *)Port_FlameTable(segment->tableSegment);
    remap = (s16 *)Port_FlameTable(segment->remapSegment);
    count = (u16)segment->vertexCount;
    vertex = out;
    for (i = 0; i < count; i++, remap++, vertex++) {
        if (i == *remap) {
            switch (Model_GetVertexClass(classes, i)) {
            case 0:
                Model_TransformVertexPosition(transforms, &vertex->position);
                break;
            case 4:
                Model_TransformVertexPosition(transforms + Model_GetVertexMatrixIndex(classes, i) * 4, &vertex->position);
                break;
            case 1:
                Model_BlendVertexPosition(transforms, &vertex->position, D_8009F1E4[Model_GetVertexBlendWeightIndex(classes, i)]);
                break;
            case 2:
                blend = &vertex->position;
                Model_TransformVertexPosition(transforms, blend);
                Model_CopyPositionBuffer(blend, &D_80128C78[func_8006DE34(classes, i)]);
                break;
            case 3:
                blend = &vertex->position;
                Model_TransformVertexPosition(transforms, blend);
                Model_CopyPositionBuffer(blend, &D_80128C78[func_8006DE54(classes, i)]);
                break;
            }
        }
    }
}

extern void Model_AccumulateVertexOffset(f32 (*arg0)[4], void *arg1, BlendWeight1F arg2);
#define Model_AccumulateVertexOffset(a, b, w) Model_AccumulateVertexOffset((a), (b), (BlendWeight1F){ (w) }) // PORT: callers pass the f32 the struct wraps

/* Model_UpdateAnchoredVertexPositions plus weighted joint vertices (class 5, weights in D_8009F1E4).
 * Called every frame from case 14 of Model_UpdateVertexPositions. */
void Model_UpdateAnchoredVertexPositionsWeighted(ModelSegmentAnimDesc *segment, f32 (*transforms)[4], ModelAnimVertex *out) {
    s32 i;
    s32 count;
    s16 *classes;
    s16 *remap;
    ModelAnimVertex *vertex;
    VertexPosBlend *blend;

    classes = (s16 *)Port_FlameTable(segment->tableSegment);
    remap = (s16 *)Port_FlameTable(segment->remapSegment);
    count = (u16)segment->vertexCount;
    vertex = out;
    for (i = 0; i < count; i++, remap++, vertex++) {
        if (i == *remap) {
            switch (Model_GetVertexClass(classes, i)) {
            case 0:
                Model_TransformVertexPosition(transforms, &vertex->position);
                break;
            case 4:
                Model_TransformVertexPosition(transforms + Model_GetVertexMatrixIndex(classes, i) * 4, &vertex->position);
                break;
            case 1:
                Model_BlendVertexPosition(transforms, &vertex->position, D_8009F1E4[Model_GetVertexBlendWeightIndex(classes, i)]);
                break;
            case 5:
                Model_AccumulateVertexOffset(transforms, &vertex->position, D_8009F1E4[func_8006DDE8(classes, i)]);
                break;
            case 2:
                blend = &vertex->position;
                Model_TransformVertexPosition(transforms, blend);
                Model_CopyPositionBuffer(blend, &D_80128C78[func_8006DE34(classes, i)]);
                break;
            case 3:
                blend = &vertex->position;
                Model_TransformVertexPosition(transforms, blend);
                Model_CopyPositionBuffer(blend, &D_80128C78[func_8006DE54(classes, i)]);
                break;
            }
        }
    }
}

/* Returns the distance between the base positions (floats 3-5) of two vertex records, treating component differences under 0.0001 as 0.
 * The transform commands use it as the rest length and the current length of a vertex link. */
f32 Model_GetVertexBaseDistance(f32 *arg0, f32 *arg1) {
    f32 x = arg0[3] - arg1[3];
    f32 y = arg0[4] - arg1[4];
    f32 z = arg0[5] - arg1[5];

    if (Math_FAbs(x) < 0.0001f) x = 0.0f;
    if (Math_FAbs(y) < 0.0001f) y = 0.0f;
    if (Math_FAbs(z) < 0.0001f) z = 0.0f;
    return sqrtf((x * x) + (y * y) + (z * z));
}

/**
 * Distance spring between two vertex records: moves dst's base position (floats 3-5) along (dst - src) by rate *
 * (rest_length - distance) / distance, halved while the link is compressed. Model_ApplyVertexLinks passes the link's
 * rest length (cmd blendWeight), the current distance from Model_GetVertexBaseDistance and the frame's deltaTime as
 * rate. Model_ApplyLinkSpringWithOffset is the variant that also moves the offset.
 */
void Model_ApplyLinkSpring(f32 *src, f32 *dst, f32 rest_length, f32 distance, f32 rate) {
    f32 dx;
    f32 dy;
    f32 dz;
    s32 pad;

    if (distance < 0.0001f) {
        return;
    }

    dx = dst[3] - src[3];
    dy = dst[4] - src[4];
    dz = dst[5] - src[5];

    rate *= (rest_length - distance) / distance;
    if (distance < rest_length) {
        rate /= 2.0f;
    }

    dst[3] += dx * rate;
    dst[4] += dy * rate;
    dst[5] += dz * rate;
}

/* Link correction like Model_ApplyLinkSpring: moves `dst`'s base position (floats 3-5) by (dst - src) * `stiffness` * (rest length `totalTime`
 * - current length `elapsed`) / `elapsed`, halved when the link is shorter than its rest length, and applies the same step to the offset (floats 6-8).
 * Components of `dst` under 0.0001 are zeroed first. Called by Model_ApplyVertexLinksWithOffset. */
void Model_ApplyLinkSpringWithOffset(f32 *src, f32 *dst, f32 totalTime, f32 elapsed, f32 stiffness) {
    f32 dx;
    f32 dy;
    f32 dz;
    s32 pad;

    if (elapsed < 0.0001f) {
        return;
    }

    if (Math_FAbs(dst[3]) < 0.0001f) {
        dst[3] = 0.0f;
    }
    if (Math_FAbs(dst[4]) < 0.0001f) {
        dst[4] = 0.0f;
    }
    if (Math_FAbs(dst[5]) < 0.0001f) {
        dst[5] = 0.0f;
    }

    dx = dst[3] - src[3];
    dy = dst[4] - src[4];
    dz = dst[5] - src[5];

    stiffness *= (totalTime - elapsed) / elapsed;
    if (elapsed < totalTime) {
        stiffness /= 2.0f;
    }

    dst[3] += dx * stiffness;
    dst[4] += dy * stiffness;
    dst[5] += dz * stiffness;
    dst[6] += dx * stiffness;
    dst[7] += dy * stiffness;
    dst[8] += dz * stiffness;
}

// Transform command built by Model_BuildTransformCommands and applied by Model_ApplyVertexLinks and
// Model_ApplyVertexLinksWithOffset; a targetIndex of -1 ends the list.

// Per-vertex record of a model, 0x50 bytes each from 0x40 of the model.

// Same code as Pokemon Stadium's func_800357F4 (src/33FE0.c), with the
// segment descriptor at 0x4 of the model and the vertex records at 0x40. GS measures
// the blend distance between the records' positions (0x14) with Model_GetVertexBaseDistance
// instead of reading a vertex segment, and orders joints with func_8006DDE8.
void Model_BuildTransformCommands(void *arg0) {
    // FAKE: pad1, pad2 and pad3 place i, count, sp64, sp60 and sp44 in the original's
    // stack slots; diff score 282 without them.
    s32 i;
    s32 pad1[3];
    s32 count;
    s32 pad2[1];
    s16 *sp64;
    s16 *sp60;
    s32 pad3[6];
    ModelVertex6E850 *sp44;
    ModelSegmentAnimDesc *segment;
    s16 temp_s0;
    s16 temp_s1;
    s16 temp_s1_2;
    s16 temp_s2;
    s16 temp_s4;
    s16 temp_s4_2;
    s16 temp_s5;
    s16 temp_v0_2;
    s16 *var_s6;
    s32 temp_t7;
    ModelVertex6E850 *vertices;
    s16 *temp_s3;
    ModelVertex6E850 *mvtx;
    f32 weight;
    ModelTransformCmd6E850 *cmd;

    segment = (ModelSegmentAnimDesc *)Port_FlameSegment(arg0); // PORT: was the address at +4
    temp_s3 = (s16 *)Port_FlameTable(segment->tableSegment);
    sp64 = (s16 *)Port_FlameTable(segment->remapSegment);
    sp60 = (s16 *)Port_FlameTable(*(u32 *)segment->unk_0C);
    vertices = (ModelVertex6E850 *)((u8 *)arg0 + 0x40);
    sp44 = vertices;
    mvtx = vertices;
    count = (u16)segment->vertexCount;
    for (i = 0; i < count; i++) {
        temp_s2 = sp44->jointIndex;
        var_s6 = &sp60[sp44->parentIndex];
        while (1) {
            temp_v0_2 = *var_s6;
            var_s6++;
            if (temp_v0_2 == -1) {
                break;
            }
            temp_s0 = sp64[temp_v0_2];
            temp_s4 = func_8006DDE8(temp_s3, temp_s2);
            temp_s5 = func_8006DDE8(temp_s3, temp_s0);
            temp_s1 = Model_GetVertexThreshold(temp_s3, temp_s2);
            temp_t7 = Model_GetVertexThreshold(temp_s3, temp_s0) << 0x10;
            if ((temp_s4 < temp_s5) && (temp_s1 == (temp_t7 >> 0x10)) && (temp_s1 > 0)) {
                temp_s1_2 = Model_GetVertexClass(temp_s3, temp_s2);
                temp_s4_2 = Model_GetVertexClass(temp_s3, temp_s0);
                // FAKE: adding the index before the vertex array orders the addu operands like
                // the original; diff score 20 without it.
                weight = Model_GetVertexBaseDistance((temp_s2 + vertices)->position, (temp_s0 + vertices)->position);
                cmd = &mvtx->cmd;
                mvtx++;
                cmd->targetIndex = temp_s2;
                cmd->sourceIndex = temp_s0;
                cmd->enableFrom = temp_s1_2;
                cmd->enableTo = temp_s4_2;
                cmd->blendWeight = weight;
            }
        }
        sp44++;
    }
    mvtx->cmd.targetIndex = -1;
    mvtx->cmd.sourceIndex = -1;
    mvtx->cmd.blendWeight = -1.0f;
}

extern void Model_ApplyLinkSpring(f32 *, f32 *, f32, f32, f32);
/**
 * Walks the vertex-link list stored in the vertex records (ModelAnimVertex.unk_08, ended by targetIndex -1) and, for
 * each pair whose vertices are enabled, applies Model_ApplyLinkSpring with the link's rest length, the current
 * distance and deltaTime. Called by Model_UpdateVertexPositions.
 */
void Model_ApplyVertexLinks(void *arg0, u8 *arg1, void *arg2, f32 arg3)
{
  u8 *record;
  u8 *item;
  u8 *objA;
  u8 *objB;
  f32 *posA;
  f32 *posB;
  s16 indexA;
  s16 indexB;
  s16 flagA;
  u16 *new_var;
  s16 flagB;
  f32 weight;
  f32 computed;
  record = arg1;
  for (;;)
  {
    item = record + 8;
    record += 0x50;
    indexA = *((s16 *) item);
    if (indexA == (-1))
    {
      break;
    }
    indexB = *((s16 *) (item + 2));
    flagA = *((s16 *) (item + 4));
    flagB = *((s16 *) (item + 6));
    weight = *((f32 *) (item + 8));
    objA = arg1 + (indexA * 0x50);
    if ((*((u16 *) (objA + 0x4A))) != 0)
    {
      flagA = 0;
    }
    objB = arg1 + (indexB * 0x50);
    new_var = (u16 *) (objB + 0x4A);
    if ((*new_var) != 0)
    {
      flagB = 0;
    }
    if ((flagB != 0) || (flagA != 0))
    {
      posA = (f32 *) (objA + 0x14);
      posB = (f32 *) (objB + 0x14);
      computed = Model_GetVertexBaseDistance(posA, posB);
      Model_ApplyLinkSpring(posA, posB, weight, computed, arg3);
    }
  }

}

extern void Model_ApplyLinkSpringWithOffset(f32 *, f32 *, f32, f32, f32);
/**
 * Same walk as Model_ApplyVertexLinks, applying Model_ApplyLinkSpringWithOffset (moves the base position and the
 * offset) to each enabled pair. Called by Model_UpdateVertexPositions.
 */
void Model_ApplyVertexLinksWithOffset(void *arg0, u8 *arg1, void *arg2, f32 arg3)
{
  u8 *record;
  u8 *item;
  u8 *objA;
  u8 *objB;
  f32 *posA;
  f32 *posB;
  s16 indexA;
  s16 indexB;
  s16 flagA;
  u16 *new_var;
  s16 flagB;
  f32 weight;
  f32 computed;
  record = arg1;
  for (;;)
  {
    item = record + 8;
    record += 0x50;
    indexA = *((s16 *) item);
    if (indexA == (-1))
    {
      break;
    }
    indexB = *((s16 *) (item + 2));
    flagA = *((s16 *) (item + 4));
    flagB = *((s16 *) (item + 6));
    weight = *((f32 *) (item + 8));
    objA = arg1 + (indexA * 0x50);
    if ((*((u16 *) (objA + 0x4A))) != 0)
    {
      flagA = 0;
    }
    objB = arg1 + (indexB * 0x50);
    new_var = (u16 *) (objB + 0x4A);
    if ((*new_var) != 0)
    {
      flagB = 0;
    }
    if ((flagB != 0) || (flagA != 0))
    {
      posA = (f32 *) (objA + 0x14);
      posB = (f32 *) (objB + 0x14);
      computed = Model_GetVertexBaseDistance(posA, posB);
      Model_ApplyLinkSpringWithOffset(posA, posB, weight, computed, arg3);
    }
  }

}

/* Adds arg2 to the height of every remapped vertex whose class is not rigid (0) or blended (1). */
// PORT: Memmap_GetSegmentVaddr is declared in memmap.h
void Model_OffsetVertexHeights(u8 *arg0, u8 *arg1, f32 arg2) {
    s16 *classes;
    s16 *indices;
    s32 cls;
    s32 i;
    u16 count;
    u8 *record;

    classes = (s16 *)Port_FlameTable(*(u32 *)(arg0 + 0x10));
    indices = (s16 *)Port_FlameTable(*(u32 *)(arg0 + 0x14));
    count = *(u16 *)(arg0 + 4);
    record = arg1;
    i = 0;
    while (i < count) {
        cls = Model_GetVertexClass(classes, i);
        if ((cls != 0) && (cls != 1) && (i == *indices)) {
            *(f32 *)(record + 0x24) += arg2;
        }
        i++;
        record += 0x50;
        indices++;
    }
}

// PORT: Memmap_GetSegmentVaddr is declared in memmap.h
void Model_OffsetVertexHeightsByClass(u8 *arg0, u8 *arg1, f32 arg2) {
    s16 *classes;
    s16 *indices;
    s32 cls1;
    s32 cls2;
    s32 i;
    u16 count;
    u8 *record;
    u8 *target;
    int new_var;

    classes = (s16 *)Port_FlameTable(*(u32 *)(arg0 + 0x10));
    new_var = 0x14;
    indices = (s16 *)Port_FlameTable(*(u32 *)(arg0 + new_var));
    count = *(u16 *)(arg0 + 4);
    record = arg1;
    i = 0;
    while (i < count) {
        cls1 = Model_GetVertexClass(classes, i);
        if ((cls1 != 0) && (i == *indices)) {
            cls2 = Model_GetVertexHeightMode(classes, i);
            switch (cls2) {
            case 1:
                target = record + new_var;
                *(f32 *)(target + 0x10) += arg2;
                break;
            case 2:
                target = record + new_var;
                *(f32 *)(target + 0x10) += arg2 * 0.25f;
                break;
            }
        }
        i++;
        record += 0x50;
        indices++;
    }
}

/* Same as Model_OffsetVertexHeightsByClass but written per axis: adds arg2 to the height of class mode 1
 * vertices and arg2 / 4 to mode 2 vertices (x and z get + 0). Called from case 11 of
 * Model_UpdateVertexPositions with 160.0f. */
void Model_OffsetVertexHeightsByClassXYZ(u8 *arg0, u8 *arg1, f32 arg2, void *arg3)
{
  s16 *classes;
  s16 *indices;
  s32 cls1;
  s32 cls2;
  float new_var2;
  s32 i;
  u16 count;
  u8 *record;
  f32 new_var3;
  u8 *target;
  int new_var;
  classes = (s16 *) Port_FlameTable(*((u32 *) (arg0 + 0x10)));
  if (1)
  {
  }
  if (1)
  {
    if (1)
    {
    }
  }
  if (1)
  {
  }
  if (1)
  {
  }
  if (1)
  {
  }
  new_var2 = 0.25f;
  new_var = 0x14;
  indices = (s16 *) Port_FlameTable(*((u32 *) (arg0 + new_var)));
  count = *((u16 *) (arg0 + 4));
  record = arg1;
  i = 0;
  new_var3 = arg2;
  while (i < count)
  {
    cls1 = Model_GetVertexClass(classes, i);
    if ((cls1 != 0) && (i == (*indices)))
    {
      cls2 = Model_GetVertexHeightMode(classes, i);
      switch (cls2)
      {
        case 1:
          target = record + new_var;
          *((f32 *) (target + 0xC)) += new_var3 * ((f32) 0);
          *((f32 *) (target + 0x10)) += new_var3 * ((f32) 1);
          *((f32 *) (target + 0x14)) += new_var3 * ((f32) 0);
          break;

        case 2:
          target = record + new_var;
          *((f32 *) (target + 0xC)) += (new_var3 * new_var2) * ((f32) 0);
          *((f32 *) (target + 0x10)) += (new_var2 * arg2) * ((f32) 1);
          *((f32 *) (target + 0x14)) += (new_var3 * new_var2) * ((f32) 0);
          break;

      }

    }
    i++;
    record += 0x50;
    indices++;
  }

}

// Close to Pokemon Stadium's func_80035FA8 (src/33FE0.c); GS vertices are 0x50
// bytes with the blend block at 0x14, and the vertex count is read once before the loop.
// D_800A59B0 is the near-zero cutoff (1e-4f) and D_800A59B4 the per-frame offset decay
// (0.3f); they are copied to locals in the loop guard because this file's rodata is
// still in asm/us/data/A6500.rodata.s, so float literals cannot be used yet.
void Model_ApplyVertexOffsets(ModelSegmentAnimDesc *segment, ModelAnimVertex *vertices) {
    f32 divisor;
    s16 *classes;
    s16 *remap;
    s32 i;
    f32 cutoff;
    f32 decay;
    s32 count;
    VertexPosBlend *blend;
    ModelAnimVertex *vertex;

    vertex = vertices;
    classes = (s16 *)Port_FlameTable(segment->tableSegment);
    remap = (s16 *)Port_FlameTable(segment->remapSegment);
    count = (u16)segment->vertexCount;

    i = 0;
    if (count > 0) {
        cutoff = 0.0001f;
        decay = 0.3f;
        do {
            blend = &vertex->position;
            if ((Model_GetVertexClass(classes, i) != 0) && (i == *remap)) {
                if (Math_FAbs(blend->offset.x) < cutoff) {
                    blend->offset.x = 0.0f;
                    // FAKE: swaps the f22/f24 allocation of cutoff and 0.0f; diff score 40 without it.
                    if (1) {} if (1) {}
                }
                if (Math_FAbs(blend->offset.y) < cutoff) {
                    blend->offset.y = 0.0f;
                }
                if (Math_FAbs(blend->offset.z) < cutoff) {
                    blend->offset.z = 0.0f;
                }
                if ((s32)blend->drawGroup > 0) {
                    divisor = (f32)blend->drawGroup;
                    blend->base.x = blend->base.x + (blend->offset.x / divisor);
                    blend->base.y = blend->base.y + (blend->offset.y / divisor);
                    blend->base.z = blend->base.z + (blend->offset.z / divisor);
                    blend->offset.x = blend->offset.x - (decay * blend->offset.x);
                    blend->offset.y = blend->offset.y - (decay * blend->offset.y);
                    blend->offset.z = blend->offset.z - (decay * blend->offset.z);
                } else {
                    blend->base.x = blend->base.x + blend->offset.x;
                    blend->base.y = blend->base.y + blend->offset.y;
                    blend->base.z = blend->base.z + blend->offset.z;
                    blend->offset.x = blend->offset.x - (decay * blend->offset.x);
                    blend->offset.y = blend->offset.y - (decay * blend->offset.y);
                    blend->offset.z = blend->offset.z - (decay * blend->offset.z);
                }
            }
            blend->drawGroup = 0;
            vertex++;
            remap++;
        } while (++i != count);
    }
}

/* Per-frame soft body update for the model's segment type: positions the vertices from the
 * transforms arg1, then runs the type's offset, link and normal passes. */
void Model_UpdateVertexPositions(void *arg0, f32 (*arg1)[4]) {
    ModelSegmentAnimDesc *segment;
    s32 pad; // FAKE: preserves the original stack layout.
    s32 count;
    s32 i;
    s32 target;
    s16 *remap;
    s16 *cursor;

    segment = (ModelSegmentAnimDesc *)Port_FlameSegment(arg0); // PORT: was the address at +4
    count = *(u16 *)((u8 *)segment + 4);
    switch (*(u16 *)segment) {
    case 3:
        Model_UpdateAnchoredVertexPositions(segment, arg1, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_OffsetVertexHeights((u8 *)segment, (u8 *)((u8 *)arg0 + 0x40), -10.0f);
        Model_ComputeVertexNormals(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ApplyVertexOffsets(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ApplyVertexLinks(segment, (u8 *)((u8 *)arg0 + 0x40), arg0, 0.7f);
        break;
    case 4:
        Model_UpdateAnchoredVertexPositions(segment, arg1, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_OffsetVertexHeights((u8 *)segment, (u8 *)((u8 *)arg0 + 0x40), -10.0f);
        Model_ComputeVertexNormals(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ApplyVertexOffsets(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        break;
    case 13:
        Model_UpdateAnchoredVertexPositions(segment, arg1, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ComputeVertexNormals(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        break;
    case 12:
        Model_UpdateAnchoredVertexPositions(segment, arg1, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_OffsetVertexHeights((u8 *)segment, (u8 *)((u8 *)arg0 + 0x40), -10.0f);
        Model_ComputeVertexNormals(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ApplyVertexOffsets(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ApplyVertexLinks(segment, (u8 *)((u8 *)arg0 + 0x40), arg0, 0.7f);
        break;
    case 14:
        Model_UpdateAnchoredVertexPositionsWeighted(segment, arg1, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ComputeVertexNormals(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ApplyVertexOffsets(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ApplyVertexLinks(segment, (u8 *)((u8 *)arg0 + 0x40), arg0, 0.7f);
        break;
    case 10:
        Model_UpdateAnchoredVertexPositions(segment, arg1, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_OffsetVertexHeightsByClass((u8 *)segment, (u8 *)((u8 *)arg0 + 0x40), 160.0f);
        Model_ApplyVertexOffsets(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ApplyVertexLinksWithOffset(segment, (u8 *)((u8 *)arg0 + 0x40), arg0, 1.0f);
        break;
    case 11:
        Model_UpdateAnchoredVertexPositions(segment, arg1, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_OffsetVertexHeightsByClassXYZ((u8 *)segment, (u8 *)((u8 *)arg0 + 0x40), 160.0f, arg0);
        Model_ApplyVertexOffsets(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ApplyVertexLinksWithOffset(segment, (u8 *)((u8 *)arg0 + 0x40), arg0, 1.0f);
        break;
    case 1:
        Model_UpdateAnchoredVertexPositions(segment, arg1, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ComputeVertexNormals(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ApplyVertexOffsets(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        break;
    case 2:
        Model_UpdateAnchoredVertexPositions(segment, arg1, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_OffsetVertexHeights((u8 *)segment, (u8 *)((u8 *)arg0 + 0x40), -10.0f);
        Model_ComputeVertexNormals(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ApplyVertexOffsets(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        break;
    case 5:
        Model_UpdateAnchoredVertexPositions(segment, arg1, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ComputeVertexNormals(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ApplyVertexOffsets(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        break;
    case 6:
        Model_UpdateAnchoredVertexPositions(segment, arg1, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ComputeVertexNormals(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        Model_ApplyVertexOffsets(segment, (ModelAnimVertex *)((u8 *)arg0 + 0x40));
        break;
    default:
        return;
    }

    remap = (s16 *)Port_FlameTable(segment->remapSegment);
    if (count > 0) {
        ModelAnimVertex *v = (ModelAnimVertex *)((u8 *)arg0 + 0x40);
        ModelAnimVertex *src;
        ModelAnimVertex *dst;
        cursor = remap;
        i = 0;
    loop:
        target = *cursor;
        if (target != i) {
            src = target + v;
            dst = i + v;
            dst->position.base.x = src->position.base.x;
            dst->position.base.y = src->position.base.y;
            dst->position.base.z = src->position.base.z;
            dst->position.color.x = src->position.color.x;
            dst->position.color.y = src->position.color.y;
            dst->position.color.z = src->position.color.z;
            dst->position.unk_30[4] = src->position.unk_30[4];
        }
        i++;
        cursor++;
        if (i != count) {
            goto loop;
        }
    }
}

// Stadium 1 Model_WriteVtxBuffer. The per-iteration `v` copy (block-scoped) is what lets
// IDO unroll the loop 4x as retail does; the hoisted count `n` keeps it from being reloaded.
void Model_WriteVtxBuffer(Model_8006FF80 *model, Vtx *vtxBuf) {
    ModelSegment_8006FF80 *segment;
    ModelVertex_8006FF80 *mvtx;
    Vtx *vtx;
    s32 i;
    s32 n;

    segment = (ModelSegment_8006FF80 *)Port_FlameSegment(model); // PORT: was model->modelSegment
    if ((s32)segment->type >= 0xF) {
        return;
    }
    mvtx = &model->mvtx;
    vtx = vtxBuf;
    n = segment->vertexCount;
    for (i = 0; i < n; i++) {
        Vtx *v = vtx;
        v->v.ob[0] = (s16)(mvtx->position.base.x * 10.0f);
        v->v.ob[1] = (s16)(mvtx->position.base.y * 10.0f);
        v->v.ob[2] = (s16)(mvtx->position.base.z * 10.0f);
        v->v.cn[0] = (s16)mvtx->position.color.x;
        v->v.cn[1] = (s16)mvtx->position.color.y;
        v->v.cn[2] = (s16)mvtx->position.color.z;
        v->v.tc[0] = mvtx->position.texS;
        v->v.tc[1] = mvtx->position.texT;
        v->v.cn[3] = mvtx->position.alpha;
        vtx++;
        mvtx++;
    }
}

// PORT: Memmap_GetSegmentVaddr is declared in memmap.h
extern void Model_WriteVtxBuffer();
Gfx *Model_Draw(Gfx *arg0, void *arg1, void *arg2) { // PORT: arg2 is the vertex buffer (was s32)
    void *segment;
    segment = Port_FlameSegment(arg1); // PORT: was the address at +4, truncated to 32 bits
    if (*(u16 *)segment >= 0xF) {
        return arg0;
    }
    Model_WriteVtxBuffer(arg1, arg2);
    gMoveWd(arg0++, G_MW_SEGMENT, 0x38, arg2);
    gSPMatrix(arg0++, &D_80129038, G_MTX_PUSH);
    gSPDisplayList(arg0++, (uintptr_t)*(u32 *)((u8 *)segment + 0x1C)); // PORT: an N64 address (was read as a pointer)
    gSPPopMatrixN(arg0++, G_MTX_MODELVIEW, 1);
    return arg0;
}

// PORT: Util_ConvertAddrToVirtAddr is declared in memmap.h
// PORT: D_8009491C (the current model part) is declared in geo.h
s16 ModelRenderer_GetObjectType(void) {
    s16 result;
    result = ((S1_unk_D_86002F58_004_000 *)((void *)D_8009491C))->modelId; // PORT: typed (was N64 offset 0x1A)
    return result;
}

// PORT: ModelAnim_GetAnimatedModelState is declared in 229E0.h (returns void *)
extern s16 D_80129078;
extern void func_81003ECC(void *);
/**
 * Resets the model state for node arg0: clears the initialized flag (unk_02) of its three model entries and the state,
 * zeroes D_80129078, then calls the fragment function resolved by Util_ConvertAddrToVirtAddr(func_81003ECC) if one is
 * loaded. Skipped for node type 0xDB.
 * This makes ModelRenderer_UpdateModel rebuild the entry with Model_Initialize on the next draw.
 * Called by Model_InitDisplayObject (//@src/3FBE0.c).
 * Evidence: ModelRenderer_UpdateModel sets entry unk_02 to 1 after Model_Initialize and rebuilds while it is 0.
 * Runtime (pj64-pokestadium-debug US): hit from Model_InitDisplayObject on the Battle Now team select screen.
 */
// PORT: arg0 is the model part (S1_unk_D_86002F58_004_000: modelId was read at N64 offset 0x1A). The state is the
// particle header in the loaded model data (raw big-endian): its three words at 0xC are N64 addresses (were
// dereferenced as truncated host pointers). The stores are zeros, the same in either byte order.
void ModelRenderer_ResetModelState(void *arg0)
{
  u16 *state = ModelAnim_GetAnimatedModelState(arg0);
  s16 *result;
  if (state != 0)
  {
    s32 i;
    if (((S1_unk_D_86002F58_004_000 *)arg0)->modelId != 0xDB)
    {
      for (i = 0; i < 3; i++)
      {
        u8 *entry = (u8 *)Util_ConvertAddrToVirtAddr(Port_ReadBE32((u8 *)state + 0xC + i * 4));
        *((s16 *) (entry + 2)) = 0;
      }

      *((s16 *) (((u8 *) state) + 2)) = 0;
      D_80129078 = 0;
      result = Util_ConvertAddrToVirtAddr((uintptr_t)func_81003ECC);
      if (result != 0)
      {
        ((void (*)(void *)) result)(arg0);
      }
    }
  }
}

// PORT: ModelAnim_GetAnimatedModelState is declared in 229E0.h
// PORT: D_80094904 (u16) is declared in 229E0.h
extern void func_81003F44(void);
/* Geo node callback: starts a new animation frame for the animated model texture (counts frames,
 * notes whether the global frame counter moved) and runs the fragment's step function func_81003F44. */
void ModelRenderer_AdvanceFrame(void *arg0) {
    u16 *state = ModelAnim_GetAnimatedModelState(arg0);

    if ((state != NULL) && (((S1_unk_D_86002F58_004_000 *)arg0)->modelId != 0xDB)) { // PORT: typed (was N64 offset 0x1A)
        state[0] = 0;
        state[1]++;
        if (state[2] == D_80094904) {
            state[3] = 0;
        } else {
            state[3] = 1;
        }
        state[2] = D_80094904;
        ((void (*)(void))Util_ConvertAddrToVirtAddr((uintptr_t)func_81003F44))();
    }
}

extern s16 D_80129078; void func_80070860(void *arg0) { D_80129078++; } // PORT: arg0 is the display object (was s32)

extern void MtxF_Copy(u32 *, u32 *);
// PORT: GeoRender_GetRelativeMatrix is declared in 229E0.h (returns void *)
extern void Model_Initialize();
extern void Model_UpdateVertexPositions();
void Model_ApplyCameraBillboard(f32 arg0[4][4]);
/* Updates the soft body of the current animated texture model: initializes it on its first frame
 * or when the state asks for it, otherwise updates its vertex positions from the current matrices. */
void ModelRenderer_UpdateModel(void) {
    u16 *state;
    u8 *entry;
    f32 scaleMtx[4][4];

    state = ModelAnim_GetAnimatedModelState((void *)D_8009491C);
    if (state != NULL) {
        // PORT: the entry's N64 address in the model data (was read as a host pointer, 8 bytes)
        entry = (u8 *)Util_ConvertAddrToVirtAddr(Port_ReadBE32((u8 *)state + 0xC + (s16)*state * 4));
        MtxF_Copy(D_80129120[0], GeoRender_GetRelativeMatrix(0));
        Model_StripMatrixRotation(D_80129120);
        Model_ApplyCameraBillboard(D_80129120);
        if ((*(s16 *)(entry + 2) == 0) || (*(s16 *)((u8 *)state + 6) == 0)) {
            guScaleF(scaleMtx, 1.0f, 1.0f, 1.0f);
            Model_Initialize(entry, D_80129080, D_80129120, D_8009F3B0, scaleMtx);
            *(s16 *)(entry + 2) = 1;
        } else {
            Model_UpdateVertexPositions(entry, D_80129120);
        }
    }
}

// PORT: Gfx_AllocDisplayList is declared in port_types.h
extern Gfx *Model_Draw(Gfx *, void *, void *);
// PORT: D_8009F3D0 is the identity Mtx that follows the 0x20-byte mesh template D_8009F3B0 in ROM (integer halves
// 0x00010000 on the diagonal, fractions 0). The decomp declares D_8009F3B0 as f32[4][4], so the lifter's copy stops
// half way through the matrix and the alias reads past it; the host builds the same identity instead.
static Mtx *Port_FlameIdentityMtx(void) {
    static Mtx identity;
    static s32 ready;
    MtxF unit;
    if (!ready) {
        MtxF_Identity((f32 *)&unit);
        MtxF_ToFixed(&identity, &unit);
        ready = 1;
    }
    return &identity;
}

/* Draws the current animated texture model with its material colors into display list arg0.
 * Returns the advanced display list pointer. */
Gfx *ModelRenderer_Draw(Gfx *arg0) {
    s16 *state;
    void *entry;
    void *matrix; // PORT: a pointer (was 32-bit)
    Gfx *gfx;

    state = (s16 *)ModelAnim_GetAnimatedModelState((void *)D_8009491C);
    if (state == NULL) {
        return arg0;
    }
    if (Port_Gags_HidesFlame(((S1_unk_D_86002F58_004_000 *)D_8009491C)->modelId)) { // PORT: Baldtres
        (*state)++;
        return arg0;
    }
    entry = (void *)Util_ConvertAddrToVirtAddr(Port_ReadBE32((u8 *)state + 0xC + (s16)*state * 4)); // PORT: was ((void **)state)[n + 3]
    matrix = Gfx_AllocDisplayList(0xA0);
    gSPMatrix(arg0++, Port_FlameIdentityMtx(), G_MTX_LOAD | G_MTX_PUSH); // PORT: was D_8009F3D0
    gfx = ModelRenderer_SetupSlotColors(arg0);
    gfx = Model_Draw(gfx, entry, matrix);
    gSPPopMatrixN(gfx++, G_MTX_MODELVIEW, 1);
    gSPDisplayList(gfx++, D_8009F410);
    (*state)++;
    return gfx;
}

/* Emits the model's material setup: prim alpha from the model and a per-species prim/env color,
 * with the default env color flickering on the global frame counter. */
Gfx *ModelRenderer_SetupSlotColors(Gfx *gfx) {
    u8 material_alpha;

    material_alpha = ((S1_unk_D_86002F58_004_000 *)D_8009491C)->materialAlpha; // PORT: typed (was N64 offset 29)
    gSPDisplayList(gfx++, D_8009F448);
    switch (((S1_unk_D_86002F58_004_000 *)D_8009491C)->modelId) { // PORT: typed (was N64 offset 26)
        default:
            gDPSetPrimColor(gfx++, 0, material_alpha, 255, 255, 255, 255);
            gDPSetEnvColor(gfx++, 180 - (D_80094904 % 8) * 10, 32, 0, 0);
            break;
        case 146:
            gDPSetPrimColor(gfx++, 0, material_alpha, 255, 255, 255, 200);
            gDPSetEnvColor(gfx++, 255, 32, 0, 0);
            break;
        case 126:
            gDPSetPrimColor(gfx++, 0, material_alpha, 255, 255, 5, 255);
            gDPSetEnvColor(gfx++, 255, 32, 0, 0);
            break;
    }
    return gfx;
}

f32 Math_AbsF32(f32 arg0) { if ((f64)arg0 < 0.0) { arg0 = -arg0; } return arg0; }

void Vec3f_CrossProductComponents(f32 a0, f32 a1, f32 a2, f32 a3, f32 a4, f32 a5,
                   f32 *o0, f32 *o1, f32 *o2) {
    *o0 = (a1 * a5) - (a2 * a4);
    *o1 = (a2 * a3) - (a0 * a5);
    *o2 = (a0 * a4) - (a1 * a3);
}

/* Normalizes the vector (*arg0, *arg1, *arg2) in place; a zero vector is left unchanged. */
void Math_NormalizeXYZ(f32 *arg0, f32 *arg1, f32 *arg2) { f32 x = *arg0; f32 y = *arg1; f32 z = *arg2; f32 length = sqrtf(x * x + y * y + z * z); if (length > 0.0f) { x /= length; y /= length; z /= length; } *arg0 = x; *arg1 = y; *arg2 = z; }

extern s16 MathUtil_Atan2s(f32, f32);
extern void guTranslate(Mtx *, f32, f32, f32);
extern void guMtxCatL(Mtx *, Mtx *, Mtx *);
// Writes to mtx a translation to (arg1, arg2, arg3) followed by rotations that aim along the
// direction to (arg4, arg5, arg6): heading about -Y, then elevation about +X, each converting
// a MathUtil_Atan2s angle with a D_800A59F0/D_800A59F8 (D_800A5A00/D_800A5A08) ratio.
// Same body as Pokemon Stadium 1 Mtx_BuildTranslatedDirectionRotation (src/gallery.c there);
// guRotate sits where S1 calls guRotate (same arguments).
void Mtx_BuildTranslatedDirectionRotation(Mtx *mtx, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6) {
    f32 sp10C;
    f32 sp108;
    struct { f32 x, y, z; } direction;
    Mtx spB8;
    Mtx sp78;
    Mtx sp38;

    direction.x = arg4 - arg1;
    direction.z = arg6 - arg3;
    sp108 = (f32) (((f64) (f32) MathUtil_Atan2s(-direction.z, direction.x) * 360.0) / 65535.0);
    direction.y = arg5 - arg2;
    sp10C = (f32) (((f64) (f32) MathUtil_Atan2s(-direction.y, sqrtf((direction.x * direction.x) + (direction.z * direction.z))) * D_800A5A00) / D_800A5A08);
    guTranslate(&spB8, arg1, arg2, arg3);
    guRotate(&sp78, sp108, 0.0f, -1.0f, 0.0f);
    guMtxCatL(&sp78, &spB8, &spB8);
    guRotate(&sp38, sp10C, 1.0f, 0.0f, 0.0f);
    guMtxCatL(&sp38, &spB8, &spB8);
    *mtx = spB8;
}

/* Writes the transpose of arg1's 3x3 rotation part into arg0, scaling output row i by the length of
 * input row i, with no translation. */
void MtxF_TransposeRotation(f32 *arg0, f32 *arg1) {
    f32 r0;
    f32 r1;
    f32 r2;

    r0 = sqrtf((arg1[0] * arg1[0]) + (arg1[1] * arg1[1]) + (arg1[2] * arg1[2]));
    r1 = sqrtf((arg1[4] * arg1[4]) + (arg1[5] * arg1[5]) + (arg1[6] * arg1[6]));
    r2 = sqrtf((arg1[8] * arg1[8]) + (arg1[9] * arg1[9]) + (arg1[10] * arg1[10]));
    arg0[0] = arg1[0] * r0;
    arg0[1] = arg1[4] * r0;
    arg0[2] = arg1[8] * r0;
    arg0[3] = 0;
    arg0[4] = arg1[1] * r1;
    arg0[5] = arg1[5] * r1;
    arg0[6] = arg1[9] * r1;
    arg0[7] = 0;
    arg0[8] = arg1[2] * r2;
    arg0[9] = arg1[6] * r2;
    arg0[10] = arg1[10] * r2;
    arg0[11] = 0;
    arg0[12] = 0;
    arg0[13] = 0;
    arg0[14] = 0;
    arg0[15] = 1.0f;
}

/* Stores the lengths of the first three rows of 4x4 float matrix `arg0` (its X, Y and Z scale) in `arg1`[0..2]. Used by Model_StripMatrixRotation. */
void MtxF_GetScale(f32 *arg0, f32 *arg1) {
    f32 x0 = arg0[0];
    f32 y0 = arg0[1];
    f32 z0 = arg0[2];
    f32 x1 = arg0[4];
    f32 y1 = arg0[5];
    f32 z1 = arg0[6];
    f32 x2 = arg0[8];
    f32 y2 = arg0[9];
    f32 z2 = arg0[10];
    arg1[0] = sqrtf((x0 * x0) + (y0 * y0) + (z0 * z0));
    arg1[1] = sqrtf((x1 * x1) + (y1 * y1) + (z1 * z1));
    arg1[2] = sqrtf((x2 * x2) + (y2 * y2) + (z2 * z2));
}

/**
 * Strips the rotation from a 4x4 matrix in place: measures the scale with MtxF_GetScale, takes the translation by
 * transforming the origin, and rebuilds the matrix as scale * translation.
 * Called by ModelRenderer_UpdateModel (//@src/6E850.c).
 * The name restates the code.
 */
void Model_StripMatrixRotation(f32 arg0[4][4]) {
    u8 pad[12];
    f32 x;
    f32 y;
    f32 z;
    f32 translateMtx[4][4];
    f32 scaleMtx[4][4];
    f32 scale[3];

    MtxF_GetScale((f32 *)arg0, scale);
    guScaleF(scaleMtx, scale[0], scale[1], scale[2]);
    guMtxXFMF(arg0, 0.0f, 0.0f, 0.0f, &x, &y, &z);
    guTranslateF(translateMtx, x, y, z);
    guMtxCatF(scaleMtx, translateMtx, arg0);
}

/**
 * Pre-multiplies the matrix by a rotation matrix built by MtxF_TransposeRotation from the camera node's matrix
 * (D_80094908->unk_60), which transposes the camera's 3x3 block, so the model ends up facing the camera (billboard).
 * Called by ModelRenderer_UpdateModel (//@src/6E850.c).
 * Evidence: D_80094908 is the node whose matrix and lookat GeoRender emits with gSPMatrix and gSPLookAt
 * (//@src/39C70.c), and ModelRenderer_UpdateModel calls this right after Model_StripMatrixRotation.
 */
// PORT: D_80094908 is declared in 229E0.h (void *)
void Model_ApplyCameraBillboard(float arg0[4][4]) {
    float temp[18];
    MtxF_TransposeRotation((float (*)[4])(temp + 1), (f32 *)&((S1_unk_D_86002F34_00C *)D_80094908)->unk_60.mtxf); // PORT: typed (was N64 offset 0x64, the view matrix)
    guMtxCatF((float (*)[4])(temp + 1), arg0, arg0);
}

void Gfx_SetCombineMode(Gfx* arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7, s32 arg8, s32 arg9, s32 arg10, s32 arg11, s32 arg12, s32 arg13, s32 arg14, s32 arg15, s32 arg16) {
    gDPSetCombine(arg0++, GCCc0w0(arg1, arg3, arg5, arg7) | GCCc1w0(arg9, arg11), GCCc0w1(arg2, arg4, arg6, arg8) | GCCc1w1(arg10, arg13, arg15, arg12, arg14, arg16));
}

/**
 * Empty function.
 * No caller in code or data found statically.
 */
void func_800711A8(void) {
}

/* Stub that returns 0. DoubleTextureTrail_DrawAll scrolls the trail textures only while it returns 0, so they always scroll. */
s32 func_800711B0(void) { return 0; }

/**
 * Spins in nested counting loops (8 x 2 iterations) and does nothing else; the argument is unused.
 * No caller in code or data found statically.
 */
// karodo
// No caller in the US build: no C, asm or ROM-table reference (static scan of a382167).
void func_800711B8(s32 arg0)
{
  s32 var_v0;
  s32 var_v1;
 do { var_v0 = 0; do { var_v1 = 0; loop_2: var_v1 += 1; if (var_v1 != 2) { goto loop_2; } var_v0 += 1; } while (var_v0 != 8); } while (0);
}

/**
 * Counts a local variable up to 4 and returns; the argument is unused.
 * No caller in code or data found statically.
 */
// karodo
// No caller in the US build: no C, asm or ROM-table reference (static scan of a382167).
void func_800711EC(s32 arg0) {
    s32 var_v0;

    var_v0 = 0;
loop_1:
    var_v0 += 1;
    if (var_v0 != 4) {
        goto loop_1;
    }
    return;
}
