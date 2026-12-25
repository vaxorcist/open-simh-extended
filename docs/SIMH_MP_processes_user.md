<!-- open-simh-extended/docs/SIMH_MP_processes_user.md  v2, 2026-12-25 (v2: MPVUPS.COM v2 (many workers, the job's quotas), T4.COM; v1: user guide for SET CPU MP=PROCESSES and MP=TURNS: commands, hosts, quick starts, measuring with MPVUPS, SHOW CPU MP, limits, troubleshooting; step S9 of docs/SIMH_MP_processes_design.md) -->
# Multiprocessor VAXen on host cores: user guide (v2)

This guide is for using the multiprocessing modes of `vax8200`, `vax8800`
and `vax6000` in open-simh-extended. How they work inside, and why, is in
`docs/SIMH_MP_processes_design.md`; known problems are in
`docs/SIMH_known_issues.md` (cases 225, 242, 243, 247). `HELP CPU` in the
simulators has the short form.

## 1. The two modes

| | `SET CPU MP=TURNS` (default) | `SET CPU MP=PROCESSES` (experimental) |
|---|---|---|
| How | all CPUs in one host thread, in turns of `QUANTUM` instructions | each secondary CPU in a host process of its own; the primary (CPU 0, or the 8800's primary CPU) in the simulator's process |
| Speed | the CPUs share one host core | each running CPU has a host core (if the host has enough) |
| Repeatable | yes: the same input gives the same run | no |
| Hosts | every host | POSIX with `shm_open` and GCC's atomic built-ins; tested on Linux x86-64 only |
| Use it for | debugging, exact tests, single-core hosts | speed with an SMP guest on a multi-core host |

Both modes run the same guests: VMS V5.5 SMP on the VAX 8800 family
(8820-8840, 8800) and the VAX 6000 family (6200-6600, vector processors
included), and VMS V4.7 multiprocessing on the VAX 8800 and 8300.

## 2. Commands

All at the simulator's `sim>` prompt (Ctrl-E from a running guest, then
`CONTINUE`), or in the `.ini` file before `BOOT`. They are not VMS
commands: at the `$` prompt, DCL's own `SHOW CPU` would take "MP" for a
CPU number.

| Command | Meaning |
|---|---|
| `SET CPU MP=TURNS` / `MP=PROCESSES` | the mode; can be changed at any `sim>` |
| `DEPOSIT CPU QUANTUM n` | instructions per turn (default 100). With MP=PROCESSES it is how often a CPU process looks at requests from the others |
| `SET CPU MPWINDOW=n` | MP=PROCESSES: a CPU more than n instructions ahead of the slowest running CPU waits (default 100000; 0: no limit). Keeps VMS's SMP timeouts (CPUSPINWAIT, CPUSANITY) away when the host deschedules a process |
| `SET CPU MPIDLE` / `NOMPIDLE` | MP=TURNS: an idle CPU's turn ends at once and the host sleeps when all are idle (needs `SET CPU IDLE=VMS`); default NOMPIDLE |
| `SET CPU MPSTART=n:address` | start halted secondary CPU n (kernel, IPL 31, memory management off): a test aid for bare programs |
| `SHOW CPU MP` | the settings and, per CPU, its state; with MP=PROCESSES also its last process and its waits |

## 3. Quick starts

VAX 8840 with VMS V5.5 SMP, the secondaries in host processes:

```
set cpu model=8840
set cpu idle=vms
set cpu mp=processes
set kdb0 ra82
attach kdb0 vms055.dsk
boot kdb0
```

Then, in VMS, `START/CPU/ALL` (or let the startup do it) and `SHOW CPU`.
VAX 8300 with VMS V4.7 multiprocessing: `set ka1 enable` and
`set cpu mp=processes` before `boot`; in VMS the multiprocessing image
(`MP_8SS.EXE`) and `START/CPU` as usual.

The mode can also be changed at a `sim>` stop in a running system
(Ctrl-E, `SET CPU MP=PROCESSES`, `CONTINUE`).

## 4. What to expect from MP=PROCESSES

- **Host cores:** every running CPU process keeps a host core busy, also
  when its CPU is idle in VMS's idle loop or stopped by VMS V5's
  `STOP/CPU` (a stopped secondary spins at IPL 31; VMS V5.5 does not halt
  it). More CPU processes than host cores work, but the CPUs then lose
  time waiting for one another. On a 4-core host the 8840 fits; a 6460
  (six CPUs) runs, slower than it could.
- **Speed:** VAX 8840 with VMS V5.5, aggregate VUPs measured with MPVUPS
  (section 5), four workers: on Ulli's 4-core host 206-230 VUPs with
  MP=PROCESSES against 57-61 with MP=TURNS; on Claude's 2-core workspace
  188 against 83 (one worker: 49 against 20). With MP=TURNS a single busy job gets about
  1/n of the host thread while the other CPUs idle; `SET CPU MPIDLE`
  helps there.
- **Times in the guest:** elapsed times follow the host clock in both
  modes. With MP=PROCESSES VMS may count more CPU time than elapsed time
  for a process on a secondary (known issue 247): compare elapsed times,
  not CPU times.
- **At `sim>`** the simulator's process holds every CPU in both modes:
  EXAMINE, DEPOSIT, SAVE and RESTORE work as with MP=TURNS, and a SAVE
  file restores in either mode. Every stop and CONTINUE (also each
  `expect` action of a script) ends the CPU processes and starts new
  ones; this is cheap.
- **Breakpoints:** a breakpoint hit by any CPU stops all
  (`CPU n stopped: Breakpoint, PC=...`); `CONTINUE` goes on past it.
  `STEP n` counts the primary's instructions; with MP=PROCESSES the
  others run meanwhile (set MP=TURNS for exact stepping).
- **Debug output:** with `SET DEBUG` each CPU process writes its own file,
  the debug file's name with `-cpun` added (`simh-cpun.dbg` when the
  debug output goes to the console); time stamps line up with the
  primary's file within one run.
- **CPU numbers** in messages and `SHOW CPU MP` are the guest's (VAX 8800:
  the primary is the right CPU, CPU 1, unless `SET CPU PRIMARY` says
  otherwise).

