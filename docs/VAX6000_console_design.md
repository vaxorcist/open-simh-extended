<!-- open-simh-extended/docs/VAX6000_console_design.md  v1, 2026-12-21 (v1: phase 0 of docs/VAX6000_plan.md: what VMS V5.5's SYSLOA9CC.EXE and VMB.EXE expect from the KA62A console and hardware, the page-image check of the manual values, the DWMBA registers) -->
# VAX 6000: what VMS expects from the console and the hardware (v1)

Phase 0 of `docs/VAX6000_plan.md`. Sources: EK-620AA-TM-001 (page images checked for the values below), and, with Ulli's go-ahead (D-4), the images on his VMS V5.5 disk (`VMS055.R82`, confidential: workspace copies only): `SYS$LOADABLE_IMAGES:SYSLOA9CC.EXE` (the VAX 6200/6300 loadable image), `SYSLOA9RR.EXE` (6400), `VMB.EXE`, `SYS.STB`. Facts only, in our own words; nothing from these files goes into the fork. Disassembled with SIMH's own `EXAMINE -m` (MicroVAX 3900 simulator, the image loaded at 0); addresses below are offsets in the image.

## 1. Which images VMS uses

| Item | Value | Source |
|---|---|---|
| Loadable image | `SYSLOA9CC.EXE` for the 6200/6300 (CVAX), `SYSLOA9RR.EXE` for the 6400 (Rigel); `SYSLOA9AQ` is the VAX 9000 | V5.5 disk |
| SID types | `PR$_SID_TYP9CC` 0A, `PR$_SID_TYP9CI` 0A, `PR$_SID_TYP9RR` 0B | SYS.STB |
| System type (ROM 2004 0004 <31:24>) | `PR$_XSID_CV_9CC` 2 (KA62A, matches the TUG), `PR$_XSID_CV_9CI` 5 (presumably the KA62B / 6300: to be confirmed with its manual), `PR$_XSID_RV_9RR` 2 | SYS.STB |
| SYSLOA9CC module list | INIADP9CC, CPU9CC, ERRSUB9CC, MCHECK9CC, INICOMBI, INICOMXMI, ADPSUB_XMI, LIOSUB_BUA, ADPERRXMI, ADPERRVME, ADPERRBI, OPDRVXMI, MOUNTVER, SMPSTART_XMI, SMPINT_9CC, SMPINT_COMMON, CRD/XMA/RDS routines | string in the image |
| VMB.EXE (V5.5) | VMB X-35 with VMB_XMI X-10, VMB_9CC X-2, VMB_9RR X-3, BDABTDRIVR (KDB50), KDMBTDRIVR (KDM70) | string in the image |
| SIMH's built-in VMB (`VAX/vax_vmb_exe.h`) | VMB X-25 with VMB_XMI X-11, VMB_9CC X-3, VMB_9RR X-4 | string in the array |

So both VMBs know the 6200: D-3 (both ways) is feasible.

## 2. Physical pages SYSLOA9CC maps (table at image offset 269)

| Physical | Pages | Use |
|---|---|---|
| 2000 0000 | 1 | CSR1 (its node ID <3:0> gives the own XMI node, offset 3BB) |
| 2004 0000 | 1 | console ROM: SYSTYPE at +4 |
| 2014 0000 | 1 | SSC registers (CONSEL at +30 is written, see 4) |
| 2101 0000 | 128 | interprocessor IVINTR generation (64 KB: address bits <15:0> = destination mask) |

Then the own node space (2180 0000 + node * 80000) and, from INIADP, the node space of every XMI node that answers.

**For the native console this means:** the ROM page must exist and read SYSTYPE at 2004 0004 (02 for the KA62A, revision and license ID filled in); CSR1 must return the node ID in <3:0>; the SSC page must exist; writes into 2101 xxxx must send IP IVINTRs.

## 3. Adapter configuration (INIADP9CC, ADPSUB_XMI)

- Every XMI node's XDEV is read; messages `%INIADP-I, Found XMI node #n, DTYPE = x` and `Found BI node #n` exist (debug output).
- Known XMI types in its table (image offset 3490): 8001 (KA62A), 8082, 8080 (KA65A per the platform guide), 8087, 4001 (memory), 2001 (DWMBA/A), 2002 (DWMBB/A), 0C22 (KDM70 per the platform guide), 0C05, 0810, and others; names `DWMBA/A`, `DWMBB/A`, `DWMBA/B`, `KDM Disk and Tape`, `CIXCD CI PORT`, `KFMSA DSSI PORT`, `KZMSA SCSI PORT`, `Generic XMI`.
- `%INIADP-I, The I/O adapter found at XMI node #n, is powered off or cabled wrong.` exists: VMS reads the DWMBA's AESR <31> (XBI cable OK) or BCSR; the model returns "cable OK".
- How VMS numbers the BI nexus (TR numbers) is not yet traced; it is seen in the first SYSGEN SHOW/ADAPTER run (phase 3/4).

## 4. Starting a secondary CPU (SMPSTART_XMI, offsets BF85-C265)

What VMS does for `START/CPU` (and for each secondary at boot), as traced:
1. Sets **NRST and NHALT** (XBER <30> and <29>, value 6000 0000) in the secondary's XBER: node reset, and the CPU stays in console mode afterwards.
2. Waits until the secondary's **XBER <28> XBAD** clears (self-test done), then until **XBER <11:10> ETF/STF** are clear. Timeouts are counted with a loop calibrated from the boot parameters.
3. Sets the secondary's bit in **CCA$Q_SECSTART** (CCA + 34), interlocked.
4. Switches its own console line off: **CONSEL (2014 0030) = 0** on the 6200 (the 6400 path writes other values and clears CSR1), and disables console interrupts (`MTPR #0` to RXCS and TXCS).
5. Sends three console commands to the secondary, one after another, each through the secondary's CCA buffer (CCA + 200 + node * A8): wait until **CCA$V_RXRDY** (bit 0 of the buffer's flags byte) is clear, copy the text to **CCA$T_RX** (+58), its length to **CCA$B_RXLEN** (+5), set RXRDY. The templates are (with the hex fields filled in by VMS):
   - `D/G C 00000003<CR>` — deposit GPR C (AP) = 3 (the halt/start code VMS expects in AP)
   - `D/G E xxxxxxxx<CR>` — deposit GPR E (SP)
   - `S xxxxxxxx<CR>` — start at the address
