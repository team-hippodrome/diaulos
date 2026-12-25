#!/usr/bin/env python3 -I
"""Proves that five functions never run.

Usage: ROM=/path/to/baserom.z64 python3 -I gbtower_sched_dead.py

A. func_815067CC, func_81506894 (GB Tower, Japanese Gold/Silver patch): their only call site needs a cartridge header with
   destination code 0. GB Tower starts only from the Transfer Pak select screen, which lets the player pick a controller only
   if the game identified its cartridge at least once, and GbSave_IdentifyFormat rejects destination code 0. The port
   presents one fixed ROM image per controller, so the emulator reads the same header.
B. GbTower_Spin (PORT helper of the busy waits for the Transfer Pak thread): the thread has priority 0x50, its caller 15, and
   nothing in a request blocks, so a request is finished when osSendMesg returns and every wait condition is already false.
C. Sched_TryYieldActiveTask, Sched_RequestTaskYield: in the lockstep clock (the only mode unless PORT_REALTIME is set) a
   retrace is posted only when no task is queued or in flight and every game thread is blocked, so the scheduler has handled
   the completion of every task it started: gSched.running is NULL at every retrace.
   NOT covered: PORT_REALTIME=1 (developer switch, free-running retrace thread), where a retrace can overtake a completion.
"""
import os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proof_lib as P

ok = P.Check()
src = P.Src()

GB = "game/src/fragments/gb_tower_emulator/"
EMU = GB + "gb_tower_emulator_15877C0.c"
OSDEV = "src/port/os_devices.cpp"
OSTHR = "src/port/os_thread.cpp"
PAK = "src/port/transfer_pak.cpp"


def squash(t):
    return re.sub(r"\s+", " ", t).strip()


TEXT = {rel: "\n".join(lines) for rel, lines in src.files.items()}
FLAT = {rel: squash(t) for rel, t in TEXT.items()}


def has(rel, snippet, msg, count=1):
    n = FLAT[rel].count(squash(snippet))
    ok(n == count, "%s (%s: found %d, expected %d)" % (msg, rel, n, count))


def matches(rx, rels=None):
    """[(file, enclosing function, stripped line)]"""
    r = re.compile(rx)
    return [(rel, src.func_at(rel, i), l.strip()) for rel, lines in src.files.items()
            if rels is None or rel in rels for i, l in enumerate(lines) if r.search(l)]


def body(name):
    """(file, text of the braces) of a function defined in game/src"""
    rx = re.compile(r"^(?!extern)[A-Za-z_][\w\s\*]*?\b%s\s*\([^;{]*\)\s*\{" % re.escape(name), re.M)
    for rel, t in TEXT.items():
        if not rel.startswith("game/src"):
            continue
        m = rx.search(t)
        if m:
            i, depth = m.end(), 1
            while depth:
                depth += {"{": 1, "}": -1}.get(t[i], 0)
                i += 1
            return rel, t[m.end() - 1:i]
    return None


def users(name):
    return sorted({(r[0], r[3]) for r in src.uses(name) if not r[0].endswith(".h")})


print("0. no ROM word names the functions")
for fn in ("func_815067CC", "func_81506894", "Sched_TryYieldActiveTask", "Sched_RequestTaskYield"):
    ok(P.rom_hits(fn) == 0, "no 32-bit word of the ROM or its Yay0 blobs is the address of " + fn)

print("A. Japanese Gold/Silver patch")
for fn in ("func_815067CC", "func_81506894"):
    ok(users(fn) == [(EMU, "func_81506D9C")], "%s is called only by the frame function" % fn)
has(EMU, "if (((emu->unk_5D45 == 5) || (emu->unk_5D45 == 6)) && (emu->cartridgeId.country_code == 0) && "
         "(emu->cartridgeId.version < 2) && (func_815067CC(emu) == 0) &&", "both calls need country_code == 0")
# who fills cartridgeId
w = [m for m in matches(r"(&\s*emu->cartridgeId\b(?!\.)|cartridgeId(\.\w+(\[[^\]]*\])?)?\s*=(?!=))")]
ok(sorted(x[2] for x in w) == sorted([
    "bzero(&emu->cartridgeId, sizeof(emu->cartridgeId));",
    "if (osGbpakReadId(&emu->pfs, &emu->cartridgeId, &emu->status) != 0) {",
    "ret = bcmp(&emu->cartridgeId, &emu->gbpakId, sizeof(emu->cartridgeId));"]),
   "cartridgeId: zeroed, read with osGbpakReadId, compared; never assigned (%d lines)" % len(w))
