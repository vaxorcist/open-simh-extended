open-simh-extended/tests/shutdown_8200/README.txt  v2 (2026-12-05; v2: the second
boot is seen at the login prompt, sd_r1.ini v2: known issue 185)

Tests for known issue 184 (patch 37, branch rq-map0): VMS SHUTDOWN with the
system disk on the KDB50 hung at "$ RUN SYS$SYSTEM:OPCCRASH" (the crash dump
write of physical page 0 never completed).  Every test boots, logs in AND
shuts down (Ulli, 2026-12-05: test shutdown as well as booting).

Disk and EEPROM images are copies of Ulli's files; put them into the
directory the test runs in (they are not part of the fork).  v55.r82 is a
copy of his confidential VMS V5.5 image: workspace only.

Test           Simulator   What                                  Expected end
-------------  ----------  ------------------------------------  ---------------------------------------
sd_kdb.ini     vax8200     Ulli's configuration (4 MB, IDLE=VMS,  "SYSTEM SHUTDOWN COMPLETE - USE CONSOLE
                           DZ, DMB32, his EEPROM, RCX50           TO HALT SYSTEM", SIMH "Infinite loop"
                           diskette), VMS V4.7 from KDB0, plain   at PC 80008D7E (VMS waiting for the
                           shutdown                               operator); before: run limit at PC
                                                                  801AD46C, IPL 31
sd_reboot.ini  vax8200     VMS V4.7 from KDB0, CONHALT,           VMS banner twice, "Rebooting...",
(+ sd_r1.ini)              automatic reboot                       "*** second boot reached the login
                                                                  prompt"
sd_v55.ini     vax8200     VAX 8300 (KA1), VAXBI only, VMS V5.5   "%SMP-I-STOPPED, CPU #01 has been
(+ sd_r1.ini)              from KDB0, CONHALT, automatic reboot   stopped", second boot with "CPU #01
                                                                  has joined", "*** second boot reached
                                                                  the login prompt"
sd_uv2.ini     microvax2   VMS V4.7 on the RQDX3 (regression for  "*** uv shutdown complete"
                           the shared pdp11_rq.c), plain shutdown

Run (from this directory, with the image copies here):

    BIN/vax8200 sd_kdb.ini > sd_kdb.out < /dev/null
    BIN/vax8200 sd_reboot.ini > sd_reboot.out < /dev/null
    BIN/vax8200 sd_v55.ini > sd_v55.out < /dev/null
    BIN/microvax2 sd_uv2.ini > sd_uv2.out < /dev/null

sd_kdb.ini attaches DZ, DMB32 ports 16666, 12323, 14444: do not run it at the
same time as another test using them.

Results 2026-12-05 (patch 37): all four as expected.  The same system disk on
the RQ (UDA50 on the DWBUA) shut down normally before the fix as well.
