#include "global.h"
#include "72540.h"
#include "fragment13.h"

// PORT: My Room's model table (ModelLibrary_InitLoadTable clears it and func_80071984 fills it). The lifter sized it at 0x150
// bytes, short of the 0xAA8 bytes the N64 table takes (and of the host table, whose model pointers are 8 bytes).
u8 D_82409FC0[sizeof(unk_func_80071984)] __attribute__((aligned(8)));

// PORT: textures My Room looks up once (func_82401000) and draws every frame. Lifted as 4-byte slots of the
// D_82407550 block; host pointers here.
u8 *D_82407830;
u8 *D_82407834;
u8 *D_82407838;
u8 *D_8240783C;
u8 *D_82407840;
u8 *D_82407844;
u8 *D_82407848;
u8 *D_8240784C;
u8 *D_82407850;
u8 *D_82407854;
u8 *D_82407858;
u8 *D_8240785C;
u8 *D_82407860;
u8 *D_82407864;
u8 *D_82407868;

// PORT: the room's model root from process_geo_layout (was a 4-byte slot).
void *D_82409FBC;

// PORT: the furniture models (host model parts are 0x198 bytes, 0x168 on the N64), see fragment13.h.
Fragment13RoomParts D_82409308;
