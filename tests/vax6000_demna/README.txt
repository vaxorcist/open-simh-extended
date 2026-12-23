open-simh-extended/tests/vax6000_demna/README.txt  v1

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
