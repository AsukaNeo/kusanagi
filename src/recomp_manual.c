/**
 * Manual function overrides and ICALL diagnostics
 *
 * This file provides:
 *   - recomp_lookup_manual()  : intercept specific Xbox VAs with hand-written code
 *   - recomp_icall_fail_log() : log when an indirect call target can't be resolved
 *   - ICALL trace ring buffer  : globals used by the RECOMP_ICALL macro
 *
 * The recomp pipeline generates an auto-dispatch table (recomp_lookup) that
 * resolves most function addresses. recomp_lookup_manual() is called FIRST,
 * giving you a chance to override any function with a custom implementation.
 *
 * Common reasons to add manual overrides:
 *   - Trace a function to understand call flow (wrap the generated version)
 *   - Fix a function the lifter translated incorrectly
 *   - Stub out a function that crashes (return early, set eax to a safe value)
 *   - Redirect a function to a native implementation (e.g., skip CRT init)
 *   - Intercept D3D/audio calls for custom rendering or sound
 */

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>   /* [sx1] getenv */

/* ── ICALL trace ring buffer ───────────────────────────────── */

/*
 * These globals are written by the RECOMP_ICALL macro (defined in
 * recomp_types.h) every time an indirect call is dispatched. When a
 * crash occurs, the VEH handler or recomp_icall_fail_log() can dump
 * the last 16 call targets to help you trace what happened.
 *
 * The runtime owns them: xbox_kernel defines all three in
 * src/kernel/xbox_memory_layout.c, and recomp_types.h declares them extern.
 * Declare, do not define -- a definition here as well is a duplicate symbol,
 * and a project copied from this template failed to link on all three:
 *
 *   xbox_memory_layout.obj : error LNK2005: g_icall_count already defined
 *                            in recomp_manual.obj
 */
extern volatile uint32_t g_icall_trace[16];
extern volatile uint32_t g_icall_trace_idx;
extern volatile uint64_t g_icall_count;

typedef void (*recomp_func_t)(void);

/* ── Register state (defined in xbox_memory_layout.c) ──────── */

#include "gen/recomp_types.h"   /* thread-local register model (replaces a plain extern) */
__declspec(dllimport) unsigned long __stdcall GetCurrentThreadId(void);
extern ptrdiff_t g_xbox_mem_offset;


/* ── Manual function overrides ─────────────────────────────── */

/*
 * Return a function pointer to override the given Xbox VA, or NULL
 * to fall through to the auto-generated dispatch table.
 *
 * This is called on every indirect call (RECOMP_ICALL) and every
 * direct call through the dispatch table, so keep it fast. A chain
 * of if-statements on uint32_t compiles to a simple comparison
 * sequence; for large override tables, consider a sorted array
 * with binary search.
 *
 * Examples of common override patterns:
 *
 *   // Trace wrapper: log entry/exit around the generated function
 *   extern void sub_00012345(void);
 *   static void traced_sub_00012345(void) {
 *       fprintf(stderr, "[TRACE] sub_00012345 entered, eax=0x%08X\n", g_eax);
 *       sub_00012345();
 *       fprintf(stderr, "[TRACE] sub_00012345 returned, eax=0x%08X\n", g_eax);
 *   }
 *
 *   // Stub: skip a function entirely (return 0 in eax)
 *   static void stub_00067890(void) {
 *       g_eax = 0;
 *   }
 *
 *   // Fix: replace a broken lifted function with correct C
 *   static void fixed_sub_000ABCDE(void) {
 *       // Read arguments from stack/registers per calling convention
 *       uint32_t arg1 = g_ecx;
 *       uint32_t arg2 = MEM32(g_esp + 4);
 *       // ... correct implementation ...
 *       g_eax = result;
 *   }
 */
