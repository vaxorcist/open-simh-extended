open-simh-extended/tests/pcl11/README.txt  v4, 2026-12-29

PCL11-B (branch pcl11, patch 52).  No operating system, no DEC software:

    python3 pcl_test.py <path>/BIN/pdp11            all tests, about a minute
    python3 pcl_test.py <path>/BIN/pdp11 reject vax  some of them

Each test starts one to three simulators with small programs, assembled by
the script, on one TDM bus (UDP ports from 21000 up, this host only).  The
test vax also needs BIN/vax780.  Expected: 18 times PASS.

exerciser follows the listing of DEC/X11 module CXPLAB0 (AC-F084B-MC);
single_word, reject and truncate the programs in the option description
(YC-A20TC-00, 3.4).  Also run on 2026-12-28 with 20 % of the datagrams
dropped at random (a changed sim_udp_send, not in the repository).

xxdp_pcl.py runs DEC's own programs from an XXDP+ RL02 disk (not here):

    python3 xxdp_pcl.py <path>/BIN/pdp11 xxdp.rl02 alone     stand-alone tests
    python3 xxdp_pcl.py <path>/BIN/pdp11 xxdp.rl02 net 2     exerciser, 2 machines

XPBUILD.COM builds DEC's VAX PCL V1.2 on VMS V3.x from the kit XP012.A (not
here; see docs/PCL11_design.md, section 7).
