$ ! open-simh-extended/tests/vax_mp/t4/T4.COM  v1, 2026-12-25
$ if p1 .eqs. "LOOP" then goto loop_part
$ if p1 .eqs. "BACKUP" then goto backup_part
$ goto parent
$loop_part:                                   ! (comments: see below)
$ set noon
$ t0 = f$time()
$ c0 = f$getjpi("","CPUTIM")
$ n = 0
$ lim = 20000
$lp:
$ n = n + 1
$ if n .lt. lim then goto lp
$ lim = lim + 20000
$ if f$trnlnm("MP4_S_''p2'","LNM$JOB") .eqs. "" then goto lp
$ t1 = f$time()
$ cpu = f$getjpi("","CPUTIM") - c0
$ s0 = ((f$integer(f$cvtime(t0,,"HOUR")) * 60 + f$integer(f$cvtime(t0,,"MINUTE"))) * 60 + -
        f$integer(f$cvtime(t0,,"SECOND"))) * 100 + f$integer(f$cvtime(t0,,"HUNDREDTH"))
$ s1 = ((f$integer(f$cvtime(t1,,"HOUR")) * 60 + f$integer(f$cvtime(t1,,"MINUTE"))) * 60 + -
        f$integer(f$cvtime(t1,,"SECOND"))) * 100 + f$integer(f$cvtime(t1,,"HUNDREDTH"))
