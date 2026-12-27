// Order queueing (hippodrome-utils docs/specs/ORDER_QUEUEING.md): while the turn plays out, Z opens a copy of the
// side's command menu where the real one sits. A goes to the moves, B to the party, then the buttons the game's own
// menus pick with queue the order: a move with the C buttons (C-Up, C-Right, C-Down, C-Left as in the fight menu), a
// party member with C-Left / C-Up / C-Right when three were brought, or B, C-Left, C-Up, A, C-Down, C-Right with more
// (BattleSelection_HandleSmallRosterInput / HandleLargeRosterInput). L goes back a step, Z closes it and drops the
// order. When the side's next command menu comes up, the order is entered through the same functions the buttons
// call (BattleSelection_EnterSubMenu opens the fight or Pokémon menu, BattleSelection_HandleMoveChoice / BattleSelection_HandlePartyChoice pick), so the
// game checks it as usual: the menu opens on frame kOpenFrame of the command phase and the order is picked on frame
// kPickFrame; Z before then takes it back and the player picks by hand.
//
// An order is dropped when the moves finish and it was not queued (the window was left open on a menu), when it can
// no longer be given (the Pokémon fainted or was switched out, the move has no PP left or is disabled, the party
// member fainted or is the one out), when the side gets no menu next turn (locked into a move, recharging) and when
// the battle ends. The battle engine works the turn out ahead of what the screen shows, so while the turn plays out
// the window only goes by what has been shown: the party list's HP and status for the Pokémon out are the HUD's
// (sSideDisplayStates), and a faint or a forced switch-out the engine already knows about drops the order only when the next
// menu comes up (the fainted Pokémon's replacement menu takes the window's place), never before the turn shows it. Only for a single human trainer against the COM: with two humans the window would show one side's
// next order on the shared screen.
//
// The window is drawn with the battle HUD's own panels (copies of the side's command bar, move list, party list, and
// the single-move and party-member panels the game shows when a choice is highlighted), opening as AGENTS.md design
// principle 2 asks: the frame grows from its middle, then its contents come in.
#include <stddef.h>
#include <string.h>

#include "global.h"
#include "controller.h"
#include "audio_cue_dispatch.h"
#include "variables.h"
#include "fragments/battle_engine/fragment79.h"

#include "DiaulosPort.h"
#include "enhancements/order_queue.h"
#include "enhancements/enhancements.h"
#include "enhancements/battle_cards.h"

#include <hippodrome/order_queue.h>
#include <hippodrome/window_anim.h>


// Menu sounds (the legacy Audio_PlayCue ids the command menus use), played on the enhancements' own sequence player
// (Audio_PlayEnhancementMenuSound) so they never stop a move's sound
#define SFX_OPEN 2 // BattleSelection_EnterSubMenu: a menu opens
#define SFX_BACK 3 // BattleSelection_ReturnToMainMenu: back to the command bar

// The command phase frames on which a queued order is entered: the fight / Pokémon menu opens on kOpenFrame (the
// COM's own menu steps take at least 3 frames, BattleSelection_UpdateComDriver) and the order is picked on kPickFrame (Stadium Zero's
// 10 frames, as the spec asks). The frames before the pick are the time Z has to take the order back.
#define kOpenFrame 3
#define kPickFrame 10

// Battle phases (sBattlePhase, Battle_UpdatePhase)
#define PHASE_COMMAND 1    // the sides pick their actions
#define PHASE_RESOLVE 2    // the turn plays out (the engine thread runs the moves)
#define PHASE_TURN_START 3 // both picked: the turn begins

// sSideSelectionStates[side].rootMenuKind / .menuPhase values
#define KIND_COMMAND 1     // the command bar (A BATTLE, B POKéMON, S RUN)
#define KIND_FORCED_SWITCH 5 // the Pokémon fainted: pick a replacement
#define KIND_NO_CHOICE 12  // no menu: locked into a move, recharging, or waiting for the other side's replacement
#define SEL_DONE 11        // phase 11 and up: the side has picked

