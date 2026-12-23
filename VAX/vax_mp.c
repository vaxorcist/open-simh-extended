/* vax_mp.c: one host process per simulated CPU (multiprocessor VAXen)

   Copyright (c) 2026, Ulli (open-simh-extended); written by Claude

   Permission is hereby granted, free of charge, to any person obtaining a
   copy of this software and associated documentation files (the "Software"),
   to deal in the Software without restriction, including without limitation
   the rights to use, copy, modify, merge, publish, distribute, sublicense,
   and/or sell copies of the Software, and to permit persons to whom the
   Software is furnished to do so, subject to the following conditions:

   The above copyright notice and this permission notice shall be included in
   all copies or substantial portions of the Software.

   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
   THE AUTHOR(S) BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
   IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
   CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

   Except as contained in this notice, the name(s) of the author(s) shall not be
   used in advertising or otherwise to promote the sale, use or other dealings
   in this Software without prior written authorization from the author(s).

   mp           CPU processes of the multiprocessor VAXen (VAX 8300, VAX
                8800 family, VAX 6000)

   23-Dec-2026  Ulli    First version (docs/SIMH_MP_processes_design.md,
                        steps S1 and S2: control block, CPU processes,
                        shared guest memory, atomic stores, interlock)

   How it works (SET CPU MP=PROCESSES; POSIX hosts):

   - Guest memory M is a shared memory segment (sim_shmem_open); the
     control block MP_CTL is another one.  Both are mapped before the CPU
     processes exist, so the processes inherit them.
   - Each time the simulator starts running (sim_instr), the primary
     process forks one process per secondary CPU (1 .. KA_NUM-1).  A fork
     copies the whole simulator, so a CPU process starts with exactly the
     configuration, registers and per-CPU state the primary has; nothing
     has to be passed to it.  It runs only its CPU: no SCP, no devices,
     no event queue of its own (it is emptied), no console.
   - The primary runs CPU 0, the devices and SCP as before.
   - When the run stops (Ctrl-E, breakpoint, error, a CPU process that
     stops), the primary sets stop_req; every CPU process stops at its
     next turn end, writes its per-CPU state (cpu_ctx[n], cpu_mp_run[n],
     its translation buffer and what the models register with
     mp_register_state) into the control block and exits.  The primary
     copies that state back.  So between runs (at sim>) the primary holds
     every CPU's state, as with MP=TURNS: EXAMINE, DEPOSIT, SAVE, RESTORE
     and every SET command work unchanged, and the next run's CPU
     processes see their result.
   - While CPU processes run, byte and word stores into guest memory are
     atomic merges (compare and swap on the longword, MP_MERGE), and the
     interlocked instructions hold one interlock (a spin lock in the
     control block, MP_ILOCK).

   Not yet (later steps of the design): device register accesses of a
   secondary (mailbox, S3), the time window (S4), the models' start, halt
   and interprocessor interrupts of a secondary (S6-S8).  Until then a
   secondary that the guest starts, halts or interrupts through the
   models' hardware makes the primary stop with a message (mp_route_check);
   SET CPU MPSTART starts one for tests.
*/

#include "vax_defs.h"

#if defined (VAX_MP)

#if (defined (__unix__) || defined (__APPLE__)) && defined (HAVE_SHM_OPEN) && \
    defined (__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4)
#define MP_HAVE_PROCESSES 1                             /* fork, shm_open, __sync */
#include <unistd.h>
#include <signal.h>
#include <sched.h>
#include <sys/types.h>
#include <sys/wait.h>
#if defined (__linux__)
#include <sys/prctl.h>
#endif
#endif

#define MP_MAGIC        0x564D5031                      /* "VMP1" */
#define MP_STATE_SIZE   (64 * 1024)                     /* per-CPU state hand-over */
#define MP_NSTATE       16                              /* registered state arrays */
#define MP_STOP_WAIT    10000                           /* ms for the CPU processes
                                                           to hand over and end */

