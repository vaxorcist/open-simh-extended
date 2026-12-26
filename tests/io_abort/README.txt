open-simh-extended/tests/io_abort/README.txt  v1, 2026-12-26

Known issue 252: a disk or tape transfer cancelled by a controller reset left
its completion flag set (patch 46, branch io-abort).

Guest tests (2026-12-26; the VMS disks are not in this repository):
- RP: VMS V1.5 on an RP06 and an RM03 (vax780), @SYS$SYSTEM:SHUTDOWN.  Before
  the fix a HALT at 80008257 (or a wrong bugcheck, INVEXCEPTN); with it
  "FATAL BUG CHECK, VERSION = 1.50 OPERATOR, Operator requested system
  shutdown" and the register dump, as on an RK07.
- RQ: rqabort.ini, VMS V4.7 on an RA81 (vax780).  Before the fix the second
  BOOT ends with "%SYSBOOT-F-Unexpected Machine Check"; with it VMS boots.
- VMS V4.7 on an RA81 boots, logs in and shuts down.
Not tested in a guest: TQ (the same change), the MSCP and TMSCP ABORT command,
the RP spin-down (SET RPn OFFLINE during a transfer).
