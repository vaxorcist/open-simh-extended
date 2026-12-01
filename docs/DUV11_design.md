<!-- open-simh-extended/docs/DUV11_design.md  v5, 2026-12-01 (v5: section 7, loopback test connector (patch 34): kept through master reset, SET CONNECTOR=H315|H325; v4: section 6, DDCMP run mode with RSX-11M-PLUS DECnet: receive preamble and character time (patch 33, known issue 145); v3: VMS V4.7 as the load host tested (section 5), HELP fix (known issue 141); v2: built and tested as patch 32: section 5; the DU11 manuals confirm 1.2; v1: design before coding: relation to DU11/DUP11/DPV11, model, reuse, boot, tests; Ulli's decisions of 2026-11-29) -->
# DUV11 and DU11 for SIMH (design)

Ulli asked (2026-11-29) for the DUV11 (Qbus single-line synchronous
interface) on the PDP-11 and the Qbus VAXen, modelled from the real
hardware, after checking how it relates to the DU11, DUP11 and DPV11, with
reuse where they are the same, and for a boot path if DEC had one.

Sources (DEC copyright: facts only, in our own words; the manuals stay out
of the fork and the project): DUV11 Line Interface Technical Manual
EK-DUV11-TM-001 (1977), DU11 User's Manual EK-DU11-OP-001 (1976, scan,
OCR) and Maintenance Manual EK-DU11-MM-001 (scan, OCR), DUP11 User's Manual
EK-DUP11-OP-002 and Maintenance Manual EK-DUP11-MM-003; DEC's DECnet-11M-PLUS
V4.0 DECKIT (BB-3567E-BC: `[136,54]SECDUV.SYS`, `TERDUV.SYS`, `SECDU.SYS`,
`TERDU.SYS`, their maps in `[136,34]`, `[131,24]DU.DAT`, `DUV.DAT`; DEC
software, Ulli only); SIMH's `pdp11_dup.c`, `pdp11_ddcmp.h`.

## 1. Facts

### 1.1 The DUV11 (manual)

- Quad module M7951, two LSI chips: a programmable synchronous receiver
  (P/SAR PR1472B) and transmitter (P/SAT PT1482B). Character oriented:
  synchronous (internal or external character sync) or isochronous (start
  and stop bit), 5-8 data bits plus optional parity. **No CRC hardware, no
  message framing**: the program sends and receives every character,
  including the sync characters and the CRCs of a protocol like DDCMP.
- Five registers in 4 words (CSR floating, factory 160010; two floating
  vectors, factory 770; receiver vector first, receiver has priority):
  - RXCSR: 15 data set change, 14 ring, 13 clear to send, 12 carrier,
    11 receiver active, 10 secondary receive data, 9 data set ready
    (all read-only), 8 strip sync, 7 RX done (r/o), 6 RX interrupt
    enable, 5 data set interrupt enable, 4 search sync, 3 secondary
    transmit, 2 request to send, 1 data terminal ready, 0 not used.
  - RXDBUF (read): 15 error (OR of 14-12), 14 overrun, 13 framing error
    (isochronous only), 12 parity error, 7-0 character (parity bit in the
    next bit for characters shorter than 8 bits).
  - PARCSR (write-only, same address): 13-12 mode (11 internal sync, 10
    external sync, 00 isochronous, 01 illegal), 11-10 word length 5-8,
    9 parity enable, 8 even parity, 7-0 sync register (also the transmit
    fill character).
  - TXCSR: 15 data not available (r/o), 14 maintenance data, 13 single
    step clock, 12-11 maintenance mode (00 normal, 01 internal loop, 10
    external loop, 11 system test), 10 receiver input (r/o), 8 master
    reset, 7 TX done (r/o), 6 TX interrupt enable, 5 DNA interrupt
    enable, 4 send, 3 half duplex, 0 break.
  - TXDBUF (write-only): 7-0 character.
- INIT / master reset: RXDBUF and TXDBUF all ones, sync register all ones,
  TX done set, everything else cleared; RXCSR 3-1 only if option switch
  SW1 ("optional clear") is ON.