/* [sx1] KSN_60FPS=1 (experimental, off by default): 60 frames a second.
 * The game swaps every second vblank and steps its world by the swap record
 * D3D hands its swap callback (sub_0001E600 stores MissedVBlanks at
 * obj+0x48; sub_00081590 steps base * (1 + missed / 2), so on time is 2
 * vblanks and each one missed half a step more). The toolkit swaps at
 * interval 1 instead (RECOMP_SWAP_INTERVAL_MAX=1), and the callback is told
 * one vblank fewer missed: on time at 1 vblank reads -1, half a step.
 * KSN_60FPS_STEP=0 leaves the record as it is, to measure the difference. */
extern void sub_0001E600(void);
static void ksn_swap_cb_60(void)
{
    uint32_t sd = MEM32(g_esp + 4);      /* D3DSWAPDATA *: +8 MissedVBlanks */
    uint32_t missed = MEM32(sd + 8);
    MEM32(sd + 8) = missed - 1;
    sub_0001E600();
    MEM32(sd + 8) = missed;
}
static int ksn_sixty(void)
{
    static int on = -1;
    if (on < 0)
        on = getenv("KSN_60FPS") && getenv("KSN_60FPS")[0] == '1'
             && !(getenv("KSN_60FPS_STEP") && getenv("KSN_60FPS_STEP")[0] == '0');
    return on;
}

recomp_func_t recomp_lookup_manual(uint32_t xbox_va)
{
    if (xbox_va == 0x0001E600u && ksn_sixty())                     /* [sx1] */
        return ksn_swap_cb_60;
    /*
     * TODO: Add your overrides here. Examples:
     *
     * if (xbox_va == 0x00012345) return traced_sub_00012345;
     * if (xbox_va == 0x00067890) return stub_00067890;
     * if (xbox_va == 0x000ABCDE) return fixed_sub_000ABCDE;
     */

    (void)xbox_va;
    return (recomp_func_t)0;
}

/* ── ICALL failure logging ─────────────────────────────────── */

/*
 * Called when RECOMP_ICALL cannot resolve a target address.
 * This usually means one of:
 *   - A vtable dispatch to an address not in the dispatch table
 *   - A function pointer loaded from uninitialized or corrupt memory
 *   - A kernel thunk address that the bridge doesn't handle
 *
 * During early bring-up you will see many of these. Most are harmless
 * (the ICALL macro pops the dummy return address and continues).
 * Focus on the ones that cause crashes or incorrect behavior.
 */
void recomp_icall_fail_log(uint32_t va)
{
    fprintf(stderr, "[ICALL] Failed to resolve VA 0x%08X (total calls: %llu)\n",
            va, (unsigned long long)g_icall_count);

    /* Dump last 16 call targets from the ring buffer */
    fprintf(stderr, "  Recent ICALL targets:\n");
    for (int i = 0; i < 16; i++) {
        int idx = (g_icall_trace_idx - 16 + i) & 15;
        if (g_icall_trace[idx])
            fprintf(stderr, "    [%2d] 0x%08X\n", i, g_icall_trace[idx]);
    }
    fflush(stderr);
}

/* An indirect call whose target is not code: a null or wild function pointer.
 *
 * Skipping these is right -- calling a data address is worse -- but skipping
 * them *silently* is not. They almost always arrive inside a loop, so the
 * symptom is a hang with no output rather than a diagnosable null vtable call.
 *
 * Rate-limited per address: a spin can produce millions of these, and the
 * useful information is which addresses occur, not how often.
 */
