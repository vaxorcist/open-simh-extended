<!-- open-simh-extended/docs/KMS11_design.md  v6, 2026-12-31 (v6: status during the read pulse, no more lost HDLC frames; VMS V3.7; v5: DEC's KMS11-X.25 V2.0; flag after TEOM; modem on while attached; v4: DMS11-DA by its option description; v3: YNDRIVER for VMS V4.7; v2: DEC's KMS11-HDLC V2.0 runs) -->
# KMS11: design and state

`PDP11/pdp11_kms.c`, device `KMS`, branch `kms11`, patch 56. PDP-11 (Unibus),
VAX-11/730, 750, 780, VAX 8200, 8600, 8800 and 6000. Off by default.

The KMS11 is a KMC11 microprocessor with a synchronous line unit. Its line
protocol is in the microcode that software loads into it. The simulator
executes that microcode instruction by instruction. It contains no microcode
and knows no protocols, so the device does nothing until a driver or program
has loaded some.

## 1. Use

| Command | Meaning |
|---|---|
| `SET KMS MODEL=KMS11-P` | KMC11-B (M8206) and M8203 line unit, one line (default) |
| `SET KMS MODEL=KMS11-B` | KMS11-BD, -BE: KMC11-B, DMS11-DA line unit with 8 lines, DM11-BA modem control |
| `SET KMS MODEL=KMC11-A` | microprocessor M8200 alone, 1K of control and data memory |
| `SET KMS MODEL=KMC11-B` | microprocessor M8206 alone, 4K of each |
| `SET KMS DEVICES=n` | 1 to 4 KMS11s, all of the same model |
| `SET KMSn SPEED=n` | bits per second of a line, 300 to 1000000 (default 56000) |
| `SET KMSn LOOPBACK` | test connector instead of a modem |
| `SET KMS TIMER=115MS`, `75US` | program timer of the M8206, switch E82-8 |
| `SET KMS UCODE=REAL`, `n` | speed of the microprocessor: real, or n instructions per CPU instruction |
| `ATTACH KMSn port,Connect=host:port` | a line, point to point, TCP or UDP |

Units are lines. KMS11-P: `KMSn` is the line of KMS11 number n. KMS11-B:
`KMS0` to `KMS7` are the lines of the first one, `KMS8` to `KMS15` of the second.

The drivers for VMS V5 (VAX KMS11-BD/BE software, SPD 25.80 and 26.55) are for the
model `KMS11-B`. The KMS11-P has its own driver.

Registers: 20 (octal) bytes for each KMS11 at a floating address: SEL0 to SEL6 of
the KMC11 at +0 to +6, DM11-BA at +10 and +12. Vectors, floating: KMC11 at V and
V+4, DM11-BA at V+10; the next KMS11 has V+20. All interrupt at BR5 (the real
DM11-BA at BR4).

SYSGEN of VMS V4.7 finds the simulated board: `AUTOCONFIGURE ALL/LOG` prints
`XSA0`, and `CONFIGURE` computes the same addresses and vectors as SIMH (three
KMS11s alone: 760360, 760400, 760420; vectors 300, 320, 340). VMS has the device
in its tables (`KMS11`, `XSA`, "Support: no") but no driver.

## 2. Sources

| Part | Source |
|---|---|
| Microprocessor | KMC11 Programmer's Manual AA-5244B-TC; M8206 print set MP01118; KMC11-B User's Guide |
| M8206 with M8203 | KMS11-P Technical Manual EK-KMS1P-TM |
| M8203 | M8203 Technical Manual EK-M8203-TM-002, DEC's diagnostics CZDMR and CZDMS |
| USYNR/T chip | DPV11 Technical Manual EK-DPV11-TM-002; the model in `pdp11_dup.c`, which passes CVDPV |
| Addresses, vectors | KMS11 option description (1979), KMS11-BD/BE installation manual (1983), SYSGEN |
| DM11-BA | DM11-BB manual DEC-11-HDMBA-A-D |
| DMS11-DA | DMS11-D Option Description YM-C061C-00 (from Ulli), with the data sheet of the COM 5025, which is the USYNR/T chip |

Before that manual was available, the DMS11-DA was worked out from published UNIX (System V)
microcode for the KMS11. Nothing of that microcode is in the fork or in this branch.

DMS11-DA registers on the microprocessor's IBUS and OBUS:

| Reg. | Read | Write |
|---|---|---|
| 10 | register of the selected chip | same |
| 11 | line number in bits 6-4 | same |
| 12 | chip register 0-7 in bits 7-5, bit 4 write | same, bit 0 resets the line |
| 13 | 0 RDA, 1 RSA, 2 receiver active, 3 sync or flag received (9 clocks), 4 TBMT, 6 transmitter active, 7 underrun | bit 5: CRC-32 mode, DMS11-D only |
| 14 | same as written | 0 receiver, 4 transmitter enable; 7-5 maintenance select |
| 15 | not used | not used |
| 16 | TBMT or underrun, line 0 is bit 7 | |
| 17 | RDA or RSA, line 0 is bit 7 | |

