#include "global.h"
#include "fragment17.h"
#include "4EE50.h" // PORT: UiNode for the typed node accesses
#include "4F800.h" // PORT

// PORT: the area select's slide state (sAreaSelectContext and sMaikoSlideOutFlag on the N64, 0x28 bytes): its pointers are host
// pointers, so it is a host struct owned here rather than the lifted 0x24-byte s32 storage it overflowed
static AreaSelectContext sSlideState;

// This object's .data (0x8220D6F0-0x8220D770): four animation key lists, the
// records that point at them, the record table used by AreaSelect_MaikoFaceAnimNodeCb, and the
// slide state AreaSelect_MaikoSlideNodeCb keeps between geo callbacks.

s16 sMaikoBlinkKeys0[8] = { 0x3C, -1, 2, 1, 2, 2, 2, 1 };
AreaSelectAnimKeys sMaikoBlinkAnim0 = { 1, 4, sMaikoBlinkKeys0 };
s16 sMaikoBlinkKeys1[12] = { 0x28, -1, 1, 1, 1, 2, 2, 1, 2, 2, 2, 1 };
AreaSelectAnimKeys sMaikoBlinkAnim1 = { 1, 6, sMaikoBlinkKeys1 };
s16 sMaikoBlinkKeys2[8] = { 0x50, -1, 2, 1, 2, 2, 2, 1 };
AreaSelectAnimKeys sMaikoBlinkAnim2 = { 1, 4, sMaikoBlinkKeys2 };
s16 sMaikoBlinkKeys3[8] = { 0x78, -1, 1, 1, 1, 2, 1, 1 };
AreaSelectAnimKeys sMaikoBlinkAnim3 = { 1, 4, sMaikoBlinkKeys3 };
uintptr_t sMaikoBlinkAnimTable[4] = { (uintptr_t)&sMaikoBlinkAnim0, (uintptr_t)&sMaikoBlinkAnim1, (uintptr_t)&sMaikoBlinkAnim2, (uintptr_t)&sMaikoBlinkAnim3 }; // PORT: pointers (s32 in the decomp)
static s16 sMaikoSlideOffsetX = 0;
static s16 sMaikoBaseX = 0;


/* mkdraft:AreaSelect_MaikoSlideNodeCb begin */


/* UI callback for the Kimono Girl hostess node ('maik'). Mode 0 saves base X; mode 1 slides her right by 64 px/frame up to 640 px and hides her once off-screen when sAreaSelectMaikoSlideOut != 0. */
s32 AreaSelect_MaikoSlideNodeCb(s32 arg0, void *arg1) {
    s16 pos;
    s16 lim;

    switch (arg0) {
    default:
        break;
    case 0:
        ((UiImageNode *)arg1)->renderMode = 0x21; // PORT: typed (an image node)
        // FAKE: &sMaikoBlinkAnimTable + 0x14 and &sMaikoBlinkAnim3 + 0x18 resolve to this TU's statics
        // sMaikoBaseX (0x8220D76C) and sMaikoSlideOffsetX (0x8220D768); they are spelled as an
        // offset from a preceding extern object on purpose. Naming the statics directly
        // keeps one address base live in a register across case 1 and rematerializes the
        // seven global accesses differently: plain diff 1310.
        sMaikoBaseX /* PORT: was &sMaikoBlinkAnimTable + 0x14 (N64 adjacency) */ = ((UiNode *)arg1)->x;
        // FAKE: as1 fills the case-0 branch delay slot with the statement whose .loc line
        // is later. The target ends case 0 with or v0,zero,zero / jr ra / sh zero, so this
        // store's line has to sort after the shared return's. In source order it sits
        // before that return (line 68), so #line 100 moves its .loc past it; #line 38
        // resumes the file's numbering at the break, still below 100. Without both
        // directives: plain diff 265.
#line 100
        sMaikoSlideOffsetX /* PORT: was &sMaikoBlinkAnim3 + 0x18 */ = 0;
#line 38
        break;
    case 1:
        if (sSlideState.unk_26 != 0) { // PORT: sMaikoSlideOutFlag is this field
            pos = sMaikoSlideOffsetX /* PORT: was &sMaikoBlinkKeys1 + 0x60 */;
            if (pos < 0x280) {
                pos += 0x40;
                sMaikoSlideOffsetX /* PORT: was &sMaikoBlinkAnim1 + 0x48 */ = pos;
                // FAKE: reading the clamp bound from a local keeps uopt from propagating
                // 0x280 into the store below, so the constant gets its own register
                // (addiu v0,zero,0x280, the register pos already holds) instead of v1.
                // The lim = 0 after the clamp is dead and emits no instruction; it exists
                // only to stop the propagation. Without this local: plain diff 155.
                lim = 0x280;
                if (pos > lim) {
                    pos = lim;
                    lim = 0;
                    sMaikoSlideOffsetX /* PORT: was &sMaikoBlinkKeys2 + 0x40 */ = pos;
                }
            }
        }
        pos = sMaikoSlideOffsetX /* PORT: was &sMaikoBlinkAnim2 + 0x30 */;
        if (pos >= 0x280) {
            ((UiNode *)arg1)->status &= 0xFFFD;
        } else {
            ((UiNode *)arg1)->status |= 2;
        }
        ((UiNode *)arg1)->x = pos + sMaikoBaseX;
        sMaikoSlideOffsetX /* PORT: was &sMaikoBlinkAnim0 + 0x68 */ = pos;
        break;
    }
    return 0;
}
/* mkdraft:AreaSelect_MaikoSlideNodeCb end */

