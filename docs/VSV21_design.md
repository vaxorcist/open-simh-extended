<!-- claude/VSV21_design.md  v6, 2027-01-01 -->
# VSV21: design and state

Device `VSV` (the boards) and `VSL` (their serial lines), branch `vsv21`, patch 58. PDP-11
(Q-bus), MicroVAX I, II and 3900. Off by default.

The VSV21 (module M7656) is a colour graphics controller for the Q22-bus: a 68000 processor, a
Hitachi HD63484 graphics chip (ACRTC), 16 colours of 4096, DMA, NVRAM and four serial ports.
Its ROM contains a self-test, micro-diagnostics and a VT220 emulator, so that it can be the
console terminal of its own computer. DEC's host software loads more programs into it.

**State:** board, screen and terminal work (stage 1). DEC's graphics software (VCP, VIVID,
VSV11 emulation) does not run yet (stage 2, section 7).

## 1. Use

The board as console terminal of a MicroVAX or PDP-11:

```
set vsv enable
set vsv0 nobusinit
set vsv0 host=console
```

The window shows the self-test, after 5 seconds the test picture. Return starts the terminal.

| Command | Meaning |
|---|---|
| `SET VSV ENABLE` | one VSV21 with a window |
| `SET VSV DEVICES=n` | 1 to 4 boards, each with its window; units VSV0 to VSV3 |
| `SET VSVn RESOLUTION=` | `640x480`, `640x240`, `512x512`, `512x256` (switches E48-9, -10) |
| `SET VSVn HOST=CONSOLE`, `LINE` | cable of the host port: console port, or line of VSL |
| `SET VSVn SCALE=n` | size of the window, 1 to 4; it can also be enlarged with the mouse |
| `SET VSVn KEYBOARD=HOST`, `US` | characters of the host system's keyboard (default), or keys by their position as on a US keyboard |
| `SET VSVn NOBUSINIT`, `BUSINIT` | switch E48-8: does a bus reset restart the board? (default: `BUSINIT`) |
| `SET VSVn LOOPBACK` | loopback connectors on the serial ports, for diagnostics |
| `SET VSVn NOVIDEO`, `VIDEO` | close the window, open it again (default: `VIDEO`) |
| `SHOW VSVn STATE` | firmware, LEDs, NVRAM, colours |
| `ATTACH VSVn file` | keeps the NVRAM in a file |
| `ATTACH VSL port` | serial lines over Telnet: board * 3 + 0 host, 1 pointing device, 2 transparent |

Registers: 17772010, 17772020, ...; one floating vector (modulus 10, BR4); `SHOW VSV` shows it.
On the PDP-11 it is 300 if no other device has a floating vector.

**Bus reset (`BUSINIT`, `NOBUSINIT`).** Switch 8 of switchpack E48: what the board does when the computer
resets its Q-bus.

- `BUSINIT` (switch on, default): every bus reset restarts the board. The screen is cleared, the self-test
  runs, the test picture appears after 5 seconds, and a key is needed before it is a terminal again.
- `NOBUSINIT` (switch off): the board ignores the bus reset; the text stays and the terminal keeps working.

A bus reset happens mainly when the computer starts or boots; software can also trigger one (on the PDP-11
with the `RESET` instruction, as many boot programs and diagnostics do). Use `NOBUSINIT` if the
VSV21 is the console, otherwise the self-test picture hides the boot messages until a key is pressed. Use
`BUSINIT` for an ordinary device and for the board's own diagnostics. DEC's Installation Manual calls
"on" the normal position, and recommends "off" only while diagnostics of other modules run with
the VSV21 as console. Switching the computer on always starts the self-test.

**Without a window.** With `NOVIDEO` the board keeps running without a monitor: registers, DMA, interrupts
and serial ports still work. Useful without a display (server, SSH, background service), for DEC's automatic
diagnostics or driver tests, or to see only one of several boards. There is no VSV21 keyboard
then; with `HOST=CONSOLE` the console goes back to the normal SIMH window in the meantime. `VIDEO` opens
the window again with the board's present picture.

