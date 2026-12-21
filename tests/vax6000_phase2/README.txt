open-simh-extended/tests/vax6000_phase2/README.txt  v3

Phase 2 of docs/VAX6000_plan.md: the skeleton vax6000 simulator (VAX 6210,
one KA62A, MS62A memory, the XMI bus).  Branch vax6000, commits 503441d
(vax_xmi.c, on ssc-shared too), 6767be8 and 47d3c44 (MS62A modules in
DEC's slot order A, 9, 8, ...; nodes.ini v2 reads node 9 for the second
module).  All tests rerun after 47d3c44 with the same results.  Run each test with

    vax6000 <test>.ini

Every test prints PASSED or FAILED per step and a summary line.
Results of 2026-12-21:

- vax-diag (VAX/tests/vax-diag_test.ini): EHKAA passed.  EVKAA V8.0 fails
  test 13 (NICR/ICR), registers the KA62A does not implement (table 3-7).
- xmi_nxm.ini: all 6 PASSED (read of an empty node and of memory beyond
  the modules: machine check 80, XBER CNAK/FCID/FCMD, XFADR; locked
  status; write: MEMERR at IPL 1D; private space: SSC bus timeout).
- halt.ini: all 5 PASSED (NHALT, CONTINUE, SAVPC/SAVPSL by MFPR, HALT
  instruction with SIMHALT and CONHALT, NHALT deposited from SIMH).
- nodes.ini: all 6 PASSED (VMB-like walk of the 16 node spaces at 64 MB
  and 256 MB, MS62A and KA62A registers, CSR1, SYSTYPE, SSC base,
  CONSEL, EEPROM byte write, battery RAM, ROM write machine check 82).
- intr.ini: PASSED (interval timer, IP IVINTR to itself, SSC timer 0,
  WE IVINTR with XBER WEI and MEMERR, console output "A").
- save.ini, then restore.ini in a new process: PASSED (KA62A, MS62A,
  NVR, EEPROM and memory contents, memory size 128 MB).
- Not tested: a console halt by BREAK on the console terminal (the code
  path is vax_stddev.c's, as on the MicroVAX 3900).

2026-12-22 (phase 3): nodes.ini v3 expects one XMI node more (the DWMBA of
VAXBI 0 at node D: 4 nodes at 64 MB, 10 at 256 MB); all phase 2 tests
rerun on the phase 3 build: all PASSED.