// Team block (sBattleTeams[side]) bytes
#define TEAM_CONTROLLERS 2 // 1: one controller drives the side
#define TEAM_BROUGHT 8     // party members brought
#define TEAM_ACTIVE 10     // the party slot that is out
#define TEAM_COM_LEVEL 0x49A // the COM's AI parameters; 0 for a human trainer
#define PARTY_ROW(team, i) ((team) + 0x18 + (i) * 0x58)
#define PARTY_HP(team, i) (*(u16*)(PARTY_ROW(team, i) + 0x26))
// Battle state (sBattleActiveMons[side]) bytes
#define MON_MOVE(st, i) ((st)[5 + (i)])
#define MON_PP(st, i) ((st)[9 + (i)] & 0x3F)
#define MON_DISABLED_MOVE(st) ((st)[0x25])

// Battle HUD panel kinds the window copies
// The side's info card: the 1P/COM plate (0), the name, level and HP box (1) and the portrait (2)
#define PANEL_PORTRAIT 2
#define PANEL_BATTLE 4   // A BATTLE
#define PANEL_POKEMON 5  // B POKéMON
#define PANEL_MOVES 9    // the four moves around the C buttons
#define PANEL_MOVE 10    // one move (value = its slot)
#define PANEL_PARTY 11   // the party, three brought
#define PANEL_PARTY6 12  // the party, more than three brought
#define PANEL_MEMBER 13  // one party member (value = its slot)
#define MAX_PANELS 3
// The queued order's bar: a frame of the side's colour holding the order's button and its move or Pokémon name
#define BAR_MARK 0x51 // unk_26[0] of the bar's panel (unk_26[1]: 1 when its contents show)
#define BAR_W 104
#define BAR_H 16
// The gap between the side's info card and the party list moved under it
#define PARTY_GAP 4

extern s32* Move_GetName(u8 move); // a move's name (game/src/638E0.c)
extern s32 Font_DrawString(u8* state, s32 x, s32 y, const char* text, s32 draw); // prints text (game/src/47580.c)

typedef struct OrderQueueSide {
    hu_order_queue q;
    hu_window_anim win;
    u8 shown;     // the hu_oq_state the window shows (it keeps showing it while it closes)
    s8 shownSlot; // and the order's slot, which the bar keeps showing while it closes (the queue resets q.slot)
    s8 queuedMon; // the party slot that was out when the order was queued
    u8 entered;   // the queued state of the order being entered (Move_Queued or Switch_Queued)
} OrderQueueSide;

static OrderQueueSide sSide[2];
static u8 sPrevPhase;
static s32 sTurnSeen; // a command phase came up in this battle (nothing to queue during the opening)
static BattlePanel sPanels[2 * MAX_PANELS];
static u8 sTextOpacity[2 * MAX_PANELS]; // each panel's text opacity this frame (Port_OrderQueueTextOpacity)
static s32 sPanelCount;

static s32 Log(void) {
    return PORT_GETENV_ONCE("PORT_ORDER_QUEUE_LOG") != NULL;
}

static void QueueLog(s32 s, const char* what) {
    if (Log()) {
        fprintf(stderr, "[order-queue] VI tick %llu side %d: %s (state %d slot %d, battle phase %d, menu phase %d)\n",
                (unsigned long long)Port_ViTick(), (int)s, what, (int)sSide[s].q.state, (int)sSide[s].q.slot, (int)sBattlePhase,
                (int)sSideSelectionStates[s].menuPhase);
    }
}

static s32 IsCom(s32 s) {
    return ((u8*)sBattleTeams[s])[TEAM_COM_LEVEL] != 0;
}

// One human trainer with one controller against the COM, in a battle the player plays (not a replay or the demo).
static s32 QueueAllowed(s32 s) {
    if (!Port_Enh_OrderQueueEnabled()) {
        return 0; // (the launcher's Enhancements setting)
    }
    if (sBattleContext == NULL || sBattleTeams[s] == NULL || sBattleTeams[!s] == NULL || sBattleActiveMons[s] == NULL) {
        return 0;
    }
    if (sBattleDemoMode[0] != 0 || ((u8*)sBattleContext)[0x9C2] == 2) {
        return 0; // a replay, or the title's demo battle
    }
    return !IsCom(s) && IsCom(!s) && ((u8*)sBattleTeams[s])[TEAM_CONTROLLERS] == 1;
}

