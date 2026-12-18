<!-- open-simh-extended/docs/SIMH_MP_processes_design.md  v1, 2026-12-18 (v1: first design: one host process per simulated CPU for the multiprocessor VAX simulators (vax8800, vax8200), with shared memory, a cross-process protocol, time synchronisation and a test plan; for Ulli and Kyle to review; nothing implemented) -->
# One host process per simulated CPU: design (v1)

**Status:** design for review (Ulli, Kyle). Nothing is implemented. Facts
about SIMH's code are from the `vax8800` branch of
`vaxorcist/open-simh-extended` (2026-12-18); everything else is a proposal.

## 1. Goal and limits

**Goal:** let the CPUs of a multiprocessor VAX simulator (VAX 8800/8810-8840:
up to 4 CPUs; VAX 8300: 2 CPUs) run in parallel on the host, one CPU per host
process, so that an SMP guest (VMS V5.5) gets real parallel speed.

**Without restructuring SIMH:** SCP, the device code, the event queue and the
single-CPU simulators stay as they are. Today's single-process mode (all CPUs
in one host thread, taking turns) stays the default and the reference.

**Not goals:** threads (they would need SIMH's global state made thread-safe,
the large rework VAX MP did); CPUs on different host machines (the protocol
assumes shared memory on one host); bit-exact reproducibility in parallel mode
(it cannot have it; the single-process mode keeps it).

## 2. How it works today (facts from the code)

- `vax_cpu.c` keeps one set of CPU registers per CPU in `cpu_ctx[KA_NUM]`;
  `cpu_mp_switch (n)` saves the running CPU's registers and loads CPU n's, at
  an instruction boundary. CPUs take turns of `QUANTUM` instructions
  (`SET CPU QUANTUM=`); `cur_cpu` is the running CPU. Interlocked
  instructions are atomic simply because only one CPU runs at a time.
- Simulated time (`sim_time`, the event queue, `sim_interval`) advances with
  every instruction of every CPU in the one thread; device events (disk,
  terminal, clock) are kept by the one process.
- Memory is one array `M` (`vax_cpu.c`: `M = calloc (MEMSIZE >> 2, 4)`),
  reached through the inline routines of `vax_mmu.h`. A byte or word write is
  a read-modify-write of the longword: `M[id] = (M[id] & ~mask) | (val << sc)`.
- Each CPU's private hardware is simulated per CPU already: IPRs, the
  translation buffer, MCSTS/NICTRL/COR, the console registers and interval
  timers of the secondaries (`vax8800_stddev.c`: arrays indexed by CPU),
  INOP / the Polarstar interprocessor interrupt (`inop_req[n]`).
- I/O devices, the NBI/NMI, the memory controller and the console belong to
  the system, not to a CPU. On the VAX 8800 family only the primary takes
  NMI (VAXBI) interrupts (NICTRL); every CPU may read and write device
  registers (VMS starts I/O on any CPU).
- **SIMH already has the building blocks for shared memory between
  processes:** `sim_fio.c` has `sim_shmem_open`, `sim_shmem_close`,
  `sim_shmem_atomic_add` and `sim_shmem_atomic_cas` (Windows file mappings,
  POSIX `shm_open`), used by the UC15 (`PDP11/pdp11_uc15.c` with
  `PDP18B/pdp18b_dr15.c`: a PDP-15 and a PDP-11 simulator in two processes
  sharing memory and signalling each other with compare-and-swap).

## 3. Architecture

```
 +------------------------------+        +--------------------------+
 | primary process (vax8800)    |        | CPU process n (vax8800)  |
 |  SCP, all devices, console,  |        |  CPU n only:             |
 |  event queue, CPU 0          |        |  instruction loop, TB,   |
 |                              |        |  IPRs, interval timer    |
 +--------------+---------------+        +------------+-------------+
                |                                     |
                +---------- shared memory ------------+
                   guest memory M (all of it)
                   control block: per-CPU state, mailboxes,
                   interrupt flags, time, run/stop commands
```

