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

   23-Dec-2026  Ulli    Per-CPU parts of structures in the hand-over and
                        the abort state (mp_register_state_part,
                        mp_register_abort_state_cpu); model hooks
                        mp_io_local, mp_publish, mp_call (MP_CALL); the
                        translation buffers are invalidated at the end of
                        a run instead of handed over (they did not fit:
                        64 KB per CPU), an oversized registration is
                        refused; the halt note carries the PSL; console
                        deposits and a start that a halted CPU process
                        did not take before the run ended go into its
                        state at the end of the run (VAX 6400: D/G and
                        START came in different runs, the secondaries
                        started with SP 0); debug output of a CPU process
                        to a file of its own (<debug file>-cpuN)
   24-Dec-2026  Ulli    SHOW CPU MP and HELP: MPIDLE (vax_cpu.c)
   24-Dec-2026  Ulli    T7/T8: a CPU process's stop shows the simulator's
                        stop message (Breakpoint, not "Error 2"); shared
                        segments of a simulator that was killed are removed
                        by the next one (mp_clean_stale)
   24-Dec-2026  Ulli    A CPU process's simulated time goes on from the
                        primary's at the fork (debug time stamps, known
                        issue 238)
   24-Dec-2026  Ulli    Step S4, the time window: each process counts its
                        instructions (icount); one that is more than
                        MPWINDOW instructions ahead of the slowest CPU in
                        the window waits, giving the host core to the one
                        behind; halted CPUs and CPUs waiting for the
                        primary are not in the window, and one that comes
                        back starts at the slowest count; SET CPU
                        MPWINDOW=0 switches it off; SHOW CPU MP gives the
                        waits
   24-Dec-2026  Ulli    Shared state copied with its exact size (the size
                        rounded to 8 overwrote the next variable: the VAX
                        8300's KA1 ICCS was lost); MTPR/MFPR V and C bits of
                        an IPR the primary does are handed back (KA820
                        RXCD); HELP: 8300 done; HELP: VAX 6600 done
   23-Dec-2026  Ulli    Step S3 and the shared part of S6-S8: the I/O
                        mailbox, shared interrupt flags (mp_share), timer
                        units of the secondaries (mp_register_unit), the
                        machine check state of a failed access, the start
                        and halt of a secondary by the guest across the
                        processes; the primary does not idle while CPU
                        processes run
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

   - The I/O mailbox (step S3): a CPU process does not have the devices,
     so every access it makes to I/O space (MP_READIO ... MP_WRITEREGU in
     vax_mmu.h) and to the IPRs the model routes (the consoles of the
     secondaries, system registers) is put into its mailbox and carried
     out by the primary, which polls the mailboxes at its turn ends, with
     cur_cpu set to the asking CPU.  An abort there (machine check,
     reserved operand) is caught and raised again in the CPU process,
     with the model state the machine check frame needs
     (mp_register_abort_state).
   - Interrupt flags one CPU sets for another (interprocessor interrupts,
     the console's interrupts of a secondary) live, while the CPU
     processes run, in a pool in the control block (mp_share: the model
     reaches them through a pointer that points to its own array at sim>
     and into the pool during a run).
   - Start and halt of a secondary by the guest: the console's deposits
     and start (cpu_setreg, cpu_start) reach the CPU process through the
     control block; a secondary that halts tells the primary, which runs
     the model's console code for it (rxcd_halt); a halt the primary's
     hardware requests (cpu_mp_stop) is done by the CPU process.
   - Timer units of a secondary (mp_register_unit) run in its process:
     the primary takes them out of its event queue for the run and puts
     them back, with the time left, at its end.

   Not yet: the time window (S4); the primary does not idle while CPU
   processes run (they would wait for its mailbox service).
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
#include <sys/mman.h>
#include <dirent.h>
#include <errno.h>
#endif
#endif

#define MP_MAGIC        0x564D5031                      /* "VMP1" */
#define MP_STATE_SIZE   (64 * 1024)                     /* per-CPU state hand-over */
                                                        /* (registrations beyond it
                                                           are refused) */
#define MP_NSTATE       32                              /* registered state arrays */
#define MP_POOL_SIZE    (16 * 1024)                     /* shared flags (mp_share) */
#define MP_NSHARE       32
#define MP_NUNIT        8                               /* timer units per CPU */
#define MP_ABST_SIZE    256                             /* abort state of an access */
#define MP_NABST        8
#define MP_STOP_WAIT    10000                           /* ms for the CPU processes
                                                           to hand over and end */

#define MP_ST_NONE      0                               /* CPU process states */
#define MP_ST_RUN       1                               /* running its CPU */
#define MP_ST_HALT      2                               /* its CPU halted, waiting */
#define MP_ST_DONE      3                               /* state handed over, ending */

typedef struct {                                        /* one per CPU process */
    volatile int32  req;                                /* request number (CPU) */
    volatile int32  done;                               /* answered (primary) */
    int32           op, a, val, lnt;                    /* MP_RIO ... MP_WIPR */
    int32           res;                                /* read result */
    int32           abortval;                           /* abort in the access */
    int32           p1, p2, mva, mref;                  /* its parameters */
    int32           ccvc;                               /* MTPR/MFPR V and C bits */
    uint8           abst[MP_ABST_SIZE];                 /* model abort state */
    } MP_MBOX;

/* Interprocessor interrupts to one CPU (mp_ipi_post): seq counts the IPIs
   sent to it, ack is the count it has taken notice of (MP_IPI_GRACE of its
   instructions after it saw it, or at once while it waits).  One cache
   line per CPU: the target reads seq at every instruction. */

typedef struct {
    volatile uint32 seq;
    volatile uint32 ack;
    volatile uint32 waits;                              /* sent by this CPU: waits */
    volatile uint32 tmo;                                /* and of them timed out */
    uint32          pad[12];
    } MP_IPI;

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
    MP_MBOX         mbox[KA_NUM];                       /* I/O mailboxes */
    volatile int32  start_req[KA_NUM];                  /* primary: start CPU n */
    uint32          start_mask[KA_NUM];                 /* registers deposited */
    int32           start_reg[KA_NUM][16];
    volatile int32  halt_req[KA_NUM];                   /* primary: halt (code + 1) */
    volatile int32  note_halt[KA_NUM];                  /* CPU n halted (code + 1) */
    int32           note_pc[KA_NUM];
    int32           note_psl[KA_NUM];
    int32           unit_t[KA_NUM][MP_NUNIT];           /* timer units: time left */
    volatile uint32 icount[KA_NUM];                     /* time window: instructions */
    volatile int32  part[KA_NUM];                       /* in the window (running, */
                                                        /* not waiting for the */
                                                        /* primary) */
    volatile uint32 wwaits[KA_NUM];                     /* waits at the window */
    MP_IPI          ipi[KA_NUM];                        /* interprocessor interrupts */
                                                        /* to CPU n (mp_ipi_post) */
    uint8           pool[MP_POOL_SIZE];                 /* shared flags */
    uint8           st[KA_NUM][MP_STATE_SIZE];          /* the state */
    } MP_CTL;

int32 mp_mode = MP_TURNS;
int32 mp_self = 0;
int32 mp_atomic = 0;
int32 mp_window = 100000;
int32 mp_ilock_held = 0;
int32 mp_model_ok = 0;                                  /* set by the models that are
                                                           ready (VAX 8800 family) */

static MP_CTL *mp_ctl = NULL;                           /* control block */

/* Prompt interprocessor interrupts (known issue 243, Ulli 2026-12-24): a
   CPU that sends an IPI to another CPU calls cpu_mp_ipi (vax_cpu.c); with
   CPU processes running that counts it here, and the target's process
   compares the count with the last one it saw at every instruction
   (vax_cpu.c), so it re-evaluates its interrupts at once instead of at the
   end of its turn.  mp_ipi_seq points to the control block's counts while
   it exists, else to a dummy. */

static volatile uint32 mp_ipi_dummy[KA_NUM];
volatile uint32 *mp_ipi_seq = mp_ipi_dummy;             /* &ipi[0].seq (or the dummy); */
                                                        /* stride MP_IPI_STRIDE */
uint32 mp_ipi_seen = 0;                                 /* this process's CPU: the */
                                                        /* last count it saw */
int32 mp_ipi_grace = 0;                                 /* its instructions until it */
                                                        /* acknowledges it */
uint32 mp_ipi_timeouts = 0;                             /* this process: waits for an */
                                                        /* acknowledgement that timed */
                                                        /* out (SHOW CPU MP: primary) */

/* The target: acknowledge what it has seen (at the end of the grace, or at
   once in a wait loop of its own) */

void mp_ipi_ack (void)
{
#if defined (MP_HAVE_PROCESSES)
if (mp_ctl == NULL)
    return;
mp_ipi_seen = mp_ctl->ipi[mp_self].seq;
mp_ipi_grace = 0;
__sync_synchronize ();
mp_ctl->ipi[mp_self].ack = mp_ipi_seen;
#endif
}

/* The sender (with CPU processes running): count the IPI for CPU n; unless
   the sender is the primary answering a CPU process's request (cur_cpu is
   that CPU then) or n is the primary, wait until n has acknowledged it, at
   most MP_IPI_WAIT ms: a CPU process does not see an IPI before the host
   runs it, while on the hardware the target takes it within about a
   microsecond and both go on at the same speed (known issue 243: VMS
   V4.7's STOP/CPU relies on this). */

void mp_ipi_post (int32 n)
{
#if defined (MP_HAVE_PROCESSES)
uint32 v;
int32 spins = 0;
uint32 t0;

if ((n < 0) || (n >= KA_NUM) || (mp_ctl == NULL))
    return;
v = __sync_add_and_fetch (&mp_ctl->ipi[n].seq, 1);     /* (a full barrier: the */
                                                        /* request is set before) */
if ((n == 0) || (n == mp_self) || (cur_cpu != mp_self) || /* no wait: the primary is */
    (mp_ctl->pid[n] <= 0))                              /* the target, or answers a */
    return;                                             /* request; no process */
t0 = sim_os_msec ();
mp_ctl->ipi[mp_self].waits++;
while ((int32) (mp_ctl->ipi[n].ack - v) < 0) {
    if (mp_ctl->stop_req || mp_ctl->any_stop ||         /* the end of the run, */
        (mp_ctl->state[n] != MP_ST_RUN))                /* the target not running */
        return;
    if (mp_ctl->ipi[mp_self].seq != mp_ipi_seen)        /* one for this CPU meanwhile: */
        mp_ipi_ack ();                                  /* (two that IPI each other) */
    if ((++spins & 0x3F) == 0) {
        sched_yield ();
        if ((sim_os_msec () - t0) >= MP_IPI_WAIT) {
            mp_ipi_timeouts++;
            mp_ctl->ipi[mp_self].tmo++;
            return;
            }
        }
    }
#endif
}
static SHMEM *mp_ctl_shm = NULL;
static SHMEM *mp_mem_shm = NULL;                        /* guest memory segment */
static uint32 *mp_mem_base = NULL;
static SHMEM *mp_mem_old_shm = NULL;                    /* the one it replaces, until */
static uint32 *mp_mem_old = NULL;                       /* its contents are copied */
static int32 mp_told = 0;                               /* mp_route_check message */
static int32 mp_mem_seq = 0;                            /* segment names */
static int32 mp_nruns = 0;                              /* runs with CPU processes */
static char mp_deb_last[CBUFSIZE] = "";                 /* debug file of the last run */
static t_bool mp_deb_fresh = FALSE;                     /* a new one: CPU files anew */

/* The debug file of CPU process n: the primary's name with -cpuN added
   (simh-cpuN.dbg when the primary's debug output goes to the console) */

static void mp_deb_name (char *nm, int32 n)
{
if ((mp_deb_last[0] == 0) || !strcmp (mp_deb_last, "STDOUT") ||
    !strcmp (mp_deb_last, "STDERR") || !strcmp (mp_deb_last, "LOG"))
    sprintf (nm, "simh-cpu%d.dbg", mp_cpu_name (n));
else sprintf (nm, "%s-cpu%d", mp_deb_last, mp_cpu_name (n));
}
static t_bool mp_cleanup_set = FALSE;

static struct {                                         /* per-CPU state arrays */
    uint8 *base;
    size_t stride;                                      /* element n at base + n * */
    size_t size;                                        /* stride, size bytes */
    } mp_st[MP_NSTATE];
static int32 mp_nst = 0;
static size_t mp_st_total = 0;

static struct {                                         /* shared flags */
    void **pptr;
    void *home;
    size_t size;
    size_t off;                                         /* in the pool */
    } mp_sh[MP_NSHARE];
static int32 mp_nsh = 0;
static size_t mp_pool_used = 0;

static struct {                                         /* timer units */
    UNIT *uptr;
    int32 cpu;
    int32 k;                                            /* its slot in unit_t */
    } mp_un[KA_NUM * MP_NUNIT];
static int32 mp_nun = 0;

static struct {                                         /* abort state */
    uint8 *ptr;
    size_t stride;                                      /* 0: one global; else */
    size_t size;                                        /* element n of an array */
    } mp_ab[MP_NABST];
static int32 mp_nab = 0;

int32 (*mp_cpu_num)(int32 n) = NULL;                    /* model: context -> the guest's */
int32 (*mp_cpu_count)(void) = NULL;                     /* CPU number; its CPUs */

int32 mp_cpu_name (int32 n)                             /* what messages call CPU n */
{
return mp_cpu_num? mp_cpu_num (n): n;
}

static int32 mp_ncpu (void)                             /* the model's CPUs */
{
int32 c = mp_cpu_count? mp_cpu_count (): KA_NUM;

return ((c < 1) || (c > KA_NUM))? KA_NUM: c;
}

int32 (*mp_io_local)(int32 op, uint32 pa) = NULL;       /* model: done in the CPU
                                                           process itself */
void (*mp_publish)(void) = NULL;                        /* model: primary, turn end */
int32 (*mp_call)(int32 a, int32 b) = NULL;              /* model: MP_CALL in the
                                                           primary */

extern CPU_CTX cpu_ctx[];
extern t_bool cpu_mp_run[];
extern int32 cpu_mp_quantum;                            /* instructions per turn */
extern int32 cpu_mp_bkany;                              /* breakpoint passes of the */
extern t_bool cpu_mp_bkskip[];                          /* CPUs (vax_cpu.c, known */
extern uint32 cpu_mp_bkpc[];                            /* issue 244) */
extern int32 cur_cpu;
extern int32 cpu_mp_idle;                               /* SET CPU MPIDLE (vax_cpu.c) */
extern TLBENT cpu_stlb[KA_NUM][VA_TBSIZE], cpu_ptlb[KA_NUM][VA_TBSIZE];
extern void cpu_start (int32 cpu, uint32 addr);
extern void cpu_mp_save (void);
extern int32 cpu_mp_qleft;
extern jmp_buf save_env;
extern int32 p1, p2;
extern int32 mchk_va, mchk_ref;
extern void rxcd_halt (int32 cpu, int32 code, int32 pc);
extern t_bool cpu_mp_stop (int32 cpu, int32 code);
extern void set_map_reg (void);
extern int32 ReadIPR (int32 rg);
extern void WriteIPR (int32 rg, int32 val);

/* Per-CPU state: element n (elem_size bytes) of the array at base belongs
   to CPU n.  The CPU process of CPU n hands it back at the end of a run.
   The CPU core registers its own arrays at the first use. */

void mp_register_state_part (void *base, size_t stride, size_t size)
{
int32 i;

for (i = 0; i < mp_nst; i++)
    if (mp_st[i].base == (uint8 *) base)                /* already there */
        return;
if ((mp_nst >= MP_NSTATE) || ((mp_st_total + size) > MP_STATE_SIZE)) {
    sim_printf ("%%SIM-ERROR: MP: per-CPU state of %u bytes does not fit; MP=PROCESSES refused\n",
                (uint32) (mp_st_total + size));
    mp_st_total = MP_STATE_SIZE + 1;                    /* (refuse the runs) */
    return;
    }
mp_st[mp_nst].base = (uint8 *) base;
mp_st[mp_nst].stride = stride;
mp_st[mp_nst].size = size;
mp_st_total = mp_st_total + size;
mp_nst++;
}

void mp_register_state (void *base, size_t elem_size)
{
mp_register_state_part (base, elem_size, elem_size);
}

/* Shared flags: *pptr points to home at sim>; during a run to a copy in
   the control block's pool that every process sees */

void mp_share (void **pptr, void *home, size_t size)
{
int32 i;

for (i = 0; i < mp_nsh; i++)
    if (mp_sh[i].pptr == pptr)                          /* already there */
        return;
if ((mp_nsh >= MP_NSHARE) || ((mp_pool_used + size) > MP_POOL_SIZE)) {
    sim_printf ("%%SIM-ERROR: MP: no room for shared state of %u bytes\n", (uint32) size);
    return;
    }
mp_sh[mp_nsh].pptr = pptr;
mp_sh[mp_nsh].home = home;
mp_sh[mp_nsh].size = size;                              /* copied: exactly this (a */
mp_sh[mp_nsh].off = mp_pool_used;                       /* rounded size overwrote */
mp_pool_used = mp_pool_used + ((size + 7) & ~((size_t) 7)); /* the next variable, */
                                                        /* 2026-12-24) */
mp_nsh++;
}

/* A timer unit of CPU cpu (> 0): it runs in that CPU's process */

void mp_register_unit (UNIT *uptr, int32 cpu)
{
int32 i, k = 0;

if ((cpu <= 0) || (cpu >= KA_NUM))
    return;
for (i = 0; i < mp_nun; i++) {
    if (mp_un[i].uptr == uptr)
        return;
    if (mp_un[i].cpu == cpu)
        k++;
    }
if ((k >= MP_NUNIT) || (mp_nun >= (KA_NUM * MP_NUNIT)))
    return;
mp_un[mp_nun].uptr = uptr;
mp_un[mp_nun].cpu = cpu;
mp_un[mp_nun].k = k;
mp_nun++;
}

/* Model state that a failed access sets for the machine check frame */

void mp_register_abort_state_cpu (void *base, size_t stride, size_t size)
{
int32 i;
size_t tot = 0;

for (i = 0; i < mp_nab; i++) {
    if (mp_ab[i].ptr == (uint8 *) base)
        return;
    tot = tot + mp_ab[i].size;
    }
if ((mp_nab >= MP_NABST) || ((tot + size) > MP_ABST_SIZE)) {
    sim_printf ("%%SIM-ERROR: MP: no room for abort state of %u bytes\n", (uint32) size);
    return;
    }
mp_ab[mp_nab].ptr = (uint8 *) base;
mp_ab[mp_nab].stride = stride;
mp_ab[mp_nab].size = size;
mp_nab++;
}

void mp_register_abort_state (void *ptr, size_t size)
{
mp_register_abort_state_cpu (ptr, 0, size);
}

#define MP_AB_PTR(i,n)  (mp_ab[i].ptr + ((n) * mp_ab[i].stride))

static void mp_serve (void);
static void mp_take_note (int32 n);

static void mp_register_core (void)
{
mp_register_state (cpu_ctx, sizeof (CPU_CTX));
mp_register_state (cpu_mp_run, sizeof (t_bool));       /* (the translation buffers */
}                                                       /* are invalidated at the end */
                                                        /* of a run instead) */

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
mp_ipi_seq = mp_ipi_dummy;
}

