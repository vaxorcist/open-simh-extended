open-simh-extended/tests/vax6000_demna/README.txt  v2 (v2: six.ini and two.ini, more than one DEMNA)

DEMNA (DEC LANcontroller 400) on the vax6000, docs/VAX6000_DEMNA_design.md.
Two simulators on one host, linked by sim_ether's UDP transport (ports
47001/47002 on localhost), each with its own copy of Ulli's VMS V5.5 disk
(/tmp/v6k/kdm.dsk for the 6000, /tmp/ex/mv.dsk for the MicroVAX; paths are
workspace copies: adapt them; the 6000 also needs VMS's VMB.EXE).

    microvax3900 mv39.ini > mv39.log &
    sleep 20
    vax6000 x6000.ini > x6000.log

Results of 2026-12-23: the 6000 configures EXA0 (SYSGEN SHOW/ADAPTER "XMI -
NI adapter (DEMNA)"), starts the port (PARAM, SYSID, USTART of the unknown
user and of LAT, type 60-04); the MicroVAX lists the X6000 service,
connects with SET HOST/LAT X6000, logs in on LTA5003: and gets the
DIRECTORY output; LAT counters on both sides without errors.  (In the
recorded run the script waited for "Grand total"; mv39.ini v1 waits for
"Total of 33 files" and then logs out.)

More than one DEMNA (EX, EXB-EXF; up to six, EK-600EB-IN-002 table 3-3):

    microvax3900 mv39.ini > mv39.log &
    sleep 20
    vax6000 two.ini > two.log         (or six.ini > six.log)

two.ini: EX at node E (UDP port with no peer), EXB at node C (linked to
the MicroVAX).  six.ini: all six (nodes E, C, B, 4, 3, 2), booted from the
KDB50 because the KDM70's default node B is taken; EX linked to the
MicroVAX, EXB on a UDP port with no peer.  A UDP port with no peer makes
sim_ether print "Sockets: _eth_reader(udp): error 0" now and then; that is
the host side of the missing peer, not a DEMNA error.  VMS names the DEMNAs
EXA0, EXB0, ... in XMI node order, not by their SIMH names.

Results of 2026-12-23: two.ini: EXA0 and EXB0 online; LAT used EXA0 (SIMH
EXB); the MicroVAX logged in on LTA5004:, got the DIRECTORY output and
logged out.  six.ini: EXA0-EXF0 online; LATCP links L1 on EXE0 (SIMH EXB)
and L2 on EXF0 (SIMH EX) both On, both ports started (PARAM, SYSID,
USTART, UCHANGE, RCCNTR); the MicroVAX listed X6000, logged in on
LTA5006:, got "Total of 33 files, 3520 blocks." and logged out; LAT
counters without errors.
