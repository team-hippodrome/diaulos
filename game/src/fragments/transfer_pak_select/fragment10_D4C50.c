#include "global.h"
#include "fragment10.h"
#include "3280.h"
#include "4420.h"
#include "47580.h"
#include "4CC20.h"
#include "65820.h"
#include "78D0.h"
#include "fragments/menu_widget_library/fragment11.h"
#include "26850.h"
#include "3A00.h"
extern void _bzero(void *, s32);

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 BgStage_AdvanceFrame(void);
// PORT: ResourceManager_GetTexture is declared in port_types.h
void func_81600F0C(u8 *arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4); // PORT: as defined in src/fragments/menu_widget_library/fragment11_D7BC0.c
void func_81607408(void);
// PORT: func_816098B0 is declared in fragment11.h
void func_82802224(u8*, void*);
void BgStage_DrawFrame(void);



// PORT: ResourceManager_LoadImage is declared in port_types.h
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void func_82801510(void *, s32, s32, s32, s32);

void func_82800020(TpakSelectState *arg0, TpakSelectParams *arg1, s32 arg2) {
    u8 *var_v0;

    _bzero(arg0, sizeof(*arg0)); // PORT: host size (192 on the N64)
    ResourceManager_LoadTextureFile(341);
    ResourceManager_LoadTextureFile(54);
    arg0->background = ResourceManager_LoadImage(arg1->image);
    var_v0 = MainPool_AllocState(main_pool_get_available(), 0);
    arg0->tree = func_81600E28(var_v0, 1, 25);
    arg0->params = arg1;
    MainPool_FinalizeAllocation(var_v0);
    // PORT: the view's +0x14 word (write-only) gets the low half of the image pointer
    func_82801510(arg0->view, arg1->controller, arg2, arg1->flags, (s32)(uintptr_t)arg0->background);
}

void func_828000CC(TpakSelectState *arg0) {
    s32 flags;

    BgStage_DrawFrame();
    func_81607408();
    if (1) {} // karodo: diff score 55 without it.
    // Word at +4 of the s16 parameter block that func_82800020 stores at +0xB8.
    flags = arg0->params->flags;
    if (flags & 0x80000) {
        func_816098B0(ResourceManager_GetTexture(341, 0), D_82802870);
    } else if (flags & 0x8000000) {
        func_816098B0(ResourceManager_GetTexture(340, 0), D_82802874);
    } else {
        func_81600F0C(arg0->background, 0, 0, 640, 480);
    }
    func_82802224(arg0->view, arg0->tree);
    BgStage_AdvanceFrame();
}

// PORT: func_81600A34 is declared by the port (merge)
extern void func_82801BE8(void *, void *);
extern void func_81600B30(void *);
void func_8280018C(TpakSelectState *arg0, s32 arg1) {
    func_81600954(arg0->tree);
    func_81600A34(arg0->tree, arg0->background, arg1 == 0, 0, 0, 640, 480);
    func_82801BE8(arg0->view, arg0->tree);
    func_81600B30(arg0->tree);
}

