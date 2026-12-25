open-simh-extended/tests/vax_mp/README.txt  v11 (v11: t4/ (T4.COM: test T4, also the load for T6), MPVUPS.COM v2 (mpvups/README.txt v2); v10: t2_vax8200.ini v2 (SET KA1 ENABLE, known issue 248), T10 results of Ulli; v9: mpvups/ (MPVUPS.COM, aggregate VUPs of a multiprocessor VAX); v8: v47/x83cs.ini, the results of mp-processes 2e1bc68 (IPIs at once, known issues 243, 245, 246); v7: t7/bk.ini (known issue 244), v47/x83q*.ini v2 (DEPOSIT CPU QUANTUM), the case 243 analysis; v6: v6: T7/T8: t7/, results of mp-processes bc8082a; v5: VAX 6600 and the time window: smp66.ini, results of mp-processes e40ac46; v4: VMS V4.7 multiprocessing on the VAX 8800 and 8300, v47/; results of mp-processes 8a9ca34; v3: VAX 6200-6500 with MP=PROCESSES: smp6p.ini, dbgfiles.ini, results of mp-processes 7f067e9; v2: VAX 8800 family with MP=PROCESSES: s8800.ini, load8820.ini, results of mp-processes 07dc457)

Tests of SET CPU MP=PROCESSES (docs/SIMH_MP_processes_design.md, branch
mp-processes).  Disk paths are workspace copies of Ulli's VMS V5.5 disk:
adapt them.

T2 (atomic operations, step S2): python3 mkt2.py <cpus> [N NLOCK NQUEUE]
builds t2.bin and prints the expected values; then
  vax6000 t2.ini processes      (6460, six CPUs; also "turns")
  vax8800 t2_vax8800.ini        (8840, four CPUs)
  vax8200 t2_vax8200.ini        (two KA820)
Every CPU (started with SET CPU MPSTART) increments its own word of
shared longwords (INCW), does ADAWI on one shared word, takes a BBSSI/
BBCCI spin lock around a plain ADDL2 of a counter, and moves entries of
one 16-entry queue with REMQHI/INSQTI; CPU 0 waits for all, then HALT.

T1 / VMS: s8840.ini, s8800.ini, s8300.ini, p1.ini with "turns" or
"processes"; load8820.ini (two DCL loops on an 8820, see its header).

Results of 2026-12-23 (mp-processes dc8958d):
- T2: all counts exact on 6460, 8840, 8300 with MP=PROCESSES, as with
  MP=TURNS (6 CPUs, N = 1000000: user time above elapsed time, so the
  processes ran in parallel).  A scratch build without the atomic merge
  and the interlock lost thousands of word updates and hung in the queue
  part: the test detects races.
- MP=TURNS: VMS V5.5 SMP on 6240 (tests/vax6000_phase5/smp.ini), 8840
  (s8840.ini) and 8300 (s8300.ini): all CPUs join, SHUTDOWN COMPLETE.
- MP=PROCESSES: p1.ini 6210 boots and shuts down; 6220, 8840 and 8300 stop
  with "%SIM-INFO: MP=PROCESSES: a console deposit of CPU 1 is not yet
  done in its own process" when VMS starts a secondary (steps S6-S8).
- No shared memory segment is left behind (/dev/shm), also after kill.

Results of 2026-12-23 (mp-processes 07dc457: I/O mailbox, start/halt
across the processes, VAX 8800 family):
- s8840.ini processes: VMS V5.5 SMP, all four CPUs join (each in its own
  host process), STOP/CPU 3 and START/CPU 3, SHUTDOWN COMPLETE.
- s8800.ini processes: the second CPU joins (INOP), SHUTDOWN COMPLETE.
- Four DCL loops on an 8840: SHOW CPU/FULL showed four different
  processes running at the same time, one per CPU.
- load8820.ini 150000 02: each loop 42 s with MP=PROCESSES, 79 s with
  MP=TURNS (this 2-core host).
- T2 on 6460, 8840, 8300 exact again; MP=TURNS: smp.ini 6240 and
  s8840.ini unchanged; MP=PROCESSES: 6220 and 8300 stop with the message
  at the start of a secondary (not done yet).