static ControllerState* Pad(s32 s) {
    return (ControllerState*)sSideSelectionStates[s].inputs[0];
}

static s32 Brought(s32 s) {
    return ((u8*)sBattleTeams[s])[TEAM_BROUGHT];
}

// The party row the HUD shows for the side, -1 if none: the send-out last shown (battle_cards.c follows the
// BattleSnapshot's kind 4 changes). sBattleActivePartyMons[s] is not it across a switch: it already points at the incoming
// Pokémon while the HUD still shows the one leaving, so the window would give the incoming one the HUD's HP.
static s32 ShownRow(s32 s) {
    u8* team = (u8*)sBattleTeams[s];
    ptrdiff_t off;
    s32 shown = Port_EnhShownRow(s);
    if (shown >= 0) {
        return shown;
    }
    if (team == NULL || sBattleActivePartyMons[s] == NULL) {
        return -1;
    }
    off = ((u8*)sBattleActivePartyMons[s]) - PARTY_ROW(team, 0);
    if (off < 0 || off % 0x58 != 0 || off / 0x58 >= 6) {
        return -1;
    }
    return (s32)(off / 0x58);
}

static const BattleSnapshotDisplay* Shown(s32 s) {
    return &((const BattleSnapshotDisplay*)sSideDisplayStates)[s];
}

// A party member's HP as the screen shows it: the HUD's for the Pokémon out (rounded as the HUD rounds it, BattleUi_DrawHpBarWidget
// kind 1), the party's for the rest. The one the engine has already sent out ahead of the HUD (a switch: its party row
// already holds the turn's end-of-turn damage) keeps what the screen last showed of it (battle_cards.c).
static u16 ShownHp(s32 s, s32 row) {
    u16 hp;
    u8 status;
    if (row == ShownRow(s)) {
        f32 v = Shown(s)->value;
        return (v > 1.0f) ? (u16)v : (v > 0.0f) ? 1 : 0;
    }
    if (Port_EnhHeldPartyRow(s, row, &hp, &status)) {
        return hp;
    }
    return PARTY_HP(((u8*)sBattleTeams[s]), row);
}

// A move the fight menu's C button takes (BattleSelection_HandleMoveChoice): with no move left to use any C button picks Struggle.
static s32 MoveLegal(s32 s, s32 slot) {
    u8* st = (u8*)sBattleActiveMons[s];
    if (slot < 0 || slot > 3 || MON_MOVE(st, slot) == 0) {
        return 0;
    }
    if (!Battle_HasUsableMove((u8)s)) {
        return 1;
    }
    return MON_PP(st, slot) != 0 && MON_MOVE(st, slot) != MON_DISABLED_MOVE(st);
}

// A party member BattleSelection_HandlePartyChoice sends in. `at_menu`: the trapping checks, which only mean something
// when the command menu comes up (the battle sets and clears those flags while it plays the moves out).
static s32 SwitchLegal(s32 s, s32 slot, s32 at_menu) {
    u8* team = (u8*)sBattleTeams[s];
    if (slot < 0 || slot >= Brought(s)) {
        return 0;
    }
    if (at_menu ? (PARTY_HP(team, slot) == 0 || slot == team[TEAM_ACTIVE])
                : (ShownHp(s, slot) == 0 || slot == ShownRow(s))) {
        return 0; // fainted, or the one out (while the turn plays out: as the screen shows them)
    }
    if (at_menu && ((((u8*)sBattleActiveMons[!s])[0x11] & 0x80) || ((u8*)sBattleActiveMons[s])[0x1B] > 0 || !BattleSelection_IsAllowedPartnerSlot((u8)s, (u8)slot))) {
        return 0; // held by a trapping move or Mean Look
    }
    return 1;
}

