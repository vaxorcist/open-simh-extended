<!-- open-simh-extended/docs/SIMH_MP_processes_design.md  v13, 2026-12-25 (v13: section 25, step S9 (HELP, SHOW CPU MP, user guide, README) and T10 on Ulli's host; v12: section 24, interprocessor interrupts delivered at once in both modes (Ulli's decision on section 23), known issues 245 and 246; v11: section 23, a secondary's breakpoint and CONTINUE (known issue 244), VMS V4.7 STOP/CPU (known issue 243) and the question of prompt IPINTR delivery; v10: SET CPU MPIDLE for MP=TURNS, section 22; v9: S5 done: breakpoints, T7 SAVE/RESTORE, T8, section 21; v8: debug time stamps (S5), the speed question answered, a proposal for MP=TURNS, section 20; v7: the VAX 6600 and step S4 (time window) done, section 19; v6: step S8 (VAX 8300) done, VMS V4.7 tests, two core fixes, section 18; v5: the VAX 6200-6500 part of S7 done, debug files per CPU process (part of S5), section 17; v4: step S3 and the VAX 8800 part of S6 done, section 16; v3: Ulli's answers to M-1..M-12 (section 14); implementation decisions of steps S1 and S2 (section 15); v2: approved by Ulli and Kyle; scope widened to every multiprocessor VAX model (VAX 6000 added, section 12), implementation steps (section 13), questions to settle before the work starts (section 14); v1: first design: one host process per simulated CPU for the multiprocessor VAX simulators (vax8800, vax8200), with shared memory, a cross-process protocol, time synchronisation and a test plan; for Ulli and Kyle to review; nothing implemented) -->
# One host process per simulated CPU: design (v13)

**Status (v2, 2026-12-23):** approved by Ulli and Kyle ("Please start
implementing this for all MP VAX models").  Sections 1-11 are v1 as
reviewed; sections 12-14 are new in v2.  Nothing is implemented yet.

**Status (v1):** design for review (Ulli, Kyle). Nothing is implemented. Facts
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
  (a CPU register: `DEPOSIT CPU QUANTUM n`; v11 corrected: there is no
  `SET CPU QUANTUM=`); `cur_cpu` is the running CPU. Interlocked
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

## 12. All multiprocessor VAX models (v2)

v1 covered the VAX 8800 family and the 8300.  Since then the `vax6000`
simulator has come (VAX 6000, up to six CPUs).  The three simulators that
build with `VAX_MP` (`VAX/vax_defs.h`), checked in `integration` 5f42878:

| | VAX 8300 (`vax8200`) | VAX 8800 family (`vax8800`) | VAX 6000 (`vax6000`) |
|---|---|---|---|
| CPUs (`KA_NUM`) | 2 KA820 | 4 (8820-8840; 8800: 2) | 6 (6200: 4 KA62A; 6300/6400/6500/6600: 6) |
| Bus of the CPUs | VAXBI | NMI | XMI |
| Device interrupts | to the KA820 named by the device's IDEST | only the primary (NICTRL) | to the CPUs in each adapter's destination mask (DWMBA BIDR, KDM70 +48, DEMNA PDB mask); IDENT: first CPU wins |
| Interprocessor interrupt | KA820 IPINTR | INOP / Polarstar NBW | IP IVINTR window (2101 0000) |
| Secondary's console | RXCD (`vax820_ka.c`) | console registers per CPU (`vax8800_stddev.c`) | CCA buffers, polled by the primary at each clock tick (`vax6000_con.c`) |
| Per-CPU timers | KA820 interval timer | interval timer per CPU | SSC timers 0/1 per CPU (`ka_unit[2 * KA_NUM]`, SIMH units in the event queue), interval timer |
| Other per-CPU hardware | KA820 node registers, EEPROM | MCSTS/NICTRL/COR | KA62A/KA64A/KA65A/KA66A node registers (XBER NHALT/NRST written by other CPUs), CSR1/CSR2, the FV64A vector processor of a CPU (`vax_vector.c`) |
| Guests that use more than one CPU | VMS V4.7 ASMP | VMS V4.7 ASMP (8800), V5.5 SMP | VMS V5.5 SMP |

Consequences for the design:
- The VAX 6000 is the general case of section 5: device interrupts may go
  to any CPU.  The primary keeps the devices and computes, per CPU, the
  levels the destination masks give it (`irq_lvl[n]`); a CPU process asks
  for the vector through its mailbox, the IDENT runs in the primary, so
  "first CPU wins" stays a decision taken in one place.
- Registers of one CPU that another CPU writes (XBER NHALT/NRST, the IP
  IVINTR window) are system state: they stay in the primary, which turns
  them into commands (STOP, RESET) or `ipi[n]` for the CPU process.
- The SSC timers are SIMH units today.  In a CPU process they are driven
  by that process's instruction count (section 6), not by the primary's
  event queue; in single-process mode nothing changes.
- The FV64A belongs to its CPU and runs inside that CPU's process (it is
  synchronous today, known issue 227).