Maintenance select:

| Code | Clock | Data |
|---|---|---|
| 0, 1 | modem | line |
| 2, 3 | single step, 3 is the high level | line (for the test connector) |
| 4, 5 | oscillator on the board, 56 kHz here (real: 40 to 60) | internal loop |
| 6, 7 | single step, 7 is the high level | internal loop, receiver on the other edge |

With codes 2 and 3 and no test connector the simulated receiver sees ones, and nothing is
sent to the network. The CRC-32 of the DMS11-D is not simulated; the KMS11 has the DMS11-DA.

## 3. How it works

- **Microprocessor**: 4K x 16 control memory, 4K x 8 data memory, 16 scratch pads,
  BRG, MAR with overflow, C, Z, the page and field branches of the M8206, NPR with
  bus addresses of 18 bits, NXM, both interrupt vectors, program timer, and the
  maintenance register (single step, load and read control memory, step line unit).
- **Speed**: 180 ns per instruction, as on the board. The bit clock of the lines is
  derived from the microinstructions, so there are no artificial underruns. After
  some time without data, NPRs or register accesses the board works a millisecond
  at a time, which costs little.
- **Line units**: one bit-by-bit model of the USYNR/T for both. The M8203 has its 64
  character silos, extended registers and modem signals.
- **Network**: bit protocols send each frame as a packet with its CRC, without flags
  and inserted zeros. Byte protocols send the bytes; sync characters that only fill
  time stay in the simulator, and the receiver gets some before data after a pause.
  These are the formats of the DUP11 and DPV11 simulators; a connection to
  them has not been tested.
- **Modem signals**: an attached line has a modem that is switched on, with clock and data
  set ready; the carrier is on while the line is connected, clear to send follows
  request to send. RING is only simulated for the test
  connector.
- **PDP-11 interrupt**: that simulator has no BR5 bit left. PCL and KMS share one; the
  acknowledge routine asks the PCL11-B first.
- `auto_config` in `pdp11_io_lib.c`: with several controllers, the vectors of each one
  begin on a multiple of the table's alignment. Only the KMS11 has several
  controllers with an odd number of vectors.

## 4. Findings from DEC's diagnostics

The manuals leave these open or have them wrong:

- With RAM O set, SEL4 reads the control memory, too, not the address.
- STEP executes an instruction every time the bit is written as 1.
- Master clear clears the other bits of BSEL1 and the maintenance instruction register.
- RUN with ROM I executes the maintenance instruction again and again.
- M8203, register 17: the mode for the chip comes from here also when AX2 is written.
- M8203: a silo entry with EOM only causes the CRC. Its character is not sent.
- M8203, register 17, bit 1 puts ones into the microprocessor's line unit loop.
- M8203: RTS goes off 9 bits after the transmitter becomes inactive.

### Findings from DEC's driver and firmware for VMS

- KMC11-B: with RAM O set, writing SEL6 writes the control memory. The M8206 needs no
  CRAM WRITE; the driver's load fails its verification otherwise.
- USYNR/T: TBMT goes off when TSOM, TEOM or TABORT is written, too, until the chip has
  taken it. The firmware removes TEOM as soon as TBMT is on again. A closing flag always
  follows the CRC, even if TEOM is off by then.
- USYNR/T: after TEOM has gone off there is one character time to load the first
  character; until then another flag is sent. The X.25 firmware clears TEOM and loads the
  character 3 microinstructions later. If the end of a flag lies between, the model sent an
  abort until v3, and the frame was lost: about one frame in 260, enough to
  make the installation test of KMS11-X.25 fail now and then. The data sheet does not
  describe this case; the rule comes from the DPV11 manual (underrun: buffer not
  serviced for more than one character time, and not with TEOM).
- DMS11-DA, reading the receiver status: the read pulse (DPENA) begins when register 12 selects
  the register and ends when register 10 is read; its end resets RSA (YM-C061C-00, 4.2.3 and
  the data sheet). The HDLC firmware selects the status register, reads the signals (register 13), then
  the status, and ignores the status if there is no character yet. If the last character arrived
  between the last two steps, the model cleared its REOM (until v4): the firmware missed the end
  of the frame and dropped the next one, about one frame in 250. Since v5 a read clears only a
  status that was there when the pulse began. The papers do not say what the chip does with a status that
  arrives during the pulse; this rule is the one that DEC's firmware needs.
- DMS11-DA register 11: the firmware writes the line number to bits 6-4 and to bits 2-0.
- DM11-BA: at KMC11 address + 10, as simulated. The firmware reads and writes it
  with NPRs and scans the lines itself; it uses no DM11-BA interrupt.

## 5. Tests

