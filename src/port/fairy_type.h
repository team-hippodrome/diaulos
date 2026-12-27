// The Fairy type on the screen (fairy_type.c). Its number is TYPE_FAIRY (rules/port_rules.h).
#ifndef PORT_FAIRY_TYPE_H
#define PORT_FAIRY_TYPE_H

#include "global.h"
#include "rules/port_rules.h"

extern const u8 Port_FairyColor[3];
void Port_Fairy_SetColor(u8 alpha);
void Port_Fairy_DrawLabel(s16 x, s16 y);
void* Port_Fairy_Icon(void); // the picture beside a move in the menus (the others: texture file 0x14C)

#endif
