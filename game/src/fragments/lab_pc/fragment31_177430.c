#include "global.h"
#include "fragment31.h"
#include "44E70.h"
#include "47580.h"
#include "4AC10.h"
#include "audio_cue_dispatch.h"
#include "dp_intro.h"
#include "fragments/pokemon_lab_support/fragment29.h"
#include "3E40.h"
#include "3280.h"
#include "controller.h"
#include "fragment30_globals.h"


// PORT: D_88234680 is the LabPcMainMenu (fragment31.h)
extern Fragment29Envelope D_882346B0; // PORT: C-owned (fragment31_port_globals.c)
extern Fragment29Envelope D_882346BC;

void func_882041B0(void) {
    D_88234680.state = D_88234680.returnState;
    Audio_PlayCue(0x132);
}

void func_882041E0(void) {
    D_88234680.state = 2; // PORT: D_882346AC is the state field
}


extern u8 *D_88234568[];
extern s32 func_88002958(u8 **, u16, s32, s16);
// PORT: Text_GetString is declared in port_types.h

void func_882041F0(void) {
    // Four bytes at 0x88234694 that menu->unk10 points at; as a function-scope
    // static the four clears share one lui.
    static struct { u8 r, g, b, a; } D_88234694;
    s32 pad; // FAKE: count spills at 0x28
    s32 count;
    s32 i;

    D_88234680.state = 0;
    D_88234680.selection = 0;
    D_88234680.slideX = 0x44;
    D_88234680.slideY = 0x138;
    D_88234680.slideXStep = (600.0f / Display_GetRefreshRate()) + ((600.0f / Display_GetRefreshRate()) > 0.0f ? 0.5f : -0.5f);
    D_88234680.slideYStep = (3000.0f / Display_GetRefreshRate()) + ((3000.0f / Display_GetRefreshRate()) > 0.0f ? 0.5f : -0.5f);
    if (func_8800005C() != 0) {
        D_88234694.g = 0;
        D_88234694.b = 0;
        D_88234694.a = 0;
        D_88234694.r = 0;
        D_88234680.unk_18 = 1;
        D_88234680.mask.enabled = 1;
        D_88234680.mask.flags = (u8 *)&D_88234694;
        count = 4;
    } else {
        D_88234680.mask = D_88006020[0];
        count = 5;
    }
    D_88234680.width = func_88002958(D_88234568, 5, 0x10, 1);
    for (i = 0; i < 5; i++) {
        D_882346D0[i] = (u8 *)Text_GetString(0x1F, i + 6);
    }
    D_882346CA = func_88002958(D_882346D0, count, 8, 1) + 0x21;
    D_882346C8 = 0x24C - D_882346CA;
}

extern void func_88000288(void *, s16, s16, s16, u8, u8, u8, u8);
extern void func_88200134();
extern void Input_SetRepeatController(void *); // PORT: a pointer
// PORT: Util_Free is declared in port_types.h
// PORT: main_pool_pop_state is declared in main_pool.h


// k frames at 60 fps, scaled to the current frame rate and rounded half away from zero.
#define FPS_ROUND(k) ((f32)(k) * Display_GetRefreshRate() / 60.0f + ((Display_GetRefreshRate() * (f32)(k) / 60.0f > 0.0f) ? 0.5f : -0.5f))

