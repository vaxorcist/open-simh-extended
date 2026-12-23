<!-- open-simh-extended/docs/VAX6000_DEMNA_design.md  v0, 2026-12-23 (v0: start of the DEMNA work: sources, facts from EK-DEMNA-TM-001 chapters 2 and 4 so far, what is missing, the plan; nothing implemented yet) -->
# VAX 6000: the DEMNA (DEC LANcontroller 400) XMI Ethernet adapter (design, v0)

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
