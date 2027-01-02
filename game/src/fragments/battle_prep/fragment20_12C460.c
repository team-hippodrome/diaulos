#include "global.h"
#include "fragment20.h"
#include "controller.h"
#include <stdio.h>
#include "enhancements/enhancements.h" // PORT: infinite continues glitch fix
#include "mod_cups.h" // PORT: custom cups
#include "mod_rentals.h" // PORT: a custom cup's Pokémon among the rentals
extern s32 D_826153D4, D_826153D8, D_826153DC;

extern s16 D_8261575C, D_82615760, D_82615764;
extern s32 D_826153C8, D_826153CC;
extern s32 D_826155F4, D_826155F8, D_826155FC;
extern s32 BattleSetup_IsLastBattleIndex(s32, s32);
extern f32 D_80087E50[], D_80088E50[];

extern u32 osSetIntMask(u32 arg0);

extern u32 Port_ReadCartHalfLow(u32 offset); // src/port/os_devices.cpp
s32 func_82604390(s32 arg0) {
    OSIntMask old_mask;

    old_mask = osSetIntMask(OS_IM_NONE);
    // Anti-piracy: the cartridge word at ROM 0x800 must end in 0x0001, or the menu's pick (e.g. "Keep battling? /
    // Continue" in the cups) becomes -128 and the game leaves to White City. PORT: the cartridge bus read is the ROM
    // image's word (Port_ReadCartHalfLow), as in fragment22's func_82700DD0; the port's PI registers read 0
    if (!(IO_READ(PI_STATUS_REG) & (PI_STATUS_DMA_BUSY | PI_STATUS_IO_BUSY)) && (Port_ReadCartHalfLow(0x800) & 0xFFFF) != 1) {
        arg0 = -0x80;
    }
    osSetIntMask(old_mask);
    return arg0;
}
void func_826043F8(s16 *arg0, s16 *arg1, s32 arg2, s32 arg3) {
    s16 result;
    s16 subresult;
    s32 type;
    s32 value;

    result = -1;
    subresult = -1;
    type = arg2 & 0xFF00;
    switch (type) {
    case 0x0:
        value = arg2 & 0xFF;
        switch (value) {
        case 0:
            result = 0x6E;
            subresult = 1;
            break;
        case 1:
            result = 0x6E;
            subresult = 4;
            break;
        case 2:
            result = 0x6E;
            subresult = 2;
            break;
        case 3:
            result = 0x6E;
            subresult = 6;
            break;
        case MOD_CUP_MODE: // PORT: a custom cup has no picture of its name (func_82613B48 writes it), only BATTLE's file
            result = 0x6E;
            break;
        }
        break;
    case 0x100:
        result = 0x5C;
        subresult = 0;
        break;
    case 0x700:
        result = 0x63;
        subresult = 0;
        break;
    case 0x200:
        result = 0x5D;
        subresult = 0;
        break;
    case 0x300:
        switch (arg3) {
        case 5:
            result = 0x60;
            subresult = 5;
            break;
        case 6:
            result = 0x60;
            subresult = 4;
            break;
        case 7:
            result = 0x60;
            subresult = 6;
            break;
        case 8:
            result = 0x60;
            subresult = 2;
            break;
        case 9:
            result = 0x60;
            subresult = 7;
            break;
        case 10:
            result = 0x60;
            subresult = 0;
            break;
        case 11:
            result = 0x6B;
            subresult = 1;
            break;
        case 12:
            result = 0x60;
            subresult = 1;
            break;
        case 13:
            result = 0x60;
            subresult = 3;
            break;
        case 14:
            result = 0x5E;
            subresult = 0;
            break;
        case 15:
            result = 0x72;
            subresult = 0;
            break;
        case 16:
            result = 0x62;
            subresult = 2;
            break;
        case 17:
            result = 0x62;
            subresult = 7;
            break;
        case 18:
            result = 0x62;
            subresult = 1;
            break;
        case 19:
            result = 0x62;
            subresult = 5;
            break;
        case 20:
            result = 0x62;
            subresult = 4;
            break;
        case 21:
            result = 0x62;
            subresult = 3;
            break;
        case 22:
            result = 0x62;
            subresult = 0;
            break;
        case 23:
            result = 0x62;
            subresult = 6;
            break;
        case 24:
            result = 0x6A;
            subresult = 0;
            break;
        }
        break;
    case 0x400:
        result = 0x6C;
        subresult = 0;
        break;
    case 0x500:
        result = 0x70;
        subresult = 1;
        break;
    case 0x600:
        result = 0x69;
        subresult = 0;
        break;
    }
    if (arg0 != NULL) {
        *arg0 = result;
    }
    if (arg1 != NULL) {
        *arg1 = subresult;
    }
}

void func_82604628(s16 *arg0, s32 arg1, s32 arg2) {
    s16 result;
    s32 type;
    s32 value;

    result = -1;
    type = arg1 & 0xFF00;
    switch (type) {
    case 0:
        result = 0x57;
        break;
    case 0x100:
    case 0x200:
    case 0x700:
        value = arg1 & 0xFF;
        switch (value) {
        case 0x10: result = 0x5B; break;
        case 0x20: result = 0x64; break;
        default: result = 0x6E; break;
        }
        break;
    case 0x300:
        switch (arg2) {
        case 0xF: result = 0x72; break;
        case 0x18: result = 0x6A; break;
        default: result = 0x6F; break;
        }
        break;
    }
    if (arg0 != NULL) *arg0 = result;
}