- Transmitter: holding register plus shift register. TX done sets when a
  character moves into the shift register (first bit on the line), so the
  program has one character time to load the next. In synchronous mode an
  empty holding register at the end of a character sends the sync register
  as fill and sets DNA (the manual's way to detect the end of a message:
  disable TX done, enable DNA, the DNA interrupt comes after the last
  character). Clearing SEND ends transmission after the character in the
  shift register. Isochronous: no fill, the line pauses.
- Receiver: search sync enables it. Internal sync: two contiguous sync
  characters (one with SW4) give receiver active and character framing;
  the bit stream must stay continuous or sync is lost. External sync:
  framing at once. Strip sync: an error-free sync character sets no RX
  done (but stays in RXDBUF). Overrun when RX done is still set.
- Half duplex: while SEND is set the receiver gets no clock.
- Maintenance: internal and external loop are clocked by the program, a
  bit per single step clock pulse (transmitter shifts on the positive
  edge, receiver samples on the negative edge); the receiver input is the
  transmitter output ORed with maintenance data (break forces the
  transmitter output to space), visible in RX INP. External loop takes the
  clock and data through the H315A modem test connector. System test: the
  board's 5 kHz test clock (switch SW7), transmitter output into the
  receiver.

### 1.2 Relation to DU11, DUP11, DPV11

| | DU11 | DUV11 | DUP11 | DPV11 |
|---|---|---|---|---|
| Bus | Unibus (M7822) | Qbus (M7951) | Unibus | Qbus |
| Kind | character sync/isochronous | same | bit oriented (DDCMP via DEC mode, HDLC/SDLC) | bit oriented |
| CRC | software | software | board (CRC-16/CCITT), can be inhibited | board |
| Framing | software | software | TSOM/TEOM | TSOM/TEOM |
| SIMH | none | none | `pdp11_dup.c` (DUP) | `pdp11_dup.c` (DPV) |

- **DU11 = DUV11 for the program.** The DU11 manuals give the same five
  registers bit for bit, the same reset values, modes and maintenance
  modes. DEC's software agrees: DECnet's `DU.DAT` and `DUV.DAT` use the
  same driver entries, and `SECDU.SYS`/`TERDU.SYS` are byte-identical to
  `SECDUV.SYS`/`TERDUV.SYS`. Differences are physical only: Unibus, BR5
  by a priority plug (DUV11: Qbus), jumpers (W2 one sync character, W4
  optional clear, normally installed, W5/W6 secondary channel) where the
  DUV11 has switch pack E55.
- **DUP11/DPV11 differ in the essentials:** board CRC, start/end of
  message bits, a different PARCSR, RXDBUF status and TXCSR. Only the
  RXCSR is nearly the same (bit 4 is receiver enable on the DUP11, search
  sync on the DUV11). Making the DUV11 a third personality of
  `pdp11_dup.c` would not fit: the DUP and DPV share one set of units
  (only one can be enabled), so a DPV11 and a DUV11 could not be on one
  Qbus, and the character engine (fill, DNA, sync search, parity, bit-level
  maintenance) has nothing in common with the DUP's.

### 1.3 DEC's DUV11 loaders (SECDUV.SYS, our reading)

- Secondary loader linked at 0, position independent, 254 words; module
  DUVDRV V03.01 (the same in TERDUV.SYS, linked at 2000). It expects
  **R1 = CSR** and the line set up by the primary loader.
- MOP Request Program with **device type 2** (the DU11's; the DUV11 has no
  own number), format 1, program type 1 (tertiary).
- Send: RXCSR = DTR + RTS, waits for DSR then CTS; TXCSR SEND + half
  duplex; writes two SYN, the DDCMP maintenance header (DLE, count with
  QSYNC and SELECT, 0, 0, address 1) with its CRC, the MOP message with
  its CRC (CRC-16 computed in software) and five characters more (whatever
  follows in memory) with byte writes to TXDBUF, polling TX done; then
  clears SEND at once, loads PARCSR 036226 (internal sync, 8 bits, no
  parity, sync 226), reads RXDBUF twice and drops RTS.
