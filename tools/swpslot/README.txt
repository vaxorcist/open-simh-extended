open-simh-extended/tools/swpslot/README.txt  v1, 2026-12-27

SWPSLOT: more than 64 processes on VAX/VMS V1.0

VMS V1 stops at 64 processes, because SYSINIT describes SWAPFILE.SYS with one
swap file table entry of 64 slots.  SWPSLOT gives the rest of the file to a
second, unused entry (up to 64 slots more) and raises the process limit, at
most to MAXPROCESSCNT.  Written for this project; no DEC code.

swpslot.tap   ANSI tape, label SWPSLT, with the three files below
SWPSLOT.MAR   the program (VAX MACRO, kernel mode, needs CMKRNL)
SWPSLOT.COM   assembles and links it on the V1 system disk
SWPSTART.COM  the line for [SYSMGR]SYSTARTUP.COM

It is linked with SYS.STB, so it must be built again for another VMS version.

Tested 2026-12-27 on vax780, 2 MB, V1.0, 64USER.PAR, SWAPFILE.SYS of 86016
blocks: 64 + 19 slots, process limit 83; 64 sessions over 64 DZ11 lines and
the console at the same time, all running commands, more processes than
balance slots (48).  Not tested: V1.5, long running loads.
