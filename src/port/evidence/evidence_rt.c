// Replay-coverage ("evidence") instrumentation (tools/evidence/, cmake/evidence.cmake): only in builds configured with
// -DCMAKE_PROJECT_INCLUDE=cmake/evidence.cmake, which compile the game with -finstrument-functions and add this file.
// Off unless PORT_EVID=<file> is set:
//   PORT_EVID=<file>          aggregate call data, rewritten every PORT_EVID_DUMP_EVERY frames (300; not more often than
//                             50 times what the last write took) and at exit:
//                             "F <fn> <parent> <site> <count> <first frame> <ctx>"   per (function, instrumented
//                                 caller on the shadow stack or 0, call site: the return address, which may be in
//                                 code outside the instrumented files; for a function the compiler inlined, the
//                                 caller's return address: use the parent then); ctx is the game frame of the first call
//                             "P <count> <first frame> <fn> <parent> ... "  per instrumented call path (shadow stack,
//                                                                          innermost first, at most kPathDepth)
//   PORT_EVID_SEQ=<file>      the order of calls: "C <frame> <depth> <fn> <site> <ctx>", at most PORT_EVID_SEQ_MAX
//                             (default 40) lines per function, so per-frame functions do not flood it
//   PORT_EVID_SET=<fn>[#<n>][@exit]:<addr>:<size>[|]=<value>;...  ("|=": OR the value in)   at entry of function <fn> (image
//                             offset; only its n-th entry, counted from 1, with #n; with @exit when that call returns), write <value> (size 1, 2 or 4, host byte order) at
//                             <addr>: an image offset followed by steps "+<off>" (add) and "*" (load the pointer
//                             there). tools/evidence/run.py --set translates symbol names. A forced condition: the game
//                             state is no longer one the game produced itself
//   PORT_EVID_CALL=<fn>[#<n>][@exit]:<target>:<ret>:<args>;...  at entry of <fn> (n-th entry; with @exit when that call
//                             returns), call <target> (image offset)
//                             directly: for code nothing in the shipped game calls. <ret> v, i (integer) or f
//                             (float); <args>: up to 6 of i<int> (integer), f<float>, p<off> (pointer into a 256-byte
//                             scratch buffer, filled from PORT_EVID_CALL_BUF=<hex> before each call); up to 6 integer
//                             and 4 float arguments in any order (arm64 registers per kind). With
//                             PORT_EVID_CALL_FORK=1 each call runs in a forked child (crash- and hang-proof). Logged to the
//                             sequence file: "K <frame> <target> ret=<value> buf0=<hex> buf1=<hex>"
//   LLVM_PROFILE_FILE=<file>  with PORT_EVID_COVERAGE (cmake/evidence.cmake): the branch/line counters, written with
//                             the call data. The port ends runs with _exit, so the profile runtime's own exit hook does
//                             not run: Port_EvidenceFlush (DiaulosPort.h) writes both before a clean quit, PORT_STOP_AT,
//                             a freeze exit (PORT_EXIT_ON_FREEZE) and a crash
// Addresses are written as offsets from the executable's image base (Mach-O header, PE image base, ELF start).
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#include <mach-o/ldsyms.h>
#include <dispatch/dispatch.h>
#include <objc/message.h>
#include <objc/runtime.h>
#endif
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <sys/wait.h>
#endif
#include "DiaulosPort.h"

#define NOINST __attribute__((no_instrument_function))

static NOINST void Hex(FILE* f, const char* key, const void* p, size_t n);
int __llvm_profile_write_file(void) __attribute__((weak));
void __llvm_profile_set_filename(const char*) __attribute__((weak));

enum { kPathDepth = 10, kStackMax = 512, kSiteSlots = 1 << 18, kPathSlots = 1 << 18, kProbe = 512 };

typedef struct {
    uintptr_t fn, parent, site;
    uint64_t count, frame;
    char ctx[48];
} SiteRec;

typedef struct {
    uint64_t hash, count, frame;
    uintptr_t path[kPathDepth];
    int n;
} PathRec;