- Receive: RXCSR = strip sync + search sync + DTR, then polls RX done;
  after the first character it clears strip sync (a 226 inside the message
  must not be lost); reads 8 header bytes, checks the CRC and DLE, the
  count, count + 2 bytes and the CRC. It never clears search sync: the
  half-duplex transmission (no receiver clock) is what makes the receiver
  hunt for sync again before the next answer.

## 2. Plan

### 2.1 New file `PDP11/pdp11_duv.c`

- Devices **DU** (Unibus, DEV_UBUS) and **DUV** (Qbus, DEV_QBUS) sharing one
  set of units, as DUP/DPV; one of them is usable depending on the bus.
  Disabled by default, floating CSR and vectors in the DU11/DUV11 rank of
  the floating table (8 bytes, 2 vectors). Up to 8 lines (`SET DUV LINES=n`).
- Interrupts: PDP-11 BR4 bits (BR5 has no free bit; the DU11's BR5 is
  noted as a difference, see 4.); Qbus VAXen: the Qbus level as the DPV.
- Simulators: `pdp11` (DU and DUV), `microvax2`/`rtvax1000` (VAX630),
  `microvax3900` (VAX), `microvax1` (VAX610): DUV.
- **Wire:** whole DDCMP messages without sync characters over TCP (tmxr
  packets, `pdp11_ddcmp.h`), the framing of SIMH's DMC/DMR/DMP/DMV and DUP,
  so a DUV11 talks to any of them.
