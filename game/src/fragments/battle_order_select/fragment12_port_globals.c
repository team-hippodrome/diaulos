#include "global.h"
#include "47580.h"

// PORT: the battle order screen's font item group (handed to Font_ClearItemGroups/Font_SetItemGroups). The lifter sized it for the
// 0x10-byte N64 group; the host group is 0x20 bytes, so it is C-owned at its host size.
u8 D_81420B20[sizeof(struct FontItemGroup)] __attribute__((aligned(8)));
