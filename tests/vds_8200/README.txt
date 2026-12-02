open-simh-extended/tests/vds_8200/README.txt  v2 (2026-12-02; v2: runs with a real
KA820's EEPROM image, eeprom.ini, evsba_size.py v2, patch 36 v2)

VAX Diagnostic Supervisor (VDS) on the VAX 8200 (patch 36, branch
ka820-vds; docs/KA820_VDS_design.md; known issues 159-177).

Material (not in the repository)
--------------------------------
SYSMAINT-APR-86.RK07   Ulli's diagnostic disk (DEC software; stays with Ulli):
                       the supervisor ZZ-EBSAA 10.2-633 with EVSBA (autosizer,
                       revision 5.1) and EBKAX (VAX 8200/8300-specific CPU
                       cluster exerciser, revision 1.5, 58 tests).  Boot it
                       with BOOT HK0 /R5:10 (R5 bit 4: diagnostic boot).
                       Tests always work on a copy (the supervisor writes).
VMS047.R81, VMS055.R82 Ulli's VMS images for the regressions (VMS055.R82 is
                       confidential: workspace only).

Files
-----
eeprom.ini      nocatchup.ini plus ATTACH -R KA0 eep_a.bin: the EEPROM image
                saved on a real KA820 (EEPROM.IMA of Ulli's utility floppy
                BL-FG80D, extracted as tests/ka820_eeprom/README.txt says;
                not in the repository), in the directory the simulator runs in
vds_run.py      drives a supervisor session: python3 -I vds_run.py <vax8200>
                <RK07 copy> <command file> [settings .ini]; prints the dialogue
ebkax_all.txt   EBKAX, all tests on KA0
ebkax_45.txt    EBKAX test 45 alone (run with throttle.ini)
ebkax_quick.txt Ulli's report of 2026-12-01: EVSBA SIZE with QUICK, then EBKAX
evsba_size.py   (v2: optional settings .ini as third argument)
                EVSBA full sizing, ATTACH, SHOW DEVICE (own script: EVSBA's
                output contains "DS> " lines that confuse vds_run.py)
nocatchup.ini   SET CLOCK NOCATCHUP: use for every diagnostic run (catch-up
                ticks make the diagnostics' tick-counted windows wrong)
throttle.ini    nocatchup plus THROTTLE 400K (a real KA820's speed)
slu_echo.ini, slu_echo_test.py
                SLU1 of KA0 on telnet port 2501: a five-instruction VAX
                program echoes what it receives; the Python side sends a
                text and checks the echo (python3 -I slu_echo_test.py <vax8200>)
uv2boot.ini     regression for the shared files (vax_watch.c, vax_cpu.c,
                vax_mmu.h): VMS V4.7 on the MicroVAX II to DCL
../vax8300/smp55c.ini
                VMS V5.5 SMP on the 8300 after the KA820 changes (IPINTR mask,
                PCntl CSR, RXCD): SHOW CPU must list CPUs 01 and 02

Commands (copy the RK07 image first: cp SYSMAINT-APR-86.RK07 t.rk07)
--------
  python3 -I vds_run.py BIN/vax8200 t.rk07 ebkax_all.txt nocatchup.ini > ebkax.out
  python3 -I vds_run.py BIN/vax8200 t.rk07 ebkax_45.txt throttle.ini > e45.out
  python3 -I vds_run.py BIN/vax8200 t.rk07 ebkax_quick.txt nocatchup.ini > quick.out
  python3 -I evsba_size.py BIN/vax8200 t.rk07 > evsba.out
  python3 -I vds_run.py BIN/vax8200 t.rk07 ebkax_all.txt eeprom.ini > ebkaxe.out
  python3 -I evsba_size.py BIN/vax8200 t.rk07 eeprom.ini > evsbae.out
  python3 -I slu_echo_test.py BIN/vax8200
  SDL_AUDIODRIVER=dummy BIN/microvax2 uv2boot.ini > u1.out < /dev/null

Count the EBKAX errors per test:
  awk '/Pass 1, test/{t=$4" "$5; getline; print t" | "$0}' ebkax.out | sort | uniq -c

Results (2026-12-02, patch 36)
------------------------------
ebkax_all.txt   "End of run, 3 errors detected": test 45 (needs real speed)
                and test 47 (MAR and PC at failure of the forced cache parity
                error, known issue 174); the other 56 tests pass.  Before:
                machine check at test 1's EEPROM/boot RAM read (case 159).
ebkax_45.txt    with throttle.ini: "0 errors detected".
ebkax_quick.txt EVSBA "0 errors detected" (QUICK sizing attaches nothing),
                EBKAX as ebkax_all.txt.
evsba_size.py   KA0 (4096 KB, node 2), TCA0-TCC0 (SLU), DW0, Unibus devices,
                DUB (KDB50, node 4) attached; "0 errors detected".
slu_echo_test.py  PASS (the text comes back).
uv2boot.ini     "*** u1 done".
smp55c.ini      "CPU #01 has joined the PRIMARY CPU", Active CPUs 01 02;
                smp55.ini at THROTTLE 400K: "*** h1 done".
Further regressions run: tests/rx50_8200 vms1.ini (VMS V4.7 console floppy:
EXCHANGE, DIFFERENCES 0) and t0.ini (block 791), tests/klesib b1.ini,
tests/vax8300 mp3.ini boot part (VMS047.R81 has no MP_8SS.EXE: the 8300
START/CPU part needs VMS047_1.R81), built-in diagnostics of vax8200,
vax780, vax730, microvax3900.

Results with the real EEPROM (2026-12-02, patch 36 v2)
-------------------------------------------------------
eeprom.ini makes EBKAX run its console RCX50 checks too (that EEPROM
enables the RCX50 self-test; SIMH's default EEPROM disables it).
ebkax_all.txt + eeprom.ini
                "End of run, 3 errors detected": tests 45 and 47 as above.
                With patch 36 v1: 7 errors, tests 33 ("Incorrect device
                identification", expected 4, actual 0; "No RX50 Interrupt
                received") and 34 ("No RX50 Interrupt received", twice):
                known issue 180, fixed in v2.
evsba_size.py + eeprom.ini
                "0 errors detected", the same devices as above.
With SIMH's defaults the v2 build gives the same results as v1.
Regressions with the v2 build: vax8200 built-in diagnostics; tests/rx50_8200
vms1.ini (output as before), t0.ini, stab1.ini (kit complete, 47 verified
copies) and boot1.ini (new: standalone BACKUP from the kit, attached read
only); tests/klesib b1.ini (fresh VMS copy: DIFFERENCES 0); tests/vax8300
mp3.ini boot part; smp55c.ini.

Notes
-----
- EBKAX's tests of the serial lines (40, 41), the watch chip (48-50) and the
  cache (45) measure time with the interval clock: run them with
  nocatchup.ini; test 45 only at real speed (throttle.ini).
- Test 3 checks reserved operand faults for write-only processor
  registers, 29/30 the MS820 ECC diagnostic mode (derived model), 32 the
  machine check logout of a nonexistent memory read, 51 two control store
  ROM test words, 53 the VAXBI passive release, 55 the IPINTR mask, 56 RXCD
  to the own node.