- On this 2-core host an 8840 runs five host processes; it works, but CPUs
  that wait for one another (spin locks) lose time when the host
  deschedules the holder.

Results of 2026-12-23 (mp-processes 7f067e9: VAX 6200-6500, per-CPU debug
files, console deposits kept across the end of a run; workspace host with
2 cores):
- T2 (t2.ini processes, 6460, N 1000000): exact; t2_vax8800.ini (8840)
  and t2_vax8200.ini exact.
- smp6p.ini MODEL processes (VMS V5.5 SMP): 6220 (STOP/CPU 2, START/CPU
  2), 6240, 6460, 6560: all CPUs join, SHUTDOWN COMPLETE; 6440 and 6360
  all CPUs join (a shorter script).  The 6400/6500 secondaries join late
  (known issue 225, also with MP=TURNS); with six processes on two host
  cores later still, so the script's STOP/CPU 2 can find CPU 2 starting.
- tests/vax6000_vector/vector.ini 6420 2 DISK with "set cpu mp=processes"
  added after "set cpu vector=%2": VT errors=0, VARITH as expected,
  UETVECTOR on 2 vector processors ended without errors (one FV64A on a
  secondary in its own process).
- smp6p.ini 6240 turns and 6460 turns: unchanged (SHUTDOWN COMPLETE);
  s8840.ini processes: unchanged.
- dbgfiles.ini: the primary says where the CPU files go
  ("MP: debug output of CPU n (1-5) to t2.dbg-cpu1 (n for 1)"); CPU 1's
  RSVDFAULT and ABORT lines are in t2.dbg-cpu1.  Their DBG time stamps
  are not the simulated time (known issue 238).

Files: smp6p.ini v1 (tests/vax6000_phase5/smp.ini with the MP mode as the
second argument), dbgfiles.ini v1.

VMS V4.7 multiprocessing (2026-12-24, mp-processes 8a9ca34), v47/:
Ulli's VMS047.R81 (RA81, VMS V4.7) has MP_8NN.MSKEXE and MP_8SS.MSKEXE but
no MP_8NN.EXE/MP_8SS.EXE; his kits install them (workspace copies only):
- i88.ini (vax8800, MODEL=8800): VMSINSTAL VMSMPN044 (8800 key, tape
  BB-HP74A-BE) from TQ (MUA0) -> SYS$SYSTEM:MP_8NN.EXE;
- i83.ini (vax8200, 8300): VMSINSTAL VMSMPS044 (8300 kit) from MUA0 ->
  SYS$SYSTEM:MP_8SS.EXE.
