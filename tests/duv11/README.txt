open-simh-extended/tests/duv11/README.txt  v2 (2026-11-29; v2: U2 v2 for patch 33 (known issue 145); v1: patch 32)

DU11 (Unibus, device DU) and DUV11 (Qbus, device DUV) tests: PDP11/pdp11_duv.c,
BOOT DUn/DUVn (PDP11/pdp11_duv_boot.mac), and the DUP11 fixes found on the
way.  Design and facts: docs/DUV11_design.md.

  MACRO11=/path/macro11 LOADERS=/dir/with/SECDUV.SYS,TERDUV.SYS \
  ./run_tests.sh BINDIR [U1 U2 U3 V1 B1 B2 B3 B4 K1]

BINDIR has pdp11 and microvax2 (microvax3900, microvax1: V1 runs on them
too when present).  macro11: github.com/shattered/macro11 (v0.3).  LOADERS:
DEC's SECDUV.SYS and TERDUV.SYS from a DECnet-11M(-PLUS) DECKIT, [136,54]
(DEC software: never in the repository); without it B2 and B4 SKIP.
Prints PASS, FAIL or SKIP per test (about 2 minutes).

U1  registers from the console (PDP-11/73, CSR 760010): values after INIT
    (RXCSR 0, RXDBUF 377, TXCSR 200, TXDBUF reads 0), writable bits,
    receiver active following search sync in the isochronous mode that
    INIT selects, PARCSR write-only, TXDBUF load clears TX done, master
    reset, SET DUV0 NOCLEAR (DTR, RTS, SEC XMIT kept by master reset and
    BUS INIT).
U2  two DUV11 lines of one PDP-11/73 joined by TCP (u2.mac): a DDCMP
    maintenance message sent the way DEC's SECDUV does (half duplex, two
    SYN, a 226 and a 201 in the data, five extra characters, SEND off right
    after the last load) arrives on the other line: DLE first with receiver
    active, the 20 bytes, both CRCs zero, then the line fill 226 (strip
    sync off); a control message sent full duplex ends with DNA; a message
    with a bad header CRC is not sent (SHOW DUV0 STATISTICS: dropped=2,
    the bad header and the unfinished "message" begun by the 201 among the
    extra characters).  u2.mac v2 (patch 33): before the "line 1 gets nothing" check
    the second fill character of the earlier message is read and dropped;
    with the receive preamble of known issue 145 it arrives after the first
    instead of overrunning it.
U3  maintenance modes bit by bit (u3.mac): internal loop with the single
    step clock (sync on two SYN, 'A' 'B', DNA when the program stops
    loading), MAINT DATA with BREAK and RX INP, 7 bits with even and odd
    parity, isochronous with start and stop bit, system test mode with
    the 5 kHz test clock and strip sync.
V1  MicroVAX II, MicroVAX 3900, MicroVAX I: a hand-assembled VAX program
    (the VAX console cannot read I/O space) reads and writes the DUV11 at
    760010 (20000008): RXCSR, RXDBUF, TXCSR, master reset.
B1  BOOT DUV0 on a PDP-11/73: ../dmv11_boot/mopctl.py --listen
    --ignorefirst --devtype 2: Request Program 8,2,1,0 repeated after about
    5 s, three loads, the test program runs with R1 = CSR, SP = 1000.
B2  DEC's down-line load chain over the DUV11 (PDP-11/73, 1 MB) with
    mophost.py as the load host: SIMH's bootstrap gets SECDUV.SYS, which
    drives the DUV11 itself and gets TERDUV.SYS, which gets the system
    (HELLO from ../dmc_boot/hello.mac); HELLO's line.
B3  BOOT DU0 on a PDP-11/34 (DU11, Unibus), as B1.
B4  as B2 over the DU11 on a PDP-11/34 with 64 KB.
K1  DUP11 (pdp11_dup.c): W3 removed keeps DTR, RTS, SEC XMIT (known issue
    134), SET ADDRESS=17760010 accepted (135), HELP BOOT calls the DUP a
    DUP11 on a Qbus CPU (136).

mac2ini.py  assembles a test program (one absolute section) with macro11
            and writes the DEPOSIT commands that load it (u2_prog.ini,
            u3_prog.ini).
mophost.py  a MOP load host in Python that serves a secondary loader (one
            Memory Load with Transfer Address at 6, as VMS does), a
            tertiary loader and a system (Memory Loads from the task base,
            Parameter Load with Transfer Address) from RSX task images
            without header, and checks the device type of every Request
            Program.

The VMS V4.7 load host test is ../dmc_boot/vmsduv.sh (MicroVAX II DMV11 or
VAX-11/780 DMC11 to a PDP-11/73 DUV11; needs the VMS disk VMS047.R81).

Results (2026-11-29, patch 32): U1-U3, V1 (three VAXen), B1-B4, K1 PASS.
With 256 KB on the PDP-11/73, B2 stops with "Trap vector fetch abort"
(PC 125436) in TERDUV during the system load; 384 KB and more work (known
issue 130).
