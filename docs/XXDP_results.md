<!-- open-simh-extended/docs/XXDP_results.md  v3, 2026-12-30 (v3: KMS11; v2: results after the fixes, patch 53; v1: first run) -->
# DEC's XXDP+ diagnostics on the simulated devices

Run on 29-Dec-2026 with Ulli's XXDP+ disk (programs of September 1981). "Before" is
`integration` 79602672, "now" is 1a002448 (branch `xxdp-fixes`, known issues 257-273).
Run them again with `tests/xxdp/sync.py`. Test numbers of the DR> programs are decimal,
of the older ones octal.

| Device | Programs | Before | Now |
|---|---|---|---|
| DU11 | CZDUA-F | all fail (36 to 5486 errors) | pass |
| DUV11 | CZDUQ-V | all fail (5 to 1484 errors) | pass |
| DMR11 | CZDMI | 1, 3 pass; 4-17 fail | 1, 3-19 pass; 2 reads the ROM |
| DMC11 | CZDMH | fails in test 1 | pass |
| DMP11 | CZDMT 8-34 | 11, 15, 23, 24, 29, 30 fail | pass; 2-7 read the ROM |
| DMV11 | CZDMT 1-34 | 8, 9, 15, 23, 24, 29, 30 fail | pass except 8, 9 (firmware) |
| DUP11 | CZDPB-E | B, C fail; D, E hang | pass |
| DPV11 | CVDPV 1-43 | 1, 3, 6 pass | pass: internal loop, RS423 and RS422 connector |
| KMC11 | CZKCC | 26 fails | 1-26 pass; the rest needs the microprocessor |
| KMS11 | CZDMR-E, CZDMS-D | not run | pass (M8203) |
| KMS11 as KMC11 | CZKCA, C, D | not run | pass, except CZKCA 65, CZKCC 63, 132: see `KMS11_design.md` |
| PCL11-B | CZPLB, CZPLA | pass | pass |
| M9312 ROMs | CZM9B | pass with 248F1, 616F1, 446F1 | not run again |

Not usable: CVDMA-E (6502 firmware of the DMV11); CZDMC, E, F, G after CZDMC 26 and
CZKCD-G (microprocessor).

## Setup notes

- DUV11: `SET DUV0 CONNECTOR=H315`, `ATTACH DUV0 LOOPBACK`. DU11: `ATTACH DU0 LOOPBACK`
  and `SET DU VECTOR=770`: the programs expect it there.
- CZDMI test 8 loops for ever because the DRS monitor of this disk destroys R0. Two NOPs at
  31444 and 31446 skip that subtest.
- CZDMI test 10 measures the board's program timer against the CPU. It needs
  `SET THROTTLE` and sometimes fails when the host is busy.
- CZDMT for the DMV11 starts the board's firmware (301 in BSEL1) before every test.
  To skip it: at the `DR>` prompt Ctrl-E, `DEPOSIT 4740 000420`, `CONTINUE`.
- CZDMT test 11 (DMP11) takes the PSW of its interrupt vectors from a wrong address. On the
  simulated 11/40 the PSW is invalid. `sync.py` corrects the four instructions in memory.
- DUP11: `SET DUP VECTOR=300`, `DEPOSIT SR 1`, answer the questions, `DEPOSIT SR 0`.
- M9312: all four boot ROM sockets must answer, else CZM9B halts at 10 (bus time-out).

## Other checks of the fixes

- DECnet between two VMS V3.7 nodes on vax780: DMC11, DMR11, DMP11 point-to-point and
  multipoint: files copied both ways, circuit off and on, no line errors.
- DECnet-VAX V1 over DMC11 (two nodes), and DMC11 and DMR11 not attached: as before.
- `tests/dmv11_boot`, `tests/loopback`, `tests/duv11`: pass; skipped where DEC's ROM or loader
  files are needed.
- Not tested: VMS V4 DECnet (the V4.7 disk at hand has no DECnet license), DMV11 under VMS,
  RSX and ULTRIX.
