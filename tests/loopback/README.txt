open-simh-extended/tests/loopback/README.txt  v1 (2026-12-01, patch 34)

Loopback test connectors and the boards' maintenance loops
==========================================================

Patch 34 (branch loopback, known issues 146-151): ATTACH <unit> LOOPBACK
is a loopback test connector that stays until DETACH, also while the
device switches its own maintenance loop; it loops the modem leads as
DEC's H325 (DU11: H315, SET DUn CONNECTOR=); the sync devices need no PEER
or port for it; the DZ11, DL11 lines, DH11 and DHU11/DHV11 have their
maintenance modes.

  ./run_tests.sh BINDIR        needs BINDIR/pdp11 and BINDIR/vax780;
                               L5 needs pexpect; output in /tmp/loopback_tests

  L1  l1_dz.ini      DZ11 CSR MAINT: a character comes back in the silo of
                     its line, cut to 5 bits with a 5-bit LPR; MAINT off:
                     nothing; CLR clears MAINT; a line with the connector
                     (ATTACH -m DZ Line=0,Loopback) shows carrier and ring
                     with DTR, nothing without
  L2  l2_du.ini      DU11 with the connector: H315 leads (DTR -> carrier,
                     CTS; RTS -> ring; SEC XMIT -> DSR, SEC RCV); a master
                     reset clears DTR/RTS/SEC XMIT and keeps the connector;
                     SET DU0 CONNECTOR=H325 (DTR -> DSR, ring; RTS -> CTS,
                     carrier)
  L3  l3_dl.ini      DL11 line: transmitter status bit 2 sends the character
                     to the line's own receiver; a second unread one gives
                     overrun; without the bit nothing comes back
  L4  l4_dh.ini      DH11 SCR bit 9: a DMA character on line 0 becomes the
                     next received character (a program writes the
                     registers: known issue 152)
  L5  l5_vh.py       DHU11 line 0 with a TCP client: automatic echo (client
                     gets the character back, FIFO has it), remote loopback
                     (echo, not in the FIFO), local loopback (line input
                     ignored), normal
  L6  l6_attach.ini  ATTACH ... LOOPBACK without PEER/port on DMC11, DMR11,
                     DMP11, DUP11, DU11 and a DZ line; SHOW; DETACH
  L7  l7_dmf.ini     ATTACH DMF-SYNC LOOPBACK on the VAX-11/780

DECnet's own connector test (NCP LOOP CIRCUIT) on every RSX sync line is
tests/rsx_decnet/loopconn.py.

Results 2026-12-01 (patch 34): L1-L7 PASS.
