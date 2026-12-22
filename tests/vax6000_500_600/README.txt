open-simh-extended/tests/vax6000_500_600/README.txt  v1

Phases 10-15 of docs/VAX6000_plan.md (section 20): the VAX 6500 (MODEL=
6510-6560, KA65A) and VAX 6600 (MODEL=6610-6660, KA66A, NVAX) with MS65A
memory and DWMBB adapters; design: docs/VAX6000_500_600_design.md.
Workspace copies of Ulli's VMS V5.5 disk; adapt the paths.

VMS's VMB.EXE: the 6600 needs it (SET CPU VMB=file; SIMH's built-in VMB
does not know the KA66A), the 6500 works with both.  To take it from a
VMS disk image:
    python3 -I tools/rx50/f11dir.py VMS055.R82 outdir VMB.EXE

Scripts:
- boot.ini MODEL MEMORY DISK [VMB]: minimal startup, SHOW CPU/FULL,
  SYSGEN SHOW/ADAPTER, SHOW TIME, SHUTDOWN.  Stops with "DATE ASKED" if
  VMS asks for the date (on the 6600 the time comes from the watch chip).
- smp.ini MODEL DISK [CPU] [VMB]: SMP with up to six CPUs, STOP/CPU and
  START/CPU of the last one, waits 90 s for it (known issue 225).
- mem.ini: memory sizes and slots, MS65A and DWMBB registers, no software.
- save.ini: SAVE/RESTORE of a 6610 and of a 6520 with two FV64As, no
  software (known issues 228, 229).
- Vectors on the 6500: ../vax6000_vector/vector.ini 6520 2 DISK.

Results of 2026-12-22 (disk v55m.dsk with MULTIPROCESSING set).  With the
committed build (vax6000 810670e): boot.ini 6510 64m (built-in VMB),
boot.ini 6610 512m (VMS's VMB), smp.ini 6660, mem.ini, save.ini and the
regressions below.  The other runs were made during the work with the
same scripts' commands on earlier builds of this phase:
- boot.ini 6510 64m (built-in VMB): "CPU type: VAX 6000-510", SHOW/ADAPTER
  "XMI - 6000-500 processor", "XMI - memory module", "XMI - BI Adapter
  (DWMBB/A)", "BI - XMI Adapter (DWMBB/B)", "UB0", "BI - Disk Adapter
  (KDB50)"; SHUTDOWN COMPLETE.
- boot.ini 6510 512m with VMS's VMB: eight memory modules (nexus 0020-0090);
  SHUTDOWN COMPLETE.
- boot.ini 6610 64m and 512m with VMS's VMB: "CPU type: VAX 6000-610",
  "XMI - 6000-600 processor", the time from the watch chip (no date
  question); SHUTDOWN COMPLETE.
- smp.ini 6560: "VAX 6000-560", CPUs 01-06 active; CPU 06 stopped and
  started again, it joined after more than 20 s (during the SHUTDOWN of the
  20 s version of the test).  SHUTDOWN COMPLETE.
- smp.ini 6660 (VMS's VMB): "VAX 6000-660", CPUs 01-06 active; CPU 06
  stopped, started, joined within 90 s; SHUTDOWN COMPLETE.
- ../vax6000_vector/vector.ini 6520 2: "VT: errors=0 first=0 tests=19
  VLR=64", %SYSTEM-F-VARITH summary=00000002 mask=00002000, UETVECTOR
  "Testing to be performed on 2 vector processor(s)", %UETP-S-ENDED, "CPU
  type: VAX 6000-520", SHUTDOWN COMPLETE.
- mem.ini: as its header says (512M on a 6510 at nodes 9-2; 96M: MS65A-CA
  and MS65A-BA; 512M refused on a 6560 with six CPUs, 384M taken; 320M
  refused on a 6210; MCTL1 04004000, STADR of module 2 00000200, DWMBB/B
  DTYPE 000A210F).
- save.ini: model 6610 and STADR[1] 00000100 restored; the 6520 restored
  with CPU 1 at node 4 and its FV64A at node 5.

Regressions with the same build: tests/vax6000_phase2 (all, save/restore
too) and vax6000_phase3 (all); vax6000_phase4/v55_boot.ini ("VAX
6000-210", SHUTDOWN COMPLETE); vax6000_phase8/v64_boot.ini ("VAX
6000-410", SHUTDOWN COMPLETE); vax-diag EHKAA on vax6000 (6210) and vax;
vax8200 Diagnostic Supervisor tests; vax8800 SAVE/RESTORE.  EHKAA, a CVAX
test, fails on the 6400, 6500 and 6600 models (other CPUs; it did so on
the 6400 before).