/* Segments a simulator left behind that was killed (SIGKILL: no atexit
   handler): simh-vaxmp-<pid>-* of a process that no longer exists are
   removed when this one first opens its own (Linux: /dev/shm) */

static void mp_clean_stale (void)
{
#if defined (MP_HAVE_PROCESSES) && defined (__linux__)
DIR *d = opendir ("/dev/shm");
struct dirent *e;

if (d == NULL)
    return;
while ((e = readdir (d)) != NULL) {
    int pid;
    char name[300];

    if ((sscanf (e->d_name, "simh-vaxmp-%d-", &pid) != 1) || (pid <= 0) ||
        (pid == (int) getpid ()))
        continue;
    if ((kill ((pid_t) pid, 0) == 0) || (errno != ESRCH))
        continue;                                       /* still there */
    snprintf (name, sizeof (name), "/%s", e->d_name);
    if (shm_unlink (name) == 0)
        sim_messagef (SCPE_OK, "MP: removed %s of a simulator (%d) that ended without its cleanup\n",
                      e->d_name, pid);
    }
closedir (d);
#endif
}

static t_stat mp_ctl_open (void)
{
char name[64];
void *addr;
t_stat r;

if (mp_ctl != NULL)
    return SCPE_OK;
mp_clean_stale ();
snprintf (name, sizeof (name), "simh-vaxmp-%d-ctl", (int) getpid ());
if ((r = sim_shmem_open (name, sizeof (MP_CTL), &mp_ctl_shm, &addr)) != SCPE_OK)
    return r;
mp_ctl = (MP_CTL *) addr;
memset (mp_ctl, 0, sizeof (MP_CTL));
mp_ipi_seq = &mp_ctl->ipi[0].seq;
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

/* SET CPU MPSTART=n:address: start halted secondary CPU n at address
   (kernel mode, interrupt stack, IPL 31, memory management off), as its
   console would.  n is the CPU number the guest knows (VAX 8800: not
   always the context number).  A test aid for both modes; the guest
   starts its secondaries through the models' consoles. */

t_stat mp_set_start (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
char gbuf[CBUFSIZE];
t_stat r;
int32 n, c;
uint32 a;

if (cptr == NULL)
    return sim_messagef (SCPE_ARG, "SET CPU MPSTART=n:address\n");
cptr = get_glyph (cptr, gbuf, ':');
n = (int32) get_uint (gbuf, 10, KA_NUM - 1, &r);
if ((r != SCPE_OK) || (*cptr == 0))
    return sim_messagef (SCPE_ARG, "SET CPU MPSTART=n:address\n");
for (c = 1; c < mp_ncpu (); c++) {                      /* the secondary with that */
    if (mp_cpu_name (c) == n)                           /* number */
        break;
    }
if (c >= mp_ncpu ())
    return sim_messagef (SCPE_ARG, "MPSTART: CPU %d is not a secondary CPU of this configuration\n", n);
a = (uint32) get_uint (cptr, 16, 0xFFFFFFFF, &r);
if (r != SCPE_OK)
    return sim_messagef (SCPE_ARG, "MPSTART: bad address %s\n", cptr);
if (cpu_mp_run[c])
    return sim_messagef (SCPE_NOFNC, "MPSTART: CPU %d is running\n", n);
cpu_start (c, a);
return SCPE_OK;
}

/* SHOW CPU MP */

/* The text of a stop reason: the simulator's own (a breakpoint, HALT)
   or SCP's */

static const char *mp_reason_text (t_stat r)
{
if ((r > 0) && (r < SCPE_BASE) && (sim_stop_messages[r] != NULL))
    return sim_stop_messages[r];
return sim_error_text (r);
}

t_stat mp_show (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
static const char *stn[] = { "-", "running", "halted", "ended" };
int32 n;

t_bool pr = (mp_mode == MP_PROCESSES) && (mp_ctl != NULL);

fprintf (st, "MP=%s, QUANTUM=%d, MPWINDOW=%d, %s", (mp_mode == MP_PROCESSES)? "PROCESSES": "TURNS",
         cpu_mp_quantum, mp_window, cpu_mp_idle? "MPIDLE": "NOMPIDLE");
if (mp_mode == MP_PROCESSES)
    fprintf (st, ", %d run(s) with CPU processes", mp_nruns);
fprintf (st, "\n");
for (n = 0; n < mp_ncpu (); n++) {                      /* the model's CPUs, by the */
    fprintf (st, "  CPU %d: ", mp_cpu_name (n));        /* numbers the guest knows */
    if (n == 0)
        fprintf (st, "primary%s", pr? " (this process)": "");
    else fprintf (st, "%s", cpu_mp_run[n]? "running": "halted");
    if (pr && (n != 0) && mp_ctl->pid[n])
        fprintf (st, ", last process %d (%s, %s)", (int) mp_ctl->pid[n],
                 stn[mp_ctl->state[n] & 3], mp_reason_text (mp_ctl->reason[n]));
    fprintf (st, "\n");
    if (pr)
        fprintf (st, "         %u wait(s) at the time window, %u IPI(s) waited for (%u timed out)\n",
                 mp_ctl->wwaits[n], mp_ctl->ipi[n].waits, mp_ctl->ipi[n].tmo);
    }
return SCPE_OK;
}

void mp_help (FILE *st)
{
fprintf (st, "Multiprocessing on the host\n");
fprintf (st, "\n");
fprintf (st, "   sim> SET CPU MP=TURNS                the CPUs take turns in one host\n");
fprintf (st, "                                        thread (default)\n");
fprintf (st, "   sim> SET CPU MP=PROCESSES            every secondary CPU runs in a host\n");
fprintf (st, "                                        process of its own (experimental)\n");
fprintf (st, "   sim> DEPOSIT CPU QUANTUM n           instructions per turn (default 100)\n");
fprintf (st, "   sim> SET CPU MPWINDOW=n              MP=PROCESSES: most instructions a\n");
fprintf (st, "                                        CPU may run ahead of the slowest\n");
fprintf (st, "                                        (default 100000; 0: no limit)\n");
fprintf (st, "   sim> SET CPU MPIDLE                  MP=TURNS: an idle CPU's turn ends at\n");
fprintf (st, "                                        once; the host sleeps when all are\n");
fprintf (st, "                                        idle (needs SET CPU IDLE=...)\n");
fprintf (st, "   sim> SET CPU NOMPIDLE                every CPU takes its whole turn\n");
fprintf (st, "                                        (default)\n");
fprintf (st, "   sim> SET CPU MPSTART=n:address       start halted secondary CPU n at\n");
fprintf (st, "                                        address (kernel, IPL 31, memory\n");
fprintf (st, "                                        management off; for tests)\n");
fprintf (st, "   sim> SHOW CPU MP                     the settings, and per CPU its\n");
fprintf (st, "                                        state, its last process and waits\n");
fprintf (st, "\n");
fprintf (st, "MP=TURNS is exact and repeatable.  An idle CPU (its guest's idle loop) and\n");
fprintf (st, "a secondary stopped by VMS V5's STOP/CPU (it spins at IPL 31) still take\n");
fprintf (st, "their turns, so a single busy job gets about 1/n of the host thread;\n");
fprintf (st, "SET CPU MPIDLE gives an idle CPU's turns to the others.\n");
fprintf (st, "\n");
fprintf (st, "MP=PROCESSES needs a POSIX host with shm_open and GCC's atomic built-ins;\n");
fprintf (st, "it is tested on Linux x86-64 only.  The CPU processes exist while the\n");
fprintf (st, "simulator runs (from BOOT or CONTINUE to the next stop); guest memory is\n");
fprintf (st, "shared and byte and word stores and the interlocked instructions are\n");
fprintf (st, "atomic.  This process (the primary, the guest's CPU 0 or primary CPU)\n");
fprintf (st, "keeps every device and the console and carries out the secondaries'\n");
fprintf (st, "device register accesses.  Runs are not repeatable.  Every running CPU\n");
fprintf (st, "process keeps a host core busy, also in the guest's idle loop: more CPUs\n");
fprintf (st, "than host cores work, but the CPUs then lose time waiting for one another.\n");
fprintf (st, "The time window: a CPU more than MPWINDOW instructions ahead of the\n");
fprintf (st, "slowest running CPU waits for it.\n");
fprintf (st, "\n");
fprintf (st, "Interprocessor interrupts (KA820 IPINTR, VAX 8800 INOP and NBW, VAX 6000\n");
fprintf (st, "IP IVINTR) reach their target before the sender goes on, as on the\n");
fprintf (st, "hardware: with MP=TURNS the sender's turn ends and the target runs next;\n");
fprintf (st, "with MP=PROCESSES the target sees it at its next instruction and the\n");
fprintf (st, "sender waits (at most 10 ms) until the target has run 20 more\n");
fprintf (st, "instructions.  SHOW CPU MP counts these waits and time-outs per sending\n");
fprintf (st, "CPU.\n");
fprintf (st, "\n");
fprintf (st, "At sim> this process holds every CPU in both modes: EXAMINE, DEPOSIT,\n");
fprintf (st, "SAVE and RESTORE work as with MP=TURNS, and a SAVE file can be restored\n");
fprintf (st, "in either mode.  Ctrl-E and a breakpoint hit by any CPU stop all CPUs\n");
fprintf (st, "(\"CPU n stopped: Breakpoint\"); CONTINUE goes on past the breakpoint.\n");
fprintf (st, "STEP n counts the primary's instructions; with MP=PROCESSES the other\n");
fprintf (st, "CPUs run meanwhile.  With SET DEBUG the debug output of CPU process n\n");
fprintf (st, "goes to a file of its own: the debug file's name with -cpun added\n");
fprintf (st, "(simh-cpun.dbg when the debug output goes to the console).  Messages and\n");
fprintf (st, "SHOW CPU MP use the CPU numbers the guest knows (VAX 8800: the primary\n");
fprintf (st, "need not be CPU 0).  A CPU process that ends unexpectedly stops the run\n");
fprintf (st, "with an error; the shared memory of a simulator that was killed is\n");
fprintf (st, "removed by the next one that starts (Linux).  With MP=PROCESSES the guest\n");
fprintf (st, "may count more CPU time than elapsed time for a process on a secondary.\n");
fprintf (st, "\n");
fprintf (st, "Done for the VAX 8800 family (VMS V5.5 SMP, V4.7 multiprocessing), the\n");
fprintf (st, "VAX 8300 (VMS V4.7) and the VAX 6000 family (VMS V5.5 SMP).  Details:\n");
fprintf (st, "docs/SIMH_MP_processes_user.md and docs/SIMH_MP_processes_design.md.\n");
fprintf (st, "\n");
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
    if ((mp_self == 0) && (cur_cpu == 0))               /* primary: the holder may */
        mp_serve ();                                    /* wait for an I/O access of */
                                                        /* its interlocked instruction */
                                                        /* (known issue 246) */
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

static void mp_win_join (int32 n);

static void mp_child_init (int32 n)
{
double t0, t1;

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
t0 = sim_gtime ();                                      /* the time at the fork */
while (sim_clock_queue != QUEUE_LIST_END) {             /* no devices, no events: */
    UNIT *uptr = sim_clock_queue;                       /* unlink the copies (not */
                                                        /* sim_cancel: it would act */
    sim_clock_queue = uptr->next;                       /* on the devices' threads) */
    uptr->next = NULL;
    }
AIO_INIT;                                               /* its own asynch queue lock */
t1 = sim_gtime ();                                      /* the empty queue's count */
sim_interval = sim_interval + (int32) (t1 - t0);        /* (SCP's) was the primary's */
                                                        /* old one: the next update */
                                                        /* takes the jump back, so */
                                                        /* its time goes on from */
                                                        /* the fork (known issue */
                                                        /* 238) */
if (1) {
    int32 i, t;

    for (i = 0; i < mp_nun; i++)                        /* its timer units */
        if ((mp_un[i].cpu == n) && ((t = mp_ctl->unit_t[n][mp_un[i].k]) > 0))
            sim_activate (mp_un[i].uptr, (t > 1)? t - 1: 0);
    }
if (sim_deb != NULL) {                                  /* debug output: to a file */
    char nm[CBUFSIZE + 16];                             /* of its own */

    mp_deb_name (nm, n);
    sim_deb = fopen (nm, mp_deb_fresh? "w": "a");       /* (new with each SET DEBUG) */
    if (sim_deb != NULL)
        setvbuf (sim_deb, NULL, _IOFBF, 65536);
    }
sim_log = NULL;
mp_ctl->state[n] = cpu_mp_run[n]? MP_ST_RUN: MP_ST_HALT;
mp_ipi_ack ();                                          /* IPIs of earlier runs */
if (cpu_mp_run[n])                                      /* in the time window */
    mp_win_join (n);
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
if (mp_st_total > MP_STATE_SIZE)
    return sim_messagef (SCPE_IERR, "MP: the per-CPU state does not fit the hand-over area\n");
mp_ctl->stop_req = 0;
mp_ctl->any_stop = 0;
mp_ctl->ilock = 0;
mp_told = 0;
for (n = 0; n < mp_nsh; n++) {                          /* shared flags: into the pool */
    memcpy (&mp_ctl->pool[mp_sh[n].off], mp_sh[n].home, mp_sh[n].size);
    *mp_sh[n].pptr = &mp_ctl->pool[mp_sh[n].off];
    }
for (n = 0; n < mp_nun; n++) {                          /* secondaries' timer units: */
    UNIT *uptr = mp_un[n].uptr;                         /* out of this event queue */

    mp_ctl->unit_t[mp_un[n].cpu][mp_un[n].k] = sim_is_active (uptr)? sim_activate_time (uptr): 0;
    sim_cancel (uptr);
    }
for (n = 1; n < KA_NUM; n++) {
    memset (&mp_ctl->mbox[n], 0, sizeof (MP_MBOX));
    mp_ctl->start_req[n] = 0;
    mp_ctl->start_mask[n] = 0;
    mp_ctl->halt_req[n] = 0;
    mp_ctl->note_halt[n] = 0;
    }
mp_atomic = 1;                                          /* the processes inherit it */
fflush (stdout);
fflush (stderr);
if (sim_log)
    fflush (sim_log);
mp_deb_fresh = FALSE;
if (sim_deb) {                                          /* debug output: each CPU */
    const char *dn = sim_logfile_name (sim_deb, sim_deb_ref); /* process to a */
                                                        /* file of its own */
    fflush (sim_deb);
    if ((dn != NULL) && strcmp (dn, mp_deb_last)) {     /* (said once per file) */
        char nm[CBUFSIZE + 16];

        strlcpy (mp_deb_last, dn, sizeof (mp_deb_last));
        mp_deb_fresh = TRUE;
        mp_deb_name (nm, 1);
        sim_messagef (SCPE_OK, "MP: debug output of each secondary CPU to a file of its own, e.g. %s\n",
                      nm);
        }
    }
for (n = 0; n < KA_NUM; n++) {                          /* the time window */
    mp_ctl->icount[n] = 0;
    mp_ctl->part[n] = (n == 0);
    }
for (n = 1; n < KA_NUM; n++) {
    mp_ctl->state[n] = MP_ST_NONE;
    mp_ctl->reason[n] = 0;
    mp_ctl->st_len[n] = 0;
    if (n >= mp_ncpu ()) {                              /* a CPU the model (or this */
        mp_ctl->pid[n] = 0;                             /* configuration) does not */
        continue;                                       /* have: no process */
        }
    pid = fork ();
    if (pid == 0) {                                     /* CPU process n */
        mp_child_init (n);
        return SCPE_OK;
        }
    if (pid < 0) {                                      /* no process: stop the */
        int32 err = errno;                              /* ones already started */

        mp_ctl->pid[n] = 0;
        mp_run_end (SCPE_OK);
        return sim_messagef (SCPE_IERR, "MP: no host process for CPU %d: %s\n", mp_cpu_name (n), strerror (err));
        }
    mp_ctl->pid[n] = (int32) pid;
    }
for (n = 1; n < KA_NUM; n++)                            /* the breakpoint passes */
    cpu_mp_bkskip[n] = FALSE;                           /* went with the CPU */
cpu_mp_bkany = 0;                                       /* processes (known issue 244) */
mp_nruns++;
#endif
return SCPE_OK;
}

/* A stop request?  Primary: a CPU process stopped by itself (its reason),
   or ended without handing over.  CPU process: the primary asks. */

/* Step S4, the time window (design section 6): no CPU gets more than
   mp_window instructions ahead of the slowest CPU in the window.  A CPU
   is in the window while it runs; it leaves it while it is halted, while
   it waits for the primary's answer (its count stands still meanwhile,
   through no fault of its own) and at the end of a run.  One that comes
   back starts at the slowest count of the others, so the others do not
   wait for it to make up what it missed. */


static void mp_win_join (int32 n)
{
#if defined (MP_HAVE_PROCESSES)
int32 i, found = 0;
uint32 lo = 0;

for (i = 0; i < KA_NUM; i++)
    if ((i != n) && mp_ctl->part[i] &&
        (!found || ((int32) (mp_ctl->icount[i] - lo) < 0))) {
        lo = mp_ctl->icount[i];
        found = 1;
        }
if (found && ((int32) (mp_ctl->icount[n] - lo) < 0))
    mp_ctl->icount[n] = lo;
__sync_synchronize ();
mp_ctl->part[n] = 1;
#endif
}

static void mp_win_wait (void)
{
#if defined (MP_HAVE_PROCESSES)
int32 n = mp_self, i, spins = 0;
t_bool counted = FALSE;

if (mp_window <= 0)
    return;
for ( ;; ) {
    int32 lag = 0;

    for (i = 0; i < KA_NUM; i++)
        if ((i != n) && mp_ctl->part[i]) {
            int32 d = (int32) (mp_ctl->icount[n] - mp_ctl->icount[i]);
            if (d > lag)
                lag = d;
            }
    if (lag <= mp_window)
        return;
    if (mp_ctl->ipi[n].seq != mp_ipi_seen)              /* an IPI meanwhile: its */
        mp_ipi_ack ();                                  /* sender need not wait */
    if (!counted) {
        mp_ctl->wwaits[n]++;
        counted = TRUE;
        }
    if (n == 0) {                                       /* primary: still answer */
        mp_serve ();                                    /* the mailboxes */
        if (mp_ctl->any_stop)
            return;
        }
    else {
        if (mp_ctl->stop_req || mp_ctl->halt_req[n])    /* the end, a halt */
            return;
        }
    if (++spins < 2000)                                 /* the core to the one */
        sched_yield ();                                 /* behind */
    else {
        if ((n != 0) && (getppid () != (pid_t) mp_ctl->ppid))
            _exit (0);
        if (n == 0)                                     /* (now and then back to */
            return;                                     /* the primary's checks) */
        sim_os_ms_sleep (0);
        spins = 1000;
        }
    }
#endif
}

t_stat mp_poll (void)
{
#if defined (MP_HAVE_PROCESSES)
static int32 cnt = 0;
int32 n;

if (!mp_atomic)
    return SCPE_OK;
mp_ctl->icount[mp_self] += (uint32) cpu_mp_quantum;     /* the time window */
if (mp_self != 0) {
    if (mp_ctl->stop_req)
        return SCPE_STOP;
    mp_win_wait ();
    return mp_ctl->stop_req? SCPE_STOP: SCPE_OK;
    }
mp_serve ();                                            /* I/O of the CPU processes */
for (n = 1; n < KA_NUM; n++)                            /* halts */
    mp_take_note (n);
if (mp_publish != NULL)                                 /* the model's view for the */
    mp_publish ();                                      /* CPU processes */
if (mp_ctl->any_stop) {
    for (n = 1; n < KA_NUM; n++)
        if ((mp_ctl->state[n] == MP_ST_DONE) && (mp_ctl->reason[n] != SCPE_STOP)) {
            sim_printf ("\r\n%%SIM-INFO: CPU %d stopped: %s, PC=%08X\r\n", mp_cpu_name (n),
                        mp_reason_text (mp_ctl->reason[n]), mp_ctl->stop_pc[n]);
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
                                mp_cpu_name (n), (int) pid);
                    return SCPE_IERR;
                    }
                mp_ctl->pid[n] = -mp_ctl->pid[n];       /* reaped, done */
                }
        }
    }