void func_88204400(void) {
    switch (D_88234680.state) {
    case 0:
        D_88234680.state = 1;
        D_88234680.slideX = D_88234680.slideX - D_88234680.slideX % D_88234680.slideXStep;
        Audio_PlayCue(0x12F);
        break;
    case 1:
        D_88234680.slideX = D_88234680.slideX - D_88234680.slideXStep;
        if (D_88234680.slideX <= 0) {
            D_88234680.slideX = 0;
            D_88234680.state = 2;
            D_88234680.slideY = D_88234680.slideY - D_88234680.slideY % D_88234680.slideYStep;
            Audio_PlayCue(0x130);
        }
        break;
    case 2:
        D_88234680.slideY = D_88234680.slideY - D_88234680.slideYStep;
        if (D_88234680.slideY <= 0) {
            D_88234680.slideY = 0;
            D_88234680.state = 3;
            Input_SetRepeatController(D_80087200);
            func_882000AC(0, D_882346C8, 0x141, D_882346CA, 0x60, D_88000E4C, func_882041B0, 0);
            func_88000288(&D_882346B0,
                          (s16)((s32)FPS_ROUND(13) + (s32)FPS_ROUND(10) + (s32)FPS_ROUND(5)), 0xFF, 0,
                          (s32)FPS_ROUND(13), (s32)FPS_ROUND(10), (s32)FPS_ROUND(5), (s32)FPS_ROUND(7));
            func_88000288(&D_882346BC,
                          (s16)((s32)FPS_ROUND(20) + (s32)FPS_ROUND(15) + (s32)FPS_ROUND(8)), 0x96, 0x32,
                          (s32)FPS_ROUND(20), (s32)FPS_ROUND(15), (s32)FPS_ROUND(8), (s32)FPS_ROUND(11));
        }
        break;
    case 3: {
        if (D_88234564[0].state == 2) {
            if (*(u16 *)((u8 *)D_80087200 + 8) & 0x8000) {
                Audio_PlayCue(0x133);
                switch ((u16)D_88234680.selection) {
                case 0:
                    D_88234680.nextMode = 0;
                    D_88234680.next = func_88216544;
                    break;
                case 1:
                    D_88234680.nextMode = 1;
                    D_88234680.next = func_88208174;
                    break;
                case 2:
                    D_88234680.nextMode = 2;
                    D_88234680.next = func_882105B0;
                    break;
                case 3:
                    D_88234680.nextMode = 3;
                    D_88234680.next = func_8820C258;
                    break;
                case 4:
                    D_88234680.nextMode = 4;
                    D_88234680.next = func_88213530;
                    break;
                }
                D_88234680.returnState = 6;
                func_88200134(0, 0);
            } else if (*(u16 *)((u8 *)D_80087200 + 8) & 0x4000) {
                Audio_PlayCue(0x56);
                D_88234680.nextMode = 6;
                D_88234680.next = D_88000E4C;
                D_88234680.returnState = 7;
                func_88200134(0, 0);
                D_88234680.slideYStep = (s32)(2880.0f / Display_GetRefreshRate() + ((2880.0f / Display_GetRefreshRate() > 0.0f) ? 0.5f : -0.5f));
            } else {
                func_88002720(&D_88234680.selection, 5, &D_88234680.mask);
            }
        }
        func_88003A00((u8 *)&D_88234564[0]);
        break;
    }
    case 4:
        D_88234680.timer -= 1;
        if (D_88234680.timer == 0) {
            D_88234560 = D_88234680.nextMode;
            Util_Free((void *)D_88234564);
            main_pool_pop_state(0x50435345);
            D_88234680.next();
            D_88234680.state = 5;
        }
        break;
    case 5:
        func_882041E0();
        break;
    case 6:
        D_88234680.slideY = D_88234680.slideYStep + D_88234680.slideY;
        if (D_88234680.slideY >= 0xF5) {
            D_88234680.slideY = 0xF5;
            D_88234680.state = 4;
            D_88234680.timer = 2;
        }
        break;
    case 7:
        D_88234680.slideY = D_88234680.slideYStep + D_88234680.slideY;
        if (D_88234680.slideY >= 0x138) {
            D_88234680.slideY = 0x138;
            D_88234680.state = 8;
            Audio_PlayCue(0x131);
        }
        break;
    case 8:
        D_88234680.slideX = D_88234680.slideXStep + D_88234680.slideX;
        if (D_88234680.slideX >= 0x44) {
            D_88234680.slideX = 0x44;
            Util_Free((void *)D_88234564);
            main_pool_pop_state(0x50435345);
            D_88234560 = D_88234680.nextMode;
            D_88234680.next();
            D_88234680.state = 0;
        }
        break;
    }
}
#undef FPS_ROUND
#undef S16
#undef S32



