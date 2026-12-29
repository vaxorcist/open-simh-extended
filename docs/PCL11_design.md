<!-- open-simh-extended/docs/PCL11_design.md  v11, 2026-12-29 (v11: SET PCL SPEED; v10: DECnet with three nodes on one bus, return of the old master; v9: DECnet over two PCL11s, PCL11_Guide.docx; v8: IVP hangs with a wrong vector; v7: driver installed and tested on V4.7, table of versions; v6: DEC's driver VAX PCL V1.2 and DECnet work; v5: DEC's diagnostics pass, CRC and other corrections, CD claim corrected; v4: product lists of DEC's CDs of 1989; v3: SPD of VAX PCL V2.0; v2: web search for XPDRIVER, DEC's diagnostics) -->
# PCL11-B: design and state

`PDP11/pdp11_pcl.c`, device `PCL`, branch `pcl11`, patch 52. PDP-11 (Unibus),
VAX-11/730, 750, 780, VAX 8200, 8600, 8800 and 6000. Off by default.

## 1. Sources

- PCL11-B option description YC-A20TC-00 (registers, protocol, examples)
- PCL11 general introduction YC-A20TC-01, RSX-11M PCL support manual YC-T012C-Z0
- DEC/X11 module CXPLAB0, listing AC-F084B-MC
- VMS V3: error log formatter (bit names), SYSGEN and NETACP device tables

## 2. Use

Up to 4 units per computer (`SET PCL LINES=n`), DEC's fixed addresses 764200,
764240, 764300, 764340; floating vectors, two per unit, aligned to 10 (octal).