$ tries = 0
$lp_put:
$ define/job/nolog MP4_L_'p2'_'p3' "''n'|''s0'|''s1'|''cpu'"
$ if $status then exit
$ tries = tries + 1
$ if tries .gt. 600 then exit
$ wait 00:00:01.00
$ goto lp_put
$ !
$ ! ---------------------------------------------------------------------
$ ! Worker (above, at the top of the file so that its loop lies in the
$ ! file's first block, as in VUPOMETER): a CPU-bound DCL loop, the same
$ ! two lines as VUPOMETER's (P2 = the parent's tag, P3 = its number),
$ ! until the parent's "stop" name appears; the stop name is looked for
$ ! once every 20000 passes only.  It then puts its count and its times
$ ! in MP4_L_<tag>_<n>.
$ ! ---------------------------------------------------------------------
$ !
$ ! ---------------------------------------------------------------------
$ ! Worker: the disk job (P2 = the tag, P3 = COPY or the disk, P4 = the
$ ! directory for the save set).  BACKUP/VERIFY of the source into a save
$ ! set, again and again until the stop name appears (a pass that has
$ ! begun is finished first); the save set is deleted after each pass.
$ ! Not /IGNORE=INTERLOCK: files open for write are then not saved
$ ! (%BACKUP-E-OPENIN, not counted) instead of saved while they change.
$ ! Its result: passes, passes with a verification error, passes with
$ ! another error, and the last such status, in MP4_B_<tag>.
$ ! ---------------------------------------------------------------------
$backup_part:
$ set noon
$ passes = 0
$ errs = 0
$ vfy = 0
$ last = 1
$ bsrc = p3                                   ! a disk: an image backup of it
$ bq = "/image"
$ if p3 .nes. "COPY" then goto bk
$ ! the default: a copy of SYS$COMMON:[SYSLIB...] and [SYSHLP...] in
$ ! [.T4SRC] of the save-set directory, made once (kept for later runs);
$ ! its files do not change, so a verification error is a real one
$ sdev = f$parse(p4,,,"DEVICE")
$ sdn = f$parse(p4,,,"DIRECTORY")
$ srcd = sdev + f$extract(0,f$length(sdn)-1,sdn) + ".T4SRC"
$ bsrc = srcd + "...]*.*;*"
$ bq = ""
$ if f$search("''p4'T4SRC.DIR") .nes. "" then goto bk
$ write sys$output "T4: copying SYS$COMMON:[SYSLIB...] and [SYSHLP...] to ", srcd, "...] at ", f$time()
$ backup sys$common:[syslib...]*.*;* 'srcd'.LIB...]*.*;*
$ backup sys$common:[syshlp...]*.*;* 'srcd'.HLP...]*.*;*
$ write sys$output "T4: copy done at ", f$time()
$bk:
$ if f$trnlnm("MP4_S_''p2'","LNM$JOB") .nes. "" then goto bk_end
$ write sys$output "T4: BACKUP pass ", passes + 1, " started at ", f$time()
$ define/user_mode sys$output 'p4'T4_PASS.LOG  ! BACKUP's messages also here
$ backup'bq'/verify 'bsrc' 'p4'T4.BCK/save_set
$ st = f$integer($status)
$ write sys$output "T4: BACKUP pass ", passes + 1, " ended at ", f$time(), f$fao(" status %X!XL", st)
$ passes = passes + 1
$ ! the verdict from the pass's messages: a verification error; another
$ ! error than a file BACKUP could not open (open for write by VMS:
$ ! %BACKUP-E-OPENIN with -SYSTEM-W-ACCONFLICT; not saved, not verified)
$ search/output=nl: 'p4'T4_PASS.LOG "-E-VERIFYERR,"
$ if $severity .eq. 1 then vfy = vfy + 1
$ search/output='p4'T4_ERR.TMP 'p4'T4_PASS.LOG "-E-","-F-"
$ found = $severity .eq. 1
$ if found then search/output=nl: 'p4'T4_ERR.TMP "-E-OPENIN,","-E-VERIFYERR,"/match=nor
$ if found .and. $severity .eq. 1 then errs = errs + 1
$ if found .and. $severity .eq. 1 then last = st
$ if f$search("''p4'T4_ERR.TMP") .nes. "" then delete 'p4'T4_ERR.TMP;*
$ if f$search("''p4'T4_PASS.LOG") .nes. "" then delete 'p4'T4_PASS.LOG;*
$ if f$search("''p4'T4.BCK") .nes. "" then delete 'p4'T4.BCK;*
$ goto bk
$bk_end:
$ tries = 0
$bk_put:
$ define/job/nolog MP4_B_'p2' "''passes'|''vfy'|''errs'|''last'"
$ if $status then exit
$ tries = tries + 1
$ if tries .gt. 600 then exit
$ wait 00:00:01.00
$ goto bk_put
$ !
$ !
$ ! T4 - test T4 of docs/SIMH_MP_processes_design.md: a multiprocessor VAX
$ ! under CPU and disk load at once.  Several CPU-bound DCL loops (one per
$ ! CPU by default) and one BACKUP/VERIFY loop run in subprocesses for a
$ ! given time; then the parent reports each loop's passes, its CPU time
$ ! and its speed in VUPs (VUPOMETER's calibration, as MPVUPS.COM: 10000
$ ! passes in 293 s at 1 VUP), and the BACKUP passes and their errors.
$ ! Passed: no bug check during the run, no BACKUP pass with a
$ ! verification error or another error, all loops reported.
$ !
$ ! What is backed up: by default a copy of SYS$COMMON:[SYSLIB...] and
$ ! [SYSHLP...] that T4 makes once in [.T4SRC] of the save-set directory
$ ! (kept for the next runs; delete it yourself when done).  Not the
$ ! running system disk: its files that VMS writes while a pass runs
$ ! (ERRLOG.SYS, ACCOUNTNG.DAT, OPERATOR.LOG, the audit files) differ at
$ ! the verification, so a verification error there says nothing about
$ ! the simulator (seen: VERIFYERR on ACCOUNTNG.DAT and ERRLOG.SYS).  A
$ ! disk can be given instead (an image backup of it, best one that
$ ! nothing writes to during the run).
$ !
$ ! Usage:  @T4 directory [minutes] [loops] [disk]
$ !   directory  where the save set T4.BCK goes, e.g. DUB1:[T4] (needed;
$ !              it must exist; room for the copy and the save set: some
$ !              tens of thousands of blocks)
$ !   minutes    how long the load runs (default 30; 1-1440)
$ !   loops      the number of DCL loops (default: the active CPUs,
$ !              F$GETSYI("ACTIVECPU_CNT"); 1 on VMS V4, give it there)
$ !   disk       a disk to back up with /IMAGE instead of the copy, e.g.
$ !              DUB2: (not the save set's disk)
$ ! Example, T6 with the window of 1000 instructions (SET CPU MPWINDOW=1000
$ ! at sim> first):  @T4 DUB1:[T4] 20
$ !
$ ! Needs: a subprocess quota (PRCLM) and timer queue entries (TQELM) for
$ ! loops + 1 subprocesses (+ 1 entry for the parent's WAIT), page file
$ ! quota (PGFLQUOTA, shared by the job) for them, all checked first; the
$ ! privileges of an image BACKUP of a mounted disk if a disk is given
$ ! (SYSTEM has them); TMPMBX for SPAWN.  Only a few job logical names:
$ ! the stop name and one result per subprocess.  The loops run at the
$ ! base priority, as the BACKUP does.
$ ! BACKUP's output goes to T4_BACKUP.LOG in the save-set directory (its
$ ! verification errors are also listed in the report); the loops'
$ ! output goes to NL:.
$ ! Written for VMS V4 and V5: GOTO and one-line IFs only.  Runs shorter
$ ! than 24 hours; a run over midnight is handled.
$ !
$ ! ---------------------------------------------------------------------
$ ! Parent: the arguments and the checks
$ ! ---------------------------------------------------------------------
$parent:
$ proc = f$environment("PROCEDURE")
$ msg = f$environment("MESSAGE")
$ tag = f$getjpi("","PID")
$ short = f$extract(4,4,tag)                  ! process names MP4<short>_n
$ sdir = p1
$ if sdir .eqs. "" then goto bad_args
$ minutes = p2
$ if minutes .eqs. "" then minutes = 30
$ minutes = f$integer(minutes)
$ if minutes .lt. 1 .or. minutes .gt. 1440 then goto bad_args
$ loops = p3
$ if loops .nes. "" then goto have_loops
$ set noon                                    ! VMS V4: no such item
$ set message/nofacility/noseverity/noidentification/notext
$ loops = f$getsyi("ACTIVECPU_CNT")
$ set message'msg'
$ set on
$ if loops .eqs. "" then loops = 1
$have_loops:
$ loops = f$integer(loops)
$ if loops .lt. 1 .or. loops .gt. 64 then goto bad_args
$ src = p4
$ if src .eqs. "" then src = "COPY"
$ if f$parse(sdir) .eqs. "" then goto bad_dir
$ prclm = f$getjpi("","PRCLM")
$ prccnt = f$getjpi("","PRCCNT")
$ if loops + 1 .gt. prclm - prccnt then goto no_quota
$ tqcnt = f$getjpi("","TQCNT")
$ if loops + 2 .gt. tqcnt then goto no_tqe
$ ! the job's page file quota: about 800-1100 pagelets per DCL
$ ! subprocess were seen on VMS V5.5 (BACKUP takes more: 5000 assumed)
$ pf_need = loops * 1500 + 5000 + 2000
$ if pf_need .gt. f$getjpi("","PAGFILCNT") then goto no_pgfl
$ src_s = src
$ if src .eqs. "COPY" then src_s = "a copy of [SYSLIB] and [SYSHLP] in ''sdir'"
$ write sys$output f$fao("T4: !UL loop(s) and BACKUP/VERIFY of !AS to !AST4.BCK for !UL minute(s)", -
        loops, src_s, sdir, minutes)
$ show cpu
$ on control_y then goto stop_all
$ !
$ ! ---------------------------------------------------------------------
$ ! Parent: start the BACKUP and the loops
$ ! ---------------------------------------------------------------------
$ set process/noresource_wait                 ! a missing quota: an error
$ set noon
$ spawn/nowait/nosymbols/nological_names/output='sdir'T4_BACKUP.LOG/process=MP4'short'_B -
        @'proc' BACKUP 'tag' 'src' 'sdir'
$ ok = $status
$ if .not. ok then goto spawn_failed
$ i = 0
$spawn_loop:
$ i = i + 1
$ spawn/nowait/nosymbols/nological_names/output=nl:/process=MP4'short'_'i' -
        @'proc' LOOP 'tag' 'i'
$ ok = $status
$ if .not. ok then goto spawn_failed
$ if i .lt. loops then goto spawn_loop
$ set process/resource_wait
$ set on
$ write sys$output "T4: started at ", f$time()
$ !
$ ! ---------------------------------------------------------------------
$ ! Parent: the load runs; a line per minute
$ ! ---------------------------------------------------------------------
$ m = 0
$minute_loop:
$ wait 00:01:00.00
$ m = m + 1
$ write sys$output f$fao("T4: !UL of !UL minute(s), !AS", m, minutes, f$time())
$ if m .lt. minutes then goto minute_loop
$ define/job/nolog MP4_S_'tag' STOP
$ write sys$output "T4: stop given at ", f$time(), "; waiting for the BACKUP pass to end"
$ !
$ ! ---------------------------------------------------------------------
$ ! Parent: wait for the results (each read result name is removed at
$ ! once, so a short job table quota does not keep the next one out)
$ ! ---------------------------------------------------------------------
$ got = 0
$ bk_r = ""
$ polls = 0
$res_wait:
$ wait 00:00:02.00
$ polls = polls + 1
$ if bk_r .nes. "" then goto res_loops
$ bk_r = f$trnlnm("MP4_B_''tag'","LNM$JOB")
$ if bk_r .nes. "" then deassign/job MP4_B_'tag'
$res_loops:
$ i = 0
$res_one:
$ i = i + 1
$ if f$type(lr_'i') .nes. "" then goto res_next
$ r = f$trnlnm("MP4_L_''tag'_''i'","LNM$JOB")
$ if r .eqs. "" then goto res_next
$ lr_'i' = r
$ deassign/job MP4_L_'tag'_'i'
$ got = got + 1
$res_next:
$ if i .lt. loops then goto res_one
$ if got .lt. loops .or. bk_r .eqs. "" then goto res_wait_more
$ goto report
$res_wait_more:
$ ! every minute: are the subprocesses still there?
$ if polls - polls / 30 * 30 .ne. 0 then goto res_wait
$ alive = 0
$ ctx = ""
$find_proc:
$ pid = f$pid(ctx)
$ if pid .eqs. "" then goto found_all
$ if f$extract(0,8,f$getjpi(pid,"PRCNAM")) .eqs. "MP4''short'_" then alive = alive + 1
$ goto find_proc
$found_all:
$ if alive .gt. 0 then goto res_wait
$ ! all gone: one last look, then the missing results are lost
$ if f$trnlnm("MP4_B_''tag'","LNM$JOB") .nes. "" then goto res_wait
$ i = 0
$last_look:
$ i = i + 1
$ if f$type(lr_'i') .eqs. "" .and. f$trnlnm("MP4_L_''tag'_''i'","LNM$JOB") .nes. "" then goto res_wait
$ if i .lt. loops then goto last_look
$ write sys$output "T4: a subprocess ended without a result (job logical name quota JTQUOTA?)"
$ !
$ ! ---------------------------------------------------------------------
$ ! Parent: the report
$ ! ---------------------------------------------------------------------
$report:
$ write sys$output "T4: all done at ", f$time()
$ write sys$output ""
$ write sys$output "loop       passes   elapsed s     CPU s  CPU %     VUPs"
$ day = 8640000
$ sum = 0
$ i = 0
$rep_loop:
$ i = i + 1
$ if f$type(lr_'i') .eqs. "" then write sys$output f$fao("!4UL   (no result)", i)
$ if f$type(lr_'i') .eqs. "" then goto rep_next
$ r = lr_'i'
$ n = f$integer(f$element(0,"|",r))
$ s0 = f$integer(f$element(1,"|",r))
$ s1 = f$integer(f$element(2,"|",r))
$ cpu = f$integer(f$element(3,"|",r))
$ el = s1 - s0
$ if el .lt. 0 then el = el + day
$ if el .lt. 1 then el = 1
$ ! VUPs in 1/100: 293 * n / el, without a 32-bit overflow for large n
$ v = (n / el) * 293 + ((n - n / el * el) * 293) / el
$ sum = sum + v
$ pct = (cpu * 100) / el
$ x = el
$ el_s = f$string(x / 100) + "." + f$extract(1,2,f$string(100 + x - x / 100 * 100))
$ x = cpu
$ cpu_s = f$string(x / 100) + "." + f$extract(1,2,f$string(100 + x - x / 100 * 100))
$ x = v
$ v_s = f$string(x / 100) + "." + f$extract(1,2,f$string(100 + x - x / 100 * 100))
$ write sys$output f$fao("!4UL  !11UL  !10AS  !8AS  !4UL%  !7AS", i, n, el_s, cpu_s, pct, v_s)
$rep_next:
$ if i .lt. loops then goto rep_loop
$ x = sum
$ sum_s = f$string(x / 100) + "." + f$extract(1,2,f$string(100 + x - x / 100 * 100))
$ write sys$output "Sum of the loops' VUPs: ", sum_s
$ write sys$output ""
$ if bk_r .eqs. "" then write sys$output "BACKUP: no result"
$ if bk_r .eqs. "" then goto rep_end
$ write sys$output f$fao("BACKUP: !UL pass(es), !UL with a verification error, !UL with another error", -
        f$integer(f$element(0,"|",bk_r)), f$integer(f$element(1,"|",bk_r)), -
        f$integer(f$element(2,"|",bk_r)))
$ write sys$output "        (files open for write, %BACKUP-E-OPENIN, are expected and not counted)"
$ if f$integer(f$element(2,"|",bk_r)) .ne. 0 then write sys$output -
        f$fao("BACKUP: last such pass's status %X!XL (the messages: in the log)", f$integer(f$element(3,"|",bk_r)))
$ if f$integer(f$element(1,"|",bk_r)) .ne. 0 then search 'sdir'T4_BACKUP.LOG "-E-VERIFYERR,"
$ write sys$output "BACKUP's messages: ", sdir, "T4_BACKUP.LOG"
$rep_end:
$ show cpu
$ status = 1
$ goto cleanup
$ !
$ ! ---------------------------------------------------------------------
$ ! Parent: errors and the end
$ ! ---------------------------------------------------------------------
$bad_args:
$ write sys$output "Usage: @T4 directory [minutes 1-1440] [loops 1-64] [source]"
$ exit 1
$bad_dir:
$ write sys$output "T4: no such directory: ", sdir
$ exit 1
$no_quota:
$ write sys$output f$fao("T4: the subprocess quota allows !UL more (PRCLM !UL, now !UL); !UL needed", -
        prclm - prccnt, prclm, prccnt, loops + 1)
$ exit 44
$no_tqe:
$ write sys$output f$fao("T4: !UL timer queue entries left (TQELM !UL); !UL needed", -
        tqcnt, f$getjpi("","TQLM"), loops + 2)
$ exit 44
$no_pgfl:
$ write sys$output f$fao("T4: !UL pagelets of page file quota left (PGFLQUOTA !UL, shared by the job); about !UL needed", -
        f$getjpi("","PAGFILCNT"), f$getjpi("","PGFLQUOTA"), pf_need)
$ exit 44
$spawn_failed:
$ set process/resource_wait
$ write sys$output "T4: a SPAWN failed: ", f$message(ok)
$stop_all:
$ set noon
$ set message/nofacility/noseverity/noidentification/notext
$ ctx = ""
$stop_find:
$ pid = f$pid(ctx)
$ if pid .eqs. "" then goto stopped
$ if f$extract(0,8,f$getjpi(pid,"PRCNAM")) .eqs. "MP4''short'_" then stop/identification='pid'
$ goto stop_find
$stopped:
$ set message'msg'
$ status = 44
$cleanup:
$ set noon
$ set message/nofacility/noseverity/noidentification/notext
$ if f$trnlnm("MP4_S_''tag'","LNM$JOB") .nes. "" then deassign/job MP4_S_'tag'
$ if f$trnlnm("MP4_B_''tag'","LNM$JOB") .nes. "" then deassign/job MP4_B_'tag'
$ i = 0
$clean_loop:
$ i = i + 1
$ if f$trnlnm("MP4_L_''tag'_''i'","LNM$JOB") .nes. "" then deassign/job MP4_L_'tag'_'i'
$ if i .lt. loops then goto clean_loop
$ if f$search("''sdir'T4.BCK") .nes. "" then delete 'sdir'T4.BCK;*
$ if f$search("''sdir'T4_PASS.LOG") .nes. "" then delete 'sdir'T4_PASS.LOG;*
$ if f$search("''sdir'T4_ERR.TMP") .nes. "" then delete 'sdir'T4_ERR.TMP;*
$ set message'msg'
$ exit status