## 13. Implementation steps (v2)

Each step keeps single-process mode (`MP=TURNS`) unchanged and ends with
T1 for all three simulators; each is a commit of its own.

| Step | Work | Tests |
|---|---|---|
| S1 | Shared core (`VAX/vax_mp.c`, `vax_mp.h`, new): control block, segments, mailbox, process start and exit, `SET CPU MP=`, `SHOW CPU MP`; the CPU-process main loop entered before SCP's command loop | T1; a CPU process that only answers RUN/STOP |
| S2 | Memory: `M` in shared memory, atomic byte/word writes, atomic interlocked instructions, the global interlock | T1, T2 |
| S3 | I/O through the mailbox (ReadReg/WriteReg and IPR paths that reach system state), machine checks returned | T1, T2 |
| S4 | Time window, idle, per-process timers, THROTTLE | T1, T6 (parts) |
| S5 | SCP: stop, registers, EXAMINE/DEPOSIT, breakpoints, SAVE/RESTORE, debug files | T1, T7, T8 |
| S6 | VAX 8800 family: CPU start/stop, INOP/NBW, secondaries' console | T3, T4, T6, T9 on 8820-8840 |
| S7 | VAX 6000: CPU start/stop through the CCA and XBER, IP IVINTR, interrupts by destination mask, SSC timers, FV64A | T3, T4, T6 on 6220-6460, 6560, 6660 |
| S8 | VAX 8300: KA820 start/stop, IPINTR, BI interrupts by IDEST, RXCD | T3, T9 on the 8300 |
| S9 | HELP, known issues, README; T5 and T10 on Ulli's and Kyle's hosts | T5, T10 |

## 14. Questions to settle before the work starts (v2)

Asked on 2026-12-23; the proposals are Claude's.

**Ulli's answers (2026-12-23):** M-1: his host is Debian 12 (Linux 6.1),
x86-64, Intel Core i5-8250U, 4 cores, 8 threads; speed gain and ARM are
not important.  M-2: nobody known for T5 (ARM64); parallel mode limited
to x86-64 is fine for now; Ulli runs T10.  M-3 to M-9: as proposed.
M-10: decided later (not needed while parallel mode is x86-64 only).
M-11: VMS V5.5 on the 6000 and 8800, VMS V4.7 on the 8800 and 8300;
others probably later.  M-12: Kyle watches, but takes no part himself.

- **M-1 Hosts.** On which hosts will parallel mode run (operating system,
  x86-64 or ARM64, number of cores)?  Proposal: POSIX first (Linux and
  macOS, x86-64 and ARM64), Windows later.  Claude's workspace is Linux
  x86-64 with 2 cores: correctness can be tested there with up to six CPU
  processes, but not the speed-up (T10) and not ARM (T5).
- **M-2 T5 and T10.** Will Ulli and/or Kyle run T5 (an ARM64 host) and T10
  (4 or more cores)?  Without T5 parallel mode would be limited to x86-64.
- **M-3 Order.** S1-S5 shared, then the 8800 family (S6), the VAX 6000 (S7),
  the 8300 (S8).  Proposal: yes.
- **M-4 Commands.** `SET CPU MP=PROCESSES|TURNS` (default TURNS),
  `SET CPU MPWINDOW=n` (instructions; default 100000, T6 decides the
  final value), `SHOW CPU MP` (mode, window, per CPU: process id, state,
  instruction count).  Proposal: yes.
- **M-5 Default mode.** TURNS stays the default until T3-T9 pass on all
  three simulators and Ulli and Kyle agree to change it.  Proposal: yes.
- **M-6 Branch and integration.** A new topic branch `mp-processes` from
  `integration`, patch 44; `integration` moved up after each step whose T1
  passes (parallel mode marked experimental in HELP until M-5).  Proposal:
  yes.
- **M-7 More CPU processes than host cores** (e.g. a 6460 on a 4-core
  host): allowed with a warning at BOOT (correct but slower).  Proposal:
  yes.
- **M-8 THROTTLE in parallel mode.** It throttles the primary; the window
  keeps the secondaries with it.  Proposal: yes.
- **M-9 Debug output** (`SET CPU DEBUG` in parallel mode): one file per CPU
  process (`<debug file>.cpu<n>`, lines stamped with the instruction
  count) rather than relaying lines to the primary (that would slow every
  CPU).  Proposal: files.
