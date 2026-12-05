open-simh-extended/tests/todr_8200/README.txt  v1 (2026-12-05)

Tests for known issue 185 (patch 38, branch ka820-toy): VMS on the VAX
8200/8300 asked "PLEASE ENTER DATE AND TIME" at every boot.  The KA820's
watch chip is now battery-backed (Ulli's choice): valid from power-up,
without a TODR file it starts from the host's time with year 82 (VMS mode),
with ATTACH TODR file it keeps the time the program last set in the file.

The disk image is a copy of Ulli's VMS047_1.R81 (not part of the fork);
put it into the directory the test runs in.

Test               What                                  Expected end
-----------------  ------------------------------------  -----------------------------------
t1_nofile.ini      no TODR file (Ulli's case): boot,     no date prompt, SHOW TIME today's
(+ t1_t.ini,       SHOW TIME, SHUTDOWN with automatic    date, "*** T1 PASS" at the second
   t1_r2.ini)      reboot (CONHALT)                      boot's login prompt
t2_file.ini        ATTACH TODR toy.dat, run twice with   1st run: "*** T2 TIME SET" and
(+ t2_s.ini)       the same file and the same disk:      "01-MAR-2027", "*** T2 YEAR 2027";
                   1st run answers the date prompt       2nd run: no date prompt,
                   with 01-MAR-2027 10:00 and gives      "01-MAR-2027" a few minutes after
                   SET TIME (VMS V4.7 writes the chip    10:00, "*** T2 YEAR 2027"
                   only on SET TIME and at SHUTDOWN)

Run (from this directory, with the image copy here):

    BIN/vax8200 t1_nofile.ini > t1.out < /dev/null

    rm -f toy.dat; cp <Ulli's VMS047_1.R81> VMS047_1.R81
    BIN/vax8200 t2_file.ini > t2a.out < /dev/null
    BIN/vax8200 t2_file.ini > t2b.out < /dev/null

Notes:
- VMS keeps only the month, day and time in the chip (year 82); the year
  comes from the system disk.  With a fresh copy of the disk between the
  two T2 runs VMS asked again, probably because the disk's base
  (15-NOV-2026) is later than the chip's date in that year.
- VMS V4.7 does not write the chip for a date before the one the disk last
  knew (an answer of 01-JAN-2025 left the chip unchanged).

Results 2026-12-05 (patch 38): T1 PASS, T2 PASS (2nd run 10:02, 2 minutes
after the first); VMS V5.5 on the 8300 (tests/shutdown_8200/sd_v55.ini)
boots and reboots without a date prompt at today's date; VMS V4.7 on the
MicroVAX II asks at its boot as before (its own TODR handling, unchanged);
EBKAX (tests/vds_8200 ebkax_all.txt) 3 errors in tests 45 and 47 as
before, the watch chip tests 48 and 49 pass.