has(PAK, "const uint8_t* h = &c->rom[0x100];", "the port reads the header from the cartridge image")
has(PAK, "id->country_code = h[0x4A];", "country code = header byte 0x14A, not filled in by the port")
has(PAK, "if (c->cartOut) { return CartSlotStatus(*c, status); }", "a pulled cartridge leaves the ID unread", 2)
has(PAK, "if (c.cartOut) { *status = 0; return PFS_ERR_NO_GBCART; }", "and that is an error, so the read is retried")
has(PAK, "if (gLoaded) { return; } gLoaded = true;", "cartridge images are loaded once")
ok([m[2] for m in matches(r"\bgLoaded\s*=(?!=)", [PAK])] == ["bool gLoaded = false;", "gLoaded = true;"], "gLoaded is never cleared")
ok(all(m[1] in ("LoadCarts", "PatchRegion") for m in matches(r"\bc\.rom\s*(=(?!=)|\.resize|\.clear|\.assign)|memset\(&rom|memcpy\(&rom", [PAK])),
   "the image changes only while it is loaded")
# what identification accepts
has("game/src/585D0.c", "if (func_80057294(arg0 & 0xFF, &id, &status) == 0 && id.company_code == 0x3031 && id.country_code != 0) {",
    "GbSave_IdentifyFormat returns 0 for destination code 0")
has("game/src/56F90.c", "return osGbpakReadId(&gGbPakPfs[arg0], arg1, arg2);", "it reads the same image")
# the port states
state_w = matches(r"(->|gGbSavePorts\[[^\]]*\]\.)state\s*=(?!=)", ["game/src/585D0.c"])
ok(sorted((m[1], m[2]) for m in state_w) == sorted([
    ("GbSave_ResetPortCache", "record->state = 1;"), ("func_8005AD58", "record->state = result;"),
    ("func_8005AEA0", "entry->state = 2;"), ("GbSave_ResetPortState", "gGbSavePorts[port].state = 2;")]),
   "port state is written as 1, 2 (not selectable) or by func_8005AD58")
ok({u[1] for u in users("func_8005AD58")} == {"GbTower_StartPortSession", "func_8005AEA0"}, "func_8005AD58 has two callers")
has("game/src/585D0.c", "entry->version = GbSave_IdentifyFormat(i); if (entry->version) { D_80128748 |= 1 << i;",
    "one calls it only for an identified cartridge, and only there is a D_80128748 bit set")
ok(len(matches(r"D_80128748\s*(\|=|\^=|\+=)")) == 1 and
   all(m[2] == "D_80128748 = 0;" for m in matches(r"\bD_80128748\s*=(?!=)")), "no other statement sets a bit of D_80128748")
has("game/src/585D0.c", "void GbTower_StartPortSession(s32 arg0) { u8 flag; if (D_80128748 & (1 << arg0)) {",
    "the other runs under that bit")
has("game/src/585D0.c", "u8 func_8005D8CC(s32 index) { return gGbSavePorts[index].state; }", "func_8005D8CC is the state")
# the select screen
has("game/src/66B50.c", "sp30.flags = 0x826E0400;", "GB Tower's select screen flags")
ok(0x826E0400 & 0x200000FF == 0, "flags: none of the low 8 tests, no 0x20000000 (skip) mode")
F11 = "game/src/fragments/menu_widget_library/fragment11_D9DE0.c"
has(F11, "status = func_8005D8CC(arg0); if ((status == 1) || (status == 4)) { return 2; }", "states 1 and 4 are refused")
has(F11, "if (new_var == 2) { return 3; }", "state 2 is refused")
F10 = "game/src/fragments/transfer_pak_select/fragment10_D5250.c"
has(F10, "arg0[0x18 + i] = func_81603404(i, flags);", "the screen's per-controller flag")
has(F10, "} else if ((*(u8 (*)[4])(arg0 + 0x18))[*(s32 *)(arg0 + 0x10)] == 0) {", "A picks a controller only if its flag is 0")
# the only way in
ok(users("func_80050994") == [("game/src/66B50.c", "func_80065F50")], "GB Tower is started only by func_80065F50")
ok(users("func_80065F50") == [("game/src/65820.c", "Game_Thread")], "which only Game_Thread state 4 runs (boot scene state:4 too)")
ok(users("func_81503F90") == [(EMU, "func_81509440")], "the emulator is set up only from its own thread")
has("game/src/66B50.c", "s0 = Fragment_LoadAndCall((((u32)D_82800000 & 0x0FF00000) >> 20) - 0x10, fragment10_ROM_START, fragment11_ROM_START, 0, &sp30);",
    "the controller comes from the select screen")