extern void func_826043F8(s16 *, s16 *, s32, s32);
extern s32 ResourceManager_LoadTextureFile(u16 arg0); // PORT: as defined in src/4CC20.c
s32 func_826046D0(s32 arg0, s32 arg1) {
    s16 value;
    s32 result;

    result = 0;
    func_826043F8(&value, 0, arg0, arg1);
    if (value >= 0) {
        result = ResourceManager_LoadTextureFile(value);
    }
    return result;
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void func_826043F8(s16 *, s16 *, s32, s32);
s32 func_82604720(void **arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 result;
    s16 value2;
    s16 value1;

    result = 0;
    func_826043F8(&value2, &value1, arg1, arg2);
    if (value2 >= 0) {
        if (value1 >= 0) {
            if (arg3 != 0) {
                arg0[0] = ResourceManager_GetTexture(0x71, 0);
                result = 1;
            }
            // PORT: in the castle's Cup format, the cup's name instead of the gym's
            void *cupName = Port_GlcCup_NamePicture((u16)arg1, arg2);
            arg0[result] = cupName != NULL ? cupName : ResourceManager_GetTexture((s32)value2, (s32)value1);
            result += 1;
        }
    }
    return result;
}

extern void func_82604628(s16 *, s32, s32);
extern s32 ResourceManager_LoadTextureFile(u16 arg0); // PORT: as defined in src/4CC20.c
s32 func_826047C4(s32 arg0, s32 arg1) {
    s16 value;
    s32 result;

    func_82604628(&value, arg0, arg1);
    if (value >= 0) {
        result = ResourceManager_LoadTextureFile(value);
        // PORT: the castle's Cup format also shows the Stadium cups' SEMIFINAL and FINAL BATTLE (func_82604A78)
        if (Port_GlcCup_InCup((u16)arg0, arg1) && !ResourceManager_LoadTextureFile(0x6E)) {
            result = 0;
        }
    } else {
        result = 1;
    }
    return result;
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
s32 func_82604814(void **arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 result;

    result = 0;
    switch (arg1) {
    case 1:
        arg0[0] = ResourceManager_GetTexture(0x57, 1);
        result = 1;
        break;
    case 2:
        arg0[0] = ResourceManager_GetTexture(0x57, 3);
        result = 1;
        break;
    case 3:
        arg0[0] = ResourceManager_GetTexture(0x57, 0);
        result = 1;
        break;
    case 4:
        arg0[0] = ResourceManager_GetTexture(0x57, 2);
        result = 1;
        break;
    }

    arg1 = arg2 + 1;
    if (arg3 != arg1) goto block_1;
    arg0[result] = ResourceManager_GetTexture(0x6E, 3);
    result = result + 1;
    goto end;

block_1:
    arg1 = arg2 + 2;
    if (arg3 != arg1) goto block_2;
    arg0[result] = ResourceManager_GetTexture(0x6E, 5);
    result = result + 1;
    goto end;

block_2:
    if (arg2 < 6) {
        arg0[result] = ResourceManager_GetTexture(0x6E, 0);
        result = result + 1;
        arg0[result] = ResourceManager_GetTexture(0x65, D_82615532[arg2]);
        result = result + 1;
    }

end:
    return result;
}

// PORT: ResourceManager_GetTexture is declared in port_types.h

s32 func_826049A0(void **arg0, s32 arg1) {
    s32 result;

    result = 0;
    switch (arg1 & 0xFF) {
    case 0:
        *arg0 = ResourceManager_GetTexture(0x6E, 1);
        result = 1;
        break;
    case 1:
        *arg0 = ResourceManager_GetTexture(0x6E, 4);
        result = 1;
        break;
    case 2:
        *arg0 = ResourceManager_GetTexture(0x6E, 2);
        result = 1;
        break;
    case 3:
        *arg0 = ResourceManager_GetTexture(0x6E, 6);
        result = 1;
        break;
    case 16:
        *arg0 = ResourceManager_GetTexture(0x5B, 0);
        result = 1;
        break;
    case 32:
        *arg0 = ResourceManager_GetTexture(0x64, 0);
        result = 1;
        break;
    }
    return result;
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
s32 func_82604A78(void **arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 result;
    s32 next;

    // PORT: the castle's Cup format has the Stadium cups' last two rounds (func_82604814's pictures). The castle's own
    // lines below only count to 6, and called the last fight of the 3rd cup BATTLE 1, the 5th's ELITE FOUR 1.
    if (Port_GlcCup_InCup(0x300, arg1) && arg2 + 2 >= arg3) {
        arg0[0] = ResourceManager_GetTexture(0x6E, arg2 + 1 == arg3 ? 3 : 5);
        return 1;
    }

    result = 0;
    switch (arg1) {
    case 15:
        arg0[0] = ResourceManager_GetTexture(0x72, 1);
        result = 1;
        break;
    case 11:
        arg0[0] = ResourceManager_GetTexture(0x6B, 0);
        result = result + 1;
        arg0[result] = ResourceManager_GetTexture(0x65, D_82615542[arg2]);
        result = result + 1;
        break;
    case 14:
        arg0[0] = ResourceManager_GetTexture(0x6F, 1);
        result = result + 1;
        arg0[result] = ResourceManager_GetTexture(0x65, D_82615542[arg2]);
        result = result + 1;
        break;
    case 24:
        arg0[0] = ResourceManager_GetTexture(0x6A, 1);
        result = 1;
        break;
    default:
        next = arg2 + 1;
        if (arg3 != next) goto indexed_default;
        arg0[0] = ResourceManager_GetTexture(0x6F, 0);
        result = 1;
        break;
indexed_default:
        if (arg2 >= 6) goto done_default;
        arg0[0] = ResourceManager_GetTexture(0x6F, 2);
        result = result + 1;
        arg0[result] = ResourceManager_GetTexture(0x65, D_82615542[arg2]);
        result = result + 1;
done_default:
        break;
    }
    return result;
}

// Returns the first free panel (type 0) of the arg1 panels at arg0.
BattlePrepPanel *func_82604C08(BattlePrepPanel *arg0, s32 arg1) {
    BattlePrepPanel *result = NULL;
    s32 index;

    for (index = 0; index < arg1; index++) {
        if (arg0[index].h.type == 0) {
            result = &arg0[index];
            break;
        }
    }
    return result;
}

// Returns the panel of type arg0 and index arg1 among the arg3 panels at arg2.
BattlePrepPanel *func_82604C40(s32 arg0, s32 arg1, BattlePrepPanel *arg2, s32 arg3) {
    BattlePrepPanel *result = NULL;
    s32 i;

    for (i = 0; i < arg3; i++) {
        if (arg0 == arg2[i].h.type && arg1 == arg2[i].h.index) {
            result = &arg2[i];
            break;
        }
    }
    return result;
}

s32 func_82604C98(LayoutEntry8261A490 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 var_v1 = -1;
    s32 var_v0;
    LayoutEntry8261A490 *var_a2;

    for (var_v0 = 0; var_v0 < arg1; var_v0++) {
        var_a2 = &arg0[var_v0];
        if ((arg2 == var_a2->type) && (arg3 == var_a2->index)) {
            var_v1 = var_v0;
            break;
        }
    }
    return var_v1;
}

s32 func_82604CF0(LayoutEntry8261A490 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    s32 result;
    s32 index;

    result = 0x29;
    index = func_82604C98(arg0, arg1, arg2, arg3);
    if (index >= 0) {
        result = arg0[index].offset + 0x29;
    }
    return result;
}

/* mkdraft:func_82604D40 begin */

extern s16 D_82615504[];

void func_82604D40(BattlePrepUi *arg0, BattlePrepPanel *arg1)
{
  BattlePrepPanelData1 *range;
  BattlePrepPanelHeader *desc = &arg1->h;
  u8 *state;
  s16 count;
  s32 quotient;
  s32 remainder;
  s32 is_first;
  s32 i;
  s32 j;
  s32 column;
  s16 offset;
  range = &arg1->u.d1;
  state = arg0->context->state;
  count = *((s16 *) (state + 0x88));
  quotient = (*((s16 *) (state + 0x88))) / 4;
  offset = arg0->unk_16;
  is_first = arg0->mode == 1;
  remainder = count % 4;
  desc->offset.unk_00 = 0;
  if (!(desc->index & 1))
  {
    desc->offset.unk_02 = -0x1E0;
  }
  else
  {
    desc->offset.unk_02 = 0x1E0;
  }
  desc->unk_18 = desc->offset;
  if (is_first)
  {
    range->unk_00 = 0;
  }
  else
  {
    range->unk_00 = 1;
  }
  if (quotient == desc->index)
  {
    range->sel = remainder;
  }
  else
  {
    range->sel = -1;
  }
  range->count = arg0->context->rowCount - (desc->index * 4);
  if (range->count < 0)
  {
    range->count = 0;
  }
  else
    if (range->count >= 5)
  {
    range->count = 4;
  }
  desc->width = (range->count * 134) + 18;
  desc->height = D_82615504[desc->type];
  desc->pos.unk_00 = ((0x22A - desc->width) / 2) + 0x2C;
  if (is_first)
  {
    desc->pos.unk_02 = 0xF0 - ((arg0->rowCount * desc->height) / 2);
  }
  else
  {
    desc->pos.unk_02 = func_82604CF0(arg0->layout, arg0->layoutCount, desc->type, desc->index) + offset;
  }
  if (arg0->flags & 0x80)
  {
    range->active = 1;
    if (desc->index < quotient)
    {
      range->limit = range->count;
    }
    else
      if (quotient < desc->index)
    {
      range->limit = 0;
    }
    else
    {
      range->limit = range->sel + 1;
    }
  }
  else
  {
    range->active = 0;
    range->limit = range->count;
  }
  for (i = 0; i < range->count; i++)
  {
    column = (desc->index * 4) + i;
    // FAKE: `* 0` gives the zero the comparison needs while keeping this row load and
    // its multu in the loop body; as `range[4] != 0` the function scores 1980.
    if (range->active != ((s16)D_826153E0[column].count * 0))
    {
      range->alpha[i] = 0xFF;
    }
    else
    {
      range->alpha[i] = 0;
    }
    j = 1;
    if (range->sel != (-1))
    {
      if (i < range->sel)
      {
        range->unk_12[i] = 0;
      }
      else
      {
        range->unk_12[i] = 1;
      }
    }
    else
    {
      // FAKE: `* 0` gives the zero this branch stores while keeping the row load in
      // the branch; as `range[9 + i] = 0;` the function scores 35.
      range->unk_12[i] = (s16)D_826153E0[column].count * 0;
    }
    range->images[i] = (column < arg0->context->rowCount) ? arg0->rowImages[column] : NULL;
    range->labelCounts[i] = (s16)D_826153E0[column].count;
    for (j = 0; j < 2; j++)
    {
      range->labels[i][j] = ResourceManager_GetTexture(0x66, D_826153E0[column].labels[j]);
    }

    if (is_first)
    {
      quotient = i;
      if (range->sel != (-1))
      {
        if (quotient < range->sel)
        {
          range->unk_54[quotient] = 1;
        }
        else
        {
          range->unk_54[quotient] = 0;
        }
      }
      else
      {
        range->unk_54[i] = 0;
      }
    }
    else
    {
      range->unk_54[i] = 0;
    }
  }

}
/* mkdraft:func_82604D40 end */

extern s16 D_82615504[];
void func_82605110(BattlePrepUi *arg0, BattlePrepPanel *arg1) {
    BattlePrepPanelHeader *desc = &arg1->h;
    u8 *state;
    s32 offset;
    BattlePrepPanelData2 *out;
    s32 is_first;

    state = arg0->context->state;
    offset = arg0->unk_16;
    is_first = arg0->mode == 1;
    out = &arg1->u.d2;
    desc->offset.unk_00 = 0;
    desc->width = 554;
    desc->height = D_82615504[desc->type];
    if (is_first) {
        desc->offset.unk_02 = -480;
        desc->pos.unk_02 = 240 - desc->height;
    } else {
        if (arg0->rowCount != 1) {
            desc->offset.unk_02 = -480;
        } else {
            desc->offset.unk_02 = 480;
        }
        desc->pos.unk_02 = func_82604CF0(arg0->layout, arg0->layoutCount, desc->type, desc->index) + offset;
    }
    desc->pos.unk_00 = 44;
    desc->unk_18 = desc->offset;
    out->count = func_82604720(out->glyphs, *(u16 *)(state + 8), *(s16 *)(state + 0xA), *(s8 *)(state + 0xF));
}

extern s16 D_82615504[];
void func_82605218(BattlePrepUi *arg0, BattlePrepPanel *arg1) {
    BattlePrepPanelHeader *desc = &arg1->h;
    u8 *state;
    s32 offset;
    BattlePrepPanelData2 *out;
    s32 is_first;

    state = arg0->context->state;
    offset = arg0->unk_16;
    is_first = arg0->mode == 1;
    desc->offset.unk_00 = 0;
    desc->offset.unk_02 = 480;
    desc->pos.unk_00 = 44;
    desc->width = 554;
    desc->height = D_82615504[desc->type];
    if (is_first) {
        desc->pos.unk_02 = 240;
    } else {
        desc->pos.unk_02 = func_82604CF0(arg0->layout, arg0->layoutCount, desc->type, desc->index) + offset;
    }
    desc->unk_18 = desc->offset;
    out = &arg1->u.d2;
    if (is_first) {
        out->glyphs[out->count] = ResourceManager_GetTexture(89, 0);
        out->count++;
    } else {
        switch (*(u16 *)(state + 8) & 0xFF00) {
            case 0:
                out->count = func_82604814(out->glyphs, *(s16 *)(state + 0xA), *(s16 *)(state + 0x88), arg0->context->rowCount);
                break;
            case 0x100:
            case 0x200:
            case 0x700:
                out->count = func_826049A0(out->glyphs, *(u16 *)(state + 8));
                break;
            case 0x300:
                out->count = func_82604A78(out->glyphs, *(s16 *)(state + 0xA), *(s16 *)(state + 0x88), arg0->context->rowCount);
                break;
        }
    }
}

/* mkdraft:func_826053A4 begin */
// PORT: Text_GetString is declared in port_types.h

void func_826053A4(BattlePrepUi *arg0, BattlePrepPanel *arg1) {
    BattlePrepPanelData4 *entry;
    u8 *state;
    BattlePrepPanelHeader *desc;
    RecordSelectionPartyDescriptor *rec;
    u8 *data;
    u8 *sub;
    s16 other;
    s32 i;

    desc = &arg1->h;
    state = arg0->context->state;
    entry = &arg1->u.d4;
    sub = 0;
    // Record views into the state block: 0x16-byte names from 0x1C, 12-byte titles
    // from 0x8D0 and the per-side owner bytes at 0 and 0x74.
    data = state + 0x1C + desc->index * 0x16;
    rec = &arg0->context->descs[desc->index];
    other = *(s16 *)(state + 0x88);
    if (arg0->context->table != NULL) {
        sub = arg0->context->table + 4 + arg0->context->rowIndices[other] * 0x98;
    }
    desc->offset.unk_00 = 0;
    desc->pos.unk_00 = 44;
    if (desc->index == 0) {
        desc->offset.unk_02 = -480;
        desc->pos.unk_02 = 41;
    } else {
        desc->offset.unk_02 = 480;
        desc->pos.unk_02 = 242;
    }
    desc->unk_18 = desc->offset;
    desc->width = 554;
    desc->height = D_82615504[desc->type];
    if (*(s8 *)(state + 0x74 + desc->index) == -1) {
        if (rec->owners[0] >= 0) {
            entry->image = arg0->trainerImages[desc->index];
        } else {
            entry->image = arg0->rowImages[other];
        }
    } else {
        entry->image = arg0->trainerImages[desc->index];
    }
    if (arg0->context->wideLayout != 0) {
        entry->wide = 1;
    } else {
        entry->wide = 0;
    }
    if (entry->wide != 0) {
        entry->count = 12;
    } else {
        entry->count = 6;
    }
    entry->base = (u32)desc->index * entry->count;
    if (*(s8 *)data == 0) {
        if (!(arg0->flags & 0x400)) {
            if (*(s8 *)(state + desc->index) >= 0) {
                entry->name = Text_GetString(72, 41);
            } else if (sub != 0) {
                entry->name = Text_GetString(72, *(u8 *)sub - 1);
            } else {
                entry->name = Text_GetString(72, 41);
            }
        } else {
            entry->name = NULL;
        }
    } else {
        entry->name = (char *)data;
    }
    entry->title = (char *)(state + 0x8D0 + desc->index * 0xC);
    for (i = 0; i < 12; i++) {
        entry->alpha[i] = 0xFF;
    }
    if (entry->count == 6) {
        for (i = 0; i < entry->count; i++) {
            if (desc->index == 0) {
                entry->order[i] = D_82615550[i];
            } else {
                entry->order[i] = D_8261555C[i];
            }
        }
    } else if (entry->count == 12) {
        for (i = 0; i < entry->count; i++) {
            if (desc->index == 0) {
                entry->order[i] = D_82615568[i];
            } else {
                entry->order[i] = D_82615580[i];
            }
        }
    } else {
        for (i = 0; i < entry->count; i++) {
            entry->order[i] = i;
        }
    }
}
/* mkdraft:func_826053A4 end */

/* mkdraft:func_826057A8 begin */
// PORT: Text_GetString is declared in port_types.h
extern s32 Font_MeasureTextExtent(s32 font, s32 flags, const char *format, ...); // PORT: as defined in src/47580.c
extern s32 Text_CountLines(u8 *);

void func_826057A8(BattlePrepUi *arg0, BattlePrepPanel *arg1) {
    BattlePrepPanelHeader *desc = &arg1->h;
    BattlePrepPanelData5 *out = &arg1->u.d5;
    BattlePrepContext *res;
    u8 *state;
    u8 *entry;
    u8 *tbl;
    s16 idx;
    s16 var;

    res = arg0->context;
    state = res->state;
    idx = *(s16 *)(state + 0x88);
    var = res->textIds[idx];
    tbl = res->table;
    entry = res->rowIndices[idx] * 0x98 + (0, tbl) + 4;
    desc->flags &= ~1;
    out->x = 0x10;
    out->y = 0x18;
    out->text = (u8 *)Text_GetString(0x4C + entry[3], var);
    desc->offset.unk_00 = 0;
    desc->offset.unk_02 = 0;
    desc->unk_18 = desc->offset;
    desc->pos.unk_00 = 0;
    desc->pos.unk_02 = 0;
    desc->width = Font_MeasureTextExtent(8, 0, (const char *)out->text) + out->x * 2;
    desc->height = Text_CountLines(out->text) * 0x14 + out->y * 2;
    desc->unk_28 = 0x80;
    desc->unk_2C = 0x10;
    desc->unk_2A = desc->width;
    desc->unk_2C = 0x10;
    desc->unk_2E = desc->height;
}
/* mkdraft:func_826057A8 end */

s32 func_826058CC(s32 arg0) {
    s32 result;

    switch (arg0) {
    case 0:
    case 4:
        result = 0;
        break;
    case 1:
    case 3:
        result = 1;
        break;
    default:
        result = -1;
        break;
    }
    return result;
}

/* mkdraft:func_82605908 begin */
// PORT: Text_GetString is declared in port_types.h
extern s32 func_826058CC(s32);

// Builds the selection descriptor at arg1 (0x00..0x26) and the 0x1E0-byte block
// at arg1 + 0x30 from the team root at *(u8 **)(arg0 + 0x110).

void func_82605908(BattlePrepUi *arg0, BattlePrepPanel *arg1) {
    BattlePrepPanelHeader *desc = &arg1->h;
    BattlePrepPanelData6 *d = &arg1->u.d6;
    u8 *state;
    BattlePrepContext *root;
    s32 group;
    u8 *tbl;
    u8 *value;
    s16 tmp;
    u8 *queue;
    RecordSelectionPartyDescriptor *rows;
    s32 count;
    s32 i;

    value = 0;
    root = arg0->context;
    state = root->state;
    count = *(s16 *)(state + 0x88);
    group = *(u8 *)(state + 7);
    tbl = root->table;
    queue = state + 0x1C + desc->index * 0x16;
    rows = &root->descs[desc->index];
    if (tbl != 0) {
        value = tbl + 4 + root->rowIndices[count] * 0x98;
    }
    desc->offset.unk_00 = 0;
    desc->pos.unk_00 = 44;
    if (desc->index == 0) {
        desc->offset.unk_02 = -480;
        desc->pos.unk_02 = 41;
    } else {
        desc->offset.unk_02 = 480;
        desc->pos.unk_02 = 242;
    }
    desc->unk_18 = desc->offset;
    desc->width = 554;
    desc->height = D_82615504[desc->type];
    if (*(s8 *)(state + 0x74 + desc->index) == -1) {
        if (rows->owners[0] >= 0) {
            d->image = arg0->trainerImages[desc->index];
        } else {
            d->image = arg0->rowImages[count];
        }
    } else {
        d->image = arg0->trainerImages[desc->index];
    }
    if (arg0->context->wideLayout != 0) {
        d->wide = 1;
    } else {
        d->wide = 0;
    }
    d->total = 0;
    i = 0;
    while (i < 2) {
        d->total += rows->member_sizes[i];
        i++;
    }
    if (d->wide != 0) {
        d->count = 6;
    } else {
        d->count = 3;
    }
    d->base = desc->index * d->count;
    d->unk_0C = func_826058CC(group);
    d->unk_0E = 0;
    d->unk_10 = 0;
    d->unk_12 = 0;
    d->unk_14 = 0;
    if (desc->index == 0 && arg0->flags & 2) {
        d->unk_16 = 1;
    } else {
        d->unk_16 = 0;
    }
    d->unk_18 = 0;
    d->unk_1A = 0;
    d->unk_1C = 0;
    d->unk_1E = 0;
    _bzero(d->sparkles, sizeof(d->sparkles));
    if (*(s8 *)queue == 0) {
        if ((arg0->flags & 0x400) == 0) {
            if (*(s8 *)(state + desc->index) >= 0) {
                d->name = Text_GetString(72, 41);
            } else if (value != 0) {
                d->name = Text_GetString(72, *(u8 *)value - 1);
            } else {
                d->name = Text_GetString(72, 41);
            }
        } else {
            d->name = NULL;
        }
    } else {
        d->name = (char *)queue;
    }
    d->title = (char *)(state + 0x8D0 + desc->index * 0xC);
    for (i = 0; i < d->count; i++) {
        d->alpha[i] = 0xFF;
        d->fade[i] = -1;
        d->unk_22C[i] = 0;
    }
    if (d->count == 6) {
        for (i = 0; i < d->count; i++) {
            if (desc->index == 0) {
                d->order[i] = D_82615598[i];
            } else {
                d->order[i] = D_826155A4[i];
            }
        }
    } else {
        for (i = 0; i < d->count; i++) {
            if (desc->index == 0) {
                d->order[i] = i;
            } else {
                d->order[i] = d->count - i - 1;
            }
        }
    }
    for (i = 0; i < d->count; i++) {
        d->targetHp[i] = rows->entries[i].current_hp;
        tmp = rows->entries[i].maximum_hp;
        d->unk_25C[i] = 0;
        d->maxHp[i] = tmp;
        d->shownHp[i] = tmp;
    }
}
/* mkdraft:func_82605908 end */

extern s16 D_82615504[];
void func_82605E04(BattlePrepUi *arg0, BattlePrepPanel *arg1) {
    unk_func_82605110 *desc = (unk_func_82605110 *)arg1;
    u8 *state;
    s16 count;
    s32 quotient;
    s32 remainder;
    s16 *range;

    state = arg0->context->state;
    count = *(s16 *)(state + 0x88);
    quotient = *(s16 *)(state + 0x88) / 4; // FAKE: count
    remainder = count % 4;
    desc->unk_10.unk_00 = 0;
    desc->unk_14 = 44;
    if (desc->unk_02 == 0) {
        desc->unk_10.unk_02 = -480;
        desc->unk_16 = 41;
    } else {
        desc->unk_10.unk_02 = 480;
        desc->unk_16 = 242;
    }
    desc->unk_18 = desc->unk_10;
    desc->unk_24 = 554;
    desc->unk_26 = D_82615504[desc->unk_00];
    range = desc->unk_30;
    if (desc->unk_02 < quotient) {
        range[0] = 4;
        range[1] = -1;
    } else if (quotient < desc->unk_02) {
        range[0] = 0;
        range[1] = -1;
    } else {
        range[0] = remainder + 1;
        range[1] = remainder;
    }
}

/* mkdraft:func_82605EF4 begin */

void func_82605EF4(BattlePrepUi *arg0, BattlePrepPanel *arg1) {
    s16 *d;
    u8 *pool;
    RecordSelectionPartyDescriptor *p;
    s32 i;
    s32 j;

    d = arg1->u.raw;
    pool = arg0->context->state;
    *(s16 *)((u8 *)arg1 + 0x10) = 0;
    *(u16 *)((u8 *)arg1 + 4) &= 0xFFFE;
    *(s16 *)((u8 *)arg1 + 0x14) = 0xA9;
    *(s16 *)((u8 *)arg1 + 0x12) = -0x1E0;
    *(s16 *)((u8 *)arg1 + 0x16) = 0x5C;
    *(Vec2s *)((u8 *)arg1 + 0x18) = *(Vec2s *)((u8 *)arg1 + 0x10);
    *(s16 *)((u8 *)arg1 + 0x24) = 0x131;
    *(s16 *)((u8 *)arg1 + 0x26) = D_82615504[*(s16 *)((u8 *)arg1 + 0)];
    for (i = 0; i < 2; i++) {
        p = &arg0->context->descs[i];
        d[i] = p->count;
        for (j = 0; j < 2; j++) {
            d[2 * i + 2 + j] = p->owners[j];
        }
    }
    for (i = 0; i < 2; i++) {
        d[6 + i] = *(s16 *)(pool + US_JP(0x900, 0x8A0) + i * 2);
    }
}
/* mkdraft:func_82605EF4 end */

/* mkdraft:func_82605FE4 begin */
extern s32 func_826058CC(s32 arg0);

void func_82605FE4(BattlePrepUi *arg0, BattlePrepPanel *arg1)
{
  s32 three;
  Head5FE4 *head;
  BattlePrepMenuEntry *entry;
  u8 *state;
  int new_var;
  int two;
  s32 type;
  new_var = 1; // FAKE: constants 1, 2 and 3 stay in named locals; literals score 158-210 diffs
  state = arg0->context->state;
  two = 2;
  type = *((u8 *) (state + 7));
  head = &arg1->u.d9;
  *((u16 *) (((u8 *) arg1) + 4)) &= ~new_var;
  three = 3; // also the loop index below; the switch reads it as the 0x300 value
  switch ((*((u16 *) (state + 8))) & 0xFF00)
  {
    case 0:
      if (func_826058CC(type) == 0)
    {
      head->unk_00 = new_var;
    }
    else
      if (((*((u16 *) (state + 8))) & 0xFF) == two)
    {
      head->unk_00 = three;
    }
    else
    {
      head->unk_00 = two;
    }
      break;

    case 0x100:
      head->unk_00 = new_var;
      break;

    case 0x200:
      head->unk_00 = 0;
      break;

    case 0x300:
      if (Port_Enh_GlcContinuesMode() != 0)
    {
      // PORT: Continues in the Gym Leader Castle: the cup menus, which show the continues left ("Keep battling?"
      // after a win; Continue, Suspend, Re-enter, Cancel after a loss)
      head->unk_00 = func_826058CC(type) == 0 ? 1 : 2;
    }
      else if (func_826058CC(type) == 0)
    {
      head->unk_00 = 4;
    }
    else
    {
      head->unk_00 = 5;
    }
      break;

    // 0x600 is listed before 0x500 so uopt loads 7 into t6 and 6 into t5;
    // ascending order scores 2 diffs.
    case 0x600:
      head->unk_00 = 6;
      break;

    case 0x500:
      head->unk_00 = 7;
      break;

    default:
      head->unk_00 = new_var;
      break;

  }

  *((s16 *) (((u8 *) arg1) + 0x10)) = 0;
  *((s16 *) (0x12 + ((u8 *) arg1))) = 0x1E0;
  *((Func82604D40Pair *) (((u8 *) arg1) + 0x18)) = *((Func82604D40Pair *) (((u8 *) arg1) + 0x10));
  *((s16 *) (((u8 *) arg1) + 0x14)) = 0xA9;
  *((s16 *) (((u8 *) arg1) + 0x24)) = 0x131;
  switch (head->unk_00)
  {
    case 0:
      *((s16 *) (((u8 *) arg1) + 0x16)) = 0x12F;
      *((s16 *) (((u8 *) arg1) + 0x26)) = 0x58;
      head->unk_04 = 3;
      head->unk_06 = 0;
      head->unk_08 = D_82615420;
      break;

    case 1:
      *((s16 *) (((u8 *) arg1) + 0x16)) = 0xE8;
      *((s16 *) (((u8 *) arg1) + 0x26)) = 0x81;
      head->unk_04 = two;
      head->unk_06 = new_var;
      head->unk_08 = D_82615444;
      break;

    case 2:
      *((s16 *) (((u8 *) arg1) + 0x16)) = 0xE8;
      *((s16 *) (((u8 *) arg1) + 0x26)) = 0x95;
      head->unk_04 = 4;
      head->unk_06 = new_var;
      head->unk_08 = D_8261545C;
      break;

    case 3:
      *((s16 *) (((u8 *) arg1) + 0x16)) = 0xE8;
      *((s16 *) (((u8 *) arg1) + 0x26)) = 0x81;
      head->unk_04 = three;
      head->unk_06 = new_var;
      head->unk_08 = D_8261548C;
      break;

    case 4:
      *((s16 *) (((u8 *) arg1) + 0x16)) = 0xE8;
      *((s16 *) (((u8 *) arg1) + 0x26)) = 0x70;
      head->unk_04 = two;
      head->unk_06 = 0;
      head->unk_08 = D_82615444;
      break;

    case 5:
      *((s16 *) (((u8 *) arg1) + 0x16)) = 0xE8;
      *((s16 *) (((u8 *) arg1) + 0x26)) = 0x5C;
      head->unk_04 = two;
      head->unk_06 = 0;
      head->unk_08 = D_826154B0;
      break;

    case 6:
      *((s16 *) (((u8 *) arg1) + 0x16)) = 0x12F;
      *((s16 *) (((u8 *) arg1) + 0x26)) = 0x44;
      head->unk_04 = two;
      head->unk_06 = 0;
      head->unk_08 = D_826154C8;
      break;

    case 7:
      *((s16 *) (((u8 *) arg1) + 0x16)) = 0x12F;
      *((s16 *) (((u8 *) arg1) + 0x26)) = 0x58;
      head->unk_04 = three;
      head->unk_06 = 0;
      head->unk_08 = D_826154E0;
      break;

  }

  if ((Port_ModCup_Active() || Port_ModRentals_OnTeam()) && (head->unk_00 == 1 || head->unk_00 == 2))
  {
    // PORT: a custom cup's menus are without Suspend (result 7), which writes the game's save. The save has no place for a
    // cup's Pokémon among the rentals either (mod_rentals.h)
    static BattlePrepMenuEntry choices[4];
    s16 kept = 0;
    for (three = 0; three < head->unk_04; three++)
    {
      if (head->unk_08[three].unk_06 != 7)
      {
        choices[kept++] = head->unk_08[three];
      }
    }
    head->unk_04 = kept;
    head->unk_08 = choices;
  }

  for (three = 0; three < head->unk_04; three++)
  {
    entry = &head->unk_08[three];
    entry->unk_00 = new_var;
    if ((entry->unk_02 != 0) && (((*((s16 *) (state + 0x8C))) - 1) < 0))
    {
      entry->unk_00 = 0;
    }
  }

  head->unk_02 = 0;
  for (three = 0; three < head->unk_04; three++)
  {
    entry = &head->unk_08[three];
    if (entry->unk_00 != 0)
    {
      head->unk_02 = three;
      break;
    }
  }

}
/* mkdraft:func_82605FE4 end */

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern s32 Font_MeasureTextExtent(s32 font, s32 flags, const char *format, ...); // PORT: as defined in src/47580.c
// PORT: Text_GetString is declared in port_types.h
extern void func_82614F40(u16 *, u16 *, u16, s32);
extern void func_826150A4(s8 *, s32, u16, s32, s32, int);

void func_826063AC(BattlePrepUi *arg0, BattlePrepPanel *arg1) {
    u8 *state;
    char *text;
    s16 x;
    s16 y;
    // FAKE: never read; it only claims a stack slot so the frame is 0xD0.
    // Diff score 28 without it (frame 0xCC).
    s32 unused;
    s32 maxWidth;
    s32 width2;
    s32 buffer[32];
    u8 *asset;

    maxWidth = 0;
    state = arg0->context->state;
    asset = (u8 *)ResourceManager_GetTexture(0x11C, 0);

    *(u16 *)((u8 *)arg1 + 4) &= ~1;
    *(s16 *)((u8 *)arg1 + 0x10) = 0;
    *(s16 *)((u8 *)arg1 + 0x12) = -0x1E0;
    *(Extent063AC *)((u8 *)arg1 + 0x18) = *(Extent063AC *)((u8 *)arg1 + 0x10);
    *(s16 *)((u8 *)arg1 + 0x14) = 0;
    *(s16 *)((u8 *)arg1 + 0x16) = 0;

    func_82614F40((u16 *)&x, (u16 *)&y, *(u16 *)(state + 8), *(s16 *)(state + 0xA));

    text = (char *)Port_GlcCup_NameText(*(u16 *)(state + 8), *(s16 *)(state + 0xA)); // PORT: the cup's name
    if (text == NULL) {
        text = (char *)Text_GetString(x, y);
    }
    if (text != NULL) {
        maxWidth = Font_MeasureTextExtent(8, 0, text);
        if (*(s8 *)(state + 0xF) != 0) {
            maxWidth += *(u16 *)asset + 4;
        }
    }

    _bzero(buffer, 0x80);

    func_826150A4((s8 *)buffer, 0x80, *(u16 *)(state + 8), *(s16 *)(state + 0xA),
                  *(s16 *)(state + 0x88),
                  arg0->context->rowCount);

    width2 = Font_MeasureTextExtent(8, 0, (const char *)buffer);
    if (maxWidth < width2) {
        maxWidth = width2;
    }

    *(s16 *)((u8 *)arg1 + 0x24) = maxWidth + 0x50;
    *(s16 *)((u8 *)arg1 + 0x26) = D_82615504[*(s16 *)((u8 *)arg1 + 0)];
    *(s16 *)((u8 *)arg1 + 0x14) = (0x280 - *(s16 *)((u8 *)arg1 + 0x24)) / 2;

    switch (*(u16 *)(state + 8) & 0xFF00) {
    case 0:
        *(s16 *)((u8 *)arg1 + 0x16) = 0x81;
        break;
    case 0x300:
        *(s16 *)((u8 *)arg1 + 0x16) = 0x81;
        break;
    }
}

extern s16 D_82615504[];
void func_82606548(BattlePrepUi *arg0, BattlePrepPanel *arg1) {
    u8 *p = (u8 *)arg1;
    *(s16 *)(p + 0x10) = 0;
    *(u16 *)(p + 4) &= 0xFFFE;
    *(s16 *)(p + 0x12) = -0x1E0;
    *(Pair16_6548 *)(p + 0x18) = *(Pair16_6548 *)(p + 0x10);
    *(s16 *)(p + 0x14) = 0;
    *(s16 *)(p + 0x16) = 0;
    *(s16 *)(p + 0x24) = 0x197;
    *(s16 *)(p + 0x26) = D_82615504[*(s16 *)(p + 0)];
    *(s16 *)(p + 0x14) = 0x74;
    *(s16 *)(p + 0x16) = 0x4B;
}


void func_826065B0(BattlePrepUi *arg0, BattlePrepPanel *arg1, s32 arg2, s32 arg3) {
    u8 *pool;
    pool = arg0->context->state;
    _bzero(arg1, sizeof(*arg1));
    arg1->h.type = arg2;
    arg1->h.flags |= 1;
    arg1->h.flags |= 2;
    arg1->h.flags |= 4;
    if (*(s8 *)(pool + 0xF) != 0) arg1->h.flags |= 8;
    arg1->h.index = arg3;
    arg1->h.animState = 0;
    arg1->h.layoutIndex = func_82604C98(arg0->layout, arg0->layoutCount, arg1->h.type, arg1->h.index);

    switch (arg1->h.type) {
    case 1: func_82604D40(arg0, arg1); break;
    case 2: func_82605110(arg0, arg1); break;
    case 3: func_82605218(arg0, arg1); break;
    case 4: func_826053A4(arg0, arg1); break;
    case 5: func_826057A8(arg0, arg1); break;
    case 6: func_82605908(arg0, arg1); break;
    case 7: func_82605E04(arg0, arg1); break;
    case 8: func_82605EF4(arg0, arg1); break;
    case 9: func_82605FE4(arg0, arg1); break;
    case 10: func_826063AC(arg0, arg1); break;
    case 11: func_82606548(arg0, arg1); break;
    }
}

void func_8260675C(u8 *arg0) {
    if (arg0 != NULL && *(s16 *)(arg0 + 6) == 0) {
        *(s16 *)(arg0 + 6) = 1;
        *(s16 *)(arg0 + 8) = 0;
    }
}

extern void Audio_PlayCue(u32 arg0); // PORT: as defined in src/audio_cue_dispatch.c
void func_82606784(u8*a0,s32 a1,s32 a2,s32 a3){if(*(s16*)(a0+6)==0){*(s16*)(a0+6)=1;*(s16*)(a0+8)=0;*(s16*)(a0+0x1C)=a1;*(s16*)(a0+0x1E)=a3;*(s16*)(a0+0x20)=a2;*(s16*)(a0+0x22)=a3;Audio_PlayCue(0x6D);}}

void func_826067D4(arg0)
    s16 *arg0;
{
    static s32 D_826155B0 = 8;
    static s32 D_826155B4 = 4;
    static s32 D_826155B8 = 4;
    static s32 D_826155BC = 8;
    s32 mode;
    s32 c;
    s32 t;
    s32 a;
    s32 b;
    s32 done;

    done = 0;
    mode = 0;
    a = 0;
    if (5 == arg0[0]) {
        mode = 1;
    }
    if (mode == 1) {
        t = arg0[4];
        if (D_826155B4 + D_826155B8 > t) {
            if (D_826155B4 > t) {
                b = arg0[0xE];
                c = arg0[0x14];
                arg0[0xA] = (arg0[0x10] - b) * t / D_826155B4 + b;
                arg0[0xB] = arg0[0xF];
                arg0[0x12] = (arg0[0x15] - c) * t / D_826155B4 + c;
                arg0[0x13] = arg0[0x16];
            } else {
                a = t - D_826155B4;
                if (D_826155B8 == 0) {} // FAKE
                arg0[0xA] = arg0[0x10];
                b = arg0[0xF];
                c = arg0[0x16];
                arg0[0xB] = (arg0[0x11] - b) * t / D_826155B8 + b;
                arg0[0x12] = arg0[0x15];
                arg0[0x13] = (arg0[0x17] - c) * a / D_826155B8 + c;
            }
            arg0[4] = (++t) & 0xFFFF;
        } else {
            done = 1;
        }
    } else {
        t = arg0[4];
        if (t < D_826155B4 + D_826155B8) {
            b = arg0[0xC];
            c = arg0[0xD];
            arg0[8] = b - b * t / D_826155B0;
            arg0[9] = c - c * t / D_826155B0;
            arg0[4] = t + 1;
        } else {
            done = 1;
        }
    }
    if (done) {
        arg0[3] = 2;
        if (arg0[0] == 1) {
            arg0[4] = -D_826155BC;
        } else {
            arg0[4] = 0;
        }
        arg0[6] = 0;
        arg0[7] = 0;
        arg0[8] = 0;
        arg0[9] = 0;
        if (1 == mode) {
            arg0[0xA] = arg0[0x10];
            arg0[0xB] = arg0[0x11];
            arg0[0x12] = arg0[0x15];
            arg0[0x13] = arg0[0x17];
        }
        if (arg0[1] == 0) {
            switch (arg0[0]) {
                case 2:
                case 4:
                case 6:
                case 7:
                    Audio_PlayCue(0x66);
                    break;
            }
        }
    }
}

void func_82606B28(Self_82606B28 *arg0) {
    static s32 D_826155C0 = 6;
    static s32 D_826155C4 = 3;
    List_82606B28 *list = (List_82606B28 *)((u8 *)arg0 + 0x30);
    s32 i;
    s32 v;
    s16 cur;

    if (arg0->unk_8 < 30000) {
        arg0->unk_8 += 1;
    }
    if (list->active != 0) {
        for (i = 0; i < list->count; i++) {
            v = arg0->unk_8 - D_826155C4 * i - (D_826155C4 << 2) * arg0->unk_2;
            cur = list->vals[i];
            if (list->vals[i] == 0) {
                continue;
            }
            if (i < list->limit) {
                if (v < 0) {
                    v = 0;
                } else if (v > D_826155C0) {
                    v = D_826155C0;
                }
                list->vals[i] = 0xFF - (v * 0xFF) / D_826155C0;
                if (cur == 0xFF && list->vals[i] < 0xFF) {
                    if (i != list->sel) {
                        Audio_PlayCue(0x67);
                    } else {
                        Audio_PlayCue(0x68);
                    }
                }
            } else {
                list->vals[i] = 0xFF;
            }
        }
    }
}

void func_82606CE8(BattlePrepPanel *arg0) {
    static s32 D_826155C8 = 6;
    static s32 D_826155CC = 3;
    static s32 D_826155D0 = 4;
    static s32 D_826155D4 = 2;
    BattlePrepPanelData4 *sub;
    s32 duration;
    s32 stagger;
    s32 delay;
    s32 i;
    s32 t;
    s16 prev;

    sub = &arg0->u.d4;
    if (sub->wide != 0) {
        duration = D_826155CC;
        stagger = D_826155D4;
    } else {
        duration = D_826155C8;
        stagger = D_826155D0;
    }
    delay = 0;
    if (arg0->h.timer < 0x800) {
        arg0->h.timer++;
    }
    for (i = 0; i < sub->count; delay += stagger, i++) {
        t = arg0->h.timer - delay;
        prev = sub->alpha[sub->order[i]];
        if (t < 0) {
            t = 0;
        } else if (duration < t) {
            t = duration;
        }
        sub->alpha[sub->order[i]] = 255 - t * 255 / duration;
        if (arg0->h.index == 0 && prev == 255 && sub->alpha[sub->order[i]] < 255) {
            if (i != sub->count) {
                Audio_PlayCue(103);
            } else {
                Audio_PlayCue(104);
            }
        }
    }
}

Entry5FE4* func_82606E90(Entry5FE4* arg0) {
    Entry5FE4* result = NULL;
    s32 i;
    Entry5FE4* entry;

    for (i = 0; i < 40; i++) {
        entry = &arg0[i];
        if (entry->unk_00 == 0) {
            result = entry;
            break;
        }
    }
    return result;
}

void func_82606EC8(BattlePrepPanel *arg0) {
    static s32 D_826155D8 = 6;
    static s32 D_826155DC = 3;
    static s32 D_826155E0 = 4;
    static s32 D_826155E4 = 2;
    static s32 D_826155E8 = 12;
    static s32 D_826155EC = 40;
    static s32 D_826155F0 = 10;
    BattlePrepPanelData6 *sub = &arg0->u.d6;
    s32 duration;
    s32 i;
    s32 stagger;
    s32 t;
    s32 prod;
    s32 flag;
    s32 flag2;
    s32 flag3;
    s32 idx;
    s16 prev;
    s32 v;
    s16 ang;
    s32 n;
    s32 amp;
    s32 r;
    Entry5FE4 *e;
    Entry5FE4 *p;
    s32 state;

    if (sub->wide != 0) {
        duration = D_826155DC;
        stagger = D_826155E4;
    } else {
        duration = D_826155D8;
        stagger = D_826155E0;
    }
    if (sub->unk_0E == 0) {
        if (arg0->h.flags & 2) {
            flag = 1;
            if (arg0->h.timer < 0x800) {
                arg0->h.timer++;
            }
            for (i = 0; i < sub->count; i++) {
                t = arg0->h.timer - stagger * i;
                prev = sub->alpha[sub->order[i]];
                if (t < 0) {
                    t = 0;
                } else if (t > duration) {
                    t = duration;
                }
                prod = t * 0xFF;
                sub->alpha[sub->order[i]] = 0xFF - prod / duration;
                if (prev == 0xFF && sub->alpha[sub->order[i]] < prev) {
                    if (i != sub->count) {
                        Audio_PlayCue(0x67);
                    } else {
                        Audio_PlayCue(0x68);
                    }
                }
                if (prod < duration * 0xFF) {
                    flag = 0;
                }
            }
            if (flag != 0) {
                arg0->h.flags &= ~2;
            }
        }
    } else if (arg0->h.flags & 4) {
        flag2 = 1;
        for (i = 0; i < sub->count; i++) {
            v = sub->fade[i];
            if (v >= 0) {
                if (v < duration) {
                    sub->fade[i] = v + 1;
                    v = sub->fade[i];
                }
                sub->alpha[i] = (v * 0xFF) / duration;
            }
            if (v < duration) {
                flag2 = 0;
            }
        }
        if (flag2 != 0) {
            arg0->h.flags &= ~4;
        }
    }

    state = sub->unk_18;
    switch (state) {
    case 0:
        break;
    case 1:
        sub->unk_1A++;
        r = D_826155E8;
        i = 0;
        if (sub->unk_1A < r) {
            n = 4;
            sub->unk_1C = 0;
            amp = 100 - (sub->unk_1A * 100) / r;
            ang = ((sub->unk_1A * 0x4000) / r);
            sub->unk_1E = (sub->unk_1A * 0xFF) / r;
            for (i = 0; i < n; i++) {
                p = func_82606E90(sub->sparkles);
                if (p != NULL) {
                    p->unk_00 = 1;
                    p->unk_02 = 0;
                    p->unk_04 = p->unk_06 = 0x40;
                    idx = ((u16)(ang + i * 0x4000)) >> 4;
                    p->unk_08 = D_80087E50[idx] * (f32)amp + 74.0f;
                    p->unk_0A = D_80088E50[idx] * (f32)amp + 144.0f;
                }
            }
        }
        flag3 = 1;
        for (i = 0; i < 40; i++) {
            e = &sub->sparkles[i];
            if (e->unk_00 != 0) {
                e->unk_02++;
                if (e->unk_02 < 8) {
                    e->unk_04 = e->unk_06 - (e->unk_02 * e->unk_06) / 8;
                } else {
                    _bzero(e, sizeof(*e));
                }
            }
            if (e->unk_00 != 0) {
                flag3 = 0;
            }
        }
        if (flag3 != 0) {
            sub->unk_18 = 2;
            sub->unk_1A = 0;
            sub->unk_1C = 0;
            sub->unk_1E = 0xFF;
            Audio_PlayCue(0xE);
        }
        break;
    case 2:
        sub->unk_1A++;
        prod = sub->unk_1A;
        t = prod - 8;
        if (prod < D_826155EC) {
            sub->unk_18 = 2;
            if (prod < 0x10) {
                if (prod < 8) {
                    sub->unk_1C = (prod * 0xFF) / 8;
                } else {
                    sub->unk_1C = 0xFF - (t * 0xFF) / 8;
                }
            } else {
                sub->unk_1C = 0;
            }
            sub->unk_1E = 0xFF;
        } else if (prod < D_826155EC + D_826155F0) {
            sub->unk_1C = (prod - D_826155EC) * 0; // FAKE
            sub->unk_1E = 0xFF - ((prod - D_826155EC) * 0xFF) / D_826155F0;
        } else {
            sub->unk_18 = 3;
            sub->unk_1C = 0;
            sub->unk_1E = prod * 0; // FAKE
        }
        break;
    }
}

void func_82607528(BattlePrepPanel *arg0) {
    static s32 D_826155F4 = 5;
    static s32 D_826155F8 = 15;
    static s32 D_826155FC = 5;
    s32 pad0[1]; // FAKE
    s32 t;
    s32 total;

    total = D_826155F4 + D_826155F8;

    switch (arg0->h.type) {
    case 1:
        func_82606B28((Self_82606B28 *)arg0); break;
    case 4:
        func_82606CE8(arg0); break;
    case 6:
        func_82606EC8(arg0); break;
    case 5:
        if (arg0->h.timer < 1000) {
            arg0->h.timer += 1;
        }
        t = arg0->h.timer;
        if (t > D_826155FC) {
            t = D_826155FC;
        }
        arg0->u.d5.alpha = (t * 0xFF) / D_826155FC;
        break;
    }
    if (arg0->h.flags & 1) {
        arg0->h.alphaTimer += 1;
        if (arg0->h.alphaTimer < D_826155F4) {
            arg0->h.alpha = (arg0->h.alphaTimer * 0xFF) / D_826155F4;
        } else {
            arg0->h.alpha = 0xFF - ((arg0->h.alphaTimer - D_826155F4) * 0xFF) / D_826155F8;
        }
        if (total == arg0->h.alphaTimer) {
            arg0->h.flags &= 0xFFFE;
        }
    }
}

void func_82607734(void *arg0, s32 arg1) {
    u8 *p = arg0;
    if (*(s16 *)(p + 6) == 2) {
        *(s16 *)(p + 6) = 3;
        *(s16 *)(p + 8) = 0;
        *(Pair16_6548 *)(p + 0x1C) = *(Pair16_6548 *)(p + 0x14);
        *(s16 *)(p + 0x20) = *(s16 *)(p + 0x14);
        *(s16 *)(p + 0x22) = (s16)(((0x1E0 - *(s16 *)(p + 0x26)) / 2) - arg1);
    }
}

void func_82607790(unk_func_82607790 *arg0) {
    s32 total;
    s32 step;

    step = 0; // FAKE
    if (1) { // FAKE
        total = D_82615600;
        arg0->unk_08++;
    }
    step = arg0->unk_08;
    if (step < total) {
        arg0->unk_14.unk_00 = (arg0->unk_20.unk_00 - arg0->unk_1C.unk_00) * step / total + arg0->unk_1C.unk_00;
        arg0->unk_14.unk_02 = (arg0->unk_20.unk_02 - arg0->unk_1C.unk_02) * step / total + arg0->unk_1C.unk_02;
    } else {
        arg0->unk_06 = 2;
        arg0->unk_14 = arg0->unk_20;
        arg0->unk_08 = 0;
        if (arg0->unk_00 == 1 && arg0->unk_32 != -1) {
            Audio_PlayCue(108);
        }
    }
}

/* Mode state block (0x35DC bytes on the N64, cleared by func_82610C84). It is
 * defined here, not extern, so as1 can share one `lui $at` across stores to its
 * fields the way the retail object does (see func_82614CE0). The retail aliases
 * D_8261A490.phase..D_8261A490.panels and D_8261A490.unk_35BC.state are its fields. */
BattlePrepUi D_8261A490;
void func_826078B4(void *arg0) {
    s16 *entry = arg0;
    s32 is_one;

    is_one = D_8261A490.mode == 1;
    if (entry != NULL && entry[3] == 2) {
        entry[3] = 4;
        entry[4] = 0;
        switch (entry[0]) {
            case 1:
                if (entry[25] == -1) {
                    if (!(entry[5] & 1)) {
                        entry[12] = -640;
                    } else {
                        entry[12] = 640;
                    }
                } else {
                    entry[12] = -640;
                }
                entry[13] = 0;
                break;
            case 3:
                if (!(entry[5] & 1)) {
                    entry[12] = -640;
                } else {
                    entry[12] = 640;
                }
                entry[13] = 0;
                break;
            case 2:
                if (is_one) {
                    entry[12] = -640;
                } else if (!(entry[5] & 1)) {
                    entry[12] = -640;
                } else {
                    entry[12] = 640;
                }
                entry[13] = 0;
                break;
            case 5:
                entry[12] = 640;
                entry[13] = 0;
                break;
            case 4:
            case 7:
                if (entry[1] & 1) {
                    entry[12] = 640;
                } else {
                    entry[12] = -640;
                }
                entry[13] = 0;
                break;
            case 6:
                if ((entry[1] & 1) == 1) {
                    if (D_8261A490.context->table != NULL && !(D_8261A490.flags & 0x800)) {
                        entry[12] = -640;
                    } else {
                        entry[12] = 640;
                    }
                } else {
                    entry[12] = -640;
                }
                entry[13] = 0;
                break;
            case 8:
                entry[12] = -640;
                entry[13] = 0;
                break;
            case 9:
                entry[12] = 640;
                entry[13] = 0;
                break;
            case 10:
                entry[12] = -640;
                entry[13] = 0;
                break;
            case 11:
                entry[12] = -640;
                entry[13] = 0;
                break;
        }
        // PORT: in a widescreen picture the panel slides on until it has left the picture, not only the 4:3 frame (it
        // would stop in the margin and vanish there); the same 640 at 4:3
        if (entry[12] != 0) {
            entry[12] = entry[12] / 640 * (640 + 2 * BattlePrep_WideMargin());
        }
    }
}

void func_82607AA0(s16 *arg0) {
    s32 total;
    s32 step;

    step = 0; // FAKE
    if (1) { // FAKE
        total = D_82615604;
        arg0[4]++;
    }
    step = arg0[4];
    if (step < total) {
        arg0[8] = (arg0[12] * step) / total;
        arg0[9] = (arg0[13] * step) / total;
    } else {
        arg0[3] = 0;
        arg0[4] = 0;
        arg0[6] = 0;
        arg0[7] = 0;
        arg0[8] = 0;
        arg0[9] = 0;
    }
}

// Steps one panel by its animation state. Retail's calls for states 1 and 2 pass no
// argument; $a0 still holds the panel there, so the port passes it.
void func_82607B74(void *arg0) {
    s16 temp_v0;

    temp_v0 = (*(s16 *)((u8 *)(arg0) + (6)));
    switch (temp_v0) {                              /* irregular */
    case 1:
        func_826067D4(arg0);
        return;
    case 2:
        func_82607528(arg0);
        return;
    case 3:
        func_82607790(arg0);
        return;
    case 4:
        func_82607AA0(arg0);
        return;
    }
}

void func_82607BF4(s32 arg0, u8 *arg1, u8 *arg2, s32 arg3, s32 arg4) {
    u8 *from_prim;
    u8 *from_env;
    s32 max = 255;

    if (arg0 == 11) {
        from_prim = D_82615618;
        from_env = D_8261561C;
    } else if (arg4 != 0) {
        from_prim = D_82615610;
        from_env = D_82615614;
    } else {
        from_prim = D_82615608;
        from_env = D_8261560C;
    }
    arg1[0] = from_prim[0] + (D_82615620 - from_prim[0]) * arg3 / max;
    arg1[1] = from_prim[1] + (D_82615621 - from_prim[1]) * arg3 / max;
    arg1[2] = from_prim[2] + (D_82615622 - from_prim[2]) * arg3 / max;
    arg2[0] = from_env[0] + (D_82615624 - from_env[0]) * arg3 / max;
    arg2[1] = from_env[1] + (D_82615625 - from_env[1]) * arg3 / max;
    arg2[2] = from_env[2] + (D_82615626 - from_env[2]) * arg3 / max;
}

void func_82607E40(u8 *arg0, u8 *arg1, u8 *arg2, u8 *arg3, s32 arg4) {
    register s32 b0;
    register s32 b1;
    register s32 b2;
    register s32 b3;

    b0 = D_82615628;
    arg0[0] = (((arg2[0] - b0) * arg4) / 255) + b0;
    arg0[1] = (((arg2[1] - (b1 = D_82615629)) * arg4) / 255) + b1;
    arg0[2] = (((arg2[2] - (b2 = D_8261562A)) * arg4) / 255) + b2;
    arg1[0] = (((arg3[0] - (b3 = D_8261562C)) * arg4) / 255) + b3;
    arg1[1] = (((arg3[1] - D_8261562D) * arg4) / 255) + D_8261562D;
    arg1[2] = (((arg3[2] - D_8261562E) * arg4) / 255) + D_8261562E;
}

void func_82608054(u8 *arg0, u8 *arg1, s32 arg2) {
    arg0[0] = (((D_82615638 - D_82615630) * arg2) / 255) + D_82615630;
    arg0[1] = (((D_82615639 - D_82615631) * arg2) / 255) + D_82615631;
    arg0[2] = (((D_8261563A - D_82615632) * arg2) / 255) + D_82615632;
    arg1[0] = (((D_8261563C - D_82615634) * arg2) / 255) + D_82615634;
    if (0) { }
    arg1[1] = (((D_8261563D - D_82615635) * arg2) / 255) + D_82615635;
    arg1[2] = (((D_8261563E - D_82615636) * arg2) / 255) + D_82615636;
}

extern Color_RGB8 D_82615640;
extern Color_RGB8 D_82615644[];
void func_82608270(Color_RGB8 *arg0, Color_RGB8 *arg1, s32 arg2) {
    *arg0 = D_82615640;
    *arg1 = D_82615644[arg2];
}

extern Color_RGB8 D_8261565C;
void func_826082C0(u8 *arg0, u8 *arg1, s32 arg2, s32 arg3) {
    u8 *row;
    s32 step;
    s32 steps;

    *(Color_RGB8 *)arg0 = D_8261565C;
    if (arg3 < 3) {
        steps = 3;
        row = D_82615660 + arg2 * 9;
        arg1[0] = (row[3] - row[0]) * arg3 / steps + row[0];
        arg1[1] = (row[4] - row[1]) * arg3 / steps + row[1];
        arg1[2] = (row[5] - row[2]) * arg3 / steps + row[2];
    } else {
        step = arg3 - 3;
        steps = 6;
        row = D_82615660 + arg2 * 9;
        arg1[0] = (row[6] - row[3]) * step / steps + row[3];
        arg1[1] = (row[7] - row[4]) * step / steps + row[4];
        arg1[2] = (row[8] - row[5]) * step / steps + row[5];
    }
}

/* mkdraft:func_8260850C begin */
extern s32 Texture_LoadBlock(u8 *);
extern void func_82607BF4(s32, u8 *, u8 *, s32, s32);
extern void GfxRect_DrawTextured(s16 x, s16 y, s16 width, s16 height, s16 s, s16 t, s16 dsdx, s16 dtdy, s32 cycle); // PORT: as defined in src/44E70.c
// PORT: ResourceManager_GetTexture is declared in port_types.h

void func_8260850C(u8 *arg0, s32 arg1) {
    s16 origin_x, origin_y;
    s32 strip_width;
    s32 texture_height;
    u8 *texture;
    struct Color { u8 r, g, b, a; } prim;
    struct Color2 { u8 r, g, b, a; } env;

    texture = (u8 *)ResourceManager_GetTexture(0x51, 1);
    strip_width = (s32)(*(u16 *)texture) / 4;
    texture_height = *(u16 *)(texture + 2);
    if (texture != NULL) {
        if (arg1 != 0) {
            gSPDisplayList(D_800D0510++, D_80094E78);
            gDPSetRenderMode(D_800D0510++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
            Texture_LoadBlock(texture);
        }
        origin_x = *(s16 *)(arg0 + 0x14) + *(s16 *)(arg0 + 0x10);
        origin_y = *(s16 *)(arg0 + 0x16) + *(s16 *)(arg0 + 0x12);
        func_82607BF4(*(s16 *)arg0, (u8 *)&prim, (u8 *)&env, *(s16 *)(arg0 + 0xC), (*(u16 *)(arg0 + 4) & 8) != 0);
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, prim.r, prim.g, prim.b, 255);
        gDPSetPrimColor(D_800D0510++, 0, 0, env.r, env.g, env.b, 255);
        GfxRect_DrawTextured((s16)origin_x, (s16)origin_y, (s16)strip_width, (s16)texture_height, 0, 0, 1024, 1024, 0);
        /* Retail loads 0x24/0x26 into a temp and adds it as the second operand, e.g.
           lh t6,0x24(s0); addu t4,s1,t6, with the un-narrowed origin sum in rs. The
           member-access spelling gives that order; writing *(s16 *)(arg0 + 0x24)
           puts the loaded field in rs and reverses all six such addu. */
        GfxRect_DrawTextured((s16)(origin_x + strip_width), (s16)origin_y, (s16)(((unk_func_8260850C *)arg0)->unk_24 - strip_width * 2), (s16)texture_height, (s16)(strip_width << 5), 0, 0, 1024, 0);
        GfxRect_DrawTextured((s16)(origin_x + ((unk_func_8260850C *)arg0)->unk_24 - strip_width), (s16)origin_y, (s16)strip_width, (s16)texture_height, (s16)(strip_width << 5), 0, 1024, 1024, 0);
        GfxRect_DrawTextured((s16)origin_x, (s16)(origin_y + texture_height), (s16)strip_width, (s16)(((unk_func_8260850C *)arg0)->unk_26 - texture_height * 2), (s16)((strip_width * 2) << 5), 0, 1024, 0, 0);
        GfxRect_DrawTextured((s16)origin_x, (s16)(origin_y + ((unk_func_8260850C *)arg0)->unk_26 - texture_height), (s16)strip_width, (s16)texture_height, (s16)((strip_width * 2) << 5), 0, 1024, 1024, 0);
        GfxRect_DrawTextured((s16)(origin_x + strip_width), (s16)(origin_y + ((unk_func_8260850C *)arg0)->unk_26 - texture_height), (s16)(((unk_func_8260850C *)arg0)->unk_24 - strip_width * 2), (s16)texture_height, (s16)((strip_width * 3) << 5), 0, 0, 1024, 0);
        GfxRect_DrawTextured((s16)(origin_x + ((unk_func_8260850C *)arg0)->unk_24 - strip_width), (s16)(origin_y + ((unk_func_8260850C *)arg0)->unk_26 - texture_height), (s16)strip_width, (s16)texture_height, (s16)((strip_width * 3) << 5), 0, 1024, 1024, 0);
        GfxRect_DrawTextured((s16)(origin_x + ((unk_func_8260850C *)arg0)->unk_24 - strip_width), (s16)(origin_y + texture_height), (s16)strip_width, (s16)(((unk_func_8260850C *)arg0)->unk_26 - texture_height * 2), (s16)((strip_width * 3) << 5), 0, 1024, 0, 0);
        if ((s16)strip_width == 0x1234) { // FAKE: empty if, emits no instructions; dropping it rescales the diff to 115
        }
        if ((s16)strip_width == 0x1234) { // FAKE: second empty if; dropping it alone also rescales the diff to 115
        }
        if ((s16)texture_height == 0x1234) { // FAKE: empty if; dropping it alone rescales the diff to 160
        }
    }
}
/* mkdraft:func_8260850C end */

extern s32 Texture_LoadBlock(u8 *);
extern void func_82607BF4(s32, u8 *, u8 *, s32, s32);
extern void GfxRect_DrawTextured(s16 x, s16 y, s16 width, s16 height, s16 s, s16 t, s16 dsdx, s16 dtdy, s32 cycle); // PORT: as defined in src/44E70.c
// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_8260899C(u8 *arg0, s32 arg1) {
    u8 *tex;
    s32 unused[2];
    f32 step;
    f32 bias;
    s16 x;
    s16 y;
    struct Color { u8 r, g, b, a; } prim;
    struct Color2 { u8 r, g, b, a; } env;
    s32 w;
    s32 h;
    f32 scale;

    tex = (u8 *)ResourceManager_GetTexture(0x52, 1);
    if (tex == NULL) {
        return;
    }

    w = *(s16 *)(arg0 + 0x24) - 10;
    h = *(s16 *)(arg0 + 0x26) - 10;
    scale = (f32)w / (f32)(u32)*(u16 *)tex;
    if (scale > 0.0f && w > 0 && h > 0) {
        if (arg1 != 0) {
            gSPDisplayList(D_800D0510++, D_80094E78);
            gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
            Texture_LoadBlock(tex);
        }

        func_82607BF4(*(s16 *)arg0, (u8 *)&prim, (u8 *)&env, *(s16 *)(arg0 + 0xC), (*(u16 *)(arg0 + 4) & 8) != 0);
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, prim.r, prim.g, prim.b, 255);
        step = 1024.0f / scale;
        gDPSetPrimColor(D_800D0510++, 0, 0, env.r, env.g, env.b, 255);

        x = *(s16 *)(arg0 + 0x14) + *(s16 *)(arg0 + 0x10);
        y = *(s16 *)(arg0 + 0x16) + *(s16 *)(arg0 + 0x12);

        bias = (step > 0.0f) ? 0.5f : -0.5f;

        GfxRect_DrawTextured((s16)(x + 5), (s16)(y + 5), *(s16 *)(arg0 + 0x24) - 10, *(s16 *)(arg0 + 0x26) - 10, 0, 0, (s32)(bias + step), 0x400, 0);
    }
}

/* mkdraft:func_82608C1C begin */
extern void GfxRect_DrawTextured(s16 x, s16 y, s16 width, s16 height, s16 s, s16 t, s16 dsdx, s16 dtdy, s32 cycle); // PORT: as defined in src/44E70.c

void func_82608C1C(u8 *arg0, s32 arg1) {
    s32 pad[2]; // FAKE: unused. Keeps the frame at 0xC8 so a0 has a home slot at
                // old_sp+0 and the color structs land at 0xA8/0xAC as in retail;
                // without it the frame is 0xC0 and the same source scores 34.
    s32 xpos;
    s16 ypos;
    s32 x;
    s16 y;
    struct Color1 { u8 r, g, b, a; } prim;
    struct Color2 { u8 r, g, b, a; } env;
    u8 *image;
    s32 i;
    f32 scale;
    f32 tex_scale;
    image = (u8 *)ResourceManager_GetTexture(0x52, 1);
    if (image != NULL) {
        scale = 120.0f / (f32)(*(u16 *)image);
        if (scale > 0.0f) {
            if (arg1 != 0) {
                gSPDisplayList(D_800D0510++, D_80094E78);
                gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
                Texture_LoadBlock(image);
            }
            if (arg0) {} // FAKE: empty test before the coordinate loads. The branch
                         // on arg0 leaves the pointer with a 0xC8(sp) home that the
                         // loop reloads each iteration, as retail does; without it IDO
                         // copies a0 into s4 at entry and the same source scores 1847.
            x = (s16)(*(s16 *)(arg0 + 0x14) + *(s16 *)(arg0 + 0x10));
            y = *(s16 *)(arg0 + 0x16) + *(s16 *)(arg0 + 0x12);
            ypos = y + 0x96;
            tex_scale = 1024.0f / scale;
            for (i = 0, xpos = x + 0xF; i < 4; i++) {
                func_82608270(&prim, &env, (*(s16 *)(arg0 + 2) << 2) + i);
                gDPPipeSync(D_800D0510++);
                gDPSetEnvColor(D_800D0510++, prim.r, prim.g, prim.b, 0xFF);
                gDPSetPrimColor(D_800D0510++, 0, 0, env.r, env.g, env.b, 0xFF);
                GfxRect_DrawTextured((s16)xpos, (s16)ypos, 120, 36, 0, 0, (s32)(tex_scale + (tex_scale > 0.0f ? 0.5f : -0.5f)), 0x400, 0);
                xpos += 135;
            }
        }
    }
}
/* mkdraft:func_82608C1C end */


// PORT: Texture_Draw is declared in port_types.h

void func_82608EC4(u8 *arg0, s32 arg1) {
    struct {
        s32 count;
        u16 *glyphs[1];
    } *text;
    s32 pad[1];
    u16 *glyph;
    s32 total_width;
    s32 cur_x;
    s32 i;
    s16 y;
    s16 x;
    struct Color { u8 r, g, b, a; } prim;
    struct Color2 { u8 r, g, b, a; } env;

    text = (void *)(arg0 + 0x30);
    total_width = 0;
    x = *(s16 *)(arg0 + 0x14) + *(s16 *)(arg0 + 0x10);
    y = *(s16 *)(arg0 + 0x16) + *(s16 *)(arg0 + 0x12);
    if (arg1 != 0) {
        gSPDisplayList(D_800D0510++, D_80094E78);
    }
    func_82607BF4(*(s16 *)arg0, (u8 *)&prim, (u8 *)&env, *(s16 *)(arg0 + 0xC), (*(u16 *)(arg0 + 4) & 8) != 0);
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, prim.r, prim.g, prim.b, 255);
    gDPSetPrimColor(D_800D0510++, 0, 0, env.r, env.g, env.b, 255);
    for (i = 0; i < text->count; i++) {
        glyph = text->glyphs[i];
        if (glyph != NULL) {
            total_width += *glyph;
        }
    }
    cur_x = x;
    cur_x += (*(s16 *)(arg0 + 0x24) - total_width) / 2;
    for (i = 0; i < text->count; i++) {
        glyph = text->glyphs[i];
        if (glyph != NULL) {
            Texture_Draw(cur_x, y + 9, glyph, 0, 0);
            cur_x += *glyph;
        }
    }
}
extern void GfxRect_DrawTextured(s16 x, s16 y, s16 width, s16 height, s16 s, s16 t, s16 dsdx, s16 dtdy, s32 cycle); // PORT: as defined in src/44E70.c
void func_826090F4(u8 *arg0, s32 arg1) {
    u8 *tex;
    s32 i;
    s16 x; // FAKE: unused, reserves the stack slot retail has
    struct { s16 x, y; } pos;
    struct Color { u8 r, g, b, a; } prim;
    struct Color2 { u8 r, g, b, a; } env;
    s16 y;
    u16 width;

    tex = (u8 *)ResourceManager_GetTexture(84, 0);
    pos.x = *(s16 *)(arg0 + 0x14) + *(s16 *)(arg0 + 0x10);
    pos.y = *(s16 *)(arg0 + 0x16) + *(s16 *)(arg0 + 0x12);
    if (arg1 != 0) {
        gSPDisplayList(D_800D0510++, D_80094E78);
        gDPSetRenderMode(D_800D0510++, 0x0F0A7008, 0);
        Texture_LoadBlock(tex);
    }
    func_82607BF4(*(s16 *)arg0, (u8 *)&prim, (u8 *)&env, *(s16 *)(arg0 + 0xC), (*(u16 *)(arg0 + 4) & 8) != 0);
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, prim.r, prim.g, prim.b, 255);
    gDPSetPrimColor(D_800D0510++, 0, 0, env.r, env.g, env.b, 255);
    y = pos.y + 36;
    for (i = 0; i < 4; i++) {
        GfxRect_DrawTextured(pos.x + i * 135 + 27, y, *(s16 *)tex, *(s16 *)(tex + 2), 0, 0, 1024, 1024, 0);
        width = *(u16 *)tex;
        GfxRect_DrawTextured(pos.x + i * 135 + width + 27, y, width, *(s16 *)(tex + 2), (width - 1) << 5, 0, -1024, 1024, 0);
    }
}

