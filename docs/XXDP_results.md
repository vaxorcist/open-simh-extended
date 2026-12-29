<!-- open-simh-extended/docs/XXDP_results.md  v1, 2026-12-29 -->
# DEC's XXDP+ diagnostics on the simulated devices

Run on 29-Dec-2026 with Ulli's XXDP+ disk (programs of September 1981), `integration`
79602672. Nothing has been fixed yet. Harness: `tests/xxdp/`. Test numbers of the DR>
programs are decimal, of the older ones octal.

| Device | Programs | Result |
|---|---|---|
| PCL11-B | CZPLB, CZPLA | pass |
| M9312 ROMs | CZM9B | pass with 248F1, 616F1, 446F1 |
| DMP11 | CZDMT 8-34 | 21 of 27 pass; fail 11, 15, 23, 24, 29, 30 |
| DMV11 | CZDMT | 1-7 pass; 8-34: 20 of 27 with the patch below; fail 8, 9 (firmware), 15, 23, 24, 29, 30 |
| DMV11 | CVDMA-E | not usable: 6502 firmware |
| DMR11 | CZDMI | 1, 3 pass; 2 reads the ROM; 4-17 fail |
| DMC11 | CZDMC, E, F, G, H | CZDMC 1-26 pass; CZDMH fails in test 1; the rest needs the microprocessor |
| DU11 | CZDUA-F | all fail: 36, 100, 74, 251, 3141, 5486 errors |
| DUV11 | CZDUQ-V | all fail: 5, 14, 530, 100, 100, 1484 errors |
| KMC11 | CZKCA-G | CZKCC 1-25 pass, 26 fails; the rest needs a microprocessor |
| DUP11 | CZDPB-E | B: fail 3, 137, 141-147, 150, 151; C: fail 1-14, no end; D, E hang |
| DPV11 | CVDPV | internal loop: pass 1, 3, 6; fail 2, 4, 5, 7-11, 15-43 (12-14 not run) |

## Findings to look at

1. **DU11/DUV11, maintenance modes:** characters shifted by one bit (000025 becomes
   000053 or 000013), TXCSR bit 10 (MAINT DATA) one step off, no sync after two sync
   characters with 5 bits. Conclusion, not proven: the bit is taken at the wrong clock edge.
   CZDUA PC 004112: a write-only register should read back differently.
2. **DMC11/DMR11, LU LOOP:** the STRT is sent but never received (trace of CZDMI 6).
   CZDMH test 1 probably fails for the same reason.
3. **DMR11:** no answer after the Halt command, DMR mode bit missing in the base table
   (4); write modem, 000 written, 100 read (7).
4. **DMP11/DMV11:** 15: after a second mode definition RDI comes instead of RDO;
   23, 30: control command with key 3 (start) to a tributary, no output; 24: status
   slot 1 should be the tributary address (143), is 0; 29: slot 2 should be 100220,
   is 0. DMP11 only: 11: error 120, the program waits on.
5. **KMC11, CZKCC 26:** a byte written to an odd address (160125, 160127) lands in the
   low byte.
6. **DUP11, DPV11:** no bit or character level in the maintenance modes, no SDLC.

## Setup notes

- DUV11: `SET DUV0 CONNECTOR=H315`, `ATTACH DUV0 LOOPBACK`; the programs assume 160010,
  software switch register 1 makes them ask. DU11: `ATTACH DU0 LOOPBACK`.
- CZDMT for the DMV11 starts the board's firmware (301 in BSEL1) before every test.
  To skip it: at the `DR>` prompt Ctrl-E, `DEPOSIT 4740 000420`, `CONTINUE`.
  On the DMP11 start at test 8 (`STA/TESTS:8-34`): 2-7 read the ROM and crash.
- DUP11: `SET DUP VECTOR=300`, `DEPOSIT SR 1`, answer the questions, `DEPOSIT SR 0`.
- M9312: all four boot ROM sockets must answer, else CZM9B halts at 10 (bus time-out).
  It prints "COULD NOT DETERMINE POWER-FAIL VECTOR ADDRESS": the board's power-fail
  switches are not simulated.
