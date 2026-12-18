#include "fiber_ctx.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

#if PORT_FIBERS_AVAILABLE && !defined(_WIN32)

#include <sys/mman.h>
#include <unistd.h>

#if defined(__APPLE__)
#define PORT_SYM(n) "_" n
#define PORT_FUNC_TYPE(n)
#else
#define PORT_SYM(n) n
#if defined(__aarch64__)
#define PORT_FUNC_TYPE(n) ".type " n ",%function\n"
#else
#define PORT_FUNC_TYPE(n) ".type " n ",@function\n"
#endif
#endif

extern "C" void port_ctx_switch(void** saveSp, void* newSp);
extern "C" void port_ctx_tramp(void);

#if defined(__aarch64__)
// Frame (160 bytes, popped by the switch): x29 x30 | x19..x28 | d8..d15. A new context's frame has x30 = trampoline,
// x19 = argument, x20 = function, x29 = 0 (ends frame-pointer walks).
__asm__(
    ".text\n"
    ".globl " PORT_SYM("port_ctx_switch") "\n"
    ".p2align 2\n" PORT_FUNC_TYPE("port_ctx_switch")
    PORT_SYM("port_ctx_switch") ":\n"
    "    stp x29, x30, [sp, #-160]!\n"
    "    stp x19, x20, [sp, #16]\n"
    "    stp x21, x22, [sp, #32]\n"
    "    stp x23, x24, [sp, #48]\n"
    "    stp x25, x26, [sp, #64]\n"
    "    stp x27, x28, [sp, #80]\n"
    "    stp d8, d9, [sp, #96]\n"
    "    stp d10, d11, [sp, #112]\n"
    "    stp d12, d13, [sp, #128]\n"
    "    stp d14, d15, [sp, #144]\n"
    "    mov x9, sp\n"
    "    str x9, [x0]\n"
    "    mov sp, x1\n"
    "    ldp d14, d15, [sp, #144]\n"
    "    ldp d12, d13, [sp, #128]\n"
    "    ldp d10, d11, [sp, #112]\n"
    "    ldp d8, d9, [sp, #96]\n"
    "    ldp x27, x28, [sp, #80]\n"
    "    ldp x25, x26, [sp, #64]\n"
    "    ldp x23, x24, [sp, #48]\n"
    "    ldp x21, x22, [sp, #32]\n"
    "    ldp x19, x20, [sp, #16]\n"
    "    ldp x29, x30, [sp], #160\n"
    "    ret\n"
    ".globl " PORT_SYM("port_ctx_tramp") "\n"
    ".p2align 2\n" PORT_FUNC_TYPE("port_ctx_tramp")
    PORT_SYM("port_ctx_tramp") ":\n"
    "    mov x0, x19\n"
    "    blr x20\n"
    "    brk #0\n");

static void* BuildFrame(uintptr_t top, void (*fn)(void*), void* arg) {
    uint64_t* frame = (uint64_t*)(top - 160);
    memset(frame, 0, 160);
    frame[1] = (uint64_t)(uintptr_t)&port_ctx_tramp; // x30
    frame[2] = (uint64_t)(uintptr_t)arg;             // x19
    frame[3] = (uint64_t)(uintptr_t)fn;              // x20
    return frame;
}
#else // x86-64 System V
__asm__(
    ".text\n"
    ".globl " PORT_SYM("port_ctx_switch") "\n"
    ".p2align 4\n" PORT_FUNC_TYPE("port_ctx_switch")
    PORT_SYM("port_ctx_switch") ":\n"
    "    pushq %rbp\n"
    "    pushq %rbx\n"
    "    pushq %r12\n"
    "    pushq %r13\n"
    "    pushq %r14\n"
    "    pushq %r15\n"
    "    movq %rsp, (%rdi)\n"
    "    movq %rsi, %rsp\n"
    "    popq %r15\n"
    "    popq %r14\n"
    "    popq %r13\n"
    "    popq %r12\n"
    "    popq %rbx\n"
    "    popq %rbp\n"
    "    ret\n"
    ".globl " PORT_SYM("port_ctx_tramp") "\n"
    ".p2align 4\n" PORT_FUNC_TYPE("port_ctx_tramp")
    PORT_SYM("port_ctx_tramp") ":\n"
    "    movq %r12, %rdi\n"
    "    callq *%r13\n"
    "    ud2\n");