#define MP_ST_NONE      0                               /* CPU process states */
#define MP_ST_RUN       1                               /* running its CPU */
#define MP_ST_HALT      2                               /* its CPU halted, waiting */
#define MP_ST_DONE      3                               /* state handed over, ending */

typedef struct {
    uint32          magic;
    int32           ppid;                               /* the primary process */
    volatile int32  stop_req;                           /* primary -> all: stop */
    volatile int32  any_stop;                           /* a CPU process stopped */
    volatile int32  ilock;                              /* interlock: 0 free, n + 1 */
    volatile int32  state[KA_NUM];                      /* MP_ST_xxx of CPU process n */
    volatile int32  reason[KA_NUM];                     /* why it stopped (t_stat) */
    volatile int32  pid[KA_NUM];                        /* its host process id */
    volatile int32  stop_pc[KA_NUM];                    /* its PC when it stopped */
    uint32          st_len[KA_NUM];                     /* bytes of state handed over */
    uint8           st[KA_NUM][MP_STATE_SIZE];          /* the state */
    } MP_CTL;

int32 mp_mode = MP_TURNS;
int32 mp_self = 0;
int32 mp_atomic = 0;
int32 mp_window = 100000;
int32 mp_ilock_held = 0;

static MP_CTL *mp_ctl = NULL;                           /* control block */
static SHMEM *mp_ctl_shm = NULL;
static SHMEM *mp_mem_shm = NULL;                        /* guest memory segment */
static uint32 *mp_mem_base = NULL;
static SHMEM *mp_mem_old_shm = NULL;                    /* the one it replaces, until */
static uint32 *mp_mem_old = NULL;                       /* its contents are copied */
static int32 mp_told = 0;                               /* mp_route_check message */
static int32 mp_mem_seq = 0;                            /* segment names */
static int32 mp_nruns = 0;                              /* runs with CPU processes */
static t_bool mp_cleanup_set = FALSE;

static struct {                                         /* per-CPU state arrays */
    uint8 *base;
    size_t size;
    } mp_st[MP_NSTATE];
static int32 mp_nst = 0;

extern CPU_CTX cpu_ctx[];
extern t_bool cpu_mp_run[];
extern int32 cur_cpu;
extern TLBENT cpu_stlb[KA_NUM][VA_TBSIZE], cpu_ptlb[KA_NUM][VA_TBSIZE];
extern void cpu_start (int32 cpu, uint32 addr);
extern void cpu_mp_save (void);

/* Per-CPU state: element n (elem_size bytes) of the array at base belongs
   to CPU n.  The CPU process of CPU n hands it back at the end of a run.
   The CPU core registers its own arrays at the first use. */

void mp_register_state (void *base, size_t elem_size)
{
int32 i;

for (i = 0; i < mp_nst; i++)
    if (mp_st[i].base == (uint8 *) base)                /* already there */
        return;
if (mp_nst >= MP_NSTATE)
    return;
mp_st[mp_nst].base = (uint8 *) base;
mp_st[mp_nst].size = elem_size;
mp_nst++;
}

static void mp_register_core (void)
{
mp_register_state (cpu_ctx, sizeof (CPU_CTX));
mp_register_state (cpu_mp_run, sizeof (t_bool));
mp_register_state (cpu_stlb, sizeof (cpu_stlb[0]));
mp_register_state (cpu_ptlb, sizeof (cpu_ptlb[0]));
}

#if defined (MP_HAVE_PROCESSES)

/* Segments: names unique per primary process */

static void mp_cleanup (void)                           /* at exit (primary only) */
{
if ((mp_ctl == NULL) || (mp_ctl->ppid != (int32) getpid ()))
    return;
if (mp_mem_old_shm != NULL) {
    sim_shmem_close (mp_mem_old_shm);
    mp_mem_old_shm = NULL;
    }
if (mp_mem_shm != NULL) {
    sim_shmem_close (mp_mem_shm);
    mp_mem_shm = NULL;
    }
sim_shmem_close (mp_ctl_shm);
mp_ctl_shm = NULL;
mp_ctl = NULL;
}

