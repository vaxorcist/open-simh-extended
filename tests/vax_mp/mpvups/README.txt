open-simh-extended/tests/vax_mp/mpvups/README.txt  v1, 2026-12-24

MPVUPS.COM: the aggregate integer CPU power of a multiprocessor VAX, in
VUPs, for Ulli (from his VUPOMETER.COM).  The description is in the
procedure itself.  In short:

  $ @MPVUPS              one worker subprocess per active CPU (VMS V5)
  $ @MPVUPS 2            two workers (VMS V4: give the number)
  $ @MPVUPS 4 50000      four workers of 50000 iterations each (longer
                         runs: less effect of the 10 ms clock)

Each worker runs VUPOMETER's loop at priority 12; all start together
(job logical names) and the procedure prints per worker the elapsed time,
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

Test scripts (workspace paths, adapt them):
  mpv88.ini turns|processes   VAX 8840, VMS V5.5 SMP (vax8800)
  mpv83.ini turns|processes   VAX 8300, VMS V4.7 multiprocessing (vax8200)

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