/* mkdraft:func_8260933C begin */
extern Gfx *D_800D0510;
// PORT: D_80094E38 is declared in a header
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h

void func_8260933C(u8 *arg0, s32 arg1) {
    s32 i;
    u8 *border;
    s32 k;
    void *tex; // PORT: a pointer (was 32-bit)
    s32 x;
    s32 y;
    s16 cx;
    s16 cy;

    border = arg0 + 0x30;
    cx = *(s16 *)(arg0 + 0x14) + *(s16 *)(arg0 + 0x10);
    cy = *(s16 *)(arg0 + 0x16) + *(s16 *)(arg0 + 0x12);
    if (arg1 != 0) {
        gSPDisplayList(D_800D0510++, D_80094E38);
    }
    for (i = 0; i < *(s16 *)border; i++) {
        k = *(s16 *)(arg0 + 2) * 4 + i;
        tex = ResourceManager_GetTexture(0x56, D_826156A8[k]);
        gDPPipeSync(D_800D0510++);
        switch (D_8261A490.unk_35BC.state) {
        case 6:
            gDPSetRenderMode(D_800D0510++, 0x0F0A7008, 0);
            x = cx + i * 135 + 35;
            y = cy + 36;
            break;
        case 5:
            x = cx + i * 135 + 35;
            y = cy + 36;
            if (i != *(s16 *)(border + 2)) {
                gDPSetRenderMode(D_800D0510++, 0x0F0A7008, 0);
            } else {
                gDPSetRenderMode(D_800D0510++, 0x504240, 0);
                gDPSetEnvColor(D_800D0510++, 255, 255, 255, 255 - D_8261A490.unk_35BC.alpha);
            }
            break;
        default:
            if (i != *(s16 *)(border + 2)) {
                x = cx + i * 135 + 35;
                y = cy + 36;
            } else {
                continue;
            }
            break;
        }
        Texture_Draw(x, y, tex, 0, 0);
    }
}
/* mkdraft:func_8260933C end */

extern Color_RGB8 D_826156B8;
extern Color_RGB8 D_826156BC;
extern void Gfx_LoadTextureBlock();
extern void GfxRect_DrawTextured(s16 x, s16 y, s16 width, s16 height, s16 s, s16 t, s16 dsdx, s16 dtdy, s32 cycle); // PORT: as defined in src/44E70.c
extern u8 *Texture_GetData(u8 *);
// Draws a trainer card image (a texture file entry, header swapped at load) as two 64-row strips.
void func_82609584(s32 arg0, s32 arg1, TextureRenderHeader *arg2, s32 arg3) {
    u8 *texture;
    Color_RGB8 *color;
    Color_RGB8 on;
    Color_RGB8 off;
    s32 i;

    if (arg2 != NULL) {
        texture = Texture_GetData((u8 *)arg2);
        on = D_826156B8;
        off = D_826156BC;
        if (arg3 != 0) {
            color = &on;
        } else {
            color = &off;
        }
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, color->r, color->g, color->b, 255);
        for (i = 0; i < 2; i++) {
            Gfx_LoadTextureBlock(texture + i * 0x1000, arg2->format, arg2->size, arg2->width, 32, 1, 0, 2, 2, 0, 0, 0, 0);
            GfxRect_DrawTextured(arg0, arg1 + i * 64, arg2->width * 2, 64, 0, 0, 512, 512, 0);
        }
    }
}

extern Gfx *D_800D0510;
// PORT: D_80094E38 is declared in a header

void func_82609730(BattlePrepPanel *arg0, s32 arg1) {
    s16 x;
    s16 y;
    s32 i;
    BattlePrepPanelData1 *d = &arg0->u.d1;

    if (arg1 != 0) {
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
    }
    x = arg0->h.pos.unk_00 + arg0->h.offset.unk_00;
    y = arg0->h.pos.unk_02 + arg0->h.offset.unk_02;
    for (i = 0; i < d->count; i++) {
        if (d->alpha[i] < 0xFF && d->images[i] != NULL) {
            func_82609584(x + (i * 0x86) + 0xB, y + 9, (TextureRenderHeader *)d->images[i], d->unk_12[i]);
        }
    }
}

// arg2 is the panel's image (payload offset 0 of types 4 and 6).
void func_82609868(BattlePrepPanel *arg0, s32 arg1, u8 *arg2) {
    s16 y;
    s16 x;
    s32 index;
    if (arg2 != NULL) {
        if (arg1 != 0) {
            gSPDisplayList(D_800D0510++, D_80094E38);
            gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
        }
        index = arg0->h.index;
        x = arg0->h.pos.unk_00 + arg0->h.offset.unk_00;
        y = arg0->h.pos.unk_02 + arg0->h.offset.unk_02;
        func_82609584(((s16 *)D_826156C0)[index] + x, ((s16 *)D_826156C4)[index] + y, (TextureRenderHeader *)arg2, 1);
    }
}

extern void GfxRect_DrawTextured(s16 x, s16 y, s16 width, s16 height, s16 s, s16 t, s16 dsdx, s16 dtdy, s32 cycle); // PORT: as defined in src/44E70.c
extern void Gfx_LoadTextureTile(u8 *, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32);
void func_82609938(s32 arg0, s32 arg1, u8 *arg2, s32 arg3, s32 arg4, s32 arg5) {
    s32 temp_v0;
    s32 var_s0;
    s32 var_s1;

    var_s1 = 0;
    if (arg4 > 0) {
        do {
            temp_v0 = arg4 - var_s1;
            if (temp_v0 < arg5) var_s0 = temp_v0;
            else var_s0 = arg5;
            Gfx_LoadTextureTile((arg3 * var_s1 * 2) + arg2, 0, 2, arg3, var_s0, 0, 0, arg3, var_s0 - 1, 0, 2, 2, 0, 0, 0, 0);
            GfxRect_DrawTextured((s16)arg0, (s16)(arg1 + var_s1), (s16)arg3, (s16)var_s0, 0, 0, 0x400, 0x400, 0);
            var_s1 += arg5;
        } while (var_s1 < arg4);
    }
}

extern Gfx *D_800D0510;
// PORT: D_80094E38 is declared in a header

// Draws a type 4 panel's Pokémon icons (party of 3 or 6, or 2x2 for a wide layout).
void func_82609A88(BattlePrepPanel *arg0, s32 arg1)
{
    s32 index;
    BattlePrepPanelData4 *d = &arg0->u.d4;
    s32 s1;
    s16 coordinates[2];
    PokeIconList44300 *entries;
    s16 *ptr;
    s16 spacing;
    s32 s2;
    s32 width;
    s32 height;
    s32 offset_x;
    s32 offset_y;
    s32 selected_row;
    s32 n;
    s32 idx;

    entries = D_8261A490.context->iconList;
    if (d->wide != 0)
    {
        ptr = D_826156CC;
        spacing = 0xD;
        n = 4;
        width = 0x66;
        height = 0x3E;
        offset_x = 0x59;
        offset_y = 0x31;
        selected_row = 0x14;
    }
    else
    {
        ptr = D_826156C8;
        n = 3;
        spacing = 0x10;
        width = 0x87;
        height = 0x5B;
        offset_x = 0x76;
        offset_y = 0x4E;
        selected_row = 0x10;
    }
    if (arg1 != 0)
    {
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
    }
    coordinates[0] = arg0->h.pos.unk_00 + arg0->h.offset.unk_00;
    coordinates[1] = arg0->h.pos.unk_02 + arg0->h.offset.unk_02;
    for (index = 0; index < d->count; index++)
    {
        if (d->wide != 0)
        {
            s1 = ((index / 6) * 2) + (index % 2);
            s2 = (index % 6) / 2;
        }
        else
        {
            s1 = index % n;
            s2 = index / n;
        }
        if (d->alpha[index] < 0xFF)
        {
            idx = D_8261A490.iconSlots[d->base + index];
            func_82609938(coordinates[0] + ptr[arg0->h.index] + (width * s1), coordinates[1] + spacing + (height * s2),
                          PokeIcon_GetImage(entries, idx), offset_x, offset_y, selected_row);
        }
    }
}

/* mkdraft:func_82609D84 begin */

// Draws a type 6 panel's Pokémon icons.
void func_82609D84(BattlePrepPanel *arg0, s32 arg1) {
    BattlePrepPanelData6 *d = &arg0->u.d6;
    s32 tilew;
    s16 offset_y;
    PokeIconList44300 *image;
    s16 *tbl;
    s16 mode;
    s32 cols;
    s32 rows;
    s32 rowoff;
    s16 offset_x;
    s32 index;

    image = D_8261A490.context->iconList;
    if (d->wide != 0) {
        tbl = D_826156D4;
        mode = 0x10;
        rowoff = 0x5B;
    } else {
        tbl = D_826156D0;
        mode = 0x11;
        rowoff = 0;
    }
    if (arg1 != 0) {
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
    }
    tilew = 0x87;
    cols = 3;
    rows = 3;
    offset_x = arg0->h.pos.unk_00 + arg0->h.offset.unk_00;
    offset_y = arg0->h.pos.unk_02 + arg0->h.offset.unk_02;
    for (index = 0; index < d->count; index++) {
        if (d->alpha[index] < 0xFF) {
            func_82609938(tbl[arg0->h.index] + offset_x + tilew * (index % cols),
                          offset_y + mode + rowoff * (index / rows),
                          PokeIcon_GetImage(image, D_8261A490.iconSlots[d->base + index]),
                          0x76, d->wide != 0 ? 0x4E : 0x90, 0x10);
        }
    }
}
/* mkdraft:func_82609D84 end */

// PORT: ResourceManager_GetTexture is declared in port_types.h
extern s32 Texture_LoadBlock(u8 *);
extern void func_82607BF4(s32, u8 *, u8 *, s32, s32);
extern void GfxRect_DrawTextured(s16 x, s16 y, s16 width, s16 height, s16 s, s16 t, s16 dsdx, s16 dtdy, s32 cycle); // PORT: as defined in src/44E70.c

void func_8260A0B8(BattlePrepPanel *arg0, s32 arg1) {
    BattlePrepPanelData4 *rows;
    u16 *texture;
    s32 stripWidth;
    s32 textureHeight;
    s32 pad1; // FAKE: unused; retail keeps an unread s32 at 0xE4 (score 328 without it)
    s16 originY;
    s16 originX;
    struct Color { u8 r, g, b, a; } prim;
    struct Color2 { u8 r, g, b, a; } env;
    s16 *offsets;
    s32 yBase;
    s32 cols;
    s32 stepX;
    s32 stepY;
    s32 width;
    s32 height;
    s32 pad2; // FAKE: unused; retail frame 0xF8 needs 19 automatic slots (score 444 without it)
    s32 x;
    s32 y;
    s32 i;

    rows = &arg0->u.d4;
    texture = (u16 *)ResourceManager_GetTexture(0x51, 0);
    stripWidth = ((s32) texture[0]) / 4;
    textureHeight = texture[1];
    if (texture != 0) {
        originX = (*((s16 *) (((u8 *) arg0) + 0x14))) + (*((s16 *) (((u8 *) arg0) + 0x10)));
        originY = (*((s16 *) (((u8 *) arg0) + 0x16))) + (*((s16 *) (((u8 *) arg0) + 0x12)));
        if (rows->wide != 0) {
            offsets = D_826156DC;
            yBase = 0xA;
            cols = 4;
            stepX = 0x66;
            stepY = 0x3E;
            width = 0x61;
            height = 0x39;
        } else {
            offsets = D_826156D8;
            yBase = 0xC;
            cols = 3;
            stepX = 0x87;
            stepY = 0x5B;
            width = 0x7D;
            height = 0x56;
        }
        if (arg1 != 0) {
            gSPDisplayList(D_800D0510++, D_80094E78);
            gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
            Texture_LoadBlock((u8 *) texture);
        }
        func_82607BF4(*((s16 *) arg0), (u8 *) (&prim), (u8 *) (&env), *((s16 *) (((u8 *) arg0) + 0xC)), ((*((u16 *) (((u8 *) arg0) + 4))) & 8) != 0);
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, prim.r, prim.g, prim.b, 255);
        gDPSetPrimColor(D_800D0510++, 0, 0, env.r, env.g, env.b, 255);
        for (i = 0; i < rows->count; i++) {
            x = (originX + offsets[*((s16 *) (((u8 *) arg0) + 2))]) + (stepX * (i % cols));
            y = (originY + yBase) + (stepY * (i / cols));
            GfxRect_DrawTextured((s16) x, (s16) y, (s16) stripWidth, (s16) textureHeight, (s16) (stripWidth * 0), 0, 0x400, 0x400, 0);
            GfxRect_DrawTextured((s16) (x + stripWidth), (s16) y, (s16) (width - (stripWidth * 2)), (s16) textureHeight, (s16) (stripWidth << 5), 0, 0, 0x400, 0);
            GfxRect_DrawTextured((s16) ((x + width) - stripWidth), (s16) y, (s16) stripWidth, (s16) textureHeight, (s16) (stripWidth << 5), 0, 0x400, 0x400, 0);
            GfxRect_DrawTextured((s16) x, (s16) (y + textureHeight), (s16) stripWidth, (s16) (height - (textureHeight * 2)), (s16) ((stripWidth * 2) << 5), 0, 0x400, 0, 0);
            GfxRect_DrawTextured((s16) x, (s16) ((y + height) - textureHeight), (s16) stripWidth, (s16) textureHeight, (s16) ((stripWidth * 2) << 5), 0, 0x400, 0x400, 0);
            GfxRect_DrawTextured((s16) (x + stripWidth), (s16) ((y + height) - textureHeight), (s16) (width - (stripWidth * 2)), (s16) textureHeight, (s16) ((stripWidth * 3) << 5), 0, 0, 0x400, 0);
            GfxRect_DrawTextured((s16) ((x + width) - stripWidth), (s16) ((y + height) - textureHeight), (s16) stripWidth, (s16) textureHeight, (s16) ((stripWidth * 3) << 5), 0, 0x400, 0x400, 0);
            GfxRect_DrawTextured((s16) ((x + width) - stripWidth), (s16) (y + textureHeight), (s16) stripWidth, (s16) (height - (textureHeight * 2)), (s16) ((stripWidth * 3) << 5), 0, 0x400, 0, 0);
        }
    }
}