/* mkdraft:AreaSelect_MaikoFaceAnimNodeCb begin */
// PORT: UiImageNode_IsAnimationOnLastFrame and UiImageNode_PlayAnimation come from 4F800.h

/* UI callback for Maiko's blinking eyes ('EYES', userData 0) and eyebrows ('MAYU', userData 1, hidden on init). When the current keyframe list ends, picks one of 4 random blink timings via guRandom() & 3. */
s32 AreaSelect_MaikoFaceAnimNodeCb(s32 arg0, void *arg1) {
    s32 index = ((UiNode *)arg1)->userData;

    switch (arg0) {
    case 0:
        ((UiImageNode *)arg1)->renderMode = 0x21; // PORT: typed (an image node)
        if (index == 1) {
            ((UiNode *)arg1)->status &= 0xFFFD;
        }
        break;
    case 1:
        if (UiImageNode_IsAnimationOnLastFrame(arg1) != 0) {
            s32 idx = guRandom() & 3;
            UiImageNode_PlayAnimation(arg1, (void *)sMaikoBlinkAnimTable[idx]);
        }
        break;
    }
    return 0;
}
/* mkdraft:AreaSelect_MaikoFaceAnimNodeCb end */

/* mkdraft:AreaSelect_InitContext begin */
extern u8 *Font_Init(s32 flags, s32 side);
extern s32 ResourceManager_LoadTextureFile(u16 arg0);
// PORT: ResourceManager_LoadImage is declared in port_types.h
extern void *UiScript_Load(s32 arg0);
extern void UiScript_LoadResources(u8 *cursor, s32 *flags);
// PORT: the UI tree functions come from 4EE50.h and 4F800.h
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h

// Slide state kept between this fragment's geo callbacks; AreaSelect_Main passes
// the address of sAreaSelectContext to AreaSelect_InitContext. Fields 0x8-0x18 hold the cursors
// that UiScript_LoadResources scans for the condition flags combined at 0x8220025C.

// arg0 is typed s32 * by the file's prototype, which AreaSelect_Main calls with
// &sSlideState; the casts below reach the state fields through that prototype.


