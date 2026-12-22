open-simh-extended/tests/vax6000_vector/README.txt  v3 (v3: VMS debugger on VT, Ulli's run; v2: MONITOR VECTOR on 6420 VECTOR=2, Ulli's run)

The FV64A vector processor of the VAX 6000-400 (docs/VAX6000_vector_design.md,
docs/VAX6000_plan.md section 18).  Branches ssc-shared (e884bd3: shared
vector instruction support, vax_vector.c) and vax6000 (e3e4201: SET CPU
VECTOR); patches 42 v5 and 43 v7.

Files:
- vector.ini   v1  the test: "vax6000 vector.ini MODEL VECTOR DISK"
- VT.MAR       v1  our MACRO-32 test program (19 checks of vector results
                   against scalar ones, then a vector divide by zero)
- typemar.do   v1  types VT.MAR into VMS's CREATE (vector.ini calls it;
                   run vector.ini from this directory)

vector.ini boots VMS V5.5 with the console as the startup terminal, waits
30 s for the secondaries, defines the logical names a minimal startup
lacks, types VT.MAR into SYS$SYSDEVICE:[VT], assembles it with
MACRO/ENABLE=VECTOR, links and runs it, runs UETVECTOR DEVICE_TEST
ONE-PASS (without ONE-PASS UETVECTOR loops until ^C), SHOW CPU/FULL,
SHUTDOWN.  The disk is a workspace copy of the VMS V5.5 disk; for SMP one
with MULTIPROCESSING set.

Expected:
    VT: errors=0 first=0 tests=19 VLR=64
    %SYSTEM-F-VARITH, vector arithmetic fault, summary=00000002, mask=00002000, ...
    %UETP-S-ENDED, UETVECTOR ended at ...        (no error messages before)
    SHOW CPU/FULL: the CPU with the FV64A has the VECTOR capability

VT.MAR checks: VVADDL, VVSUBL, VVMULL, VSADDL, VVXORL, VSSLLL, VVMULF,
VVDIVF, VVSUBF, VVCVTLF, VVCVTRFL, VVGTRL + VVMERGE, IOTA + VGATHL,
VSCATL, VSTL with stride 0, VVADDG, VVDIVG, VVCVTGF, masked VVSUBL/1; the
loads and stores go through VMS's demand-zero pages (TNV faults restarted).
The first vector instruction of the process takes the vector processor
disabled fault, after which VMS gives the process vector context.

Results of 2026-12-22 (all PASSED):
- 6410 VECTOR=1 (FV64A at node 2): VT 0 errors, VARITH as expected,
  UETVECTOR on 1 vector processor ended without errors, VECTOR capability.
- 6420 VECTOR=2 (SMP; FV64As at nodes 2 and 5): the same; UETVECTOR on 2
  vector processors; CPUs 01 and 04 have the VECTOR capability.
- 6440 VECTOR=1 (SMP; FV64A of CPU 3 at node 5, memory at A and 9): the
  same; only CPU 04 has VECTOR, the test process runs there.
- MONITOR VECTOR (Ulli, 2026-12-22, 6420 VECTOR=2, full VMS startup on
  node VAXCI1; MONITOR needs SPISHR installed, so not with the minimal
  startup of vector.ini): the VECTOR PROCESSOR STATISTICS display lists
  "Vector Present CPU ID 1" and "Vector Present CPU ID 4", Vector
  Consumers Scheduled 86 and 87 % under a vector load: VMS schedules
  vector work on both FV64As and spreads it evenly.
- VMS debugger (Ulli, 2026-12-22, normally booted system; with the
  minimal startup of vector.ini the debugger does not start, its
  shareable images are not installed).  Commands, in DCL:
      MACRO/ENABLE=VECTOR/DEBUG VT
      LINK/DEBUG VT
      RUN VT
  then at the debugger prompt:
      STEP/VECTOR_INSTRUCTION        (stops before the next vector instruction)
      EXAMINE %VLR
      EXAMINE %V0                    (%V0-%V15; V0 works too; 64 elements)
      EXAMINE %VCR
      EXAMINE %VMR
  (HELP Built_in_Symbols lists %Vn, %VCR, %VLR, %VMR; VAX DEBUG V5.5 has
  no DUMP command.  HELP needs a Return per level to get back to the
  debugger prompt.)  Results, all as expected: after four steps (MTVLR,
  two VLDLs, before VVADDL) VLR 00000040, V0 = A[i] = 3i-50 (FFFFFFCE,
  FFFFFFD1, ... 0000008B), VMR 0; one more step, V2 = A+B = 3i-50+i*i
  (FFFFFFCE, FFFFFFD2, FFFFFFD8, ... element 63 0000100C).  The debugger
  reads the vector state VMS saved for the process, so VMS's saving of
  vector context works too.  Not tried: EXAMINE %V2[5], DEPOSIT,
  SET BREAK/VECTOR_INSTRUCTION.
- 6410 VECTOR=0: VT ends with %SYSTEM-F-OPCDEC at the first vector
  instruction (reserved instruction, as without an FV64A); UETVECTOR
  reports NOVECTOR.
- Configuration rules: VECTOR=2 refused on a 6440, MODEL=6450 refused
  with VECTOR=1, MODEL=6210 refused with vector processors, 224MB allowed
  with four CPUs and an FV64A (nodes 1-5 taken).

Regressions with the same build: vax6000_phase2 xmi_nxm, halt, nodes,
intr, restore (old SAVE file); vax6000_phase5 smp.ini 6240;
vax6000_phase8 six.ini 6460; v64_boot (6410 without vectors); vax-diag
EHKAA on vax6000 and vax (MicroVAX 3900), vax8200 diagnostic supervisor
tests; vax8800 as before (EVKAA skipped).
