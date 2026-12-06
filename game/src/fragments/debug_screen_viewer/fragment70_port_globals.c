#include "global.h"

// PORT: the Screen Viewer's resource manager and UI tree (func_8F20015C), and the Music Room's background image. On the
// N64 each is a 4-byte slot inside a block of s32 state (D_8F200870..), and the lifter gave them that one block, so a
// host pointer overlapped the neighbouring slots (D_8F200904, D_8F200908). C-owned here.
void *D_8F200900;
struct UiNode *D_8F20090C;
void *D_8F5009A0;
