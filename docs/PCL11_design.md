<!-- open-simh-extended/docs/PCL11_design.md  v4, 2026-12-28 (v4: VAX PCL found on DEC's CDs of 1989; v3: SPD of VAX PCL V2.0; v2: web search for XPDRIVER, DEC's diagnostics) -->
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
| `SHOW PCLn BUS` | units seen, and the master |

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
  3 s is gone. The secondary then becomes master (NOW MST, interrupt).
- Two masters (after a network break): the later mastership wins, else the
  lower address.
- A transmitter that ends within a message (TX INIT, time out) sends
  response A = 0 once, so that the receiver closes with TXM ERR.
- Time outs (2 s and 1.5 s) also wait for the host's clock.
- For 1 s after ATTACH there is no MASTER DOWN, for 2 s no takeover.

New in `sim_sock.c`: `sim_udp_open`, `_resolve`, `_send`, `_recv` (IPv4), since
SIMH's own datagram sockets have one fixed partner each.

## 4. Assumptions and differences

- CRC bit order: least significant bit first (the manual gives only the
  polynomial). Visible in TSCRC and RDCRC only.
- Bandwidth and the address silo's share of it are not modelled; an address
  missing in the silo gets no timeslice at all.
- SUC TXF comes with the acknowledgement of the last CRC.
- BC OFL comes once per overflow: DEC's example clears it before setting REJ.
- RD SILO does not set CHN OPN.

## 5. Tests

`tests/pcl11/pcl_test.py`: 17 tests, all PASS, on PDP-11/44 pairs, three PDP-11s,
and VAX-11/780 with PDP-11; also with 20 % lost datagrams. VMS V3.0:
SYSGEN AUTOCONFIGURE finds XPA0 and XPB0; CSRs and vectors agree.

**Not tested:** any real driver. XPDRIVER is on none of the VMS disks at hand
(V1.0, V1.5, V2.0, V3.0, V3.7, V4.7, V7.3, source CD); RSX PCL support and the
diagnostics are not at hand either. PCL between two hosts and the Windows build
are untested. On the 730, 750, 8200, 8600, 8800 and 6000 only the setup was
checked, no transfer.

## 6. DECnet-VAX

V3.0's NETACP and SYSGEN know the PCL11: line `PCL-c`, circuit `PCL-c.t`.
NCP of V3.0 accepts:

    DEFINE LINE PCL-0 STATE ON
    DEFINE CIRCUIT PCL-0.1 STATE ON TRIBUTARY 2

That TRIBUTARY is the partner's TDM address is a conclusion, not documented.
Missing: XPDRIVER.EXE, and for V3.0 a licence key.

## 7. Web search for XPDRIVER (2026-12-28)

- **Found, not yet read:** DEC's software CDs on archive.org list the product.
  VAX PCL V2.0: item vms-condist-1989-11, second disc (AG-PASMA-RE); VAX PCL
  V1.2: item vms-ad-condist-1989-07, first disc (AG-NH36B-RE). Both 594 MB. The
  kit's directory and its state on the discs are not checked. V2.0 needs VMS
  V5.0; which VMS V1.2 needs is not known.
- No loose XPDRIVER.EXE found for any VMS version.
- **It was a product of its own, not part of VMS:** "VAX-11 PCL Driver", SPD
  26.23.01 (AE-V630B-TE), kits QCS33 (730), QDS33 (750), QES33 (780, 782), with
  the "VAX-11 PCL Driver User's Guide". Source: DEC's System Software
  Information, March 1984 (AA-5074J-RK, on archive.org). SYSGEN's device table
  says "Support: No", still in V7.3.
- **SPD 26.23.04 (AE-V630E-TE, September 1989, found by Ulli): VAX PCL V2.0.**
  Provided as source code only, on 1600 bpi tape; media QA-S33AA, manual
  QA-S33AA-GZ; VMS V5.0; needs an LMF licence. Supports DECnet-VAX (all but
  down-line loading) and a nonprivileged QIO interface; compatible with the
  RSX-11M driver PCL-11M. Processors: VAX-11/730, 750, 780, 785, VAX 8600, 8650;
  VAX 8200, 8800 and 6200-6300 are named as not supported.
- **NASA report** NTRS 19850017882 (S. C. Johnson) uses the driver: device
  `_XPA0:`, IO$_SETMODE with IO$M_CTRL and IO$M_STARTUP; it cites the driver's
  guide of January 1983. Appendix B has Pascal routines for the PCL11-B.
- **DEC's PDP-11 diagnostics exist as files:** ZPLAC0.BIN (exerciser),
  ZPLBC0.BIN (stand-alone) and XPLAB0.OBJ (DEC/X11) on the RL02K XXDP+ disk
  listed at pcjs.org. Listings: bitsavers,
  pdf/dec/pdp11/microfiche/Diagnostic_Program_Listings/Listings (CZPLA, CZPLB).
  Not run yet, the disk could not be downloaded here.