| Test | Result |
|---|---|
| CZDMR-E, CZDMS-D (M8203 static tests, named in the KMS11-P manual) | no errors |
| CZKCD (jumps) | pass |
| CZKCA | pass, except 65 (forced power fail) |
| CZKCC | pass, except 63 and 132 |
| `dms_static.py`: registers and frames of the DMS11-DA by its manual, clock stepped by hand (v3: status during the read pulse) | pass |
| `kms_test.py`: frames of 2 to 1024 bytes, KMS11-B and KMS11-P, HDLC and byte protocol, TCP | pass; HDLC with UDP, too |
| UNIX LAPB microcode on two lines of a KMS11-B | loads, runs, exchanges SABM, UA and DM frames |
| CZPLB (PCL11-B) with the KMS enabled: shared interrupt | pass |
| DEC's KMS11-HDLC V2.0, VMS V5.5-2, vax780: installation test YN$IVP, 8 lines | "tested successfully" |
| Same, firmware KMUX.TSK with modem control: line 0 to line 1 over TCP | frames arrive in both directions |
| Same between two VAX-11/780s over TCP | frames arrive in both directions |
| DEC's KMS11-X.25 V2.0, VMS V5.5-2, vax780: YO$IVP, 8 lines, 7 runs | "tested successfully" |
| With v5: YN$IVP on V5.5-2 6 runs, on V3.7 8 runs; YO$IVP on V3.7 4 runs | all "tested successfully" |
| With v5: 1600 HDLC frames on one line (v4: 1194 of 1200, 797 of 800) | all received |
| KMS11-X.25 between VMS V4.7 and V5.5-2 over TCP | frames arrive in both directions |

CZKCA 65 and CZKCC 132 let the microcode force a power failure of the computer (AC LO);
that bit does nothing in the simulator. CZKCC 63 has the KMC11 write into
its own SEL6 with an NPR and expects a value that I can't explain.

CZKCE, F and G need the older line units M8201 and M8202.

Run them with `tests/kms11/dms_static.py`, `tests/kms11/kms_test.py` and `tests/kms11/xxdp_kms.py`.

## 6. DEC's KMS11-HDLC V2.0 for VMS V5

Driver YNDRIVER (devices YNA0 to YNA7, one for each line), firmware `KMUX.TSK`
(`IVPFIRM.TSK` is the same file), test program YN$TEST. Model `KMS11-B`.

**Requirements of the test**: MAXBUF at least 8204 (dynamic parameter; `MIN_MAXBUF = 8204`
in MODPARAMS.DAT), BYTLM 8204, ASTLM 25, BIOLM 25 for the user.

**Vector**: the kit proposes 760420 and 330. In the default configuration of vax780, 330
belongs to the DZ11 TTD, and SIMH gives the KMS11 760420 and **340**. Either change
`VEC=%O330` to `VEC=%O340` in all 8 lines of `SYS$STARTUP:YN$STARTUP.COM`, or use
`SET KMS VECTOR=330` with fewer DZ11 lines (not tested). `SHOW KMS` shows both values.

**Test over the network**, commands of YN$TEST (KMUX.TSK in the default directory):

```
ASSIGN YNA0:
LSTART KMUX.TSK
MODEM/W=1
INIT 0/MODE=1/W=1
ENABLE 0/W=1
CONNECT 0/W=5
RECEIVE 0
TRANSMIT 0/W=2
```

- `MODE=3` (as in YN$CONFIG.COM) selects the internal clock: a line then only hears itself.
  For a connection use `MODE=1`.
- `MODEM` must come before the first `INIT`; the firmware refuses it afterwards.

**Error in YNDRIVER V2.0**: VMS crashes (INVEXCEPTN) whenever the firmware reports an
error, for example RECEIVE on a line without carrier. The driver stores a longword
(`MOVL`, D0) into a cell of one byte and so overwrites the first three bytes of
its error routine. This is in DEC's file and would happen on a real KMS11 as well. `MOVB` (90) at byte
2E86 of the file cures it; the error then comes back as SS$_CTRLERR and is logged:

```
$ SET DEFAULT SYS$COMMON:[SYS$LDR]
$ PATCH/ABSOLUTE/OUTPUT=YNDRIVER.EXE YNDRIVER.EXE
PATCH> SET MODE HEX
PATCH> REPLACE/BYTE 2E86=0D0
NEW>   90
NEW>   EXIT
PATCH> UPDATE
PATCH> EXIT
```

The old version ;1 stays. Load the driver after the next boot.

The driver has more errors, found when it was read for the backport: see
YNDRIVER_V47_backport.md, section 2. That document also describes the driver for VMS V4.7.

## 7. DEC's KMS11-X.25 V2.0 for VMS V5

Driver YODRIVER (devices YOA0 to YOA7), firmware `X25.TSK` (LAPB in the KMS11), test program
YO$TEST. Requirements and vector as for the HDLC kit. Use, errors in the driver and
the version for VMS V4.7: YODRIVER_V47_backport.md.

## 8. Open

- DEC's diagnostics for the DMS11 (YM-Z136D-10 and -20; BCRAD and BCRBD for AUTODIN): not found.
- I-frames with the UNIX microcode.
- The DM11-BA's interrupt has not been tested with software.
- UETKMSS00 (UETP for the KMS11) has not been run.
- Connection to a DUP11 or DPV11.