void recomp_icall_not_code_log(uint32_t va)
{
    enum { SLOTS = 16 };
    static uint32_t seen[SLOTS];
    static uint64_t hits[SLOTS];
    static int count;
    int i;

    for (i = 0; i < count; i++)
        if (seen[i] == va)
            break;
    if (i == count) {
        if (count == SLOTS)
            return;
        seen[count] = va;
        hits[count] = 0;
        count++;
    }
    hits[i]++;
    /* Report at 1, 10, 100, 1000 ... rather than once. A single line says a
     * wild pointer was skipped; the progression says it is being skipped in a
     * loop, which is the difference between a curiosity and the reason the
     * title is hung. */
    {
        uint64_t n = hits[i];
        while (n >= 10 && n % 10 == 0)
            n /= 10;
        if (n != 1)
            return;
    }
    fprintf(stderr, "[NULLCALL] ret=%08X arg0=%08X eax=%08X ecx=%08X edx=%08X esi=%08X edi=%08X ebx=%08X"
                    " esp=%08X\n", (unsigned)MEM32(g_esp), (unsigned)MEM32(g_esp+4), (unsigned)g_eax,
            (unsigned)g_ecx, (unsigned)g_edx, (unsigned)g_esi, (unsigned)g_edi, (unsigned)g_ebx, (unsigned)g_esp);
    { uint32_t o = g_esi - 16; int q; if (o < 0x08000000u) { fprintf(stderr, "[NULLOBJ] esi-16:");
      for (q = 0; q < 80; q++) fprintf(stderr, "%s%02X", (q%16==0)?"\n  ":" ", (unsigned)MEM8(o+q));
      fprintf(stderr, "\n"); } }
    fprintf(stderr, "[ICALL] target 0x%08X is not code -- skipped %llu time(s) "
                    "(null or wild function pointer, at call #%llu)\n",
            va, (unsigned long long)hits[i],
            (unsigned long long)g_icall_count);
    fflush(stderr);
}

/* ── Untranslated instructions ───────────────────────────────────────────
 *
 * The lifter emits RECOMP_UNIMPL(text, va) at every instruction it has no
 * translation for, in place of the bare comment it used to leave. The
 * instruction is still a no-op; this only stops the omission being silent.
 * RECOMP_UNIMPL_TRAP=1 aborts at the first hit, at the guest address of the
 * cause rather than wherever the damage surfaces. */
#include <stdlib.h>

int xbox_gdlock_insn(const char *text, uint32_t va);   /* gd1 */
void recomp_unimpl(const char *text, uint32_t va)
{
    if (xbox_gdlock_insn(text, va)) return;   /* gd1: cli/sti */
    static int printed;
    const char *trap = getenv("RECOMP_UNIMPL_TRAP");
    int stop = trap && *trap && *trap != '0';

    if (printed < 50 || stop) {
        printed++;
        fprintf(stderr,
                "[UNIMPL] untranslated instruction REACHED: `%s` at 0x%08X"
                " (a no-op; set RECOMP_UNIMPL_TRAP=1 to stop here)\n",
                text, va);
        fflush(stderr);
    }
    if (stop) abort();
}

/* ── Kusanagi overrides ────────────────────────────────────── */

#include <windows.h>

/* Every round of a spin-wait loop (lift.sh SPIN). The sites, found by BMX
 * XXX's bytes (the same XDK 5028 D3D and DirectSound) in this XBE:
 *   0x001C17FB  D3D, the fence loop in BlockOnFence's neighbour (BMX 0x0019C0DB)
 *   0x001C1BCA  D3D, waits for PGRAPH 0x100410 bit 16 (BMX 0x0019C47A)
 *   0x001A23D1  DirectSound's AC97 channel reset (BMX 0x0015273E): `mov cl,
 *               [eax+FEC0010B]; and cl, 2; test cl, cl; jne $` reads once and
 *               loops on cl. Each round reads again. */
#define KSN_SPIN_AC97 0x001A23D1u
static void ksn_spin_wait_hook(uint32_t va)
{
    static __declspec(thread) uint64_t n;
    static __declspec(thread) uint32_t last_va;

    if (va != last_va) {
        last_va = va;
        n = 0;
    }
    n++;
    if (va == KSN_SPIN_AC97 && g_eax < 0x80u) {
        SET_LO8(g_ecx, MEM8(0xFEC0010Bu + g_eax) & 2u);
        return;
    }
    if (n != 1000 && n != 100000 && n % 10000000 != 0)
        return;
    fprintf(stderr, "[spin] %08X round %llu tid %lu: eax %08X ecx %08X edx %08X"
                    " esi %08X edi %08X\n",
            va, (unsigned long long)n, GetCurrentThreadId(), g_eax, g_ecx,
            g_edx, g_esi, g_edi);
    fflush(stderr);
}

