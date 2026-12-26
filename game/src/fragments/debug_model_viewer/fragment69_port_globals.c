#include "global.h"
#include "47580.h"

// PORT: the model viewer's 16 font item groups (handed to Font_ClearItemGroups/Font_SetItemGroups). The lifter sized them for the
// 0x10-byte N64 group; host groups are 0x20 bytes, so they are C-owned at their host size.
u8 D_8F1DF288[16 * sizeof(struct FontItemGroup)] __attribute__((aligned(8)));