- **M-10 If T5 fails on ARM64** (memory ordering, 4.3): a store barrier
  after every guest memory write on weakly ordered hosts (automatic, slower)
  rather than x86-64 only.  Proposal: barrier.
- **M-11 Guests.** VMS V5.5 (6000, 8800) and V4.7 (8800, 8300) are the
  test guests.  Any other multiprocessor guest to cover (VMS V5.5-2,
  ULTRIX SMP)?
- **M-12 Kyle's part.** Review on GitHub (a pull request into
  `integration` per step), or does Kyle take on parts himself (e.g.
  Windows, the ARM runs)?

## 15. Implementation decisions (v3, steps S1 and S2)

Decided by Claude while implementing (`VAX/vax_mp.c`, `vax_mp.h`), for
review:

1. **Fork instead of a hidden command-line switch (3).**  The primary
   forks the CPU processes at the start of every run (sim_instr entry).
   A fork copies the whole simulator, so a CPU process has exactly the
   primary's configuration, registers and per-CPU state without any of it
   being passed; at the end of the run each CPU process hands its per-CPU
   state back through the control block and exits.  So between runs the
   primary holds every CPU, and EXAMINE, DEPOSIT, SAVE, RESTORE and every
   SET command (also SET CPU MODEL, memory size, breakpoints) work exactly
   as with MP=TURNS: the next run's processes start from the result.
   Cost: one fork per CPU per run start (cheap; the shared guest memory
   is not copied).  POSIX only (M-1: Linux first); Windows would need the
   design's switch plus a way to pass the configuration.