static s32 OrderLegal(s32 s, s32 at_menu) {
    hu_order_queue* q = &sSide[s].q;
    u8* team = (u8*)sBattleTeams[s];
    // While the turn plays out the engine already knows whether the Pokémon out faints or is forced out (Roar,
    // Whirlwind): dropping the order then would tell the player before the turn shows it. Those are checked when the
    // next menu comes up.
    if (at_menu && PARTY_HP(team, team[TEAM_ACTIVE]) == 0) {
        return 0; // fainted: the next menu is the forced replacement
    }
    if (at_menu && sSide[s].queuedMon >= 0 && team[TEAM_ACTIVE] != sSide[s].queuedMon) {
        return 0; // another Pokémon is out now: the order was for the one before
    }
    if (q->state == HU_OQ_MOVE_QUEUED) {
        return MoveLegal(s, q->slot);
    }
    if (q->state == HU_OQ_SWITCH_QUEUED) {
        return SwitchLegal(s, q->slot, at_menu);
    }
    return 1;
}

static void Drop(s32 s, const char* why) {
    if (sSide[s].q.state != HU_OQ_HIDDEN || sSide[s].q.entering) {
        QueueLog(s, why);
    }
    hu_oq_cancel(&sSide[s].q);
    sSide[s].queuedMon = -1;
}

void Port_OrderQueueBattleBegin(void) {
    s32 s;
    for (s = 0; s < 2; s++) {
        hu_oq_init(&sSide[s].q, kOpenFrame, kPickFrame);
        hu_window_anim_init(&sSide[s].win, 6, 4);
        sSide[s].shown = HU_OQ_HIDDEN;
        sSide[s].shownSlot = -1;
        sSide[s].queuedMon = -1;
    }
    sPrevPhase = sBattlePhase;
    sTurnSeen = 0;
    sPanelCount = 0;
}

// The pick buttons of the side's party menu, by party slot.
static const u16 kParty3[3] = { BTN_CLEFT, BTN_CUP, BTN_CRIGHT };
static const u16 kParty6[6] = { BTN_B, BTN_CLEFT, BTN_CUP, BTN_A, BTN_CDOWN, BTN_CRIGHT };
// The fight menu's C buttons, by move slot (BattleSelection_HandleMoveInput)
static const u16 kMoveButton[4] = { BTN_CUP, BTN_CRIGHT, BTN_CDOWN, BTN_CLEFT };

// The queue's buttons while the turn plays out.
static void QueueInput(s32 s) {
    hu_order_queue* q = &sSide[s].q;
    ControllerState* pad = Pad(s);
    u16 p;
    s32 changed = 0, back = 0, i;

    if (pad == NULL || q->entering) {
        return;
    }
    p = pad->buttonsPressed;
    if (p & BTN_Z) {
        back = q->state != HU_OQ_HIDDEN;
        changed = hu_oq_z(q);
        if (q->state == HU_OQ_HIDDEN) {
            sSide[s].queuedMon = -1;
        }
    } else if (q->state == HU_OQ_MOVE_SELECT) {
        for (i = 0; i < 4; i++) {
            if ((p & kMoveButton[i]) && MoveLegal(s, i)) {
                changed = hu_oq_pick(q, i);
                break;
            }
        }
        if (!changed && (p & BTN_L)) {
            back = changed = hu_oq_l(q);
        }
    } else if (q->state == HU_OQ_SWITCH_SELECT) {
        s32 three = Brought(s) < 4;
        for (i = 0; i < (three ? 3 : 6); i++) {
            if ((p & (three ? kParty3[i] : kParty6[i])) && SwitchLegal(s, i, 0)) {
                changed = hu_oq_pick(q, i);
                break;
            }
        }
        if (!changed && (p & BTN_L)) {
            back = changed = hu_oq_l(q);
        }
    } else if (p & BTN_A) {
        changed = hu_oq_a(q);
    } else if (p & BTN_B) {
        changed = hu_oq_b(q);
    } else if (p & BTN_L) {
        back = changed = hu_oq_l(q);
    }
    if (hu_oq_queued(q)) {
        sSide[s].queuedMon = (s8)((u8*)sBattleTeams[s])[TEAM_ACTIVE];
    }
    if (changed) {
        Audio_PlayEnhancementMenuSound(back ? SFX_BACK : SFX_OPEN);
        QueueLog(s, "menu");
    }
    if (hu_oq_queued(q) && !OrderLegal(s, 0)) {
        Drop(s, "became illegal: dropped");
    }
}

