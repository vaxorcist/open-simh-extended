open-simh-extended/tests/vax6000_phase5/README.txt  v1

Phase 5 of docs/VAX6000_plan.md: the VAX 6220-6240, up to four KA62As
(SMP).  Branch vax6000: shared hook 43479c7 (STD_CLK_TICK, also on
ssc-shared), merge 1030afb, commit 923c458; the spin wait fix (known issue
220) is shared commit 465e6fa (SSC_MAX_IPUS) with SSC_MAX_IPUS 25 in commit
953828b.  The tests use workspace copies of Ulli's VMS V5.5 disk (RA82);
adapt the paths /tmp/v6k/...

- smp.ini [model]: VMS V5.5 SMP (default MODEL=6220): the secondaries
  join ("%SMP-I-CPUBOOTED"), SHOW CPU, STOP/CPU and START/CPU of each
  secondary, SHUTDOWN.  Run with "vax6000 smp.ini 6240" for four CPUs.
- smp4.ini: the same on a 6240 with SHOW SYSTEM.
- smp_rep.ini <disk>, smp_rep.sh N: N boots of a 6240 to "Active CPUs:
  01 02 03 04" (PAR runs at a time, SIM the binary, from the environment).

Results of 2026-12-22, with the final binary (commit 953828b and later):
- smp.ini 6220, smp4.ini (6240), smp.ini 6320 and 6340 (phase 8): all
  CPUs join, every secondary stops and starts again, SHUTDOWN COMPLETE.
- smp_rep: ten of ten sequential runs and four of four runs two at a
  time beside other simulator runs passed.  Before the fix, about two of
  three runs ended in a CPUSPINWAIT bug check (known issue 220: VMS's
  spin wait loop count overflowed 32 bits on a fast host).
- Regressions: tests/vax6000_phase2, phase3 and phase4 (all VMS tests)
  passed; vax-diag EHKAA (vax6000), MicroVAX 3900 diagnostics passed.