2. **Process creation per run**, not once at BOOT (3, "decided at
   implementation"): it follows from 1.
3. **The CPU process's copy of the simulator** is cut down at once: its
   event queue is emptied by unlinking (no sim_cancel, which could act on
   the devices' threads that a fork does not copy), the asynchronous I/O
   lock is set up afresh, SIGINT is ignored (Ctrl-E belongs to the
   primary), Linux's PR_SET_PDEATHSIG ends it with the primary, it writes
   no output (debug and log off: M-9's per-process debug files come with
   S5), and it ends with _exit (no atexit handlers, no stdio flush of the
   copied buffers).
4. **Per-CPU state hand-over:** `mp_register_state (base, elem_size)`
   registers an array whose element n is CPU n's; the core registers
   cpu_ctx, cpu_mp_run and the two translation buffers.  The models
   register theirs in S6-S8.
5. **Guest memory:** `SET CPU MP=PROCESSES` moves M into a shared memory
   segment (`simh-vaxmp-<pid>-memN`), `MP=TURNS` back to calloc; SET CPU
   nM allocates a new segment.  Segments are removed at exit.
6. **Atomic stores:** MP_MERGE (a compare-and-swap loop) in WriteB,
   WriteW, WriteU (vax_mmu.h) and in the byte DMA writes of vax_bi_dma.c
   and vax_demna.c, only while CPU processes run (`mp_atomic`); MP=TURNS
   keeps the plain read-modify-write.
7. **Interlocked instructions:** all seven hold one interlock (a spin lock
   in the control block, with sched_yield after 1000 spins) for the whole
   instruction, also BBSSI, BBCCI and ADAWI (4.3 proposed a CAS for
   those): their byte or word store is an atomic merge anyway, and one
   lock keeps every interlocked instruction atomic against every other.
   An abort (fault, stop) releases it.
8. **Not yet routed (S3, S6-S8):** a model that starts, halts or deposits
   into a secondary while CPU processes run (`cpu_start`, `cpu_setreg`,
   `cpu_mp_stop`) stops the run with a message (`mp_route_check`).
   `SET CPU MPSTART=n:address` starts a halted secondary at sim> (a test
   aid in both modes).

**S1/S2 results (2026-12-23):** T2 on vax6000 (6460, six CPUs), vax8800
(8840, four) and vax8200 (two): word stores into shared longwords, ADAWI
on one word, a BBSSI/BBCCI spin lock around a plain ADDL2, and INSQTI/
REMQHI on one 16-entry queue, all CPUs at once: every count exact, the
same as MP=TURNS.  A scratch build without the atomic merge and without
the interlock loses thousands of updates (and hangs in the queue test),
so the test does detect races on this 2-core host.

## 16. Step S3 and the VAX 8800 family (v4)

Commit `mp-processes` 07dc457, `integration` 24aac73 (README v27); patch
44 v2.

**Generic (`vax_mp.c`, `vax_cpu.c`, `vax_mmu.h`), decided by Claude:**
1. **I/O mailbox:** in a CPU process every I/O space access of
   `vax_mmu.h` (MP_READIO ... MP_WRITEREGU) and the IPRs the model names
   go to the primary.  The primary serves the mailboxes at its turn ends
   (every QUANTUM instructions) and while it waits for the end of a run,
   with cur_cpu set to the asking CPU and its own setjmp: an abort in the
   access (machine check, reserved operand) is handed back and raised in
   the CPU process, with the state the model registers for the frame
   (`mp_register_abort_state`).  Afterwards the primary re-evaluates its
   own interrupts.
2. **Shared flags** (`mp_share`): a pointer the model uses for an array
   points to that array at sim> (so registers, SAVE and RESTORE see it)
   and, during a run, to a copy in the control block's pool.
3. **Timer units of a secondary** (`mp_register_unit`): taken out of the
   primary's event queue for the run, run in the CPU process, put back
   with the time left at the end.
4. **Start, halt:** `cpu_setreg`/`cpu_start` of a halted secondary put the
   registers and the start into the control block; the CPU process,
   waiting while its CPU is halted, starts it.  A secondary that halts
   (HALT, `cpu_mp_stop`) tells the primary, which runs the model's
   console code (`rxcd_halt`) and updates its view of the CPU; a halt the
   primary requests is done by the CPU process at its next turn end.
5. **Interrupts** set by another process are seen at the next turn end
   (SET_IRQL every QUANTUM instructions in both kinds of process).
6. **No idling of the primary** while CPU processes run: a secondary
   waiting for its mailbox would wait for the primary's sleep.  (The time
   window, S4, comes later.)
7. **Each run start forks**, including the short runs between expect
   actions of a script (SIMH stops and continues for each): every
   hand-over is exercised many times per test.
8. **Models switch it on** (`mp_model_ok`): until a model is done, the
   start of a secondary by its guest stops the run with a message.

**VAX 8800 family (`vax8800_sysdev.c`, `vax8800_stddev.c`):** INOP
requests and the secondaries' console interrupt flags are shared; RXCS,
RXDB, TXCS, TXDB (the secondaries' consoles) and NMIFSR, NMISILO, NMIEAR,
NMICLR go to the primary; MCSTS, NICTRL, COR and the TMR1 timer of a
secondary stay with its process; NBI, DWBUA, memory and NMI fault
interrupts are only taken in the primary (only the primary takes them on
the hardware too, NICTRL); the NMI timeout state (NMIFSR, NMIEAR, the
machine check code) goes with a machine check to the CPU process.
Limitation: an NMI write timeout of a secondary raises the NMI fault
interrupt on the primary.

**Results:** tests/vax_mp/README.txt v2 (VMS V5.5 SMP on the 8840 and
8800 with MP=PROCESSES to SHUTDOWN COMPLETE; four processes on four CPUs
at once; 8820: 42 s against 79 s per loop).  On a host with fewer cores
than CPU processes, spinning CPUs lose time while the host deschedules a
lock holder.

**Next:** the VAX 6000 (device interrupts to any CPU by destination
mask, IDENT in the primary, the CCA console, NHALT/NRST, the SSC timers,
the KA private space in the CPU process) and the VAX 8300 (KA820 IDEST
interrupts, IPINTR, RXCD); then the time window (S4), SCP details (S5),
the VMS V4.7 tests (Ulli's V4.7 image is needed in the workspace).

## 17. The VAX 6000 family (v5)

Commit `mp-processes` (this step), README v28; patch 44 v3.

**Generic additions (`vax_mp.c`), decided by Claude:**
1. **Per-CPU parts of a structure** can be handed over
   (`mp_register_state_part`: base, stride, size), also for the abort
   state (`mp_register_abort_state_cpu`).  The VAX 6000 hands over only
   the parts of a KA_CTX that belong to the CPU process.
2. **Model hooks:** `mp_io_local` (an I/O access the CPU process does
   itself), `mp_publish` (the primary publishes state for the CPU
   processes at each turn end) and `mp_call` (an MP_CALL request the
   primary answers, here the IDENT of an interrupt).
3. **Translation buffers** are not handed over any more (64 KB of state
   per CPU did not fit; the ptlb was cut off without a message): the
   primary invalidates the TLBs of each CPU at the end of a run.  A
   registration that does not fit is refused with a message.
4. **Console deposits and a start** that a halted CPU process has not
   taken when a run ends go into that CPU's state at the end of the run.
   Found with the VAX 6400: VMS gives D/G (SP) and START to the
   secondaries' consoles in different runs; the deposit was lost and the
   secondaries started with SP 0 (machine checks at the first instruction
   after MAPEN, then a stack in nonexistent memory).
5. **Debug output** (part of S5): with SET DEBUG each CPU process writes
   to a file of its own, the debug file's name with `-cpuN` added
   (`simh-cpuN.dbg` when the debug output goes to the console); new files
   with each new debug file, appended over the runs; the primary says
   once where they are.

**VAX 6000 (`vax6000_ka.c`, `vax6000_defs.h`, `vax_vector.c`):**
- shared: the CPUs' own interrupt requests (`cpu_int_rp`, also through
  STD_SET_INT/STD_CLR_INT; the registers keep the home array), MEMERR,
  the secondaries' ICCS, and the XMI INTR levels of each CPU (`ka_xl`,
  published by the primary from the DWMBAs, KDM70s and DEMNAs);
- in the CPU process: CSR1, the ROM, the SSC (but not its console and
  TODR mirrors 1B-23), the KA65A's DAL registers and MAXMI RAM, IP
  IVINTR writes, a bus timeout in private space; the SSC timers; the
  KA_CTX parts SSC, CSR1, CADR, MSER, CREG, ACCS, the KA64A cache
  registers (also abort state), DCSR, MAXMI; the FV64A state;
- in the primary: EEPROM, battery RAM, WE IVINTR, XMI and I/O adapter
  space, TODR, SAVPC/SAVPSL, the secondaries' TXDB (characters and
  console functions), the IDENT of a device interrupt (MP_CALL);