/* CRI's default error callback (0x00135EF0) is `jmp $`. Log what tripped it
 * instead: the stream ring buffer sub_00136230 calls it when a chunk handed
 * back isn't just before the lane's position (code -3). cdecl (obj, code). */
void sub_00135EF0(void)
{
    static volatile LONG n;
    uint32_t sp = g_esp;
    if (InterlockedIncrement(&n) <= 8) {
        uint32_t sj = g_edi, ck = g_esi, i;
        fprintf(stderr, "[KSN] CRI error %d obj %08X tid %lu ret %08X\n",
                (int)MEM32(sp + 8), MEM32(sp + 4), GetCurrentThreadId(), MEM32(sp));
        if (MEM32(sp) == 0x001362AAu || MEM32(sp) == 0x00136312u) {
            fprintf(stderr, "  ring %08X lane %u chunk %08X: data %08X len %d\n  ring:",
                    sj, MEM32(sp + 0x20), ck, MEM32(ck), (int)MEM32(ck + 4));
            for (i = 0; i < 0x40; i += 4) fprintf(stderr, " %08X", MEM32(sj + i));
            fprintf(stderr, "\n  stack:");
            for (i = 0x18; i < 0x200; i += 4) {
                uint32_t v = MEM32(sp + i);
                if (v >= 0x00011000u && v < 0x001D4000u) fprintf(stderr, " %08X", v);
            }
            fprintf(stderr, "\n");
        }
        fflush(stderr);
    }
    if (getenv("KSN_CRI_TRAP") && getenv("KSN_CRI_TRAP")[0] == '1')
        for (;;) Sleep(1000);
    g_esp += 4;
}

/* CRI's server pass against stream start and stop, and CRI's lock (2026-12-22).
 *
 * The middleware server thread (0x130740, priority 1) runs the server list
 * in passes (sub_001368C0). An ADX stream's pass takes a chunk from the
 * stream's ring buffer under CRI's lock, decodes without it, and hands the
 * rest back under it again. Main (priority 0) starts and stops streams
 * (sub_0012F810, sub_0012F970, and the two at 0x145A60 / 0x145CB0), which
 * reset that ring buffer (0x00135FB0) without the lock: on the console the
 * server thread outranks main, so main never runs mid-pass. Here it can
 * (the guest CPU lock's quantum and starvation hand-overs), the hand-back
 * finds the buffer reset under it, and CRI's check calls its error callback
 * (above). That was the freeze, or after it the guard thread left spinning
 * at 4 fps.
 *
 * So a pass and a start or stop exclude each other through a host lock,
 * recursive per thread. A thread that waits lets go of the guest CPU
 * meanwhile. KSN_CRI_PASS=0 turns it off. */
extern int  xbox_GuestCpuHeld(void);
extern int  xbox_GuestCpuRelease(int kind, uint32_t where);
extern void xbox_GuestCpuAcquire(void);
extern void xbox_GuestCpuBlocked(void);
extern int  xbox_IrqlThisThreadBlocksDpcs(void);

extern void (*g_xbox_wait_hook)(int begin);
static CRITICAL_SECTION s_pass_lock;
static volatile LONG s_pass_ready;
static volatile DWORD s_pass_owner;
static int s_pass_depth;
static volatile LONG s_pass_waits;
static __declspec(thread) int t_pass_bypass;
static __declspec(thread) int t_mwidle;
static volatile LONG s_border;
static __declspec(thread) int t_vsync;
static int s_mwidle_free;

/* CRI's force unlock (0x0013C370), before a file open, bounded.
 *
 * The title's loop is "while GetThreadPriority(self) == 15: leave; n++",
 * returning n so the caller can lock n times again afterwards. Leave
 * (0x00130660) restores the priority only when CRI's global nesting count
 * (0x20B984) falls to exactly 0. With the count already at 0 or below, every
 * leave takes it further down and the loop never ends: the vsync thread
 * spun at time-critical priority, querying its priority hundreds of millions
 * of times (about one boot in 14, 2026-12-22). Here it leaves only while
 * the count is above 0; a thread still at 15 after that drops to normal
 * priority, and that is logged. */