static int sInit, sOn;
static const uint64_t kWinB = 0x9E3779B97F4A7C15ull; // (odd) multiplier of the path window's polynomial hash
static uint64_t sWinB9; // kWinB ^ (kPathDepth - 1)
static FILE *sSeq;
static const char* sOutPath;
static uintptr_t sBase;
static SiteRec* sSites;
static PathRec* sPaths;
static int sSeqMax = 40;
static uint64_t sLastDump, sCalls, sDumpEvery = 300;
enum { kSetMax = 32, kCallMax = 2048, kStepMax = 8 };
typedef struct {
    uintptr_t fn, base;
    int nth, seen, size, nsteps, orIn, atExit, armedDepth;
    long steps[kStepMax]; // >= 0: add; -1: load pointer
    uint32_t value;
} SetRec;
static SetRec sSets[kSetMax];
static int sSetN;

typedef struct {
    uintptr_t at, target;
    int nth, seen, nargs, atExit, armedDepth;
    char ret, kind[6];
    double val[6];
} CallRec;
static CallRec sCallRecs[kCallMax];
// Per-thread shadow stack. One struct, so the hot hooks reach it with one thread-local lookup (each lookup is a call
// into the dynamic loader on macOS). win[d] is the hash of the (at most kPathDepth) innermost entries at depth d, kept
// up to date on every call so a path's identity costs O(1) instead of a walk over the stack.
typedef struct {
    int depth; // instrumented call depth of this thread
    int busy;
    uint64_t win[kStackMax];
    uintptr_t stack[kStackMax];
} TState;
static _Thread_local TState tS;
#define tDepth (tS.depth)
#define tBusy (tS.busy)
#define tStack (tS.stack)
static int sCallFork;
static int sCallN;
static uint8_t sCallBuf[256], sCallBufInit[256];
static size_t sCallBufLen;

static NOINST void ParseCalls(const char* p) {
    while (*p && sCallN < kCallMax) {
        CallRec* r = &sCallRecs[sCallN];
        char* end;
        memset(r, 0, sizeof *r);
        r->at = (uintptr_t)strtoull(p, &end, 0);
        p = end;
        if (*p == '#') {
            r->nth = (int)strtol(p + 1, &end, 0);
            p = end;
        }
        if (strncmp(p, "@exit", 5) == 0) {
            r->atExit = 1;
            p += 5;
        }
        if (*p++ != ':') return;
        r->target = (uintptr_t)strtoull(p, &end, 0);
        p = end;
        if (*p++ != ':') return;
        r->ret = *p++;
        if (*p++ != ':') return;
        while (*p && *p != ';' && r->nargs < 6) {
            r->kind[r->nargs] = *p++;
            r->val[r->nargs++] = strtod(p, &end);
            p = end;
            if (*p == ',') p++;
        }
        sCallN++;
        if (*p == ';') p++;
    }
}

// arm64 passes integer and float arguments in separate registers (x0..x7, s0..s7) in order within each kind, so one
// call shape with six integers and four floats fits any prototype with at most that many of each
typedef intptr_t (*FnMix)(intptr_t, intptr_t, intptr_t, intptr_t, intptr_t, intptr_t, float, float, float, float);
typedef float (*FnMixF)(intptr_t, intptr_t, intptr_t, intptr_t, intptr_t, intptr_t, float, float, float, float);