void func_8260A6B4(BattlePrepPanel *arg0, s32 arg1) {
    BattlePrepPanelData6 *rows;
    u16 *texture;
    s32 stripWidth;
    s32 textureHeight;
    s32 i;
    s16 originY;
    s16 originX;
    struct Color { u8 r, g, b, a; } prim;
    struct Color2 { u8 r, g, b, a; } env;
    s16 *offsets;
    s32 yBaseA;
    s32 yBaseB;
    s32 cols;
    u32 stepY;
    s32 widthA;
    s32 heightA;
    s32 widthB;
    s32 heightB;
    s32 yB;
    s32 yA;
    s32 y;
    s32 pad; // FAKE: unused; keeps retail frame size 0x118

    rows = &arg0->u.d6;
    texture = (u16 *)ResourceManager_GetTexture(0x51, 0);
    stripWidth = ((s32) texture[0]) / 4;
    textureHeight = texture[1];
    if (texture != 0) {
        yBaseA = 0xD;
        // PORT: decomp FAKE dropped: it reads an uninitialized local (UB; clang may compile the path into a trap)
        yBaseB = 0xAC;
        originX = (*((s16 *) (((u8 *) arg0) + 0x14))) + (*((s16 *) (((u8 *) arg0) + 0x10)));
        originY = (*((s16 *) (((u8 *) arg0) + 0x16))) + (*((s16 *) (((u8 *) arg0) + 0x12)));
        cols = 3;
        if (rows->wide != 0) {
            offsets = D_826156E4;
            yBaseA = 0xC;
            yBaseB = 0xC;
            stepY = 0x5B;
            widthA = 0x7D;
            heightA = 0x56;
            widthB = 0x7D;
            heightB = 0x56;
        } else {
            offsets = D_826156E0;
            stepY = 0;
            widthA = 0x7E;
            heightA = 0x98;
            widthB = 0x7E;
            heightB = 0x10;
        }
        if (arg1 != 0) {
            gSPDisplayList(D_800D0510++, D_80094E78);
            gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
            Texture_LoadBlock((u8 *) texture);
        }
        func_82607BF4(*((s16 *) arg0), (u8 *) (&prim), (u8 *) (&env), *((s16 *) (((u8 *) arg0) + 0xC)), ((*((u16 *) (((u8 *) arg0) + 4))) & 8) != 0);
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, prim.r, prim.g, prim.b, 255);
        {
        s32 x;
        s32 xb;
        gDPSetPrimColor(D_800D0510++, 0, 0, env.r, env.g, env.b, 255);
        yA = originY + yBaseA;
        yB = originY + yBaseB;
        for (i = 0; i < rows->count; i++) {
            x = (originX + offsets[*((s16 *) (((u8 *) arg0) + 2))]) + (0x87 * (i % cols));
            xb = (originX + offsets[*((s16 *) (((u8 *) arg0) + 2))]) + (0x87 * (i % cols));
            y = yA + (stepY * (i / cols));
            GfxRect_DrawTextured((s16) x, (s16) y, (s16) stripWidth, (s16) textureHeight, (s16) (stripWidth * 0), 0, 0x400, 0x400, 0);
            GfxRect_DrawTextured((s16) (x + stripWidth), (s16) y, (s16) (widthA - (stripWidth * 2)), (s16) textureHeight, (s16) (stripWidth << 5), 0, 0, 0x400, 0);
            GfxRect_DrawTextured((s16) ((x + widthA) - stripWidth), (s16) y, (s16) stripWidth, (s16) textureHeight, (s16) (stripWidth << 5), 0, 0x400, 0x400, 0);
            GfxRect_DrawTextured((s16) x, (s16) (y + textureHeight), (s16) stripWidth, (s16) (heightA - (textureHeight * 2)), (s16) ((stripWidth * 2) << 5), 0, 0x400, 0, 0);
            GfxRect_DrawTextured((s16) x, (s16) ((y + heightA) - textureHeight), (s16) stripWidth, (s16) textureHeight, (s16) ((stripWidth * 2) << 5), 0, 0x400, 0x400, 0);
            GfxRect_DrawTextured((s16) (x + stripWidth), (s16) ((y + heightA) - textureHeight), (s16) (widthA - (stripWidth * 2)), (s16) textureHeight, (s16) ((stripWidth * 3) << 5), 0, 0, 0x400, 0);
            GfxRect_DrawTextured((s16) ((x + widthA) - stripWidth), (s16) ((y + heightA) - textureHeight), (s16) stripWidth, (s16) textureHeight, (s16) ((stripWidth * 3) << 5), 0, 0x400, 0x400, 0);
            GfxRect_DrawTextured((s16) ((x + widthA) - stripWidth), (s16) (y + textureHeight), (s16) stripWidth, (s16) (heightA - (textureHeight * 2)), (s16) ((stripWidth * 3) << 5), 0, 0x400, 0, 0);
            y = yB + (stepY * (i / cols));
            GfxRect_DrawTextured((s16) xb, (s16) y, (s16) stripWidth, (s16) textureHeight, (s16) (stripWidth * 0), 0, 0x400, 0x400, 0);
            GfxRect_DrawTextured((s16) (xb + stripWidth), (s16) y, (s16) (widthB - (stripWidth * 2)), (s16) textureHeight, (s16) (stripWidth << 5), 0, 0, 0x400, 0);
            GfxRect_DrawTextured((s16) ((xb + widthB) - stripWidth), (s16) y, (s16) stripWidth, (s16) textureHeight, (s16) (stripWidth << 5), 0, 0x400, 0x400, 0);
            GfxRect_DrawTextured((s16) xb, (s16) (y + textureHeight), (s16) stripWidth, (s16) (heightB - (textureHeight * 2)), (s16) ((stripWidth * 2) << 5), 0, 0x400, 0, 0);
            GfxRect_DrawTextured((s16) xb, (s16) ((y + heightB) - textureHeight), (s16) stripWidth, (s16) textureHeight, (s16) ((stripWidth * 2) << 5), 0, 0x400, 0x400, 0);
            GfxRect_DrawTextured((s16) (xb + stripWidth), (s16) ((y + heightB) - textureHeight), (s16) (widthB - (stripWidth * 2)), (s16) textureHeight, (s16) ((stripWidth * 3) << 5), 0, 0, 0x400, 0);
            GfxRect_DrawTextured((s16) ((xb + widthB) - stripWidth), (s16) ((y + heightB) - textureHeight), (s16) stripWidth, (s16) textureHeight, (s16) ((stripWidth * 3) << 5), 0, 0x400, 0x400, 0);
            GfxRect_DrawTextured((s16) ((xb + widthB) - stripWidth), (s16) (y + textureHeight), (s16) stripWidth, (s16) (heightB - (textureHeight * 2)), (s16) ((stripWidth * 3) << 5), 0, 0x400, 0, 0);
        }
        }
    }
}

void func_8260AF30(void *arg0, s32 arg1) {
    u8 *rows;
    u16 *texture;
    s32 strip_width;
    s32 texture_height;
    s32 pad1; // FAKE: unused; preserves 0xF8 stack layout
    s16 origin_y;
    s16 origin_x;
    struct { u8 r, g, b, a; } prim;
    struct { u8 r, g, b, a; } env;
    s32 x_base;
    s32 y_base;
    s32 cols;
    s32 step_x;
    s32 step_y;
    s32 width;
    s32 height;
    s32 x;
    s32 y;
    s32 i;

    texture = (u16 *)ResourceManager_GetTexture(81, 0);
    strip_width = (s32)texture[0] / 4;
    texture_height = texture[1];
    if (texture != NULL) {
        origin_x = *(s16 *)((u8 *)arg0 + 0x14) + *(s16 *)((u8 *)arg0 + 0x10);
        origin_y = *(s16 *)((u8 *)arg0 + 0x16) + *(s16 *)((u8 *)arg0 + 0x12);
        x_base = 12;
        y_base = 147;
        cols = 4;
        step_x = 135;
        step_y = 0;
        width = 126;
        height = 42;
        if (arg1 != 0) {
            gSPDisplayList(D_800D0510++, D_80094E78);
            gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
            Texture_LoadBlock((u8 *)texture);
        }
        func_82607BF4(*(s16 *)arg0, (u8 *)&prim, (u8 *)&env, *(s16 *)((u8 *)arg0 + 12), (*(u16 *)((u8 *)arg0 + 4) & 8) != 0);
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, prim.r, prim.g, prim.b, 255);
        gDPSetPrimColor(D_800D0510++, 0, 0, env.r, env.g, env.b, 255);
        for (i = 0; i < 4; i++) {
            x = (origin_x + x_base) + (step_x * (i % cols));
            y = (origin_y + y_base) + (step_y * (i / cols));
            GfxRect_DrawTextured((s16)x, (s16)y, (s16)strip_width, (s16)texture_height, (s16)((strip_width * 0) << 5), 0, 1024, 1024, 0);
            GfxRect_DrawTextured((s16)(x + strip_width), (s16)y, (s16)(width - strip_width * 2), (s16)texture_height, (s16)(strip_width << 5), 0, 0, 1024, 0);
            GfxRect_DrawTextured((s16)((x + width) - strip_width), (s16)y, (s16)strip_width, (s16)texture_height, (s16)(strip_width << 5), 0, 1024, 1024, 0);
            GfxRect_DrawTextured((s16)x, (s16)(y + texture_height), (s16)strip_width, (s16)(height - texture_height * 2), (s16)((strip_width * 2) << 5), 0, 1024, 0, 0);
            GfxRect_DrawTextured((s16)x, (s16)((y + height) - texture_height), (s16)strip_width, (s16)texture_height, (s16)((strip_width * 2) << 5), 0, 1024, 1024, 0);
            GfxRect_DrawTextured((s16)(x + strip_width), (s16)((y + height) - texture_height), (s16)(width - strip_width * 2), (s16)texture_height, (s16)((strip_width * 3) << 5), 0, 0, 1024, 0);
            GfxRect_DrawTextured((s16)((x + width) - strip_width), (s16)((y + height) - texture_height), (s16)strip_width, (s16)texture_height, (s16)((strip_width * 3) << 5), 0, 1024, 1024, 0);
            GfxRect_DrawTextured((s16)((x + width) - strip_width), (s16)(y + texture_height), (s16)strip_width, (s16)(height - texture_height * 2), (s16)((strip_width * 3) << 5), 0, 1024, 0, 0);
        }
    }
}
void func_8260B424(void *arg0, s32 arg1) {
    u8 *rows;
    u16 *texture;
    s32 strip_width;
    s32 texture_height;
    s32 pad1; // FAKE: unused; preserves 0xF0 stack layout
    s16 origin_y;
    s16 origin_x;
    struct { u8 r, g, b, a; } prim;
    struct { u8 r, g, b, a; } env;
    s32 x_base;
    s32 y_base;
    s32 step_y;
    s32 width;
    s32 height;
    s32 x;
    s32 y;
    s32 i;

    texture = (u16 *)ResourceManager_GetTexture(81, 0);
    strip_width = (s32)texture[0] / 4;
    texture_height = texture[1];
    if (texture != NULL) {
        origin_x = *(s16 *)((u8 *)arg0 + 0x14) + *(s16 *)((u8 *)arg0 + 0x10);
        origin_y = *(s16 *)((u8 *)arg0 + 0x16) + *(s16 *)((u8 *)arg0 + 0x12);
        x_base = 21;
        y_base = 45;
        step_y = 71;
        width = 261;
        height = 57;
        if (arg1 != 0) {
            gSPDisplayList(D_800D0510++, D_80094E78);
            gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
            Texture_LoadBlock((u8 *)texture);
        }
        func_82607BF4(*(s16 *)arg0, (u8 *)&prim, (u8 *)&env, *(s16 *)((u8 *)arg0 + 12), (*(u16 *)((u8 *)arg0 + 4) & 8) != 0);
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, prim.r, prim.g, prim.b, 255);
        gDPSetPrimColor(D_800D0510++, 0, 0, env.r, env.g, env.b, 255);
        for (i = 0; i < 2; i++) {
            x = origin_x + x_base;
            y = (origin_y + y_base) + (step_y * i);
            GfxRect_DrawTextured((s16)x, (s16)y, (s16)strip_width, (s16)texture_height, (s16)((strip_width * 0) << 5), 0, 1024, 1024, 0);
            GfxRect_DrawTextured((s16)(x + strip_width), (s16)y, (s16)(width - strip_width * 2), (s16)texture_height, (s16)(strip_width << 5), 0, 0, 1024, 0);
            GfxRect_DrawTextured((s16)((x + width) - strip_width), (s16)y, (s16)strip_width, (s16)texture_height, (s16)(strip_width << 5), 0, 1024, 1024, 0);
            GfxRect_DrawTextured((s16)x, (s16)(y + texture_height), (s16)strip_width, (s16)(height - texture_height * 2), (s16)((strip_width * 2) << 5), 0, 1024, 0, 0);
            GfxRect_DrawTextured((s16)x, (s16)((y + height) - texture_height), (s16)strip_width, (s16)texture_height, (s16)((strip_width * 2) << 5), 0, 1024, 1024, 0);
            GfxRect_DrawTextured((s16)(x + strip_width), (s16)((y + height) - texture_height), (s16)(width - strip_width * 2), (s16)texture_height, (s16)((strip_width * 3) << 5), 0, 0, 1024, 0);
            GfxRect_DrawTextured((s16)((x + width) - strip_width), (s16)((y + height) - texture_height), (s16)strip_width, (s16)texture_height, (s16)((strip_width * 3) << 5), 0, 1024, 1024, 0);
            GfxRect_DrawTextured((s16)((x + width) - strip_width), (s16)(y + texture_height), (s16)strip_width, (s16)(height - texture_height * 2), (s16)((strip_width * 3) << 5), 0, 1024, 0, 0);
        }
    }
}

/* mkdraft:func_8260B8CC begin */
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void GfxRect_DrawTextured(s16 x, s16 y, s16 width, s16 height, s16 s, s16 t, s16 dsdx, s16 dtdy, s32 cycle); // PORT: as defined in src/44E70.c

void func_8260B8CC(s32 x, s32 y, s32 width, s32 height) {
    void *resource; // PORT: a pointer (was 32-bit)
    s32 tile_width;
    s32 tile_height;

    resource = ResourceManager_GetTexture(81, 0);
    tile_width = ((u16 *)resource)[0];
    tile_height = ((u16 *)resource)[1];
    tile_width /= 4;
    GfxRect_DrawTextured(x, y, tile_width, tile_height, 0, 0, 1024, 1024, 0);
    GfxRect_DrawTextured(x + tile_width, y, width - tile_width * 2, tile_height,
                  tile_width << 5, 0, 0, 1024, 0);
    GfxRect_DrawTextured(x + width - tile_width, y, tile_width, tile_height,
                  tile_width << 5, 0, 1024, 1024, 0);
    GfxRect_DrawTextured(x, y + tile_height, tile_width, height - tile_height * 2,
                  (tile_width * 2) << 5, 0, 1024, 0, 0);
    GfxRect_DrawTextured(x, y + height - tile_height, tile_width, tile_height,
                  (tile_width * 2) << 5, 0, 1024, 1024, 0);
    GfxRect_DrawTextured(x + tile_width, y + height - tile_height,
                  width - tile_width * 2, tile_height,
                  (tile_width * 3) << 5, 0, 0, 1024, 0);
    GfxRect_DrawTextured(x + width - tile_width, y + height - tile_height,
                  tile_width, tile_height, (tile_width * 3) << 5, 0, 1024, 1024, 0);
    GfxRect_DrawTextured(x + width - tile_width, y + tile_height,
                  tile_width, height - tile_height * 2,
                  (tile_width * 3) << 5, 0, 1024, 0, 0);
}
/* mkdraft:func_8260B8CC end */

extern s32 Texture_LoadBlock(u8 *);
extern void func_82607BF4(s32, u8 *, u8 *, s32, s32);
extern void func_8260B8CC(s32, s32, s32, s32);
// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_8260BBA8(void *arg0, s32 arg1) {
    void *temp_v0; // PORT: a pointer (was 32-bit)
    s16 sp4A;
    s16 sp48;
    struct Color { u8 r; u8 g; u8 b; u8 a; } sp44;
    struct Color2 { u8 r; u8 g; u8 b; u8 a; } sp40;

    temp_v0 = ResourceManager_GetTexture(0x51, 0);
    if (temp_v0 != 0) {
        sp48 = *(s16 *)((u8 *)arg0 + 0x14) + *(s16 *)((u8 *)arg0 + 0x10);
        sp4A = *(s16 *)((u8 *)arg0 + 0x16) + *(s16 *)((u8 *)arg0 + 0x12);
        if (arg1 != 0) {
            gSPDisplayList(D_800D0510++, D_80094E78);
            gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
            Texture_LoadBlock((u8 *)temp_v0);
        }
        func_82607BF4(*(s16 *)arg0, (u8 *)&sp44, (u8 *)&sp40,
                      *(s16 *)((u8 *)arg0 + 0xC),
                      (*(u16 *)((u8 *)arg0 + 4) & 8) != 0);
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, sp44.r, sp44.g, sp44.b, 0xFF);
        gDPSetPrimColor(D_800D0510++, 0, 0, sp40.r, sp40.g, sp40.b, 0xFF);
        func_8260B8CC(sp48 + 0x36, sp4A + 0x24, 0x12C, 0x61);
        func_8260B8CC(sp48 + 0x36, sp4A + 0xAC, 0x12C, 0x52);
    }
}

extern void Gfx_FillRectRgb(s16 arg0, s16 arg1, s16 arg2, s16 arg3, u8 arg4, u8 arg5, u8 arg6); // PORT: as defined in src/44E70.c
void func_8260BD50(u8 *arg0, s32 arg1) {
    s16 x = *(s16 *)(arg0 + 0x14) + *(s16 *)(arg0 + 0x10);
    s16 y = *(s16 *)(arg0 + 0x16) + *(s16 *)(arg0 + 0x12);
    s32 i;

    if (arg1 != 0) {
        gSPDisplayList(D_800D0510++, D_80094D90);
    }

    for (i = 0; i < 142; i += 71) {
        Gfx_FillRectRgb(x + 21, y + 45 + i, 261, 57, 0, 0, 0);
    }
}

extern void Gfx_FillRectRgb(s16 arg0, s16 arg1, s16 arg2, s16 arg3, u8 arg4, u8 arg5, u8 arg6); // PORT: as defined in src/44E70.c

void func_8260BE24(u8 *arg0, s32 arg1) {
    s16 pad;
    s16 temp_t1;
    s16 temp_t0;
    temp_t1 = *(s16 *)(arg0 + 0x14) + *(s16 *)(arg0 + 0x10);
    temp_t0 = *(s16 *)(arg0 + 0x16) + *(s16 *)(arg0 + 0x12);
    if (arg1 != 0) {
        gSPDisplayList(D_800D0510++, D_80094D90);
    }
    Gfx_FillRectRgb(temp_t1 + 0x3A, temp_t0 + 0x28, 0x124, 0x59, 0, 0, 0);
    Gfx_FillRectRgb(temp_t1 + 0x3A, temp_t0 + 0xB0, 0x124, 0x4A, 0, 0, 0);
}

/* mkdraft:func_8260BEF4 begin */
s32 HpBar_GetColorClass(s32, s32);                        /* extern */
extern Color_RGBA8 D_826156F0;
extern Color_RGBA8 D_826156F4;
extern Color_RGBA8 D_826156F8;

// Draws a type 6 panel's HP bars.
void func_8260BEF4(BattlePrepPanel *arg0, s32 arg1) {
    s16 originX;
    s16 originY;
    s16 *offsets;
    s16 yBase;
    s32 stepY;
    Color_RGBA8 *color;
    TextureRenderHeader *bar;
    s32 width;
    s32 i;
    BattlePrepPanelData6 *d = &arg0->u.d6;

    bar = ResourceManager_GetTexture(0x52, 0);
    if (d->wide != 0) {
        offsets = D_826156EC;
        yBase = 0x4F;
        stepY = 0x5B;
    } else {
        offsets = D_826156E8;
        yBase = 0xB0;
        stepY = 0;
    }
    originX = arg0->h.pos.unk_00 + arg0->h.offset.unk_00;
    originY = arg0->h.pos.unk_02 + arg0->h.offset.unk_02;
    if (arg1 != 0) {
        gSPDisplayList(D_800D0510++, D_80094E38);
        gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
        Gfx_LoadTextureBlock(Texture_GetData((u8 *)bar), bar->format, bar->size, bar->width, (s32)bar->height, 1, 0, 0, 0, 3, 3, 0, 0);
    }
    for (i = 0; i < d->count; i++) {
        color = NULL;
        if (d->maxHp[i] != 0) {
            width = (s32)(d->shownHp[i] * 0x74) / d->maxHp[i];
        } else {
            width = 0;
        }
        if (d->shownHp[i] != 0) {
            if (d->shownHp[i] == d->maxHp[i] || d->shownHp[i] == d->targetHp[i]) {
                width = (width / 4) * 4;
            }
            switch (HpBar_GetColorClass(d->shownHp[i] & 0xFFFF, d->maxHp[i] & 0xFFFF)) {
            case 0:
                color = &D_826156F0;
                break;
            case 1:
                color = &D_826156F4;
                break;
            case 2:
                color = &D_826156F8;
                break;
            }
            if (color != NULL) {
                gDPPipeSync(D_800D0510++);
                gDPSetEnvColor(D_800D0510++, color->r, color->g, color->b, 0xFF);
            }
            GfxRect_DrawTextured((s16)(offsets[arg0->h.index] + originX + ((i % 3) * 0x87)),
                                 (s16)(originY + yBase + (stepY * (i / 3))), (s16)width, (s16)bar->height, 0, 0,
                                 0x400, 0x400, 0);
        }
    }
}
/* mkdraft:func_8260BEF4 end */

extern s32 Texture_LoadBlock(u8 *);
extern void func_82607BF4(s32, u8 *, u8 *, s32, s32);
extern void GfxRect_DrawTextured(s16 x, s16 y, s16 width, s16 height, s16 s, s16 t, s16 dsdx, s16 dtdy, s32 cycle); // PORT: as defined in src/44E70.c
#define FRAME9(X, Y, W, H) \
    GfxRect_DrawTextured((s16) (X), (s16) (Y), (s16) stripWidth, (s16) textureHeight, (s16) (stripWidth * 0), 0, 0x400, 0x400, 0); \
    GfxRect_DrawTextured((s16) ((X) + stripWidth), (s16) (Y), (s16) ((W) - (stripWidth * 2)), (s16) textureHeight, (s16) (stripWidth << 5), 0, 0, 0x400, 0); \
    GfxRect_DrawTextured((s16) (((X) + (W)) - stripWidth), (s16) (Y), (s16) stripWidth, (s16) textureHeight, (s16) (stripWidth << 5), 0, 0x400, 0x400, 0); \
    GfxRect_DrawTextured((s16) (X), (s16) ((Y) + textureHeight), (s16) stripWidth, (s16) ((H) - (textureHeight * 2)), (s16) ((stripWidth * 2) << 5), 0, 0x400, 0, 0); \
    GfxRect_DrawTextured((s16) (X), (s16) (((Y) + (H)) - textureHeight), (s16) stripWidth, (s16) textureHeight, (s16) ((stripWidth * 2) << 5), 0, 0x400, 0x400, 0); \
    GfxRect_DrawTextured((s16) ((X) + stripWidth), (s16) (((Y) + (H)) - textureHeight), (s16) ((W) - (stripWidth * 2)), (s16) textureHeight, (s16) ((stripWidth * 3) << 5), 0, 0, 0x400, 0); \
    GfxRect_DrawTextured((s16) (((X) + (W)) - stripWidth), (s16) (((Y) + (H)) - textureHeight), (s16) stripWidth, (s16) textureHeight, (s16) ((stripWidth * 3) << 5), 0, 0x400, 0x400, 0); \
    GfxRect_DrawTextured((s16) (((X) + (W)) - stripWidth), (s16) ((Y) + textureHeight), (s16) stripWidth, (s16) ((H) - (textureHeight * 2)), (s16) ((stripWidth * 3) << 5), 0, 0x400, 0, 0)
/* Filler for D_82615600..D_826156FB (fragment20 data blob), so
 * func_8260C2B0's statics land at D_826156FC (.data pinned in datamig_bss.ld). */
static u8 sFragment20DataGap0[0xFC] = { 0 };

void func_8260C2B0(u8 *arg0, s32 arg1) {
    u8 *sub;
    u16 *texture;
    s32 stripWidth;
    s32 textureHeight;
    s32 i;
    s16 originY;
    s16 originX;
    s32 phase;
    s32 alpha;
    s32 x;
    s32 y;
    Gfx *gfx;
    s32 width;
    s32 height;
    static u32 D_826156FC = 0;
    static s32 D_82615700 = 10;
    static s32 D_82615704 = 20;

    // PORT: decomp FAKE dropped: it reads an uninitialized local (UB; clang may compile the path into a trap)
    // PORT: decomp FAKE dropped: it reads an uninitialized local (UB; clang may compile the path into a trap)
    sub = ((u8 *) arg0) + 0x30;
    width = 0x88;
    height = 0x88;
    texture = (u16 *)ResourceManager_GetTexture(0x53, 1);
    stripWidth = ((s32) texture[0]) / 4;
    textureHeight = texture[1];
    if (arg1 != 0) {
        phase = D_826156FC % (u32) (D_82615700 + D_82615704);
        gfx = D_800D0510++;
        gfx->words.w0 = 0xDE000000; gfx->words.w1 = (uintptr_t)((u8 *)D_80094E38);
        Texture_LoadBlock((u8 *) texture);
        if (phase < D_82615700) {
            alpha = (phase * 0xFF) / D_82615700;
        } else {
            alpha = 0xFF - ((phase - D_82615700) * 0xFF) / D_82615704;
        }
        gfx = D_800D0510++;
        gfx->words.w0 = 0xFB000000; gfx->words.w1 = (alpha & 0xFF) | 0xFFFF00;
        D_826156FC++;
        if (arg0) { } // FAKE
    }
    originX = *(s16 *)(arg0 + 0x14) + *(s16 *)(arg0 + 0x10);
    originY = *(s16 *)(arg0 + 0x16) + *(s16 *)(arg0 + 0x12);
    for (i = 0; i < *(s16 *) (sub + 4); i++) {
        if (*(s16 *) sub != 0 && *(s16 *) (sub + 0xA + i * 2) < 0xFF && i == *(s16 *) (sub + 2)) {
            x = originX + i * 0x86 + 7;
            y = originY + 5;
            FRAME9(x, y, width, height);
        }
    }
}

// PORT: Texture_DrawFlipped is declared in port_types.h
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: D_80094E78 is declared in a header
extern Gfx * D_800D0510;
void func_8260C7D4(BattlePrepPanel *arg0, s32 arg1) {
    s16 y; s16 x; void *result; BattlePrepPanelData1 *d = &arg0->u.d1; s32 index; s32 stride;
    stride = 0x86; result = ResourceManager_GetTexture(0x58, 1);
    x = arg0->h.pos.unk_00 + arg0->h.offset.unk_00;
    y = arg0->h.pos.unk_02 + arg0->h.offset.unk_02;
    if (arg1 != 0) { gSPDisplayList(D_800D0510++, D_80094E78); gDPSetRenderMode(D_800D0510++, 0x0F0A7008, 0); }
    gDPPipeSync(D_800D0510++); gDPSetEnvColor(D_800D0510++, 255,255,255,255); gDPSetPrimColor(D_800D0510++,0,0,0x32,0,0,255);
    for (index = 0; index < d->count; index++) {
        if (d->unk_54[index] != 0 && d->alpha[index] < 0xFF) Texture_DrawFlipped(x + stride * index + 0x1B, y + 0x1B, result, 0, 0x100, 0);
    }
}

/* mkdraft:func_8260C988 begin */
// PORT: Texture_DrawFlipped is declared in port_types.h
// PORT: ResourceManager_GetTexture is declared in port_types.h

void func_8260C988(BattlePrepPanel *arg0, s32 arg1) {
    s32 px; s32 yoff; s16 y; s16 x; void *result;
    BattlePrepPanelData6 *d = &arg0->u.d6; s32 index; s16 *table; s32 row; s32 cols; s32 step = 0x87;
    if (d->wide != 0) {
        result = ResourceManager_GetTexture(0x58, 0);
        table = D_8261570C;
        yoff = 0x12;
        row = 0x5B;
    } else {
        result = ResourceManager_GetTexture(0x58, 1);
        table = D_82615708;
        yoff = 0x2C;
        row = 0;
    }
    x = arg0->h.pos.unk_00 + arg0->h.offset.unk_00;
    y = arg0->h.pos.unk_02 + arg0->h.offset.unk_02;
    if (arg1 != 0) { gSPDisplayList(D_800D0510++, D_80094E78); gDPSetRenderMode(D_800D0510++, 0x0F0A7008, 0); }
    gDPPipeSync(D_800D0510++); gDPSetEnvColor(D_800D0510++, 255,255,255,255); gDPSetPrimColor(D_800D0510++,0,0,0x32,0,0,255);
    cols = 3;
    for (index = 0; index < d->count; index++) {
        px = x + table[arg0->h.index] + step * (index % cols);
        if (d->unk_25C[index] != 0 && d->alpha[index] < 0xFF) {
            Texture_DrawFlipped(px, y + yoff + row * (index / cols), result, 0, 0x100, 0);
        }
    }
}
/* mkdraft:func_8260C988 end */

extern u8 *Texture_GetData(u8 *);
extern void Gfx_LoadTextureBlock();
extern void GfxRect_DrawTextured(s16 x, s16 y, s16 width, s16 height, s16 s, s16 t, s16 dsdx, s16 dtdy, s32 cycle); // PORT: as defined in src/44E70.c
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void func_82607BF4(s32, u8 *, u8 *, s32, s32);
void func_8260CC24(u8 *arg0, s32 arg1, s32 arg2) {
    u8 *base;
    u8 *tex;
    s32 i;
    s32 value;
    struct Color { u8 r,g,b,a; } prim;
    struct Color2 { u8 r,g,b,a; } env;
    s32 clipped;
    s32 amount;
    s16 x;
    s16 y;
    s32 unused[2];
    base = arg0 + 0x30;
    tex = (u8 *)ResourceManager_GetTexture(0x51, 2);
    if (tex == NULL) return;
    if (arg1 == 0 && arg2 != 0) {
        gSPDisplayList(D_800D0510++, D_80094E78);
        gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
    }
    if (arg2 != 0) {
        u8 *pixels = Texture_GetData(tex);
        Gfx_LoadTextureBlock(pixels + ((*(u16 *)tex * 0x3E * arg1) / 2), tex[4], tex[5], *(u16 *)tex, 62U, 1, 0, 2, 2, 0, 0, 0, 0);
    }
    if (arg1 == 0) {
        func_82607BF4(*(s16 *)arg0, (u8 *)&prim, (u8 *)&env, *(s16 *)(arg0 + 0xC), (*(u16 *)(arg0 + 4) & 8) != 0);
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, prim.r, prim.g, prim.b, 255);
        gDPSetPrimColor(D_800D0510++, 0, 0, env.r, env.g, env.b, 255);
    }
    x = *(s16 *)(arg0 + 0x14) + *(s16 *)(arg0 + 0x10);
    y = *(s16 *)(arg0 + 0x16) + *(s16 *)(arg0 + 0x12);
    for (i = 0; i < *(s16 *)(base + 4); i++) {
        value = (*(u16 *)(tex + 2) * *(s16 *)(base + 0xA + i * 2)) / 255;
        clipped = value >= 0x3E ? 0x3E : value;
        amount = arg1 == 0 ? value - clipped : clipped;
        if (amount > 0) {
            GfxRect_DrawTextured((s16)(x + i * 0x86 + 0xB), (s16)(y + (value - clipped) * arg1 + 9), *(s16 *)tex, (s16)amount, 0, (0x3E - amount) << 5, 0x400, 0x400, 0);
        }
    }
}

extern void Gfx_SetScissorRect(Gfx **, s16, s16, s16, s32);
// PORT: StageContext_GetCurrent is declared in port_types.h
// PORT: func_8004D1C4 is declared in port_types.h

// Draws a type 4 panel's Poké Ball covers, raised as each icon fades in.
void func_8260CF84(u8 *arg0, s32 arg1)
{
  BattlePrepPanelData4 *base;
  s32 i;
  s32 col;
  s16 *ctx; // StageContext_GetCurrent: screen width, height
  s32 flag;
  s16 y;
  s16 x;
  struct Color
  {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
  } env;
  struct Color2
  {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
  } prim;
  s32 v; // FAKE: unused; keeps the stack frame at 0xC8 (removal shifts every sp offset)
  s16 *tbl;
  s16 yoff;
  s32 cols;
  s32 xstride;
  s32 ystride;
  s32 row;
  u8 *tex;
  s32 h; // FAKE: unused; keeps the stack frame at 0xC8 (removal shifts every sp offset)
  s32 ypos;
  s32 xpos;
  s32 dy;
  base = &((BattlePrepPanel *)arg0)->u.d4;
  ctx = StageContext_GetCurrent();
  flag = 0;
  if (base->wide != 0)
  {
    tex = (u8 *) ResourceManager_GetTexture(0x6D, 2);
    tbl = D_82615714;
    yoff = 0xD;
    cols = 4;
    xstride = 0x66;
    ystride = 0x3E;
  }
  else
  {
    tex = (u8 *) ResourceManager_GetTexture(0x6D, 1);
    tbl = D_82615710;
    yoff = 0x10;
    cols = 3;
    xstride = 0x87;
    ystride = 0x5B;
  }
  Texture_GetData(tex);
  x = (*((s16 *) (arg0 + 0x14))) + (*((s16 *) (arg0 + 0x10)));
  y = (*((s16 *) (arg0 + 0x16))) + (*((s16 *) (arg0 + 0x12)));
  if (arg1 != 0)
  {
    gSPDisplayList(D_800D0510++, D_80094E78);
    gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
  }
  func_82607BF4(*((s16 *) arg0), (u8 *) (&env), (u8 *) (&prim), *((s16 *) (arg0 + 0xC)), ((*((u16 *) (arg0 + 4))) & 8) != 0);
  gDPPipeSync(D_800D0510++);
  gDPSetEnvColor(D_800D0510++, env.r, env.g, env.b, 255);
  gDPSetPrimColor(D_800D0510++, 0, 0, prim.r, prim.g, prim.b, 255);
  i = 0;
  if (base->count > 0)
  {
    do
    {
      if (base->wide != 0)
      {
        col = ((i / 6) * 2) + (i % 2);
        row = (i % 6) / 2;
      }
      else
      {
        col = i % cols;
        row = i / cols;
      }
      dy = (*((u16 *) (tex + 2))) - (((*((u16 *) (tex + 2))) * base->alpha[i]) / 255);
      xpos = (x + tbl[*((s16 *) (arg0 + 2))]) + (xstride * col);
      // FAKE: the "* 0" nudge is a no-op; it forces IDO/uopt to reuse the dy quotient and compare v directly (removing it ripples, score 420).
      if (base->alpha[i] > (((base->alpha[i] * (*((u16 *) (tex + 2)))) / 255) * 0))
      {
        if (base->alpha[i] < 0xFF)
        {
          flag = 1;
          ypos = (y + yoff) + (ystride * row);
          Gfx_SetScissorRect(&D_800D0510, xpos, ypos, *((s16 *) tex), *((u16 *) (tex + 2)));
        }
        else
        {
          flag = 0;
          Gfx_SetScissorRect(&D_800D0510, 0, 0, ctx[0], ctx[1]);
          ypos = (y + yoff) + (ystride * row);
        }
        func_8004D1C4(xpos, ypos - dy, 0xA, 0, tex, 0, 0);
      }
      i++;
    }
    while (i < base->count);
  }
  if (flag != 0)
  {
    Gfx_SetScissorRect(&D_800D0510, 0, 0, ctx[0], ctx[1]);
  }
}