static t_stat mp_ctl_open (void)
{
char name[64];
void *addr;
t_stat r;

if (mp_ctl != NULL)
    return SCPE_OK;
snprintf (name, sizeof (name), "simh-vaxmp-%d-ctl", (int) getpid ());
if ((r = sim_shmem_open (name, sizeof (MP_CTL), &mp_ctl_shm, &addr)) != SCPE_OK)
    return r;
mp_ctl = (MP_CTL *) addr;
memset (mp_ctl, 0, sizeof (MP_CTL));
mp_ctl->magic = MP_MAGIC;
mp_ctl->ppid = (int32) getpid ();
if (!mp_cleanup_set) {
    atexit (mp_cleanup);
    mp_cleanup_set = TRUE;
    }
return SCPE_OK;
}

/* Guest memory: calloc'ed with MP=TURNS, a shared segment with
   MP=PROCESSES (one at a time: SET CPU nM makes a new one) */

static uint32 *mp_mem_shared (uint32 size)
{
char name[64];
SHMEM *shm;
void *addr;

snprintf (name, sizeof (name), "simh-vaxmp-%d-mem%d", (int) getpid (), (int) mp_mem_seq++);
if (sim_shmem_open (name, (size_t) size, &shm, &addr) != SCPE_OK)
    return NULL;
memset (addr, 0, (size_t) size);
if (mp_mem_old_shm != NULL)                             /* (a left-over one) */
    sim_shmem_close (mp_mem_old_shm);
mp_mem_old_shm = mp_mem_shm;                            /* the previous one stays */
mp_mem_old = mp_mem_base;                               /* until mp_mem_free */
mp_mem_shm = shm;
mp_mem_base = (uint32 *) addr;
return mp_mem_base;
}
#endif

uint32 *mp_mem_alloc (uint32 size)
{
#if defined (MP_HAVE_PROCESSES)
if (mp_mode == MP_PROCESSES)
    return mp_mem_shared (size);
#endif
return (uint32 *) calloc (size >> 2, sizeof (uint32));
}

void mp_mem_free (uint32 *mem)
{
if (mem == NULL)
    return;
#if defined (MP_HAVE_PROCESSES)
if ((mem == mp_mem_old) && (mp_mem_old_shm != NULL)) {  /* the replaced segment */
    sim_shmem_close (mp_mem_old_shm);
    mp_mem_old_shm = NULL;
    mp_mem_old = NULL;
    return;
    }
if (mem == mp_mem_base)                                 /* (the current one: never) */
    return;
#endif
free (mem);
}

/* SET CPU MP=TURNS|PROCESSES: moves guest memory between calloc and the
   shared segment (only at sim>, where the primary holds every CPU) */

t_stat mp_set_mode (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 nmode;
uint32 *nM;

if (cptr == NULL)
    return sim_messagef (SCPE_ARG, "SET CPU MP=TURNS or MP=PROCESSES\n");
if (MATCH_CMD (cptr, "TURNS") == 0)
    nmode = MP_TURNS;
else if (MATCH_CMD (cptr, "PROCESSES") == 0)
    nmode = MP_PROCESSES;
else
    return sim_messagef (SCPE_ARG, "SET CPU MP=TURNS or MP=PROCESSES\n");
if (nmode == mp_mode)
    return SCPE_OK;
#if defined (MP_HAVE_PROCESSES)
if (nmode == MP_PROCESSES) {
    t_stat r = mp_ctl_open ();

    if (r != SCPE_OK)
        return r;
    mp_mode = MP_PROCESSES;
    nM = mp_mem_alloc ((uint32) MEMSIZE);
    if (nM == NULL) {
        mp_mode = MP_TURNS;
        return sim_messagef (SCPE_MEM, "No shared memory segment of %u bytes for the guest memory\n",
                             (uint32) MEMSIZE);
        }
    memcpy (nM, M, (size_t) MEMSIZE);
    free (M);                                           /* (calloc'ed) */
    M = nM;
    mp_register_core ();
    return SCPE_OK;
    }
nM = (uint32 *) calloc (((uint32) MEMSIZE) >> 2, sizeof (uint32));
if (nM == NULL)
    return SCPE_MEM;
memcpy (nM, M, (size_t) MEMSIZE);
mp_mode = MP_TURNS;
M = nM;
sim_shmem_close (mp_mem_shm);                           /* the shared segment goes */
mp_mem_shm = NULL;
mp_mem_base = NULL;
return SCPE_OK;
#else
return sim_messagef (SCPE_NOFNC, "MP=PROCESSES needs a POSIX host with shared memory\n");
#endif
}