- the 6600 (KA66A, NVAX IPRs) is not done: `mp_model_ok` stays 0 for it.

**Results** (tests/vax_mp/README.txt v3; host here: 2 cores):
- T2 on the 6460 (6 CPUs): exact; VAX 8840 T2 exact after the generic
  changes.
- VMS V5.5 SMP with MP=PROCESSES to SHUTDOWN COMPLETE: 6220, 6240, 6460,
  6560 (STOP/CPU and START/CPU on the 6220; on the others the script's
  STOP/CPU 2 came while CPU 2 was still starting); all CPUs joined on the
  6440 and 6360 (a shorter script without shutdown).  The 6400 and
  6500 secondaries join late (also with MP=TURNS: about 1.2 billion
  instructions after boot), with 6 processes on 2 host cores later still.
- tests/vax6000_vector/vector.ini 6420 2 with MP=PROCESSES (FV64A on CPU
  0 and on a secondary): VT errors=0, VARITH as expected, UETVECTOR on 2
  vector processors ended without errors.
- MP=TURNS unchanged: 6240 (final build) and 6460 (a build of this step
  before the deposit fix, which touches only MP=PROCESSES) VMS SMP to
  SHUTDOWN COMPLETE.

**Next:** the VAX 8300 (KA820), the KA66A, the time window (S4), the rest
of S5, the VMS V4.7 tests (Ulli's V4.7 image is needed in the workspace).

## 18. The VAX 8300, VMS V4.7, two core fixes (v6)

Commit `mp-processes` 8a9ca34, `integration` 1bc1105 (README v29); patch 44 v4.

**VAX 8300 (`vax820_*.c`), decided by Claude:** the KA1 takes only its own
clock, IPINTR, console output and serial-line interrupts (as with
MP=TURNS); those requests (`tmr_int`, `ipir`, `tto_int`, `slu_int`) and
the KA1's ICCS/NICR are shared and changed with atomic operations
(`MP_BSET`/`MP_BCLR`, a compare-and-swap loop for the KA1's ICCS, whose
DON and ERR the primary's timer sets).  The KA1's process keeps its
control store patches, CADR, cache marks, machine check flag, TXCS and
console output unit.  The primary keeps the BIIC, boot RAM, EEPROM, PCSR
(abort state for a machine check), the serial lines (vector through
MP_CALL), RXCD, TODR, the timer's ICR and IPIR (it sets the target's
IPINTR source in the BIIC).

**Core:** the V and C bits an IPR sets (KA820 RXCD overflow) go back to
the CPU process with the answer.

**Two bugs found with the 8300 (known issues 239, 240):** a CPU process
did not count simulated time, so no timer unit of a secondary ever ran
in its process (also on the 8800 and 6000: no interval timer interrupts
on the secondaries until now); and shared state was copied with a size
rounded up to 8 bytes, which overwrote the next variable.  Earlier
speed figures with MP=PROCESSES need repeating.

**VMS V4.7** (Ulli's VMS047.R81 with his kits VMSMPN044 and VMSMPS044
installed by VMSINSTAL from TQ, no login: tests/vax_mp/README.txt v4,
v47/): START/CPU, the attached processor IDLE and EXECUTE, STOP/CPU,
START/CPU, SHUTDOWN on the 8800 and 8300, both modes; with
MP=PROCESSES both loops run at once (30 s CPU each after 30 s).

**Speed (open):** on this 2-core host, with only CPU 0 running, the
primary used 5-6 s of host CPU time for a DCL loop that cost 14-16 s
with MP=TURNS (the same simulated time passed, which includes time the
idle code skips); the cause is not found yet; it
is not the raw instruction speed (a tight loop takes the same time).

**Next:** the KA66A (VAX 6600), the time window (S4), the rest of S5,
the speed question.

## 19. The VAX 6600 and the time window (v7)

Commit `mp-processes` e40ac46, `integration` 6605c94 (README v30); patch
44 v5.

**VAX 6600 (KA66A), decided by Claude:** in the private space a CPU
process does its NCSR, ROM, IPORT and IPR window itself (IPRs the
primary must do go there through ReadIPR/WriteIPR as on the other
models); the watch chip (one, the boot CPU's), the OPORTs, UART, the
RAMs of the system support space, the EEPROM and an address nobody
answers are the primary's.  The NVAX IPRs, NCSR, ICR base and P-cache
tags go with the CPU process; CEFADR/CEFSTS, which a failed read the
primary did sets, come back as abort state.  The B-cache tags (256 KB per
CPU, too big for the hand-over area) stay with the CPU process for one
run only: VMS writes them to initialize the caches.

**The time window (step S4, section 6 as designed, with these
decisions):**
1. The counts are kept at the turn ends (every QUANTUM instructions, in
   `mp_poll`), in the control block, one per CPU, wrapping 32-bit
   numbers compared by their difference.
2. A CPU is in the window while it runs.  It is out of it while halted,
   while it waits for the primary's answer to an I/O access (its count
   stands still through no fault of its own), and at the end of a run.
   One that comes back starts at the slowest count of the others, so no
   one waits for it to make up time it could not run.
3. A CPU more than MPWINDOW instructions ahead of the slowest CPU in the
   window yields its host core (sched_yield, then 0 ms sleeps) until the
   slowest one is within the window.  The primary goes on serving the
   mailboxes while it waits, and returns to its own checks now and then;
   a CPU process stops waiting at a stop or halt request.
4. Idle CPUs are not treated specially: VMS's idle loop runs in a CPU
   process (the primary does not idle while CPU processes run), so an
   idle CPU's count goes on.
5. Default 100000 (section 14, M-4); MPWINDOW=0 switches it off; SHOW CPU
   MP counts the waits per CPU.

**Result:** the 6660 with six CPU processes on two host cores
bug-checked with CPUSPINWAIT without the window and runs with it (all
CPUs join at once, SHUTDOWN COMPLETE); all other tests unchanged
(tests/vax_mp/README.txt v5).

**Next:** the rest of S5 (debug time stamps, known issue 238), the speed
question (section 18), T6 on Ulli's host (window sizes, a CPU process
stopped with SIGSTOP), S9 (HELP, documentation, the default mode).