// exit: as ApplySets (an @exit record is armed at the entry it counts and runs when that call returns)
static NOINST void DoCalls(uintptr_t fn, int exit) {
    for (int i = 0; i < sCallN; i++) {
        CallRec* r = &sCallRecs[i];
        if (r->at != fn) continue;
        if (!exit) {
            r->seen++;
            if (r->nth && r->seen != r->nth) continue;
            if (r->atExit) {
                r->armedDepth = tDepth;
                continue;
            }
        } else if (!r->atExit || r->armedDepth != tDepth + 1) {
            continue;
        } else {
            r->armedDepth = 0;
        }
        memcpy(sCallBuf, sCallBufInit, sizeof sCallBuf);
        intptr_t a[6] = { 0 };
        float f[4] = { 0 };
        int floats = 0;
        int ints = 0;
        for (int k = 0; k < r->nargs; k++) {
            if (r->kind[k] == 'f') {
                if (floats < 4) f[floats++] = (float)r->val[k];
            } else if (ints < 6) {
                a[ints++] = r->kind[k] == 'p' ? (intptr_t)(sCallBuf + (intptr_t)r->val[k]) : (intptr_t)r->val[k];
            }
        }
        void* t = (void*)(sBase + r->target);
        char ret[64] = "-";
#if defined(_WIN32)
        if (sCallFork || floats) {
            if (sSeq) fprintf(sSeq, "K %llu %lx unsupported=windows_fork_or_float_arguments\n",
                              (unsigned long long)Port_ViTick(), (unsigned long)r->target);
            continue;
        }
#else
        pid_t child = 0;
        if (sCallFork) {
            // PORT_EVID_CALL_FORK: the call runs in a forked child (2 s alarm), so a crash or a hang costs only that
            // call; the child writes its coverage counters to <LLVM_PROFILE_FILE>.k<i> and its result line
            if (sSeq) fflush(sSeq);
            child = fork();
            if (child > 0) {
                int st = 0;
                waitpid(child, &st, 0);
                if (sSeq && !(WIFEXITED(st) && WEXITSTATUS(st) == 0)) {
                    fprintf(sSeq, "K %llu %lx failed=%s%d\n", (unsigned long long)Port_ViTick(), (unsigned long)r->target,
                            WIFSIGNALED(st) ? "signal" : "exit", WIFSIGNALED(st) ? WTERMSIG(st) : WEXITSTATUS(st));
                    fflush(sSeq);
                }
                continue;
            }
            alarm(2);
        }
#endif
        if (r->ret == 'f') {
            snprintf(ret, sizeof ret, "%g", (double)((FnMixF)t)(a[0], a[1], a[2], a[3], a[4], a[5], f[0], f[1], f[2], f[3]));
        } else {
            intptr_t v = ((FnMix)t)(a[0], a[1], a[2], a[3], a[4], a[5], f[0], f[1], f[2], f[3]);
            if (r->ret == 'i') snprintf(ret, sizeof ret, "%lld", (long long)v);
        }
        if (sSeq) {
            fprintf(sSeq, "K %llu %lx ret=%s", (unsigned long long)Port_ViTick(), (unsigned long)r->target, ret);
            Hex(sSeq, "buf0", sCallBufInit, sCallBufLen);
            Hex(sSeq, "buf1", sCallBuf, sCallBufLen);
            fputc('\n', sSeq);
        }
#if !defined(_WIN32)
        if (sCallFork && child == 0) {
            char path[1100];
            if (sSeq) fflush(sSeq);
            if (__llvm_profile_set_filename && getenv("LLVM_PROFILE_FILE")) {
                snprintf(path, sizeof path, "%s.k%d", getenv("LLVM_PROFILE_FILE"), i);
                __llvm_profile_set_filename(path);
                __llvm_profile_write_file();
            }
            _exit(0);
        }
#endif
    }
}

static NOINST void ParseSets(const char* p) {
    while (*p && sSetN < kSetMax) {
        SetRec* r = &sSets[sSetN];
        char* end;
        memset(r, 0, sizeof *r);
        r->fn = (uintptr_t)strtoull(p, &end, 0);
        p = end;
        if (*p == '#') {
            r->nth = (int)strtol(p + 1, &end, 0);
            p = end;
        }
        if (strncmp(p, "@exit", 5) == 0) {
            r->atExit = 1;
            p += 5;
        }
        if (*p++ != ':') return;
        r->base = (uintptr_t)strtoull(p, &end, 0);
        p = end;
        while (*p == '+' || *p == '*') {
            if (r->nsteps >= kStepMax) return;
            if (*p == '*') {
                r->steps[r->nsteps++] = -1;
                p++;
            } else {
                r->steps[r->nsteps++] = strtol(p + 1, &end, 0);
                p = end;
            }
        }
        if (*p++ != ':') return;
        r->size = (int)strtol(p, &end, 0);
        p = end;
        if (*p == '|') {
            r->orIn = 1;
            p++;
        }
        if (*p++ != '=') return;
        r->value = (uint32_t)strtoul(p, &end, 0);
        p = end;
        sSetN++;
        if (*p == ';') p++;
    }
}