/* SET CPU MPWINDOW=n: the time window of the CPU processes (instructions;
   used from step S4 on) */

t_stat mp_set_window (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
t_stat r;
int32 w;

if (cptr == NULL)
    return SCPE_ARG;
w = (int32) get_uint (cptr, 10, 100000000, &r);
if ((r != SCPE_OK) || (w < 1000))
    return sim_messagef (SCPE_ARG, "MPWINDOW: 1000 to 100000000 instructions\n");
mp_window = w;
return SCPE_OK;
}

/* SET CPU MPSTART=n:address: start halted secondary n at address (kernel
   mode, interrupt stack, IPL 31, memory management off), as its console
   would.  A test aid for both modes; the guest starts its secondaries
   through the models' consoles. */

t_stat mp_set_start (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
char gbuf[CBUFSIZE];
t_stat r;
int32 n;
uint32 a;

if (cptr == NULL)
    return sim_messagef (SCPE_ARG, "SET CPU MPSTART=n:address\n");
cptr = get_glyph (cptr, gbuf, ':');
n = (int32) get_uint (gbuf, 10, KA_NUM - 1, &r);
if ((r != SCPE_OK) || (n < 1) || (*cptr == 0))
    return sim_messagef (SCPE_ARG, "SET CPU MPSTART=n:address (n = 1 to %d)\n", KA_NUM - 1);
a = (uint32) get_uint (cptr, 16, 0xFFFFFFFF, &r);
if (r != SCPE_OK)
    return sim_messagef (SCPE_ARG, "MPSTART: bad address %s\n", cptr);
if (cpu_mp_run[n])
    return sim_messagef (SCPE_NOFNC, "MPSTART: CPU %d is running\n", n);
cpu_start (n, a);
return SCPE_OK;
}

/* SHOW CPU MP */

t_stat mp_show (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
static const char *stn[] = { "-", "running", "halted", "ended" };
int32 n;

fprintf (st, "MP=%s, MPWINDOW=%d", (mp_mode == MP_PROCESSES)? "PROCESSES": "TURNS", mp_window);
if (mp_mode == MP_PROCESSES)
    fprintf (st, ", %d run(s) with CPU processes", mp_nruns);
fprintf (st, "\n");
for (n = 1; n < KA_NUM; n++) {
    fprintf (st, "  CPU %d: %s", n, cpu_mp_run[n]? "running": "halted");
    if ((mp_mode == MP_PROCESSES) && (mp_ctl != NULL) && mp_ctl->pid[n])
        fprintf (st, ", last process %d (%s, %s)", (int) mp_ctl->pid[n],
                 stn[mp_ctl->state[n] & 3], sim_error_text (mp_ctl->reason[n]));
    fprintf (st, "\n");
    }
return SCPE_OK;
}