mp_win_wait ();                                         /* the time window */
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
mp_ctl->part[n] = 0;                                    /* out of the time window */
mp_ctl->stop_pc[n] = PC;
for (i = 0; i < mp_nun; i++)                            /* its timer units: time left */
    if (mp_un[i].cpu == n)
        mp_ctl->unit_t[n][mp_un[i].k] = sim_is_active (mp_un[i].uptr)? sim_activate_time (mp_un[i].uptr): 0;
cpu_mp_save ();                                         /* globals -> cpu_ctx[n] */
for (i = 0; i < mp_nst; i++) {                          /* (sizes checked at their */
    memcpy (&mp_ctl->st[n][len], mp_st[i].base + (n * mp_st[i].stride), mp_st[i].size);
    len = len + (uint32) mp_st[i].size;                 /* registration) */
    }
mp_ctl->st_len[n] = len;
mp_ctl->reason[n] = (int32) reason;
if (sim_deb != NULL)                                    /* its debug file: complete */
    fclose (sim_deb);                                   /* before the hand-over */
__sync_synchronize ();
mp_ctl->state[n] = MP_ST_DONE;
if (reason != SCPE_STOP)                                /* stopped by itself: */
    mp_ctl->any_stop = 1;                               /* the primary stops all */
_exit (0);                                              /* no atexit handlers, no */
#endif                                                  /* stdio flush of the copy */
}