**Keyboard version.** The two digits at the bottom of the test picture are the number of the LK201's
national variant (00 US, 01 UK, 08 German ...; list in `HELP VSV`). It can be typed before Return while
the NVRAM is empty. It has no effect in SIMH, because the characters come from the host system's keyboard.

**NVRAM.** On the real board DEC's VCP stores (with /PERMANENT) colours, blinking and monitor timing; speed,
parity, bits and XON/XOFF codes of the serial ports; mode, nationality, bell and autorepeat of the
keyboard; sensitivity of the pointing device (Pocket Service Guide, appendix D). The simulated
firmware keeps only the keyboard version, a valid mark and a checksum, and only the diagnostics'
NVRAM write test stores it. The layout of the other settings is unknown.

**Keyboard.** The terminal takes characters as the host system's keyboard gives them, in any
language. With `KEYBOARD=US` the keys count by their position, for programs that do not understand
national characters: a German keyboard then gives [ ] ; ' for Ü + Ö Ä, and Y and Z change places. F1 Hold Screen, F5 Break, F11 or Esc ESC, F12 backspace; Insert, Delete, Home, End, Page
Up/Down the six editing keys; Num Lock, keypad / * - PF1 to PF4, keypad + the keypad comma.

**Copy and paste.** Dragging with the left button copies the text when the button is released.
Ctrl+Shift+V, Shift+Insert or the middle button paste (on a Mac Command+C, Command+V, too). Pasting
obeys XOFF and XON; any key stops it.

**Pointing devices.** DEC's manuals name three kinds, each with its own driver from the VSV21 software:

| Device | In the simulation |
|---|---|
| Measurement Systems (MSI) joystick, trackball, mouse | yes: the mouse in the VSV21 window sends this device's three-byte data; passes test 20, choice 1, of CZVSWB0 |
| Penny & Giles joystick, trackball, mouse | no |
| DEC tablet VSXXX-AB | no |

A real device or another program can be connected to the port through `VSL`, line board * 3 + 1. So far only the
diagnostics read the port: the VT220 terminal does not know a pointing device, and the cross-hair
cursor comes from DEC's drivers, which are loaded together with VIVID or the VSV11 emulation. Copy
and paste does not use the port.

Decision (Ulli, 2027-01-01): the other two devices wait for DEC's software. Its drivers run on the
board's 68000 and read the serial port directly, and real programs can then test the devices.
Starting points: SIMH's VSXXX-AB of the VAXstations (`VAX/vax_vs.c`) for the tablet, DEC's diagnostic for the
data format of the Penny & Giles; test 20 has a choice for each.

## 2. Sources

- DEC, VSV21 Version 2.0: *User Guide* (AZ-FV70B), *Installation Manual* (AZ-FV71B), *Software
  Installation Guide* (AA-FV66B), *Programmer's Guide* (AA-FV67D), *Pocket Service Guide*
  (EK-VSV21-PSG-003), *Release Notes* (AV-HU85A); gunkies.org, "VSV21 Graphic System"
- Listing of DEC's diagnostic CZVSWA0, and the programs CZVSWB0 (XXDP) and NAVVA (MicroVAX
  Diagnostic Monitor)
- Hitachi U75, *HD63484 ACRTC User's Manual* (1985)

No dump of the ROM and no kit of DEC's VSV21 software is known.

## 3. Structure

| File (`PDP11/`) | Content |
|---|---|
| `pdp11_vsv.c`, `.h` | registers, packets, DMA, interrupts, micro-diagnostics, NVRAM, colours, serial ports, window |
| `pdp11_vsv_vt.c` | VT220 terminal, keyboard, copy and paste |
| `pdp11_vsv_font.h` | characters: public domain font 6x10 of the X Window System and own ones, not DEC's |
| `hd63484.c`, `.h` | ACRTC with all drawing and data commands; usable for other devices |
| `pdp11_vsv_cpu.c` | 68000: Musashi, as in AltairZ80 (unchanged), for programs that the host loads |

The functions of the ROM are new C code ("high level emulation"). Drawing commands and 68000
programs of the host are really executed.

