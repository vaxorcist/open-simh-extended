open-simh-extended/tests/vax_mp/t4/README.txt  v1, 2026-12-25

T4.COM: test T4 of docs/SIMH_MP_processes_design.md (section 9), also
the load for T6: a multiprocessor VAX under CPU and disk load at once.
The description is in the procedure itself.  In short:

  $ @T4 DUB1:[T4]            4 loops (the active CPUs, VMS V5) and a
                             BACKUP loop, 30 minutes
  $ @T4 DUB1:[T4] 20         20 minutes
  $ @T4 DUA1:[T4] 10 2       10 minutes, 2 loops (VMS V4: give the
                             number)
  $ @T4 DUB1:[T4] 30 4 DUB2: an image BACKUP of the disk DUB2: instead
                             of the copy

The directory must exist (e.g. INITIALIZE DUB1: T4, MOUNT/SYSTEM DUB1:
T4, CREATE/DIRECTORY DUB1:[T4]).  The CPU loops are VUPOMETER's loop,
reported in VUPs as MPVUPS.COM; the disk job is BACKUP/VERIFY into a
save set, again and again, deleted after each pass.  Passed: no bug
check, no BACKUP pass with a verification error or another error, all
loops reported.

What is backed up: by default a copy of SYS$COMMON:[SYSLIB...] and
[SYSHLP...] that T4 makes once in [.T4SRC] of the directory (kept; delete
it when done).  Not the running system disk: VMS writes some of its
files while a pass runs, and the verification then fails on them for
reasons that have nothing to do with the simulator.  Seen on VMS V5.5:
with /IGNORE=INTERLOCK, %BACKUP-E-VERIFYERR on ACCOUNTNG.DAT (it grows
whenever a process ends) and on ERRLOG.SYS; without it,
%BACKUP-E-OPENIN for the files open for write (not saved).  T4 runs
BACKUP without /IGNORE=INTERLOCK and does not count OPENIN.

Getting it onto the VMS disk: tools/ansitape.py, as for MPVUPS
(tests/vax_mp/mpvups/README.txt).

Test scripts (workspace paths, adapt them):
  ../mpvups/mpvquota.ini turns|processes   VAX 8840, VMS V5.5 (vax8800):
                                           MPVUPS quotas, then T4 3 min
  t4_83.ini turns|processes                VAX 8300, VMS V4.7 (vax8200):
                                           MPVUPS, T4 2 loops 2 min

Results (2026-12-25, Claude's workspace: 2 host cores; mp-processes
6842f22):

  VAX 8840, VMS V5.5, MP=PROCESSES, @T4 DUB1:[T4] 3: four loops 29.8-30.2
    VUPs each (119.8 in all, CPU 53%: four loops and BACKUP on four CPUs,
    whose processes share two host cores), BACKUP 7 passes, no
    verification error, no other error; the copy: 349 files, 58371
    blocks with the save set; no bug check.
  VAX 8300, VMS V4.7, MP=TURNS, @T4 DUA1:[T4] 2 2: two loops 22.6 and
    22.8 VUPs, BACKUP 33 passes, no errors (the copy: 179 files, 21719
    blocks with the save set).

T6 (Ulli's host): the same with SET CPU MPWINDOW=1000, 100000 (the
default) and 1000000 at sim> before the run; and in one run a CPU process
stopped from the host for 5 s:

  ps -C vax8800 -o pid,ppid,etime,args    the CPU processes are the
                                          ones whose PPID is the primary
  kill -STOP <pid>; sleep 5; kill -CONT <pid>

Passed: no bug check (CPUSANITY, CPUSPINWAIT), T4's report as above;
SHOW CPU MP (Ctrl-E, then CONTINUE) shows the window waits.