void mp_help (FILE *st)
{
fprintf (st, "Multiprocessing on the host (experimental)\n\n");
fprintf (st, "   sim> SET CPU MP=TURNS                the CPUs take turns in this\n");
fprintf (st, "                                        process (default)\n");
fprintf (st, "   sim> SET CPU MP=PROCESSES            every secondary CPU runs in a host\n");
fprintf (st, "                                        process of its own (Linux, macOS)\n");
fprintf (st, "   sim> SET CPU MPWINDOW=n              most instructions a CPU process may\n");
fprintf (st, "                                        run ahead of the slowest (default\n");
fprintf (st, "                                        100000)\n");
fprintf (st, "   sim> SET CPU MPSTART=n:address       start halted secondary n at address\n");
fprintf (st, "                                        (kernel, IPL 31, memory management\n");
fprintf (st, "                                        off; for tests)\n");
fprintf (st, "   sim> SHOW CPU MP                     mode, window and the CPU processes\n\n");
fprintf (st, "With MP=PROCESSES guest memory is shared between the processes; byte\n");
fprintf (st, "and word stores and the interlocked instructions are atomic.  The CPU\n");
fprintf (st, "processes exist while the simulator runs; at sim> this process holds\n");
fprintf (st, "every CPU again, so EXAMINE, DEPOSIT, SAVE and RESTORE work as with\n");
fprintf (st, "MP=TURNS.  Not yet done: device register accesses of a secondary, the\n");
fprintf (st, "time window, and the start, halt and interprocessor interrupts of a\n");
fprintf (st, "secondary by the guest: a guest that uses them stops the simulator\n");
fprintf (st, "with a message (docs/SIMH_MP_processes_design.md).\n\n");
}

/* Atomic merge of (val & mask) into the longword at p */

void mp_merge (uint32 *p, uint32 mask, uint32 val)
{
#if defined (MP_HAVE_PROCESSES)
uint32 o, n;

do {
    o = *(volatile uint32 *) p;
    n = (o & ~mask) | (val & mask);
    } while (!__sync_bool_compare_and_swap (p, o, n));
#else
*p = (*p & ~mask) | (val & mask);
#endif
}

/* The interlock of the interlocked instructions */

void mp_ilock_take (void)
{
#if defined (MP_HAVE_PROCESSES)
int32 spins = 0;

if (mp_ilock_held)
    return;
while (!__sync_bool_compare_and_swap (&mp_ctl->ilock, 0, mp_self + 1)) {
    if (++spins > 1000) {                               /* the holder may be */
        sched_yield ();                                 /* descheduled */
        spins = 0;
        }
    }
mp_ilock_held = 1;
#endif
}

void mp_ilock_release (void)
{
#if defined (MP_HAVE_PROCESSES)
if (!mp_ilock_held)
    return;
mp_ilock_held = 0;
__sync_lock_release (&mp_ctl->ilock);                   /* with a barrier */
#endif
}

#if defined (MP_HAVE_PROCESSES)

/* CPU process n: from the fork on it runs only CPU n */

static void mp_child_init (int32 n)
{
mp_self = n;
signal (SIGINT, SIG_IGN);                               /* Ctrl-E is the primary's */
#if defined (SIGTSTP)
signal (SIGTSTP, SIG_IGN);
#endif
#if defined (__linux__)
prctl (PR_SET_PDEATHSIG, SIGKILL);                      /* ends with the primary */
#endif
if (getppid () != (pid_t) mp_ctl->ppid)                 /* primary already gone? */
    _exit (0);
while (sim_clock_queue != QUEUE_LIST_END) {             /* no devices, no events: */
    UNIT *uptr = sim_clock_queue;                       /* unlink the copies (not */
                                                        /* sim_cancel: it would act */
    sim_clock_queue = uptr->next;                       /* on the devices' threads) */
    uptr->next = NULL;
    }
AIO_INIT;                                               /* its own asynch queue lock */
sim_interval = 1000000;
sim_deb = NULL;                                         /* no output from here */
sim_log = NULL;
mp_ctl->state[n] = cpu_mp_run[n]? MP_ST_RUN: MP_ST_HALT;
}

#endif

/* sim_instr entry: with MP=PROCESSES the primary starts one process per
   secondary CPU.  Returns in the primary (mp_self 0) and in every CPU
   process (mp_self n). */