/* Clears the 0x28-byte fragment context (sAreaSelectContext), loads backdrop 6 and 5 UI layout files (0xD, 0x14, 0x1A, 0xAA, 0xBD), scans their condition flags, builds the persistent Maiko UI tree, and attaches 'maik'/'EYES'/'MAYU' callbacks. */
void AreaSelect_InitContext(void *arg0, intptr_t arg1) { // PORT: arg0 is a AreaSelectContext, arg1 a pointer (Unk667B0)
    s32 scan_flags_0;
    s32 scan_flags_1;
    s32 scan_flags_2;
    s32 scan_flags_3;
    s32 scan_flags_4;
    void *pool_state;
    void *node;

    _bzero(((AreaSelectContext *)arg0), sizeof(AreaSelectContext)); // PORT: was 0x28 (the N64 size)
    ((AreaSelectContext *)arg0)->selectedArea = -1;
    ((AreaSelectContext *)arg0)->backdrop = ResourceManager_LoadImage(6);
    ((AreaSelectContext *)arg0)->maikoLayout = (u8 *)UiScript_Load(0xD);
    ((AreaSelectContext *)arg0)->gbCheckLayout = (u8 *)UiScript_Load(0x14);
    ((AreaSelectContext *)arg0)->mainUiLayout = (u8 *)UiScript_Load(0x1A);
    ((AreaSelectContext *)arg0)->messageUiLayout = (u8 *)UiScript_Load(0xAA);
    ((AreaSelectContext *)arg0)->subMenuUiLayout = (u8 *)UiScript_Load(0xBD);
    if (((AreaSelectContext *)arg0)->maikoLayout != NULL) {
        UiScript_LoadResources(((AreaSelectContext *)arg0)->maikoLayout, &scan_flags_0);
    }
    if (((AreaSelectContext *)arg0)->gbCheckLayout != NULL) {
        UiScript_LoadResources(((AreaSelectContext *)arg0)->gbCheckLayout, &scan_flags_1);
    }
    if (((AreaSelectContext *)arg0)->mainUiLayout != NULL) {
        UiScript_LoadResources(((AreaSelectContext *)arg0)->mainUiLayout, &scan_flags_2);
    }
    if (((AreaSelectContext *)arg0)->messageUiLayout != NULL) {
        UiScript_LoadResources(((AreaSelectContext *)arg0)->messageUiLayout, &scan_flags_3);
    }
    if (((AreaSelectContext *)arg0)->subMenuUiLayout != NULL) {
        UiScript_LoadResources(((AreaSelectContext *)arg0)->subMenuUiLayout, &scan_flags_4);
    }
    ResourceManager_LoadTextureFile(0xE);
    Font_Init(scan_flags_0 | 8 | scan_flags_1 | scan_flags_2 | scan_flags_3 | scan_flags_4, 0);
    pool_state = MainPool_AllocState(main_pool_get_available(), 0);
    ((AreaSelectContext *)arg0)->maikoUiTree =
        (void *)UiScript_Build(pool_state, ((AreaSelectContext *)arg0)->maikoLayout); // PORT: no s32 casts (host pointers)
    MainPool_FinalizeAllocation(pool_state);
    UiNode_SetCallback(UiTree_FindNode(((AreaSelectContext *)arg0)->maikoUiTree, 0x6D61696B), &AreaSelect_MaikoSlideNodeCb, NULL);
    node = UiTree_FindNode(((AreaSelectContext *)arg0)->maikoUiTree, 0x45594553);
    UiNode_SetCallback(node, AreaSelect_MaikoFaceAnimNodeCb, NULL);
    UiImageNode_SetAnimationCursor(node, &sMaikoEyeAnimCursor);
    UiImageNode_PlayAnimation(node, (void *)sMaikoBlinkAnimTable[0]);
    UiNode_SetCallback(UiTree_FindNode(((AreaSelectContext *)arg0)->maikoUiTree, 0x4D415955), AreaSelect_MaikoFaceAnimNodeCb,
                  (void *)1);
    ((AreaSelectContext *)arg0)->outputCtx = (void *)arg1;
    _bzero((void *)arg1, 0x28);
    ((AreaSelectContext *)arg0)->resumeSuspendFlag = 0;
}
/* mkdraft:AreaSelect_InitContext end */

/* mkdraft:AreaSelect_GetExitCode begin */

// Selects one of eight codes from the slide state's selector word (offset 0x0)
// and, for selector 1, the flag at offset 0x24.