`sim_video` (SDL2) has additions that existing devices do not use unless they ask for them
(`SIM_VID_WINDOW_INPUT`): every window has its own input queue, typed characters in the
host's language, mouse position, clipboard, shape of the dots, sharp scaling. So a VSV21 works beside a
VCB01. `sim_console` has two hooks that join the console to a device (`HOST=CONSOLE`).

## 4. Host interface, as the diagnostics show it

- Status register: 15 SVL (status valid), 14 ERR (board was reset), 13 PRY (parameter ready), 12 CRY
  (controller ready). After a reset D000 hex. CRY is off while a parameter waits (A000 exactly).
  Any write to the command or parameter register clears ERR.
- Command 1400 + bits enables interrupts: bit 1 when a parameter is ready, bit 0 when the
  controller is ready.
- Packets: type and word count, then words. Type 10 octal: identification ("V2.0SIM"), 11: result
  of a micro-diagnostic, 176: fatal error, exactly 9 words, 177: error, exactly 2 words.
- Buffer descriptor: length in words in the high byte and address bits 16 up in the low byte, then the
  low address. DMA command: opcode, high address, low address, length in bytes, RAM page (4096 bytes).
- Addresses on the board: NVRAM 008000, DUART A00020, colour table A00060 to A0007E.

**Assumptions**, because nothing known shows them: place and size of the RAM (010000, 512 KB),
contents of the error packets, type of the packet after a DMA (2), default colours.

## 5. Tests (2027-01-01)

| Test | Result |
|---|---|
| CZVSWB0 (PDP-11/73), automatic tests, with and without interrupts, 3 passes | 0 errors |
| CZVSWB0, operator tests 17 to 22 (NVRAM, 8 pictures, keyboard, pointing device) | 0 errors |
| NAVVA in the MicroVAX Diagnostic Monitor (MicroVAX II), tests 1 to 15, user and service mode | passed |
| ACRTC, 39 checks against Hitachi's manual (`tests/vsv21/actest.c`) | passed |
| `vttest`: cursor, screen, character sets, reports, insert and delete | correct, checked by eye |
| VMS V5.5-2 on the MicroVAX II with the VSV21 as console: boot, login, EDT, Break | works; VMS recognizes a VT200 |
| Pasting 41 lines (2900 characters, with umlauts) into EDT; copying | every line correct |
| 2 boards, 4 resolutions, NVRAM file, SAVE and RESTORE, VCB01 beside the VSV21 | works |
| VAXstation 3100 M30 (SPX window): self-test before and after the changes to `sim_video` | same picture (one digit of the network test differs) |
| makefile: pdp11, microvax1, microvax2, microvax3900, vaxstation3100m30, vaxstation4000m60, infoserver100, vax780, pdp8, altairz80; CMake: pdp11, vax, microvax1, microvax2, vax780 | build |

Not tested: VSV21 on a running MicroVAX I or 3900, RSX, Windows and macOS.

CZVSWB0: answer 172010 and the vector of `SHOW VSV` (the program proposes 320); tests 12 to 16
need `LOOPBACK`; for the keyboard and pointing device tests `SET THROTTLE 500K`, because the
program waits by counting instructions.

## 6. Limits

- The terminal has no VT52 mode, 132 columns, double size characters or SET-UP.
- Characters and the test picture are similar to DEC's, not the same; DEC's logo is left out.
- Zoom, pan and split screens of the ACRTC were not seen in use by DEC's programs.

## 7. Next: VIVID

Needed is DEC's kit, or a dump of the board's ROM (2027-01-01: Ulli has found someone who says he has the RSX
version):

- VMS: *MicroVAX VSV21 Support Software* (SPD 28.20)
- RSX-11M, M-PLUS, Micro/RSX: *VSV21* software (SPD 13.65)

Files that show the right kit: `KERNEL.V21`, `VIVID.V21`, `VS11EM.V21`, `VCP`, `VSDRIVER`,
`VSDRV.MAC`. They contain the 68000 programs that DEC loads into the board; they will show
what the ROM must provide, and settle the assumptions of section 4. Then also: Penny & Giles devices and
the tablet VSXXX-AB (section 1).
