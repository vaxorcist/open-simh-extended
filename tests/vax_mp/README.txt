open-simh-extended/tests/vax_mp/README.txt  v1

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

T1 / VMS: s8840.ini, s8300.ini, p1.ini with "turns" or "processes".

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