/* Maps sAreaSelectContext.selectedArea (0..5) and resumeSuspendFlag (+0x24) to the return code read by Game_State02_Run: 0->1 (Battle Now), 1->2 (White City) or 7 (resume suspend), 2->3 (Event Battle), 3->4 (Mystery Gift), 4->5 (Options), 5->6 (Mobile Stadium), else 0 (Title). */
s32 AreaSelect_GetExitCode(void) {
    s32 result = 0;

    switch (sSlideState.selectedArea) {
    case 0:
        result = 1;
        break;
    case 1:
        if (sSlideState.resumeSuspendFlag != 0) {
            result = 7;
        } else {
            result = 2;
        }
        break;
    case 2:
        result = 3;
        break;
    case 3:
        result = 4;
        break;
    case 4:
        result = 5;
        break;
    case 5:
        result = 6;
        break;
    }
    return result;
}
/* mkdraft:AreaSelect_GetExitCode end */

// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern void Gfx_InitDisplayListBuffers(s32, s32);
extern void Gfx_FreeDisplayListBuffers(void);
// PORT: StageContext_Allocate is declared in port_types.h
// PORT: ResourceManager_Init is declared in port_types.h
extern void Save_EnsureBankLoaded(s32);
extern void Save_FlushBank(s32);
extern u8 *Asset_LoadToSegment(s32, u8 *, u8 *, s32);
extern u8 D_1000000[], D_446E30[], D_447D00[];
// PORT: StageContext_Activate is declared in port_types.h
extern void StageContext_Deactivate(void);
extern void func_80047610(void);
extern void func_8004C398(void);
extern void AreaSelect_InitContext(void *, intptr_t);
extern void AreaSelect_InitGbCheckScreen(void *);
extern void AreaSelect_InitScene(void *, s32);

/* Fragment 17 entry point ('GBCH' pool). Runs phase 0 (Game Pak Check) when entered with arg0 == 0 from the title screen, then phase 1 (Mode Select) with the mapped initial cursor index, before freeing resources and returning AreaSelect_GetExitCode(). */
s32 AreaSelect_Main(u32 arg0, intptr_t arg1) { // PORT: arg1 is Game_State02_Run's &sp30; returns the choice (the N64 leaves AreaSelect_GetExitCode's v0)
    s32 phase;
    s32 mode;
    void *configuration; // PORT: a pointer (was 32-bit)

    switch (arg0) {
        case 0:
            phase = 0;
            mode = -1;
            break;
        case 1:
            phase = 1;
            mode = 0;
            break;
        case 2:
            phase = 1;
            mode = 1;
            break;
        case 3:
            phase = 1;
            mode = 2;
            break;
        case 4:
            phase = 1;
            mode = 3;
            break;
        case 5:
            phase = 1;
            mode = 4;
            break;
        case 6:
            phase = 1;
            mode = 5;
            break;
        case 7:
            phase = 1;
            mode = 1;
            break;
        default:
            phase = 1;
            mode = -1;
            break;
    }
    main_pool_push_state(0x47424348); // "GBCH"
    Gfx_InitDisplayListBuffers(0x20000, 0);
    configuration = StageContext_Allocate(1, 0, 2, 0, 2, 1);
    ResourceManager_Init(263);
    Save_EnsureBankLoaded(3);
    AreaSelect_InitContext(&sSlideState, arg1);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    StageContext_Activate(configuration);
    while (phase >= 0) {
        main_pool_push_state(0x6D707263); // "mprc"
        switch (phase) {
            case 0:
                AreaSelect_InitGbCheckScreen(&sSlideState);
                AreaSelect_RunGbCheckLoop();
                if (sSlideState.selectedArea >= 0) {
                    phase = 1;
                } else {
                    phase = -1;
                }
                break;
            case 1:
                AreaSelect_InitScene(&sSlideState, mode);
                phase = -1;
                AreaSelect_RunMainLoop();
                break;
        }
        main_pool_pop_state(0x6D707263); // "mprc"
    }
    StageContext_Deactivate();
    Save_FlushBank(3);
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x47424348); // "GBCH"
    return AreaSelect_GetExitCode(); // PORT: returned explicitly
}