/* CPU process: its CPU is halted.  Wait for the console's start (returns
   with the CPU running; the caller re-derives the CPU state) or for the
   end of the run. */

void mp_child_halted (void)
{
#if defined (MP_HAVE_PROCESSES)
int32 n = mp_self, spins = 0;

mp_ctl->state[n] = MP_ST_HALT;
mp_ctl->part[n] = 0;                                    /* not in the time window */
mp_ctl->halt_req[n] = 0;                                /* (already halted) */
for ( ;; ) {
    if (mp_ctl->stop_req)
        mp_child_exit (SCPE_STOP);
    if (mp_ctl->ipi[n].seq != mp_ipi_seen)              /* halted: an IPI is */
        mp_ipi_ack ();                                  /* not waited for */
    if (mp_ctl->start_req[n]) {                         /* the console starts it */
        mp_child_start_check ();
        mp_win_join (n);                                /* (at the slowest count) */
        return;
        }
    if (++spins < 1000) {                               /* VMS waits for a started */
        sched_yield ();                                 /* CPU: answer at once, then */
        continue;                                       /* sleep */
        }
    spins = 1000;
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
mp_ctl->part[0] = 0;                                    /* out of the time window */
__sync_synchronize ();
mp_ctl->stop_req = 1;
for (waited = 0; ; waited++) {                          /* all handed over? */
    all = TRUE;
    for (n = 1; n < KA_NUM; n++)
        if ((mp_ctl->pid[n] > 0) && (mp_ctl->state[n] != MP_ST_DONE))
            all = FALSE;
    if (all || (waited >= MP_STOP_WAIT))
        break;
    mp_serve ();                                        /* (one may wait for I/O) */
    sim_os_ms_sleep (1);
    }
__sync_synchronize ();
for (n = 1; n < KA_NUM; n++) {
    if (mp_ctl->pid[n] == 0)
        continue;
    if (mp_ctl->state[n] == MP_ST_DONE) {               /* take its state */
        if ((mp_ctl->reason[n] == STOP_IBKPT) && !cpu_mp_bkskip[n]) { /* stopped at a */
            cpu_mp_bkskip[n] = TRUE;                    /* breakpoint: the next */
            cpu_mp_bkpc[n] = (uint32) mp_ctl->stop_pc[n]; /* process passes it */
            cpu_mp_bkany = cpu_mp_bkany + 1;            /* (vax_cpu.c, known */
            }                                           /* issue 244) */
        for (i = 0, len = 0; (i < mp_nst) && (len < mp_ctl->st_len[n]); i++) {
            memcpy (mp_st[i].base + (n * mp_st[i].stride), &mp_ctl->st[n][len], mp_st[i].size);
            len = len + (uint32) mp_st[i].size;
            }
        memset (cpu_stlb[n], 0xFF, sizeof (cpu_stlb[n]));   /* its translation buffer: */
        memset (cpu_ptlb[n], 0xFF, sizeof (cpu_ptlb[n]));   /* invalid (a cache) */
        }
    else {
        if (mp_ctl->pid[n] > 0)
            kill ((pid_t) mp_ctl->pid[n], SIGKILL);
        sim_printf ("\r\n%%SIM-ERROR: the process of CPU %d did not hand over its state; CPU %d keeps its state of the start of the run\r\n",
                    mp_cpu_name (n), mp_cpu_name (n));
        if (reason == SCPE_OK)
            reason = SCPE_IERR;
        }
    if (mp_ctl->pid[n] > 0)
        waitpid ((pid_t) mp_ctl->pid[n], &status, 0);   /* reap it */
    else if (mp_ctl->pid[n] < 0)
        mp_ctl->pid[n] = -mp_ctl->pid[n];               /* (reaped by mp_poll) */
    }
for (n = 1; n < KA_NUM; n++) {                          /* console deposits and a */
    uint32 mask = mp_ctl->start_mask[n];                /* start that the halted */
                                                        /* process did not take */
    for (i = 0; i < 16; i++)                            /* before the run ended: */
        if (mask & (1u << i))                           /* into its state here (a */
            cpu_ctx[n].R[i] = mp_ctl->start_reg[n][i];  /* VAX 6400 console gives */
    if (mp_ctl->start_req[n]) {                         /* D/G and START in */
        cpu_ctx[n].PSL = PSL_IS | PSL_IPL1F;            /* different runs) */
        cpu_ctx[n].mapen = 0;
        cpu_mp_run[n] = TRUE;
        }
    mp_ctl->start_mask[n] = 0;
    mp_ctl->start_req[n] = 0;
    }
for (n = 1; n < KA_NUM; n++)                            /* halts not yet noted */
    mp_take_note (n);
for (i = 0; i < mp_nsh; i++) {                          /* shared flags: back home */
    memcpy (mp_sh[i].home, &mp_ctl->pool[mp_sh[i].off], mp_sh[i].size);
    *mp_sh[i].pptr = mp_sh[i].home;
    }
for (i = 0; i < mp_nun; i++) {                          /* timer units: back into */
    int32 t = mp_ctl->unit_t[mp_un[i].cpu][mp_un[i].k]; /* this event queue */

    sim_cancel (mp_un[i].uptr);
    if (t > 0)
        sim_activate (mp_un[i].uptr, (t > 1)? t - 1: 0);
    }
mp_ctl->stop_req = 0;
mp_ctl->any_stop = 0;
mp_ctl->ilock = 0;
mp_ilock_held = 0;
mp_atomic = 0;
#endif
return reason;
}

/* The I/O mailbox: CPU process side */

int32 mp_io (int32 op, int32 a, int32 val, int32 lnt)
{
#if defined (MP_HAVE_PROCESSES)
MP_MBOX *mb = &mp_ctl->mbox[mp_self];
int32 seq = mb->req + 1;
int32 spins = 0;

if ((mp_io_local != NULL) && (op <= MP_WREGU) &&        /* the CPU's own hardware */
    mp_io_local (op, (uint32) a)) {                     /* (model): here */
    switch (op) {
    case MP_RIO:    return ReadIO ((uint32) a, lnt);
    case MP_RIOU:   return ReadIOU ((uint32) a, lnt);
    case MP_RREG:   return ReadReg ((uint32) a, lnt);
    case MP_RREGU:  return ReadRegU ((uint32) a, lnt);
    case MP_WIO:    WriteIO ((uint32) a, val, lnt); return 0;
    case MP_WIOU:   WriteIOU ((uint32) a, val, lnt); return 0;
    case MP_WREG:   WriteReg ((uint32) a, val, lnt); return 0;
    case MP_WREGU:  WriteRegU ((uint32) a, val, lnt); return 0;
        }
    }
mb->op = op;
mb->a = a;
mb->val = val;
mb->lnt = lnt;
mb->ccvc = mxpr_cc_vc;                                  /* an IPR may set V (KA820 */
mp_ctl->part[mp_self] = 0;                              /* out of the time window */
__sync_synchronize ();                                  /* RXCD): both ways */
mb->req = seq;
while (mb->done != seq) {                               /* the primary serves it */
    if (mp_ctl->ipi[mp_self].seq != mp_ipi_seen)        /* an IPI meanwhile: */
        mp_ipi_ack ();                                  /* acknowledged */
    if ((++spins & 0xFF) == 0)
        sched_yield ();
    if ((spins & 0xFFFFF) == 0) {
        if (getppid () != (pid_t) mp_ctl->ppid)
            _exit (0);
        }
    }
__sync_synchronize ();
mp_win_join (mp_self);                                  /* back in the window */
if (mb->abortval) {                                     /* failed: abort here */
    int32 i;
    size_t off = 0;

    for (i = 0; i < mp_nab; i++) {                      /* the model's state */
        memcpy (MP_AB_PTR (i, mp_self), &mb->abst[off], mp_ab[i].size);
        off = off + mp_ab[i].size;
        }
    p1 = mb->p1;
    p2 = mb->p2;
    mchk_va = mb->mva;
    mchk_ref = mb->mref;
    ABORT (mb->abortval);
    }
if ((op == MP_RIPR) || (op == MP_WIPR))
    mxpr_cc_vc = mb->ccvc;
return mb->res;
#else
return 0;
#endif
}

/* The I/O mailbox: primary side; at its turn ends and while it waits for
   the end of a run */

static void mp_serve_one (int32 n)
{
#if defined (MP_HAVE_PROCESSES)
MP_MBOX *mb = &mp_ctl->mbox[n];
jmp_buf save;
volatile int32 ab;
volatile int32 res = 0;
int32 sv_p1 = p1, sv_p2 = p2, sv_mva = mchk_va, sv_mref = mchk_ref;
int32 sv_ccvc = mxpr_cc_vc;
int32 op = mb->op, a = mb->a, val = mb->val, lnt = mb->lnt;

__sync_synchronize ();
memcpy (&save, &save_env, sizeof (jmp_buf));
cur_cpu = n;                                            /* the asking CPU's view */
mxpr_cc_vc = mb->ccvc;
ab = setjmp (save_env);
if (ab == 0) {
    switch (op) {
    case MP_RIO:    res = ReadIO ((uint32) a, lnt); break;
    case MP_RIOU:   res = ReadIOU ((uint32) a, lnt); break;
    case MP_RREG:   res = ReadReg ((uint32) a, lnt); break;
    case MP_RREGU:  res = ReadRegU ((uint32) a, lnt); break;
    case MP_WIO:    WriteIO ((uint32) a, val, lnt); break;
    case MP_WIOU:   WriteIOU ((uint32) a, val, lnt); break;
    case MP_WREG:   WriteReg ((uint32) a, val, lnt); break;
    case MP_WREGU:  WriteRegU ((uint32) a, val, lnt); break;
    case MP_RIPR:   res = ReadIPR (a); break;
    case MP_WIPR:   WriteIPR (a, val); break;
    case MP_CALL:   res = (mp_call != NULL)? mp_call (a, val): 0; break;
    default:        break;
        }
    mb->abortval = 0;
    }
else {                                                  /* an abort: hand it over */
    int32 i;
    size_t off = 0;

    mb->abortval = ab;
    mb->p1 = p1;
    mb->p2 = p2;
    mb->mva = mchk_va;
    mb->mref = mchk_ref;
    for (i = 0; i < mp_nab; i++) {
        memcpy (&mb->abst[off], MP_AB_PTR (i, n), mp_ab[i].size);
        off = off + mp_ab[i].size;
        }
    }
cur_cpu = 0;
memcpy (&save_env, &save, sizeof (jmp_buf));
p1 = sv_p1;
p2 = sv_p2;
mchk_va = sv_mva;
mchk_ref = sv_mref;
mb->ccvc = mxpr_cc_vc;                                  /* (the asking CPU's) */
mxpr_cc_vc = sv_ccvc;
mb->res = res;
SET_IRQL;                                               /* the primary's own again */
__sync_synchronize ();
mb->done = mb->req;
#endif
}

static void mp_serve (void)
{
#if defined (MP_HAVE_PROCESSES)
int32 n;

for (n = 1; n < KA_NUM; n++)
    if (mp_ctl->mbox[n].req != mp_ctl->mbox[n].done)
        mp_serve_one (n);
#endif
}

/* Start and halt of a secondary across the processes */

t_bool mp_start_reg (int32 cpu, int32 rg, int32 val)    /* primary: console deposit */
{
#if defined (MP_HAVE_PROCESSES)
if (!mp_atomic || (mp_self != 0) || (cpu <= 0) || (cpu >= KA_NUM))
    return FALSE;
mp_ctl->start_reg[cpu][rg & 0xF] = val;
mp_ctl->start_mask[cpu] |= (1u << (rg & 0xF));
return TRUE;
#else
return FALSE;
#endif
}

t_bool mp_start_cpu (int32 cpu, uint32 addr)            /* primary: console start */
{
#if defined (MP_HAVE_PROCESSES)
if (!mp_atomic || (mp_self != 0) || (cpu <= 0) || (cpu >= KA_NUM))
    return FALSE;
mp_ctl->start_reg[cpu][nPC] = (int32) addr;
mp_ctl->start_mask[cpu] |= (1u << nPC);
mp_ctl->note_halt[cpu] = 0;
cpu_mp_run[cpu] = TRUE;                                 /* the primary's view */
__sync_synchronize ();
mp_ctl->start_req[cpu] = 1;
return TRUE;
#else
return FALSE;
#endif
}

void mp_child_start_check (void)                        /* CPU process: start it */
{
#if defined (MP_HAVE_PROCESSES)
int32 n = mp_self, rg;
uint32 mask;

if (!mp_ctl->start_req[n])
    return;
__sync_synchronize ();
mask = mp_ctl->start_mask[n];
for (rg = 0; rg < 16; rg++)                             /* the deposits */
    if (mask & (1u << rg))
        R[rg] = mp_ctl->start_reg[n][rg];
PSL = PSL_IS | PSL_IPL1F;                               /* as cpu_start: kernel, */
mapen = 0;                                              /* IS, IPL 31, no memory */
set_map_reg ();                                         /* management */
cpu_mp_run[n] = TRUE;
mp_ctl->start_mask[n] = 0;
mp_ctl->halt_req[n] = 0;
mp_ctl->state[n] = MP_ST_RUN;
__sync_synchronize ();
mp_ctl->start_req[n] = 0;
#endif
}

t_bool mp_halt_cpu (int32 cpu, int32 code)              /* primary: halt cpu */
{
#if defined (MP_HAVE_PROCESSES)
if (!mp_atomic || (mp_self != 0) || (cpu <= 0) || (cpu >= KA_NUM))
    return FALSE;
mp_ctl->halt_req[cpu] = code + 1;
return TRUE;
#else
return FALSE;
#endif
}

t_bool mp_child_halt_req (int32 *code)                  /* CPU process: asked to halt? */
{
#if defined (MP_HAVE_PROCESSES)
int32 h = mp_ctl->halt_req[mp_self];

if (h == 0)
    return FALSE;
mp_ctl->halt_req[mp_self] = 0;
*code = h - 1;
return TRUE;
#else
return FALSE;
#endif
}

t_bool mp_halt_note (int32 cpu, int32 code, int32 pc)   /* CPU process: it halted */
{
#if defined (MP_HAVE_PROCESSES)
if (mp_self == 0)
    return FALSE;
mp_ctl->note_pc[cpu] = pc;
mp_ctl->note_psl[cpu] = PSL;                            /* (PSL<cc> may be split) */
__sync_synchronize ();
mp_ctl->note_halt[cpu] = code + 1;
return TRUE;
#else
return FALSE;
#endif
}

static void mp_take_note (int32 n)                      /* primary: a CPU halted */
{
#if defined (MP_HAVE_PROCESSES)
int32 h = mp_ctl->note_halt[n];

if (h == 0)
    return;
__sync_synchronize ();
mp_ctl->note_halt[n] = 0;
if (mp_ctl->start_req[n])                               /* started again already */
    return;
cpu_mp_run[n] = FALSE;                                  /* the primary's view */
cpu_ctx[n].PSL = mp_ctl->note_psl[n];                   /* (for the console's SAVPSL) */
cpu_ctx[n].R[nPC] = mp_ctl->note_pc[n];
rxcd_halt (n, h - 1, mp_ctl->note_pc[n]);               /* the model's console */
#endif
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
                what, mp_cpu_name (cpu));
    mp_told = 1;
    }
cpu_astop = 1;
return TRUE;
}

#endif