// The side's command phase starts (the battle phase turned to PHASE_COMMAND).
static void CommandPhaseBegins(s32 s) {
    hu_order_queue* q = &sSide[s].q;
    u8 kind = sSideSelectionStates[s].rootMenuKind;
    u8 other = sSideSelectionStates[!s].rootMenuKind;

    if (kind == KIND_NO_CHOICE && other == KIND_FORCED_SWITCH) {
        return; // the COM sends in a replacement: no menu for this side yet, the turn is not over
    }
    hu_window_anim_reset(&sSide[s].win); // the real menu comes up where the window was
    if (kind != KIND_COMMAND) {
        Drop(s, kind == KIND_FORCED_SWITCH ? "fainted: dropped" : "no command menu this turn: dropped");
        return;
    }
    if (hu_oq_queued(q) && !OrderLegal(s, 1)) {
        Drop(s, "illegal at the command menu: dropped");
        return;
    }
    if (!hu_oq_queued(q) && q->state != HU_OQ_HIDDEN) {
        QueueLog(s, "not queued at the command menu: dropped");
    }
    sSide[s].entered = q->state;
    hu_oq_resolution_end(q);
    if (q->entering) {
        QueueLog(s, "entering");
    } else {
        sSide[s].queuedMon = -1;
    }
}

// Z while a queued order is being entered (the command menu is coming up, or it is up and the order not picked yet)
// takes it back: the player picks by hand.
static s32 TakeBack(s32 s) {
    ControllerState* pad = Pad(s);
    if (!sSide[s].q.entering || pad == NULL || !(pad->buttonsPressed & BTN_Z)) {
        return 0;
    }
    hu_oq_z(&sSide[s].q);
    sSide[s].queuedMon = -1;
    Audio_PlayEnhancementMenuSound(SFX_BACK);
    QueueLog(s, "Z: taken back");
    return 1;
}

void Port_OrderQueueCommandFrame(u8 side) {
    s32 s = side & 1;
    hu_order_queue* q = &sSide[s].q;
    u8 phase;
    hu_oq_action act;

    if (!q->entering || !QueueAllowed(s)) {
        return;
    }
    if (TakeBack(s)) {
        return;
    }
    act = hu_oq_command_frame(q);
    phase = sSideSelectionStates[s].menuPhase;
    switch (act) {
        case HU_OQ_OPEN_FIGHT:
        case HU_OQ_OPEN_SWITCH: {
            u8 want = (act == HU_OQ_OPEN_FIGHT) ? 2 : 5; // BattleSelection_HandleMainMenuInput: A opens phase 2, B phase 5
            if (phase == KIND_COMMAND) {
                BattleSelection_EnterSubMenu((u8)s, want); // what A / B on the command bar do
            } else if (phase < want || phase > want + 2) {
                Drop(s, "the player opened another menu: dropped");
            }
            break;
        }
        case HU_OQ_PICK: {
            s32 slot = q->slot;
            sSide[s].queuedMon = -1;
            if (phase >= SEL_DONE) {
                break; // the player picked by hand
            }
            if (sSide[s].entered == HU_OQ_MOVE_QUEUED && phase >= 2 && phase <= 4 && MoveLegal(s, slot)) {
                BattleSelection_HandleMoveChoice((u8)s, (u8)slot); // the move's C button (BattleSelection_HandleMoveInput)
                QueueLog(s, "picked the move");
            } else if (sSide[s].entered == HU_OQ_SWITCH_QUEUED && phase >= 5 && phase <= 7 && SwitchLegal(s, slot, 1)) {
                BattleSelection_HandlePartyChoice((u8)s, (u8)slot); // the party member's button
                QueueLog(s, "picked the party member");
            } else {
                QueueLog(s, "the menu could not take it: dropped");
            }
            break;
        }
        default:
            break;
    }
}

s32 Port_OrderQueueMenu(s32 side) {
    const OrderQueueSide* s = &sSide[side & 1];
    if (!QueueAllowed(side & 1)) {
        return PORT_QUEUE_MENU_NONE;
    }
    if (s->q.entering) {
        return s->entered == HU_OQ_MOVE_QUEUED ? PORT_QUEUE_MENU_MOVES : PORT_QUEUE_MENU_PARTY;
    }
    return s->q.state == HU_OQ_MOVE_SELECT ? PORT_QUEUE_MENU_MOVES
         : s->q.state == HU_OQ_SWITCH_SELECT ? PORT_QUEUE_MENU_PARTY
                                             : PORT_QUEUE_MENU_NONE;
}