void func_88205114(s32 arg0, s32 arg1) {
    GfxRect_DrawTexturedTile((s16)(arg0 - 7), 0, 8, (s16)(arg1 - 7), 0x100, 0xA0, 0x400, 0, 0, 1);
    GfxRect_DrawTexturedTile((s16)(arg0 - 7), (s16)(arg1 - 7), 8, 8, 0x300, 0, 0x400, 0x400, 0, 1);
    GfxRect_DrawTexturedTile(0, (s16)(arg1 - 7), (s16)(arg0 - 7), 8, 0x2E0, 0, 0, 0x400, 0, 1);
}

/* mkdraft:func_88205200 begin */

// Both parameters are s32: the target loads arg1 from its incoming-argument home
// slot as a word (lw 0x3c(sp)) and narrows the result with sll/sra, and it also
// reloads arg0 as a word (lw 0x38(sp)) for the last quad's x/width arithmetic.
// Declaring either parameter s16 turns that reload into lh from the home word.


void func_88205200(s32 arg0, s32 arg1) {
    GfxRect_DrawTexturedTile((s16)arg0, 0, 5, (s16)(arg1 - 7), 0, 160, 1024, 0, 0, 1);
    GfxRect_DrawTexturedTile((s16)arg0, (s16)(arg1 - 7), 5, 8, 512, 0, 1024, 1024, 0, 1);
    GfxRect_DrawTexturedTile((s16)(arg0 + 5), (s16)(arg1 - 7), (s16)(0x27B - arg0), 8, 736, 0, 0, 1024, 0, 1);
}
/* mkdraft:func_88205200 end */