t_stat mp_run_start (void)
{
#if defined (MP_HAVE_PROCESSES)
int32 n;
pid_t pid;

if ((mp_mode != MP_PROCESSES) || (mp_self != 0))
    return SCPE_OK;
if (mp_ctl_open () != SCPE_OK)
    return SCPE_IERR;
mp_register_core ();
mp_ctl->stop_req = 0;
mp_ctl->any_stop = 0;
mp_ctl->ilock = 0;
mp_told = 0;
mp_atomic = 1;                                          /* the processes inherit it */
fflush (stdout);
fflush (stderr);
if (sim_log)
    fflush (sim_log);
if (sim_deb)
    fflush (sim_deb);
for (n = 1; n < KA_NUM; n++) {
    mp_ctl->state[n] = MP_ST_NONE;
    mp_ctl->reason[n] = 0;
    mp_ctl->st_len[n] = 0;
    pid = fork ();
    if (pid == 0) {                                     /* CPU process n */
        mp_child_init (n);
        return SCPE_OK;
        }
    if (pid < 0) {                                      /* no process: stop the */
        int32 err = errno;                              /* ones already started */

        mp_ctl->pid[n] = 0;
        mp_run_end (SCPE_OK);
        return sim_messagef (SCPE_IERR, "MP: no host process for CPU %d: %s\n", n, strerror (err));
        }
    mp_ctl->pid[n] = (int32) pid;
    }
mp_nruns++;
#endif
return SCPE_OK;
}

/* A stop request?  Primary: a CPU process stopped by itself (its reason),
   or ended without handing over.  CPU process: the primary asks. */

t_stat mp_poll (void)
{
#if defined (MP_HAVE_PROCESSES)
static int32 cnt = 0;
int32 n;

if (!mp_atomic)
    return SCPE_OK;
if (mp_self != 0)
    return mp_ctl->stop_req? SCPE_STOP: SCPE_OK;
if (mp_ctl->any_stop) {
    for (n = 1; n < KA_NUM; n++)
        if ((mp_ctl->state[n] == MP_ST_DONE) && (mp_ctl->reason[n] != SCPE_STOP)) {
            sim_printf ("\r\n%%SIM-INFO: CPU %d stopped: %s, PC=%08X\r\n", n,
                        sim_error_text (mp_ctl->reason[n]), mp_ctl->stop_pc[n]);
            return mp_ctl->reason[n];
            }
    return SCPE_STOP;
    }
if ((++cnt & 0x3FF) == 0) {                             /* now and then: a CPU */
    int status;                                         /* process that died? */
    pid_t pid = waitpid (-1, &status, WNOHANG);

    if (pid > 0) {
        for (n = 1; n < KA_NUM; n++)
            if (mp_ctl->pid[n] == (int32) pid) {
                if (mp_ctl->state[n] != MP_ST_DONE) {
                    mp_ctl->pid[n] = 0;                 /* reaped */
                    sim_printf ("\r\n%%SIM-ERROR: the process of CPU %d (%d) ended without handing over its state\r\n",
                                n, (int) pid);
                    return SCPE_IERR;
                    }
                mp_ctl->pid[n] = -mp_ctl->pid[n];       /* reaped, done */
                }
        }
    }
#endif
return SCPE_OK;
}

/* CPU process: hand the CPU's state over and end.  The caller has put the
   PSL together; the CPU's registers are in the globals. */

void mp_child_exit (t_stat reason)
{
#if defined (MP_HAVE_PROCESSES)
int32 n = mp_self, i;
uint32 len = 0;

MP_IUNLOCK;
mp_ctl->stop_pc[n] = PC;
cpu_mp_save ();                                         /* globals -> cpu_ctx[n] */
for (i = 0; i < mp_nst; i++) {
    if ((len + mp_st[i].size) > MP_STATE_SIZE)          /* (checked at registration */
        break;                                          /* in practice: small) */
    memcpy (&mp_ctl->st[n][len], mp_st[i].base + (n * mp_st[i].size), mp_st[i].size);
    len = len + (uint32) mp_st[i].size;
    }
mp_ctl->st_len[n] = len;
mp_ctl->reason[n] = (int32) reason;
__sync_synchronize ();
mp_ctl->state[n] = MP_ST_DONE;
if (reason != SCPE_STOP)                                /* stopped by itself: */
    mp_ctl->any_stop = 1;                               /* the primary stops all */
_exit (0);                                              /* no atexit handlers, no */
#endif                                                  /* stdio flush of the copy */
}

