$ ! open-simh-extended/tests/vax_mp/mpvups/MPVUPS.COM  v2, 2026-12-25
$ if p1 .nes. "WORKER" then goto parent
$ goto w_init                                 ! (worker: its start, below)
$w_go:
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
$ tries = 0
$put_result:                                  ! the quota may be short while
$ define/job/nolog MPVUPS_D_'p3'_'p4' "''s0'|''s1'|''cpu'|''dio'"
$ if $status then exit                        ! the others report: try again
$ tries = tries + 1
$ if tries .gt. 600 then exit
$ wait 00:00:01.00
$ goto put_result
$ !
$ ! The worker's start (P5 = the parent's ready time-out in seconds): at
$ ! priority 1 if it may (ALTPRI), "ready" in its process name, then it
$ ! looks for the "go" name.  It gives up when no "go" comes within twice
$ ! the parent's time-out and five minutes more (the parent's procedure
$ ! may have died; P5 = 0: it waits for ever).  Here, not at the top, so
$ ! that the timed loop above stays in the file's first block.
$w_init:
$ set noon
$ lim = f$integer(p2)
$ if f$privilege("ALTPRI") then set process/priority=1
$ set process/name="MPV''f$extract(4,4,p3)'_''p4'R"
$ give = f$integer(p5) * 2 + 300
$ x = f$time()
$ ws = (f$integer(f$cvtime(x,,"HOUR")) * 60 + f$integer(f$cvtime(x,,"MINUTE"))) * 60 + -
        f$integer(f$cvtime(x,,"SECOND"))
$ k = 0
$go_wait:
$ if f$trnlnm("MPVUPS_G_''p3'","LNM$JOB") .nes. "" then goto w_go
$ k = k + 1
$ if k .lt. 1000 .or. give .eq. 300 then goto go_wait
$ k = 0
$ x = f$time()
$ e = (f$integer(f$cvtime(x,,"HOUR")) * 60 + f$integer(f$cvtime(x,,"MINUTE"))) * 60 + -
        f$integer(f$cvtime(x,,"SECOND")) - ws
