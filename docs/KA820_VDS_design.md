<!-- open-simh-extended/docs/KA820_VDS_design.md  v3, 2026-12-02 (v3: the EEPROM update switch SET KAn EEPROM=WRITE|NOWRITE works (known issue 183); v2: patch 36 v2: DTYPE and patches from the attached EEPROM, ATTACH -R, real EEPROM images from Ulli's floppies, the RCX50 as EBKAX tests 33/34 check it (known issues 178-182); v1: the KA820/MS820 work for the VAX Diagnostic Supervisor, patch 36) -->
# VAX 8200: the KA820 and MS820 for the VAX Diagnostic Supervisor (patch 36 v3)

## 1. Why

Ulli ran DEC's VAX Diagnostic Supervisor (ZZ-EBSAA 10.2-633) from his `SYSMAINT-APR-86.RK07` on the vax8200 simulator (2026-12-01). The autosizer EVSBA (`SIZE`) and the CPU cluster exerciser EBKAX both stopped with "Machine check exception through SCB vector: 04", type code 10 (BI error). Both read memories in the KA820's node private space that SIMH did not have: EVSBA the EEPROM at 2009 8178 (the logical console node), EBKAX the boot RAM at 2009 0000 (known issue 159).

With these present, EBKAX ran on and showed what else of the KA820 and MS820 it checks. Ulli's decisions (2026-12-01/02): fix all EBKAX failures, the cache timing and forced parity errors included; EEPROM with built-in defaults that a file can replace, kept in a file with a write-enable switch; the serial-line units 1-3 connectable to telnet/serial ports; the counting watch chip on the 8200 only; test 47's residual differences documented; the MS820 ECC derived from EBKAX (no MS820 manual).

## 2. Sources

- KA820/KA825 Processor Technical Manual EK-KA820-TM-003 (uploaded by Ulli; DEC copyright: facts only, in our own words): figure 2-7 and table 2-3 (BIIC registers), figure 2-9 and tables 6-1, 6-4 (PCI bus devices), 2.1.5 and 3.4.2.3 (control store, patch block), chapter 5 (machine check stack, VAXBI event codes, passive release), 6.1 (serial-line units), 6.2-6.4 (EEPROM, boot RAM, watch chip), appendices D-H.
- VAX/DS Diagnostic Supervisor User's Guide AA-FK66A-TE (Ulli).
- EBKAX itself: its error reports name the expected values (machine check logouts, check bits, constants). Everything taken from there is marked **derived** below.

## 3. What was built

### 3.1 Boot RAM and EEPROM (`vax820_ka.c`)

| | Boot RAM | EEPROM |
|---|---|---|
| Address | 2009 0000 - 2009 1FFF, repeated up to 2009 7FFF | 2009 8000 - 2009 FFFE, one byte on each even address (16 KB in two chips: 2009 8000-BFFE, 2009 C000-FFFE) |
| Access | any data length (longword storage, masked) | byte or word; data in the low byte, the high byte reads 0; odd addresses no data |
| Per processor | yes (node private space) | yes |
| Contents at power-up | zero | defaults below, or the attached file |

EEPROM defaults (TM appendix H): test constants FF, 55 (2009 8000/8002), AA (8154), 33, 01 (81FC/81FE); VAXBI device type 0105 (8168/816A); revision word (816C/816E: CPU revision <15:11> = 5, patch revision <10:1> = 21, <0> = 1); RCX50 self-test disabled (8176 = 10); logical console node 2 (8178); console UART 1200 baud (817C = 33); F chip and cache enabled (817E = 0). **Derived (EBKAX test 43):** the second chip's test constants 52, 56, 69, 67 at 2009 FFF8-FFFE. The boot dispatcher, boot code and patch areas are zero (SIMH boots without them).

Commands: `ATTACH KAn file` (16384 bytes, byte n = location 2009 8000 + 2n; a new or empty file gets the defaults; `-R` keeps the file unchanged), `DETACH KAn` (defaults again), `SET KAn EEPROM=WRITE|NOWRITE` (write enable, the real key switch and jumper W4; default NOWRITE: writes ignored as on the module). A write goes to the file at once (the real EEPROM needs 10 ms per byte; not modelled). `SET KAn DEBUG=EEPROM` traces the accesses.

**Since v3 (known issue 183):** the update switch is one modifier with a value, `SET KAn EEPROM=WRITE` or `EEPROM=NOWRITE`; in v1 and v2 both were "Invalid argument". DEC's EEPROM utility EBUCA asks for the control panel switch in the update position: `SET KA0 EEPROM=WRITE` at the sim> prompt (KA0 attached to a writable file to keep the update), then NOWRITE again.

**Since v2 (known issues 178, 179):** `ATTACH -R` works. As the KA820's processor initialization does (TM initialization step 23, appendix D.1), every KA reset loads the BIIC DTYPE from the EEPROM (device type 2009 8168/816A, revision 2009 816C/816E). ATTACH and DETACH act as a power-up of that processor (DTYPE and the primary control store patches), because a changed EEPROM takes effect at power-up and an ini file attaches after SIMH's own power-up reset.

**Real EEPROM images (2026-12-02):** DEC's EEPROM utility EBUCA (on the VAX 8200/8300 utility floppies BL-FG80x) saves its buffer as `EEPROM.IMA` and starts from the templates `KAINIT.SYS` (one chip), `KAINIT2.SYS`, `KA825.SYS` (two chips). These files have exactly SIMH's layout. Ulli's floppies hold two saved images from real machines: BL-FG80D (KA820, serial GA62788971, DTYPE revision 202B = CPU rev 4, patch rev 21, 233 patches, RCX50 self-test enabled, default boot DU40) and BL-FG80I (KA825, serial GA70036286, 903B = CPU rev 18, patch rev 29, 423 patches, 9600 baud, default boot DU50, boot descriptors CS, DU, MU, ET). `tools/rx50/` extracts and decodes them; `tests/ka820_eeprom/dtype.ini` checks DTYPE and the patch load with both.

### 3.2 Machine check logout (`vax820_bi.c`, `vax780_sbi.c`)

Stack as TM table 5-3: byte count 20, type code, parameter 1, VA, VA' (VA + 4), MAR, status word, PC at failure, micro-PC. Before, VA and VA' held addresses on the stack (each `Write` sets `mchk_va`, so the second push saw the first's address), the MAR 0, the status "invalid", and the PC at failure was the handler's address (intexc had already loaded it); the VAX-11/780's VA had the same stack-address problem.

A failing VAXBI read (`bi_mchk`): status = VAXBI error <22> + event code <20:16> + port controller error <1> + MAR locked <0>, the event NO ACK (1A) for a nonexistent address, read data substitute (18) for an uncorrectable memory error; also locked in the PCntl CSR <22:16>. **Derived (EBKAX tests 30, 32):** MAR = physical address with the VAXBI data length in <31:30>: memory reads are octaword cache fills (C000 0000 + address, octaword aligned), other reads longwords (4000 0000 + address). PC at failure = the PC at detection (mid-instruction).

### 3.3 Processor registers (`vax820_bi.c`)

MFPR NICR now gives a reserved operand fault (TM appendix F: write only; EBKAX test 3). The other "illegal to read/write" registers of appendix F already faulted.

### 3.4 Serial-line units 1-3 (new device SLU, `vax820_ka.c`)

Per KA820 three UARTs besides the console (TM 6.1, table 6-2): RXCSn (LP <12>, DON <7>, IE <6>), RXDBn (ERR <15>, BRK <14>, data; read clears it and DON), TXCSn (LP <13>, BRK <12>, baud <11:9> with BRE <8> write only; RDY <7>, IE <6>), TXDBn. Interrupts at IPL 14 as edges (DON or RDY setting with IE, or IE set while DON/RDY), vectors C8/CC, D0/D4, D8/DC. Loopback bus: a transmitter with LP set sends onto it, every receiver with LP set listens. A character takes 10 bits at the programmed baud rate (150-19200, 1200 after power-up) in simulated time (`sim_activate_after`).

Lines: `ATTACH SLU port` (TMXR: telnet or serial ports, `ATTACH SLU LINE=n,...`): lines 0-2 = KA0's SLU1-3, lines 3-5 = KA1's. SLU unit 0 is the multiplexer, units 1-3/4-6 time the characters (`SET SLU1 7B` = mode of KA0's SLU1). A received character finding DON set gives ERR (overrun); a break sets BRK.

### 3.5 Watch chip on the 8200 (`vax_watch.c`, `wtc_rd_pa`/`wtc_wr_pa`, used only by the 8200)

- Registers on even addresses 200B 8000 + 2 x register, data in the byte lane of the address (before: `(pa & 63) >> 1` reached only registers 0-31, the RAM at 200B 8040 aliased the clock, odd registers read 0); the watch range is 128 bytes (before: 128 KB, `WATCHSIZE` used `REGAWIDTH`).
- The PCI bus rotates the data one bit to the left (TM figure 6-6, tables 6-6/6-7): software reads chip bit n as bit n+1 and bit 7 as bit 0 (year 82 reads as A4), writes go the other way. With it, EBKAX's CSR values make sense (CSR A 40 = divider 32.768 kHz, CSR B 05 = SET, 24 hour, BCD).
- The clock registers keep what is written (invalid values too) and count on once a second, in BCD or binary and 12 or 24 hour mode as CSR B says, carrying only when a register reaches its limit; SET holds the update, the divider runs on. The second is an event in simulated time (`sim_activate_after`, like the guest's interval timer). At power-up the chip starts from the host's time.
- Ulli's decision: 8200 only. The other VAXen with the chip keep the host clock behaviour.

### 3.6 Control store patches (`vax820_ka.c`)

Per KA820 1024 40-bit patch RAM words and 160 CAM entries (TM 2.1.5). `MTPR WCSL` loads a patch block from memory (figure 3-5: 7-byte header with checksum, CAM address, number of patches; 7 bytes per patch: microword, bit-reversed ROM address, C bit); the longword sum of the block must be 6969 6969, else nothing is loaded and V is set. Reading: `MTPR WCSA` (address bit-reversed in <21:8>), `MFPR WCSD` (microword <8:0, 39, 17:38>), `MFPR WCSA` (<16:9> in <7:0>); a ROM address in the CAM reads its patch, 3C00-3FFB the patch RAM. The EEPROM's primary patches (2009 8A00) load at power-up. **Derived (EBKAX test 51):** two ROM test words, AAAAAAAAAA at 1555 and 5555555555 at 2AAA; EBKAX also confirmed the bit permutation. Other ROM words read 0 (the microcode is not known). `SET KAn DEBUG=WCS` traces.

### 3.7 KA820 BIIC (`vax820_ka.c`)

Added (TM figure 2-7, appendix D): DTYPE read/write (power-up revision word << 16 | 0105, appendix G), SADR, EADR, BCICSR (<17:3>, power-up 0778; IPINTR/STOP FORCE sends an IPINTR to the FIPSDES nodes and clears itself), WSTAT, FIPSCMD, UINTRCSR, GPR0-3. Byte and word writes merge with the register (`bi_merge_write`; before a word write to bb+0E landed as a longword); write-1-to-clear bits outside the written bytes are untouched. The same for the MS820, the DWBUA and the KLESI-B (case 177). IPINTRs (MTPR IPIR, BCICSR force) reach a KA820 only if its IPINTR mask <31:16> has the sender's node; IPINTRSRC notes the sender and is write-1-to-clear (EBKAX test 55; VMS V5.5 SMP sets the masks and works). `SET KAn DEBUG=BIIC` traces.

### 3.8 RXCD and PCntl CSR (`vax820_ka.c`)

RXCD (TM D.6) is the receiving processor's register: a processor writing its own node's RXCD finds BUSY, its node ID and the character there and gets the console interrupt if PCntl CSR CONIE is set (EBKAX test 56). Between the 8300's processors the existing emulation of the attached processor's console stays. PCntl CSR writes: the writable bits could never be set (`&=` with the new value); now they are (CONIE, CRDEN, WWPE, WWPO, ...); CRDCLR clears the CRD interrupt.

### 3.9 Passive release (`vax820_mem.c`, `vax820_bi.c`, `vax_cpu.c`)

MS820 BIIC UINTRCSR (VAXBI BIIC layout: INTR ABORT <31:28>, COMPLETE <27:24>, SENT <23:20>, FORCE <19:16>, vector <13:2>): a force bit sends an INTR at its level to the KA820 if INTRDES names it; when the KA820 IDENTs, the board answers with the vector if the force is still set, else nobody answers and the KA820 takes SCB vector 0, the passive release (TM 5.1; EBKAX test 53). The CPU core took a vector of 0 as "no interrupt"; `get_vector` now returns `VEC_PASSREL` (defined only for the 8200) and the core interrupts through vector 0.

### 3.10 The cache as software sees it (`vax820_ka.c`, hooks in `vax_mmu.h` and `vax_cpu.c` under `VAX_820`)

No cache contents are kept. CADR <0> disables the cache (reads <0> and <3> = 1); then each data read and instruction fetch from memory costs one instruction time more and sets the MAR (EBKAX test 45 measures the difference; a larger cost made the supervisor's start-up delay calibration, done with the cache off, explode). While PCntl CSR WWPE (WWPO) is set, what goes into the cache (an octaword fill on a read, the bytes of a write) gets wrong parity in its even (odd) bytes; a later read of such a byte takes machine check 08 (status bit 14, MAR = the last bus read), and the line is dropped. MTPR CACHEX invalidates. **Derived (EBKAX test 47):** type code 08 for a cache data parity error (the TM's machine check table omits the codes). The hooks cost one global test per access (`ka_cache_ctl`).

### 3.11 MS820 ECC diagnostic mode (`vax820_mem.c`; **derived from EBKAX tests 29, 30**, no MS820 manual)

7 check bits per longword, odd-weight columns: data bit i's column has i's position in its byte in <2:0>, the byte (0-3) as 011, 101, 110, 111 in <5:3>, and <6> makes the weight odd (all 32 columns XOR to 0, so 0 and FFFFFFFF have the same check bits). The board-relative longword address enters as parity: odd parity inverts check bits 49 (EBKAX's two locations, relative 0 and AEC00, differ by exactly 49; CSR2 has an "address error" flag). In ECC diagnostic mode (CSR1 <30>) a longword read is checked against CSR1 <6:0>: a single error is corrected (CSR2 CRD <29> and syndrome <6:0>, a second one high error rate <30>; a CRD interrupt, IPL 1A vector 54, if the KA820's PCntl CSR CRDEN is set and CSR1 CRD inhibit is clear), a double error gives read data substitute (CSR2 RDS <31>, machine check with event 18). SIMH stores no check bits, so outside diagnostic mode memory has no errors. The CSR2 field positions are a guess that EBKAX accepted.

### 3.12 RCX50 byte lanes (`vax820_stddev.c`)

`fl_rd` returns its byte in the lane of the address, as the bus delivers it (TM table 6-1); before, the registers at addresses with bit <1> set (RX5CS1, CS3, CS5) read as 0 with MOVB/MOVW. VMS V4.7's console floppy (tests/rx50_8200 vms1.ini) works as before.

### 3.13 The RCX50 as EBKAX tests 33/34 check it (v2; `vax820_stddev.c`, PCntl CSR in `vax820_ka.c`, `vax820_bi.c`; known issues 180-182)

With the real EEPROM of BL-FG80D (RCX50 self-test enabled, 2009 8176 = 08) EBKAX also runs its RCX50 checks, which SIMH's default EEPROM (10, disabled) lets it skip. Traced and disassembled in the running supervisor: test 33 expects 4 in the byte at 200B 0000 (not in the TM's register table), then Initialize and Maintenance Mode on each unit, each with DONE, no ERROR and exactly one interrupt, and after Maintenance Mode the data buffer 00..FF, FF..00 read back through RX5EB from buffer address 0; test 34 Initialize and extended function 4 (version in RX5CS2) the same way.

Model now (TM 6.5 and appendix E, EBKAX where the TM is silent): register 0 reads 4; every function latches RX IRQ (PCntl CSR bit 5; the TM: the port controller sets it on each RX INTRA), which interrupts KA0 only with RXIE (bit 7) set and is cleared by writing bit 6 or by the interrupt; a busy controller reads as null bytes (TM 6.5.2.2); each function starts with no error, an error sets ERROR (bit 7); maintenance status RX5CS3 (unit available, ready, write protected; volume changed bits set by Initialize and ATTACH/DETACH, reported and cleared by Read Status) and RX5CS4 (configuration); data transfer status RX5CS3 = current sector; Maintenance Mode leaves the test pattern; extended functions 0, 1, 4 (register VERSION, value not documented); drive 1 absent (error 90). `ATTACH -R CSn` allowed (182). Not modelled (181): Read Address header bytes, extended functions 2, 3, 5, the RX INTRB interrupt on a drive status change, the deleted data mark.

## 4. Results

EBKAX (all 58 tests, `tests/vds_8200`): 56 pass at host speed with `SET CLOCK NOCATCHUP`; test 45 passes at THROTTLE 400K; test 47 gets the right machine check (code, VA, VA', status) but EBKAX expects MAR and PC at failure = 6009 0668 for every subtest (case 174). EVSBA's full sizing attaches KA0, its serial lines TCA0-TCC0, the DWBUA and KDB50 with their devices.

Regressions: VMS V4.7 on the 8200 (boot, console floppy), V5.5 SMP on the 8300 (normal and THROTTLE 400K), V4.7 on the MicroVAX II; built-in diagnostics of vax8200, vax780, vax730, microvax3900.

v2 (2026-12-02): with the real EEPROM of BL-FG80D attached to KA0, EBKAX first had 7 errors (tests 33, 34 besides 45, 47); after 3.13 it has the same 3 errors (45, 47) as with SIMH's defaults, which also still give 3; EVSBA's sizing 0 errors with the real EEPROM. Regressions with the v2 build: vax8200 built-in diagnostics; VMS V4.7 console floppy (vms1.ini, output unchanged), STABACKIT (stab1.ini, kit complete, 47 verified copies) and BOOT CS0 into standalone BACKUP from that kit (boot1.ini, new), KLESI-B b1.ini, the 8300 V4.7 boot (mp3.ini), V5.5 SMP on the 8300 (smp55c.ini).

## 5. Open points

- Case 172: the MS820 ECC (columns, address term, CSR2 layout) is derived; the MS820 technical manual would settle it.
- Case 174: test 47's MAR and PC at failure (KA820 prefetch and microcode timing).
- Case 175: SIMH's catch-up ticks distort diagnostic timing (use `SET CLOCK NOCATCHUP`); test 45 needs real speed.
- Case 176: writes to nonexistent VAXBI addresses are ignored (a real KA820 gets NO ACK and a machine check).
- The VMS V4.7 8300 START/CPU regression (tests/vax8300 mp3.ini) needs Ulli's VMS047_1.R81 (the uploaded VMS047.R81 has no MP_8SS.EXE).
- Case 181: RCX50 functions not modelled (Read Address, extended functions 2, 3, 5, drive status change interrupt); the controller version value is not documented.
- The EEPROM's 10 ms write time and the boot RAM contents after power-up (the TM copies the EEPROM's boot section; SIMH boots without it) are not modelled.