extern void sub_0012A125(void);   /* GetThreadPriority(h), stdcall */
extern void sub_0012A0D3(void);   /* SetThreadPriority(h, p), stdcall */
extern void sub_00136530(void);   /* CRI leave */
static int32_t guest_get_priority_self(void)
{
    g_esp -= 4; MEM32(g_esp) = 0xFFFFFFFEu;          /* NtCurrentThread() */
    g_esp -= 4; MEM32(g_esp) = 0x0013C37Au;          /* return address */
    sub_0012A125();
    return (int32_t)g_eax;
}
static void guest_set_priority_self(int32_t prio)
{
    g_esp -= 4; MEM32(g_esp) = (uint32_t)prio;
    g_esp -= 4; MEM32(g_esp) = 0xFFFFFFFEu;
    g_esp -= 4; MEM32(g_esp) = 0x0013C37Au;
    sub_0012A0D3();
}
extern void sub_0013C370_gen(void);
void sub_0013C370(void)
{
    static volatile LONG warned;
    static int off = -1;
    uint32_t esi_saved = g_esi, n = 0;

    if (off < 0) off = getenv("KSN_FORCE_UNLOCK") && getenv("KSN_FORCE_UNLOCK")[0] == '0';
    if (off) { sub_0013C370_gen(); return; }

    while (guest_get_priority_self() == 15 && (int32_t)MEM32(0x20B984) > 0 && n < 256) {
        g_esp -= 4; MEM32(g_esp) = 0x0013C384u;
        sub_00136530();
        n++;
    }
    if (guest_get_priority_self() == 15) {
        if (InterlockedIncrement(&warned) <= 5)
            fprintf(stderr, "[KSN] CRI force unlock: thread %lu still at 15 after %u leaves,"
                            " nesting %d, saved priority %d: back to normal\n",
                    GetCurrentThreadId(), n, (int)(int32_t)MEM32(0x20B984),
                    (int)(int32_t)MEM32(0x2CA300));
        if ((int32_t)MEM32(0x20B984) < 0)
            MEM32(0x20B984) = 0;
        guest_set_priority_self(0);
    }
    g_esi = esi_saved;
    g_eax = n;
    g_esp += 4;                                      /* ret */
}

/* The middleware-idle thread (0x1307B0) runs passes too, but for main:
 * main holds a start or stop and pushes it across its border
 * (sub_00130690, "adxm_goto_mwidle_border"), waiting for it. It goes
 * straight in; making it wait deadlocked every boot. */
/* [ic1] CRI's idle counter thread (0x130700, priority 2):
 * "while (!stop) count++" on 0x20B98C, resumed when a thread enters CRI's
 * section and suspended when it leaves. Nothing reads the count. On the
 * console it ran only when nothing above priority 2 was ready; here it held
 * the guest CPU for a whole quantum at each turn, and a game left with it
 * resumed ran at 1 to 7 fps (4 boots in 10, 2026-12-23). It sleeps instead,
 * off the CPU, until the stop flag (0x20B9A4) is set; its acquire is where a
 * suspend parks it. KSN_IDLE_SPIN=1 keeps the spin. */
extern void sub_00130700_gen(void);
void sub_00130700(void)
{
    static int spin = -1;
    if (spin < 0) spin = getenv("KSN_IDLE_SPIN") && getenv("KSN_IDLE_SPIN")[0] == '1';
    while (!spin && MEM32(0x20B9A4) == 0) {
        int held = xbox_GuestCpuRelease(0 /* XBOX_GUEST_CPU_KERNEL */, 0);
        Sleep(2);
        if (held)
            xbox_GuestCpuAcquire();
    }
    sub_00130700_gen();
}

void sub_001307B0_enter(void)
{
    t_mwidle = 1;
}