static void* BuildFrame(uintptr_t top, void (*fn)(void*), void* arg) {
    // after the final ret the stack pointer is 16-byte aligned, as before a call
    uint64_t* sp = (uint64_t*)(top - 72);
    memset(sp, 0, 72);
    sp[0] = 0;                                  // r15
    sp[1] = 0;                                  // r14
    sp[2] = (uint64_t)(uintptr_t)fn;            // r13
    sp[3] = (uint64_t)(uintptr_t)arg;           // r12
    sp[4] = 0;                                  // rbx
    sp[5] = 0;                                  // rbp
    sp[6] = (uint64_t)(uintptr_t)&port_ctx_tramp; // return address
    return sp;
}
#endif

void Port_CtxInitThread(PortCtx* ctx) {
    ctx->sp = nullptr;
}

bool Port_CtxCreate(PortCtx* ctx, size_t stackBytes, void (*fn)(void*), void* arg) {
    const size_t page = (size_t)sysconf(_SC_PAGESIZE);
    size_t size = (stackBytes + page - 1) / page * page + page; // + the guard page
    int flags = MAP_PRIVATE | MAP_ANON;
#if defined(MAP_NORESERVE)
    flags |= MAP_NORESERVE;
#endif
    void* mem = mmap(nullptr, size, PROT_READ | PROT_WRITE, flags, -1, 0);
    if (mem == MAP_FAILED) {
        return false;
    }
    mprotect(mem, page, PROT_NONE); // stack overflows hit the guard page instead of the neighbouring memory
    ctx->stackBase = mem;
    ctx->stackSize = size;
    ctx->sp = BuildFrame(((uintptr_t)mem + size) & ~(uintptr_t)15, fn, arg);
    return true;
}

void Port_CtxSwitch(PortCtx* from, PortCtx* to) {
    port_ctx_switch(&from->sp, to->sp);
}

void Port_CtxDestroy(PortCtx* ctx) {
    if (ctx->stackBase != nullptr) {
        munmap(ctx->stackBase, ctx->stackSize);
        ctx->stackBase = nullptr;
    }
}

#elif defined(_WIN32)

#include <windows.h>

namespace {
struct Start {
    void (*fn)(void*);
    void* arg;
};
VOID CALLBACK FiberMain(LPVOID p) {
    Start s = *(Start*)p;
    delete (Start*)p;
    s.fn(s.arg);
    ExitThread(0); // (fn never returns)
}
} // namespace

void Port_CtxInitThread(PortCtx* ctx) {
    ctx->winFiber = ConvertThreadToFiber(nullptr);
}

bool Port_CtxCreate(PortCtx* ctx, size_t stackBytes, void (*fn)(void*), void* arg) {
    ctx->winFiber = CreateFiberEx(0, stackBytes, 0, FiberMain, new Start{ fn, arg });
    return ctx->winFiber != nullptr;
}

void Port_CtxSwitch(PortCtx*, PortCtx* to) {
    SwitchToFiber(to->winFiber);
}

void Port_CtxDestroy(PortCtx* ctx) {
    if (ctx->winFiber != nullptr) {
        DeleteFiber(ctx->winFiber);
        ctx->winFiber = nullptr;
    }
}

#else

void Port_CtxInitThread(PortCtx*) {}
bool Port_CtxCreate(PortCtx*, size_t, void (*)(void*), void*) { return false; }
void Port_CtxSwitch(PortCtx*, PortCtx*) {}
void Port_CtxDestroy(PortCtx*) {}

#endif
