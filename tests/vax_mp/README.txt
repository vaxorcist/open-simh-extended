open-simh-extended/tests/vax_mp/README.txt  v3 (v3: VAX 6200-6500 with MP=PROCESSES: smp6p.ini, dbgfiles.ini, results of mp-processes 7f067e9; v2: VAX 8800 family with MP=PROCESSES: s8800.ini, load8820.ini, results of mp-processes 07dc457)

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