// PORT: ResourceManager_GetTexture is declared in port_types.h

void *func_8260D3F4(s32 arg0, s32 arg1, s32 arg2) {
    void *var_v0; // PORT: a pointer (was 32-bit)

    if (arg0 != 0) {
        var_v0 = ResourceManager_GetTexture(0x6D, 1);
    } else {
        var_v0 = ResourceManager_GetTexture(0x6D, 0);
    }
    return var_v0;
}

/* mkdraft:func_8260D440 begin */
extern void Gfx_SetScissorRect(Gfx **, s16, s16, s16, s32);
// PORT: func_8004D1C4 is declared in port_types.h
// PORT: StageContext_GetCurrent is declared in port_types.h
extern void func_82607BF4(s32, u8 *, u8 *, s32, s32);
// PORT: D_80094E78 is declared in a header
extern Gfx * D_800D0510;

// Draws a type 6 panel's Poké Ball covers.
void func_8260D440(void *arg0, s32 arg1) {
    s32 unused; /* FAKE: reserves 0xB8; 192 without it */
    s16 *img;
    s32 flag;
    struct { s16 x, y; } pos;
    struct { u8 r, g, b, a; } prim;
    struct { u8 r, g, b, a; } env;
    s16 *tbl;
    s16 yofs;
    s32 cells;
    u16 unused16; /* FAKE: reserves 0xB2; 288 without it */
    s32 dy;
    s16 *tex;
    s32 i;
    s32 xpos;
    s32 ypos;
    s32 sub;
    BattlePrepPanelData6 *state;

    state = &((BattlePrepPanel *)arg0)->u.d6;
    img = StageContext_GetCurrent();
    flag = 0;
    if (state->wide != 0) {
        tbl = D_8261571C;
        yofs = 0x10;
        dy = 0x5B;
    } else {
        tbl = D_82615718;
        yofs = 0x11;
        dy = 0;
    }
    pos.x = *(s16 *)((u8 *)arg0 + 0x14) + *(s16 *)((u8 *)arg0 + 0x10);
    pos.y = *(s16 *)((u8 *)arg0 + 0x16) + *(s16 *)((u8 *)arg0 + 0x12);
    if (arg1 != 0) {
        gSPDisplayList(D_800D0510++, D_80094E78);
        gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
    }
    func_82607BF4(*(s16 *)arg0, (u8 *)&prim, (u8 *)&env, *(s16 *)((u8 *)arg0 + 0xC), (*(u16 *)((u8 *)arg0 + 4) & 8) != 0);
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, prim.r, prim.g, prim.b, 255);
    gDPSetPrimColor(D_800D0510++, 0, 0, env.r, env.g, env.b, 255);
    i = 0;
    if (state->count > 0) {
        do {
            tex = (s16 *)func_8260D3F4(state->wide, state->unk_0E, i);
            cells = (s32)((u32)*(u16 *)((u8 *)tex + 2) * (u32)state->alpha[i]) / 255;
            sub = *(u16 *)((u8 *)tex + 2) - cells;
            xpos = tbl[*(s16 *)((u8 *)arg0 + 2)] + pos.x + (i % 3) * 0x87;
            if (state->alpha[i] > 0) {
                if (state->alpha[i] < 0xFF) {
                    flag = 1;
                    ypos = pos.y + yofs + dy * (i / 3);
                    Gfx_SetScissorRect(&D_800D0510, xpos, ypos, tex[0], *(u16 *)((u8 *)tex + 2));
                } else {
                    flag = 0;
                    Gfx_SetScissorRect(&D_800D0510, 0, 0, img[0], img[1]);
                    ypos = pos.y + yofs + dy * (i / 3);
                }
                func_8004D1C4(xpos, ypos - sub, 0xA, 0, tex, 0, 0);
            }
            i++;
        } while (i < state->count);
    }
    if (flag != 0) {
        Gfx_SetScissorRect(&D_800D0510, 0, 0, img[0], img[1]);
    }
}
/* mkdraft:func_8260D440 end */

/* mkdraft:func_8260D820 begin */
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void func_82607BF4(s32, u8 *, u8 *, s32, s32);
extern void Gfx_SetScissorRect(Gfx **, s16, s16, s16, s32);
// PORT: Texture_Draw is declared in port_types.h
// PORT: StageContext_GetCurrent is declared in port_types.h

void func_8260D820(u8 *arg0, s32 arg1) {
    BattlePrepPanelData1 *base;
    u8 *tex;
    s32 sum;
    s32 xpos;
    s16 *screen; // StageContext_GetCurrent: screen width, height
    s32 flag;
    s16 y;
    s16 x;
    struct Color { u8 r, g, b, a; } prim;
    struct Color2 { u8 r, g, b, a; } env;
    s32 shade;
    s32 clipped;
    s32 i;
    s32 j;
    TextureRenderHeader *elem;
    base = &((BattlePrepPanel *)arg0)->u.d1;
    tex = (u8 *)ResourceManager_GetTexture(0x51, 2);
    screen = StageContext_GetCurrent();
    flag = 0;
    x = *(s16 *)(arg0 + 0x14) + *(s16 *)(arg0 + 0x10);
    y = *(s16 *)(arg0 + 0x16) + *(s16 *)(arg0 + 0x12);
    if (arg1 != 0) {
        gSPDisplayList(D_800D0510++, D_80094E78);
    }
    func_82607BF4(*(s16 *)arg0, (u8 *)&prim, (u8 *)&env, *(s16 *)(arg0 + 0xC),
                  (*(u16 *)(arg0 + 4) & 8) != 0);
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, prim.r, prim.g, prim.b, 255);
    gDPSetPrimColor(D_800D0510++, 0, 0, env.r, env.g, env.b, 255);
    i = 0;
    if (base->count > 0) do {
        shade = (*(u16 *)(tex + 2) * base->alpha[i]) / 255;
        clipped = *(u16 *)(tex + 2) - shade;
        sum = 0;
        for (j = 0; j < base->labelCounts[i]; j++) {
            elem = base->labels[i][j];
            sum += elem->width;
        }
        xpos = x + i * 0x86 + (0x80 - sum) / 2 + 0xB;
        if (base->alpha[i] > 0) {
            if (base->alpha[i] < 0xFF) {
                flag = 1;
                Gfx_SetScissorRect(&D_800D0510, (s16)(x + i * 0x86 + 0xB), (s16)(y + 9), 0x80, 0x80);
            } else {
                flag = 0;
                Gfx_SetScissorRect(&D_800D0510, 0, 0, screen[0], screen[1]);
            }
            {
                for (j = 0; j < base->labelCounts[i]; j++) {
                    elem = base->labels[i][j];
                    Texture_Draw(xpos, y - clipped + 0x67, elem, 0, 0);
                    xpos += elem->width;
                }
            }
        }
        i++;
    } while (i < base->count);
    flag != 0 && (Gfx_SetScissorRect(&D_800D0510, 0, 0, screen[0], screen[1]), 1);
}
/* mkdraft:func_8260D820 end */

/* mkdraft:func_8260DB98 begin */
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h



void func_8260DB98(u8 *arg0, s32 arg1) {
    void *tex; // PORT: a pointer (was 32-bit)
    Color_RGBA8 *env;
    Color_RGBA8 *prim;
    s16 x;
    s16 y;
    s16 *tbl;
    s32 yoff;
    BattlePrepPanelData6 *sub;

    tex = 0;
    env = 0;
    prim = 0;
    sub = &((BattlePrepPanel *)arg0)->u.d6;
    if (sub->unk_0C != -1) {
        if (*(s16 *)(arg0 + 2) == sub->unk_0C) {
            tex = ResourceManager_GetTexture(0x61, 0);
            env = (Color_RGBA8 *)&D_82615720;
            prim = (Color_RGBA8 *)&D_82615724;
        } else {
            tex = ResourceManager_GetTexture(0x61, 1);
            env = (Color_RGBA8 *)&D_82615728;
            prim = (Color_RGBA8 *)&D_8261572C;
        }
    }
    x = *(s16 *)(arg0 + 0x14) + *(s16 *)(arg0 + 0x10);
    y = *(s16 *)(arg0 + 0x16) + *(s16 *)(arg0 + 0x12);
    if (arg1 != 0) {
        gSPDisplayList(D_800D0510++, D_80094E78);
    }
    gDPPipeSync(D_800D0510++);
    if (env != 0 && prim != 0) {
        gDPSetEnvColor(D_800D0510++, env->r, env->g, env->b, sub->unk_14);
        gDPSetPrimColor(D_800D0510++, 0, 0, prim->r, prim->g, prim->b, 255);
    }
    if (tex != 0) {
        if (sub->wide != 0) {
            tbl = D_82615734;
            yoff = 0x1F;
        } else {
            tbl = D_82615730;
            yoff = 0x11;
        }
        Texture_Draw(tbl[*(s16 *)(arg0 + 2)] + x, y + yoff, tex, 0, 0);
    }
}
/* mkdraft:func_8260DB98 end */



// PORT: Texture_Draw is declared in port_types.h
// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_8260DD84(u8 *arg0, s32 arg1) {
    u8 *tex;
    s32 i;
    struct Color { u8 r, g, b, a; } prim;
    struct Color2 { u8 r, g, b, a; } env;
    s16 y;
    Entry5FE4 *entry;
    s16 x;
    BattlePrepPanelData6 *sub;
    s32 flag;

    tex = (u8 *)ResourceManager_GetTexture(103, 0);
    flag = 0;
    x = *(s16 *)(arg0 + 0x14) + *(s16 *)(arg0 + 0x10);
    y = *(s16 *)(arg0 + 0x16) + *(s16 *)(arg0 + 0x12);
    sub = &((BattlePrepPanel *)arg0)->u.d6;
    if (arg1 != 0) {
        gSPDisplayList(D_800D0510++, D_80094E78);
    }
    if (sub->unk_18 != 0 && sub->unk_18 != 3) {
        flag = 1;
    }
    if (tex == NULL || flag == 0 || sub->unk_16 == 0 || sub->unk_1E <= 0) {
        return;
    }
    func_82608054((u8 *)&prim, (u8 *)&env, sub->unk_1C);
    for (i = 0; i < 40; i++) {
        entry = &sub->sparkles[i];
        if (entry->unk_00 != 0) {
            gDPPipeSync(D_800D0510++);
            gDPSetEnvColor(D_800D0510++, prim.r, prim.g, prim.b, entry->unk_04);
            gDPSetPrimColor(D_800D0510++, 0, 0, env.r, env.g, env.b, 255);
            Texture_Draw(x + entry->unk_08, y + entry->unk_0A, tex, 1, 0);
        }
    }
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, prim.r, prim.g, prim.b, sub->unk_1E);
    gDPSetPrimColor(D_800D0510++, 0, 0, env.r, env.g, env.b, 255);
    Texture_Draw(x + 74, y + 144, tex, 1, 0);
}

/* mkdraft:func_8260E03C begin */
extern void Ui_DrawAnimatedTextureMarker(s16, s16);

// View of the object func_8260E03C draws: unk_30 selects the marker size, unk_32 is
// the frame offset whose product with 25 shifts the marker vertically.

// Draws the object's animated texture marker at (x + var_v0, y + var_v1 + unk_32 * 25).
// x and y are the sums of the object's two position pairs; var_v0/var_v1 are the
// per-case size offsets selected by unk_30.

void func_8260E03C(u8 *arg0, s32 arg1) {
    s32 var_v0;
    s32 var_v1;
    s16 x;
    s16 y;

    var_v0 = 0;
    var_v1 = 0;
    x = *(s16 *)(arg0 + 0x14) + *(s16 *)(arg0 + 0x10);
    y = *(s16 *)(arg0 + 0x16) + *(s16 *)(arg0 + 0x12);
    switch (*(u16 *)(arg0 + 0x30)) {
    case 0: var_v0 = 0x1E; var_v1 = 9; break;
    case 1: var_v0 = 0x3E; var_v1 = 0x32; break;
    case 2: var_v0 = 0x1E; var_v1 = 9; break;
    case 3: var_v0 = 0x1E; var_v1 = 9; break;
    case 4: var_v0 = 0x3E; var_v1 = 0x32; break;
    case 5: var_v0 = 0x1E; var_v1 = 0x13; break;
    case 6: var_v0 = 0x1E; var_v1 = 9; break;
    case 7: var_v0 = 0x1E; var_v1 = 9; break;
    }
    // The struct member read leaves `y + var_v1` as the left operand of the
    // outer `+`, producing retail's `addu a1,t2,t4`; the plain
    // `*(s16 *)(arg0 + 0x32)` spelling orders the x25 multiply first (diff score 65).
    Ui_DrawAnimatedTextureMarker((s16)(x + var_v0),
                                 (s16)(y + var_v1 + ((unk_func_8260E03C *)arg0)->unk_32 * 25));
}
/* mkdraft:func_8260E03C end */

extern void Ui_DrawAnimatedTextureMarker(s16, s16);
void func_8260E140(u8 *arg0, s32 arg1) {
    s16 x;
    s16 y;

    x = *(s16 *)(arg0 + 0x14) + *(s16 *)(arg0 + 0x10);
    y = *(s16 *)(arg0 + 0x16) + *(s16 *)(arg0 + 0x12);
    Ui_DrawAnimatedTextureMarker((s16)(x + 0x3C), (s16)(y + D_8261A490.unk_1E * 0x1F + 0xBC));
}

extern void Font_ResetDrawState(void);
extern void Font_EndDraw(void);
void Font_SetEnvColor(s32 a0, s32 a1, s32 a2, s32 a3);
void Font_SetActive(s32 a0, s32 a1);
void Font_SetLineHeight(s32 arg0);
extern void Font_Printf(s32 arg0, s32 arg1, const char *arg2, ...); // PORT: as defined in src/47580.c
void func_8260E1B4(void *arg0, s32 arg1, s32 *arg2, s32 *arg3, s32 arg4) {
    s16 sp26;
    s16 sp24;
    s32 idx;
    s32 idx2;

    sp24 = *(s16 *)((u8 *)arg0 + 0x14) + *(s16 *)((u8 *)arg0 + 0x10);
    sp26 = *(s16 *)((u8 *)arg0 + 0x16) + *(s16 *)((u8 *)arg0 + 0x12);
    Font_ResetDrawState();
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, arg4);
    Font_SetActive(4, 0);
    Font_SetLineHeight(0x10);
    if (arg2 != NULL) {
        idx = *(s16 *)((u8 *)arg0 + 2) * 2;
        Font_Printf(D_82615738[idx / 2] + sp24, D_8261573C[idx / 2] + sp26, arg2);
    }
    Font_SetActive(8, 0);
    if (arg3 != NULL) {
        idx2 = *(s16 *)((u8 *)arg0 + 2) * 2;
        Font_Printf(D_82615738[idx2 / 2] + sp24, D_82615740[idx2 / 2] + sp26, arg3);
    }
    Font_EndDraw();
}

extern void Font_Printf(s32 arg0, s32 arg1, const char *arg2, ...); // PORT: as defined in src/47580.c
extern void Font_SetActive(s32 a0, s32 a1);
extern void Font_SetEnvColor(s32 a0, s32 a1, s32 a2, s32 a3);
extern void Font_SetLineHeight(s32 arg0);
extern void Font_ResetDrawState(void);
extern void Font_EndDraw(void);
void func_8260E2C4(void *arg0, s32 arg1) {
    s16 pad2;
    s16 pad1;
    s16 sp22;
    s16 sp20;
    BattlePrepPanelData5 *base;

    sp20 = *(s16 *)((u8 *)arg0 + 0x14) + *(s16 *)((u8 *)arg0 + 0x10);
    sp22 = *(s16 *)((u8 *)arg0 + 0x16) + *(s16 *)((u8 *)arg0 + 0x12);
    if (*(s16 *)((u8 *)arg0 + 0x2A) == *(s16 *)((u8 *)arg0 + 0x24)) {
        base = &((BattlePrepPanel *)arg0)->u.d5;
        if (*(s16 *)((u8 *)arg0 + 0x2E) == *(s16 *)((u8 *)arg0 + 0x26) && base->alpha > 0) {
            Font_ResetDrawState();
            Font_SetEnvColor(0xFF, 0xFF, 0xFF, base->alpha);
            Font_SetActive(8, 0);
            Font_SetLineHeight(0x14);
            if ((s32 *)base->text != NULL) {
                Font_Printf(sp20 + base->x, sp22 + base->y, (s32 *)base->text);
            }
            Font_EndDraw();
        }
    }
}

// PORT: Text_GetString is declared in port_types.h
extern void Font_PrintfAligned(s32 x, s32 y, s32 mode, const char *format, ...);// PORT: as defined in game/src/47580.c
extern void Font_SetActive(s32 a0, s32 a1);
extern void Font_SetEnvColor(s32 a0, s32 a1, s32 a2, s32 a3);
extern void Font_ResetDrawState(void);
extern void Font_EndDraw(void);
void func_8260E398(void *arg0, s32 arg1) {
    s16 y;
    s16 x;
    s32 index;
    s32 table_index;
    s32 offset;
    u8 *entry;
    x = (*((s16 *) (((u8 *) arg0) + 0x14))) + (*((s16 *) (((u8 *) arg0) + 0x10)));
    y = (*((s16 *) (((u8 *) arg0) + 0x16))) + (*((s16 *) (((u8 *) arg0) + 0x12)));
    Font_ResetDrawState();
    do { Font_SetActive(8, 0); index = 0; offset = x + 0x4B; do { table_index = ((*((s16 *) (((u8 *) arg0) + 2))) * 4) + index; entry = D_82615744 + (table_index * 3); Font_SetEnvColor(entry[0], entry[1], entry[2], 0xFF); Font_PrintfAligned(offset, y + 0x9E, 1, Text_GetString(0x12, table_index)); index++; offset += 0x87; } while (index != 4); } while (0);
    Font_EndDraw();
}

extern void func_8004C594(s32, s32);
extern void *Text_FormatString(void *arg0, s32 arg1, s32 arg2, s32 arg3);// PORT: as defined in game/src/4CC20.c
void func_8260E4A8(void *arg0, s32 arg1) {
    s16 x;
    s16 y;
    s32 i;
    void *text; // PORT: a pointer (was 32-bit)
    char buf[0x80];
    s16 *sub;

    x = *(s16 *)((u8 *)arg0 + 0x14) + *(s16 *)((u8 *)arg0 + 0x10);
    y = *(s16 *)((u8 *)arg0 + 0x16) + *(s16 *)((u8 *)arg0 + 0x12);
    Font_ResetDrawState();
    Font_SetActive(8, 0);
    Font_SetEnvColor(255, 255, 255, 255);
    Font_PrintfAligned(x + 150, y + 13, 1, Text_GetString(18, 8));
    sub = (s16 *)((u8 *)arg0 + 0x30);
    for (i = 0; i < 2; i++) {
        if (sub[i * 2 + 2] == -1) {
            text = Text_GetString(18, 11);
        } else if (sub[i] == 1) {
            func_8004C594(1, sub[i * 2 + 2] + 1);
            text = Text_FormatString(buf, 0x80, 18, 9);
        } else {
            func_8004C594(1, sub[i * 2 + 2] + 1);
            func_8004C594(2, sub[i * 2 + 3] + 1);
            text = Text_FormatString(buf, 0x80, 18, 10);
        }
        Font_PrintfAligned(x + 53, y + 63 + i * 71, 0, text);
        func_8004C594(2, sub[i + 6]);
        Font_PrintfAligned(x + 252, y + 63 + i * 71, 2, Text_FormatString(buf, 0x80, 18, 12));
    }
    Font_EndDraw();
}

void func_8260E684(void *arg0, s32 arg1) {
    s16 *config;
    void *heading; // PORT: a pointer (was 32-bit)
    s32 offset_x;
    s32 offset_y;
    s32 info_x;
    s32 info_y;
    u8 *entries;
    void *text; // PORT: a pointer (was 32-bit)
    char buffer[128];
    s16 coords[2];
    s32 i;
    u8 *entry;
    s32 draw_y;
    s32 info_draw_x, info_draw_y;
    s32 label_x, label_y;
    void *info_text;
    s32 shadow_y;
    s32 draw_x;
    u8 *info;
    volatile s32 shadow_x;

    config = (s16 *)((u8 *)arg0 + 48);
    info_x = 0;
    info_y = 0;
    entries = (u8 *)((BattlePrepPanel *)arg0)->u.d9.unk_08; // Entry5FE4[], 12 bytes each
    coords[0] = *(s16 *)((u8 *)arg0 + 20) + *(s16 *)((u8 *)arg0 + 16);
    coords[1] = *(s16 *)((u8 *)arg0 + 22) + *(s16 *)((u8 *)arg0 + 18);
    offset_x = 0;
    offset_y = 0;
    heading = 0;
    switch (*(u16 *)config) {
    case 0:
        offset_x = 78;
        offset_y = 9;
        break;
    case 2:
        offset_x = 78;
        offset_y = 9;
        info_x=291;
        info_y=120;
        break;
    case 3:
        offset_x = 78;
        offset_y = 9;
        info_x=291;
        info_y=100;
        break;
    case 1:
        heading = Text_GetString(18,16);
        offset_x = 100;
        offset_y = 50;
        info_x=291;
        info_y=100;
        break;
    case 4:
        heading = Text_GetString(18,16);
        offset_x = 100;
        offset_y = 50;
        break;
    case 5:
        offset_x = 78;
        offset_y = 19;
        break;
    case 6:
        offset_x = 78;
        offset_y = 9;
        break;
    case 7:
        offset_x = 78;
        offset_y = 9;
        break;
    }
    Font_ResetDrawState();
    Font_SetActive(8,0);
    if (heading != 0) {
        Font_SetEnvColor(128,128,128,128);
        Font_PrintfAligned(*(s16 *)((u8 *)arg0+36)/2 + coords[0] + 2,coords[1]+14,1,heading);
        Font_SetEnvColor(255,255,255,255);
        Font_PrintfAligned(*(s16 *)((u8 *)arg0+36)/2 + coords[0],coords[1]+12,1,heading);
    }
    i=0;
    if (config[2] > 0) {
        draw_x=coords[0]+offset_x;
        draw_y=coords[1]+offset_y;
        shadow_x=draw_x+2;
        shadow_y=draw_y+2;
        entry=entries;
        do {
        Font_SetEnvColor(128,128,128,128);
        text = Text_GetString(18,*(s16 *)(entry+4));
        label_x = shadow_x;
        label_y = shadow_y;
        Font_PrintfAligned(label_x,label_y,0,text);
        if (i==config[1]) Font_SetEnvColor(255,255,0,255);
        else if (*(s16 *)entry != 0) Font_SetEnvColor(255,255,255,255);
        else Font_SetEnvColor(128,128,128,255);
        text = Text_GetString(18,*(s16 *)(entry+4));
        Font_PrintfAligned(draw_x,draw_y,0,text);
            entry += 12;
            draw_y += 25;
            shadow_y += 25;
            i++;
        } while (i < config[2]);
    }
    if (config[3] != 0) {
        info = D_8261A490.context->state;
        func_8004C594(2,*(s16 *)(info+140));
        info_text=Text_FormatString(buffer,128,18,19);
        if (info_text != 0) {
            Font_SetEnvColor(128,128,128,128);
            info_draw_x=coords[0]+info_x;
            info_draw_y=coords[1]+info_y;
            Font_PrintfAligned(info_draw_x+2,info_draw_y+2,2,info_text);
            Font_SetEnvColor(255,255,255,255);
            Font_PrintfAligned(info_draw_x,info_draw_y,2,info_text);
        }
    }
    Font_EndDraw();
}
void func_8260EA60(void *arg0, s32 arg1) {
    s32 frame_pad[3]; // FAKE: keeps half_width in the retail frame slot.
    s32 half_width;
    register Gfx *packet;
    s32 coord_pad[2]; // FAKE: retains the unused words before width.
    s32 width;
    volatile s32 offset; // FAKE: retains separate loads of the horizontal offset.
    s16 coords[4];
    char *text;
    u8 *state;
    char buffer[128];
    u16 *asset;

    state = D_8261A490.context->state;
    half_width = *(s16 *)((u8 *)arg0 + 0x24) / 2;
    offset = 0;
    asset = (u16 *)ResourceManager_GetTexture(284, 0);
    coords[2] = *(s16 *)((u8 *)arg0 + 0x14) + *(s16 *)((u8 *)arg0 + 0x10);
    coords[3] = *(s16 *)((u8 *)arg0 + 0x16) + *(s16 *)((u8 *)arg0 + 0x12);
    if (*(s8 *)(state + 15)) {
        offset = (asset[0] + 4) / 2;
    }
    func_82614F40((u16 *)&coords[1], (u16 *)&coords[0], *(u16 *)(state + 8), *(s16 *)(state + 10));
    text = (char *)Port_GlcCup_NameText(*(u16 *)(state + 8), *(s16 *)(state + 10)); // PORT: the cup's name
    if (text == NULL) {
        text = (char *)Text_GetString(coords[1], coords[0]);
    }
    if (text && *(s8 *)(state + 15)) {
        width = Font_MeasureTextExtent(8, 0, text);
        // FAKE: post-increment the local packet pointer to retain the retail register allocation and frame size.
        packet = D_800D0510;
        D_800D0510 = packet + 1;
        gSPDisplayList(packet++, D_80094E38);
        packet = D_800D0510;
        D_800D0510 = packet + 1;
        gDPSetRenderMode(packet++, 0x0F0A7008, 0);
        Texture_Draw(coords[2] + half_width + offset - width / 2 - asset[0] - 4,
                      coords[3] + 18, asset, 0, 0);
    }
    {
        s32 draw_pad; // FAKE: places the draw coordinates in the retail frame slots.
        volatile s32 center; // FAKE: preserves separate coordinate loads across draw calls.
        register s32 text_coord;
        register s32 shadow_coord;

        center = coords[2] + half_width;
        Font_ResetDrawState();
        Font_SetActive(8, 0);
        if (text) {
            // FAKE: keeping the assignments together preserves the retail delay-slot store.
            text_coord = center + offset; shadow_coord = coords[3] + 20;
            Font_SetEnvColor(128, 128, 128, 128);
            Font_PrintfAligned(center + offset + 2, shadow_coord + 2, 1, text);
            Font_SetEnvColor(255, 255, 255, 255);
            Font_PrintfAligned(text_coord, shadow_coord, 1, text);
        }
        shadow_coord = center + 2;
        _bzero(buffer, 128);
        func_826150A4((s8 *)buffer, 128, *(u16 *)(state + 8), *(s16 *)(state + 10),
                      *(s16 *)(state + 136), D_8261A490.context->rowCount);
        arg0 = buffer; // FAKE: reuses a variable for the buffer pointer to preserve the frame size.
        Font_SetEnvColor(128, 128, 128, 128);
        text_coord = coords[3] + 48;
        Font_PrintfAligned(shadow_coord, text_coord + 2, 1, arg0);
        Font_SetEnvColor(255, 255, 255, 255);
        Font_PrintfAligned(center, text_coord, 1, arg0);
        Font_EndDraw();
    }
}
/* mkdraft:func_8260ED40 begin */
extern s32 BattleSetup_GetModeNameTextId(u16);
extern s32 BattleSetup_GetRoomNameTextId(s16);
void BattleSetup_FormatSuspendLabel(void *, s32, u16, s32, s32, s32);

// Draw the panel anchored at (arg0->0x14 + arg0->0x10, arg0->0x16 + arg0->0x12) from the
// sub-block at D_8261A490.context + 0x900: three fixed labels (string ids 0x33/0x34/0x37 of group
// 0x12), a two-row list (0x35/0x36 via D_8261552C, highlighted row D_8261A490.unk_1E), the block's
// two status strings, and the 0x80-byte text built by BattleSetup_FormatSuspendLabel.

void func_8260ED40(void *arg0, s32 arg1) {
    // FAKE: arg0's block holds s16 coordinate pairs. Reading the pair at 0x24 through this
    // struct type changes uopt's temp-register numbering for the /2 below; the equivalent
    // (s16 *)((u8 *)arg0 + 0x24) read scores 65 (13 register penalties over 11 lines).
    struct UnkArg0 {
        u8 unk_00[0x24];
        struct Vec2s unk_24;
    };
    // FAKE: the ROM frame (0xE0) leaves its top 8 bytes unused. This pad sets the frame size;
    // without it the frame is 0xD8 and the frame alloc/free and the arg1 home slot score 18.
    s32 padD8[2];
    void *spD4;
    s16 spD2;
    s16 spD0;
    u8 *bufp;
    u8 buf[0x80];
    s32 sp38;

    spD4 = D_8261A490.context->unk_900;
    spD0 = *(s16 *)((u8 *)arg0 + 0x14) + *(s16 *)((u8 *)arg0 + 0x10);
    spD2 = *(s16 *)((u8 *)arg0 + 0x16) + *(s16 *)((u8 *)arg0 + 0x12);
    if (*((u8 *)spD4 + 4) != 0) {
        gSPDisplayList(D_800D0510++, D_80094E38);
        Texture_Draw(spD0 + 0x43, spD2 + 0x28, ResourceManager_GetTexture(0x11D, 0), 0, 0);
    }
    Font_ResetDrawState();
    Font_SetActive(8, 0);
    Font_SetActive(8, 0);
    Font_SetLineHeight(0x18);
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    Font_PrintfAligned(spD0 + 0x36, spD2 + 0xA, 0, Text_GetString(0x12, 0x33));
    Font_PrintfAligned(spD0 + 0x36, spD2 + 0x92, 0, Text_GetString(0x12, 0x34));
    Font_PrintfAligned(spD0 + ((struct UnkArg0 *)arg0)->unk_24.x / 2, spD2 + 0x105, 1,
                  Text_GetString(0x12, 0x37));
    sp38 = spD0 + 0x66;
    for (arg1 = 0; arg1 != 2; arg1++) {
        if (arg1 == D_8261A490.unk_1E) {
            Font_SetEnvColor(0xFF, 0xFF, 0, 0xFF);
        } else {
            Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
        }
        Font_PrintfAligned(sp38, spD2 + 0xBC + arg1 * 0x1F, 0,
                      Text_GetString(0x12, *(&D_8261552C + arg1)));
    }
    Font_SetEnvColor(0xD2, 0, 0, 0xFF);
    Font_PrintfAligned(spD0 + 0x5C, spD2 + 0x2A, 0,
                  Text_GetString(0x12, BattleSetup_GetModeNameTextId(*(u16 *)((u8 *)spD4 + 0))));
    Font_PrintfAligned(spD0 + 0x5C, spD2 + 0x40, 0,
                  Text_GetString(0x12, BattleSetup_GetRoomNameTextId(*(s16 *)((u8 *)spD4 + 2))));
    bufp = buf;
    BattleSetup_FormatSuspendLabel(bufp, 0x80, *(u16 *)((u8 *)spD4 + 0), *(s16 *)((u8 *)spD4 + 2),
                  *(u8 *)((u8 *)spD4 + 5), *(u8 *)((u8 *)spD4 + 7));
    Font_PrintfAligned(spD0 + 0x5C, spD2 + 0x56, 0, (const char *)bufp);
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    if (!(*(u16 *)((u8 *)spD4 + 0) & 0xFF00)) {
        func_8004C594(1, *(u8 *)((u8 *)spD4 + 6));
        Text_FormatString(bufp, 0x80, 0x12, 0x32);
        Font_PrintfAligned(spD0 + 0x139, spD2 + 0x6C, 2, (const char *)bufp);
    }
    Font_EndDraw();
}
/* mkdraft:func_8260ED40 end */

