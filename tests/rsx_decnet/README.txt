open-simh-extended/tests/rsx_decnet/README.txt  v1 (2026-11-29, patch 33)

DECnet-RSX with every SIMH synchronous device
=============================================

Ulli's RSX-11M-PLUS V4.6 image (PDP-11/94, DECnet-RSX router RSXRTR 1.46;
not in this repository) was regenerated with DECnet-RSX NETGEN V4.05 so
that DECnet runs on every synchronous device SIMH has for a Unibus PDP-11,
two lines each (Ulli), and tested line by line against VMS V4.7 on a
VAX-11/780 (DMC11).  The guide used is DEC's DECnet-RSX Network Generation
and Installation Guide AA-H225E-TC (Oct 87), table 2-2 and chapter 5 (the
manual is not in this repository).  SIMH's 11/94 is a Unibus machine, as the
real one (KDJ11-E with the KTJ11-B Unibus adapter), so the Qbus devices
(DMV11, DPV11, DUV11) are out; the DV11 is not in SIMH.

  DECnet line  SIMH unit  board                   1st CSR vectors
  DMC-0, -1    DMC0, 1    DMC11                   160150  450, 460
  DMC-2, -3    DMC2, 3    DMR11 (TYPE=DMR)        160170  470, 500
  DMP-0, -1    DMP0, 1    DMP11                   160440  210, 220 (fixed)
  DU-0, -1     DU0, 1     DU11                    160040  370, 400
  DUP-0, -1    DUP0, 1    DUP11 (DUP driver)      160070  410, 420
  KDP-0-0, -1  DUP2, 3    DUP11 run by KMC0       160250  160 (fixed; DUP2/3 at 160110, 160120)
  KDZ-0-0, -1  DZ 0, 1    DZ11 run by KMC1        160260  170 (fixed; DZ board 0 at 160220)

The KDZ is kept although SIMH has no COMM IOP-DZ microcode (Ulli: maybe
later in SIMH); its two lines load but do not run (KMC1 halts on the
unknown microcode).  With 2 lines it leaves RCP1 room for its routing
database (with 16 it could not allocate it).  The RSX was SYSGENed with
V$$CTR=520: no vector from 520 on is in the system, so pdp11.ini sets the
KMC and DMP vectors (SET KDP VECTOR=160, SET DMP VECTOR=210).  Setting a
vector turns SIMH's autoconfiguration off; the other devices keep the
addresses they have at that point.

Files
-----

  pdp11.ini     v4  Ulli's pdp11.ini with the new devices (use it with the
                    regenerated image; the old image's CETAB crashes with it)
  comms.ini     v2  Ulli's comms.ini plus a commented template per new line
  ngrun.ini     v2  the old device layout (DUP LINES=3), on which NETGEN ran
                    (the old CETAB matches it)
  ngdrive.py    v6  drives NETGEN in restore mode: saved answers kept, NET
                    Section 3 (lines) answered in full from its table, NET
                    Section 4 repeated; stops on any Section 3 question no
                    rule covers
  synctest.py   v4  boots RSX and VMS, connects the VMS DMC0 to each RSX line
                    in turn: adjacency, NCP LOOP NODE VAX COUNT 10 LENGTH 100,
                    NFT directory listing of VAX::SYS$MANAGER:*.COM
  crashfind.py  v2  boots once per device group to find a line that crashes
                    RSX (used for known issue 144)

  python3 -I ngdrive.py BINDIR/pdp11 ngrun.ini netgen.log     (in a copy of
                                                  the image's directory)
  python3 -I synctest.py BINDIR RSXDISK VMS047.R81 WORKDIR [LINES] [DEBUG]

Needs pexpect (pip install --break-system-packages pexpect).

Results (2026-11-29, patch 33, integration build)
------------------------------------------------

  synctest.py v4: 12 of 12 lines PASS: DMC-0..3, DMP-0/1, DU-0/1, DUP-0/1,
  KDP-0-0/1: adjacency after 12-14 s, loop PASS, NFT PASS (19 files).

Found on the way (docs/SIMH_known_issues.md): 142 KMC11 DIB vector count
(DMP refused with two KMCs), 143 the disabled DMV sized the DMP's DIB
(DMP-1 dead), 144 KMC11 kill report without descriptor (RSX crash, IOT),
145 DU11/DUV11 receive preamble (DU loop failed, overruns).  All fixed in
patch 33.