6. Restores CONSEL to **0D** (boot processor state, LED off) and the console interrupts (`MTPR #40` to RXCS/TXCS).
7. If a step times out: sets **CCA$V_REBOOT** (HFLAG bit 4, CCA + 0A) and NHALT in the secondary's XBER (offsets C16C-C175; what the console does with REBOOT there is as the TUG describes: reboot when the console is entered by CTRL/P or a node halt).

**For the native console this means:** a secondary node in console mode must (a) on NRST: briefly set XBAD/STF/ETF, then clear them; (b) poll its CCA RX buffer and carry out `D/G r v` (deposit GPR, hex register number and value), `S a` (start at a, PSL as after a console start), clear RXRDY after reading; (c) stay halted (NHALT) otherwise. The exact console syntax beyond these three commands (other `D` qualifiers, `E`, `I` for INITIALIZE, `Z`) is not needed by VMS as traced so far.

## 5. Secondary checks before joining (SMPINT, offsets 97C0-9963)

The secondary, once started, checks against the primary:
- SID <31:24> equal (else `%SMP-F-CPUTYP`);
- SYSTYPE (2004 0004) <31:24> equal, and <7:0> (license ID) equal (else `%SMP-F-CPUSUBTYP`);
- a table of CVAX microcode revisions (SID <7:0> values 74, 75, C9, 136, AF are rejected by a lookup; to be read exactly in phase 5);
- **COM_GRP** (CCA$Q_HW_REVISION[node] byte 3, <3:0>) must be non-zero and equal to the primary's (else `%SMP-F-COMGRP`).
Then it clears its CCA$Q_SECSTART bit and prints `%SMP-I-CPUBOOTED`.

**For the native console this means:** the CCA built at boot fills CCA$Q_HW_REVISION for every CPU node: CVAX, SSC, FPA revisions, COM_GRP (non-zero, the same for all), MDIE/COPR as a real console would (values: phase 5, D-n for Ulli if not found), the module revision string.

## 6. What VMB needs (VMB_XMI, VMB_9CC; VMS V5.5 VMB offsets 7570-7978)

- **R7 = CCA** at entry; VMB takes the memory bitmap (CCA$L_BITMAP, CCA$L_BITMAP_SZ) to count good pages and CCA$B_TK50_NODE (CCA + 30) for a TK boot.
- **Memory size:** VMB walks node space 2180 0000 + n * 80000 (16 nodes, machine checks on empty nodes caught by its own SCB handler) and, for each XDEV device type 4001, adds MCTL1 (+14) <28:18> * 256 KB (for a revision byte with <7> set, i.e. an MS65A, more size bits from +60).
- **Boot device address:** R1 <7:4> XMI node, <3:0> BI node; if the XMI node's XDEV is 2001 or 2002 (DWMBA/DWMBB), the device's BI node space is 2000 0000 + XMI node * 0200 0000 + BI node * 2000; BI device type 0102 (DWBUA) gets its window at + 40 0000 + BI node * 4 0000.
- Error checks: the DWMBA's XBER <10> (STF) and the BI node's BER (<11>, <12>) are looked at and reported.
- Probing nodes ends in a machine check that VMB catches: the simulator must give a machine check (code 80/81 with XBER CNAK) for a read of an empty XMI node.