/* CPU process: its CPU is halted.  Wait for the end of the run (the start
   of a halted secondary by the guest comes with steps S6-S8). */

void mp_child_halted (void)
{
#if defined (MP_HAVE_PROCESSES)
mp_ctl->state[mp_self] = MP_ST_HALT;
for ( ;; ) {
    if (mp_ctl->stop_req)
        mp_child_exit (SCPE_STOP);
    if (getppid () != (pid_t) mp_ctl->ppid)             /* primary gone */
        _exit (0);
    sim_os_ms_sleep (1);
    }
#endif
}

/* Primary, end of a run: stop the CPU processes and take their state */

t_stat mp_run_end (t_stat reason)
{
#if defined (MP_HAVE_PROCESSES)
int32 n, i, waited;
uint32 len;
t_bool all;
int status;

if ((mp_self != 0) || !mp_atomic)
    return reason;
__sync_synchronize ();
mp_ctl->stop_req = 1;
for (waited = 0; ; waited++) {                          /* all handed over? */
    all = TRUE;
    for (n = 1; n < KA_NUM; n++)
        if ((mp_ctl->pid[n] > 0) && (mp_ctl->state[n] != MP_ST_DONE))
            all = FALSE;
    if (all || (waited >= MP_STOP_WAIT))
        break;
    sim_os_ms_sleep (1);
    }
__sync_synchronize ();
for (n = 1; n < KA_NUM; n++) {
    if (mp_ctl->pid[n] == 0)
        continue;
    if (mp_ctl->state[n] == MP_ST_DONE) {               /* take its state */
        for (i = 0, len = 0; (i < mp_nst) && (len < mp_ctl->st_len[n]); i++) {
            memcpy (mp_st[i].base + (n * mp_st[i].size), &mp_ctl->st[n][len], mp_st[i].size);
            len = len + (uint32) mp_st[i].size;
            }
        }
    else {
        if (mp_ctl->pid[n] > 0)
            kill ((pid_t) mp_ctl->pid[n], SIGKILL);
        sim_printf ("\r\n%%SIM-ERROR: the process of CPU %d did not hand over its state; CPU %d keeps its state of the start of the run\r\n",
                    n, n);
        if (reason == SCPE_OK)
            reason = SCPE_IERR;
        }
    if (mp_ctl->pid[n] > 0)
        waitpid ((pid_t) mp_ctl->pid[n], &status, 0);   /* reap it */
    else if (mp_ctl->pid[n] < 0)
        mp_ctl->pid[n] = -mp_ctl->pid[n];               /* (reaped by mp_poll) */
    }
mp_ctl->stop_req = 0;
mp_ctl->any_stop = 0;
mp_ctl->ilock = 0;
mp_ilock_held = 0;
mp_atomic = 0;
#endif
return reason;
}

/* Primary: a model's hardware acts on secondary cpu (start, halt,
   interprocessor interrupt, its registers) while CPU processes run.  That
   is routed in steps S6-S8; until then the run stops here.  Returns TRUE
   if the caller must not act (the run stops). */

t_bool mp_route_check (const char *what, int32 cpu)
{
extern int32 cpu_astop;

if (!mp_atomic || (mp_self != 0) || (cpu == 0))
    return FALSE;
if (!mp_told) {
    sim_printf ("\r\n%%SIM-INFO: MP=PROCESSES: %s of CPU %d is not yet done in its own process; stopping (SET CPU MP=TURNS to run this guest)\r\n",
                what, cpu);
    mp_told = 1;
    }
cpu_astop = 1;
return TRUE;
}

#endif