has("game/src/66B50.c", "if (s0 >= 0 && s0 < 4) { func_80064C94(s0);", "and only a chosen one starts the Tower")
# the state is 0 (selectable) only before the boot identification: that runs in the N64 logo, before any state or boot scene
has("game/src/fragments/n64_logo/fragment15_code.c", "D_83F00400 = osGetTime(); func_80064F54();", "the N64 logo identifies the cartridges")
has("game/src/65E20.c", "Game_SetState(1); Port_BootSceneApply();", "a boot scene is applied after the logos")
ok(not [r for n in ("gGbSavePorts", "D_80128748", "func_80065F50", "func_80050994", "func_8005AD58")
        for r in src.uses(n) if r[0].startswith("src/port")], "no host code touches the port states or starts the Tower")

print("B. GbTower_Spin")
spin = [r for r in src.uses("GbTower_Spin")]
ok({r[0] for r in spin} == {EMU} and len(spin) == 8, "8 call sites, all in the emulator file")
ok(all(re.match(r"(if .*)?while \(.*(unk_5D48|D_8152FC58).*\) \{ GbTower_Spin\(\); \}$", r[2]) for r in spin), "each is the body of a wait")
has("game/src/4F800.c", "osCreateThread(&gGbEmuClient->thread, 8, GbTower_EmuThread, NULL, gGbEmuClient->stack + sizeof(gGbEmuClient->stack), 15);",
    "the emulator thread has priority 15")
has(EMU, "func_81503F90(osTvType, func_80064C88(), 5, 0x50, &D_800CE100, client->partyIcons);", "the Transfer Pak thread gets 0x50")
has(EMU, "osCreateThread(&D_8152EA78, thread_id, func_815012FC, NULL, D_8152EC28 + sizeof(D_8152EC28), thread_priority); osStartThread(&D_8152EA78);",
    "it is started at once (and blocks on its queue)")
has(OSTHR, "PushLocked(mq, msg, false); if (tlsSelf != nullptr) { WaitForToken(lk, tlsSelf);", "a send reschedules", 1)
has(OSTHR, "if (!force || best == nullptr || best->pri <= gCurrent->pri) { return; }", "a higher priority thread takes over")
has(OSTHR, "Reschedule(true); while (gCurrent != me && !gShuttingDown) {", "and the sender waits")
ok(not [m for m in matches(r"\bosSetThreadPri\(") if m[0].startswith("game/src") and "NULL, 0" not in m[2] and m[0].endswith(".c")],
   "no priority is changed (but main's drop to 0)")
# nothing on the Transfer Pak thread blocks
BLOCK = {"osRecvMesg", "osSendMesg", "osJamMesg", "osSetTimer", "osYieldThread", "osStopThread", "osSetThreadPri",
         "osStartThread", "Port_SpinWait", "Port_GbIoSpin", "GbTower_Spin", "func_81503EA8"}
KEYWORD = {"if", "for", "while", "switch", "sizeof", "return", "do"}
seen, todo, hit, external = set(), ["func_815012FC"], [], set()
while todo:
    fn = todo.pop()
    if fn in seen:
        continue
    seen.add(fn)
    b = body(fn)
    if b is None:
        external.add(fn)
        continue
    for c in re.findall(r"\b([A-Za-z_]\w*)\s*\(", b[1]):
        if c in KEYWORD:
            continue
        if c in BLOCK:
            hit.append((fn, c))
        else:
            todo.append(c)
ok(hit == [("func_815012FC", "osRecvMesg")], "the only blocking call below func_815012FC is its own queue read: %s" % hit)
allowed = {"osGbpakInit", "osGbpakPower", "osGbpakGetStatus", "osGbpakReadWrite", "osGbpakReadId", "osGbpakCheckConnector",
           "osDestroyThread", "bzero", "bcopy", "bcmp", "_bzero", "_bcopy", "_bcmp", "memcpy", "memset", "memcmp",
           "osGetCount", "osDpGetCounters", "osWritebackDCacheAll"}  # (the last three return at once in the port)
ok(external <= allowed, "its callees outside game/src are cartridge and memory calls: %s" % sorted(external))
ok(not re.search(r"\b(%s|port_osRecvMesg|port_osSendMesg)\s*\(" % "|".join(BLOCK), TEXT[PAK]), "the host Transfer Pak never blocks a game thread")
# the flags the waits test
w = matches(r"\bunk_5D48\s*=(?!=)")
ok(all(m[1] == "func_815012FC" for m in w) and sorted(m[2] for m in w) == ["emu->unk_5D48 = 0;", "emu->unk_5D48 = 0;", "emu->unk_5D48 = 1;"],
   "unk_5D48 is written by the thread alone")