- **Same binary.** The primary starts the CPU processes itself (e.g.
  `SET CPU MP=PROCESSES` before BOOT; `SET CPU MP=TURNS` is today's mode).
  A CPU process is the same executable started with a hidden switch
  (`vax8800 -mpcpu n -mpshm <name>`); it runs no SCP command line, attaches
  no devices, and executes only CPU n.
- **When a CPU process exists:** from the console's start of that CPU (F05,
  14 + n, KA820's equivalent) until it halts or the primary stops the run.
  Halted secondaries keep their process, waiting in the control block, so a
  START/CPU costs no process creation (decided at implementation: start all
  at BOOT).
- **What stays in the primary:** CPU 0, every device, the console, the
  event queue, the memory controller and NBIs, all SCP commands, SAVE/RESTORE,
  debug output.
- **What a CPU process does itself:** instruction execution with its own TB;
  its own IPRs (as the per-CPU arrays today, but local); its interval timer
  (driven by the shared time, section 6); reads and writes of memory (shared
  M); interlocked instructions (atomic, section 4.3).
- **What a CPU process asks the primary for:** every access to I/O space
  (device registers, NBI, memory controller, NBW, node space), its console
  registers' traffic with the console, interrupts it must take that devices
  raise (on the 8800: none, only the primary takes NMI interrupts; on the
  8300: the KA820 BI interrupts targeted at it).

## 4. Shared-memory API

### 4.1 Segments
Built on `sim_shmem_open/close` (no new platform code):

| Segment | Content | Size |
|---|---|---|
| `<name>-M` | guest memory `M` (the primary allocates it there instead of with calloc; `SET CPU nnnM` re-creates it, only while no CPU process runs) | MEMSIZE |
| `<name>-CTL` | control block (4.2) | a few KB |

`<name>` is made unique per run (primary's process id). The CPU processes
open the segments by name; the primary removes them at exit (and at start
removes stale ones of its own name).

### 4.2 Control block
One structure, fixed layout, only 32-bit fields (atomic operations act on
them); a version word at the start so mismatched binaries refuse to run.

```
struct MP_CTL {
    uint32 version, ncpu, magic;
    uint32 run_gen;                 /* run generation: changed by the primary on
                                       every CONTINUE / stop, see 7 */
    uint32 cmd[KA_NUM];             /* primary -> CPU n: NONE, RUN, STOP,
                                       START(pc, sp, ap, psl), RESET, EXIT */
    uint32 state[KA_NUM];           /* CPU n -> primary: HALTED, RUNNING,
                                       WAITING_IO, STOPPED(reason) */
    uint32 ipi[KA_NUM];             /* interprocessor interrupt pending (INOP /
                                       NBW) - set by any CPU, cleared by the target */
    uint32 irq_lvl[KA_NUM];         /* device interrupt levels the primary
                                       presents to CPU n (8300) */
    MP_MBOX mbox[KA_NUM];           /* one I/O mailbox per CPU process (4.4) */
    uint32 time_q[KA_NUM];          /* each CPU's instruction count, see 6 */
    uint32 time_limit;              /* simulated-time window, see 6 */
    uint32 regs[KA_NUM][N];         /* CPU n's registers, published at STOP
                                       for EXAMINE/SAVE (section 7) */
    };
```

### 4.3 Memory accesses and interlocked instructions
- **Longword reads and writes:** plain loads and stores of `M` (aligned
  32-bit stores are atomic on every host SIMH runs on).
- **Byte and word writes must become atomic.** Today they are a non-atomic
  read-modify-write of the longword (2): two CPUs writing different bytes of
  one longword at the same time would lose one write. In parallel mode
  `WriteB`/`WriteW` (and the DMA byte/word writers, e.g. `vax_bi_dma.c`) use
  a compare-and-swap loop on the longword (`sim_shmem_atomic_cas`). In
  single-process mode they stay as they are (no cost).
- **Interlocked instructions:** BBSSI, BBCCI, ADAWI, INSQHI, INSQTI, REMQHI,
  REMQTI. BBSSI/BBCCI/ADAWI become one compare-and-swap on the longword.
  The queue instructions touch several longwords; they take a global
  interlock (a spin lock word in the control block, taken with
  compare-and-swap, held only for the instruction), which is how the VAX
  architecture describes them anyway (an interlocked memory sequence).
  DMA from devices does not take the lock (as on the hardware).
- **Memory ordering:** the host may reorder plain stores relative to each
  other (on x86 store order is kept; on ARM it is not). The interlocked
  instructions and the global lock use full barriers (the GCC `__sync`
  built-ins do). Open point for review: whether VMS's SMP code relies on
  ordering of plain writes as observed by another CPU beyond what its
  interlocked instructions give (VAX MP's author warns about exactly this).
  This cannot be decided from the code; test plan T5 decides it. If T5 fails
  on a weakly ordered host, the fallback is a store barrier after every
  memory write in parallel mode (slower, but correct), see 10.1.

### 4.4 Cross-process I/O mailbox
Each CPU process has one mailbox (it executes one instruction at a time, so
one outstanding request is enough):

```
struct MP_MBOX {
    uint32 seq;        /* request number: CPU writes seq+1 to ask */
    uint32 done;       /* primary writes seq when answered */
    uint32 op;         /* READ, WRITE */
    uint32 pa, lnt, val, status;   /* status: OK, NXM (machine check),
                                      NMI timeout ... as ReadReg/WriteReg give */
    };
```

- The CPU process fills the fields, sets `seq` with a compare-and-swap, and
  waits (spins briefly, then sleeps with the host's futex/event or a short
  sleep). Its instruction does not complete until the answer is there, so
  device semantics (side effects of a register read) stay exactly as today.
- The primary polls the mailboxes at every instruction-loop check it already
  has (the `sim_interval` test before the event queue) and between its own
  instructions when a mailbox is pending; it carries out the access with
  `cur_cpu` set to the asking CPU (so the per-CPU parts of the system, e.g.
  the console answering "the requesting CPU", work as today) and writes the
  result.
- Machine checks and NMI faults from an I/O access are returned in `status`
  and raised in the CPU process (its own machine check frame).
- The secondaries' console registers (RXCS/RXDB/TXCS/TXDB of CPU n) are I/O
  in this sense: their IPR accesses go through the mailbox to the primary,
  which keeps the console queues (`vax8800_stddev.c`) as today.

## 5. Interrupts across processes
- **Interprocessor interrupts** (8800 INOP, Polarstar NBW 3808 0000, KA820
  IPINTR): the sender sets `ipi[n]` (atomic OR); CPU n tests it at its
  interrupt check (where `inop_req[n]` is tested today) and clears it when it
  takes the interrupt.
- **Device interrupts:** on the 8800 family only the primary takes them
  (NICTRL); no change. On the 8300 the BI devices interrupt the CPU their
  IDEST names: the primary publishes the levels in `irq_lvl[n]`, the CPU
  process asks for the vector through the mailbox (IDENT is a bus
  transaction answered by the device: it must run in the primary).
- **Interval timers:** each CPU process runs its own (it is part of the CPU),
  driven by the shared time (6).
- **Console interrupts** of a secondary: the primary sets a bit in
  `irq_lvl[n]` when its RXDB queue gets a word.

## 6. Time synchronisation

The hard part. Today simulated time advances in one place; in parallel mode
each CPU process executes at its own host speed, and VMS's SMP code has
timeouts in instruction loops and in clock ticks (the SMP sanity timer,
spin-wait limits): a CPU that falls far behind (host descheduling) makes
VMS bug-check on the others (CPUSANITY, CPUSPINWAIT).

**Proposal: bounded skew (a window).**
- Every CPU counts its executed instructions in `time_q[n]` (published every
  N instructions, e.g. 1000).
- The primary sets `time_limit` = the slowest running CPU's count + W
  (window, e.g. `SET CPU MPWINDOW=200000` instructions). A CPU that reaches
  `time_limit` waits (spin, then sleep) until the window moves. So no CPU is
  ever more than W instructions ahead of the slowest; a descheduled host
  process slows the others down instead of making VMS see a dead CPU.
- Simulated time (`sim_time`, the event queue, device timing, the primary's
  interval timer and TODR) stays the primary's; the secondaries' interval
  timers tick from their own instruction counts, calibrated to the primary's
  rate (as today's TMR1 ticks follow the host clock; decision at
  implementation: instruction-based keeps the guest's view consistent).
- An idle CPU (VMS idle loop, `SET CPU IDLE=VMS`) is "at the limit": it does
  not hold the others back (its count jumps to the window's end while idle).
- THROTTLE applies per process to the instruction rate; the window keeps
  them together.
- With W = QUANTUM and one host core this degenerates into today's
  behaviour; larger W gives more parallelism and more freedom for timing
  races (the test plan varies W).

## 7. SCP, stopping and debugging
- **Stop (Ctrl-E, breakpoint, HALT with SIMHALT, error):** the primary sets
  `cmd[n] = STOP` and changes `run_gen`; each CPU process stops at its next
  instruction boundary, publishes its registers in `regs[n]`, sets
  `state[n] = STOPPED`. The primary waits for all before showing `sim>`.
- **EXAMINE/DEPOSIT** of a secondary's registers (as `cpu_ctx` today) read
  and write `regs[n]`; the CPU process loads them back on RUN. Memory is
  shared, so EXAMINE/DEPOSIT of memory need nothing.
- **Breakpoints** are passed to the CPU processes at RUN (a copy of the
  breakpoint table in the control block); a CPU that hits one stops all as
  above.
- **Step** (`STEP n`): parallel mode is switched off for the step (all CPUs
  in the primary, as today) - a single-step in parallel is not meaningful.
- **SAVE/RESTORE:** only in a stopped state; the CPU registers come from
  `regs[n]`, so the saved file is the same as in single-process mode, and
  RESTORE works in either mode.
- **Debug output** (`SET CPU DEBUG`): each process writes its own file
  (`<debugfile>.cpu<n>`), or sends lines through a ring buffer to the
  primary (decision at implementation).
- **Exit / crash:** the primary sends EXIT; a CPU process exits when the
  primary's process id is gone (checked while waiting), so no orphans.

## 8. What changes in SIMH (the size of it)

| Area | Change |
|---|---|
| `vax_cpu.c` | allocate `M` in shared memory in parallel mode; the CPU-process main loop (one CPU, control block commands); IPI and interrupt checks against the control block; publish/load registers |
| `vax_mmu.h` | in parallel mode: byte/word writes by compare-and-swap; I/O accesses of a CPU process through the mailbox (one branch where `ReadReg`/`WriteReg`/`ReadIO`/`WriteIO` are called) |
| `vax_cpu.c`, `vax_cpu1.c` | interlocked instructions atomic (CAS, global interlock) |
| `vax8800_sysdev.c`, `vax8800_stddev.c`, `vax820_ka.c` | the CPU start functions (`cpu_boot_cpu`, KA820 start) send START to the CPU process; IPRs of a secondary's console through the mailbox |
| new `sim_mp.c`/`sim_mp.h` (or in `vax_cpu.c`) | control block, mailbox, process start/stop, time window |
| `scp.c` | none, if the CPU process is entered before SCP's command loop from `main` through a hook the simulator supplies (to check: SIMH's `sim_vm_init` runs early enough) |

Not touched: device code, the event queue, the single-CPU simulators, the
other simulators.

## 9. Test plan

| # | Test | Pass |
|---|---|---|
| T1 | Single-process mode after the change: every regression of the 8800/8200 work (VMS V4.7/V5.5 boot and SHUTDOWN on 8700, 8800, 8810-8840, 8200, 8300; vax-diag of 8200, 3900, 780) | unchanged results |
| T2 | Unit tests of the shared parts: byte/word writes from 4 processes into one longword (10^8 each), INSQHI/REMQHI on one queue from 4 processes, BBSSI/BBCCI lock/unlock counts | no lost update, queue intact, counts equal |
| T3 | VMS V5.5 on 8820/8840 in parallel mode: boot, START/CPU, all CPUs RUN, SHUTDOWN stops the secondaries | as single-process |
| T4 | Load: 4 CPU-bound DCL loops and a disk-heavy job (BACKUP of the system disk to a second disk) for 30 minutes | no bug check, BACKUP/VERIFY clean, CPU times show parallel speed-up |
| T5 | Memory ordering: T4 on an x86-64 host and on an ARM64 host (Apple or Linux) | no bug check on either; if ARM fails and x86 passes: ordering issue (4.3) |
| T6 | Time skew: T4 with the window W at 1000, 100000, 10^6 instructions, and with one CPU process stopped by the host (SIGSTOP 5 s, SIGCONT) | no CPUSANITY/CPUSPINWAIT bug check; the others wait |
| T7 | SCP: Ctrl-E during T4, EXAMINE of CPU 2's registers, DEPOSIT, CONTINUE; breakpoint on CPU 3; SAVE in parallel mode, RESTORE in single-process mode and on | VMS keeps running after each |
| T8 | Robustness: kill a CPU process; kill the primary | primary reports and stops; CPU processes exit, shared segments removed |
| T9 | VMS V4.7 multiprocessing (8800 ASMP, 8300) in parallel mode | START/CPU, EXECUTE, SHUTDOWN |
| T10 | Speed: VMS V5.5 8840 with 4 compute jobs, single-process vs parallel on a 4+-core host | reported, not pass/fail |

## 10. Risks and open questions
1. **Memory ordering of plain writes** (4.3, T5): if VMS needs more than its interlocked instructions give, every store needs a barrier on weakly ordered hosts (slow) or parallel mode is limited to x86 hosts.
2. **Time window size** (6, T6): too small gives little parallelism, too large risks VMS's sanity timers; it may need to differ per guest (VMS V4 ASMP vs V5 SMP).
3. **I/O-heavy guests** gain less: every device register access of a secondary is a round trip to the primary (a few microseconds).
4. **Debugging guest problems** becomes harder (non-reproducible runs); single-process mode remains the tool for that.
5. **Platform coverage:** `sim_shmem` exists for Windows and POSIX; the atomic operations depend on the compiler's built-ins (`__sync`, MSVC Interlocked*): hosts without them get single-process mode only.
6. **Which simulators first:** the 8800 family (only the primary takes device interrupts: simplest); the 8300 (KA820 targeted interrupts) second.

## 11. Effort (rough)
Shared memory and atomic writes, mailbox, CPU-process loop: the core. Time
window and SCP integration: the larger part of the risk. Tests T1-T10. A
first working version for the 8800 family is a project of several sessions,
done in steps that each keep single-process mode unchanged (T1 after every
step).