// ---- the window ----

static BattlePanel* AddPanel(u8 kind, s32 s, u8 part, s32 value) {
    BattlePanel* p = &sPanels[sPanelCount++];
    memset(p, 0, sizeof(*p));
    p->kind = kind;
    p->unk_01 = (u8)s;
    p->unk_02 = part;
    p->value = value;
    BattleUi_InitWidgetLayout(p, 0);             // the panel's place, as the game lays it out for this side
    BattleUi_UpdateElementColor(p, 0); // and its colours (the side's controller colour)
    p->flags = 0;
    p->unk_09 = 0;
    return p;
}

// The queued order's bar, where the command bar's A BATTLE button sits: a single-move panel's frame (its contents
// hidden), with the order drawn in by Port_OrderQueueDrawIcon / Port_OrderQueueDrawText.
static void AddBar(s32 s) {
    BattlePanel* at = AddPanel(PANEL_BATTLE, s, 0, 0);
    s16 x = at->x, y = at->y;
    BattlePanel* p;
    sPanelCount--;
    p = AddPanel(PANEL_MOVE, s, 0, 0);
    p->x = x;
    p->y = y;
    p->width = BAR_W;
    p->height = BAR_H;
    p->flags = 2;
    p->unk_26[0] = BAR_MARK;
    p->unk_26[1] = 1;
}

// The party list, under the side's own info card at 4:3. The game opens it at the top of the screen, where the other
// side's card is hidden during the command phase; during the turn that card is up and, at 4:3, the list covered it.
// In a widescreen picture the two sides' panels are anchored to opposite screen edges, so there is room: the list
// keeps the game's place beside the card (bike, 2026-12-12). At 4:3 the list goes
// under the side's card as the HUD shows it now (the live panels sBattleHudWidgets: during the turn the 1P plate and the
// portrait are hidden and the card sits higher than its command-phase place) and lines up with the card's outer
// edge, so in a widescreen picture it keeps to the card's screen edge (BattleHud_AnchorFor anchors both by side).
static void AddPartyList(s32 s) {
    BattlePanel* p = AddPanel(Brought(s) < 4 ? PANEL_PARTY : PANEL_PARTY6, s, 0, 0);
    s32 left = 0x7FFF, right = -0x7FFF, below = -0x7FFF;
    s32 i;
    if (Port_WideMarginN64Exact() > 0.0f) {
        return;
    }
    for (i = 0; i < (s32)(sizeof(sBattleHudWidgets) / sizeof(sBattleHudWidgets[0])); i++) {
        const BattlePanel* c = &sBattleHudWidgets[i];
        if (c->unk_01 == s && c->kind <= PANEL_PORTRAIT && !(c->flags & 1) && c->width > 0) {
            left = c->x < left ? c->x : left;
            right = c->x + c->width > right ? c->x + c->width : right;
            below = c->y + c->height > below ? c->y + c->height : below;
        }
    }
    if (below == -0x7FFF) {
        return; // no card up: the list stays where the game puts it
    }
    p->x = s == 0 ? left : right - p->width;
    p->y = below + PARTY_GAP;
    p->unk_12 = p->x; // the rows' origin (BattleUi_InitSmallRosterLayout / BattleUi_InitFullRosterLayout copy the panel's place)
    p->unk_14 = p->y;
}

static s32 Framed(u8 kind) {
    return kind >= PANEL_MOVE && kind <= PANEL_MEMBER;
}