extern void StageLoader_RunFrames(s32);
extern u8 StageContext_GetFadeMode(void); // PORT: as defined in src/8470.c
extern void StageFade_StartFromOpaque(s32);
extern s32 StageFade_StartFromTransparent(s32 duration); // PORT: as defined in src/8470.c
extern void StageContext_SetClearColor(u16);
extern void Audio_FadeOutMusic(s32);
s32 func_828001FC(TpakSelectState *arg0)
{
  s32 state = 0;
  s32 result = -2;
  s32 temp;
  u8 *view;
  view = arg0->view;
  if (((arg0->params->flags) & 0xC00000) && (!((arg0->params->flags) & 0x10000000)))
  {
    StageLoader_RunFrames(2);
    StageFade_StartFromOpaque(5);
  }
  do
  {
    temp = func_8280276C(view);
    Game_ReadInputs();
    func_816018CC(1);
    func_8280018C(arg0, state != 1);
    func_828000CC(arg0);
    switch (state)
    {
      case 0:
        if (result == (-2))
      {
        result = temp;
      }
        if (StageContext_GetFadeMode() == 0)
      {
        state = 1;
      }
        break;

      case 1:
        if (result == (-2))
      {
        result = temp;
      }
        if (result == (-2))
      {
        break;
      }
        if (result == (-1))
      {
        if ((arg0->params->flags) & 0xC00000)
        {
          state = 2;
          if ((arg0->params->flags) & 0x400000)
          {
            StageContext_SetClearColor(1);
          }
          else
            if ((arg0->params->flags) & 0x800000)
          {
            StageContext_SetClearColor(0xFFFF);
          }
          StageFade_StartFromTransparent(5);
          arg0->fadedOut = 1;
        }
        else
        {
          state = 3;
        }
      }
      else
        if ((arg0->params->flags) & 0x3000000)
      {
        state = 2;
        if ((arg0->params->flags) & 0x1000000)
        {
          StageContext_SetClearColor(1);
        }
        else
          if ((arg0->params->flags) & 0x2000000)
        {
          StageContext_SetClearColor(0xFFFF);
        }
        StageFade_StartFromTransparent(5);
        arg0->fadedOut = 1;
      }
      else
      {
        state = 3;
      }
        if (((result == (-1)) && ((arg0->params->flags) & 0x40000000)) || ((result >= 0) && ((arg0->params->flags) & 0x80000000)))
      {
        Audio_FadeOutAll(5);
      }
      else
        if (((result == (-1)) && ((arg0->params->flags) & 0x10000)) || ((result >= 0) && ((arg0->params->flags) & 0x40000)))
      {
        Audio_FadeOutMusic(5);
      }
        break;

      case 2:
        if (StageContext_GetFadeMode() == 1)
      {
        state = 3;
      }
        break;

    }

  }
  while (state != 3);
  return result;
}

// PORT: the screen state, C-owned (the lifted D_828029A0 block is too small for the host layout)
static TpakSelectState sTpakSelectState;

/* mkdraft:fragment10_main begin */
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: StageContext_Allocate is declared in port_types.h
// PORT: ResourceManager_Init is declared in port_types.h
extern u8 D_1000000[], D_446E30[], D_447D00[];
// PORT: StageContext_Activate is declared in port_types.h
extern void StageLoader_EmitSegments(void);
extern void StageLoader_RunFrames(s32);
extern void StageLoader_WaitForRetrace(void);
extern void StageContext_Deactivate(void);
extern void func_80047610(void);
extern void func_8004C398(void);

s32 fragment10_main(s32 arg0, TpakSelectParams *arg1) {
    void *configuration; // PORT: a pointer (was 32-bit)
    s32 result;

    main_pool_push_state(0x43535050);
    if ((s32)((u32)arg1->flags << 5) >= 0) {
        Gfx_InitDisplayListBuffers(0x10000, 0);
        configuration = StageContext_Allocate(1, 0, 2, 0, 2, 1);
    }
    ResourceManager_Init(0x107);
    func_816031AC();
    ResourceManager_LoadTextureFile(0x154);
    Font_Init(0x1C, 0);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    func_82800020(&sTpakSelectState, arg1, arg0);
    if ((s32)((u32)arg1->flags << 5) < 0) {
        StageLoader_EmitSegments();
    } else {
        StageContext_Activate(configuration);
    }
    result = func_828001FC(&sTpakSelectState);
    if (sTpakSelectState.fadedOut != 0) {
        StageLoader_RunFrames(2);
    }
    func_828027C0(sTpakSelectState.view);
    func_80047610();
    func_8004C398();
    if ((s32)((u32)arg1->flags << 5) < 0) {
        StageLoader_WaitForRetrace();
    } else {
        StageContext_Deactivate();
        Gfx_FreeDisplayListBuffers();
    }
    main_pool_pop_state(0x43535050);
    return result;
}
/* mkdraft:fragment10_main end */