// per function, the number of sequence lines written (hash of the function offset)
static uint16_t sSeqCount[1 << 16];

static NOINST void Dump(void);

#include <time.h>
enum { kThrottle = 50 };
static uint64_t sLastDumpEnd, sLastDumpNs; // (steady clock, ns)
static NOINST uint64_t NowNs(void) {
#if defined(_WIN32)
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (uint64_t)((double)c.QuadPart * 1e9 / (double)f.QuadPart);
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
#endif
}

// PORT_EVID_BACKGROUND=1: the game runs as a macOS accessory app (no Dock icon, does not take the focus from the app
// in use), set on the main thread; with PORT_HIDDEN_WINDOW=1 (Engine.cpp) a run has nothing on screen. SDL's own
// SDL_MAC_BACKGROUND_APP hint only applies when SDL creates the application object, which the port does earlier
#if defined(__APPLE__)
static NOINST void Background(void* unused) {
    (void)unused;
    id app = ((id(*)(Class, SEL))objc_msgSend)(objc_getClass("NSApplication"), sel_registerName("sharedApplication"));
    if (app) ((void (*)(id, SEL, long))objc_msgSend)(app, sel_registerName("setActivationPolicy:"), 1);
}

#endif

static NOINST void Init(void) {
    sInit = 1;
    sOutPath = getenv("PORT_EVID");
    if (sOutPath == NULL) return;
#if defined(__APPLE__)
    if (getenv("PORT_EVID_BACKGROUND")) dispatch_async_f(dispatch_get_main_queue(), NULL, Background);
    sBase = (uintptr_t)&_mh_execute_header;
#elif defined(_WIN32)
    sBase = (uintptr_t)GetModuleHandleA(NULL);
#else
    extern char __executable_start[];
    sBase = (uintptr_t)__executable_start;
#endif
    sSites = calloc(kSiteSlots, sizeof(SiteRec));
    sPaths = calloc(kPathSlots, sizeof(PathRec));
    if (getenv("PORT_EVID_SEQ")) sSeq = fopen(getenv("PORT_EVID_SEQ"), "w");
    if (getenv("PORT_EVID_SEQ_MAX")) sSeqMax = atoi(getenv("PORT_EVID_SEQ_MAX"));
    if (getenv("PORT_EVID_DUMP_EVERY")) sDumpEvery = strtoull(getenv("PORT_EVID_DUMP_EVERY"), NULL, 0);
    if (getenv("PORT_EVID_SET")) ParseSets(getenv("PORT_EVID_SET"));
    if (getenv("PORT_EVID_CALL")) ParseCalls(getenv("PORT_EVID_CALL"));
    sCallFork = getenv("PORT_EVID_CALL_FORK") != NULL;
    if (getenv("PORT_EVID_CALL_BUF")) {
        const char* h = getenv("PORT_EVID_CALL_BUF");
        for (sCallBufLen = 0; h[0] && h[1] && sCallBufLen < sizeof sCallBufInit; h += 2) {
            unsigned v;
            sscanf(h, "%2x", &v);
            sCallBufInit[sCallBufLen++] = (uint8_t)v;
        }
    }
    sWinB9 = 1;
    for (int i = 0; i < kPathDepth - 1; i++) sWinB9 *= kWinB;
    atexit(Dump);
    sOn = 1;
}

// the context of a call: the game frame (the F record's own frame field says the same for its first call)
static NOINST void Ctx(char* out, size_t n) {
    snprintf(out, n, "f%llu", (unsigned long long)Port_ViTick());
}