/* [mw1] ... but only while main is in that push. On its own rounds the
 * idle thread takes the lock like the others: running a pass beside the
 * server's, it once read through a bad pointer (0x74000010, 2026-12-23).
 * KSN_MWIDLE_LOCK=0 lets it in always, as before. */
/* [mw2] The vsync thread (0x130B70) runs at 16, above the idle thread's
 * 15 in that push, so on the console it ran through it, and the idle
 * thread's pass waits on its work. Held out by main's lock, it never ran and
 * the three waited on each other (1 boot in 6, 2026-12-23). It goes in too
 * while main is in the push. */
void sub_00130B70_enter(void)
{
    t_vsync = 1;
}

extern void sub_00130690_gen(void);
void sub_00130690(void)
{
    InterlockedIncrement(&s_border);
    sub_00130690_gen();
    InterlockedDecrement(&s_border);
}

static void pass_take(void)
{
    DWORD me = GetCurrentThreadId();

    if (s_pass_owner == me) {
        s_pass_depth++;
        return;
    }
    if (!s_pass_ready || (t_mwidle && (s_border > 0 || s_mwidle_free))
        || (t_vsync && s_border > 0)
        || xbox_IrqlThisThreadBlocksDpcs()) {
        t_pass_bypass++;
        return;
    }
    if (!TryEnterCriticalSection(&s_pass_lock)) {
        int held = xbox_GuestCpuHeld();
        if (InterlockedIncrement(&s_pass_waits) <= 3)
            fprintf(stderr, "[KSN] CRI pass: thread %lu waits for thread %lu\n",
                    (unsigned long)me, (unsigned long)s_pass_owner);
        if (held) {
            xbox_GuestCpuRelease(0 /* XBOX_GUEST_CPU_KERNEL */, 0);
            xbox_GuestCpuBlocked();
        }
        {   /* a wait past 3 s names the owner, once per wait (diagnostic) */
            DWORD t0 = GetTickCount();
            int told = 0;
            while (!TryEnterCriticalSection(&s_pass_lock)) {
                if ((t_mwidle || t_vsync) && s_border > 0) {   /* [mw1] main now waits on us */
                    if (held)
                        xbox_GuestCpuAcquire();
                    t_pass_bypass++;
                    return;
                }
                Sleep(1);
                if (!told && GetTickCount() - t0 > 3000) {
                    told = 1;
                    fprintf(stderr, "[KSN] CRI pass: thread %lu waited 3 s for thread %lu"
                                    " (depth %d), CRI count %d nesting %d\n",
                            (unsigned long)me, (unsigned long)s_pass_owner, s_pass_depth,
                            (int)MEM32(0x20EAF0), (int)(int32_t)MEM32(0x20B984));
                    fflush(stderr);
                }
            }
        }
        if (held)
            xbox_GuestCpuAcquire();
    }
    s_pass_owner = me;
    s_pass_depth = 1;
}

static void pass_give(void)
{
    if (s_pass_owner == GetCurrentThreadId()) {
        if (--s_pass_depth == 0) {
            s_pass_owner = 0;
            LeaveCriticalSection(&s_pass_lock);
        }
    } else if (t_pass_bypass > 0) {
        t_pass_bypass--;
    }
}

/* [wh1] A thread blocked in a kernel wait lets go of the pass lock and
 * takes it back after, at the same depth. The lock stands for CRI's
 * priority-15 section, which on the console kept other threads off the CPU
 * only while its holder ran: blocked, it kept no one out. The vsync thread
 * (0x130B70) waits on an event inside the section, and holding the lock
 * there left main and the server waiting on it for good (3 boots in 10 after
 * the toolkit's file opens got faster, 2026-12-23). Called with the guest
 * CPU let go, so the take blocks on the host only. */
static __declspec(thread) int t_pass_parked;
static void pass_wait_hook(int begin)
{
    if (begin) {
        if (s_pass_owner == GetCurrentThreadId()) {
            t_pass_parked = s_pass_depth;
            s_pass_depth = 0;
            s_pass_owner = 0;
            LeaveCriticalSection(&s_pass_lock);
        }
    } else if (t_pass_parked) {
        EnterCriticalSection(&s_pass_lock);
        s_pass_owner = GetCurrentThreadId();
        s_pass_depth = t_pass_parked;
        t_pass_parked = 0;
    }
}

