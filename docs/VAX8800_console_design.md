<!-- open-simh-extended/docs/VAX8800_console_design.md  v2, 2026-12-18 (v2: secondary start: the entry is RPB+100, not the RPB restart address (known issue 208); v1: phase 1 of docs/VAX8800_plan.md: the console protocol between the VAX 8800 family CPUs and their PRO-380 console, as found in DEC's code and NetBSD) -->
# VAX 8800 family: console protocol (phase 1, v1)

How the software running on a VAX 8500/8550/8700/8800 CPU talks to the console (PRO-380 with P/OS, the "CSM" console support module behind each CPU's console interface). The simulator `vax8800` has to play the console's side of it. Nothing here is implemented yet.

## 1. Sources and how far they go

| Source | What it showed | Status |
|---|---|---|
| VMS V4.7 `SYSLOA8NN.EXE;3` (Ulli's VMS047_1 disk) | console terminal port, RXDB interrupt dispatch by ID, TOY read/write, comm channel routine, ID 8 message dispatch | disassembled in parts with SIMH's `EXAMINE -m` (`/home/claude/tools8800/vaxdis.sh`); entry points located through the SYSLOA vector list and SYS.STB (`loavec.py`, `stbsyms.py`) |
| VMS V5.5 `SYSLOA8NN.EXE` (Ulli's VMS055 disk, confidential: facts only) | same design as V4.7, plus the dispatch table filled at initialisation (one handler per ID), GET CONFIGURATION at start-up, clear warm start, START/CPU code 5 | disassembled in parts |
| Console VMB.EXE on BL-FI48H (DEC's console boot program for the family) | the console block storage protocol (boot device type 40: CSA1/CSA2/CSA3), fully, for read and write | disassembled: the two block routines and their tables |
| VMS `DXDRIVER` (V4.7) | the class driver that VMS uses for the console floppy on the 780 family speaks the 780 RX01 protocol through the CPU's console port (`CON$SENDCONSCMD`) | looked at; the 8800 port's translation not traced yet |
| NetBSD `sys/arch/vax/include/ka88.h`, `vax/ka88.c` (BSD licence, after DEC's "VAX 8530/8550/8700/8800 System Maintenance Guide") | names of the ID values, comm channel codes, configuration bits, TOY format | read completely |
| AA-FH28C-TE Console User's Guide (Jul 86), sections 3.4-3.10, through WebFetch (the site is not reachable from the workspace shell) | what each "miscellaneous operating system command" does; no numeric codes | read: first 100000 of 296337 characters; Appendix C (messages) not read |
| Console tasks on BL-FH41K (CONTROL, LBS, CONSOLE1/2, RTDRV, XKDRV: PDP-11 P/OS tasks) | strings only so far ("Invalid TXDB ID received from CSM", "Invalid CSM function", LBS revision) | not disassembled; needed only for the open points of section 8 |

The values below are checked against at least two of these sources unless marked **(one source)**.

## 2. Registers seen by the CPU

The standard console IPRs, one set per CPU: RXCS (20), RXDB (21), TXCS (22), TXDB (23). Ready/done bit 7, interrupt enable bit 6. RXDB and TXDB carry an **ID field in bits 11:8** and data in bits 7:0. VMS sets interrupt enable in both CSRs at start-up (`MTPR #40,#20`, `MTPR #40,#22`).

Two peculiarities, both used by DEC's code:
- VMB and the TOY routines set the V bit (`BISPSW #2`) before an MFPR/MTPR of the console registers and test it afterwards (`BVS` = failed). DEC's code relies on a successful access clearing V. SIMH's MFPR/MTPR clear V anyway (condition codes from the result); a failing access (the console interface not answering) is not modelled. **(DEC code + NetBSD comment)**
- An interrupt-driven RXDB read returns 0 when there is nothing (NetBSD's handler returns early on 0).

## 3. IDs, CPU to console (TXDB)

| ID | Meaning | Data |
|---|---|---|
| 0 | console terminal (OPA0) | character |
| 1 | data for console block device CSA1 (first floppy) | data byte |
| 2 | data for CSA3 (the PRO's hard disk) | data byte |
| 3 | local console terminal channel (VMS unit OPA4) | character **(one source for the name)** |
| 4 | data for CSA2 (second floppy) | data byte |
| 6 | remote console terminal channel (VMS unit OPA5) | character **(one source for the name)** |
| 9 | console block storage command and its LBN bytes (section 5) | command / LBN byte |
| D | TOY data, after comm code 9 (section 6) | one byte of the TODR |
| F | communication channel: a function code (section 4) | code |

VMS keeps a table unit → ID for its console units: OPA0 → 0, unit 1 → 1, unit 2 → 4, unit 3 → 2, unit 4 → 3, unit 5 → 6 (V4.7 and V5.5 the same).

## 4. Communication channel (TXDB ID F)

| Code | Function | Seen in |
|---|---|---|
| F01 | software done (the 780 convention) | not used by VMS 8NN code found so far |
| F02 | reboot this CPU: the console runs `DEFBOO.COM` (from the primary or a single CPU) or `SECBOO.COM` (from the secondary); VMS halts right after sending it | VMS V4.7/V5.5 comm routine (special case: HALT after code 2), NetBSD, Console UG 3.10.1 |
| F03 | clear warm start flag (console: a restart is attempted after a halt only when the flag is clear) | VMS V5.5 (start-up), NetBSD, UG 3.10.4 |
| F04 | clear cold start flag (the same for boots) | NetBSD, UG 3.10.5 |
| F05 | boot the other CPU: from the primary the console runs `SECBOO.COM` (VMS `START/CPU`), from the secondary `DEFBOO.COM` | VMS V5.5 (START/CPU path), NetBSD, UG 3.10.2 |
| F07 | **meaning not established**: VMS V4.7 and V5.5 send it from the console terminal's line initialisation after a power failure, V5.5 once per other CPU in a certain state (after setting that CPU's state to 3) | VMS only |
| F08 | read TOY: the console answers with 4 RXDB words ID D, low byte first | VMS V4.7, NetBSD, UG 3.10.9 |
| F09 | write TOY: followed by 4 TXDB words ID D, low byte first | VMS V4.7, NetBSD, UG 3.10.8 |
| F0D | get configuration: the console answers one RXDB word ID 9 (section 7) | VMS V5.5 start-up, NetBSD, UG 3.10.6 |

Further console functions named in the Console User's Guide whose codes were not found: UNJAM (3.10.3), toggle next primary (3.10.7), disable secondary (3.10.10). Candidates are the unused codes 6, A, B, C, E; one of them may be F07 (section 8).

The routine VMS uses (V4.7 at `290C`, V5.5 at `4ACA`) ORs F00 into the code, waits for TXCS ready, writes TXDB, and waits for TXCS ready again; for code 2 it halts.

## 5. Console block storage (CSA1, CSA2, CSA3) — the Logical Block Server

From DEC's console VMB (boot device type 40, unit 1-3 from the RPB unit number), which reads and writes whole 512-byte logical blocks:

| Unit | Device | Read command | Write command | Data ID (both directions) |
|---|---|---|---|---|
| 1 | CSA1, first floppy | TXDB 900 | TXDB 901 | 1 |
| 2 | CSA2, second floppy | TXDB 910 | TXDB 911 | 4 |
| 3 | CSA3, the PRO's hard disk | TXDB 920 | TXDB 921 | 2 |

So the ID 9 command byte is: bits 7:4 the device (0, 1, 2), bit 0 = write.

**Read:** command word; then the LBN as bytes with the same ID 9 (the command word with its low byte replaced): VMB has two versions, one sending 2 LBN bytes (low, high) and one sending 4 (low to high); then the console answers with an RXDB word ID 8 whose bits 2:0 are 0 for success (anything else: error, VMB gives up with SS$_CTRLERR); then 512 RXDB words with the device's data ID, one byte each.

**Write:** command word, LBN bytes as above, 512 TXDB words with the device's data ID, then the console's ID 8 status word as for a read.

The status message's bits 7:4 name the device: 10 CSA1, 20 CSA2, 50 CSA3 (NetBSD: `KA88_CSA1STAT`, `KA88_CSA2STAT`, `KA88_CSA3STAT`; VMS's ID 8 dispatch wakes the CSA1/CSA2/CSA3 unit for subtypes 1, 2, 5).

Open: which of VMB's two LBN lengths the 8800 console (as opposed to a later console) expects (section 8). A simulator can tell them apart only by the number of ID 9 bytes before the transfer starts; the plan is to accept both (2 bytes: start after the second if the guest then waits; see section 9).

Also seen: an older VMB routine in the same image speaks the 780 RX01 protocol with ID 9 command (900 read, 901 write), sector and track bytes and 128 data bytes with ID 1, and status 200 (ID 2) back (RX01 geometry, 26 sectors per track, 2:1 interleave). It is the VAX-11/780 console floppy path, shared by VMB.

## 6. Time of year (TOY)

The console keeps the TODR (an MC146818 chip in the PRO, Console UG 2.2.1.3; the value is saved with the date it was written, TD Vol. 1). The CPU has no TODR register.

- Read: TXDB F08; four RXDB words ID D, data bytes 0..3 of the 32-bit TODR, low byte first. VMS V4.7 (`1F08`) tolerates ID 8 messages in between (it hands them to the message handler) and gives up on any other ID.
- Write: TXDB F09, then four TXDB words D00 + byte, low byte first.
- Value: not established. NetBSD writes seconds since the start of the year (its own convention, possibly not the console's); VMS writes what its EXE$WRITE_TODR computes. **To be checked in a VMS run (phase 5)**: SIMH stores the 32-bit value the guest writes and returns it advanced by the elapsed time in the unit that run shows.

## 7. Configuration data (F0D)

The console answers one RXDB word ID 9; VMS V5.5 keeps it in `CPU$L_8NN_INFO` (offset 58 of its per-CPU database). Bits (NetBSD, after DEC's maintenance guide):

| Bit | Meaning |
|---|---|
| 0 | left CPU available (8800); also "small cabinet" (8530/8550) |
| 1 | right CPU available |
| 2 | secondary enabled |
| 3 | single CPU (8700, 8550, 8500) |
| 6 | left CPU is the primary |
| 7 | low-speed version (8500) |

VMS V5.5 tests bits 3 and 7 at start-up. VMS's model codes (`PR$_XSID_N8800` 0, `N8700` 1, `N8550` 6, `N8500` 7) come from these bits and the SID.

## 8. Console messages (RXDB ID 8)

Bits 7:4 name the message, bits 3:0 its data (VMS V5.5 dispatch: CASE on bits 7:4, 0-9):

| Bits 7:4 | Meaning | VMS |
|---|---|---|
| 0 | environment: margin passed — data 0 blower failure, 1 yellow zone, 2 red zone | error log entry and an OPCOM message |
| 1 | CSA1 status (bits 2:0 = 0: success) | wakes the CSA1 unit |
| 2 | CSA2 status | wakes CSA2 |
| 5 | CSA3 status | wakes CSA3 |
| 7 | TOY error | — |
| 3, 4, 6, 8, 9 | not used by VMS | ignored |

## 9. Other RXDB IDs (console to CPU)

VMS V5.5's dispatch table (filled at initialisation): ID 0, 3, 6 = terminal input for OPA0, OPA4, OPA5; ID 1, 2, 4 and E = data for the console storage units (wakes the waiting driver); ID 7 = diagnostic data for the unit named by the last status message; ID 8 messages; ID 9 configuration (ignored by the interrupt handler, read by polling at start-up); ID D TOY bytes (counted as unexpected when they arrive by interrupt); ID 5, A, B, F counted as unexpected; C ignored.

## 10. Halt, restart and boot (console side)

From the console command files on BL-FH43H (DEFBOO, BCIBOO, CSABOO, SECBOO, all 1987) and the Console UG:
- Software keyswitches AUTO_RESTART, AUTO_BOOT (and AUTO_POWERON); after a halt: restart first if AUTO_RESTART and the warm start flag is clear, else boot if AUTO_BOOT and the cold start flag is clear, else stay halted (UG table 3-1).
- Boot: halt code into AP, halt PC into R10, halt PSL into R11 (from the console's SDF location 0CA), INITIALIZE, UNJAM, clear the memory controller's interlock timeout (CSR0 write 020F00F0), read CSR4 and CSR5 (clears interrupts and the NMI fault), clear the RDS error bits (write F0000000 to 3E00 0008, i.e. CSR2; the command files' comment says CSR0), R0-R5 as described in the plan, FIND/MEM, load VMB at the found address + 200, start it.
- Secondary start (`SECBOO.COM`, run for F05 from the primary and for `$ START/CPU`): only if the secondary is enabled and halted: MAPEN 0, PSL 041F0000 (IPL 31, interrupt stack), clear the restart flags, FIND/RPB, AP = 6 (halt code "secondary boot"), PC from the console's SDF location 0CB ("the restart routine address"), continue; the file's own comment on CONTINUE is "VMS entry at RPB+100". **v2:** the simulator starts the secondary at RPB+100: VMS keeps a `JMP @RPB+FC` there (RPB$L_WAIT; RPB+FC = the SMP boot page's physical address), seen in V4.7 with the multiprocessing key and in V5.5. Starting at the RPB's restart address (RPB+4), as v1 read it, works with V5.5 but makes V4.7 bug-check (AP 6 = HALT instruction in V4.7's restart routine): known issue 208. What SDF 0CB holds is not known from the console code; RPB+100 is what both VMS versions need.

## 11. What the simulator does with it (proposal for phase 2/5)

- ID 0 terminal: SIMH's console line (TTI/TTO).
- IDs 3 and 6: output goes to the same console line as ID 0 (decided by Claude, for review: VMS only uses them when OPA4/OPA5 are set up; nothing is lost on a single console line); no input is generated for them.
- CSA1/CSA2/CSA3: three units of a device `CS` with attached image files (512-byte logical blocks), served as in section 5; both LBN lengths accepted (the transfer starts when the guest waits for the status word after 2 or after 4 LBN bytes: the simulator answers 2 bytes after a short delay unless a third byte arrives first). VMB boot `BOOT CS1` (R0 = 40, R3 = unit).
- TOY: stored 32-bit value plus elapsed time; `ATTACH TODR file` keeps it (as on the other VAXen).
- F02: SIMH's reboot (as `con_halt` with the boot restart on the 780); F03/F04: flags as on the 780; F05: runs the SECBOO sequence on the other CPU (phase 6); F07 and other unknown codes: no action, logged with `SET CON DEBUG` (decided by Claude, for review); F08/F09/F0D as above.
- Configuration word from the model and the CPU settings (`SET CPU MODEL=`, number of CPUs, primary).

## 12. Open points

1. F07 meaning; codes of UNJAM, toggle next primary, disable secondary: from CONSOLE1.TSK's comm channel dispatch ("Invalid CSM function"), PDP-11 disassembly.
2. Which LBN length (2 or 4 bytes) the PRO console's LBS takes: from LBS.TSK; until then both are accepted.
3. How VMS's DXDRIVER/CS path maps onto section 5 on the 8800 (the port routine `CON$STARTIO` of SYSLOA8NN): traced in a VMS run of the simulator (phase 5), where every TXDB word can be logged.
4. The TOY value format: checked in the VMS run.
5. The halt message and SDF locations (0CA halt code, 0CB restart address) belong to the console's own data; the simulator keeps what it needs internally.

## 13. Also found

- Ulli's tape BB-HP74A-BE "VMS V4 8800 Multiprocessing Key" (1986) is a VMSINSTAL kit `VMSMPN044.A`: its KITINSTAL.COM runs `MASK_IMAGE` with `MP_8NN.MASK` on `SYS$SYSTEM:MP_8NN.MSKEXE` to make `MP_8NN.EXE` (the VMS V4 multiprocessing code for the 8800). The V4.7 disk has MP_8NN.MSKEXE, MASK_IMAGE.EXE/.CLD and no MP_8NN.EXE, so phase 6 (V4.7 asymmetric MP) installs the kit first: `@SYS$UPDATE:VMSINSTAL VMSMPN044 MUA0:` with the tape on a TS/TU81 or TK50 of the 8800 simulator (or on another VAX simulator with the same disk copy).