static NOINST void Hex(FILE* f, const char* key, const void* p, size_t n) {
    static const char d[] = "0123456789abcdef";
    const uint8_t* b = p;
    fprintf(f, " %s=", key);
    if (p == NULL) return;
    for (size_t i = 0; i < n; i++) {
        fputc(d[b[i] >> 4], f);
        fputc(d[b[i] & 15], f);
    }
}

// exit: 0 at entry (counts the call; an @exit record is armed with the call's depth), 1 at a return (applies an armed
// @exit record when the call at that depth returns)
static NOINST void ApplySets(uintptr_t fn, int exit) {
    for (int i = 0; i < sSetN; i++) {
        SetRec* r = &sSets[i];
        if (r->fn != fn) continue;
        if (!exit) {
            r->seen++;
            if (r->nth && r->seen != r->nth) continue;
            if (r->atExit) {
                r->armedDepth = tDepth;
                continue;
            }
        } else if (!r->atExit || r->armedDepth != tDepth + 1) {
            continue;
        } else {
            r->armedDepth = 0;
        }
        uintptr_t a = sBase + r->base;
        for (int k = 0; k < r->nsteps; k++) {
            if (r->steps[k] < 0) {
                a = *(uintptr_t*)a;
                if (a == 0) break;
            } else {
                a += (uintptr_t)r->steps[k];
            }
        }
        if (a == 0) continue;
        if (r->size == 1) *(uint8_t*)a = (uint8_t)(r->value | (r->orIn ? *(uint8_t*)a : 0));
        else if (r->size == 2) *(uint16_t*)a = (uint16_t)(r->value | (r->orIn ? *(uint16_t*)a : 0));
        else *(uint32_t*)a = r->value | (r->orIn ? *(uint32_t*)a : 0);
        if (sSeq) fprintf(sSeq, "S %llu %lx set %d=%u\n", (unsigned long long)Port_ViTick(), (unsigned long)fn, i,
                          r->value);
    }
}

// A crash would lose what ran since the last periodic dump (often the very code that crashed), so the first dump
// also hooks SIGSEGV/SIGBUS/SIGILL/SIGFPE/SIGABRT: dump once more, then hand the signal to the handler installed
// before (the port's crash report). Hooked at the first dump rather than at start-up, when the port's handler is
// in place. Not async-signal-safe (stdio, the profile writer); acceptable for a run that is ending anyway.
#if !defined(_WIN32)
static const int kCrashSigs[] = { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT };
static struct sigaction sPrevAct[5];
static volatile sig_atomic_t sCrashing;
static int sCrashHooked;

static NOINST void CrashDump(int sig, siginfo_t* info, void* uc) {
    int k = 0;
    while (k < 5 && kCrashSigs[k] != sig) k++;
    if (!sCrashing) {
        sCrashing = 1;
        tBusy = 1;
        Dump();
    }
    if (k < 5) {
        sigaction(sig, &sPrevAct[k], NULL);
        if (sPrevAct[k].sa_flags & SA_SIGINFO) {
            if (sPrevAct[k].sa_sigaction) sPrevAct[k].sa_sigaction(sig, info, uc);
            return;
        }
        if (sPrevAct[k].sa_handler != SIG_DFL && sPrevAct[k].sa_handler != SIG_IGN) {
            sPrevAct[k].sa_handler(sig);
            return;
        }
    }
    raise(sig); // the default action, with the previous disposition restored
}

static NOINST void HookCrashes(void) {
    sCrashHooked = 1;
    for (int k = 0; k < 5; k++) {
        struct sigaction a;
        memset(&a, 0, sizeof a);
        a.sa_sigaction = CrashDump;
        a.sa_flags = SA_SIGINFO | SA_ONSTACK;
        sigemptyset(&a.sa_mask);
        sigaction(kCrashSigs[k], &a, &sPrevAct[k]);
    }
}