tb = squash(body("func_815012FC")[1])
ok("emu->unk_5D47 = 0; emu->unk_5D48 = 0; continue;" in tb and "} while (0); emu->unk_5D48 = 0; } }" in tb and
   tb.count("continue;") == 1 and "return" not in tb, "and is 0 again before the next queue read")
ok([m[1] for m in matches(r"\bD_8152FC58\s*=(?!=)")] == ["func_815012FC", "func_815012FC", "func_81503F90"], "D_8152FC58 writers")
ok("if (emu == NULL) { D_8152FC58 = 0; osDestroyThread(NULL); }" in tb, "the thread clears it when it gets NULL")
# the one wait that also tests unk_5D47: the thread leaves a request pending only in its states 8-11 (failed cartridge write)
ok(all(m[1] == "func_815012FC" for m in matches(r"\bunk_5D49\s*=(?!=)")), "unk_5D49 is written by the thread alone")
ok("emu->unk_5D49 = 8; goto retry;" in tb and tb.count("unk_5D49 = 8;") == 1, "state 8 is entered in one place (request 5)")
w5 = matches(r"\bunk_5D47\s*=\s*5\b")
ok([m[1] for m in w5] == ["func_81506D9C"], "request 5 is sent from one place")
fb = squash(body("func_81506D9C")[1])
a, b_, c = fb.find("case 0: if (emu->unk_5D48 == 0) {"), fb.find("emu->unk_5D47 = 5;"), fb.find("case 2: start_transfer:")
ok(0 <= a < b_ < c, "namely the running game (D_8152FC54 case 0)")
ok("D_8152FC54 =" not in fb[fb.find("switch (D_8152FC54) {"):c].replace("D_8152FC54 ==", ""), "which never goes back to a loading step")
w = matches(r"\bD_8152FC54\s*=(?!=)", [EMU])
ok(sorted((m[1], m[2].split("=")[1].strip(" ;")) for m in w) == sorted(
    [("func_81503F90", v) for v in "1115"] + [("func_81506D9C", v) for v in "34060"]), "D_8152FC54 assignments as expected")
ab = squash(body("func_815049AC")[1])
ok(all("case %d: D_8152FC82 = %s; break;" % p in ab for p in ((8, "0x13"), (9, "0x14"), (10, "0x15"), (11, "0x16"))),
   "in states 8-11 the pause menu state is forced to an error screen")
i, j = fb.find("func_815049AC(emu);"), fb.find("if (D_8152FC82 == 0x11) { goto shutdown; }")
ok(0 <= i < j and "osSendMesg" not in fb[i:j], "every frame, before the quit test (0x11)")
ok([m[2] for m in matches(r"\bunk_5499\s*=(?!=)")] == ["emu->unk_5499 = 0;"], "unk_5499 (the other running-game exit) is never set")
ok("if (emu->unk_5D4A == 0) { D_8152EA74 = 1; goto shutdown; }" in fb, "the last exit has unk_5D4A == 0 and skips that wait")

print("C. task yield")
ok(users("Sched_TryYieldActiveTask") == [("game/src/57C0.c", "func_800051B0")], "TryYield: only the retrace handler")
ok(users("Sched_RequestTaskYield") == [("game/src/57C0.c", "Sched_TryYieldActiveTask")], "RequestYield: only TryYield")
S = "game/src/57C0.c"
has(S, "if (gSched.audioTask != NULL) { if (gSched.running == 0) { gSched.running = Sched_TryStartTask(gSched.audioTask); } else { Sched_TryYieldActiveTask(); }",
    "and only while a task is running")
w = matches(r"\bgSched\.running\s*=(?!=)")
ok({m[1] for m in w} == {"Sched_StartPendingTask", "func_800051B0", "Sched_HandleRspEvent", "Thread3_CreateThread"}
   and all("Sched_TryStartTask(" in m[2] or m[2] == "gSched.running = 0;" for m in w), "running is 0 or a task just started")
