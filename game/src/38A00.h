#ifndef _38A00_H_
#define _38A00_H_

#include "global.h"
#include "geo.h" // PORT: for the node types below

/* void* node parameters: fragment callers pass untyped node pointers here; the typed
   prototypes live in //@include/229E0.h. */
void GeoLight_SetDirection(SceneDirectionalLight *arg0, s16 arg1, s16 arg2); // PORT: as in 229E0.h (two different prototypes conflict in C)
void GeoCamera_SetEyeAtUp(S1_unk_D_86002F34_00C *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, u16 arg7); // PORT: as in 229E0.h
void GraphNode_AppendChild(S1_GraphNode *arg0, S1_GraphNode *arg1); // PORT: as in 229E0.h

#endif // _38A00_H_