## 7. Other VMS uses seen

- Console terminal: RXCS/RXDB/TXCS/TXDB IPRs (20-23), interrupts enabled with 40.
- TODR (IPR 1B) read and written (SSC TOY); the date prompt string exists for an invalid TODR.
- Machine check handler (MCHECK9CC) prints XDEV, XBER, XFADR, XGPR, CSR2, CSR1, CADR, MSER and the stack frame; IPRs used: CADR (25), MSER (27), SAVPC (2A), SAVPSL (2B), TBIS (3A), TBIA (39).
- CCA HFLAG USE_ICACHE/USE_ECACHE/ECACHE_CLEARABLE decide whether VMS enables the caches (messages "CCA flags indicate ... should not be enabled"); the console sets all three.

## 8. Page-image check (EK-620AA-TM-001)

Checked on the page images: interrupt table 3-1 (pp. 3-9/3-10), SCB table 3-4 (3-15), private space map 3-2 (3-5), SYSTYPE (3-72), boot register table 3-11 (3-134), CCA layout 3-21 and field table 3-14 incl. COM_GRP/MDIE (3-140, 3-142, 3-143), CSR2 (3-113), MS62A register table 4-1 (4-6), AIVINTR (5-35), XMI interrupt transactions (2-9). All values as in the plan, with these results:
- **IP IVINTR IPL conflict confirmed** on the images: 2-9 says IPL 14H, table 3-1 and the SCB table say 16. VMS's SMPINT code will decide (phase 5); the model follows chapter 3 (16) until then (decided by Claude, for review).
- **AIVINTR is at node space + 18** (image), not + 78 (text layer error on p. 5-35); table 5-3 agrees with + 18.
- Table 4-1's footnote "node ID x 8000" is a misprint in the manual itself (image checked); 2-14 has x 80000.
- SYSTYPE's heading says "(EEPROM)" in the manual itself; VMS maps 2004 0000 (ROM) for it.

Not yet checked on the images: the XMI register pages of ch. 2, the MS62A register bit pages, the DWMBA/B register pages (read in the text layer, see 9). They are checked when their code is written (phases 2 and 3).

## 9. DWMBA registers (EK-620AA-TM-001 pp. 5-14..5-54, text layer, read completely)

- DWMBA/A: XDEV 2001 (revision <31:16>); XBER: NRST resets both modules and the VAXBI (self-clearing after a few cycles), NHALT/XBAD/XFAULT/WEI/IPE unused (zero); XFADR; AREAR (+0C, responder failing address); AESR (+10: <31> XBI cable OK, <25:20> failing commander ID, <19:16> failing command, <7> internal error, <6> I/O write failure (→ IVINTR), <5> BCI AC LO (set at power-up, cleared by the console's self-test), <4:0> IBUS parity errors); AIMR (+14: <31> enable IVINTRs, per-error interrupt enables); AIVINTR (+18: <15:0> IVINTR destination mask); ADG1 (+1C: diagnostics, <31> auto retry disable).
- DWMBA/B (in the XMI node space): BCSR (+40: <31> enable XBI interrupts to the XMI, <5> LED, <4> BI BAD, <2>/<0> error interrupt masks); BESR (+44: <16:13> interrupt sent, <12> XBI interrupt pending, <11:8> BI interrupt pending for IPL 17-14, <7:0> errors incl. <1> IDENT error); BIDR (+48: <15:0> XMI destination mask for INTRs); BTIM (+4C); BVOR (+50: <15:9> vector offset); BVR (+54: the DWMBA's own vector, <15:2>); BDCR1 (+58: diagnostics); +5C reserved.
- DWMBA/B as a VAXBI node: DTYPE **2107**, written by the console after self-test (so the native console sets it at power-up); revision from hardware (J = 0A).

## 10. Consequences for the plan

1. The native console has two roles: the boot processor's (BOOT, CCA and bitmap, RPB restart, halt messages) and, for every secondary, a small command interpreter on the CCA RX buffer (section 4). Both are SIMH code in `vax6000_stddev.c`; nothing of DEC's console is needed.
2. The CCA's content is now known well enough to build it (sections 4-6); open values (COM_GRP, revisions, the microcode check table) are traced in phase 5.
3. Phase 2 gets the ROM page with SYSTYPE and CSR1's node ID; phase 3 the DWMBA with AESR cable OK, DTYPE 2107 on the VAXBI, BIDR/BVOR/BVR, IVINTR on write failure.
4. VMB needs machine checks for empty XMI nodes and MCTL1 sizes; the MS62A model must report its size in MCTL1 <28:18>.