$ if e .lt. 0 then e = e + 86400
$ if e .lt. give then goto go_wait
$ exit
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
$ ! v2: P3 sets the time the workers have to get ready (v1: fixed 2 min);
$ ! up to 999 workers (v1: 32); a worker shows it is ready by its process
$ ! name, not by a job logical name (v1 hung with 16 workers: the 16th
$ ! name did not fit in the job table, EXLNMQUOTA, and v1 did not see
$ ! it); the parent removes each result name as soon as it has read it.
$ !
$ ! Usage:  @MPVUPS [workers] [iterations] [ready-timeout]
$ !   workers     the number of subprocesses, 1-999 (default: the active CPUs,
$ !               F$GETSYI("ACTIVECPU_CNT"); VMS V4 has no such item: give
$ !               the number there, e.g. 2 on a VAX 8300 or 8800)
$ !   iterations  loop passes per worker (default 10000, as VUPOMETER;
$ !               at most 7000000, the 32-bit limit of the arithmetic)
$ !   ready-timeout seconds the parent waits, after the last SPAWN, until
$ !               every worker is ready (default 120; 0: no limit, stop
$ !               with Ctrl-Y; at most 86400).  Many workers on few CPUs
$ !               need more: SPAWN/NOWAIT returns before a worker's DCL
$ !               is up, and the workers still starting share the CPUs
$ !               with the ready ones, which look for "go" at priority 1.
$ !               Example: @MPVUPS 16 2500 600
$ ! 100 workers, e.g. on the SYSTEM account of VMS V5.5 (as SYSTEM, then
$ ! log in again):  MCR AUTHORIZE MODIFY SYSTEM/PRCLM=110/TQELM=120 -
$ !                 /PGFLQUOTA=150000/BYTLM=100000/FILLM=150/ASTLM=60
$ ! (and SYSGEN MAXPROCESSCNT above the processes of the system plus 100)
$ !
$ ! Needs: timer queue entries (TQELM, shared by the job) left for
$ ! "workers" + 1 (checked first), a subprocess quota (PRCLM) of at least
$ ! "workers" (checked first:
$ ! in resource wait mode a SPAWN beyond it would wait, not fail; the spawns
$ ! are done without resource wait, which is set again after), TMPMBX (SPAWN),
$ ! the job's pooled quotas for the workers' DCL: page file quota
$ ! (PGFLQUOTA), buffered I/O byte quota (BYTLM), open file quota (FILLM)
$ ! and AST quota (ASTLM).  Seen on VMS V5.5 per worker: about 800-1100
$ ! pagelets, 100-650 bytes, 1 file, and 1 AST per 4 workers; so the
$ ! SYSTEM account (PGFLQUOTA 20480, FILLM 100, ASTLM 24) has room for
$ ! about 24 workers.  Measured on the first 4 workers and checked before
$ ! the others are spawned, with the value to set if one is short.
$ ! room for one name of about 60 bytes in the job logical name table
$ ! (JTQUOTA; a worker that finds it full tries again every second for
$ ! ten minutes, while the parent reads and removes the results), the
$ ! process names MPV<4 hex digits>_<n> free, and ALTPRI for priority 12 as in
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
$ !      with P1 = WORKER, adds R to its process name ("ready": a job
$ !      logical name per worker would be limited by the job table's quota,
$ !      JTQUOTA: on VMS V5.5's SYSTEM account the 16th name did not fit)
$ !      and looks for MPVUPS_G_<tag> ("go") again and again at
$ !      priority 1 (with ALTPRI; else at its base priority), so that the
$ !      parent and any other work go first.  Not with WAIT: a WAIT takes a
$ !      timer queue entry, and TQELM is a quota the whole job shares (8 for
$ !      a process started by SET/STARTUP on VMS V4.7, where five workers
$ !      waiting with WAIT 0.05 s hung the system).  At "go" it sets
$ !      priority 12.
$ !   2. When all are ready (one scan of the processes per half second)
$ !      the parent defines the "go" name: the spawn times do not count.
$ !   3. Each worker notes its start time and CPU time, runs the loop and
$ !      defines MPVUPS_D_<tag>_<n> with its start, end and CPU time
$ !      (retried every second for ten minutes while the job table is
$ !      full).
$ !   4. The parent looks for the results once a second (it sleeps between
$ !      its looks, so it takes almost no CPU), keeps each in a symbol and
$ !      removes its name at once, so that the next ones fit; then it
$ !      computes and prints.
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
$ if workers .lt. 1 .or. workers .gt. 999 then goto bad_args
$ iters = p2
$ if iters .eqs. "" then iters = 10000
$ iters = f$integer(iters)
$ if iters .lt. 100 .or. iters .gt. 7000000 then goto bad_args
$ rdy_s = p3                                  ! the ready time-out, seconds
$ if rdy_s .eqs. "" then rdy_s = 120
$ rdy_s = f$integer(rdy_s)
$ if rdy_s .lt. 0 .or. rdy_s .gt. 86400 then goto bad_args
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
$ pf0 = f$getjpi("","PAGFILCNT")              ! the job's pooled quotas left
$ by0 = f$getjpi("","BYTCNT")
$ fi0 = f$getjpi("","FILCNT")
$ as0 = f$getjpi("","ASTCNT")
$ pf_d = 0                                    ! what the first workers took
$ by_d = 0
$ fi_d = 0
$ as_d = 0
$ mk = 4                                      ! workers measured first
$ if workers .lt. mk then mk = workers
$ i = 0
$spawn_loop:
$ i = i + 1
$ set noon                                    ! a failure is handled here
$ spawn/nowait/nosymbols/nological_names/output=nl:/process=MPV'short'_'i' -
        @'proc' WORKER 'iters' 'tag' 'i' 'rdy_s'
$ ok = $status
$ set on
$ if .not. ok then goto spawn_failed
$ if i .eq. mk then goto measure
$ if i .lt. mk then goto spawn_next
$ ! each further SPAWN: is there still room for the reserve and about
$ ! two more workers?
$ if f$getjpi("","PAGFILCNT") .lt. (pf_d * 10) / (mk * 4) + 2000 then goto no_pgfl
$ if f$getjpi("","BYTCNT") .lt. (by_d * 10) / (mk * 4) + 2000 then goto no_bytlm
$ if f$getjpi("","FILCNT") .lt. (fi_d * 2 + mk - 1) / mk + 4 then goto no_fillm
$ if f$getjpi("","ASTCNT") .lt. (as_d * 2 + mk - 1) / mk + 3 then goto no_astlm
$spawn_next:
$ if i .lt. workers then goto spawn_loop
$ set process/resource_wait                   ! back to the default
$ goto ready_phase
$ !
$ ! ---------------------------------------------------------------------
$ ! Parent: what a worker takes of the job's pooled quotas.  Every
$ ! subprocess's page file use counts against the job's page file quota
$ ! (PGFLQUOTA), its buffered I/O against the job's BYTLM and its open
$ ! files against the job's FILLM; and some ASTs of the job's ASTLM.
$ ! Seen on VMS V5.5 per waiting worker: about 800-1100 pagelets (the
$ ! SYSTEM account's 20480: about 24 workers), about 100-650 bytes, 1
$ ! file (FILLM 100: about 90 workers), 1 AST per 4 workers (ASTLM 24:
$ ! about 88 workers).  Without room the parent's own DCL fails
$ ! (%LIB-F-INSVIRMEM, %SYSTEM-F-EXQUOTA) and the procedure dies, so the
$ ! parent measures the first workers (up to 4) once they are ready and
$ ! checks first.
$ ! ---------------------------------------------------------------------
$measure:
$ pfx = "MPV''short'_"
$ m = 0
$measure_wait:
$ wait 00:00:00.50
$ m = m + 1
$ if m .gt. 240 then goto not_ready            ! two minutes for them
$ n = 0
$ ctx = ""
$measure_scan:
$ pid = f$pid(ctx)
$ if pid .eqs. "" then goto measure_count
$ pn = f$edit(f$getjpi(pid,"PRCNAM"),"TRIM")
$ if f$extract(0,8,pn) .eqs. pfx .and. f$extract(f$length(pn)-1,1,pn) .eqs. "R" then n = n + 1
$ goto measure_scan
$measure_count:
$ if n .lt. mk then goto measure_wait
$ wait 00:00:01.00                            ! settled
$ pf_d = pf0 - f$getjpi("","PAGFILCNT")       ! what the first mk took
$ by_d = by0 - f$getjpi("","BYTCNT")
$ fi_d = fi0 - f$getjpi("","FILCNT")
$ as_d = as0 - f$getjpi("","ASTCNT")
$ rest = workers - mk                         ! the workers still to come
$ ! page file and bytes with a margin of a quarter (they differ from one
$ ! worker to the next), files and ASTs rounded up; and the reserves
$ if (pf_d * rest * 5) / (mk * 4) + 2000 .gt. f$getjpi("","PAGFILCNT") then goto no_pgfl
$ if (by_d * rest * 5) / (mk * 4) + 2000 .gt. f$getjpi("","BYTCNT") then goto no_bytlm
$ if (fi_d * rest + mk - 1) / mk + 4 .gt. f$getjpi("","FILCNT") then goto no_fillm
$ if (as_d * rest + mk - 1) / mk + 3 .gt. f$getjpi("","ASTCNT") then goto no_astlm
$ goto spawn_next
$ !
$ ! ---------------------------------------------------------------------
$ ! Parent: wait until every worker is ready (at most P3 seconds, default
$ ! 120; 0: no limit), go
$ ! ---------------------------------------------------------------------
$ready_phase:
$ rt = f$time()                               ! the time-out counts from here
$ rs0 = (f$integer(f$cvtime(rt,,"HOUR")) * 60 + f$integer(f$cvtime(rt,,"MINUTE"))) * 60 + -
        f$integer(f$cvtime(rt,,"SECOND"))
$ pfx = "MPV''short'_"                        ! the workers' process names
$ready_wait:
$ wait 00:00:00.50
$ rt = f$time()
$ rs = (f$integer(f$cvtime(rt,,"HOUR")) * 60 + f$integer(f$cvtime(rt,,"MINUTE"))) * 60 + -
        f$integer(f$cvtime(rt,,"SECOND")) - rs0
$ if rs .lt. 0 then rs = rs + 86400           ! over midnight
$ if rdy_s .gt. 0 .and. rs .ge. rdy_s then goto not_ready
$ n = 0                                       ! ready: names MPV<short>_<i>R
$ ctx = ""
$ready_scan:
$ pid = f$pid(ctx)
$ if pid .eqs. "" then goto ready_scanned
$ pn = f$edit(f$getjpi(pid,"PRCNAM"),"TRIM")
$ if f$extract(0,8,pn) .eqs. pfx .and. f$extract(f$length(pn)-1,1,pn) .eqs. "R" then n = n + 1
$ goto ready_scan
$ready_scanned:
$ if n .lt. workers then goto ready_wait
$ set noon
$ define/job/nolog MPVUPS_G_'tag' GO
$ ok = $status
$ set on
$ if .not. ok then goto no_go
$ write sys$output "MPVUPS: all workers ready, started at ", f$time()
$ !
$ ! ---------------------------------------------------------------------
$ ! Parent: wait for every result; a worker that is gone without one ends
$ ! the run
$ ! ---------------------------------------------------------------------
$ polls = 0
$ got = 0                                     ! results read so far
$done_wait:
$ wait 00:00:01.00
$ polls = polls + 1
$ i = 0
$done_count:
$ i = i + 1
$ if f$type(dr_'i') .nes. "" then goto done_next
$ r = f$trnlnm("MPVUPS_D_''tag'_''i'","LNM$JOB")
$ if r .eqs. "" then goto done_next
$ dr_'i' = r                                  ! kept; the name is removed
$ deassign/job MPVUPS_D_'tag'_'i'             ! at once: room for the next
$ got = got + 1
$done_next:
$ if i .lt. workers then goto done_count
$ if got .ge. workers then goto all_done
$ ! not all yet: every 10 s, are workers still there?  (One scan of all
$ ! processes; not more often: it takes CPU time from the workers.)
$ if polls - polls / 10 * 10 .ne. 0 then goto done_wait
$ alive = 0
$ ctx = ""
$find_proc:
$ pid = f$pid(ctx)
$ if pid .eqs. "" then goto found_procs
$ if f$extract(0,8,f$getjpi(pid,"PRCNAM")) .eqs. pfx then alive = alive + 1
$ goto find_proc
$found_procs:
$ if alive .gt. 0 then goto done_wait
$ ! none left: a result defined since the last look is read first
$ i = 0
$last_look:
$ i = i + 1
$ if f$type(dr_'i') .eqs. "" .and. f$trnlnm("MPVUPS_D_''tag'_''i'","LNM$JOB") .nes. "" then goto done_wait
$ if i .lt. workers then goto last_look
$ goto worker_lost
$all_done:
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
$ r = dr_'i'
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
$ write sys$output "Usage: @MPVUPS [workers 1-999] [iterations 100-7000000] [ready-timeout 0-86400 s]"
$ exit 1
$no_tqe:
$ write sys$output f$fao("MPVUPS: the timer queue entry quota allows !UL worker(s) (TQELM !UL, !UL left)", -
        tqcnt - 1, f$getjpi("","TQLM"), tqcnt)
$ exit 44
$no_quota:
$ write sys$output f$fao("MPVUPS: the subprocess quota allows !UL more (PRCLM !UL, now !UL)", -
        prclm - prccnt, prclm, prccnt)
$ exit 44
$no_pgfl:
$ q_n = "page file quota (PGFLQUOTA"
$ q_u = "pagelets"
$ q_q = "PGFLQUOTA"
$ q_lim = f$getjpi("","PGFLQUOTA")
$ q_left = f$getjpi("","PAGFILCNT")
$ q_d = pf_d
$ q_m = 5                                     ! a margin of a quarter
$ q_res = 2000
$ goto no_room
$no_bytlm:
$ q_n = "buffered I/O byte quota (BYTLM"
$ q_u = "bytes"
$ q_q = "BYTLM"
$ q_lim = f$getjpi("","BYTLM")
$ q_left = f$getjpi("","BYTCNT")
$ q_d = by_d
$ q_m = 5
$ q_res = 2000
$ goto no_room
$no_fillm:
$ q_n = "open file quota (FILLM"
$ q_u = "file(s)"
$ q_q = "FILLM"
$ q_lim = f$getjpi("","FILLM")
$ q_left = f$getjpi("","FILCNT")
$ q_d = fi_d
$ q_m = 4
$ q_res = 4
$ goto no_room
$no_astlm:
$ q_n = "AST quota (ASTLM"
$ q_u = "AST(s)"
$ q_q = "ASTLM"
$ q_lim = f$getjpi("","ASTLM")
$ q_left = f$getjpi("","ASTCNT")
$ q_d = as_d
$ q_m = 4
$ q_res = 3
$no_room:
$ q_need = (q_d * (workers - i) * q_m + mk * 4 - 1) / (mk * 4) + q_res
$ write sys$output f$fao("MPVUPS: the !AS !UL, shared by the job) is too small:", q_n, q_lim)
$ write sys$output f$fao("        the first !UL worker(s) took !UL !AS, !UL left after !UL worker(s);", -
        mk, q_d, q_u, q_left, i)
$ write sys$output f$fao("        for !UL workers raise it to about !UL (AUTHORIZE: MODIFY user/!AS=n)", -
        workers, q_lim - q_left + q_need, q_q)
$ goto stop_workers
$spawn_failed:
$ set process/resource_wait
$ write sys$output "MPVUPS: SPAWN of worker ", i, " failed: ", f$message(ok)
$ workers = i - 1
$ goto stop_workers
$not_ready:
$ write sys$output f$fao("MPVUPS: not all workers got ready within !UL s (P3 sets it, 0: no limit)", rdy_s)
$ goto stop_workers
$worker_lost:
$ i = 0
$lost_loop:
$ i = i + 1
$ if f$type(dr_'i') .eqs. "" then write sys$output "MPVUPS: worker ", i, " ended without a result (job logical name table full: JTQUOTA?)"
$ if i .lt. workers then goto lost_loop
$ goto stop_workers
$no_go:
$ write sys$output "MPVUPS: the job logical name table is full (JTQUOTA): no room for the start signal"
$stop_workers:
$ set noon                                    ! quiet: some are gone already
$ set process/resource_wait
$ set message/nofacility/noseverity/noidentification/notext
$ ctx = ""                                    ! every worker still there,
$stop_loop:                                   ! ready (name ...R) or not
$ pid = f$pid(ctx)
$ if pid .eqs. "" then goto stopped
$ if f$extract(0,8,f$getjpi(pid,"PRCNAM")) .eqs. "MPV''short'_" then stop/identification='pid'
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
$ if f$trnlnm("MPVUPS_D_''tag'_''i'","LNM$JOB") .nes. "" then deassign/job MPVUPS_D_'tag'_'i'
$ goto cleanup_loop
$cleaned:
$ exit status
