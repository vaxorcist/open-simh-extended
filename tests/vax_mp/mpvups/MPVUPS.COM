$ ! open-simh-extended/tests/vax_mp/mpvups/MPVUPS.COM  v1, 2026-12-24
$ if p1 .nes. "WORKER" then goto parent
$ set noon
$ lim = f$integer(p2)
$ if f$privilege("ALTPRI") then set process/priority=1
$ define/job/nolog MPVUPS_R_'p3'_'p4' READY
$go_wait:
$ if f$trnlnm("MPVUPS_G_''p3'","LNM$JOB") .eqs. "" then goto go_wait
$ set process/priority=12
$ t0 = f$time()
$ c0 = f$getjpi("","CPUTIM")
$ d0 = f$getjpi("","DIRIO")
$ n = 0
$loop:
$ n = n + 1
$ if n .lt. lim then goto loop
$ t1 = f$time()
$ c1 = f$getjpi("","CPUTIM")
$ d1 = f$getjpi("","DIRIO")
$ cpu = c1 - c0
$ dio = d1 - d0
$ ! start and end in hundredths of a second since midnight: short values,
$ ! the job logical name table has a quota (JTQUOTA)
$ s0 = ((f$integer(f$cvtime(t0,,"HOUR")) * 60 + f$integer(f$cvtime(t0,,"MINUTE"))) * 60 + -
        f$integer(f$cvtime(t0,,"SECOND"))) * 100 + f$integer(f$cvtime(t0,,"HUNDREDTH"))
$ s1 = ((f$integer(f$cvtime(t1,,"HOUR")) * 60 + f$integer(f$cvtime(t1,,"MINUTE"))) * 60 + -
        f$integer(f$cvtime(t1,,"SECOND"))) * 100 + f$integer(f$cvtime(t1,,"HUNDREDTH"))