void func_8260F084(void *arg0, s32 arg1) {
    struct State {
        s16 unk0;
        s16 unk2;
        s16 unk4;
        s16 unk6;
        s16 unk8;
        s16 padA;
        s32 unkC;
        s32 unk10;
        struct Vec2s unk14;
        struct Vec2s unk18;
        struct Vec2s unk1C;
    } *ptr = (struct State *)arg0;

    ptr->unk0 = 0;
    ptr->unk2 = 0;
    ptr->unk4 = 0;
    ptr->unk6 = arg1;
    ptr->unk8 = 0;
    ptr->unkC = 0;
    ptr->unk10 = 0x40000;
    ptr->unk14.x = 0x110;
    ptr->unk14.y = 0xC0;
    ptr->unk18 = ptr->unk14;
    ptr->unk1C = ptr->unk14;
}

void func_8260F0DC(u8 *arg0) {
    *(s16 *)(arg0 + 0) = 1;
    *(s16 *)(arg0 + 4) = 0;
    Audio_PlayCue(0x78);
}

void func_8260F108(unk_func_8260F108 *state) {
    s16 timer;
    s16 duration;
    s32 column;
    s32 row;
    u32 phase;
    BattlePrepPanel *entry;
    if (state->state != 0) {
        switch (state->state) {
        case 0: break;
        case 1:
            duration = D_8261575C;
            state->timer++;
            timer = state->timer;
            state->alpha = timer * 255 / duration;
            if (timer >= duration) {
                state->state = 2;
                state->timer = 0;
            }
            break;
        case 2:
            state->timer++;
            timer = state->timer;
            if (state->timer >= D_826153C8) {
                row = state->selection / 4;
                column = state->selection % 4;
                entry = func_82604C40(7, row, D_8261A490.panels, 20);
                state->state = 3;
                state->timer = 0;
                state->origin = state->position;
                state->target.unk_00 = entry->h.pos.unk_00 + entry->h.offset.unk_00 + column * 135 + 27;
                state->target.unk_02 = entry->h.pos.unk_02 + entry->h.offset.unk_02 + 28;
            }
            break;
        case 3:
            row = D_82615760;
            state->timer++;
            timer = state->timer;
            state->position.unk_00 = (state->target.unk_00 - state->origin.unk_00) * timer / row + state->origin.unk_00;
            state->position.unk_02 = (state->target.unk_02 - state->origin.unk_02) * timer / row + state->origin.unk_02;
            if (timer >= row) {
                state->state = 4;
                state->timer = 0;
                state->position.unk_00 = state->target.unk_00;
                state->position.unk_02 = state->target.unk_02;
            }
            break;
        case 4:
            if (state->speed > 65536) {
                state->speed -= 32768;
                if (state->speed < 65536) state->speed = 65536;
            } else {
                phase = state->phase >> 16;
                state->timer++;
            timer = state->timer;
                if (phase == 0 && state->timer >= D_826153CC) {
                    state->state = 5;
                    state->timer = 0;
                    state->speed = 0;
                    state->stopped = 1;
                    Audio_PlayCue(121);
                }
            }
            break;
        case 5:
            duration = D_82615764;
            state->timer++;
            timer = state->timer;
            state->alpha = 255 - timer * 255 / duration;
            if (timer >= duration) {
                state->state = 6;
                state->timer = 0;
                state->alpha = 0;
            }
            break;
        }
        state->phase += state->speed;
        if (state->phase >= 655360) {
            state->phase -= 655360;
            if (state->stopped == 0) Audio_PlayCue(120);
        }
    }
}
extern u8* ResourceManager_LoadTrainerImage(u8* destination, s32 id, s32 index);// PORT: as defined in game/src/4CC20.c
// Loads row arg1's trainer image; in this mode the context's 0x58 pairs hold
// (image id, index) per row.
u8 *func_8260F49C(BattlePrepContext *arg0, s32 arg1) {
    s32 value;
    u8 *result;

    value = arg0->textSizes[arg1].width;
    result = NULL;
    if (value != -1) {
        result = ResourceManager_LoadTrainerImage(NULL, value, arg0->textSizes[arg1].height);
    }
    return result;
}

// Icon-slot callback (PokeIcon_SetSlotBackdropCallback): draws the backdrop texture over the slot's image.
void func_8260F4E4(PokeIconSlot44300 *arg0) {
    s32 width;
    s32 height;
    u8 *tex;
    f32 step;
    f32 scale;

    width = arg0->image->width;
    height = arg0->image->height;
    tex = (u8 *)ResourceManager_GetTexture(104, 0);
    if (tex != NULL) {
        scale = (f32)height / (f32)(u32)*(u16 *)tex;
        if (scale > 0.0f) {
            gSPDisplayList(D_800D0510++, D_80094E78);
            gDPSetRenderMode(D_800D0510++, 0x0F0A4000, 0);
            gDPSetEnvColor(D_800D0510++, 155, 155, 255, 255);
            gDPSetPrimColor(D_800D0510++, 0, 0, 0, 0, 0, 255);
            Texture_LoadBlock(tex);
            gSPTextureRectangleFlip(D_800D0510++, 0, 0, (width - 1) << 2, (height - 1) << 2, 0, 0, 0, (s32)(((step = 1024.0f / scale) > 0.0f ? 0.5f : -0.5f) + step), 1024);
        }
    }
}

extern s32 Pokemon_IsShinyDvs(s32);
extern u16 Pokemon_GetDisplaySpecies(void *);
extern s32 Pokemon_GetSmeargleVariant(s32, u16);
s32 func_8260F6C8(void *arg0, u8 **arg1, s32 arg2) {
    struct ResultSlot {
        s32 value;
        s32 pad;
    } result;
    s32 temp_s2;
    s32 temp_s3;
    s32 temp_s5;
    s32 temp_s6;
    s32 temp_s7;
    s32 temp_v0;
    s32 i;
    u8 **ptr;
    void *entry;

    result.value = -1;
    temp_s5 = Pokemon_IsShinyDvs(*(u16 *)((u8 *)arg0 + 0x16));
    temp_s6 = Pokemon_GetDisplaySpecies(arg0);
    temp_s7 = Pokemon_GetSmeargleVariant(*(u8 *)arg0, *(u16 *)((u8 *)arg0 + 0x16));
    i = 0;
    if (arg2 > 0) {
        ptr = arg1;
loop_2:
        entry = *ptr;
        temp_s2 = Pokemon_IsShinyDvs(*(u16 *)((u8 *)entry + 0x16));
        temp_s3 = Pokemon_GetDisplaySpecies(entry);
        temp_v0 = Pokemon_GetSmeargleVariant(*(u8 *)entry, *(u16 *)((u8 *)entry + 0x16));
        if ((temp_s6 == temp_s3) && (temp_s5 == temp_s2) && (temp_s7 == temp_v0)) {
            result.value = i;
        } else {
            i += 1;
            ptr++;
            if (i != arg2) goto loop_2;
        }
    }
    return result.value;
}

s32 func_8260F7C4(s32 arg0, s32 arg1) {
    s32 temp_v0;
    s32 var_v1;

    var_v1 = 0;
    if (arg0 == -1) {
        temp_v0 = (s32) (arg1 + 3) / 4;
        var_v1 = temp_v0;
        if (temp_v0 >= 3) {
            var_v1 = 2;
        }
    }
    return var_v1;
}


extern s32 func_8260F6C8(void *arg0, u8 **arg1, s32 arg2); // PORT: as defined in src/fragments/battle_prep/fragment20_12C460.c
extern s32 func_8260F7C4(s32, s32);
extern void func_8260F084(void *, s32);

s32 func_8260F7FC(BattlePrepContext *arg0) {
    u8 *unused;
    s32 ok;
    BattlePrepUi *st;
    u8 *B;
    s32 flags;
    s32 i;
    s32 unused2;
    s32 n;
    s32 v;
    s32 s2;
    s32 pos;
    BattlePrepPanel *e;
    u8 *p;

    st = &D_8261A490;
    B = arg0->state;
    ok = 1;
    flags = 0;
    if (ResourceManager_LoadTextureFile(0x51)) {
        flags = 1;
    }
    if (ResourceManager_LoadTextureFile(0x52)) {
        flags |= 2;
    }
    if (ResourceManager_LoadTextureFile(0x53)) {
        flags |= 4;
    }
    if (func_826047C4(*(u16 *)(B + 8), *(s16 *)(B + 0xA))) {
        flags |= 8;
    }
    if (ResourceManager_LoadTextureFile(0x65)) {
        flags |= 0x10;
    }
    if (ResourceManager_LoadTextureFile(0x66)) {
        flags |= 0x20;
    }
    if (func_826046D0(*(u16 *)(B + 8), *(s16 *)(B + 0xA))) {
        flags |= 0x40;
    }
    if (ResourceManager_LoadTextureFile(0x6D)) {
        flags |= 0x80;
    }
    flags++; // FAKE
    flags--; // FAKE
    if (ResourceManager_LoadTextureFile(0x68)) {
        // PORT: decomp FAKE dropped: it reads an uninitialized local (UB; clang may compile the path into a trap)
    }
    if (flags == 0) {} // FAKE
    ResourceManager_LoadTextureFile(0x71);
    for (i = 0; i != 2; i++) {
        s8 a1 = *(s8 *)(B + i + 0x74);
        s8 a2 = *(s8 *)(B + i + 0x78);
        if (a1 == -1) {
            RecordSelectionPartyDescriptor *rec = &arg0->descs[i];

            if (rec->count >= 2) {
                if ((st->trainerImages[i] = ResourceManager_LoadTrainerImage(0, 0x41, 0)) == 0) {
                    ok = 0;
                }
            } else {
                if ((st->trainerImages[i] = ResourceManager_LoadTrainerImage(0, 0x40, rec->unk_06[0] != 0 ? 0 : 1)) == 0) {
                    ok = 0;
                }
            }
        } else {
            if ((st->trainerImages[i] = ResourceManager_LoadTrainerImage(0, a1, a2)) == 0) {
                ok = 0;
            }
        }
    }
    for (i = 0; i < st->context->rowCount; i++) {
        if (ok != 0) {
            st->rowImages[i] = func_8260F49C(arg0, i);
        }
    }
    for (i = 0; i < st->context->iconList->count; i++) {
        st->iconSlots[i] = i;
        p = ((u8 (*)[6][0x58])(B + 0x90))[i / 6][i % 6];
        st->iconMons[i] = p;
        if (*p != 0) {
            v = func_8260F6C8(p, D_8261A490.iconMons, i - 1);
            if (v != -1) {
                st->iconSlots[i] = v;
            } else {
                PokeIcon_SetSlotPokemon(D_8261A490.context->iconList, i, p);
                PokeIcon_SetSlotPose(D_8261A490.context->iconList, i, arg0->unk_08, *p);
                PokeIcon_SetSlotBackdropCallback(D_8261A490.context->iconList, i, func_8260F4E4);
            }
        }
    }
    n = 0;
    if (ok != 0) {
        st->phase = 0;
        st->flags |= 1;
        func_8260F084(&D_8261A490.unk_35BC, *(s16 *)(B + 0x88));
        st->rowCount = func_8260F7C4(*(s8 *)(B + 1), D_8261A490.context->rowCount);
        switch (*(u16 *)(B + 8) & 0xFF00) {
        default:
            st->flags |= 0x80;
            s2 = 1;
            break;
        case 0x300:
            st->flags &= 0xFF7F;
            s2 = 1;
            break;
        case 0x400:
            st->flags &= 0xFF7F;
            s2 = 0;
            break;
        case 0x600:
            st->flags |= 0x80;
            s2 = 0;
            break;
        case 0x500:
            st->flags |= 0x80;
            s2 = 0;
            break;
        case 0x200:
            st->flags |= 0x80;
            s2 = 1;
            break;
        }
        st->layoutCount = 0;
        if (st->rowCount > 0) {
            st->layout[st->layoutCount].type = 1;
            st->layout[st->layoutCount].index = 0;
            st->layoutCount++;
            n = 1;
        }
        st->layout[st->layoutCount].type = 2;
        st->layout[st->layoutCount].index = 0;
        st->layoutCount++;
        if (s2 != 0) {
            st->layout[st->layoutCount].type = 3;
            st->layout[st->layoutCount].index = 0;
            st->layoutCount++;
        }
        if (n < st->rowCount) {
            st->layout[st->layoutCount].type = 1;
            st->layout[st->layoutCount].index = n;
            st->layoutCount++;
        }
        {
            s32 total = D_82615504[1] * 2 + D_82615504[2] + D_82615504[3];
            pos = 0;
            for (i = 0; i < st->layoutCount; i++) {
                st->layout[i].offset = pos;
                pos += D_82615504[st->layout[i].type];
            }
            st->unk_16 = (total - pos) / 2;
        }
        for (i = 0; i < st->rowCount; i++) {
            e = func_82604C08(D_8261A490.panels, 0x14);
            if (e != NULL) {
                func_826065B0(st, e, 1, i);
            }
        }
        e = func_82604C08(D_8261A490.panels, 0x14);
        if (e != NULL) {
            func_826065B0(st, e, 2, 0);
        }
        if (s2 != 0) {
            e = func_82604C08(D_8261A490.panels, 0x14);
            if (e != NULL) {
                func_826065B0(st, e, 3, 0);
            }
        }
        for (i = 0; i < 2; i++) {
            e = func_82604C08(D_8261A490.panels, 0x14);
            if (e != NULL) {
                func_826065B0(st, e, 4, i);
            }
        }
        if (arg0->table != NULL) {
            e = func_82604C08(D_8261A490.panels, 0x14);
            if (e != NULL) {
                func_826065B0(st, e, 5, 0);
            }
        }
    }
    return (st->flags & 1) != 0;
}

void func_8260FFE8(BattlePrepUi *arg0, u32 arg1)
{
  s32 count;
  u8 *table;
  u8 *p;
  s32 used[24]; // PORT: retail has 12; a wide (2-trainer) layout indexes up to 23
  s32 i;
  s32 slot;
  u8 b;
  u8 c;
  u8 d;
  count = arg0->context->iconList->count;
  table = arg0->context->state;
  for (i = 0; i < count; i++)
  {
    used[i] = 0;
  }
  slot = 0;
  p = table;
  for (i = 0; i < 12; i++, p++)
  {
    b = p[0x10];
    if (b != 0xFF)
    {
      c = ((b >> 4) & 0xF);
      d = (b & 0xF);
      arg0->unk_20[slot] = (c * arg1) + d;
      used[(c * arg1) + d] = 1;
      slot++;
    }
    else
    {
      break;
    }
  }

  arg0->unk_1C = slot;
  for (i = 0; i < count; i++)
  {
    if (used[i] == 0)
    {
      arg0->unk_20[slot++] = i;
    }
  }
}

s32 func_826101B4(BattlePrepContext *arg0) {
    s32 ok;
    s32 flags;
    BattlePrepUi *st;
    u8 *B;
    s32 i;
    s32 v;
    s32 m;
    BattlePrepPanel *e;
    u8 *p;
    u16 *fp;

    ok = 1;
    st = &D_8261A490;
    B = arg0->state;
    flags = 0;
    if (ResourceManager_LoadTextureFile(0x51)) {
        flags = 1;
    }
    if (ResourceManager_LoadTextureFile(0x52)) {
        flags |= 0x2;
    }
    if (ResourceManager_LoadTextureFile(0x53)) {
        flags |= 0x4;
    }
    if (ResourceManager_LoadTextureFile(0x6D)) {
        flags |= 0x8;
    }
    if (ResourceManager_LoadTextureFile(0x61)) {
        flags |= 0x10;
    }
    if (ResourceManager_LoadTextureFile(0x5F)) {
        flags |= 0x20;
    }
    if (ResourceManager_LoadTextureFile(0x67)) {
        flags |= 0x40;
    }
    if (ResourceManager_LoadTextureFile(0x55)) {
        flags |= 0x80;
    }
    if (ResourceManager_LoadTextureFile(0x54)) {
        flags |= 0x100;
    }
    if (ResourceManager_LoadTextureFile(0x56)) {
        flags |= 0x200;
    }
    if (ResourceManager_LoadTextureFile(0x58)) {
        flags |= 0x400;
    }
    if (ResourceManager_LoadTextureFile(0x79)) {
        flags |= 0x800;
    }
    if (ResourceManager_LoadTextureFile(0x68)) {
        flags |= 0x1000;
    }
    if (ResourceManager_LoadTextureFile(0x11C)) {
        flags |= 0x2000;
    }
    if (ResourceManager_LoadTextureFile(0x66)) {
        flags |= 0x4000;
    }
    if (func_826046D0(*(u16 *)(B + 8), *(s16 *)(B + 0xA))) {
        flags |= 0x8000;
    }
    if (ResourceManager_LoadTextureFile(0x59)) {
        flags |= 0x10000;
    }
    if (ResourceManager_LoadTextureFile(0x71)) {
        flags |= 0x20000;
    }
    if (ResourceManager_LoadTextureFile(0x11D)) {
        flags |= 0x40000;
    }

    for (i = 0; i != 2; i++) {
        s8 a1 = *(s8 *)(B + i + 0x74);
        s8 a2 = *(s8 *)(B + i + 0x78);

        if (a1 == -1) {
            RecordSelectionPartyDescriptor *rec = &arg0->descs[i];

            if (rec->count >= 2) {
                if ((st->trainerImages[i] = ResourceManager_LoadTrainerImage(0, 0x41, 0)) == 0) {
                    ok = 0;
                }
            } else {
                a2 = rec->unk_06[0] ? 0 : 1;
                if ((st->trainerImages[i] = ResourceManager_LoadTrainerImage(0, 0x40, a2)) == 0) {
                    ok = 0;
                }
            }
        } else {
            if ((st->trainerImages[i] = ResourceManager_LoadTrainerImage(0, a1, a2)) == 0) {
                ok = 0;
            }
        }
    }
    for (i = 0; i < st->context->rowCount; i++) {
        if (ok) {
            st->rowImages[i] = func_8260F49C(arg0, i);
        }
    }
    m = (arg0->wideLayout == 0) ? 3 : 6;
    for (i = 0; i < st->context->iconList->count; i++) {
        p = (u8 *)&D_8261A490.context->descs[i / m].entries[i % m];
        st->iconSlots[i] = i;
        st->iconMons[i] = p;
        if (*p != 0) {
            v = func_8260F6C8(p, D_8261A490.iconMons, i - 1);
            if (v != -1) {
                st->iconSlots[i] = v;
            } else {
                PokeIcon_SetSlotPokemon(D_8261A490.context->iconList, i, p);
                PokeIcon_SetSlotPose(D_8261A490.context->iconList, i, arg0->unk_08, *p);
                PokeIcon_SetSlotBackdropCallback(D_8261A490.context->iconList, i, func_8260F4E4);
            }
        }
    }
    fp = &st->flags;
    if (ok) {
        st->phase = 0;
        *fp |= 1;
        switch (*(u16 *)(B + 8) & 0xFF00) {
        case 0x000:
            if (func_826058CC(B[7]) == 0) {
                *fp |= 4;
            } else {
                *fp &= 0xFFFB;
            }
            if (arg0->unk_10 != 0) {
                *fp |= 2;
            } else {
                *fp &= 0xFFFD;
            }
            *fp &= 0xFFDF;
            *fp |= 0x40;
            *fp &= ~0x100;
            if (func_826058CC(B[7]) == 0 && BattleSetup_IsLastBattleIndex(*(s16 *)(B + 0x88), *(s16 *)(B + 0x8A)) != 0) {
                *fp &= 0xFFEF;
            } else {
                *fp |= 0x10;
            }
            break;
        case 0x100:
            *fp &= 0xFFEF;
            *fp |= 0x20;
            *fp &= 0xFFBF;
            *fp &= 0xFEFF;
            break;
        case 0x500:
            *fp |= 0x10;
            *fp |= 0x20;
            *fp &= 0xFFBF;
            *fp &= ~0x100;
            if (arg0->descs[1].owners[0] != -1) {
                *fp |= 0x800;
            }
            break;
        case 0x400:
            *fp &= 0xFFEF;
            *fp &= 0xFFBF;
            *fp &= 0xFFDF;
            *fp &= 0xFFBF;
            *fp &= 0xFEFF;
            break;
        case 0x300:
            // PORT: Continues in the Gym Leader Castle: a continue earned plays the cups' sparkle and fanfare
            // (flag 2, panel 6), in both the On and the Cup format
            if (Port_Enh_GlcContinuesMode() != 0) {
                if (arg0->unk_10 != 0) {
                    *fp |= 2;
                } else {
                    *fp &= 0xFFFD;
                }
            }
            if (Port_GlcCup_Active() && func_826058CC(B[7]) == 0 &&
                BattleSetup_IsLastBattleIndex(*(s16 *)(B + 0x88), *(s16 *)(B + 0x8A)) == 0) {
                // PORT: the castle's Cup format (glc_cups.c): a win before the cup's last shows the Stadium cups'
                // board of the cup's eight trainers (state 12), as the cups' flags above; the castle's own trainer
                // row (state 13) only holds one row of four. The last win keeps the castle's clear banner.
                *fp |= 4;
                *fp &= 0xFFDF;
                *fp |= 0x40;
                *fp &= ~0x100;
                *fp |= 0x10;
                break;
            }
            *fp &= 0xFFDF;
            *fp |= 0x40;
            if (func_826058CC(B[7]) == 0) {
                *fp |= 0x100;
                if (BattleSetup_IsLastBattleIndex(*(s16 *)(B + 0x88), *(s16 *)(B + 0x8A)) != 0) {
                    *fp |= 0x200;
                }
            }
            if (!(*fp & 0x200)) {
                *fp |= 0x10;
            }
            break;
        case 0x700:
            *fp &= 0xFFEF;
            *fp &= 0xFFDF;
            *fp &= 0xFFBF;
            *fp &= 0xFEFF;
            break;
        case 0x200:
            *fp |= 0x10;
            *fp |= 8;
            if (arg0->descs[1].owners[0] != -1) {
                *fp |= 0x800;
            }
            break;
        case 0x600:
            if (func_826058CC(B[7]) == 0) {
                *fp |= 0x200;
                *fp &= 0xFFEF;
            } else {
                *fp &= 0xFDFF;
                *fp |= 0x10;
            }
            *fp &= 0xFFDF;
            *fp &= 0xFFBF;
            *fp &= 0xFEFF;
            break;
        default:
            *fp |= 0x10;
            *fp &= 0xFFDF;
            *fp &= 0xFFBF;
            *fp &= 0xFEFF;
            break;
        }
        func_8260F084(&D_8261A490.unk_35BC, *(s16 *)(B + 0x88));
        if (*fp & 0x100) {
            D_8261A490.rowCount = func_8260F7C4(*(s8 *)(B + 1), D_8261A490.context->rowCount);
        } else {
            D_8261A490.rowCount = 0;
        }
        st->layoutCount = 0;
        st->unk_16 = 0;
        st->unk_1A = 0;
        st->unk_1C = 0;
        func_8260FFE8(&D_8261A490, m);
        for (i = 0; i < st->rowCount; i++) {
            e = func_82604C08(D_8261A490.panels, 0x14);
            if (e != NULL) {
                func_826065B0(&D_8261A490, e, 1, i);
            }
        }
        if (*fp & 0x200) {
            e = func_82604C08(D_8261A490.panels, 0x14);
            if (e != NULL) {
                func_826065B0(&D_8261A490, e, 2, 0);
            }
            e = func_82604C08(D_8261A490.panels, 0x14);
            if (e != NULL) {
                func_826065B0(&D_8261A490, e, 3, 0);
            }
        }
        for (i = 0; i < 2; i++) {
            e = func_82604C08(D_8261A490.panels, 0x14);
            if (e != NULL) {
                func_826065B0(&D_8261A490, e, 6, i);
            }
        }
        if (arg0->table != NULL) {
            e = func_82604C08(D_8261A490.panels, 0x14);
            if (e != NULL) {
                func_826065B0(&D_8261A490, e, 5, 0);
            }
        }
        for (i = 0; i < 2; i++) {
            e = func_82604C08(D_8261A490.panels, 0x14);
            if (e != NULL) {
                func_826065B0(&D_8261A490, e, 7, i);
            }
        }
        e = func_82604C08(D_8261A490.panels, 0x14);
        if (e != NULL) {
            func_826065B0(&D_8261A490, e, 8, 0);
        }
        if (*fp & 0x10) {
            e = func_82604C08(D_8261A490.panels, 0x14);
            if (e != NULL) {
                func_826065B0(&D_8261A490, e, 9, 0);
            }
        }
        if (*fp & 0x40) {
            e = func_82604C08(D_8261A490.panels, 0x14);
            if (e != NULL) {
                func_826065B0(&D_8261A490, e, 10, 0);
            }
        }
        e = func_82604C08(D_8261A490.panels, 0x14);
        if (e != NULL) {
            func_826065B0(&D_8261A490, e, 11, 0);
        }
    }
    return (*fp & 1) != 0;
}


s32 func_82610C84(BattlePrepContext *arg0, s32 arg1) {
    s32 result;
    s32 mode;

    result = 1;
    _bzero((void *)&D_8261A490, sizeof(D_8261A490));
    D_8261A490.context = arg0;
    mode = (s16)arg1;
    D_8261A490.mode = mode;
    switch (mode) {
    case 0:
        result = func_8260F7FC(arg0);
        break;
    case 1:
        result = func_826101B4(arg0);
        break;
    }
    return result;
}

s32 func_82610D14(void) {
    s32 result = 1;
    s32 i;

    for (i = 0; i < D_8261A490.activeCount; i++) {
        if (D_8261A490.activePanels[i]->h.animState != 0) {
            result = 0;
            break;
        }
    }
    return result;
}

/* Retail takes one argument; func_82610EE8 passes a second one that is ignored. */
// Nonzero once every type 1 card row has faded its cards in.
s32 func_82610D6C(BattlePrepUi *arg0) {
    s32 result;
    s32 i;
    s32 j;
    BattlePrepPanel *entry;

    result = 1;
    for (i = 0; i < arg0->rowCount; i++) {
        entry = func_82604C40(1, i, arg0->panels, 0x14);
        if (entry != NULL) {
            for (j = 0; j < entry->u.d1.limit; j++) {
                if (entry->u.d1.alpha[j] > 0) {
                    result = 0;
                }
            }
            if (result == 0) {
                break;
            }
        }
    }
    return result;
}

// Nonzero once both type 6 team panels have faded their icons in.
s32 func_82610E34(BattlePrepUi *arg0)
{
  s32 found;
  s32 i;
  s32 j;
  BattlePrepPanel *entry;

  found = 1;
  for (i = 0; i < 2; i++)
  {
    entry = func_82604C40(6, i, arg0->panels, 0x14);
    for (j = 0; j < entry->u.d6.count; j++)
    {
      if (entry->u.d6.alpha[j] > 0)
      {
        found = 0;
      }
    }
    if (found == 0)
    {
      break;
    }
  }

  return found;
}
extern s32 Display_GetRefreshRate(void);
// arg0->mode selects the check, timer counts frames, and phase receives the
// next state (2 or 7) when the check passes.
void func_82610EE8(BattlePrepUi *arg0) {
    s32 frames;

    // Rounds Display_GetRefreshRate() * 0.75 to the nearest integer; the sign test
    // calls Display_GetRefreshRate a second time.
    frames = (Display_GetRefreshRate() * 0.5f * 1.5f) + ((Display_GetRefreshRate() * 0.5f * 1.5f > 0.0f) ? 0.5f : -0.5f);
    switch (arg0->mode) {
        case 0:
            arg0->timer++;
            if (func_82610D6C(arg0) && (arg0->timer >= frames)) {
                arg0->phase = 2;
                arg0->timer = 0;
            }
            break;
        case 1:
            if (func_82610E34(arg0)) {
                arg0->phase = 7;
                arg0->timer = 0;
            }
            break;
    }
}

extern s32 D_82615768;
extern void func_826078B4(void *);
void func_82610FF8(BattlePrepUi *arg0) {
    s32 i;
    BattlePrepPanel *entry;

    i = 0;
    arg0->timer++;
    if (D_82615768 < arg0->timer) {
        if (arg0->rowCount > 0) {
            arg0->phase = 3;
        } else {
            arg0->phase = 5;
        }
        arg0->timer = 0;
        arg0->unk_08 = 0;
        arg0->activeCount = 0;
        for (i = 0; i < arg0->rowCount; i++) {
            entry = func_82604C40(1, i, arg0->panels, 0x14);
            if (entry->u.d1.sel == -1) {
                arg0->activePanels[arg0->activeCount] = entry;
                arg0->activeCount++;
            }
        }
        arg0->activePanels[arg0->activeCount] = func_82604C40(2, 0, arg0->panels, 0x14);
        arg0->activeCount++;
        entry = func_82604C40(3, 0, arg0->panels, 0x14);
        if (entry != NULL) {
            arg0->activePanels[arg0->activeCount] = entry;
            arg0->activeCount++;
        }
        for (i = 0; i < arg0->activeCount; i++) {
            func_826078B4(arg0->activePanels[i]);
        }
        Audio_PlayCue(105);
    }
}

extern void func_82607734(void *, s32);
// Waits for the active panels to settle, then slides in the first card row that
// has a pick (d1.sel != -1) and the speech line beside it.
void func_82611184(BattlePrepUi *arg0)
{
  BattlePrepPanel *speech;
  BattlePrepPanel *row;
  s32 settled;
  s32 i;

  settled = 1;
  for (i = 0; i < arg0->activeCount; i++)
  {
    if (arg0->activePanels[i]->h.animState != 0)
    {
      settled = 0;
      break;
    }
  }
  if (settled)
  {
    speech = func_82604C40(5, 0, arg0->panels, 0x14);
    arg0->phase = 4;
    arg0->timer = 0;
    for (i = 0; i < arg0->rowCount; i++)
    {
      row = func_82604C40(1, i, arg0->panels, 0x14);
      if (row->u.d1.sel != -1)
      {
        arg0->activePanels[arg0->activeCount] = func_82604C40(1, i, arg0->panels, 0x14);
        arg0->activeCount++;
        func_82607734(row, speech->h.height / 2);
        return;
      }
    }
  }
}