/* [fs1] CRI's file open step (0x001388F0), run by the server for each
 * file slot (0x2BE780, 0x154 bytes) waiting to open, divides the file size
 * by the slot's sector size (+8). Main fills a slot in steps: 0x137AE0
 * marks it, 0x138030 then writes 0x800 there. A server round between the
 * two saw a slot ready to open with a sector size of 0 and the game closed
 * on a divide by zero (0xC0000094, 3 boots in 64, 2026-12-23). A slot
 * without its sector size waits for the next round. */
extern void sub_001388F0_gen(void);
extern int xbox_KernelNoYield(int on);
static int s_fs_no_yield = 1;   /* KSN_FS_NOYIELD=0 turns [ny1] off */
void sub_001388F0(void)
{
    uint32_t slot = MEM32(g_esp + 4);
    if (slot && MEM32(slot + 8) == 0) {
        static volatile LONG told;
        if (InterlockedIncrement(&told) <= 5)
            fprintf(stderr, "[KSN] CRI file slot %08X not filled in yet: next round\n", slot);
        g_esp += 4;                                  /* ret */
        return;
    }
    /* [ny1] The guard above was not enough (2 boots in 24): the main
     * thread ran inside the open's own kernel calls and zeroed the size
     * between this check and the divide. The server runs the step through
     * without letting anyone in at a quick kernel call, as on the console. */
    int was = s_fs_no_yield ? xbox_KernelNoYield(1) : 0;
    sub_001388F0_gen();
    if (s_fs_no_yield)
        xbox_KernelNoYield(was);
}

extern void sub_001368C0_gen(void);
extern void sub_0012F810_gen(void);
extern void sub_0012F970_gen(void);
extern void sub_00145A60_gen(void);
extern void sub_00145CB0_gen(void);
void sub_001368C0(void) { pass_take(); sub_001368C0_gen(); pass_give(); }   /* the server pass */
void sub_0012F810(void) { pass_take(); sub_0012F810_gen(); pass_give(); }   /* stream start */
void sub_0012F970(void) { pass_take(); sub_0012F970_gen(); pass_give(); }   /* stream stop */
void sub_00145A60(void) { pass_take(); sub_00145A60_gen(); pass_give(); }   /* stream start (0x145AD0 resets) */
void sub_00145CB0(void) { pass_take(); sub_00145CB0_gen(); pass_give(); }   /* stream stop (0x145CE3 resets) */

/* CRI's own lock (sub_0013C330 / sub_0013C350) takes the same host lock:
 * one global nesting count, and enter (0x00130620) keeps the caller's old
 * priority in one global (0x2CA300). A second thread walking in while the
 * count is up leaves the first at 15 for good, and its next enter saves 15:
 * CRI's force-unlock loop (0x0013C370, "E02082301 : force unlocked") then
 * calls leave forever, at time-critical priority (2026-12-22). One lock for
 * both, so there is no order between two locks to deadlock on. */
extern void sub_0013C330_gen(void);
extern void sub_0013C350_gen(void);
void sub_0013C330(void) { pass_take(); sub_0013C330_gen(); }
void sub_0013C350(void) { sub_0013C350_gen(); pass_give(); }

/* And CRI's enter and leave themselves (they call the title's routines
 * through 0x20DC48 / 0x20DC50): nine places call enter directly, eight
 * leave, outside the lock above -- among them the vsync thread's own round
 * (0x0013A610 via 0x001335E0 / 0x00133600). */
extern void sub_00136510_gen(void);
extern void sub_00136530_gen(void);
void sub_00136510(void) { pass_take(); sub_00136510_gen(); }
void sub_00136530(void) { sub_00136530_gen(); pass_give(); }

/* Diagnostic: every ring buffer reset (0x00135FB0), with the thread, its
 * callers and the pass lock owner. KSN_RESET_LOG=1. */