// Opening: framed panels grow from their middle with their contents hidden (flag 2, which every content pass
// checks), then the contents come in; the button bar and the move cross have no frame and fade in instead.
static void Animate(BattlePanel* p, const hu_window_anim* w) {
    f32 size = hu_window_anim_size(w);
    f32 fill = hu_window_anim_fill(w);
    u8* text = &sTextOpacity[p - sPanels];
    *text = 255;
    if (Framed(p->kind)) {
        // The lists' text fades as they fill and empty; the queued order's bar's button and name come in and go at
        // once (that looked better than fading them).
        if (p->unk_26[0] != BAR_MARK) {
            *text = (u8)(255.0f * fill);
        }
        if (fill <= 0.0f) {
            s16 W = (s16)(p->width * size), H = (s16)(p->height * size);
            p->flags |= 2;
            p->unk_26[1] = 0;
            p->x += (p->width - W) / 2;
            p->y += (p->height - H) / 2;
            p->width = W;
            p->height = H;
        }
    } else {
        p->a = (u8)(p->a * (size + fill) / 2.0f);
        *text = (u8)(255.0f * (size + fill) / 2.0f); // the button bar's labels fade with their buttons
    }
}

static void BuildPanels(s32 s) {
    OrderQueueSide* side = &sSide[s];
    s32 first = sPanelCount;
    s32 i;
    switch (side->shown) {
        case HU_OQ_SHOWING:
            AddPanel(PANEL_BATTLE, s, 0, 0);
            AddPanel(PANEL_POKEMON, s, 0, 0);
            break;
        case HU_OQ_MOVE_SELECT: // the fight menu's move list (BattleSelection_ShowMoveOverlay: R held), without its D-pad hint
            AddPanel(PANEL_MOVES, s, 0, 0);
            break;
        case HU_OQ_SWITCH_SELECT: // the Pokémon menu's party list (BattleSelection_ShowRosterOverlay), no hint
            AddPartyList(s);
            break;
        case HU_OQ_MOVE_QUEUED:
        case HU_OQ_SWITCH_QUEUED:
            AddBar(s);
            break;
        default:
            break;
    }
    for (i = first; i < sPanelCount; i++) {
        Animate(&sPanels[i], &side->win);
    }
}

void Port_OrderQueueFrame(void) {
    u8 phase = sBattlePhase;
    s32 s;

    sPanelCount = 0;
    for (s = 0; s < 2; s++) {
        OrderQueueSide* side = &sSide[s];
        s32 resolving;
        if (!QueueAllowed(s)) {
            continue;
        }
        if (phase == PHASE_COMMAND && sPrevPhase != PHASE_COMMAND) {
            sTurnSeen = 1;
            CommandPhaseBegins(s);
        }
        TakeBack(s); // also while the menu slides in, before the battle reads the side's input
        if (side->q.entering && phase != PHASE_COMMAND) {
            Drop(s, "the command menu went before the order was entered: dropped");
        }
        resolving = sTurnSeen && (phase == PHASE_RESOLVE || phase == PHASE_TURN_START ||
                                  (phase == PHASE_COMMAND && sSideSelectionStates[s].rootMenuKind == KIND_NO_CHOICE &&
                                   sSideSelectionStates[!s].rootMenuKind == KIND_FORCED_SWITCH));
        if (resolving) {
            QueueInput(s);
        }
        if (hu_oq_visible(&side->q) && resolving) {
            side->shown = side->q.state;
            side->shownSlot = side->q.slot;
            hu_window_anim_set(&side->win, 1);
        } else {
            hu_window_anim_set(&side->win, 0);
        }
        hu_window_anim_tick(&side->win);
        if (hu_window_anim_visible(&side->win)) {
            BuildPanels(s);
        }
    }
    sPrevPhase = phase;
}

static s32 IsBar(const u8* panel, s32* s) {
    const BattlePanel* p = (const BattlePanel*)panel;
    if (p < sPanels || p >= sPanels + sPanelCount || p->unk_26[0] != BAR_MARK || !p->unk_26[1]) {
        return 0;
    }
    *s = p->unk_01 & 1;
    return 1;
}