extern s32 D_826153C4;
extern void func_826078B4(void *);
extern void Audio_PlayCue(u32 arg0); // PORT: as defined in src/audio_cue_dispatch.c
extern void func_82606784(u8*a0,s32 a1,s32 a2,s32 a3);
// Points the speech line's arrow at the picked card, then waits for A or a timeout.
void func_826112CC(BattlePrepUi *arg0) {
    BattlePrepPanel *speech;
    BattlePrepPanel *row;
    BattlePrepPanelData1 *d;
    s32 i;

    speech = func_82604C40(5, 0, arg0->panels, 0x14);
    row = NULL;
    d = NULL;
    for (i = 0; i < arg0->rowCount; i++) {
        row = func_82604C40(1, i, arg0->panels, 0x14);
        d = &row->u.d1;
        if (d->sel != -1) {
            break;
        }
    }
    switch (speech->h.animState) {
    case 0:
        if (d->sel != -1 && row->h.animState == 2) {
            func_82606784((u8 *)speech,
                          (d->sel * 0x86) + row->h.pos.unk_00 + 0xB,
                          ((row->h.width - speech->h.width) / 2) + row->h.pos.unk_00,
                          row->h.height + row->h.pos.unk_02);
        }
        break;
    case 2:
        arg0->timer += 1;
        if ((arg0->timer >= D_826153C4) || (D_80087200->buttonsPressed & 0x8000)) {
            arg0->activeCount = 0;
            arg0->phase = 5;
            arg0->timer = 0;
            arg0->unk_08 = 0;
            arg0->activePanels[arg0->activeCount] = row;
            arg0->activeCount += 1;
            arg0->activePanels[arg0->activeCount] = speech;
            arg0->activeCount += 1;
            for (i = 0; i < arg0->activeCount; i++) {
                func_826078B4(arg0->activePanels[i]);
            }
            Audio_PlayCue(0x69);
        }
        break;
    }
}

extern s32 D_826153C0;
extern s32 D_8261576C;
extern s32 D_82615770;
extern s32 D_82615774;
extern s32 D_82615778;
extern void func_826078B4(void *arg0);
extern void Audio_PlayCue(u32 arg0); // PORT: as defined in src/audio_cue_dispatch.c
extern void func_8260675C(u8 *arg0);

// Drives the fade/spawn timer of one arena entry. arg0+0xA is the current alpha,
// arg0+0xC is the alpha step, arg0+6 counts frames since the entry started,
// arg0+8 counts blocked frames, and arg0+0x18 is the entry count for the walk
// over arg0+0x34F4 in the completed branch. D_8261576C is the start timestamp,
// D_82615770/74/78 are the fade-in, fade-out and hold lengths.

void func_826114DC(BattlePrepUi *arg0) {
    s32 i;
    s32 j;
    s32 flag;
    BattlePrepPanel *entry;
    s32 ready;
    s32 elapsed;
    s32 p;
    s32 q;
    s16 old_alpha;

    ready = 1;
    flag = 1;
    entry = func_82604C40(5, 0, arg0->panels, 0x14);
    if (entry != NULL && entry->h.animState != 0) {
        return;
    }
    for (i = 0; i < 2; i++) {
        entry = func_82604C40(4, i, arg0->panels, 0x14);
        func_8260675C((u8 *)entry);
        if (entry->h.animState != 2) {
            flag = 0;
        }
    }
    arg0->timer += 1;
    elapsed = arg0->timer - D_8261576C;
    p = D_82615770;
    q = D_82615774;
    if (elapsed < 0) {
        elapsed = 0;
    } else if (p + q + D_82615778 < elapsed) {
        elapsed = p + q + D_82615778;
    }
    if (elapsed < p) {
        arg0->unk_0A = 0xFF;
        arg0->unk_0C = (s32)(elapsed * 0xFF) / p;
    } else if (elapsed < p + q) {
        old_alpha = arg0->unk_0A;
        if (elapsed - p < q / 2) {
            arg0->unk_0A = 0xFF - (s32)((elapsed - p) * 0xFF) / (q / 2);
        } else {
            arg0->unk_0A = (s32)((elapsed - p - q / 2) * 0xFF) / (q / 2);
        }
        arg0->unk_0C = 0xFF;
        if (old_alpha == 0xFF) {
            if (arg0->unk_0A < old_alpha) {
                Audio_PlayCue(0x70);
            }
        }
    } else {
        if (elapsed == p + q) {
            s32 blocked = 0;
            // D_80087200 is the port-1 ControllerState: holding A keeps the frame
            // counter from being held back.
            if (D_80087200->buttonsPressed & 0x8000) {
                blocked = 1;
            } else {
                if (arg0->unk_08 < D_826153C0) {
                    arg0->unk_08 += 1;
                } else {
                    blocked = 1;
                }
            }
            if (blocked == 0) {
                arg0->timer -= 1;
            }
        }
        arg0->unk_0A = 0xFF;
        arg0->unk_0C = 0xFF - (s32)((elapsed - p - q) * 0xFF) / D_82615778;
    }
    for (i = 0; i < 2; i++) {
        entry = func_82604C40(4, i, arg0->panels, 0x14);
        for (j = 0; j < entry->u.d4.count; j++) {
            if (entry->u.d4.alpha[j] > 0) {
                ready = 0;
            }
        }
        if (ready == 0) {
            break;
        }
    }
    if (ready != 0 && arg0->unk_0C == 0) {
        arg0->phase = 0x13;
        arg0->timer = 0;
        arg0->activeCount = 0;
        for (i = 0; i < 2; i++) {
            entry = func_82604C40(4, i, arg0->panels, 0x14);
            arg0->activePanels[arg0->activeCount] = entry;
            arg0->activeCount += 1;
        }
        for (i = 0; i < arg0->activeCount; i++) {
            entry = arg0->activePanels[i];
            if (entry->h.animState == 2) {
                func_826078B4(entry);
                Audio_PlayCue(0x69);
            }
        }
    }
    if (flag != 0 && arg0->phase != 5) {
        flag = 0;
    }
    if (flag != 0) {
        entry = func_82604C40(4, 0, arg0->panels, 0x14);
        func_826026E8(arg0->context, entry->h.pos.unk_00 + entry->h.offset.unk_00,
                      entry->h.pos.unk_02 + entry->h.offset.unk_02, entry->h.width,
                      entry->h.height << 1);
    } else {
        func_82602708(arg0->context);
    }
}

s32 func_826119A4(s32 arg0, s32 arg1, s16 *arg2) {
    s32 result;
    s32 i;

    result = -1;
    for (i = 0; i < arg1; i++) {
        if (arg0 != arg2[i]) {
            continue;
        }
        result = i;
        break;
    }
    return result;
}

extern s32 D_826153D4;
extern s32 D_826153D8;
extern s32 D_826153DC;
// Drains or refills each team's HP bars toward their targets, a few icons at a time.
void func_826119DC(BattlePrepUi *arg0) {
    s32 flag;
    s32 lim;
    s32 k;
    s32 sc;
    s16 o;
    BattlePrepPanel *entry;
    BattlePrepPanelData6 *d;
    s32 i;
    s32 idx;
    s32 t;

    flag = 1;
    lim = arg0->context->iconList->count;
    if (arg0->timer < 0x7530) {
        arg0->timer += 1;
    }
    if (arg0->timer % D_826153D4 == 0) {
        if (arg0->unk_1A < lim) {
            arg0->unk_1A += 1;
            if (arg0->unk_1C < arg0->unk_1A) {
                arg0->unk_1A = lim;
            }
        }
    }
    for (k = 0; k < 2; k++) {
        entry = func_82604C40(6, k, arg0->panels, 0x14);
        d = &entry->u.d6;
        for (i = 0; i < d->count; i++) {
            idx = d->base + i;
            if (d->fade[i] < 0) {
                if (func_826119A4(idx, arg0->unk_1A, arg0->unk_20) != -1) {
                    if (d->unk_22C[i] < D_826153D8 + D_826153DC) {
                        sc = d->unk_22C[i];
                        if (D_826153D8 < sc) {
                            sc = D_826153D8;
                        }
                        d->unk_22C[i] += 1;
                        t = d->targetHp[i];
                        o = d->maxHp[i];
                        if (t < o && d->unk_22C[i] == 1) {
                            Audio_PlayCue(0x71);
                        }
                        d->shownHp[i] = o + (t - o) * sc / D_826153D8;
                    } else {
                        d->fade[i] = 0;
                        d->shownHp[i] = d->targetHp[i];
                    }
                    if (d->maxHp[i] != 0 && d->shownHp[i] == 0 && d->unk_25C[i] == 0) {
                        d->unk_25C[i] = 1;
                        Audio_PlayCue(0x77);
                    }
                }
            }
        }
    }
    for (k = 0; k < 2; k++) {
        entry = func_82604C40(6, k, arg0->panels, 0x14);
        for (i = 0; i < entry->u.d6.count; i++) {
            if (entry->u.d6.fade[i] < 0) {
                flag = 0;
            }
        }
    }
    if (flag != 0) {
        if (arg0->context->state[7] != 2) {
            arg0->phase = 8;
        } else {
            arg0->phase = 10;
        }
        arg0->timer = 0;
    }
    entry = func_82604C40(6, 0, arg0->panels, 0x14);
    func_826026E8(arg0->context, entry->h.pos.unk_00 + entry->h.offset.unk_00,
                  entry->h.pos.unk_02 + entry->h.offset.unk_02, entry->h.width,
                  entry->h.height << 1);
}

/* Filler for D_82615708..D_8261577B, which stay in the fragment20 data blob.
 * It keeps func_82611D44's timing statics at their retail offset from
 * func_8260C2B0's statics (this .data is pinned in datamig_bss.ld). */
static u8 sFragment20DataGap[0x74] = { 0 };

extern void func_826078B4(void *);

void func_82611D44(BattlePrepUi *ui) {
    u8 *a = (u8 *)ui; // BattlePrepUi s16 fields below 0x38 match the N64 layout
    static s32 D_8261577C = 0xA;
    static s32 D_82615780 = 0x14;
    static s32 D_82615784 = 0xA;
    static s32 D_82615788 = 0xA;
    static s32 D_8261578C = 0xB4;
    static s32 D_82615790 = 0xF;
    s32 s3;
    s32 s5;
    BattlePrepPanelData6 *q;
    BattlePrepPanel *r;
    s32 i;
    s32 f;
    s32 v;
    s32 go;
    BattlePrepPanelData6 *p;

    go = 1;
    r = func_82604C40(6, 0, D_8261A490.panels, 0x14);
    q = &r->u.d6;
    if ((*(u16 *)(a + 4) & 2) && q->unk_16 != 0) {
        go = 0;
        switch (q->unk_18) {
            case 0:
                q->unk_18 = 1;
                q->unk_1A = 0;
                Audio_PlayCue(0x11F);
                break;
            case 3:
                go = 1;
                break;
        }
    }
    if (go != 0) {
        f = 1;
        s5 = 0;
        s3 = D_8261578C;
        for (i = 0; i < 2; i++) {
            r = func_82604C40(6, i, D_8261A490.panels, 0x14);
            p = &r->u.d6;
            switch ((u16)p->unk_10) {
            case 0:
                p->unk_10 = 1;
                p->unk_12 = 0;
                p->unk_14 = 0;
                Audio_PlayCue(0x74);
                s3 = D_8261578C;
                break;
            case 1:
                p->unk_12 += 1;
                if (p->unk_12 < D_8261577C) {
                    p->unk_14 = p->unk_12 * 0xFF / D_8261577C;
                } else {
                    p->unk_10 = 2;
                    p->unk_12 = 0;
                    p->unk_14 = 0xFF;
                }
                break;
            case 2:
                p->unk_12 += 1;
                if (p->unk_12 < D_82615780) {
                    p->unk_14 = 0xFF;
                } else {
                    p->unk_10 = 3;
                    p->unk_12 = 0;
                    p->unk_14 = 0xFF;
                }
                break;
            case 3:
                p->unk_12 += 1;
                if ((v = p->unk_12) < D_82615784) {
                    p->unk_14 = (s3 - 0xFF) * v / D_82615784 + 0xFF;
                } else {
                    p->unk_10 = 4;
                    p->unk_12 = 0;
                    p->unk_14 = s3;
                }
                break;
            case 4:
                if (*(u16 *)(a + 4) & 0x20) {
                    if (D_80087200->buttonsPressed & 0x8000) {
                        s5 = 1;
                    }
                } else {
                    s5 = 1;
                }
                if (s5 != 0) {
                    p->unk_10 = 5;
                    p->unk_12 = 0;
                }
                break;
            case 5:
                p->unk_12 += 1;
                if (p->unk_12 < D_82615788) {
                    p->unk_14 = s3 - p->unk_12 * s3 / D_82615788;
                } else {
                    p->unk_10 = 6;
                    p->unk_12 = 0;
                    p->unk_14 = 0;
                }
                break;
            case 6:
                p->unk_12 += 1;
                if (p->unk_12 >= D_82615790) {
                    p->unk_10 = 7;
                    p->unk_12 = 0;
                }
                break;
            case 7:
                break;
            }
            if (p->unk_10 != 7) {
                f = 0;
            }
        }
        if (f != 0) {
            *(s16 *)(a + 6) += 1;
            if (*(s16 *)(a + 6) < 10) {
                f = 0;
            }
        }
        if (f != 0) {
            if ((D_8261A490.context->table != NULL) != 0 && !(*(u16 *)(a + 4) & 0x800)) {
                *(s16 *)(a + 2) = 9;
                *(s16 *)(a + 6) = 0;
                *(s16 *)(a + 0x18) = 0;
                D_8261A490.activePanels[D_8261A490.activeCount] = func_82604C40(6, 0, D_8261A490.panels, 0x14);
                *(s16 *)(a + 0x18) += 1;
                for (i = 0; i < *(s16 *)(a + 0x18); i++) {
                    func_826078B4(D_8261A490.activePanels[i]);
                }
            } else {
                if (*(u16 *)(a + 4) & 0x10) {
                    *(s16 *)(a + 2) = 0xE;
                } else {
                    *(s16 *)(a + 2) = 0x13;
                }
                *(s16 *)(a + 6) = 0;
                *(s16 *)(a + 0x18) = 0;
                D_8261A490.activePanels[D_8261A490.activeCount] = func_82604C40(6, 0, D_8261A490.panels, 0x14);
                *(s16 *)(a + 0x18) += 1;
                D_8261A490.activePanels[D_8261A490.activeCount] = func_82604C40(6, 1, D_8261A490.panels, 0x14);
                *(s16 *)(a + 0x18) += 1;
                for (i = 0; i < *(s16 *)(a + 0x18); i++) {
                    func_826078B4(D_8261A490.activePanels[i]);
                }
            }
            Audio_PlayCue(0x69);
        }
    }
    if (*(s16 *)(a + 2) != 8) {
        func_82602708(D_8261A490.context);
    }
}

void func_826122A4(BattlePrepUi *arg0) {
    s32 ready;
    s32 i;
    BattlePrepPanel *first;
    BattlePrepPanel *second;

    ready = 1;
    for (i = 0; i < arg0->activeCount; i++) {
        if (arg0->activePanels[i]->h.animState != 0) {
            ready = 0;
            break;
        }
    }
    if (ready) {
        first = func_82604C40(5, 0, arg0->panels, 0x14);
        second = func_82604C40(6, 1, arg0->panels, 0x14);
        arg0->phase = 11;
        arg0->timer = 0;
        func_82607734(second, first->h.height / 2);
        for (i = 0; i < second->u.d6.count; i++) {
            second->u.d6.fade[i] = 0;
        }
    }
}

/* mkdraft:func_826123B0 begin */
extern s32 D_82615794;
extern s32 D_82615798;
extern s32 D_8261579C;

void func_826123B0(void *arg0) {
    BattlePrepPanel *records;
    s32 seg1;
    s32 seg2;
    s32 seg3;
    s32 mid;
    s32 total;
    s32 pos;
    s32 diff;
    s32 half;
    s32 i;
    s32 prev;
    s32 hold;

    seg1 = D_82615794; seg2 = D_82615798; // FAKE: one source line gives both loads the same .loc, which fixes the lui/lw interleaving; diff score 30 without it.
    seg3 = D_8261579C;
    (*(s16 *)((u8 *)arg0 + 6))++;
    pos = *(s16 *)((u8 *)arg0 + 6);
    mid = seg1 + seg2;
    total = mid + seg3;
    diff = pos;
    pos = pos | 0; // FAKE: the OR disappears during optimization, but assigning to pos stops the copy of pos into diff from folding into the clamp compare; diff score 5 without it.
    if (diff < 0) {
        diff = 0;
    } else if (diff > total) {
        diff = total;
    }
    if (diff < seg1) {
        *(s16 *)((u8 *)arg0 + 0xE) = 0xFF;
        *(s16 *)((u8 *)arg0 + 0x10) = (diff * 0xFF) / seg1;
    } else if (diff < mid) {
        pos = diff - seg1;
        prev = *(s16 *)((u8 *)arg0 + 0xE);
        half = seg2 / 2;
        if (pos < half) {
            *(s16 *)((u8 *)arg0 + 0xE) = 0xFF - (pos * 0xFF) / half;
        } else {
            *(s16 *)((u8 *)arg0 + 0xE) = ((pos - half) * 0xFF) / half;
        }
        *(s16 *)((u8 *)arg0 + 0x10) = 0xFF;
        if (prev == 0xFF && *(s16 *)((u8 *)arg0 + 0xE) < prev) {
            Audio_PlayCue(0x76);
        }
    } else {
        if (diff == mid) {
            hold = 0;
            if (*(u16 *)((u8 *)arg0 + 4) & 0x20) {
                if (D_80087200->buttonsPressed & 0x8000) {
                    hold = 1;
                }
            } else {
                hold = 1;
            }
            if (!hold) {
                *(s16 *)((u8 *)arg0 + 6) = pos - 1;
            }
        }
        *(s16 *)((u8 *)arg0 + 0xE) = 0xFF;
        *(s16 *)((u8 *)arg0 + 0x10) = 0xFF - ((diff - seg1 - seg2) * 0xFF) / seg3;
    }
    seg1 = 0;
    if (*(s16 *)((u8 *)arg0 + 6) >= total) {
        records = D_8261A490.panels;
        if (((D_8261A490.context->table != NULL) != 0) && !(*(u16 *)((u8 *)arg0 + 4) & 0x800)) {
            *(s16 *)((u8 *)arg0 + 2) = 9;
            *(s16 *)((u8 *)arg0 + 6) = 0;
            *(s16 *)((u8 *)arg0 + 0x18) = 0;
            D_8261A490.activePanels[*(s16 *)((u8 *)arg0 + 0x18)] = func_82604C40(6, 0, records, 0x14);
            (*(s16 *)((u8 *)arg0 + 0x18))++;
            i = 0;
            if (*(s16 *)((u8 *)arg0 + 0x18) > 0) {
                do {
                    func_826078B4(D_8261A490.activePanels[i]);
                    i++;
                } while (i < *(s16 *)((u8 *)arg0 + 0x18));
            }
        } else {
            if (*(u16 *)((u8 *)arg0 + 4) & 0x10) {
                *(s16 *)((u8 *)arg0 + 2) = 0xE;
            } else {
                *(s16 *)((u8 *)arg0 + 2) = 0x13;
            }
            *(s16 *)((u8 *)arg0 + 6) = 0;
            *(s16 *)((u8 *)arg0 + 0x18) = 0;
            D_8261A490.activePanels[*(s16 *)((u8 *)arg0 + 0x18)] = func_82604C40(6, 0, records, 0x14);
            (*(s16 *)((u8 *)arg0 + 0x18))++;
            D_8261A490.activePanels[*(s16 *)((u8 *)arg0 + 0x18)] = func_82604C40(6, 1, records, 0x14);
            (*(s16 *)((u8 *)arg0 + 0x18))++;
            i = 0;
            if (*(s16 *)((u8 *)arg0 + 0x18) > 0) {
                do {
                    func_826078B4(D_8261A490.activePanels[i]);
                    i++;
                } while (i < *(s16 *)((u8 *)arg0 + 0x18));
            }
        }
        Audio_PlayCue(0x69);
    }
    if (*(s16 *)((u8 *)arg0 + 2) != 0xA) {
        func_82602708(D_8261A490.context);
    }
}
/* mkdraft:func_826123B0 end */

extern s32 D_826153C4;
extern void Audio_PlayCue(u32 arg0); // PORT: as defined in src/audio_cue_dispatch.c
extern void func_82606784(u8*a0,s32 a1,s32 a2,s32 a3);
extern void func_826078B4(void *arg0);
void func_826127A4(void *arg0) {
    u8 *first;
    u8 *second;
    s32 i;
    u16 flags;
    u32 state;

    first = (void *)func_82604C40(5, 0, D_8261A490.panels, 0x14);
    second = (void *)func_82604C40(6, 1, D_8261A490.panels, 0x14);
    switch (*(s16 *)(first + 6)) {
        case 0:
            if (*(s16 *)(second + 6) == 2) {
                func_82606784(first, *(s16 *)(second + 0x14) + 416, (*(s16 *)(second + 0x24) - *(s16 *)(first + 0x24)) / 2 + *(s16 *)(second + 0x14), *(s16 *)(second + 0x26) + *(s16 *)(second + 0x16));
            }
            break;
        case 2:
            (*(s16 *)((u8 *)arg0 + 6))++;
            if (*(s16 *)((u8 *)arg0 + 6) >= D_826153C4 || (D_80087200->buttonsPressed & 0x8000)) {
                flags = *(u16 *)((u8 *)arg0 + 4);
                if (flags & 0x200) {
                    *(s16 *)((u8 *)arg0 + 2) = 17;
                    *(s16 *)((u8 *)arg0 + 6) = 0;
                } else if (flags & 4) {
                    *(s16 *)((u8 *)arg0 + 2) = 12;
                    *(s16 *)((u8 *)arg0 + 6) = 0;
                } else if (flags & 0x100) {
                    *(s16 *)((u8 *)arg0 + 2) = 13;
                    *(s16 *)((u8 *)arg0 + 6) = 0;
                } else if (flags & 0x10) {
                    *(s16 *)((u8 *)arg0 + 2) = 14;
                    *(s16 *)((u8 *)arg0 + 6) = 0;
                } else {
                    state = 2;
                    if (!arg0) {} // FAKE
                    *(s16 *)((u8 *)arg0 + 2) = 19;
                    *(s16 *)((u8 *)arg0 + 6) = 0;
                    D_8261A490.context->result = state;
                }
                *(s16 *)((u8 *)arg0 + 0x18) = 0;
                D_8261A490.activePanels[*(s16 *)((u8 *)arg0 + 0x18)] = (BattlePrepPanel *)second;
                (*(s16 *)((u8 *)arg0 + 0x18))++;
                D_8261A490.activePanels[*(s16 *)((u8 *)arg0 + 0x18)] = (BattlePrepPanel *)first;
                (*(s16 *)((u8 *)arg0 + 0x18))++;
                for (i = 0; i < *(s16 *)((u8 *)arg0 + 0x18); i++) {
                    func_826078B4(D_8261A490.activePanels[i]);
                }
                Audio_PlayCue(105);
            }
            break;
    }
}
extern void Audio_PlayMusic(s32);
extern s32 D_826153D0;
void func_826129AC(void *arg0) {
    s32 ready;
    u8 *first;
    s32 i;
    u8 *state;
    u32 mode;

    ready = 1;
    first = (void *)func_82604C40(7, 0, D_8261A490.panels, 0x14);
    state = D_8261A490.context->state;
    for (i = 0; i < *(s16 *)((u8 *)arg0 + 0x18); i++) {
        if (*(s16 *)((u8 *)D_8261A490.activePanels[i] + 6) != 0) {
            ready = 0;
            break;
        }
    }
    if (ready) {
        switch (*(s16 *)(first + 6)) {
            case 0:
                for (i = 0; i != 2; i++) {
                    func_8260675C((u8 *)func_82604C40(7, i, D_8261A490.panels, 0x14));
                }
                if (*(s16 *)(state + 0x88) == 7) {
                    Audio_PlayMusic(96);
                }
                break;
            case 2:
                switch (D_8261A490.unk_35BC.state) {
                    case 0:
                        func_8260F0DC((u8 *)&D_8261A490.unk_35BC);
                        *(s16 *)((u8 *)arg0 + 8) = 0;
                        break;
                    case 6:
                        (*(s16 *)((u8 *)arg0 + 8))++;
                        if (*(s16 *)((u8 *)arg0 + 8) >= D_826153D0) {
                            if (*(u16 *)((u8 *)arg0 + 4) & 0x10) {
                                *(s16 *)((u8 *)arg0 + 2) = 14;
                            } else {
                                mode = 2;
                                if (!arg0) {} // FAKE
                                *(s16 *)((u8 *)arg0 + 2) = 19;
                                D_8261A490.context->result = mode;
                            }
                            *(s16 *)((u8 *)arg0 + 6) = 0;
                            *(s16 *)((u8 *)arg0 + 0x18) = 0;
                            for (i = 0; i < 2; i++) {
                                D_8261A490.activePanels[*(s16 *)((u8 *)arg0 + 0x18)] = func_82604C40(7, i, D_8261A490.panels, 0x14);
                                (*(s16 *)((u8 *)arg0 + 0x18))++;
                            }
                            for (i = 0; i < *(s16 *)((u8 *)arg0 + 0x18); i++) {
                                func_826078B4(D_8261A490.activePanels[i]);
                            }
                            Audio_PlayCue(105);
                        }
                        break;
                }
                break;
        }
    }
}

extern s16 D_826157A8;
extern s16 D_826157AC;
void func_82612BD0(void *arg0) {
    u8 *first;
    u8 *entry;
    u8 *sub;
    s32 total;
    s32 i;

    first = (void *)func_82604C40(1, 0, D_8261A490.panels, 0x14);
    total = D_826157A8 + D_826157AC;
    if (func_82610D14() != 0) {
        switch (*(s16 *)(first + 6)) {
            case 0:
                for (i = 0; i < *(s16 *)((u8 *)arg0 + 0x12); i++) {
                    func_8260675C((u8 *)func_82604C40(1, i, D_8261A490.panels, 0x14));
                }
                break;
            case 2:
                if (*(s16 *)((u8 *)arg0 + 6) == 0) {
                    Audio_PlayCue(108);
                }
                (*(s16 *)((u8 *)arg0 + 6))++;
                if (*(s16 *)((u8 *)arg0 + 6) >= total) {
                    if (*(u16 *)((u8 *)arg0 + 4) & 0x200) {
                        *(s16 *)((u8 *)arg0 + 2) = 17;
                        *(s16 *)((u8 *)arg0 + 6) = 0;
                    } else {
                        *(s16 *)((u8 *)arg0 + 2) = 14;
                        *(s16 *)((u8 *)arg0 + 6) = 0;
                    }
                    *(s16 *)((u8 *)arg0 + 0x18) = 0;
                    for (i = 0; i < *(s16 *)((u8 *)arg0 + 0x12); i++) {
                        D_8261A490.activePanels[*(s16 *)((u8 *)arg0 + 0x18)] = func_82604C40(1, i, D_8261A490.panels, 0x14);
                        (*(s16 *)((u8 *)arg0 + 0x18))++;
                    }
                    for (i = 0; i < *(s16 *)((u8 *)arg0 + 0x18); i++) {
                        func_826078B4(D_8261A490.activePanels[i]);
                    }
                    Audio_PlayCue(106);
                } else if (D_826157A8 == *(s16 *)((u8 *)arg0 + 6)) {
                    for (i = 0; i < *(s16 *)((u8 *)arg0 + 0x12); i++) {
                        entry = (void *)func_82604C40(1, i, D_8261A490.panels, 0x14);
                        sub = (u8 *)&((BattlePrepPanel *)entry)->u.d1;
                        if (((BattlePrepPanel *)entry)->u.d1.sel != -1) {
                            ((BattlePrepPanel *)entry)->u.d1.unk_12[((BattlePrepPanel *)entry)->u.d1.sel] = 0;
                            ((BattlePrepPanel *)entry)->u.d1.unk_54[((BattlePrepPanel *)entry)->u.d1.sel] = 1;
                            Audio_PlayCue(119);
                        }
                    }
                }
                break;
        }
    }
}

#include "global.h"
#include "C180.h"


extern void Audio_PlayCue(u32 arg0); // PORT: as defined in src/audio_cue_dispatch.c
extern s32 func_82604390(s32);
extern s32 func_82610D14(void);
extern s32 Save_SuspendHeaderIsValid(void *);
extern void BattleSetup_SaveSuspendData(s32, s32);

void func_82612E1C(u8 *arg0) {
    u8 *first;
    u8 *second;
    u8 *third;
    u8 *sub;
    u8 *player;
    s32 flag;
    s32 prev;
    s32 ready;
    s32 i;

    first = (void *)func_82604C40(8, 0, D_8261A490.panels, 0x14);
    second = (void *)func_82604C40(9, 0, D_8261A490.panels, 0x14);
    third = (void *)func_82604C40(10, 0, D_8261A490.panels, 0x14);
    player = D_8261A490.context->state;
    flag = 0;
    if (func_82610D14() != 0) {
        sub = second + 0x30;
        switch (*(s16 *)(second + 6)) {
        case 0:
            if (*(u16 *)(arg0 + 4) & 8) {
                func_8260675C(first);
            }
            if (*(u16 *)(arg0 + 4) & 0x40) {
                func_8260675C(third);
            }
            func_8260675C(second);
            break;
        case 2: {
            BattlePrepMenuEntry *elem;
            Head5FE4 *menu = &((BattlePrepPanel *)second)->u.d9;

            prev = *(s16 *)(sub + 2);
            if (D_80087200->buttonsRepeat & 0x800) {
                (*(s16 *)(sub + 2))--;
                if (*(s16 *)(sub + 2) < 0) {
                    *(s16 *)(sub + 2) = 0;
                }
            }
            if (D_80087200->buttonsRepeat & 0x400) {
                (*(s16 *)(sub + 2))++;
                if (*(s16 *)(sub + 4) - 1 < *(s16 *)(sub + 2)) {
                    *(s16 *)(sub + 2) = *(s16 *)(sub + 4) - 1;
                }
            }
            elem = &menu->unk_08[menu->unk_02];
            if (elem->unk_00 == 0) {
                *(s16 *)(sub + 2) = prev;
                elem = &menu->unk_08[menu->unk_02];
            }
            if (prev != *(s16 *)(sub + 2)) {
                Audio_PlayCue(1);
            }
            if (D_80087200->buttonsPressed & 0x8000) {
                flag = 1;
                *(s16 *)(arg0 + 6) = 0;
                D_8261A490.context->result = func_82604390(elem->unk_06);
                if (D_8261A490.context->result == 7) {
                    if (Save_SuspendHeaderIsValid(D_8261A490.context->unk_900) == 0) {
                        if (elem->unk_02 != 0) {
                            if (*(s16 *)(player + 0x8C) > 0) {
                                (*(s16 *)(player + 0x8C))--;
                            }
                        }
                        if (func_826058CC(player[7]) == 0) {
                            ready = 1;
                        } else {
                            ready = 0;
                        }
                        BattleSetup_SaveSuspendData(ready, *(s16 *)(player + 0x8C));
                    }
                } else {
                    if (elem->unk_02 != 0) {
                        if (*(s16 *)(player + 0x8C) > 0) {
                            (*(s16 *)(player + 0x8C))--;
                        }
                    }
                }
                Audio_PlayCue(elem->sound);
            }
            break;
        }
        }
        if (flag != 0) {
            *(s16 *)(arg0 + 2) = 0xF;
            *(s16 *)(arg0 + 6) = 0;
            *(s16 *)(arg0 + 0x18) = 0;
            D_8261A490.activePanels[*(s16 *)(arg0 + 0x18)] = func_82604C40(8, 0, D_8261A490.panels, 0x14);
            (*(s16 *)(arg0 + 0x18))++;
            D_8261A490.activePanels[*(s16 *)(arg0 + 0x18)] = func_82604C40(10, 0, D_8261A490.panels, 0x14);
            (*(s16 *)(arg0 + 0x18))++;
            D_8261A490.activePanels[*(s16 *)(arg0 + 0x18)] = func_82604C40(9, 0, D_8261A490.panels, 0x14);
            (*(s16 *)(arg0 + 0x18))++;
            for (i = 0; i < *(s16 *)(arg0 + 0x18); i++) {
                if (D_8261A490.activePanels[i] != NULL) {
                    D_8261A490.activePanels[i]->h.flags |= 1;
                }
            }
        }
    }
}