void sub_00135FB0_enter(void)
{
    static int on = -1;
    static volatile LONG n;
    uint32_t sp = g_esp, i;
    if (on < 0) on = getenv("KSN_RESET_LOG") && getenv("KSN_RESET_LOG")[0] == '1';
    if (!on || InterlockedIncrement(&n) > 400) return;
    fprintf(stderr, "[KSN] reset ring %08X tid %lu cri count %d pass owner %lu:",
            MEM32(sp + 4), GetCurrentThreadId(), (int)MEM32(0x20EAF0),
            (unsigned long)s_pass_owner);
    for (i = 0; i < 0x100; i += 4) {
        uint32_t v = MEM32(sp + i);
        if (v >= 0x00011000u && v < 0x001D4000u) fprintf(stderr, " %08X", v);
    }
    fprintf(stderr, "\n");
}

/* [pw1] D3D's pushbuffer wait (0x001C1700) measures the GPU's distance to
 * a placeholder NOP from DMA GET; 8 KB or more away, it patches it into a
 * NOP with data 5, clears the event at device+0x1964 and sleeps on it, with
 * no timeout and no second look. Only that NOP's interrupt sets it. When the
 * walker had read the placeholder before the patch landed, the interrupt
 * never came and the game froze with the GPU idle (about 1 boot in 25,
 * 2026-12-23). A watchdog sets the event, as the interrupt would have, once
 * main has waited 200 ms, the event is still clear and the FIFO is empty
 * (GET == PUT): the GPU has read everything, so all the space D3D wants is
 * free. KSN_PB_WATCHDOG=0 turns it off. */
static volatile ULONGLONG s_pbwait_since;
extern void sub_001C1700_gen(void);
void sub_001C1700(void)
{
    s_pbwait_since = GetTickCount64();
    sub_001C1700_gen();
    s_pbwait_since = 0;
}

static DWORD WINAPI pb_watchdog(LPVOID arg)
{
    static LONG told;
    (void)arg;
    for (;;) {
        ULONGLONG since = s_pbwait_since;
        Sleep(20);
        if (since && since == s_pbwait_since && GetTickCount64() - since > 200) {
            uint32_t dev = MEM32(0x1CD8C8), regs, ev;
            if (!dev)
                continue;
            regs = MEM32(dev + 0x17BC);
            ev = dev + 0x1964;
            if (regs && MEM32(ev + 4) == 0 && MEM32(regs + 0x40) == MEM32(regs + 0x44)) {
                MEM32(ev + 4) = 1;
                if (InterlockedIncrement(&told) <= 5)
                    fprintf(stderr, "[KSN] pushbuffer wait: GPU idle at %08X and no interrupt"
                                    " after %llu ms: event set\n", MEM32(regs + 0x44),
                            (unsigned long long)(GetTickCount64() - since));
            }
        }
    }
    return 0;
}

void ksn_manual_init(void)
{
    s_fs_no_yield = !getenv("KSN_FS_NOYIELD") || getenv("KSN_FS_NOYIELD")[0] != '0';
    if (!getenv("KSN_PB_WATCHDOG") || getenv("KSN_PB_WATCHDOG")[0] != '0')
        CloseHandle(CreateThread(NULL, 0, pb_watchdog, NULL, 0, NULL));
    if (getenv("KSN_CRI_PASS") == NULL || getenv("KSN_CRI_PASS")[0] != '0') {
        InitializeCriticalSection(&s_pass_lock);
        s_mwidle_free = getenv("KSN_MWIDLE_LOCK") && getenv("KSN_MWIDLE_LOCK")[0] == '0';
        s_pass_ready = 1;
        if (!getenv("KSN_PASS_WAIT") || getenv("KSN_PASS_WAIT")[0] != '0')
            g_xbox_wait_hook = pass_wait_hook;
    }
    extern void (*g_xbox_spin_wait_hook)(uint32_t va);
    g_xbox_spin_wait_hook = ksn_spin_wait_hook;
}
