// The panel that offers the download of Showdown's simulator (simulator_setup.h), over the Custom Cups menu and Battle
// Debug: the question, the steps while it runs, and how it ended. The menu that calls it has the screen set up already.
#include <stdio.h>
#include <string.h>

#include "global.h"
#include "controller.h"

#include "language_rom.h"
#include "mod_cups.h"
#include "simulator_setup.h"

extern void BgStage_DrawFrame(void);
extern void BgStage_AdvanceFrame(void);
extern void Game_ReadInputs(void);
extern void Audio_PlayCue(u32 sound);
extern void Font_EnableTwoCycleTexturing(void);
extern void Font_DisableTwoCycleTexturing(void);
extern void Font_DrawAlignedText(s32 x, s32 y, s32 mode, const char* text);
extern void Font_SetActive(s32 a0, s32 a1);
extern void Font_SetEnvColor(s32 r, s32 g, s32 b, s32 a);
extern void Font_SetPrimColor(s32 r, s32 g, s32 b, s32 a);
extern void Font_ResetDrawState(void);
extern void Font_EndDraw(void);

static void FillRect(s32 x, s32 y, s32 w, s32 h, u16 rgba5551) {
    gDPPipeSync(D_800D0510++);
    gDPSetCycleType(D_800D0510++, G_CYC_FILL);
    gDPSetRenderMode(D_800D0510++, G_RM_NOOP, G_RM_NOOP2);
    gDPSetFillColor(D_800D0510++, ((u32)rgba5551 << 16) | rgba5551);
    gDPFillRectangle(D_800D0510++, x, y, x + w - 1, y + h - 1);
    gDPPipeSync(D_800D0510++);
}

#define RGBA5551(r, g, b) (u16)((((r) >> 3) << 11) | (((g) >> 3) << 6) | (((b) >> 3) << 1) | 1)

static void Draw(const SimulatorSetupStatus* status) {
    static const char* const kSteps[SIMULATOR_STEPS] = { "PORT_SIMULATOR_NODE", "PORT_SIMULATOR_SOURCE", "PORT_SIMULATOR_PACKAGES",
                                                         "PORT_SIMULATOR_BUILD" };
    char text[768];
    const char* keys = "PORT_SIMULATOR_KEYS_ASK";
    s32 i;

    BgStage_DrawFrame();
    FillRect(0, 0, 640, 480, RGBA5551(16, 24, 64));
    FillRect(24, 80, 592, 336, RGBA5551(32, 48, 104));

    Font_ResetDrawState();
    Font_SetActive(16, 0);
    Font_EnableTwoCycleTexturing();
    Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
    Font_SetPrimColor(0, 0, 0xFF, 0xFF);
    Font_DrawAlignedText(320, 34, 1, Port_GameTextString("PORT_SIMULATOR_TITLE"));
    Font_DisableTwoCycleTexturing();

    switch (status->state) {
    case SIMULATOR_SETUP_IDLE:
        snprintf(text, sizeof text, Port_GameTextString("PORT_SIMULATOR_ASK"), Port_SimulatorSetup_DownloadMegabytes(),
                 Port_SimulatorSetup_DiskMegabytes());
        Font_DrawAlignedText(40, 90, 0, text);
        break;
    case SIMULATOR_SETUP_RUNNING:
        keys = "PORT_SIMULATOR_KEYS_RUNNING";
        for (i = 0; i < SIMULATOR_STEPS; i++) {
            const s32 y = 104 + i * 36;
            if (i < status->step) {
                Font_SetEnvColor(0x90, 0xFF, 0x90, 0xFF);
            } else if (i == status->step) {
                Font_SetEnvColor(0xFF, 0xFF, 0, 0xFF);
            } else {
                Font_SetEnvColor(0x90, 0x90, 0x90, 0xFF);
            }
            Font_DrawAlignedText(40, y, 0, Port_GameTextString(kSteps[i]));
            if (i == status->step && status->megabytes > 0) {
                snprintf(text, sizeof text, "%d MB", status->megabytes);
                Font_DrawAlignedText(600, y, 2, text);
            }
        }
        break;
    case SIMULATOR_SETUP_DONE:
        keys = "PORT_SIMULATOR_KEYS_DONE";
        Font_DrawAlignedText(40, 96, 0, Port_GameTextString("PORT_SIMULATOR_DONE"));
        break;
    case SIMULATOR_SETUP_FAILED:
        keys = "PORT_SIMULATOR_KEYS_FAILED";
        Font_SetEnvColor(0xFF, 0x90, 0x90, 0xFF);
        Font_DrawAlignedText(40, 96, 0, Port_GameTextString("PORT_SIMULATOR_FAILED"));
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
        Font_DrawAlignedText(40, 176, 0, Port_GameTextWrapped(status->error, 48));
        break;
    }
    Font_SetEnvColor(0xC0, 0xC0, 0xC0, 0xFF);
    Font_DrawAlignedText(320, 442, 1, Port_GameTextString(keys));
    Font_EndDraw();
    BgStage_AdvanceFrame();
}

int Port_SimulatorSetup_Ask(void) {
    ControllerState* pad = D_80087200;
    SimulatorSetupStatus status;

    for (;;) {
        Game_ReadInputs();
        Port_SimulatorSetup_Status(&status);
        if (status.state == SIMULATOR_SETUP_DONE && Port_SimulatorSetup_Needed()) {
            status.state = SIMULATOR_SETUP_IDLE; // (it was removed since)
        }
        Draw(&status);
        if (pad->buttonsPressed & B_BUTTON) {
            Audio_PlayCue(3);
            if (status.state == SIMULATOR_SETUP_RUNNING) {
                Port_SimulatorSetup_Cancel();
            }
            return !Port_SimulatorSetup_Needed();
        }
        if (pad->buttonsPressed & A_BUTTON) {
            if (status.state == SIMULATOR_SETUP_DONE) {
                Audio_PlayCue(2);
                return 1;
            }
            if (status.state != SIMULATOR_SETUP_RUNNING) {
                Audio_PlayCue(2);
                Port_SimulatorSetup_Begin();
            }
        }
    }
}
