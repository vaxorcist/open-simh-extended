<!-- open-simh-extended/docs/VAX6000_DEMNA_design.md  v2, 2026-12-23 (v2: up to six DEMNAs, EX and EXB-EXF (section 7); v1: facts from VMS V5.5 EXDRIVER (section 5), the simulated DEMNA (device EX, VAX/vax_demna.c, section 6), decisions, first tests with LAT; v0: start: sources, TM facts, plan) -->
# VAX 6000: the DEMNA (DEC LANcontroller 400) XMI Ethernet adapter (design, v2)

Ulli asked on 2026-12-23: "Please add the tape side to the KDM70 next,
and then start the DMNA!"  The KDM70 tape side is done (VAX6000_KDM70_
design.md section 7).  This document starts the DEMNA: what the sources
give, what is still missing, and the plan.  Nothing is implemented yet.
Facts only, in our own words; nothing from the manuals or from VMS goes
into the fork.

## 1. Sources

| Source | State |
|---|---|
| EK-DEMNA-TM-001, DEMNA Technical Manual (June 1990, 338 scanned pages; Ulli: "Beware of the bad scan quality!") | OCRed in the workspace (/tmp/dmtm/ocr/NNN.txt).  Read so far: contents, chapter 2 up to 2.6 (port overview: PDB, rings, ring release, port registers summary, port commands summary, interrupts, port states), chapter 4 start and the port register pages (XPST, XPD1/XPD2), the XDEV value.  Values are to be checked on the page images before they go into code |
| EK-DEMNA-IN-001, EK-DEMNA-UG-001 (installation and console user's guides) | text in /tmp/dm; register summary of XDEV, XBER, XFADR, XFAER, XPUD, XCOMM |
| VMS V5.5 EXDRIVER.EXE (30 KB, linked 12-OCT-1991) | extracted (/tmp/xio); a raw disassembly made (/home/claude/demna/ex.dis); not analysed yet |
| "DEC LANcontroller 400 Programmer's Guide" | named by the TM as the detailed description of the port interface; **not available** (not found on the web) |
| Digital Technical Journal vol. 3 no. 3, "Design of the DEC LANcontroller 400 Adapter" (Stockdale, Weiss) | found on the web (zx.net.nz mirror); to be read for the port design |
| ULTRIX/OSF/1 driver `xna` (DEBNI and DEMNA share one port interface) | man pages only; no source found |

## 2. Facts so far (EK-DEMNA-TM-001)

**XMI node.**  One XMI node.  XDEV type 0C03.  Node space registers:

| Offset | Register | Note |
|---|---|---|
| +00 | XDEV | type 0C03, revisions |
| +04 | XBER | XMI bus errors (as every node) |
| +08 | XFADR | failing address |
| +10 | XCOMM | communications register: interface between the host and the DEMNA's ROM-based diagnostics (console) |
| +2C | XFAER | failing address extension |
| +100 | XPD1 | port data register 1 |
| +104 | XPD2 | port data register 2 |
| +108 | XPST | port status |
| +10C | XPUD | power-up diagnostic (self-test result) |
| +110 | XPCI | port control: initialize (write) |
| +114 | XPCP | port control: poll the command ring (write) |
| +118 | XPCS | port control: shut down (write) |

**Port states (XPST <7:0>):** 0 resetting, 1 uninitialized, 2
initialized.  XPST <31:8> is a state qualifier (why), e.g. after power-up
or node reset 00000001 with the MAC address in XPD1/XPD2; after a good
port initialization 00000002; failures 0201 (self-test), 0301 (bad PDB
address), 0401 (bad PDB field, its address in XPD1), 0502 (initialized,
EEPROM invalid); after shutdown or fatal errors 0701-1001 with a PC or
ring offset in XPD1.

**XPD1/XPD2:** the driver writes the physical PDB address (<31:0> in
XPD1, <39:32> in XPD2<7:0>) before XPCI; after reset the port puts the
default MAC address there (XPD1 = bytes 0-3, XPD2<15:0> = bytes 4-5);
during operation XPD2 is the ring release counter (both sides start at
-1; the driver writes its count after processing both rings; if it
differs from the port's, the port interrupts).

**Port Data Block (PDB):** 512 bytes, 512-byte aligned, in host memory.
Layout (offsets to be checked on the page image, figure 2-3): command
ring address and entry size, receive ring address, system page table
address and length, global page table address, host interrupt data
(XMI node mask, vector <15:2>, level <1:0>), host error interrupt data
(same layout), the driver's UBUA counter address and length, potential
SBUA counter, SBUA counter, DOR counter, 32 (?) bytes for the driver, a
port error log area (128 bytes), 256 bytes reserved to the port.  The
PDB also says whether the port uses virtual or physical addresses.

**Rings:** command ring and receive ring, each 1024 bytes, 512-byte
aligned, entries processed in order and owned by one side at a time
(an own bit).  A command ring entry: own/error/chain flags, error code,
number of buffers, user index; a longword for the driver; then per
buffer segment its address and length (buffer chaining for transmits
only).  A receive ring entry: flags, error code, user index, receive
length; buffer segment 1 address and length (a second segment with
dual-segment 40-bit physical addressing).  The port polls the command
ring when XPCP is written (once per entry), and the receive ring when it
has a packet and owns no entry.

**Port commands** (in a command ring buffer): operation commands PARAM,
RCCNTR, RDCNTR, SYSID, UCHANGE, USTART, USTOP; maintenance command MAINT
with EE$INITHISTORY, EE$READEEPROM, EE$READHISTORY, EE$READIMAGE,
EE$READPARAM, EE$WRITEEEPROM, EE$WRITEIMAGE, EE$WRITEPARAM, READ$BOOT,
READ$ERROR, READ$MONITOR, READ$SNAPSHOT, READ$STATUS.  Up to 64 users
(protocol type, SAP, SNAP, multicast filters per user; an "unknown
user").  Formats: **not in the TM** (the Programmer's Guide has them).

**Interrupts:** port interrupts on a state change (uninitialized <->
initialized) and on a ring release mismatch; error interrupts when
XBER's error summary is set by a hard XMI error.  Node, vector and level
come from the PDB.

**Other:** MOP (loopback, remote console, boot), 802 TEST/XID handled by
the port; addressing modes: 30-bit and 34-bit virtual (through the
system and global page tables in the PDB), 40-bit physical, dual-segment
40-bit physical.

## 3. What is missing, and where it will come from

1. The byte layout of every port command and of the ring entry flag bits,
   error codes and user index rules: from EXDRIVER (how VMS V5.5 builds
   them and what it expects back).
2. Which addressing mode VMS uses, and what it puts into the PDB.
3. Which port commands VMS uses at all (expected: PARAM, SYSID, USTART,
   USTOP, UCHANGE, RDCNTR/RCCNTR; READ$STATUS etc. probably only for
   diagnostics), and the counters it reads.
4. XPCI/XPCP/XPCS write values, XPUD's "self-test done" bits, the node
   reset and node halt/restart timing VMS waits for (chapter 5).
5. The SCB vectors: what VMS's adapter initialization (SYSLOA1202 for
   0C03) sets up, as for the KDM70.

## 4. Plan

| Step | Work | Test |
|---|---|---|
| D1 | Read TM chapters 2.7-2.13, 4 (all registers, page images for values), 5 (reset, node halt), 8 (error blocks); the DTJ article | - |
| D2 | EXDRIVER: find the DDT entry points (controller init, unit init, start I/O, interrupt), the register accesses, the PDB setup, the command builders; SYSLOA1202 for 0C03 | notes of facts in this document |
| D3 | Device `EX` (decided later: name and node default), XMI node with the registers above, self-test, node reset/halt, port state machine, PDB and rings, the port commands VMS uses, transmit/receive through SIMH's `sim_ether` (as the DEBNA and DELQA), filters per user, counters | VMS V5.5 configures EXA0; LAT and DECnet as far as the V5.5 disk's licenses allow (case 213/phase 6: no DECnet license) |
| D4 | MOP loopback and remote console as needed; BOOT through the DEMNA (VMB device code) only if VMS's VMB has it | per item |
| D5 | Known issues, HELP, tests, patches, plan, README | - |

The VAX 6000 DEBNA (`vax_debna.c`) is the nearest existing pattern for
the Ethernet side (sim_ether, MAC address, filters).

## 5. Facts from VMS V5.5 EXDRIVER (v1)

EXDRIVER is a LAN-architecture driver (the LAN common code supplies the
frame handling).  What it does with the DEMNA:

- **Controller init:** reads XDEV (and compares the revision with 0604:
  older firmware loses a capability bit), checks XBER (STF), waits for
  XPST state 1 (uninitialized) polling with 1 ms delays, takes the
  default MAC address from XPD1 (bytes 0-3) and XPD2 <15:0> (bytes 4-5),
  allocates one page for the PDB and two pages each for the rings.
- **Node halt/restart:** XBER = NHALT (2000 0000) and at once 0, then it
  waits for XPST state 1.
- **Port init:** PDB cleared, then: byte +0 = 1E (decimal 30: 30-bit
  virtual addresses; 22 = 34 when a system flag is set), +4 command ring
  (system virtual address), word +A = 20 (command entry size 32 bytes),
  +C receive ring (system virtual), +14 SLR, +18 SBR (physical), +20 the
  global page table's system virtual address, +24 host interrupt data:
  <15:0> = ADP vector base + 40 with level 1 (IPL 15), <31:16> = the
  primary CPU's mask; +28 (error interrupts) left 0; +2C the address of
  its UBUA counter, word +32 = 8.  XPD2 = 0, XPD1 = the PDB's physical
  address, then a write of 0 to XPCI.
- **Rings:** 32 command entries of 32 bytes and 64 receive entries of 16
  bytes; byte 3 bit 7 set = owned by the host (all set at init; the
  driver clears it to give an entry to the port).  Command entry: byte 0
  user index, byte 1 number of buffer segments, byte 2 error code, byte 3
  flags (bit 5 port command, bit 4 segment addresses are PTE addresses
  with a byte offset; bit 6 error), +4 the driver's (its request block),
  segments from +8: address, word byte offset, word length.  Receive
  entry: word 0 length, byte 2 user index, byte 3 flags (bit 6 error),
  +4 buffer address (no length set by VMS), +C the driver's.
- **Poll:** a write of 0 to XPCP after each command ring entry; after
  processing both rings (receive ring first, then command ring) the
  driver writes its ring release count (starting at -1) to XPD2.
- **Interrupt:** if XPST is not state 2 the port is reset (node halt);
  else both rings are processed.
- **Port commands** (first longword of the buffer): 1 (8 bytes; data
  word C8, bytes 1, FF: taken as SYSID), 2 (40 bytes, +4 the system time,
  +14 the address to use, +30 flags: PARAM), 3 (D4 bytes, counters as
  quadwords from +C added to the driver's totals: RCCNTR, read and clear),
  7 USTART, 8 UCHANGE (42 bytes: +4 protocol type in wire order, or SAP
  AA with the SNAP protocol ID at +38, or another SAP with group SAPs at
  +3E; +7 flags: 10 802 user, 04 SNAP or class, 02 padding, 80 multicast
  list not used, 08; +E the maximum size; +10 number of multicast
  addresses, +14 up to 6 of them), 9 USTOP (4 bytes; user index in the
  ring entry).  Error codes VMS knows: 1, 5, 6, 7, 8.
- **Start-up sequence:** XPCI, interrupt with state 2 (qualifier 5 =
  EEPROM invalid: "The firmware in your DEC LANcontroller 400 needs to be
  updated"), PARAM, SYSID, USTART of user 0 (an empty filter: the unknown
  user), then the users of the LAN clients.
- **Receive length:** VMS's LAN code takes 4 bytes (the CRC) off the
  length in the receive entry (found with LAT: messages arrived 4 bytes
  short until the CRC was included).

## 6. The simulated DEMNA (v1)

Device EX, `VAX/vax_demna.c`, VAX 6000 only; XMI node E by default
(SET EX NODE=n); XDEV 060A 0C03; the registers of section 2; XPUD FFFF
0000.  Port reset at power-up, NRST and NHALT: state 1 with the MAC
address in XPD1/XPD2.  XPCI reads the PDB (30/34: system virtual
addresses through the SPT; other modes taken as physical), XPCP polls
the command ring (in a unit service), XPCS shuts down, XPD2 compares the
ring release count.  Port interrupts (XMI INTR to the CPUs and at the
level of the PDB's interrupt data, vector from it) on state changes,
after released ring entries and on a release count mismatch.  Commands
of section 5; transmit gathers the segments (PTE mode too); receive
through sim_ether with the CRC, per-user filters in software (type,
SAP/SNAP, multicast list or all multicasts), user 0 with an empty filter
as the unknown user; up to 64 frames wait for receive entries.

**Decisions (Claude, for review):** default node E; XDEV revision 060A;
XPUD value; the names of commands 1 and 3; flag 80 of USTART taken as
"all multicasts"; a transmit frame with a zero source address gets the
port's; counters returned as zero; interrupts after every batch of
released entries (VMS writes XPD2 and gets no more); maintenance
commands answered with error 1; no MOP/802 TEST handled by the port; no
error interrupts; one DEMNA (v2: up to six, section 7).

**Tests (2026-12-23):** VMS V5.5 on a 6210 (KDM70 system disk): SYSGEN
SHOW/ADAPTER "XMI - NI adapter (DEMNA)", EXA0; LAT started: port
initialization, PARAM, SYSID, USTART 0 and LAT's user (type 60-04, 3
multicasts), transmits; a MicroVAX 3900 (XQ) with the same disk (other
SCSSYSTEMID) on a UDP link (`attach ex udp:...`) sees the X6000 service
and its announcements, and SET HOST/LAT X6000 from the MicroVAX connects
through the DEMNA: login as SYSTEM on LTA5003:, DCL commands and a
DIRECTORY listing over the session (tests/vax6000_demna).  Code: vax6000
ce61faf, patch 43 v12; known issue 235.

## 7. More than one DEMNA (v2)

Ulli: "Add all allowed DEMNAs, please!".  EK-600EB-IN-002 (VAX 6000
Series Installation Guide) table 3-3 allows up to 6 DEMNAs, one XMI slot
each; EK-DEMNA-IN-001 names the slots a DEMNA may use in a VAX 6000:
1-4 and B-E.  No per-model limit is given (the 6200 manuals predate the
DEMNA), so every VAX 6000 model gets six.

- **Devices:** EX, EXB, EXC, EXD, EXE, EXF (`VAX/vax_demna.c`, one context
  per DEMNA; `ex_devs[6]` in `VAX/vax6000_syslist.c`).  Default nodes E,
  C, B, 4, 3, 2; only EX is enabled at first.
- **Rules:** SET dev NODE refuses nodes other than 1-4 and B-E; two
  DEMNAs at one node are refused at RESET/BOOT with both names ("EXB and
  EXC: both DEMNAs at XMI node C"); a node used by another module (CPU,
  memory, DWMBA, KDM70) is refused by the XMI node table as before.
- **Interrupts:** the DEMNA at the lowest XMI node with a request at the
  level is acknowledged first (as the KDM70s).
- **VMS naming:** VMS V5.5 names the DEMNAs EXA0, EXB0, ... in XMI node
  order, not by SIMH name: with EX at E and EXB at C, VMS's EXA0 is SIMH
  EXB.  LAT$STARTUP's link uses EXA0; more links with LATCP CREATE LINK
  name/DEVICE=EXn0.
- **Tests (2026-12-23):** tests/vax6000_demna two.ini (EX at E unlinked,
  EXB at C linked to the MicroVAX 3900: EXA0 and EXB0 online, LAT over
  SIMH EXB, login on LTA5004:) and six.ini (all six on a 6210 booted from
  the KDB50: EXA0-EXF0 online; LATCP links on EXE0 and EXF0 both On, both
  ports started; the MicroVAX logs in over EXF0 = SIMH EX, DIRECTORY
  "Total of 33 files", logout; counters without errors).  Console: SET
  EXB NODE=7 refused, SHOW XMI lists the DEMNA nodes, SAVE/RESTORE keeps
  nodes and Ethernet addresses.
- **Code:** vax6000 01fe0d2, integration 2b28fdc (README v24); patch 43
  v13; known issue 235.