- **Transmit (normal mode):** holding and shift register with character
  times (`SET DUVn SPEED=bps`, else a fixed short character time); TX
  done, fill, DNA as in 1.1. The characters leaving the shift register go
  to a DDCMP framer: sync and fill characters before a message are
  skipped, a message starts with SOH, ENQ or DLE and ends after 8 bytes
  (ENQ) or 8 + count + 2 bytes; then it is sent. Anything after the end
  (pad, fill, DEC's five extra characters) is dropped. A message whose
  header CRC is wrong is not sent (the peer's receiver would drop it; on
  TCP a wrong count would break the framing of everything after it); an
  unfinished message when SEND drops or the board resets is dropped.
  Both are counted and traced.
- **Receive (normal mode):** a message is taken from the line when the
  receiver is enabled (search sync, and not half duplex with SEND) and
  idle. In internal sync mode it is preceded by 8 sync characters
  (since patch 33; before, they were implied), in which the receiver hunts
  (receiver active after two in a row, one with ONESYNC); its bytes and two trailing
  sync characters (fill) are delivered one per character time with strip
  sync, overrun, parity (5-7 bits) as on the board; then the line is idle
  and an internal-sync receiver hunts again. External sync and
  isochronous: receiver active follows search sync, framing at once.
  Messages that arrive while the receiver is disabled wait in the line.
- **Modem:** DTR, RTS to the line; DSR, CTS, carrier, ring from it (SIMH's
  rules: DSR with DTR, CTS with RTS); data set change on a transition;
  secondary channel not connected (SEC RCV 0).
- **Maintenance (Ulli: bit level, as the manual):** internal and external
  loop with a bit-serial transmitter and receiver clocked by the single
  step clock bit; receiver input = transmitter output (space with break)
  OR maintenance data, shown in RX INP; sync search, framing, parity,
  start/stop bits, fill and DNA at the bit level. External loop: as if the
  H315A test connector were installed. System test: the same engine
  clocked by the 5 kHz test clock (if SW7 is on). No data goes to the line
  in the maintenance modes.
- **Options:** `SET DUVn CLEAR|NOCLEAR` (SW1 / DU11 W4, default ON, Ulli),
  `ONESYNC|TWOSYNC` (SW4 / W2; affects the bit-level sync search),
  `SYSCLOCK|NOSYSCLOCK` (SW7, default ON), `SPEED`, `CORRUPTION`, `PEER`
  via ATTACH as the DUP (`ATTACH DUV0 port,connect=host:port`).
- `SET DUV DEBUG=REG;INT;PKT;XMT;RCV;MDM;CON;TRC;DATA;BIT`.
- HELP DUV / HELP DU with Configuration, Attach, Booting, Maintenance.

### 2.2 Reuse (DRY)

- `pdp11_ddcmp.h`: CRC-16, packet put/get, packet trace, corruption troll
  (unchanged), plus a new `ddcmp_frame_size()` (bytes of a complete
  message from its header, or 0 while incomplete) used by the DUV11 framer
  **and** by the DUP11's CRC-inhibit path (known issue 124 code), which
  does the same today by hand.
- Bootstrap: the MOP part of `pdp11_dup_boot.mac` moves into
  `PDP11/pdp11_mop_boot.mac`, included by the DUP and the new DUV
  bootstrap (`.INCLUDE`); the DUP bootstrap's generated
  `pdp11_dup_boot.h` must stay identical (check). `mkdmcboot.py` gets the
  option DUV.
- tmxr connection handling, SPEED and CORRUPTION follow `pdp11_dup.c`
  (per-device arrays there, so a copy in the DUV's own style, not shared).

### 2.3 Booting

The DU11/DUV11 has no boot logic (no processor, no ROM); DEC down-line
loaded systems over it with a primary loader in the host, then SECDUV.SYS
and TERDUV.SYS. As for the DUP11 (patch 28): `BOOT DUVn` (and `BOOT DUn`)
on the PDP-11 copies a MOP bootstrap written for SIMH
(`PDP11/pdp11_duv_boot.mac`) to the 8 KB below 160000 (or the end of
memory) and starts it: master reset, PARCSR 036226, DTR, RTS; DDCMP
maintenance framing and both CRCs in software (as SECDUV); Request
Program with device type 2 and the program type of `SET DUVn PROGRAM`
(default SECONDARY); stores the loads and starts the program with R1 =
CSR, SP 1000, the line left as SECDUV expects. VAX: no BOOT (no VAX boots
over a DUV11).

## 3. Tests (`tests/duv11/`)

| Test | What |
|---|---|
| U1 | registers after INIT and master reset, read-only and write-only bits, CLEAR/NOCLEAR (PDP-11/73 program) |
| U2 | two DUV11 lines joined by TCP: a DDCMP maintenance message sent the SECDUV way arrives with strip sync, receiver active; DNA at the end; extra characters after the message dropped |
| U3 | internal loop, bit by bit: sync search with two SYN, a character, RX INP, MAINT DATA with BREAK, parity; system test mode |
| B1 | BOOT DUV0 with `mopctl.py --listen --devtype 2` (test program, PROGRAM=SECONDARY), PDP-11/73 |
| B2 | DEC's chain with a Python load host serving SECDUV.SYS, TERDUV.SYS and a test system (new `mopctl.py --files`) |
| B3 | VMS V4.7 on a MicroVAX II (DMV11) as the load host of a PDP-11/73 DUV11: SECDUV, TERDUV, HELLO (needs VMS047.R81, Ulli uploads it) |
| B4 | BOOT DU0 on an 11/34 (DU11, Unibus), as B1 |
| R | regressions: `tests/dmv11_boot` (D1-D3 for the shared MOP part), builds of pdp11, microvax2, microvax3900, microvax1 |

Not possible here: DDCMP run mode with RSX DECnet over a DU line (no RSX
DECnet system); DEC's DUV11 diagnostics (not available).

## 4. Decisions

| Point | Decision |
|---|---|
| DU11 too | **Yes** (Ulli): device DU on Unibus PDP-11s, same model; DU11 manuals uploaded by Ulli the same day |
| Maintenance modes | **Bit level** as the manual (Ulli) |
| SW1 / W4 optional clear default | **ON** (Ulli): INIT clears DTR, RTS, SEC XMIT |
| Test material | Ulli uploads VMS047.R81 for B3 |
| DU11 interrupt level | BR4 like the DUV11 (SIMH's BR5 has no free request bit); the DU11's BR5 differs only in priority |
| Unibus VAXen | no DU (not asked; VMS has no DU11 driver) |

## 5. Built and tested (patch 32, 2026-11-29)

Branch `duv11` (on `listen-reuse`), patch `patches/opensimh_32_duv11_v1.patch`
(one commit), in `integration`.

**Built as planned (section 2), with these details settled while testing:**

- **SEND off** keeps the holding register's character (TX done stays
  clear); it goes out when SEND is set again (first version: dropped, which
  left TX done clear for good: a program that waits for TX done before its
  first load hung).  DEC's SNDDRV overwrites it with its first SYN.
- **Read strobes:** reading RXCSR clears data set change, RXDBUF clears RX
  done and the error bits, TXCSR clears DNA, also in a read-modify-write
  instruction (BIS/BIC), as on the board; the console reads without them.
  A program that polls DNA must read TXCSR once and test the copy (U3).
- **Line input** is taken only while DTR is on (as the DUP).
- **Interrupts:** a request when flag and enable become true together,
  withdrawn when the condition goes away, taken by the acknowledge.
- **PDP-11 interrupt level BR4** for the DU11 too (SIMH's BR5 request word is
  full); the DU11's real level is BR5 (priority plug).
- **SET ADDRESS** on 8-byte boundaries (the DU11/DUV11 decode address bits
  12-3; the factory address 760010 was refused with the DUP's modulus 020,
  known issue 135 for the DUP).
- **The MOP part** of the bootstraps is `PDP11/pdp11_mop_boot.mac`, included
  four times (MOPPRT 0-3) by `pdp11_dup_boot.mac` and `pdp11_duv_boot.mac`;
  `pdp11_dup_boot.h` generated from the split source is byte for byte the
  old one.  macro11 v0.3 takes `.INCLUDE <file>` (not DEC's `/file/`).
- **SECDU = SECDUV:** `BOOT DUn` and `BOOT DUVn` ask with device type 2 and
  leave PARCSR 036226, DTR and RTS on, R1 = CSR, as DEC's loaders expect.

**Tests (`tests/duv11/`, README there):** U1 registers, U2 two lines over TCP
with SECDUV-style framing, U3 maintenance modes bit by bit, V1 MicroVAX II,
3900 and I, B1 BOOT DUV0 (mopctl.py), B2 DEC's SECDUV, TERDUV and a system
over the DUV11 (mophost.py, PDP-11/73 1 MB), B3 BOOT DU0 (11/34), B4 DEC's
chain over the DU11 (11/34, 64 KB), K1 DUP fixes: all PASS.  Regression:
`tests/dmv11_boot` T1-T6, P1-P4, R1-R5, R8-R10, D1-D3 PASS (R6, R7 SKIP: no
ROM image).  Builds: pdp11, microvax2, microvax3900, microvax1 without
warnings (-Werror).

**Found:** DEC's TERDUV stops a PDP-11/73 with 256 KB ("Trap vector fetch
abort", KIPAR0 010701, i.e. mapped above the end of memory) during the
system load; 384 KB and more work, a PDP-11/34 with 64 KB works: the same
picture as TERDUP on an 11/84 with 64 KB (known issue 130, unsettled).
DUP11: known issues 134-138 (fixed).

**VMS V4.7 as the load host (B3, `tests/dmc_boot/vmsduv.sh` v2, VMS047.R81,
2026-11-29):** a PDP-11/73 (1 MB) boots with `BOOT DUV0` over its DUV11; VMS
node PDPDUV 1.23, SERVICE DEVICE DU, loads it over the line:

| VAX side | PROGRAM | Result |
|---|---|---|
| MicroVAX II, DMV11 (circuit DMP-0, DDCMP POINT) | SECONDARY: SECDUV, TERDUV, HELLO | PASS |
| MicroVAX II, DMV11 | SYSTEM: HELLO directly | PASS |
| VAX-11/780, DMC11 (circuit DMC-0) | SECONDARY | PASS; VMS's events: Load Successful for SECDUV.SYS (secondary), TERDUV.SYS (tertiary), DUVLOAD.TSK (operating system), then the circuit Maintenance → Running |

vmsduv.sh v1 had two script faults (no simulator bug): the copy of a
read-only upload stayed read-only, and the MicroVAX II was started with
`BOOT RQ0` ("Invalid argument"; the KA630 boots through its console ROM,
`B DUA0`).  v2 fixes both.  The `tests/duv11` suite was run again after
the HELP fix: U1-U3, V1, B1-B4, K1 PASS.

**HELP:** `HELP DU` on a Qbus PDP-11 described the DUV11 (the text followed
the CPU's bus); fixed in patch 32 v2 (known issue 141).

**Not tested (no material here):** DEC's DUV11 diagnostics.  DDCMP run
mode with RSX DECnet: section 6.

## 6. DDCMP run mode with RSX-11M-PLUS DECnet (patch 33, 2026-11-29)

Ulli's RSX-11M-PLUS V4.6 (PDP-11/94, DECnet-RSX router) was regenerated
with DU-0 and DU-1 among all SIMH sync lines (`tests/rsx_decnet/`) and
tested against VMS V4.7 on a VAX-11/780 DMC11.  The first run: adjacency
up on both DU lines, `LOOP NODE` failed, DDCMP NAKs with reason 9
(receive overrun).

**Why (RSX's DU driver, seen in DEBUG=RCV;XMT;PKT):** after every received
message it turns search sync off and on again to resynchronize.  Patch 32
went "receiver active" at once for the next message (its sync characters
were implied) and delivered its first byte right after the previous one's
two fill characters, so with messages back to back (ACK, ACK, data) the
driver's resync cut the second one.  And at `SPEED=0` the fixed character
time of 400 instructions was too short for the driver's interrupt path.

**Change (patch 33, `pdp11_duv.c`):**

- A message received in internal sync mode is preceded by `DUV_LEADSYN`
  (8) sync characters, as a DDCMP sender sends them.  The receiver hunts in
  them as on the board: two contiguous sync characters (one with
  `ONESYNC`) give receiver active; with strip sync they are not delivered.
- If search sync goes off while the preamble is still running, the message
  is kept and found again when search sync comes on (`duv_rx_start`
  resumes it): the driver's resync no longer loses it.
- `DUV_WAIT` (character time at `SPEED=0`) 1000 instructions; HELP DU/DUV
  Speed says so.

**Results:** DU-0 and DU-1: adjacency, `LOOP NODE VAX COUNT 10 LENGTH 100`
and an NFT directory listing from VMS PASS, no overruns; all 12 RSX lines
PASS (`tests/rsx_decnet/README.txt`).  `tests/duv11`: U2 v2 reads the
second fill character of its earlier message before checking that nothing
else arrives (with the preamble it arrives after the first one, where v1
relied on it overrunning the first); U1-U3, V1, B1-B4, K1 PASS.

## 7. Loopback test connector (patch 34, 2026-12-01)

`ATTACH DUn LOOPBACK` (or DUVn) was cleared by the first master reset
(known issue 147): the reset and the maintenance modes used the same
loopback flag of the line.  Since patch 34 the multiplexer library keeps the
attach option (the connector) apart from the device's own loop, so the
connector stays until DETACH.

The modem leads of a line with a connector follow DEC's test connectors
(DECnet-RSX Network Management Concepts and Procedures AA-EB28B-TC):

| Connector | DEC names it for | DTR loops to | RTS loops to | SEC XMIT loops to |
|---|---|---|---|---|
| H315 (figure 4-12) | DU11, DQ11, DL11-E | carrier, CTS | ring (busy) | DSR, SEC RCV |
| H325 (figure 4-13, table 4-1) | DUV11, DUP11, DZ11, DMC11, DHU11 | DSR, ring | CTS, carrier | SEC RCV |
| H315A (DUV11 TM, external loop mode) | DUV11 | carrier, CTS | ring | DSR, SEC RCV |

`SET DUn CONNECTOR=H315|H325|DEFAULT` chooses it (DEFAULT: the DU11's H315,
the DUV11's H325); the external loop maintenance mode always has the H315A.
RSX-11M-PLUS DECnet's DU driver waits for DSR and never sets SEC XMIT, so
with the H315 its `LOOP CIRCUIT` gets no answer; with the H325 DU-0 and DU-1
PASS (`tests/rsx_decnet/loopconn.py` v6).  `tests/loopback` L2 checks the
leads of both connectors and the master reset.
