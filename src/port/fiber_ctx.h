// User-space context switching for the game's threads (os_thread.cpp). All OSThreads of one process can run as
// contexts ("fibers") on a single host thread: a switch is a few instructions instead of a condition-variable
// handoff through the OS scheduler.
//   macOS / Linux / Android on arm64 and x86-64: a small assembly routine (callee-saved registers + stack pointer).
//   Windows: Win32 fibers.
//   anything else (Emscripten, other CPUs): not available, os_thread.cpp keeps one host thread per OSThread.
#ifndef PORT_FIBER_CTX_H
#define PORT_FIBER_CTX_H

#include <stddef.h>

#if defined(_WIN32)
#define PORT_FIBERS_AVAILABLE 1
#elif !defined(__EMSCRIPTEN__) && (defined(__aarch64__) || defined(__x86_64__))
#define PORT_FIBERS_AVAILABLE 1
#else
#define PORT_FIBERS_AVAILABLE 0
#endif

struct PortCtx {
    void* sp = nullptr;        // saved stack pointer while the context is not running (asm switch)
    void* stackBase = nullptr; // lowest address of the mapping (guard page first), or nullptr for a thread's own stack
    size_t stackSize = 0;
    void* winFiber = nullptr;  // Windows fiber handle
};

// Makes the calling host thread's own stack a context (the one that switches into the others). Call once per thread.
void Port_CtxInitThread(PortCtx* ctx);
// Creates a context that runs fn(arg) on a new stack of at least stackBytes (with a guard page below it).
// fn must never return: it ends by switching to another context. Returns false when memory is short.
bool Port_CtxCreate(PortCtx* ctx, size_t stackBytes, void (*fn)(void*), void* arg);
// Saves the running context into 'from' and continues 'to'.
void Port_CtxSwitch(PortCtx* from, PortCtx* to);
// Frees a context's stack (never the one that is running).
void Port_CtxDestroy(PortCtx* ctx);

#endif
