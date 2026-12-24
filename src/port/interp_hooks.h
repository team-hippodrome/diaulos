// Frame interpolation hooks the game code calls (defined in interp.cpp; also declared in DiaulosPort.h, which some
// game files cannot include).
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// The display list of a new frame starts at dlStart (Gfx_SwapDisplayListBuffer).
void Port_InterpBeginFrame(const void* dlStart);
// The graph node whose handler runs next, so its matrices can be matched across frames.
void Port_InterpNode(const void* node);
// The object the next matrices belong to, when one call site and node draw many objects from a pool (battle
// particles): its slot, what it was spawned from and a number, so a slot reused by a new object starts afresh.
// NULL clears it.
void Port_InterpSubject(const void* object, const void* kind, unsigned int id);
// The same nodes are drawn again in this frame (an arena mod's mirror image, pass 1): their matrices are matched with that
// pass's of the frame before. 0: the ordinary drawing.
void Port_InterpPass(unsigned int pass);
// Memory that older display lists read is about to be freed, reused or unloaded: their in-between pictures stop (also
// in interp.h).
void Port_InterpMapsChanged(void);

#ifdef __cplusplus
}
#endif