ok(users("osSpTaskStartGo") == [(S, "func_80004C14")], "tasks start in one function")
ok(sorted(m[1] for m in matches(r"->state = 2;", [S])) == ["Sched_RequestTaskYield"], "state 2 (yielded) comes only from the yield")
has(S, "gSched.running = 0; if (tmp) {", "a completion clears running")
# the scheduler's queue
refs = [r for r in src.refs("D_800CDA10") if r[0].endswith(".c")]
ok({r[0] for r in refs} == {S}, "only the scheduler file names its queue")
ok(len([r for r in refs if "osSendMesg" in r[2]]) == 2 and {r[3] for r in refs if "osSendMesg" in r[2]} == {"Sched_SubmitTask"},
   "game code sends it only 'start a graphics task' (0x67), from Sched_SubmitTask")
has(S, "osCreateMesgQueue(&D_800CDA10, sSchedMsgs, 0x10);", "16 slots")
has(S, "osCreateThread((OSThread *)D_800CD020, 3, func_800053D4, NULL, &D_800CD9D0, 0x64);", "the scheduler has priority 100")
pr = []
for rel in TEXT:
    if rel.startswith("game/src") and rel.endswith(".c"):
        for _, a_ in P.call_args(src.files[rel], "osCreateThread"):
            if len(a_) == 6 and not a_[0].startswith("OSThread"):
                pr.append((rel.split("/")[-1], a_[5]))
expect = sorted([("4F800.c", "17"), ("4F800.c", "15"), ("62E0.c", "0x1E"), ("9E00.c", "0x80"), ("57C0.c", "0x64"), ("41B60.c", "0xA"),
                 ("7140.c", "0x5A"), ("35D60.c", "0x50"), ("dp_intro.c", "0x28"), ("main.c", "0x14"), ("main.c", "0x64"),
                 ("gb_tower_emulator_15877C0.c", "thread_priority"), ("fragment79_3A4030.c", "0x19")])
ok(sorted(pr) == expect, "thread priorities: %s" % sorted(pr))
ok({u[1] for u in users("Sched_SubmitTask")} == {"Audio_ThreadMain", "Jpeg_DecodeImage", "func_80001684"}, "submitters: %s" % users("Sched_SubmitTask"))
ok({u[0] for u in users("Sched_SubmitTask")} <= {"game/src/dp_intro.c", "game/src/35D60.c", "game/src/4420.c"},
   "tasks are submitted by the display, audio and JPEG code, none on the crash screen (0x80) or idle (0x64) thread")
# the port: when a retrace can be posted
has(OSDEV, 'static bool on = getenv("PORT_REALTIME") == nullptr;', "lockstep unless PORT_REALTIME")
setters = []
for d in ("src", "tools", "android", "replays", "cmake"):
    for dp, _, fns in os.walk(os.path.join(P.ROOT, d)):
        for f in fns:
            if f.endswith((".c", ".cpp", ".py", ".sh", ".java", ".kt", ".mm", ".txt", ".cmake")):
                p = os.path.join(dp, f)
                if os.path.samefile(p, __file__):
                    continue  # (this script names it too)
                if "PORT_REALTIME" in open(p, errors="replace").read():
                    setters.append(os.path.relpath(p, P.ROOT))
ok(setters == [OSDEV], "nothing shipped sets PORT_REALTIME: %s" % setters)
has(OSDEV, "if (TasksDrained() && port_ThreadsIdle() && TasksDrained()) break;", "the clock waits for tasks and threads")
has(OSDEV, "return gTasks.empty() && gTasksProcessed == gTasksSubmitted;", "drained = nothing queued or in flight")
has(OSTHR, "return gCurrent == nullptr && PickBest() == nullptr;", "idle = no thread holds or wants the token")
has(OSDEV, "if (Port_Lockstep()) { while (!gStop && !gTaskDoneCv.wait_for(g, std::chrono::milliseconds(250), "
           "[&] { return gTasksProcessed >= mine; })) { }", "starting a task returns only when it is done")
has(OSDEV, "port_PostEvent(OS_EVENT_SP); { std::lock_guard<std::mutex> g(gTaskLock); gTasksProcessed++; }",
    "its completion is queued before it counts as done (window thread)")
has(OSDEV, "Port_RunJpegTask(task->t.data_ptr); port_PostEvent(OS_EVENT_SP); g.lock(); gTasksProcessed++;", "same for the inline JPEG path")
posted = sorted(re.findall(r"\bport_PostEvent\((OS_EVENT_\w+)\)", "".join(TEXT[r] for r in TEXT if r.startswith("src/port"))))
ok(set(posted) == {"OS_EVENT_SP", "OS_EVENT_DP"}, "the port posts only SP and DP events (no PreNMI): %s" % posted)
has(OSDEV, "void osSpTaskYield(void) {}", "the port cannot yield a task anyway")

ok.finish()