extern void *D_88234588[];
extern s32 Texture_LoadBlock(void *);
extern s32 Texture_LoadMultiBlock(void *, s32, s32);
extern void func_88002C2C(u8, u8, u8);
extern s32 Texture_GetWidth(void *);
extern s32 Font_DrawString(void *, s32, s32, void *, s32);
extern s32 Font_SetLetterSpacing(s32);
extern s16 Envelope_Advance(void *);
extern void Font_DrawAlignedText(s32 x, s32 y, s32 mode, const char *text);// PORT: as defined in game/src/47580.c
void func_882052F8(void) {
    s32 i,y;
    struct {u8 r,g,b;} color;
    s32 alpha;
    if(D_88234680.state==0) return;
    gSPDisplayList(D_800D0510++,D_80094E38);
    gDPSetAlphaCompare(D_800D0510++,G_AC_NONE);
    Texture_LoadBlock(D_8800ECC4);
    Texture_LoadMultiBlock(D_8800ECC0,128,1);
    func_88000578(&color,D_8800686C);
    func_88002C2C(color.r,color.g,color.b);
    if(D_88234680.state!=3) {
        GfxRect_DrawTextured(0,0,385,60-D_88234680.slideX,0,0,
            (s32)((1024.0f*Texture_GetWidth(D_8800ECC4)/385.0f)+(1024.0f*Texture_GetWidth(D_8800ECC4)/385.0f>0.0f?0.5f:-0.5f)),0,0);
    }
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++,220,150,255,255);
    GfxRect_DrawTextured(393,0,247,304-D_88234680.slideY,0,0,
        (s32)((1024.0f*Texture_GetWidth(D_8800ECC4)/247.0f)+(1024.0f*Texture_GetWidth(D_8800ECC4)/247.0f>0.0f?0.5f:-0.5f)),0,0);
    if(D_88234680.state==3 && D_88234564[0].state==2) {
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++,220,220,180,255);
        GfxRect_DrawTextured(D_882346C8+5,326,(u16)D_882346CA-13,83,0,0,
            (s32)((1024.0f*Texture_GetWidth(D_8800ECC4)/((u16)D_882346CA-13))+(1024.0f*Texture_GetWidth(D_8800ECC4)/((u16)D_882346CA-13)>0.0f?0.5f:-0.5f)),0,0);
    }
    func_88002BA0(220,220,180);
    func_88200180(0);
    if(D_88234680.state!=3) {
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++,color.r,color.g,color.b,255);
        func_88205114(392,67-D_88234680.slideX);
    }
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++,220,150,255,255);
    func_88205200(388,311-D_88234680.slideY);
    if(D_88234680.state!=3) {
        gSPDisplayList(D_800D0510++,D_80094E00);
        func_88000808(*(u8 *)&D_8800686D[-1],54,34-D_88234680.slideX,0,0x200000);
    }
    gSPDisplayList(D_800D0510++,D_80094F50);
    Font_ResetDrawState();
    Font_SetActive(8,2);
    if(D_88234680.state!=3) Font_DrawString(D_8800687C,82,35-D_88234680.slideX,D_8800686D,1);
    if(D_88234680.state==3 && D_88234564[0].state==2) {
        Font_SetLetterSpacing(1);
        Font_SetLineHeight(26);
        Font_DrawString(D_8800687C,D_882346C8+15,332,D_882346D0[D_88234680.selection],1);
    }
    switch(D_88234680.state) {
    case 4:
        switch(D_88234680.nextMode) {
        case 0:case 1:case 2:case 3:case 4:
            Font_SetLetterSpacing(1);
            Font_DrawString(D_8800687C,403,35,D_88234568[D_88234680.nextMode],1);break;
        }
        break;
    case 5:
        switch(D_88234560) {
        case 0:case 1:case 2:case 3:case 4:
            Font_SetLetterSpacing(1);
            Font_DrawString(D_8800687C,403,35,D_88234568[D_88234560],1);break;
        }
        break;
    case 2:case 3:case 6:case 7:
        Font_SetActive(16,1);
        for(i=0,y=141-D_88234680.slideY;i!=5;i++,y+=32) {
            if(i==4 && D_88234680.mask.enabled==1) Font_SetEnvColor(255,255,255,100);
            if(D_88234680.slideY<245 && (i==D_88234680.selection || (D_88234680.state!=6 &&
                !(D_88234680.state==3 && D_88234680.returnState==6 && D_88234564[0].state==3)))) {
                if(y<35) Font_DrawString(D_8800687C,403,35,D_88234568[i],1);
                else Font_DrawString(D_8800687C,403,y,D_88234568[i],1);
            }
            if(i==4 && D_88234680.mask.enabled==1) Font_SetEnvColor(255,255,255,255);
        }
        break;
    }
    if(D_88234680.state!=3) {
        Font_SetActive(4,2);
        Font_PrintfAligned(374,39-D_88234680.slideX,2,"%s %05d",Text_GetString(13,9),D_8800686A);
    }
    if(D_88234680.state==3 && D_88234564[0].state==2) {
        Font_SetActive(8,2);
        Font_SetEnvColor(255,255,255,Envelope_Advance(&D_882346B0));
        Font_DrawAlignedText(382,207,2,Text_GetString(31,0));
    }
    Font_EndDraw();
    if(D_88234680.state==3 && D_88234564[0].state==2) {
        alpha=Envelope_Advance(&D_882346BC);
        gSPDisplayList(D_800D0510++,D_88233790);
        for(i=0;i<4;i++) {
            Texture_LoadBlock(D_88234588[i]);
            gDPPipeSync(D_800D0510++);
            gDPSetEnvColor(D_800D0510++,0,0,0,alpha);
            GfxRect_DrawTextured(D_88233770[i*2]+2,D_88233770[i*2+1]+2,((s16 *)D_88234588[i])[0],((s16 *)D_88234588[i])[1],-16,-16,1024,1024,0);
            gDPPipeSync(D_800D0510++);
            gDPSetEnvColor(D_800D0510++,D_88233780[i*3],D_88233780[i*3+1],D_88233780[i*3+2],alpha);
            GfxRect_DrawTextured(((s16 *)D_88233770)[i*2],((s16 *)D_88233770)[i*2+1],((s16 *)D_88234588[i])[0],((s16 *)D_88234588[i])[1],-16,-16,1024,1024,0);
        }
        Ui_DrawGoldCorners(395,D_88234680.selection*32-D_88234680.slideY+135,(u16)D_88234680.width+16,36);
    }
}
s32 func_88205D7C(void) {
    return (D_88234680.state == 3) ? 1 : 0; // PORT: D_882346AC is the state field
}
