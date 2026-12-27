open-simh-extended/tools/swpslot/README.txt  v2, 2026-12-27 (v2: not needed, see below)

NOT NEEDED: VMS V1 can do this itself.  The SYSGEN of V1.0 and V1.5 has an
INSTALL command for a second swap file, which the V1.5 Installation Guide does
not mention (V2.0's SYSGEN help does).  Once, in SYSGEN:

    CREATE SYS$SYSTEM:SWAPFILE1.SYS/SIZE=66000

and at every boot, in [SYSMGR]SYSTARTUP.COM:

    $ RUN SYS$SYSTEM:SYSGEN
    INSTALL SYS$SYSTEM:SWAPFILE1.SYS

Never use INSTALL and SWPSLOT in the same boot, and INSTALL only once per
boot: both write the same swap file table entry.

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