#else
static volatile sig_atomic_t sCrashing;
static int sCrashHooked;
static LONG CALLBACK NOINST EvidenceException(EXCEPTION_POINTERS* exception) {
    DWORD code = exception->ExceptionRecord->ExceptionCode;
    if (!sCrashing && (code == EXCEPTION_ACCESS_VIOLATION || code == EXCEPTION_ILLEGAL_INSTRUCTION ||
                       code == EXCEPTION_INT_DIVIDE_BY_ZERO || code == EXCEPTION_FLT_DIVIDE_BY_ZERO)) {
        int wasBusy = tBusy;
        sCrashing = 1;
        tBusy = 1;
        Dump();
        tBusy = wasBusy;
        sCrashing = 0; // a later handler may recover this first-chance exception
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
static NOINST void HookCrashes(void) {
    sCrashHooked = 1;
    AddVectoredExceptionHandler(1, EvidenceException);
}
#endif

static NOINST void Dump(void) {
    if (!sOn) return;
    if (!sCrashHooked && !sCrashing) HookCrashes();
    char tmp[1024];
    snprintf(tmp, sizeof tmp, "%s.tmp", sOutPath);
    FILE* f = fopen(tmp, "w");
    if (f == NULL) return;
    fprintf(f, "# evidence v1 calls=%llu frame=%llu\n", (unsigned long long)sCalls, (unsigned long long)Port_ViTick());
    for (int i = 0; i < kSiteSlots; i++) {
        SiteRec* s = &sSites[i];
        if (s->count) {
            fprintf(f, "F %lx %lx %lx %llu %llu %s\n", (unsigned long)s->fn, (unsigned long)s->parent,
                    (unsigned long)s->site,
                    (unsigned long long)s->count, (unsigned long long)s->frame, s->ctx);
        }
    }
    for (int i = 0; i < kPathSlots; i++) {
        PathRec* p = &sPaths[i];
        if (p->count) {
            fprintf(f, "P %llu %llu", (unsigned long long)p->count, (unsigned long long)p->frame);
            for (int k = 0; k < p->n; k++) fprintf(f, " %lx", (unsigned long)p->path[k]);
            fputc('\n', f);
        }
    }
    fclose(f);
#if defined(_WIN32)
    MoveFileExA(tmp, sOutPath, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
#else
    rename(tmp, sOutPath);
#endif
    if (sSeq) fflush(sSeq);
    if (__llvm_profile_write_file && getenv("LLVM_PROFILE_FILE")) __llvm_profile_write_file();
}

// game/src/fragments/togepi_game/fragment55.h declares this and calls it from static inline helpers whose calls an
// optimising build folds away; with -finstrument-functions the helpers stay as functions and the call needs a definition.
// Never reached for an offset the fragment maps: it stops the game, naming the offset, as the comment there says.
void NOINST Stage55_BadObjectOffset(int offset, const char* kind) {
    fprintf(stderr, "[evidence] Stage55: no host field for %s offset 0x%x\n", kind, (unsigned)offset);
    fflush(stderr);
    Port_EvidenceFlush();
    abort();
}

// The port ends every run with _exit (no atexit hooks, no profile-runtime exit hook): its exit paths call this first
// (DiaulosPort.h; a clean quit, PORT_STOP_AT, a freeze exit, a crash report).
void NOINST Port_EvidenceFlush(void) {
    if (!sInit) Init();
    Dump();
    fflush(NULL);
}

// Ends the process after the flush, for probes that stop the game threads.
void NOINST Port_EvidenceExit(int status) {
    Port_EvidenceFlush();
    _exit(status);
}

static NOINST uint64_t Mix(uint64_t h, uint64_t v) {
    h ^= v + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2);
    return h * 0xBF58476D1CE4E5B9ull;
}

void NOINST __cyg_profile_func_enter(void* this_fn, void* call_site) {
    if (!sInit) Init();
    TState* t = &tS;
    int d = t->depth++;
    if (d < kStackMax) {
        t->stack[d] = (uintptr_t)this_fn;
        uint64_t w = d > 0 ? t->win[d - 1] : 0;
        if (d >= kPathDepth) w -= t->stack[d - kPathDepth] * sWinB9;
        t->win[d] = w * kWinB + (uint64_t)(uintptr_t)this_fn;
    }
    if (!sOn || t->busy) return;
    t->busy = 1;
    uintptr_t fn = (uintptr_t)this_fn - sBase, site = (uintptr_t)call_site - sBase;
    uintptr_t parent = d >= 1 && d - 1 < kStackMax ? t->stack[d - 1] - sBase : 0;
    uint64_t frame = Port_ViTick();
    sCalls++;

    // per (function, instrumented caller, call site)
    uint64_t h = (uint64_t)fn * 0x9E3779B97F4A7C15ull ^ (uint64_t)parent * 0xC2B2AE3D27D4EB4Full ^
                 (uint64_t)site * 0x165667B19E3779F9ull;
    h ^= h >> 29;
    h *= 0xBF58476D1CE4E5B9ull;
    h ^= h >> 32;
    for (uint32_t i = (uint32_t)h & (kSiteSlots - 1), k = 0; k < kProbe; k++, i = (i + 1) & (kSiteSlots - 1)) {
        SiteRec* s = &sSites[i];
        if (s->count == 0) {
            s->fn = fn;
            s->parent = parent;
            s->site = site;
            s->frame = frame;
            Ctx(s->ctx, sizeof s->ctx);
        } else if (s->fn != fn || s->parent != parent || s->site != site) {
            continue;
        }
        s->count++;
        break;
    }

    // per call path through the instrumented functions (innermost first): identified by the stack's window hash
    int n = t->depth < kPathDepth ? t->depth : kPathDepth;
    int top = (t->depth < kStackMax ? t->depth : kStackMax) - 1;
    uint64_t ph = Mix(t->win[top], (uint64_t)n) | 1;
    for (uint32_t i = (uint32_t)ph & (kPathSlots - 1), k = 0; k < kProbe; k++, i = (i + 1) & (kPathSlots - 1)) {
        PathRec* p = &sPaths[i];
        if (p->count == 0) {
            p->hash = ph;
            p->frame = frame;
            p->n = 0;
            for (int j = 0; j < n && top - j >= 0; j++) p->path[p->n++] = t->stack[top - j] - sBase;
        } else if (p->hash != ph) {
            continue;
        }
        p->count++;
        break;
    }

    if (sSeq) {
        uint16_t* c = &sSeqCount[(uint32_t)Mix(0, fn) & 0xFFFF];
        if (*c < sSeqMax) {
            char ctx[48];
            Ctx(ctx, sizeof ctx);
            fprintf(sSeq, "C %llu %d %lx %lx %s\n", (unsigned long long)frame, t->depth, (unsigned long)fn,
                    (unsigned long)site, ctx);
            (*c)++;
        }
    }
    if (sSetN) ApplySets(fn, 0);
    if (frame >= sLastDump + sDumpEvery) { // (runs end with _exit: the last PORT_EVID_DUMP_EVERY frames are lost)
        // A dump (all call records as text, the whole coverage profile) costs as much as thousands of frames of the
        // game: it runs at most when the time since the last one is kThrottle times what that one took, so dumping
        // stays near 2% of a run however busy the machine is.
        sLastDump = frame; // (the next try is a PORT_EVID_DUMP_EVERY frames away: no clock read per call meanwhile)
        uint64_t now = NowNs();
        if (now - sLastDumpEnd >= kThrottle * sLastDumpNs) {
            Dump();
            sLastDumpEnd = NowNs();
            sLastDumpNs = sLastDumpEnd - now;
        }
    }
    t->busy = 0;
    // direct calls after the busy flag is down, so the called code is recorded like any other
    if (sCallN) DoCalls(fn, 0);
}

void NOINST __cyg_profile_func_exit(void* this_fn, void* call_site) {
    TState* t = &tS;
    if (t->depth > 0) t->depth--;
    if (!sOn || t->busy) return;
    uintptr_t fn = (uintptr_t)this_fn - sBase;
    if (sSetN) {
        t->busy = 1;
        ApplySets(fn, 1);
        t->busy = 0;
    }
    if (sCallN) DoCalls(fn, 1);
}
