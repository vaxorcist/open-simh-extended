<!-- open-simh-extended/docs/KMS11_design.md  v1, 2026-12-30 -->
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
| DMS11-DA | **no manual found**: worked out from published UNIX (System V) microcode for the KMS11 |

The UNIX microcode was used only to learn the registers and for a
private test (section 5). Nothing of it is in the fork or in this branch.

DMS11-DA registers on the microprocessor's IBUS and OBUS:

| Reg. | Read | Write |
|---|---|---|
| 10 | register of the selected chip | same |
| 11 | line number in bits 6-4 | same |
| 12 | chip register 0-7 in bits 7-5, bit 4 write | same, bit 0 resets the chip |
| 13 | signals: 0 RDA, 1 RSA, 2 RX active, 4 TBMT, 6 TX active, 7 underrun | not known |
| 14 | enables | 0 RX, 4 TX enable; 7-5: 0 modem clock, 2, 3 step on/off, 4 internal clock, 6, 7 loop on/off |
| 15 | not known | not known |
| 16 | transmitters ready, line 0 is bit 7 | |
| 17 | receivers ready, line 0 is bit 7 | |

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
- **Modem signals**: data set ready and carrier are on while the line is connected,
  clear to send follows request to send. RING is only simulated for the test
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

## 5. Tests

| Test | Result |
|---|---|
| CZDMR-E, CZDMS-D (M8203 static tests, named in the KMS11-P manual) | no errors |
| CZKCD (jumps) | pass |
| CZKCA | pass, except 65 (forced power fail) |
| CZKCC | pass, except 63 and 132 |
| `kms_test.py`: frames of 2 to 1024 bytes, KMS11-B and KMS11-P, HDLC and byte protocol, TCP | pass; HDLC with UDP, too |
| UNIX LAPB microcode on two lines of a KMS11-B | loads, runs, exchanges SABM, UA and DM frames |
| CZPLB (PCL11-B) with the KMS enabled: shared interrupt | pass |

CZKCA 65 and CZKCC 132 let the microcode force a power failure of the computer (AC LO);
that bit does nothing in the simulator. CZKCC 63 has the KMC11 write into
its own SEL6 with an NPR and expects a value that I can't explain.

CZKCE, F and G need the older line units M8201 and M8202.

Run them with `tests/kms11/kms_test.py` and `tests/kms11/xxdp_kms.py`.

## 6. Open

- DEC's VMS V5 software (Ulli has it): driver, microcode and the DM11-BA's vector.
- Then the backport of the driver to VMS V4.7.
- DMS11-DA: register 15 and writing register 13; I-frames with DEC's or the UNIX
  microcode; the DM11-BA has not been tested with software.
- Connection to a DUP11 or DPV11.