No login and no password: SYSBOOT SET/STARTUP OPA0:, then STARTUP.COM
without its LOGOUT lines (SEARCH .../MATCH=NOR into MYSTART.COM), so the
console session stays logged in after the startup.
- m88.ini / m83.ini MODE: DEFINE/SYSTEM/EXECUTIVE_MODE MP SYS$SYSTEM:
  MP_8NN.EXE (MP_8SS.EXE), START/CPU, SHOW CPU (IDLE), two DCL loops in
  subprocesses, SHOW CPU (EXECUTE), SHOW SYSTEM twice, STOP/CPU, SHOW CPU
  (DEVOFFLINE: V4.7's answer while it is stopped), START/CPU, SHOW CPU,
  SHUTDOWN.
Results (all with SHUTDOWN COMPLETE):
- 8800 turns: IDLE, EXECUTE, DEVOFFLINE, EXECUTE; loops 51/51 s CPU.
- 8800 processes: IDLE, EXECUTE, DEVOFFLINE, IDLE; loops 27/28 s CPU at
  uptime 1:02, both finished before 1:22.
- 8300 turns: IDLE, EXECUTE, DEVOFFLINE, EXECUTE; loops 50/50 s CPU.
- 8300 processes: IDLE, EXECUTE, DEVOFFLINE, IDLE; loops 30/30 s CPU at
  uptime 0:47 (both CPUs at once), the one on the attached processor
  finished before 1:07.
Before the fixes of 8a9ca34 the 8300's attached processor stayed in
INITIALIZE (its console output never completed) and then got no clock
interrupts: CPU processes did not count simulated time (known issue 239)
and shared state was copied with a rounded size (known issue 240).
After the fixes, repeated: T2 on 8200, 8840, 6460 exact; smp6p.ini 6240
processes, 6460 processes, 6240 turns; s8840.ini processes: SHUTDOWN
COMPLETE, all CPUs joined.

VAX 6600 and the time window (2026-12-24, mp-processes e40ac46; host here:
2 cores):
smp66.ini MODEL DISK LAST VMB MODE (tests/vax6000_500_600/smp.ini with
"set cpu mp=%5"; the 6600 needs VMS's VMB.EXE).
- Before the window (KA66A done, no window): 6620 processes and 6660
  turns: SHUTDOWN COMPLETE; 6660 processes: FATAL BUG CHECK CPUSPINWAIT
  on CPU 02 during the wait after STOP/START CPU 6 (six CPU processes on
  two host cores: a CPU spun until its spinwait limit while the lock
  holder's process was descheduled).
- With the window (MPWINDOW=100000): 6660 processes, 6640 processes: all
  CPUs joined (on the 6660 all six before the first SHOW CPU), SHUTDOWN
  COMPLETE; smp6p.ini 6460 processes, s8840.ini processes: SHUTDOWN
  COMPLETE; v47/m83.ini and m88.ini processes: IDLE, EXECUTE, DEVOFFLINE,
  then IDLE (8300) / EXECUTE (8800), SHUTDOWN COMPLETE; T2 6460 exact
  (SHOW CPU MP: 91-315 waits per CPU process, 15 for CPU 0).

T7 and T8 (2026-12-24, mp-processes bc8082a), t7/:
- bp.ini MODE (vax6000, 6220): a breakpoint only CPU 1 reaches.  TURNS:
  "stopped while KA1 was running: its PC=00030010", "Breakpoint";
  PROCESSES: "CPU 1 stopped: Breakpoint, PC=00030010", "Breakpoint"
  (before the fix: "Error 2"); CONTINUE stops there again in both modes
  (in this loop that is right; but see bk.ini below: before mp-processes
  1df8a90 it stopped again without CPU 1 moving at all, known issue 244).
- k1.ini (the same without the breakpoint) with MP=PROCESSES, a CPU
  process killed with SIGKILL during the run: "%SIM-ERROR: the process of
  CPU 1 (pid) ended without handing over its state", "Internal error",
  sim> goes on (CPU 1 keeps its state from the start of that run).  The
  primary killed with SIGKILL: its CPU processes end with it (Linux
  PR_SET_PDEATHSIG); its segments stay in /dev/shm until the next
  simulator that uses MP=PROCESSES removes them ("MP: removed
  simh-vaxmp-<pid>-ctl of a simulator (<pid>) that ended without its
  cleanup").
- sa.ini MODE / re.ini MODE (6240, VMS V5.5 SMP): SAVE at a DCL prompt,
  RESTORE (in a new simulator), SHOW CPU, SHUTDOWN: TURNS->TURNS,
  PROCESSES->TURNS, TURNS->PROCESSES: all four CPUs active, SHUTDOWN
  COMPLETE (before the fix: CPUSANITY in all of them, known issue 241).
- sa88.ini / re88.ini (8840): PROCESSES->TURNS, TURNS->PROCESSES: the
  same.  sa83.ini / re83.ini (8300, VMS V4.7, KA1 started):
  PROCESSES->TURNS, TURNS->PROCESSES: SHOW CPU IDLE, STOP/CPU, START/CPU,
  SHOW CPU IDLE, SHUTDOWN COMPLETE.

Known issues 243 and 244 (2026-12-24, mp-processes 1df8a90):
- t7/bk.ini MODE (vax6000, 6220): CPU 1's breakpoint at 30002 with no
  loop: the first stop is CPU 1's breakpoint, after CONTINUE the run ends
  at CPU 0's HALT at 0001000B, in both modes (before the fix: the same
  breakpoint again at every CONTINUE, CPU 1 never got past it).
  bp.ini still stops again on the loop's next pass, both modes.
- v47/x83c.ini (8300, two DCL loops, STOP/CPU) with MP=TURNS: the dead
  process of case 243 in 4 of 10 runs with the default QUANTUM 100,
  0 of 3 with DEPOSIT CPU QUANTUM 1 (both processes alive).  The cause
  is in VMS V4.7's stop code (docs/SIMH_known_issues.md, case 243).
  v47/x83q1.ini and x83q1000.ini v1 used SET CPU QUANTUM=n, which does
  not exist: those runs had QUANTUM 100.  v2 uses DEPOSIT CPU QUANTUM.
- T2 exact after the fix: 6460 (both modes), 8840, 8300.

Interprocessor interrupts at once (2026-12-24, mp-processes 2e1bc68;
known issues 243, 245, 246):
- VMS V4.7, two DCL loops, STOP/CPU, fresh copies of the installed kit
  disks: 8300 m83.ini TURNS 3, PROCESSES 3; x83c.ini TURNS 2, PROCESSES
  2; x83cs.ini (x83c with SHOW CPU MP at the end) PROCESSES 2; 8800
  m88.ini TURNS 3, PROCESSES 3.  No "Improperly handled condition" in
  any of the 18 runs; both loop processes alive after STOP/CPU; START/CPU
  and SHUTDOWN COMPLETE.  (The TURNS runs used the build before the
  PROCESSES acknowledgement and the case 246 fix; the TURNS code is the
  same.)  x83cs: "CPU 0: ..., 6 IPI(s) waited for (0 timed out)".
- The first PROCESSES build (the target only noticed the IPI at once,
  the sender did not wait) still lost the race in m83.ini, and one run
  hung (case 246).
- VMS V5.5 SMP, TURNS and PROCESSES: s8840.ini (8840), smp6p.ini 6240
  and 6460, smp66.ini 6660 6 (with VMB.EXE): SHUTDOWN COMPLETE, no bug
  check.
- T2 exact (6460 both modes, 8840, 8300); t7/bk.ini both modes.
- vup8.ini turns|processes all 20000 nompidle, build before and after:
  see known issue 243 (no difference beyond the host's noise).

mpvups/ (2026-12-24): MPVUPS.COM, the aggregate integer CPU power of a
multiprocessor VAX in VUPs (VUPOMETER's loop in one subprocess per CPU),
its test scripts and results: mpvups/README.txt.

Step S9 (2026-12-25, mp-processes 6842f22):
- t2_vax8200.ini v2: SET KA1 ENABLE (MPSTART no longer starts a disabled
  KA1, known issue 248).  T2 exact on 6460 (both modes), 8840, 8300;
  t7/bk.ini both modes; dbgfiles.ini: one debug file (t2.dbg-cpu1) for the
  6220's one secondary.
- VMS: v47/m88.ini (8800) MP=PROCESSES and TURNS, v47/m83.ini (8300)
  MP=PROCESSES: no error, DEVOFFLINE after STOP/CPU, SHUTDOWN COMPLETE;
  s8840.ini and smp6p.ini 6240 with MP=PROCESSES: SHUTDOWN COMPLETE, no
  bug check.
- T10 (Ulli, 4-core host, 8840, VMS V5.5, @MPVUPS 4 workers x 10000):
  MP=PROCESSES 228.01, 229.67, 205.61 VUPs; MP=TURNS 60.78, 57.25, 58.89.
  SHOW CPU MP: CPU 0 waited for 2401/2533/2705 IPIs (cumulative), 28/30/32
  timed out; the secondaries waited for none.

T4 and MPVUPS v2 (2026-12-25, mp-processes 6842f22):
- t4/: T4.COM, test T4 of the design (CPU loops and a BACKUP/VERIFY loop
  for a given time, with a report), also the load for T6 on Ulli's host;
  t4/README.txt.  VAX 8840 VMS V5.5 MP=PROCESSES 3 minutes and VAX 8300
  VMS V4.7 MP=TURNS 2 minutes: no bug check, no BACKUP error.
- mpvups/: MPVUPS.COM v2 (up to 999 workers, the ready time-out P3, the
  job's quotas checked); 100 workers on the 8840; v1 hung with 16
  (mpvups/README.txt v2).