## 20. Debug time stamps; the speed question (v8)

Commit `mp-processes` a6177dc, `integration` f58f4f7; patch 44 v6.

**Debug time stamps (S5, known issue 238, fixed):** a CPU process's
simulated time now goes on from the primary's at the fork, so the time
stamps of `<debug file>-cpuN` can be lined up with the primary's file
(within one run; each run's CPU processes start again from the
primary's time).

**The speed question (section 18), answered:** the extra host CPU time
of MP=TURNS is not slower instructions: with the same simulated time
TURNS executed about twice as many instructions (gprof of a whole run:
4.7 against 2.5 billion instruction fetches; a tight loop runs at the
same speed in both modes).  The other CPUs execute too: VMS V5.5 does
not halt a secondary at STOP/CPU (SHOW CPU MP after STOP/CPU/ALL: all
three secondaries still running, at IPL 31), and an idle CPU runs VMS's
idle loop.  With MP=TURNS one host thread runs all of them in turns of
QUANTUM instructions, so a single busy job gets about 1/N of it; with
MP=PROCESSES the busy CPU has a host core of its own.  This fits Ulli's
8840 figures (TURNS 14 VUPs, TURNS with STOP/CPU/ALL 20, PROCESSES 45).
Consequence for MP=PROCESSES: every secondary, idle or stopped, keeps a
host core busy; more CPU processes than cores slow the busy ones down.

**Proposal (for Ulli's decision, not done):** MP=TURNS could end the turn
of a CPU at once when the idle detection (SET CPU IDLE=VMS) sees it in
VMS's idle loop, and idle the host only when every running CPU is idle.
A single job on an 8840 would then get nearly the whole host thread.
It changes the reference mode's timing, so it waits for a decision.
Stopped secondaries (IPL 31 loop) are not seen by the idle detection
and would still take their turns.

**Next:** the rest of S5 (breakpoints in CPU processes, T7/T8), S9.

## 21. Step S5 finished: breakpoints, T7, T8 (v9)

Commit `mp-processes` bc8082a, `integration` 31c70d5; patch 44 v7.

- **Breakpoints:** a CPU process has the breakpoint table of the fork;
  one it hits ends its run with "Breakpoint", the primary stops all and
  says "CPU n stopped: Breakpoint, PC=..." (the simulator's stop texts
  are used now; before, the message said "Error 2").  SCP shows the
  primary's PC, as with MP=TURNS ("stopped while KAn was running").
- **Ctrl-E, EXAMINE, DEPOSIT, CONTINUE:** each expect action of every
  test script is such a stop and continue; they pass hundreds of times
  per test.  At sim> the primary holds every CPU.
- **SAVE/RESTORE (T7):** SAVE did not keep the secondaries at all,
  in either mode (known issue 241): the CPU registers of the other CPUs,
  which CPUs run, and per model their hardware state now have hidden
  registers.  SAVE in one mode and RESTORE in the other pass on the
  6240, 8840 and 8300.  SCP's SAVEDATA keeps only one byte (known issue
  242, upstream), so typed array registers are used.
- **T8:** a killed CPU process stops the run with a message (its
  progress in that run is lost); a killed primary takes its CPU
  processes with it, and the next simulator removes its shared segments.
- **Single step:** STEP n counts the primary's instructions, as with
  MP=TURNS; the CPU processes run meanwhile (tested: STEP 5 twice on a
  6220 with CPU 1 running gives the same CPU 0 registers in both modes,
  tests/vax_mp/t7/st.ini).  Not changed (design 7 proposed MP=TURNS for
  a step; MP=TURNS can simply be set for stepping).

**Next:** S9: HELP and documentation, T5/T6/T10 on Ulli's host, and the
decisions open for Ulli and Kyle (the default mode, the MP=TURNS
proposal of section 20).

## 22. SET CPU MPIDLE (MP=TURNS) (v10)

Ulli asked for the proposal of section 20 as an option.  Commit
`mp-processes` 23b54c7, `integration` f23c103 (README v31); patch 44 v8.

- `SET CPU MPIDLE` / `SET CPU NOMPIDLE` (default NOMPIDLE, register
  MPIDLE, shown by SHOW CPU MP, HELP CPU).  Only for MP=TURNS (with
  MP=PROCESSES the primary does not idle while CPU processes run).
- When the idle detection (SET CPU IDLE=VMS) sees the running CPU in
  its guest's idle loop, its turn ends at once and it is marked idle; the
  mark is cleared when the CPU gets its next turn.
- The host sleeps (sim_idle, until the next event) only in CPU 0's idle
  turn and only when the other running CPUs' last turns ended idle too.
  CPU 0 takes most device interrupts; a request for a secondary waits at
  most for one round of turns.
- As on a single-CPU VAX with IDLE, simulated time then follows host
  time while the guest waits (a DCL WAIT 5 takes 5 s).
- Stopped secondaries of VMS V5.5 (the IPL 31 loop, section 20) are not
  seen by the idle detection and still take their turns.

**Results (2-core host):** 8840 VMS V5.5, one DCL loop of 20000
iterations, the other three CPUs idle (tests/vax_mp/vup8.ini turns all):
NOMPIDLE 24.2 s and 28.1 s, MPIDLE 6.5 s and 9.0 s.  With MPIDLE, VMS
V5.5 SMP 6240, 6460 and 8840 (START/STOP CPU, SHUTDOWN COMPLETE, all
CPUs joined), VMS V4.7 8300 and 8800 (IDLE, EXECUTE, DEVOFFLINE,
EXECUTE, SHUTDOWN COMPLETE; one 8800 run lost its place in the script
and was repeated).  Known issue 243 (V4.7 STOP/CPU) also with MPIDLE,
as without.

## 23. A secondary's breakpoint; VMS V4.7 STOP/CPU (v11)

Commit `mp-processes` 1df8a90; patch 44 v9.

- **Breakpoints (known issue 244, fixed):** section 21 tested the stop at
  a secondary's breakpoint, but not that CONTINUE gets past it.  It did
  not: SCP passes a breakpoint only at the simulated time it fired at,
  and that time runs with the primary, so the secondary stopped again at
  once, in both modes.  A secondary that stopped the run at a breakpoint
  now skips the test at its first instruction of the next run if it is
  still at that PC (MP=PROCESSES: the primary records it from the CPU
  process's stop reason and PC; the copies go with the next CPU
  processes).  tests/vax_mp/t7/bk.ini.
- **VMS V4.7 STOP/CPU (known issue 243, analysed):** the dead process is
  a VMS V4.7 bug: its stop code does not wait for the attached processor
  to save its process (the wait loop's test has the wrong sense) and
  requeues a process whose saved context is stale.  The hardware nearly
  always wins the race (the IPINTR arrives within about a microsecond);
  MP=TURNS with 100-instruction turns loses it often (4 of 10 runs; with
  QUANTUM 1: 0 of 3).
- **Open question for Ulli and Kyle:** should an IPINTR reach its target
  before the sender goes on?  MP=TURNS: end the sender's turn when it
  writes an IPIR for another CPU, so the target runs next.  MP=PROCESSES:
  the receiving CPU process looks at its IPINTR request at once (or the
  sender waits, bounded, until the target has taken it).  Both would
  bring the simulators closer to the hardware's timing for every guest;
  the cost is extra turn switches (TURNS) or a shared-flag test per
  instruction (PROCESSES), to be measured.

**Next:** Ulli's decision on the IPINTR question; S9; T5/T6/T10 on
Ulli's host; the default mode.

## 24. Interprocessor interrupts at once (v12)

Ulli's decision on section 23: both modes.  Commit `mp-processes`
2e1bc68; patch 44 v10.  Details and test results: known issues 243, 245,
246.

- **The hook:** a model calls `cpu_mp_ipi (target)` when the running CPU
  sends an IPI: KA820 IPIR (`ka_send_ipintr`), VAX 8800 INOP and the
  Polarstar NBW register, VAX 6000 IP IVINTR (`ka_ivintr`; not the write
  error IVINTR, which is no IPI).
- **MP=TURNS:** the sender's turn ends after the instruction; the target
  runs next (`cpu_mp_want`), its interrupts re-evaluated at the switch.
- **MP=PROCESSES:** per CPU an IPI count and an acknowledgement in the
  control block (`MP_IPI`, one cache line each).  The target reads its
  count at every instruction; on a change it re-evaluates its interrupts
  and acknowledges after `MP_IPI_GRACE` (20) more instructions, or at
  once in a wait (mailbox, time window, halted).  The sender waits for
  the acknowledgement, at most `MP_IPI_WAIT` (10) ms, except when the
  target is the primary or the sender is the primary serving a CPU
  process's request; two CPUs that IPI each other acknowledge each other
  while they wait.  Seeing the IPI at once alone was not enough (the
  host may not run the target then); the wait gives the target the head
  start it has on the hardware.  SHOW CPU MP counts the waits and
  time-outs per sending CPU.
- **Found on the way:** 245 (VAX 6000 request words now changed
  atomically with MP=PROCESSES) and 246 (the primary now serves the
  mailboxes while it spins for the interlock).
- **Cost:** a load and a compare per instruction with MP=PROCESSES; an
  extra turn switch per IPI with MP=TURNS.  On this 2-core host the
  8840 DCL loop times differ by less than the host's noise.

**Next:** S9; T5/T6/T10 on Ulli's host (with SHOW CPU MP: IPI waits and
time-outs on a 4-core host); the default mode.

## 25. Step S9; T10 on Ulli's host (v13)

Commit `mp-processes` 6842f22, `integration` aa18147 (README v33); patch
44 v11.

- **HELP CPU** (multiprocessing part) rewritten: QUANTUM, the hosts (POSIX
  with `shm_open` and GCC atomics; tested on Linux x86-64 only: the earlier
  "Linux, macOS" was never tested on macOS), the modes, the window, the
  interprocessor interrupts, `sim>` behaviour, debug files, CPU numbers,
  errors, known issue 247.
- **SHOW CPU MP:** QUANTUM; only the model's CPUs, the primary first, by
  the guest's CPU numbers; waits on a line of their own.
- **Models tell the core** their CPU count (`mp_cpu_count`) and, on the VAX
  8800, the guest's CPU numbers (`mp_cpu_num`); CPU processes, messages,
  debug file names and MPSTART follow them (known issue 248).
- **User guide:** `docs/SIMH_MP_processes_user.md` v1. README v32/v33.
- **T10 (Ulli, 4-core host, VAX 8840, VMS V5.5, MPVUPS.COM 4 workers x
  10000):** MP=PROCESSES 228.0, 229.7, 205.6 VUPs; MP=TURNS 60.8, 57.3,
  58.9 VUPs: about 3.7 to 3.9 times.  SHOW CPU MP: the secondaries waited
  for no IPI; CPU 0 waited for 2401, 2533, 2705 (counts since MP=PROCESSES
  was set, so mostly from boot and startup; about 130-170 per MPVUPS run),
  of which 28, 30, 32 timed out (about 1.2%, each costing the primary up
  to 10 ms).  Why a target did not acknowledge within 10 ms on a host with
  a core per CPU process is not known yet (host scheduling of four busy
  processes plus the host's own work is the likely cause; not checked).

**Open:** T6 (window sizes, a stopped CPU process) and T5 (ARM64) on a
host; the decisions on the default mode, MPIDLE, and known issue 247;
the IPI time-outs above.