## 5. Measuring: MPVUPS.COM

`tests/vax_mp/mpvups/MPVUPS.COM` (notes branch) measures the aggregate
integer CPU power in VUPs: Ulli's VUPOMETER loop in one subprocess per
CPU, all started together. `@MPVUPS` uses the active CPUs (VMS V5; on V4
give the number, `@MPVUPS 2`); `@MPVUPS 4 50000` gives each of four
workers 50000 passes; `@MPVUPS 100 500 600` runs 100 workers and gives
them up to 600 s to get ready (default 120). The throughput line is the
result. Each worker is a subprocess with its own DCL, charged to the
job's quotas: PRCLM, TQELM, and the pooled PGFLQUOTA (about 1000
pagelets per worker on VMS V5.5), BYTLM, FILLM and ASTLM. MPVUPS checks
them before it spawns too many and names the quota and the value to set;
the SYSTEM account of a VMS V5.5 disk has room for about 10 workers, 24
with PRCLM raised (`tests/vax_mp/mpvups/README.txt` has the AUTHORIZE
line for 100). `tools/ansitape.py` puts it on a tape image for the guest.

`tests/vax_mp/t4/T4.COM` is test T4 (and the load for T6): DCL loops on
every CPU and a BACKUP/VERIFY loop for a given time, with a report
(`@T4 DUB1:[T4] 20`: 20 minutes; `tests/vax_mp/t4/README.txt`).

## 6. Interprocessor interrupts

An interprocessor interrupt (KA820 IPINTR, VAX 8800 INOP and NBW, VAX
6000 IP IVINTR) reaches its target before the sender goes on, as on the
hardware: with MP=TURNS the sender's turn ends and the target runs next;
with MP=PROCESSES the target sees it at its next instruction and the
sender waits, at most 10 ms, until the target has run 20 more
instructions. VMS V4.7's `STOP/CPU` depends on this (known issue 243).
`SHOW CPU MP` counts these waits per sending CPU, and the ones that
timed out (the host did not run the target in time).

## 7. Troubleshooting

| Symptom | Cause, what to do |
|---|---|
| `%DCL-W-NUMBER` after `SHOW CPU MP` | it was typed at VMS's `$`: use Ctrl-E and type it at `sim>` |
| `MP=PROCESSES needs a POSIX host with shared memory` | the simulator was built for a host without `shm_open` or the atomic built-ins: use MP=TURNS |
| VMS bug-checks with CPUSPINWAIT or CPUSANITY | a CPU process was descheduled too long: fewer CPU processes than host cores, or a smaller `MPWINDOW` |
| `MP=PROCESSES: ... of CPU n is not yet done in its own process; stopping` | that model or path is not done for MP=PROCESSES: `SET CPU MP=TURNS` |
| `the process of CPU n ... ended without handing over its state` | a CPU process died (killed from the host): the run stops; CPU n keeps its state of the start of that run |
| old `simh-vaxmp-<pid>-*` segments in `/dev/shm` | from a simulator that was killed: the next one removes them when it starts (Linux) |
| `MPSTART: CPU n is not a secondary CPU of this configuration` | n is the primary, beyond the model's CPUs, or a disabled KA1 (`SET KA1 ENABLE`) |

## 8. Not yet done or measured

T5 (an ARM64 host: MP=PROCESSES is x86-64 only for now) and T6 (time
window sizes and a stopped CPU process, with T4.COM as the load) are for
a real host; T10 (speed
on Ulli's 4-core host) is done (section 4). With MP=PROCESSES about 1% of
the primary's interrupt waits timed out in T10 (cause not known yet). The
default mode stays MP=TURNS until Ulli and Kyle decide otherwise.