// The order's button, as the move list (BattleUi_DrawButtonIconsWidget, kind 9) and the party list (BattleUi_DrawMonDetailButtonIcon) draw theirs.
void Port_OrderQueueDrawIcon(u8* panel) {
    static const u8 kMoveIcon[4] = { 5, 4, 2, 3 };      // C-Up, C-Right, C-Down, C-Left
    static const u8 kParty3Icon[3] = { 3, 5, 4 };       // C-Left, C-Up, C-Right
    static const u8 kParty6Icon[6] = { 1, 3, 5, 0, 2, 4 }; // B, C-Left, C-Up, A, C-Down, C-Right
    const BattlePanel* p = (const BattlePanel*)panel;
    s32 s, slot;
    const u8* rgb = sCButtonIconRgb;
    u8 icon;
    if (!IsBar(panel, &s)) {
        return;
    }
    slot = sSide[s].shownSlot < 0 ? 0 : sSide[s].shownSlot;
    if (sSide[s].shown == HU_OQ_MOVE_QUEUED) {
        icon = kMoveIcon[slot & 3];
    } else if (Brought(s) < 4) {
        icon = kParty3Icon[slot % 3];
    } else {
        icon = kParty6Icon[slot % 6];
        rgb = (icon == 1) ? D_84186F6C : (icon == 0) ? sAButtonHighlightRgb : sCButtonIconRgb;
    }
    BattleUi_SetPrimColor(rgb[0], rgb[1], rgb[2], 0xFF);
    BattleUi_DrawControllerButtonIcon((s16)(p->x + 3), (s16)(p->y + 1), icon);
    BattleUi_SetPrimColor(0xFF, 0xFF, 0xFF, 0xFF);
}

// The order's name: the move's (as the single-move panel prints it, BattleUi_DrawMoveDetailText), or the party member's nickname.
void Port_OrderQueueDrawText(u8* panel) {
    const BattlePanel* p = (const BattlePanel*)panel;
    s32 s, slot;
    if (!IsBar(panel, &s)) {
        return;
    }
    slot = sSide[s].shownSlot < 0 ? 0 : sSide[s].shownSlot;
    if (sSide[s].shown == HU_OQ_MOVE_QUEUED) {
        u8 move = MON_MOVE(((u8*)sBattleActiveMons[s]), slot & 3);
        Font_DrawString(sBattleHudFontHandle, p->x + 22, p->y + 2, (const char*)Move_GetName(move), 1);
    } else {
        u8* row = PARTY_ROW(((u8*)sBattleTeams[s]), slot);
        Font_DrawString(sBattleHudFontHandle, p->x + 22, p->y + 2, (const char*)(row + 0x34), 1); // its nickname (BattleUi_DrawMonDetailText)
    }
}

u8 Port_OrderQueueTextOpacity(const u8* panel) {
    const BattlePanel* p = (const BattlePanel*)panel;
    return (p >= sPanels && p < sPanels + sPanelCount) ? sTextOpacity[p - sPanels] : 255;
}

// The party lists in the window show the Pokémon out with the HUD's HP and status, not the engine's, which is already
// at the end of the turn (BattleUi_DrawHpBarWidget's HP bars, BattleUi_DrawStatusBadgeWidget's status icons, BattlePanel_DrawPartyLevelHpColumns /
// _Grid's numbers). Other panels, and other party members, keep the value they pass.
static s32 OwnPanel(const u8* panel) {
    const BattlePanel* p = (const BattlePanel*)panel;
    return p >= sPanels && p < sPanels + sPanelCount;
}

u16 Port_OrderQueuePartyHp(const u8* panel, s32 row, u16 hp) {
    s32 s;
    u16 held;
    u8 heldStatus;
    if (!OwnPanel(panel)) {
        return hp;
    }
    s = ((const BattlePanel*)panel)->unk_01 & 1;
    return (row == ShownRow(s) || Port_EnhHeldPartyRow(s, row, &held, &heldStatus)) ? ShownHp(s, row) : hp;
}

u8 Port_OrderQueuePartyStatus(const u8* panel, s32 row, u8 status) {
    s32 s;
    u16 held;
    u8 heldStatus;
    if (!OwnPanel(panel)) {
        return status;
    }
    s = ((const BattlePanel*)panel)->unk_01 & 1;
    if (row == ShownRow(s)) {
        return (u8)Shown(s)->status;
    }
    return Port_EnhHeldPartyRow(s, row, &held, &heldStatus) ? heldStatus : status;
}

u8* Port_OrderQueuePanels(s32* count) {
    *count = sPanelCount;
    return (u8*)sPanels;
}
