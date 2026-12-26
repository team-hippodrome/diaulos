#include "global.h"
#include "fragment44.h"
#include "4CC20.h"


// 0x34-stride entry tables shared with the matched sibling func_8AF079FC
// (unk_04 is the entry payload read via table[-1] after the materialized
// decrement; the three tables are the switch's arg0 selections).

/* mkdraft:func_8AF07960 begin */
void func_8AF07960(s16 arg0, s16 arg1) {
    struct unk_D_8AF27E30 *sp4;
    struct unk_D_8AF27E30 *table;

    switch (arg0) {
    default:
        table = sp4;
        break;
    case 0:
        table = D_8AF27E30;
        break;
    case 1:
        table = D_8AF28274;
        break;
    case 2:
        table = D_8AF284E4;
        break;
    }
    table += arg1;
    D_8AF26568 = table[-1].key;
    table--;
    D_8AF2656C = table->unk_14;
    D_8AF26564 = 0;
}
/* mkdraft:func_8AF07960 end */

/* 0x44-byte entries; D_8AF27BCC and D_8AF27D20 continue the same array
 * (offsets 7*0x44 and 12*0x44 past D_8AF279F0). See func_8AF220E8, which
 * selects the same three tables and records their entry counts (7/5/4).
 * //@src/fragments/44/fragment44_20F140.c */

void func_8AF079FC(s16 arg0, s16 arg1) {
    /* Never assigned on any path: when arg0 matches no case below, the switch
     * copies this uninitialized stack slot (the lw from 4(sp)). */
    struct unk_D_8AF279F0 *sp4;
    struct unk_D_8AF279F0 *table;

    switch (arg0) {
    default:
        table = sp4;
        break;
    case 0:
        table = D_8AF279F0;
        break;
    case 1:
        table = D_8AF27BCC;
        break;
    case 2:
        table = D_8AF27D20;
        break;
    }
    table += arg1;
    D_8AF26568 = table->unk_10;
    D_8AF2656C = table->unk_14;
    D_8AF26564 = 1;
}
void func_8AF07A90(void) {
    D_8AF26568 = 0;
    D_8AF2656C = 0;
    D_8AF26564 = 0;
}

/* mkdraft:func_8AF07AAC begin */
// PORT: ResourceManager_GetTexture is declared in port_types.h

// Copies the pending table selection into D_8AF26570 and reinitializes the
// 0xAB resource, then commits the selection to the current object. When
// D_8AF26564 is set, the selection lives in that object's 0x28 entry and is
// committed only if func_8AF05E94 returns a value other than -1 and other than
// the entry's pageId.


void func_8AF07AAC(s32 arg0)
{
  F44ListObject *object;
  s16 pad; // FAKE: unused; home slot 0x18(sp) for entry instead of 0x1c(sp); diff score 8 without it.
  F44Book *entry;
  F44ListObject *other;
  s32 temp_v0;
  D_8AF26570 = D_8AF26568;
  D_8AF2BE84 = arg0;
  func_8AF05C10(D_8AF26560);
  D_8AF26560->kind = 4;
  ResourceManager_LoadTextureFile(0xAB);
  D_8AF2BDCC = ResourceManager_GetTexture(0xAB, 2);
  if (D_8AF26564 != 0)
  {
    object = D_8AF26560;
    entry = &object->body.book;
    object->body.book.key = D_8AF26568;
    object->body.book.cursorKey = D_8AF2656C;
    temp_v0 = func_8AF05E94(entry);
    if ((temp_v0 != (-1)) && (temp_v0 != entry->pageId))
    {
      func_8AF05EE0(object);
    }
  }
  else
    if (D_8AF26568 != 0)
  {
    other = D_8AF26560;
    other->body.book.key = D_8AF26568;
    other->body.book.cursorKey = D_8AF2656C;
    // The 0x514 store reads 0x510 back; uopt forwards the first store's value,
    // so one lh of the 0x18 field feeds both sw instructions.
    other->body.book.scrollY = *(s16 *)((u8 *)D_8AF2BDD8->value + 0x18);
    other->body.book.targetY = other->body.book.scrollY;
  }
  D_8AF2C680 = 0;
}
/* mkdraft:func_8AF07AAC end */

// PORT: func_8AC007FC is declared in fragment43.h
// Returns the next value for the state D_8AF2BA6C: func_8AF00B74 calls this from
// its switch on D_8AF2BA6C, and func_8AF00D90 starts a transition when the
// returned value differs from D_8AF2BA6C.
//@src/fragments/44/fragment44_1EE290.c
s32 func_8AF07BC0(void) {
    s16 next_state = D_8AF2BA6C;
    s32 status;
    s16 *target;

    if (D_8AF2C680 >= 5) {
        D_8AF2C680 = 5;
        func_8AC007FC();
    }
    status = func_8AF065DC(D_8AF26560);
    if (status == -1) {
        D_8AF26568 = 0;
        next_state = 36;
    } else if (status == -2) {
        next_state = 31;
    } else if (status == -3) {
        target = D_8AF2BDD8->value;
        *target = 11;
        D_8AF2BA68 = 3;
    }
    D_8AF2C680++;
    return next_state;
}

void func_8AF07C84(void) {
    func_8AF06EA4(D_8AF26560);
}
