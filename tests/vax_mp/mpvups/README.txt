open-simh-extended/tests/vax_mp/mpvups/README.txt  v2, 2026-12-25
(v2: MPVUPS.COM v2: the ready time-out P3, up to 999 workers, the job's
quotas checked; mpvquota.ini; v1: MPVUPS.COM v1)

MPVUPS.COM: the aggregate integer CPU power of a multiprocessor VAX, in
VUPs, for Ulli (from his VUPOMETER.COM).  The description is in the
procedure itself.  In short:

  $ @MPVUPS              one worker subprocess per active CPU (VMS V5)
  $ @MPVUPS 2            two workers (VMS V4: give the number)
  $ @MPVUPS 4 50000      four workers of 50000 iterations each (longer
                         runs: less effect of the 10 ms clock)
  $ @MPVUPS 100 500 600  100 workers, up to 600 s for them to get ready
                         (P3, default 120; 0: no limit)

Each worker runs VUPOMETER's loop at priority 12; all start together
(a worker shows it is ready by its process name, the start is one job
logical name) and the procedure prints per worker the elapsed time,
CPU time, VUPs and direct I/Os, then the sum of the workers' VUPs and the
throughput (all the work over the time from the first start to the last
end).  With more workers than CPUs the throughput is the figure to use.
VMS V4.4 and later (only GOTO and one-line IFs).

Getting it onto a VMS disk without typing: tools/ansitape.py writes an
ANSI-labelled tape image:

  python3 -I tools/ansitape.py mpv.tap MPVUPS MPVUPS.COM
  sim> ATTACH -R TQ0 mpv.tap
  $ MOUNT/OVERRIDE=IDENTIFICATION MUA0:
  $ COPY MUA0:*.* []
  $ DISMOUNT MUA0:

Many workers: the job's pooled quotas.  Each worker is a subprocess
with its own DCL, and VMS charges its page file use, buffered I/O, open
files and some ASTs to the job's quotas.  Seen on VMS V5.5 per worker:
about 800-1100 pagelets (PGFLQUOTA), 100-650 bytes (BYTLM), 1 file
(FILLM), 1 AST per 4 workers (ASTLM); and a subprocess slot (PRCLM).
The SYSTEM account of the V5.5 disk (PRCLM 10, PGFLQUOTA 20480, FILLM
100, ASTLM 24) has room for 10 workers, with PRCLM raised for about 24.
MPVUPS measures the first 4 workers and stops before spawning more than
fit, naming the quota and the value to set.  For 100 workers, as SYSTEM
(then log in again):

  $ SET DEFAULT SYS$SYSTEM
  $ MCR AUTHORIZE MODIFY SYSTEM/PRCLM=120/TQELM=150/PGFLQUOTA=150000 -
        /BYTLM=100000/FILLM=150/ASTLM=60

and SYSGEN's MAXPROCESSCNT above the system's processes plus the workers
(130 on that disk).

Test scripts (workspace paths, adapt them):
  mpv88.ini turns|processes      VAX 8840, VMS V5.5 SMP (vax8800)
  mpv83.ini turns|processes      VAX 8300, VMS V4.7 multiprocessing
                                 (vax8200)
  mpvquota.ini turns|processes   VAX 8840, VMS V5.5: the quotas, 100
                                 workers, then T4 (tests/vax_mp/t4)
  ../t4/t4_83.ini turns|processes  VAX 8300, VMS V4.7: MPVUPS v2, T4

Results (2026-12-24, Claude's workspace: 2 host cores, so with
MP=PROCESSES the 8840's four CPU processes share two cores; mp-processes
2e1bc68; VUPs = MPVUPS throughput):

  VAX 8840, VMS V5.5    workers:   1      2      4      8 x 5000
    MP=TURNS                     20.2   40.5   82.7   64.1
    MP=PROCESSES                 49.2   96.7  187.8  122.6
    (VUPOMETER in the same runs: 18 and 46)
  VAX 8300, VMS V4.7    workers:   1      2      4 x 5000
    MP=TURNS                     63.1   82.3   80.8
    MP=PROCESSES                102.1  181.4  167.9
    (VUPOMETER: 59 and 100)

- One worker gives about VUPOMETER's figure, so the calibration holds.
- The guest's elapsed times agree with the host's clock (time stamps of
  the console lines) to a few hundredths of a second.
- Direct I/Os during the loop: 0 in every run.
- The host is shared and noisy: the same run gave 14 to 24 VUPs per
  worker on the 8840 with MP=TURNS on different boots.  Compare runs of
  one boot, or use longer runs (more iterations).
- With MP=PROCESSES a worker's CPU time can exceed its elapsed time (up
  to 132%): a secondary's interval timer counts its own instructions,
  while the elapsed time is the primary's clock (known issue 247).
  MPVUPS uses only the elapsed time for the VUPs.
- Errors handled: 16 workers on the 8840 (PRCLM 10): "the subprocess
  quota allows 10 more", nothing spawned.  8 workers under SET/STARTUP
  on VMS V4.7 (TQELM 8, shared by the job; each subprocess holds one
  entry): "the timer queue entry quota allows 6 worker(s)".  Before
  these checks, SPAWN in resource wait mode, or a WAIT with the quota
  used up, hung VMS V4.7 for good (all processes waiting, the CPU in the
  null loop); the first versions of the workers also waited with WAIT
  for the start, which used up the entries with five workers.

MPVUPS v2 (2026-12-25, same host; mp-processes 6842f22; VAX 8840, VMS
V5.5, MP=PROCESSES; throughput in VUPs):

  workers x iterations:   4 x 10000   16 x 2500   40 x 1000   100 x 500
                            229         205-206     166         114
  (16 workers: ready about 1 s after the last SPAWN; 100 workers: 22 s)

- v1 hung with 16 workers (also with the time-out at 600 s and with no
  limit): all 16 were waiting for the start, but only 15 "ready" job
  logical names existed.  The 16th DEFINE/JOB failed with
  %SYSTEM-F-EXLNMQUOTA (the SYSTEM account's JTQUOTA 1024: 15 names of
  that size fit) and the worker did not check it.  v2 shows "ready" in the
  process name (no quota) and removes each result name as soon as it is
  read.
- 40 workers on the SYSTEM account with PRCLM raised, before v2's checks:
  after about 24 spawns the parent's DCL failed (%SYSTEM-F-EXQUOTA,
  %LIB-F-INSVIRMEM: the page file quota), the procedure died and left
  its workers waiting; the SYSTEM process was then unusable (image
  activations failed with EXQUOTA).  With 100 workers and PGFLQUOTA,
  BYTLM and FILLM raised: %SYSTEM-F-EXQUOTA after 85 spawns (ASTCNT down
  to 1 of 24).  v2: "the page file quota (PGFLQUOTA 20480, shared by the
  job) is too small: the first 4 worker(s) took 3152 pagelets, 16654
  left after 4 worker(s); for 40 workers raise it to about 41286", and
  the same for ASTLM 24 and 100 workers ("raise it to about 30"); in
  both the four workers are stopped and nothing is left behind.
- A worker gives up if no start comes within twice P3 and five minutes
  more (the parent's procedure may have died); with P3 = 0 it waits
  (not tested yet).
- VMS V4.7 (8300, MP=TURNS, the SET/STARTUP process): MPVUPS v2 as v1;
  7 workers refused by the timer queue entry check (TQELM 8).

