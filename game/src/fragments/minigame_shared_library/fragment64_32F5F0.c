#include "global.h"
#include "fragment64.h"
#include "36300.h"
#include "4CC20.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 Display_GetRefreshRate(void);
// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h



// PORT: the result-time record (D_87F15B98, 0x18 bytes on the N64) is C-owned: the lifter gave it 4 bytes, so the
// clock's fields overran the next global and the time on the results screen drew garbled digits.
static MinigameResultTime sResultTime;
#define RESULT_TIME ((MinigameResultTime *)D_87F15B90)

void func_87F0C980(void) {
    D_87F15B90 = (u8 *)&sResultTime;
    RESULT_TIME->ticks = 0;
    RESULT_TIME->fraction = 0;
    RESULT_TIME->running = 0;
    RESULT_TIME->shown = 0;
    ResourceManager_LoadTextureFile(0x1B9);
}

void func_87F0C9D0(s32 arg0) {
    if (RESULT_TIME->running != 0 && arg0 == 0) {
        (RESULT_TIME->ticks)++;
        RESULT_TIME->fraction = Math_NextLcg() % 100;
    }
}

void func_87F0CA30(void) {
    RESULT_TIME->ticks = 0;
    RESULT_TIME->fraction = 0;
    RESULT_TIME->running = 1;
}

void func_87F0CA58(void) {
    RESULT_TIME->running = 0;
}

void func_87F0CA68(s32 arg0, s32 arg1, s32 arg2) { // PORT: x, y are numbers (were pointer types)
    if (arg0 >= 100) {
        arg0 %= 100;
    }
    Texture_Draw(arg1, arg2, ResourceManager_GetTexture(441, D_87F112B0[arg0 / 10]), 0, 0);
    Texture_Draw(arg1 + 10, arg2, ResourceManager_GetTexture(441, D_87F112B0[arg0 % 10]), 0, 0);
}

void func_87F0CB24(void) {
    RESULT_TIME->shown = 1;
    RESULT_TIME->x = 320.0f;
    RESULT_TIME->y = 0.0f;
}

void func_87F0CB58(void) {
    RESULT_TIME->shown = 0;
}




void func_87F0CB68(void) {
    f64 time;
    s32 pad[3]; // FAKE: preserves the renderer stack layout.
    f32 step;
    f32 magnitude;
    s32 icon_y;
    s32 icon_x;
    s32 pad2[1]; // FAKE: preserves the coordinate spill offsets.
    s32 x;
    s32 y;
    s32 seconds;
    if (RESULT_TIME->shown) {
        s32 rate=Display_GetRefreshRate();
        f64 maximum=D_87F11730;
        time=((f64)(u32)RESULT_TIME->fraction + (f64)(u32)RESULT_TIME->ticks*100.0)/(rate*0.5);
        if (time>maximum) time=maximum;
        step=(0.0f-RESULT_TIME->x)*0.25f;
        magnitude=step>0.0f ? step : -step;
        if(magnitude<0.5f) step=0.0f;
        RESULT_TIME->x+=step;
        step=(0.0f-RESULT_TIME->y)*0.25f;
        magnitude=step>0.0f ? step : -step;
        if(magnitude<0.5f) step=0.0f;
        RESULT_TIME->y+=step;
        gSPDisplayList(D_800D0510++,D_80094E38);
        if (RESULT_TIME->x>=0.0f) x=(s32)(RESULT_TIME->x+0.5f);
        else x=(s32)(RESULT_TIME->x-0.5f);
        if (RESULT_TIME->y>=0.0f) y=(s32)(RESULT_TIME->y+0.5f);
        else y=(s32)(RESULT_TIME->y-0.5f);
        seconds=time*D_87F11738;
        func_87F0CA68(seconds/60,x+121,y+164);
        if (RESULT_TIME->x>=0.0f) x=(s32)(RESULT_TIME->x+0.5f);
        else x=(s32)(RESULT_TIME->x-0.5f);
        if (RESULT_TIME->y>=0.0f) y=(s32)(RESULT_TIME->y+0.5f);
        else y=(s32)(RESULT_TIME->y-0.5f);
        func_87F0CA68(seconds%60,x+149,y+164);
        if (time>=0.0f) icon_x=(s32)(time+(f64)0.5f);
        else icon_x=(s32)(time-(f64)0.5f);
        if (RESULT_TIME->x>=0.0f) x=(s32)(RESULT_TIME->x+0.5f);
        else x=(s32)(RESULT_TIME->x-0.5f);
        if (RESULT_TIME->y>=0.0f) y=(s32)(RESULT_TIME->y+0.5f);
        else y=(s32)(RESULT_TIME->y-0.5f);
        func_87F0CA68(icon_x%100,x+178,y+164);
        if (RESULT_TIME->x>=0.0f) icon_x=(s32)(RESULT_TIME->x+0.5f);
        else icon_x=(s32)(RESULT_TIME->x-0.5f);
        if (RESULT_TIME->y>=0.0f) icon_y=(s32)(RESULT_TIME->y+0.5f);
        else icon_y=(s32)(RESULT_TIME->y-0.5f);
        Texture_Draw(icon_x+142,icon_y+164,ResourceManager_GetTexture(441,10),0,0);
        if (RESULT_TIME->x>=0.0f) icon_x=(s32)(RESULT_TIME->x+0.5f);
        else icon_x=(s32)(RESULT_TIME->x-0.5f);
        if (RESULT_TIME->y>=0.0f) icon_y=(s32)(RESULT_TIME->y+0.5f);
        else icon_y=(s32)(RESULT_TIME->y-0.5f);
        Texture_Draw(icon_x+171,icon_y+164,ResourceManager_GetTexture(441,11),0,0);
        if (RESULT_TIME->x>=0.0f) icon_x=(s32)(RESULT_TIME->x+0.5f);
        else icon_x=(s32)(RESULT_TIME->x-0.5f);
        if (RESULT_TIME->y>=0.0f) icon_y=(s32)(RESULT_TIME->y+0.5f);
        else icon_y=(s32)(RESULT_TIME->y-0.5f);
        Texture_Draw(icon_x+96,icon_y+147,ResourceManager_GetTexture(441,12),0,0);
        gSPDisplayList(D_800D0510++,D_80094F50);
    }
}