$ deassign/job MPVUPS_R_'p3'_'p4'             ! its "ready" is no longer needed
$ tries = 0
$put_result:                                  ! the quota may be short while
$ define/job/nolog MPVUPS_D_'p3'_'p4' "''s0'|''s1'|''cpu'|''dio'"
$ if $status then exit                        ! the others report: try again
$ tries = tries + 1
$ if tries .gt. 60 then exit
$ wait 00:00:01.00
$ goto put_result
$ !
$ !
$ ! MPVUPS - the aggregate integer CPU power of a multiprocessor VAX, in VUPs.
$ !
$ ! It runs the loop of Ulli's VUPOMETER.COM ("N = N + 1" and an IF ... GOTO
$ ! back, all DCL integer work) in several subprocesses at the same time,
$ ! one per CPU by default.  VUPOMETER's calibration: 10000 passes of the
$ ! loop take 29300 hundredths of a second (293 s) on a 1-VUP VAX, so
$ !
$ !     VUPs = 29300 * (iterations / 10000) / elapsed hundredths
$ !          = 293 * iterations / elapsed hundredths       (in 1/100 VUP)
$ !
$ ! It reports for each worker its elapsed (wall) time, its CPU time, its
$ ! VUPs and its direct I/Os during the loop (0 expected: the loop must not
$ ! wait for the disk), then two aggregates:
$ !   - the sum of the workers' VUPs (each worker's work over its own time);
$ !   - the throughput: all the work over the time from the first worker's
$ !     start to the last worker's end (the lower and stricter figure).
$ ! A worker whose CPU time is well below its elapsed time had no CPU to
$ ! itself (more workers than CPUs, or other load on the system).  With more
$ ! workers than CPUs VMS lets some finish before others start, so the sum
$ ! of the workers' VUPs is too high then: the throughput is the measure.
$ ! (The loop uses a symbol for its limit; VUPOMETER has a literal 10000.
$ ! Measured on a simulated VAX 8840 the two cost the same within the
$ ! noise; an apostrophe substitution in the line cost about a quarter more.)
$ !
$ ! Usage:  @MPVUPS [workers] [iterations]
$ !   workers     the number of subprocesses (default: the active CPUs,
$ !               F$GETSYI("ACTIVECPU_CNT"); VMS V4 has no such item: give
$ !               the number there, e.g. 2 on a VAX 8300 or 8800)
$ !   iterations  loop passes per worker (default 10000, as VUPOMETER;
$ !               at most 7000000, the 32-bit limit of the arithmetic)
$ !
$ ! Needs: timer queue entries (TQELM, shared by the job) left for
$ ! "workers" + 1 (checked first), a subprocess quota (PRCLM) of at least
$ ! "workers" (checked first:
$ ! in resource wait mode a SPAWN beyond it would wait, not fail; the spawns
$ ! are done without resource wait, which is set again after), TMPMBX (SPAWN),
$ ! room in the job logical name table, and ALTPRI for priority 12 as in
$ ! VUPOMETER (without it the workers run at the base priority and other
$ ! processes can take CPU time from them).
$ !
$ ! Layout: the worker part (P1 = WORKER, P2 = iterations, P3 = the
$ ! parent's tag, P4 = its number) is at the top of the file, so that its
$ ! loop lies in the file's first block, as in the one-block VUPOMETER.
$ ! It sets priority 12 as VUPOMETER (needs ALTPRI) when it starts.
$ !
$ ! Written for VMS V4 and V5: only GOTO and one-line IFs (no IF-THEN-ELSE
$ ! blocks, no GOSUB/CALL, which VMS V4 lacks).  Runs shorter than 24 hours;
$ ! a run over midnight is handled.
$ !
$ ! How it works (the job logical name technique for a parent and its
$ ! subprocesses, Anagnostopoulos, "Writing Real Programs in DCL", 20.7):
$ !   1. The parent spawns the workers (/NOWAIT); each runs this procedure
$ !      with P1 = WORKER, defines MPVUPS_R_<tag>_<n> in the job table
$ !      ("ready") and looks for MPVUPS_G_<tag> ("go") again and again at
$ !      priority 1 (with ALTPRI; else at its base priority), so that the
$ !      parent and any other work go first.  Not with WAIT: a WAIT takes a
$ !      timer queue entry, and TQELM is a quota the whole job shares (8 for
$ !      a process started by SET/STARTUP on VMS V4.7, where five workers
$ !      waiting with WAIT 0.05 s hung the system).  At "go" it sets
$ !      priority 12.
$ !   2. When all are ready the parent defines the "go" name: the spawn
$ !      times do not count.
$ !   3. Each worker notes its start time and CPU time, runs the loop,
$ !      removes its "ready" name and defines MPVUPS_D_<tag>_<n> with its
$ !      start, end and CPU time (retried for a minute while the job table's
$ !      quota, JTQUOTA, is short).
$ !   4. The parent waits for all results (it sleeps between its looks, so
$ !      it takes almost no CPU), computes, prints and removes the names.
$ !   <tag> is the parent's PID, so several runs in one job do not mix.
$ !
$ !
$ ! ---------------------------------------------------------------------
$ ! Parent: the arguments
$ ! ---------------------------------------------------------------------
$parent:
$ proc = f$environment("PROCEDURE")
$ msg = f$environment("MESSAGE")             ! (restored after quiet parts)
$ tag = f$getjpi("","PID")
$ short = f$extract(4,4,tag)                  ! low 4 hex digits: process names
$ workers = p1
$ if workers .nes. "" then goto have_workers
$ set noon                                    ! VMS V4: no such item
$ set message/nofacility/noseverity/noidentification/notext
$ workers = f$getsyi("ACTIVECPU_CNT")
$ set message'msg'
$ set on
$ if workers .eqs. "" then workers = 1
$have_workers:
$ workers = f$integer(workers)
$ if workers .lt. 1 .or. workers .gt. 32 then goto bad_args
$ iters = p2
$ if iters .eqs. "" then iters = 10000
$ iters = f$integer(iters)
$ if iters .lt. 100 .or. iters .gt. 7000000 then goto bad_args
$ cpus = 0                                    ! for the report (0: unknown)
$ set noon
$ set message/nofacility/noseverity/noidentification/notext
$ cpus = f$getsyi("ACTIVECPU_CNT")
$ set message'msg'
$ set on
$ on control_y then goto stop_workers
$ cpus = f$integer(cpus)
$ cpus_s = f$string(cpus)
$ if cpus .eq. 0 then cpus_s = "unknown"
$ write sys$output f$fao("MPVUPS: !UL worker(s) x !UL iterations, active CPUs: !AS", -
        workers, iters, cpus_s)
$ ! The subprocess quota: SPAWN in resource wait mode (the default of a
$ ! process) waits for a free subprocess slot instead of failing, and the
$ ! workers already spawned would wait for the "go" for ever.  So check
$ ! first, and spawn without resource wait.
$ prclm = f$getjpi("","PRCLM")               ! subprocesses it may have
$ prccnt = f$getjpi("","PRCCNT")             ! subprocesses it has now
$ if workers .gt. prclm - prccnt then goto no_quota
$ ! The timer queue entry quota (TQELM) is shared by the job: each
$ ! subprocess holds one entry while it exists (seen on VMS V4.7), and the
$ ! parent's WAIT needs one; short of it, the WAIT waits for ever
$ tqcnt = f$getjpi("","TQCNT")               ! entries left for the job
$ if workers + 1 .gt. tqcnt then goto no_tqe
$ more = cpus .gt. 0 .and. workers .gt. cpus
$ if more then write sys$output -
        "MPVUPS: more workers than CPUs: the throughput is the measure"
$ !
$ ! ---------------------------------------------------------------------
$ ! Parent: spawn the workers
$ ! ---------------------------------------------------------------------
$ set process/noresource_wait                 ! a missing quota: an error
$ i = 0
$spawn_loop:
$ i = i + 1
$ set noon                                    ! a failure is handled here
$ spawn/nowait/nosymbols/nological_names/output=nl:/process=MPV'short'_'i' -
        @'proc' WORKER 'iters' 'tag' 'i'
$ ok = $status
$ set on
$ if .not. ok then goto spawn_failed
$ if i .lt. workers then goto spawn_loop
$ set process/resource_wait                   ! back to the default
$ !
$ ! ---------------------------------------------------------------------
$ ! Parent: wait until every worker is ready (at most 2 minutes), go
$ ! ---------------------------------------------------------------------
$ polls = 0
$ready_wait:
$ wait 00:00:00.20
$ polls = polls + 1
$ if polls .gt. 600 then goto not_ready
$ n = 0
$ i = 0
$ready_count:
$ i = i + 1
$ if f$trnlnm("MPVUPS_R_''tag'_''i'","LNM$JOB") .nes. "" then n = n + 1
$ if i .lt. workers then goto ready_count
$ if n .lt. workers then goto ready_wait
$ define/job/nolog MPVUPS_G_'tag' GO
$ write sys$output "MPVUPS: all workers ready, started at ", f$time()
$ !
$ ! ---------------------------------------------------------------------
$ ! Parent: wait for every result; a worker that is gone without one ends
$ ! the run
$ ! ---------------------------------------------------------------------
$ polls = 0
$done_wait:
$ wait 00:00:01.00
$ polls = polls + 1
$ n = 0
$ i = 0
$done_count:
$ i = i + 1
$ if f$trnlnm("MPVUPS_D_''tag'_''i'","LNM$JOB") .nes. "" then goto done_one
$ ! no result yet: every 10 s, is its process still there?  (Not more
$ ! often: the scan of all processes takes CPU time from the workers.)
$ if polls - polls / 10 * 10 .ne. 0 then goto done_next
$ ctx = ""
$find_proc:
$ pid = f$pid(ctx)
$ if pid .eqs. "" then goto not_found
$ if f$edit(f$getjpi(pid,"PRCNAM"),"TRIM") .nes. "MPV''short'_''i'" then goto find_proc
$ goto done_next
$not_found:                                   ! it may have just ended with
$ if f$trnlnm("MPVUPS_D_''tag'_''i'","LNM$JOB") .eqs. "" then goto worker_lost
$ goto done_one                               ! its result in the meantime
$done_one:
$ n = n + 1
$done_next:
$ if i .lt. workers then goto done_count
$ if n .lt. workers then goto done_wait
$ write sys$output "MPVUPS: all workers done at ", f$time()
$ !
$ ! ---------------------------------------------------------------------
$ ! Parent: the results.  Times in hundredths of a second since midnight;
$ ! start offsets relative to worker 1's start (a run over midnight wraps).
$ ! ---------------------------------------------------------------------
$ write sys$output ""
$ write sys$output "worker   elapsed s   CPU s   CPU %     VUPs   I/O"
$ day = 8640000
$ sum = 0                                     ! sum of the workers' VUPs (1/100)
$ first = 0                                   ! earliest start (offset)
$ last = 0                                    ! latest end (offset)
$ i = 0
$result_loop:
$ i = i + 1
$ r = f$trnlnm("MPVUPS_D_''tag'_''i'","LNM$JOB")
$ s0 = f$integer(f$element(0,"|",r))         ! start, end (hundredths of a
$ s1 = f$integer(f$element(1,"|",r))         ! second since midnight), CPU
$ cpu = f$integer(f$element(2,"|",r))        ! time (hundredths), direct
$ dio = f$integer(f$element(3,"|",r))        ! I/Os during the loop
$ el = s1 - s0                                ! its elapsed time
$ if el .lt. 0 then el = el + day
$ if el .lt. 1 then el = 1
$ if i .eq. 1 then base = s0
$ off = s0 - base                             ! its start after worker 1's
$ if off .lt. -(day / 2) then off = off + day
$ if off .gt. (day / 2) then off = off - day
$ if i .eq. 1 .or. off .lt. first then first = off
$ if i .eq. 1 .or. off + el .gt. last then last = off + el
$ v = (293 * iters) / el                      ! its VUPs (1/100)
$ sum = sum + v
$ pct = (cpu * 100) / el
$ x = el
$ el_s = f$string(x / 100) + "." + f$extract(1,2,f$string(100 + x - x / 100 * 100))
$ x = cpu
$ cpu_s = f$string(x / 100) + "." + f$extract(1,2,f$string(100 + x - x / 100 * 100))
$ x = v
$ v_s = f$string(x / 100) + "." + f$extract(1,2,f$string(100 + x - x / 100 * 100))
$ write sys$output f$fao("!6UL  !10AS  !6AS  !5UL%  !7AS !5UL", i, el_s, cpu_s, pct, v_s, dio)
$ if i .lt. workers then goto result_loop
$ !
$ win = last - first                          ! first start to last end
$ if win .lt. 1 then win = 1
$ q = 293 * iters                             ! all the work over win, exact
$ tput = (q / win) * workers + ((q - q / win * win) * workers) / win
$ x = sum
$ sum_s = f$string(x / 100) + "." + f$extract(1,2,f$string(100 + x - x / 100 * 100))
$ x = win
$ win_s = f$string(x / 100) + "." + f$extract(1,2,f$string(100 + x - x / 100 * 100))
$ x = tput
$ tput_s = f$string(x / 100) + "." + f$extract(1,2,f$string(100 + x - x / 100 * 100))
$ write sys$output ""
$ write sys$output "Sum of the workers' VUPs:        ", sum_s
$ write sys$output "Throughput (all work in ", win_s, " s): ", tput_s, " VUPs"
$ status = 1
$ goto cleanup
$ !
$ ! ---------------------------------------------------------------------
$ ! Parent: errors and the end
$ ! ---------------------------------------------------------------------
$bad_args:
$ write sys$output "Usage: @MPVUPS [workers 1-32] [iterations 100-7000000]"
$ exit 1
$no_tqe:
$ write sys$output f$fao("MPVUPS: the timer queue entry quota allows !UL worker(s) (TQELM !UL, !UL left)", -
        tqcnt - 1, f$getjpi("","TQLM"), tqcnt)
$ exit 44
$no_quota:
$ write sys$output f$fao("MPVUPS: the subprocess quota allows !UL more (PRCLM !UL, now !UL)", -
        prclm - prccnt, prclm, prccnt)
$ exit 44
$spawn_failed:
$ set process/resource_wait
$ write sys$output "MPVUPS: SPAWN of worker ", i, " failed (subprocess quota PRCLM?)"
$ workers = i - 1
$ goto stop_workers
$not_ready:
$ write sys$output "MPVUPS: not all workers got ready within 2 minutes"
$ goto stop_workers
$worker_lost:
$ write sys$output "MPVUPS: worker ", i, " ended without a result (job logical name quota JTQUOTA?)"
$stop_workers:
$ set noon                                    ! quiet: some are gone already
$ set message/nofacility/noseverity/noidentification/notext
$ i = 0
$stop_loop:
$ i = i + 1
$ if i .gt. workers then goto stopped
$ if f$trnlnm("MPVUPS_D_''tag'_''i'","LNM$JOB") .eqs. "" then stop MPV'short'_'i'
$ goto stop_loop
$stopped:
$ set message'msg'
$ status = 44                                 ! SS$_ABORT
$cleanup:                                     ! the job logical names
$ set noon
$ if f$trnlnm("MPVUPS_G_''tag'","LNM$JOB") .nes. "" then deassign/job MPVUPS_G_'tag'
$ i = 0
$cleanup_loop:
$ i = i + 1
$ if i .gt. workers then goto cleaned
$ if f$trnlnm("MPVUPS_R_''tag'_''i'","LNM$JOB") .nes. "" then deassign/job MPVUPS_R_'tag'_'i'
$ if f$trnlnm("MPVUPS_D_''tag'_''i'","LNM$JOB") .nes. "" then deassign/job MPVUPS_D_'tag'_'i'
$ goto cleanup_loop
$cleaned:
$ exit status