extern s16 D_826157B0;
void func_826131A4(u8 *arg0) {
    s32 i;
    s32 done;
    s32 ready;

    done = 1;
    *(s16 *)(arg0 + 6) += 1;
    for (i = 0; i < *(s16 *)(arg0 + 0x18); i++) {
        if ((D_8261A490.activePanels[i] != NULL) && (*(s16 *)((u8 *)D_8261A490.activePanels[i] + 0xC) > 0)) {
            done = 0;
            break;
        }
    }
    if ((*(s16 *)(arg0 + 6) >= D_826157B0) && (done != 0)) {
        if (D_8261A490.context->result == 7) {
            if (Save_SuspendHeaderIsValid(D_8261A490.context->unk_900) != 0) {
                ready = 1;
            } else {
                ready = 0;
            }
        } else {
            ready = 0;
        }
        if (ready != 0) {
            *(s16 *)(arg0 + 2) = 0x10;
            *(s16 *)(arg0 + 6) = 0;
        } else {
            *(s16 *)(arg0 + 2) = 0x13;
            *(s16 *)(arg0 + 6) = 0;
        }
        for (i = 0; i < *(s16 *)(arg0 + 0x18); i++) {
            func_826078B4(D_8261A490.activePanels[i]);
        }
        Audio_PlayCue(0x69);
    }
}

extern void Audio_RequestIfChanged(s32);
void func_826132D8(void *arg0) {
    u8 *first;
    u8 *second;
    s32 limit;
    s32 kind;
    s32 i;
    u8 *state;

    first = (void *)func_82604C40(2, 0, D_8261A490.panels, 0x14);
    second = (void *)func_82604C40(3, 0, D_8261A490.panels, 0x14);
    state = D_8261A490.context->state;
    if ((*(u16 *)(state + 8) & 0xFF00) == 0x600) {
        limit = Display_GetRefreshRate() * 130 / 60;
    } else {
        limit = Display_GetRefreshRate() * 90 / 60;
    }
    if (func_82610D14() != 0) {
        switch (*(s16 *)(first + 6)) {
            case 0:
                func_8260675C(first);
                func_8260675C(second);
                kind = *(u16 *)(D_8261A490.context->state + 8) & 0xFF00;
                if (kind == 0x300 || kind == 0x600) {
                    Audio_RequestIfChanged(83);
                }
                break;
            case 2:
                (*(s16 *)((u8 *)arg0 + 6))++;
                if (*(s16 *)((u8 *)arg0 + 6) >= limit) {
                    *(s16 *)((u8 *)arg0 + 0x18) = 0;
                    *(s16 *)((u8 *)arg0 + 2) = 19;
                    *(s16 *)((u8 *)arg0 + 6) = 0;
                    D_8261A490.activePanels[*(s16 *)((u8 *)arg0 + 0x18)] = (BattlePrepPanel *)first;
                    (*(s16 *)((u8 *)arg0 + 0x18))++;
                    D_8261A490.activePanels[*(s16 *)((u8 *)arg0 + 0x18)] = (BattlePrepPanel *)second;
                    (*(s16 *)((u8 *)arg0 + 0x18))++;
                    for (i = 0; i < *(s16 *)((u8 *)arg0 + 0x18); i++) {
                        func_826078B4(D_8261A490.activePanels[i]);
                    }
                    Audio_PlayCue(105);
                    D_8261A490.context->result = 2;
                }
                break;
        }
    }
}

extern void BattleSetup_SaveSuspendData(s32, s32);
// The "Suspended battle data exists. / Suspend battle?" dialog (texts 0x12/0x33..0x37, drawn by func_8260ED40): row 0
// Suspend overwrites the old suspend, row 1 Continue w/o suspending.
void func_826134DC(void *arg0) {
    u8 *first;
    u8 *second;
    u8 *sub;
    s32 done;
    s32 i;
    s32 prev;
    u8 *slot;
    s32 flag;
    u8 *state;

    first = (void *)func_82604C40(11, 0, D_8261A490.panels, 0x14);
    second = (void *)func_82604C40(9, 0, D_8261A490.panels, 0x14);
    sub = second + 0x30;
    done = 0;
    prev = *(s16 *)((u8 *)arg0 + 0x1E);
    slot = (u8 *)&((BattlePrepPanel *)second)->u.d9.unk_08[((BattlePrepPanel *)second)->u.d9.unk_02];
    state = D_8261A490.context->state;
    if (func_82610D14() != 0) {
        switch (*(s16 *)(first + 6)) {
            case 0:
                func_8260675C(first);
                Audio_PlayCue(169);
                break;
            case 2:
                if (D_80087200->buttonsRepeat & 0x800) {
                    (*(s16 *)((u8 *)arg0 + 0x1E))--;
                    if (*(s16 *)((u8 *)arg0 + 0x1E) < 0) {
                        *(s16 *)((u8 *)arg0 + 0x1E) = 0;
                    }
                }
                if (D_80087200->buttonsRepeat & 0x400) {
                    (*(s16 *)((u8 *)arg0 + 0x1E))++;
                    if (*(s16 *)((u8 *)arg0 + 0x1E) >= 2) {
                        *(s16 *)((u8 *)arg0 + 0x1E) = 1;
                    }
                }
                if (prev != *(s16 *)((u8 *)arg0 + 0x1E)) {
                    Audio_PlayCue(1);
                }
                if (D_80087200->buttonsPressed & 0x8000) {
                    done = 1;
                    if (func_826058CC(state[7]) == 0) {
                        flag = 1;
                    } else {
                        flag = 0;
                    }
                    if (*(s16 *)((u8 *)arg0 + 0x1E) == 0) {
                        if (*(s16 *)(slot + 2) != 0) {
                            if (*(s16 *)(state + 0x8C) > 0) {
                                (*(s16 *)(state + 0x8C))--;
                            }
                        }
                        BattleSetup_SaveSuspendData(flag, *(s16 *)(state + 0x8C));
                        Audio_PlayCue(131);
                    } else {
                        // PORT: "Continue w/o suspending" (text 0x12/0x36) leaves with the menu's first entry's
                        // result (its Continue) but never charged that entry's continue: the infinite continues glitch.
                        // The fix charges it as picking Continue does (Port_Enh_ContinueGlitchFixEnabled).
                        if (Port_Enh_ContinueGlitchFixEnabled() && ((BattlePrepPanel *)second)->u.d9.unk_08->unk_02 != 0 &&
                            *(s16 *)(state + 0x8C) > 0) {
                            (*(s16 *)(state + 0x8C))--;
                            if (Port_Enh_Log()) {
                                fprintf(stderr, "[enh] continue w/o suspending: continues left %d\n", *(s16 *)(state + 0x8C));
                            }
                        }
                        D_8261A490.context->result = ((BattlePrepPanel *)second)->u.d9.unk_08->unk_06;
                        Audio_PlayCue(147);
                    }
                }
                break;
        }
        if (done) {
            if (*(s16 *)((u8 *)arg0 + 0x1E) == 0) {
                *(s16 *)((u8 *)arg0 + 2) = 19;
            } else {
                *(s16 *)((u8 *)arg0 + 2) = 18;
            }
            *(s16 *)((u8 *)arg0 + 0x18) = 0;
            *(s16 *)((u8 *)arg0 + 6) = 0;
            D_8261A490.activePanels[*(s16 *)((u8 *)arg0 + 0x18)] = (BattlePrepPanel *)first;
            (*(s16 *)((u8 *)arg0 + 0x18))++;
            for (i = 0; i < *(s16 *)((u8 *)arg0 + 0x18); i++) {
                func_826078B4(D_8261A490.activePanels[i]);
            }
            Audio_PlayCue(167);
        }
    }
}

s32 func_82610D14();

void func_82613764(void *arg0) {
    if (func_82610D14() != 0) {
        (*(s16 *)((u8 *)(arg0) + (6))) = (s16) ((*(s16 *)((u8 *)(arg0) + (6))) + 1);
        if ((*(s16 *)((u8 *)(arg0) + (6))) >= 8) {
            (*(s16 *)((u8 *)(arg0) + (2))) = 0x13;
            (*(s16 *)((u8 *)(arg0) + (6))) = 0;
            (*(s16 *)((u8 *)(arg0) + (0x18))) = 0;
        }
    }
}

void func_826137B8(BattlePrepUi *arg0) {
    s32 found;
    s32 i;

    found = 1;
    for (i = 0; i < arg0->activeCount; i++) {
        if (arg0->activePanels[i] != NULL && arg0->activePanels[i]->h.animState != 0) {
            found = 0;
            break;
        }
    }
    if (found != 0) {
        arg0->phase = 0;
        arg0->timer = 0;
    }
}

extern void func_8260F108(unk_func_8260F108 *);
extern void func_826123B0(void *);
extern void func_826127A4(void *);
extern void func_826129AC(void *);
extern void func_82612BD0(void *);
void func_82612E1C(u8 *arg0);
extern void func_826134DC(void *);
extern void func_826132D8(void *);
s32 func_82613814(void) {
    void *s0 = &D_8261A490;
    u8 *entry;
    s32 i;

    if (*(u16 *)((u8 *)s0 + 4) & 1) {
        switch (D_8261A490.phase) {
            case 1:
                func_82610EE8(s0);
                break;
            case 2:
                func_82610FF8(s0);
                break;
            case 3:
                func_82611184(s0);
                break;
            case 4:
                func_826112CC(s0);
                break;
            case 5:
                func_826114DC(s0);
                break;
            case 7:
                func_826119DC(s0);
                break;
            case 8:
                func_82611D44(s0);
                break;
            case 9:
                func_826122A4(s0);
                break;
            case 10:
                func_826123B0(s0);
                break;
            case 11:
                func_826127A4(s0);
                break;
            case 12:
                func_826129AC(s0);
                break;
            case 13:
                func_82612BD0(s0);
                break;
            case 14:
                func_82612E1C(s0);
                break;
            case 15:
                func_826131A4(s0);
                break;
            case 16:
                func_826134DC(s0);
                break;
            case 17:
                func_826132D8(s0);
                break;
            case 18:
                func_82613764(s0);
                break;
            case 19:
                func_826137B8(s0);
                break;
        }
        for (i = 0; i < 20; i++) {
            if (D_8261A490.panels[i].h.type != 0) {
                func_82607B74(&D_8261A490.panels[i]);
            }
        }
        func_8260F108(&D_8261A490.unk_35BC);
    }
    return (D_8261A490.flags & 1) != 0;
}

extern void func_8260850C(u8 *, s32);
extern void func_8260899C(u8 *, s32);
extern void func_82608C1C(u8 *, s32);
extern void func_826090F4(u8 *, s32);
extern void func_8260933C(u8 *, s32);
extern void func_8260D820(u8 *, s32);
extern void func_8260DB98(u8 *, s32);
extern void func_8260DD84(u8 *, s32);
extern void func_82608EC4(u8 *, s32);
extern void func_8260BE24(u8 *arg0, s32 arg1);
extern void func_8260E140(u8 *arg0, s32 arg1);

/* Draw passes over the 20 panels of D_8261A490 (retail walks them with a 0x298 stride).
 * Each pass draws one layer; `first` is set for the first panel drawn so the callee
 * sets up the shared render state once. */
void func_826139D4(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        if ((p->h.type != 0) && p->h.animState != 0) {
            func_8260850C((u8 *)p, first);
            first = 0;
        }
    }
}
void func_82613A4C(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        if ((p->h.type != 0) && p->h.animState != 0) {
            func_8260899C((u8 *)p, first);
            first = 0;
        }
    }
}
void func_82613AC4(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        if ((p->h.type == 7) && p->h.animState != 0) {
            func_82608C1C((u8 *)p, first);
            first = 0;
        }
    }
}
// PORT: a custom cup's name, where the Stadium cups have a picture of theirs
static void Port_DrawModCupName(BattlePrepPanel *panel) {
    const char *name = Port_ModCup_Name();
    s32 x = panel->h.pos.unk_00 + panel->h.offset.unk_00 + (panel->h.width - Font_MeasureTextExtent(8, 0, "%s", name)) / 2;
    s32 y = panel->h.pos.unk_02 + panel->h.offset.unk_02 + 12;

    Font_ResetDrawState();
    Font_SetActive(8, 0);
    Font_SetEnvColor(40, 40, 40, 255);
    Font_Printf(x + 2, y + 2, "%s", name);
    Font_SetEnvColor(255, 255, 255, 255);
    Font_Printf(x, y, "%s", name);
    Font_EndDraw();
}

void func_82613B48(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        if ((p->h.type == 2 || p->h.type == 3) && p->h.animState != 0) {
            func_82608EC4((u8 *)p, first);
            first = 0;
        }
    }
    for (i = 0; Port_ModCup_Active() && i < 20; i++) { // PORT: (after the pictures, whose render state the text changes)
        p = &arg0->panels[i];
        if (p->h.type == 2 && p->h.animState != 0) {
            Port_DrawModCupName(p);
        }
    }
}
void func_82613BE0(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        if ((p->h.type == 7) && p->h.animState != 0) {
            func_826090F4((u8 *)p, first);
            first = 0;
        }
    }
}
void func_82613C64(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        switch (p->h.type) {
        case 1:
            if (p->h.animState != 0) {
                func_82609730(p, first);
                first = 0;
            }
            break;
        case 4:
            if (p->h.animState != 0) {
                func_82609868(p, first, p->u.d4.image);
                first = 0;
            }
            break;
        case 6:
            if (p->h.animState != 0) {
                func_82609868(p, first, p->u.d6.image);
                first = 0;
            }
            break;
        }
    }
}
void func_82613D60(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        switch (p->h.type) {
        case 4:
            if (p->h.animState != 0) {
                func_82609A88(p, first);
                first = 0;
            }
            break;
        case 6:
            if (p->h.animState != 0) {
                func_82609D84(p, first);
                first = 0;
            }
            break;
        }
    }
}
void func_82613E20(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        if ((p->h.type == 7) && p->h.animState != 0) {
            func_8260933C((u8 *)p, first);
            first = 0;
        }
    }
}
void func_82613EA4(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        switch (p->h.type) {
        case 8:
            if (p->h.animState != 0) {
                func_8260BD50((u8 *)p, first);
                first = 0;
            }
            break;
        case 0xB:
            if (p->h.animState != 0) {
                func_8260BE24((u8 *)p, first);
                first = 0;
            }
            break;
        }
    }
}
void func_82613F64(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        switch (p->h.type) {
        case 4:
            if (p->h.animState != 0) {
                func_8260A0B8(p, first);
                first = 0;
            }
            break;
        case 6:
            if (p->h.animState != 0) {
                func_8260A6B4(p, first);
                first = 0;
            }
            break;
        case 7:
            if (p->h.animState != 0) {
                func_8260AF30(p, first);
                first = 0;
            }
            break;
        case 8:
            if (p->h.animState != 0) {
                func_8260B424(p, first);
                first = 0;
            }
            break;
        case 11:
            if (p->h.animState != 0) {
                func_8260BBA8(p, first);
                first = 0;
            }
            break;
        }
    }
}
void func_82614088(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        if ((p->h.type == 6) && p->h.animState != 0) {
            func_8260BEF4(p, first);
            first = 0;
        }
    }
}
void func_8261410C(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        if ((p->h.type == 1) && p->h.animState != 0) {
            func_8260C2B0((u8 *)p, first);
            first = 0;
        }
    }
}
void func_82614190(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        switch (p->h.type) {
        case 1:
            if (p->h.animState != 0) {
                func_8260C7D4(p, first);
                first = 0;
            }
            break;
        case 6:
            if (p->h.animState != 0) {
                func_8260C988(p, first);
                first = 0;
            }
            break;
        }
    }
}
// Two passes over the type 1 card rows: func_8260CC24 draws the cards' lower then upper part.
void func_82614250(BattlePrepUi *arg0) {
    s32 first;
    s32 i;
    BattlePrepPanel *p;

    first = 1;
    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        if (p->h.type == 1 && p->h.animState != 0) {
            func_8260CC24((u8 *)p, 0, first);
            first = 0;
        }
    }
    first = 1;
    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        if (p->h.type == 1 && p->h.animState != 0) {
            func_8260CC24((u8 *)p, 1, first);
            first = 0;
        }
    }
}
void func_82614324(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        switch (p->h.type) {
        case 4:
            if (p->h.animState != 0) {
                func_8260CF84((u8 *)p, first);
                first = 0;
            }
            break;
        case 6:
            if (p->h.animState != 0) {
                func_8260D440(p, first);
                first = 0;
            }
            break;
        }
    }
}
void func_826143E4(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        if ((p->h.type == 1) && p->h.animState != 0) {
            func_8260D820((u8 *)p, first);
            first = 0;
        }
    }
}
void func_82614468(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        if ((p->h.type == 6) && p->h.animState != 0) {
            func_8260DB98((u8 *)p, first);
            first = 0;
        }
    }
}
void func_826144EC(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        if ((p->h.type == 6) && p->h.animState != 0) {
            func_8260DD84((u8 *)p, first);
            first = 0;
        }
    }
}
void func_82614570(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        switch (p->h.type) {
        case 9:
            if (p->h.animState != 0) {
                func_8260E03C((u8 *)p, first);
                first = 0;
            }
            break;
        case 0xB:
            if (p->h.animState != 0) {
                func_8260E140((u8 *)p, first);
                first = 0;
            }
            break;
        }
    }
}
extern Gfx *D_800D0510;
// PORT: D_80094E78 is declared in a header
extern s16 D_826157B8[];
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern void func_826082C0(u8 *, u8 *, s32, s32);

void func_82614630(void *arg0) {
    struct State { u8 pad[2]; s16 alpha; };
    void *result; // PORT: a pointer (was 32-bit)
    struct Color { u8 r; u8 g; u8 b; } color1;
    Color_RGBA8 color2;
    u16 flip;
    s32 color_index;

    if (((struct State *)arg0)->alpha > 0) {
        // Upper halfword of the word at +0xC: indexes D_826157B8 and selects the
        // 3-byte color row that func_826082C0 interpolates into color2.
        color_index = *(u32 *)((u8 *)arg0 + 0xC) >> 16;
        result = ResourceManager_GetTexture(0x55, D_826157B8[color_index]);
        // Flip flags for Texture_DrawFlipped: 2 sets the T-flip bit that Texture_DrawChunked
        // applies to the texture rectangle.
        flip = color_index >= 6 ? 2 : 0;
        gSPDisplayList(D_800D0510++, D_80094E78);
        func_826082C0(&color1.r, &color2.r, *(s16 *)((u8 *)arg0 + 6), color_index);
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, color1.r, color1.g, color1.b, ((struct State *)arg0)->alpha);
        gDPSetPrimColor(D_800D0510++, 0, 0, color2.r, color2.g, color2.b, 0xFF);
        Texture_DrawFlipped(*(s16 *)((u8 *)arg0 + 0x14), *(s16 *)((u8 *)arg0 + 0x16), result, 0, flip, 0);
    }
}

// PORT: Texture_Draw is declared in port_types.h
extern void func_82607E40(u8 *, u8 *, u8 *, u8 *, s32);
extern u8 D_8261551C[];
extern u8 D_82615520[];
void func_8261479C(void *arg0) {
    struct State { u8 pad[0xA]; s16 index; s16 alpha; };
    void *result; // PORT: a pointer (was 32-bit)
    struct Color { u8 r; u8 g; u8 b; } color1;
    Color_RGBA8 color2;

    result = ResourceManager_GetTexture(0x53, 3);
    gSPDisplayList(D_800D0510++, D_80094E78);
    func_82607E40(&color1.r, &color2.r, D_8261551C, D_82615520, ((struct State *)arg0)->index);
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, color1.r, color1.g, color1.b, ((struct State *)arg0)->alpha);
    gDPSetPrimColor(D_800D0510++, 0, 0, color2.r, color2.g, color2.b, 0xFF);
    Texture_Draw(0x141, 0xD0, result, 1, 0);
}

extern u8 D_82615524;
extern u8 D_82615528;
void func_826148D4(void *arg0) {
    struct State { u8 pad[0xE]; s16 index; s16 alpha; };
    void *result; // PORT: a pointer (was 32-bit)
    Color_RGBA8 color1;
    Color_RGBA8 color2;

    result = ResourceManager_GetTexture(0x5F, 0);
    gSPDisplayList(D_800D0510++, D_80094E78);
    func_82607E40(&color1.r, &color2.r, &D_82615524, &D_82615528, ((struct State *)arg0)->index);
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, color1.r, color1.g, color1.b, ((struct State *)arg0)->alpha);
    gDPSetPrimColor(D_800D0510++, 0, 0, color2.r, color2.g, color2.b, 0xFF);
    Texture_Draw(0x141, 0xD4, result, 1, 0);
}

extern void func_8260E4A8(void *, s32);
extern void func_8260E684(void *, s32);
extern void func_8260EA60(void *, s32);
extern void func_8260ED40(void *, s32);
void func_82614A0C(BattlePrepUi *arg0) {
    s32 first = 1;
    s32 i;
    BattlePrepPanel *p;

    for (i = 0; i < 20; i++) {
        p = &arg0->panels[i];
        switch (p->h.type) {
        case 4:
            if (p->h.animState != 0) {
                func_8260E1B4(p, first, (s32 *)p->u.d4.name, (s32 *)p->u.d4.title, 255);
                first = 0;
            }
            break;
        case 6:
            if (p->h.animState != 0) {
                func_8260E1B4(p, first, (s32 *)p->u.d6.name, (s32 *)p->u.d6.title, 255 - p->u.d6.unk_1E);
                first = 0;
            }
            break;
        case 5:
            if (p->h.animState != 0) {
                func_8260E2C4(p, first);
                first = 0;
            }
            break;
        case 7:
            if (p->h.animState != 0) {
                func_8260E398(p, first);
                first = 0;
            }
            break;
        case 8:
            if (p->h.animState != 0) {
                func_8260E4A8(p, first);
                first = 0;
            }
            break;
        case 9:
            if (p->h.animState != 0) {
                func_8260E684(p, first);
                first = 0;
            }
            break;
        case 10:
            if (p->h.animState != 0) {
                func_8260EA60(p, first);
                first = 0;
            }
            break;
        case 11:
            if (p->h.animState != 0) {
                func_8260ED40(p, first);
                first = 0;
            }
            break;
        }
    }
}

extern void func_82614630(void *arg0);
extern void func_8261479C(void *arg0);
extern void func_826148D4(void *arg0);
s32 func_82614BD0(void) {
    BattlePrepUi *s0 = &D_8261A490;

    if (*(u16 *)((u8 *)s0 + 4) & 1) {
        BattlePrep_BeginWide2D(); // PORT: panels slide on to and off a widescreen picture's edges
        func_82613A4C(s0);
        func_826139D4(s0);
        func_82613B48(s0);
        func_82613BE0(s0);
        func_82613C64(s0);
        func_82613D60(s0);
        func_82613E20(s0);
        func_82613EA4(s0);
        func_82613F64(s0);
        func_82613AC4(s0);
        func_82614088(s0);
        func_8261410C(s0);
        func_82614190(s0);
        func_82614250(s0);
        func_82614324(s0);
        func_826143E4(s0);
        func_82614468(s0);
        func_82614570(s0);
        func_82614A0C(s0);
        func_826144EC(s0);
        if (D_8261A490.unk_35BC.state != 0) {
            func_82614630(&D_8261A490.unk_35BC);
        }
        func_8261479C(s0);
        if (D_8261A490.unk_35BC.state) {
        }
        func_826148D4(s0);
        BattlePrep_EndWide2D();
    }
    return (D_8261A490.flags & 1) != 0;
}

s32 func_82614CE0(void) {
    s32 ret = 0;
    BattlePrepUi *st = &D_8261A490;
    s32 i;
    BattlePrepPanel *entry;

    if ((st->flags & 1) && st->phase == 0) {
        st->phase = 1;
        st->timer = 0;
        st->activeCount = 0;
        switch (st->mode) {
            case 0:
                for (i = 0; i < st->rowCount; i++) {
                    st->activePanels[st->activeCount] = func_82604C40(1, i, st->panels, 0x14);
                    st->activeCount++;
                }
                st->activePanels[st->activeCount] = func_82604C40(2, 0, st->panels, 0x14);
                st->activeCount++;
                entry = func_82604C40(3, 0, st->panels, 0x14);
                if (entry != NULL) {
                    st->activePanels[st->activeCount] = entry;
                    st->activeCount++;
                }
                break;
            case 1:
                for (i = 0; i < 2; i++) {
                    st->activePanels[st->activeCount] = func_82604C40(6, i, st->panels, 0x14);
                    st->activeCount++;
                }
                break;
        }
        for (i = 0; i < st->activeCount; i++) {
            func_8260675C((u8 *)st->activePanels[i]);
        }
        ret = 1;
    }
    return ret;
}


s32 func_82614F0C(void) {
    s32 var_v1;

    var_v1 = 0;
    if ((D_8261A490.flags & 1) && (D_8261A490.phase == 0)) {
        var_v1 = 1;
    }
    return var_v1;
}

void func_82614F40(u16 *arg0, u16 *arg1, u16 arg2, s32 arg3) {
    s32 result = -1;

    switch (arg2 & 0xFF00) {
        case 0:
            switch (arg2 & 0xFF) {
                case 0: result = 85; break;
                case 1: result = 83; break;
                case 2: result = 84; break;
                case 3: result = 86; break;
            }
            break;
        case 0x300:
            switch (arg3) {
                case 5: result = 57; break;
                case 6: result = 58; break;
                case 7: result = 59; break;
                case 8: result = 60; break;
                case 9: result = 61; break;
                case 10: result = 62; break;
                case 11: result = 63; break;
                case 12: result = 64; break;
                case 13: result = 65; break;
                case 14: result = 66; break;
                case 15: result = 79; break;
                case 16: result = 69; break;
                case 17: result = 72; break;
                case 18: result = 68; break;
                case 19: result = 70; break;
                case 20: result = 71; break;
                case 21: result = 67; break;
                case 22: result = 73; break;
                case 23: result = 74; break;
                case 24: result = 82; break;
            }
            break;
    }
    if ((arg0 != NULL) && (result != -1)) {
        *arg0 = 18;
    }
    if (arg1 != NULL) {
        *arg1 = result;
    }
}

/* mkdraft:func_826150A4 begin */
// PORT: func_8004C54C is declared in port_types.h

// FAKE: arg5 is int rather than the s32 (long) used elsewhere in this file; the comparison
// against arg4 + 1 then colors its result v1/a1/a2 as the target does instead of t1/t2/v1.
// Diff score 460 with s32. Callers pass the sign-extended `lh` of a s16 field
// (func_826063AC, func_8260EA60), so the value is int-width either way.

void func_826150A4(s8 *arg0, s32 arg1, u16 arg2, s32 arg3, s32 arg4, int arg5) {
    // FAKE: unused; the extra 2-byte home slot puts index at 0xAC with the target's hole at
    // 0xAE. Diff score 12 without it (index lands at 0xAE).
    s16 pad;
    s16 index;
    s8 *text;
    s8 *sub;
    char buf[0x80];

    index = -1;
    switch (arg2 & 0xFF00) {
    case 0:
        switch (arg3) {
        case 1:
            index = 0x5A;
            break;
        case 2:
            index = 0x5B;
            break;
        case 3:
            index = 0x5C;
            break;
        case 4:
            index = 0x5D;
            break;
        }
        text = (s8 *)Text_GetString(0x12, index);
        if (arg5 == arg4 + 1) {
            sub = (s8 *)Text_GetString(0x12, 0x57);
        } else if (arg5 == arg4 + 2) {
            sub = (s8 *)Text_GetString(0x12, 0x58);
        } else {
            func_8004C594(1, arg4 + 1);
            sub = (s8 *)Text_FormatString(buf, 0x80, 0x12, 0x4B);
        }
        if ((text != 0) && (sub != 0)) {
            func_8004C54C(0xA, text);
            func_8004C54C(0xB, sub);
            Text_FormatString(arg0, arg1, 0x12, 0x38);
        } else if (text != 0) {
            HAL_Strcpy(arg0, text);
        } else if (sub != 0) {
            HAL_Strcpy(arg0, sub);
        }
        return;
    case 0x300:
        // PORT: the castle's Cup format: Semifinal and Final Battle, as the Stadium cups above
        if (Port_GlcCup_InCup(arg2, arg3) && arg4 + 2 >= arg5) {
            text = (s8 *)Text_GetString(0x12, arg4 + 1 == arg5 ? 0x57 : 0x58);
            if (text != 0) {
                HAL_Strcpy(arg0, text);
            }
            break;
        }
        switch (arg3) {
        case 15:
            text = (s8 *)Text_GetString(0x12, 0x50);
            break;
        case 11:
            func_8004C594(1, arg4 + 1);
            text = (s8 *)Text_FormatString(buf, 0x80, 0x12, 0x4B);
            break;
        case 14:
            func_8004C594(1, arg4 + 1);
            text = (s8 *)Text_FormatString(buf, 0x80, 0x12, 0x4E);
            break;
        case 24:
            text = (s8 *)Text_GetString(0x12, 0x51);
            break;
        default:
            if (arg5 == arg4 + 1) {
                text = (s8 *)Text_GetString(0x12, 0x4D);
            } else {
                func_8004C594(1, arg4 + 1);
                text = (s8 *)Text_FormatString(buf, 0x80, 0x12, 0x4C);
            }
            break;
        }
        if (text != 0) {
            HAL_Strcpy(arg0, text);
        }
        break;
    }
}
/* mkdraft:func_826150A4 end */