| Command | Meaning |
|---|---|
| `SET PCLn ADDRESS=a` | TDM bus address, 1-31 decimal (DEC's manuals: 1-37 octal) |
| `SET PCLn MASTER`, `SECONDARY`, `NEUTRAL` | the unit's master switch |
| `ATTACH PCLn base` | the bus: the unit with address a uses UDP port base+a |
| `SET PCLn PEER=a;host{:port}` | unit a is on another host; before ATTACH |
| `SET PCL SPEED=n` | bus speed in KB/s when a unit here is master, 0 = not limited |
| `SHOW PCLn BUS` | units seen, the master and the speed |

Two buses between two VAXes: PCL0 of both with `ATTACH PCL0 5000`, PCL1 of both
with `ATTACH PCL1 5100`; on each bus one MASTER, one SECONDARY.

A unit can send to its own receiver without ATTACH. Without a PEER the port is
open for this host only. Datagrams are accepted only from the expected address
and port; they are neither encrypted nor signed: trusted networks only. The
PEER settings are not kept by SAVE.

## 3. How the TDM bus is simulated

- One request carries up to 67 timeslices (words, block CRC after 200 octal
  words, last CRC); the response says how many were acknowledged, and response
  B, Reject and Truncate. One request at a time, repeated after 50 ms;
  sequence numbers make a repetition harmless.
- HELLO every 0.5 s to all addresses, with the master's state; a unit silent for
  3 s is gone. The secondary then becomes master (NOW MST, interrupt). The old
  master, when it comes back, does not take the role back (tested).
- Two masters (after a network break): the later mastership wins, else the
  lower address.
- A transmitter that ends within a message (TX INIT, time out) sends
  response A = 0 once, so that the receiver closes with TXM ERR.
- Time outs (2 s and 1.5 s) also wait for the host's clock.
- For 1 s after ATTACH there is no MASTER DOWN, for 2 s no takeover.

New in `sim_sock.c`: `sim_udp_open`, `_resolve`, `_send`, `_recv` (IPv4), since
SIMH's own datagram sockets have one fixed partner each.

## 4. Details taken from DEC's diagnostics, and differences

- **CRC:** polynomial 1+X+X^8+X^15 (manual, page 44). In the 16 bit register:
  16 steps with X^16+X^9+X^2+X, most significant bit first, then the word is
  added. Derived from the 64 pairs in CZPLBC0 (errors 121, 262); no other
  polynomial fits.
- After 200 (octal) words the receiver's DTI RDY and the transmitter's DTO RDY
  go off until the CRC character.
- Only a word opens the receiver's channel. A null cycle before that gets no
  answer; a full silo answers with a null cycle, which the transmitter
  reports as TXM ERR.
- Taking a word out of the transmitter's silo with RD SILO opens its channel.
- Without AUT ADR the master's address silo circulates: AOP RDY goes on and off.
- REJ with the channel open and RCV DAT set empties the silo at once; REJ COM
  clears REJ. BC OFL comes once per overflow.

**Speed** (option description, table 1.1). SET PCL SPEED is the clock of the master;
its HELLO carries the speed and each unit's share. Counter: 1/highest address
present (at least 2); address silo: the unit's part of the list. Words, CRC
characters and null cycles use one timeslice each. At most 10 ms of timeslices
per request; within a message up to 5 ms lost on the way are made up for. The
instruction rate is measured against the host's clock twice a second: SIMH's
own estimate was 18 % too high on a slow host (catch-up clock ticks).

Differences: without SET PCL SPEED no limit (an address missing in the silo gets
no timeslice at all); the highest address is that of the units present, not a
switch; SUC TXF comes with the acknowledgement of the last CRC.

## 5. Tests

**DEC's diagnostics** from an XXDP+ RL02 disk (Ulli), `tests/pcl11/xxdp_pcl.py`:

| Program | Result |
|---|---|
| CZPLBC0, stand-alone: transmitter, receiver, loop | all pass repeatedly, no error |
| CZPLAC0, exerciser, 2 simulators, 60 s | 1786 connections, "NO ERRORS TO REPORT" |
| CZPLAC0, exerciser, 3 simulators, 40 s | 2001 connections, "NO ERRORS TO REPORT" |

They measure time by counting instructions: use `SET THROTTLE 500/1`. Switch 09
(`DEPOSIT SR 1000`) skips the transmitter test's scope loop.

**Own tests**, `tests/pcl11/pcl_test.py`: 18, all PASS, on PDP-11/44 pairs,
three PDP-11s, and VAX-11/780 with PDP-11. The first version also with 20 %
lost datagrams. VMS V3.0: SYSGEN AUTOCONFIGURE finds XPA0 and XPB0.

**DEC's driver** (VAX PCL V1.2, section 7) on `vax780`, own transmitter to own
receiver, DEC's XPTEST for one minute: VMS V3.7 253 MB, V3.0 208 MB, V4.7 241 MB, no error.
With SPEED=1000 492 KB/s, with 400 198 KB/s (expected 500 and 200); the test
`speed` has eight more combinations, all within 10 %.

**DECnet** between two `vax780` with VMS V3.7 (key V3.1): section 6.

**Not tested:** DECnet over PCL on VMS V4; the driver V2.0 on VMS V5 and later; PCL between two hosts; the Windows
build. On the 730, 750, 8200, 8600, 8800 and 6000 only the setup was checked.

## 6. DECnet-VAX over the PCL11 [works, VMS V3.7]

Line `PCL-c`, circuit `PCL-c.t`; TRIBUTARY is the partner's TDM address:

    DEFINE LINE PCL-0 STATE ON
    DEFINE CIRCUIT PCL-0.2 STATE ON TRIBUTARY 2      (on the partner: PCL-0.1, 1)

Tested with one PCL11 per node: circuit on, nodes reachable, NCP.EXE copied
there and back identical, LOOP NODE 50 x 500, SET HOST; no inbound or outbound
PCL errors. With two PCL11s per node (lines PCL-0 and PCL-1) both circuits come up,
DECnet uses one of them, and the other takes over after SET CIRCUIT ... STATE OFF.
Three nodes on one bus, one line and two circuits each: copies in all directions
identical, three LOOP NODE at the same time, no PCL errors; after the master was
switched off the secondary took over and the other two went on.
User guide: `docs/PCL11_Guide.docx`.
A licence key is needed as for every line (V3.1 key: VMS V3.4 or later).

## 7. DEC's driver XPDRIVER

- Product VAX PCL (first "VAX-11 PCL Driver"), SPD 26.23. The kits are called XP,
  after the device: `[XP012.KIT]XP012.A` (V1.2, with the complete MACRO source)
  on CD AG-NH36B-RE, archive.org item vms-ad-condist-1989-07, and
  `[XP020.KIT]XP020.A` (V2.0, object files only, VMS V5) on CD AG-PASMA-RE, item
  vms-condist-1989-11. Extracted by Ulli. DEC's code is not in this repository.

| VMS | Driver | State |
|---|---|---|
| V3.0, V3.7 | V1.2, one file for both (built with XPBUILD.COM) | tested |
| V3.1 - V3.6 | the same file | expected, not tested |
| V4.7 | V1.2, installed with VMSINSTAL, DEC's IVP passes | tested |
| V4.0 - V4.6 | V1.2, installed with VMSINSTAL on that version | per DEC, not tested |
| V5.0 and later | V2.0, needs the LMF licence PCL | per DEC, not tested |

- The file built on V3 must not be used on V4: the system addresses differ
  (EXE$FORK 80008CC8 in V3.7, 8000A048 in V4.7). DEC: V2.0 does not run before V5.0.
- VMSINSTAL asks for the interrupt vector (default 360): take the first one from
  `SHOW PCL` (hexadecimal there; E0 is 340 octal). AUTOCONFIGURE finds it itself.
  **With a wrong vector the IVP hangs** after its last question, without
  "Network connect complete" (Ulli, 29-Dec; reproduced). The files are in place by
  then: reboot, AUTOCONFIGURE loads the driver with the right vector, and
  XPTEST passes. SYSGEN `SHOW/CONFIGURATION` shows the vector in octal. Do not call
  the XPSTARTUP.COM with the wrong vector.
- **On VMS V3 the kit's KITINSTAL.COM does not run**, although it asks for V3.2 or
  later: the file type RELEASE_NOTES is too long, F$ELEMENT and the linker
  option IDENT= do not exist. `tests/pcl11/XPBUILD.COM` builds it instead.
- **One XPDRIVER.EXE for V3.0 to V3.7:** SYS.STB of V3.0 and V3.7 is identical, and
  so are all 29 system addresses the driver uses; the updates are patches.
  The V3.7 build ran on V3.0. V3.1 to V3.6 not tried (no disks). XPTEST.EXE
  must be linked on each version (run-time library).
- XPTEST needs MAXBUF 2100 or more and BYTLM 25000, ASTLM 25, BIOLM 25 (with
  512-byte buffers and 4 receive buffers the defaults of V3.0 were enough).
- AUTOCONFIGURE ALL loads the driver by itself: XPA0, XPB0, ...
- NASA report NTRS 19850017882 (S. C. Johnson) shows how to use it by QIO.
