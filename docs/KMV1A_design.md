<!-- claude/KMV1A_design.md  v1, 2026-12-31 -->
# KMV1A: design and state

`PDP11/pdp11_kmv.c`, `PDP11/pdp11_kmv_rom.mac` (its ROM, source) and `pdp11_kmv_rom.h`
(the same, assembled); device `KMV`, branch `kmv1a`, patch 57. PDP-11 (Q-bus),
MicroVAX I, II and 3900. Off by default.

The KMV1A (also KMV11-A, module M7500) is a computer on a Q-bus module: a DCT11
microprocessor, 32 KB of RAM, 8 KB of ROM, a uPD7201 line controller for one line, an
8254 timer, an 8255 port chip, DMA. The host loads firmware, which is PDP-11 code, into
the RAM and starts it; the firmware does the line protocol. The simulator executes that
code. Without firmware the device does nothing on the line.

## 1. Use

| Command | Meaning |
|---|---|
| `SET KMV ENABLE` | one KMV1A; its self-test runs at power-up |
| `SET KMV DEVICES=n` | 1 to 4 KMV1As; unit `KMVn` is the line of number n |
| `SET KMV SELFTEST=OFF`, `ONCE`, `LOOP`, `EXTENDED` | switches E13-8 and E29-10; `ONCE` is DEC's setting |
| `SET KMVn SPEED=n` | clock of the modem, 300 to 1000000 bit/s (default 56000) |
| `SET KMVn LOOPBACK`, `NOLOOPBACK` | loopback connector H3255 instead of a modem |
| `SET KMV RATE=REAL`, `n` | speed of the DCT11: real, or n of its clocks per CPU instruction |
| `SHOW KMVn LEDS` | the three lights, modem signals |
| `ATTACH KMVn port,Connect=host:port` | the line, point to point, TCP or UDP |

Registers: 20 (octal) bytes, floating (rank 31), two floating vectors (V, V+4), BR4.
VMS calls the board KMV11 and the device `OQA0`. `CONFIGURE` of SYSGEN (V5.5-2, MicroVAX
II with 4 DZ11, DPV11, 2 KMV1A, DHV11) gives the addresses that SIMH uses: 760460 and
760500; `AUTOCONFIGURE` connects `OQA0` and `OQB0`. VMS has no driver for it.

`RATE` is for programs that wait by counting instructions. DEC's diagnostics do: on a
simulated CPU that is much faster than a PDP-11/23 they give up too early. With `RATE=12`
to `20` they run.

## 2. Sources

| Part | Source |
|---|---|
| Board, registers, interrupts, ports | KMV1A User's Guide EK-KMV1A-UG-002, KMV11 Technical Manual EK-KMV11-TM-001, Installation Guide EK-KMV1A-IG-001 (from Ulli) |
| DCT11 | DCT11-AA User's Guide; times: T-11 Engineering Specification Rev. E |
| 7201 | NEC uPD7201 Technical Manual (July 1983) |
| Micro tests in the ROM | descriptions in the listings of CVKMA and CVKMB (1983) |
| Kernel in the ROM | calls and symbol table in CVKMC (section 4) |

Where the manuals disagree with DEC's firmware, the firmware was followed:

- Port A bits 5 and 6 (CCITT 112, 142) are 1 when the signal is on (the User's Guide has both).
- CTS, carrier, data set ready and ring in the 7201's status are 0 when on (inverted).
- After a channel reset the 7201 asks for nothing. The User's Guide says that DMA requests
  are pending until control register 2A is written; DEC's firmware would hang.
- "Transmit buffer empty" is off while an abort is sent.

## 3. The simulated board

- **DCT11**: all instructions, times by address mode, HALT to 172004, no odd address or bus
  traps, eight vectored interrupts. The board's time is counted in clocks of its 6.912 MHz
  oscillator, and timer, bit clock and instructions share it.
- **7201**, bit by bit: HDLC/SDLC (flags, inserted zeros, abort, address search, residue
  codes, CRC), monosync and bisync (CRC-16, CRC-CCITT; the network link only tested with monosync), asynchronous (5 to 8 bits, parity,
  break, x1 to x64), three character FIFO with overrun, latched external/status, vectors,
  priorities, in-service logic. Channel B has only its modem signals, as on the board.
- **8254**: modes 0, 2 and 3 (others count like mode 0), BCD, latch and read back.
- **DMA**: words, 22 address bits, timeout bit, access to the I/O page (registers of other devices).
- **Clock of the line**: the modem's (`SPEED`), or the board's (SCM bit, loopback connector).
- **Between simulators**: HDLC frames as packets with CRC, without flags; byte protocols and
  asynchronous characters as bytes. The frame format is that of the KMS11, DUP11 and DPV11.
- **Idle line with byte protocols**: the sender puts 8 sync characters on the network and stops; the
  receiver goes on with them by itself. A pause after fewer than 8 stops the receive clock, for the last
  character can be data with the same code. (The first version went on after one; if the network was
  late just then, the message got extra characters. About every second run of 200 messages lost one.)

Not simulated: DMA latency and memory refresh; frames whose length is not a multiple of 8
bits go through the loops but not over the network.

## 4. The ROM

DEC's ROM image was not to be found. The ROM here is new PDP-11 code. It has

- initialization, master clear, HALT; write, read and run through BSEL1; maintenance modes
- the micro tests that DEC's diagnostics call by number: 1-11, 13-17, 20-27, 30, 33, 36, 40, 42, 45, 47
- the self-test (tests of table 5-3 in the User's Guide), with the lights
- revision 2 at 160002, checksum
- **a kernel for application firmware**

The kernel was a surprise: no manual mentions it. The firmware in DEC's functional
diagnostic (HDLC and SDLC framing) calls 28 subroutines in the ROM at fixed addresses, from
172044 (`$LDBGT`) to 174042 (`$CKINT`). It is a small version of the communications
executive of DECnet-RSX: processes (LLC, DLC, DDM), control blocks with a function code,
buffer pools, a work queue, short and long timers. What each routine has to do was worked
out from the calls, the tables of the firmware and the names in the listing. The code is new.

Details that the firmware depends on:

- Requests are queued and processed after the last interrupt routine has ended, in order.
- The DDM runs at priority 5; the answer to its caller must come before the modem interrupts it causes.
- A returned buffer goes to a line that waits for one, as a "receive enable" request.
- `C.CNT2` (offset 30) of a fresh buffer is the buffer's length.
- Timers count the ticks of the board's real time clock; the firmware sets its rate and the number
  of ticks between two long timer messages.

**Risk:** firmware that uses other addresses of DEC's ROM, or kernel routines that CVKMC does
not call (allocating a CCB, for example), will not run. That can be added when such firmware turns up.

Making the header after a change of the ROM: `tests/kmv1a/kmvrom.py`.

## 5. Tests (2026-12-31)

| Test | Result |
|---|---|
| DEC VKMAC0 (logic: registers, RAM, DMA, interrupts), 3 passes | 0 errors, "PROM REVISION: 2" |
| DEC VKMBC0 (line controller, clocks, modem signals), internal and connector, 3 passes | 0 errors |
| DEC VKMCA1 (functional, with DEC's HDLC firmware), connector, 3 passes, `RATE` 12 and 20 | 0 errors |
| Two KMV1As over TCP and UDP, own firmware, both directions at once (`kmv_line.py`): HDLC, 8N1, 7E1, monosync | 100 to 200 messages each way, none lost or bad; monosync 15 runs, 6 of them on a loaded computer |
| MicroVAX I, II, 3900 without an operating system (`kmv_vax.py`): DMA in and out through the map, timeout, both interrupts | pass |
| DMA to the registers of another KMV1A (I/O page), and to an address that doesn't exist | pass |
| Self-test: once; extended with and without connector | pass; without connector it stops at test 26, red light |
| VMS V5.5-2 SYSGEN on a MicroVAX II | same addresses |
| SAVE, RESTORE; SET ALL DISABLED on 9 simulators; KMS11 tests; 15 simulators built with make, 4 with CMake (without video) | no findings |

The diagnostics are DEC's (XXDP V2.5) and are not in this branch. With `RATE=REAL` on a fast
simulated CPU they report timeout errors (section 1).

**Not tested:** a VMS or RSX driver with its firmware (none available: see 6), the extended RAM test to its end (more than an hour; it was
skipped by hand), a KMV1A connected to a KMS11, DUP11 or DPV11, bisync with two different
sync characters, more than two boards.

## 6. Software that would use it

DEC sold these for the KMV1A: MicroVAX Driver (SPD 28.23), Driver and Development Tools
(28.24, 28.26), X.25 Link Level Software (28.25, 28.27), and RSX kits (13.41, 13.43, 14.22). With one of
them on one of Ulli's CDs the board could be tested under VMS.

## 7. Changes outside the device

- `scp.c`: `SET <dev> DISABLED` no longer refuses because of a device's own internal units
  (they are disabled units that are active, here the one that runs the DCT11). Attached and
  busy units still prevent it.
- `VAX/vax610_io.c` (MicroVAX I): DMA to memory that doesn't exist is an error of the
  device, not a machine check of the CPU (known issue 275).
