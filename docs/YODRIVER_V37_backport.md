<!-- open-simh-extended/docs/YODRIVER_V37_backport.md  v2, 2026-12-31 (v2: tested again with pdp11_kms.c v5) -->
# YODRIVER (KMS11-X.25) for VMS V3.7

Ulli asked on 2026-12-31 for DEC's KMS11-X.25 driver V2.0 (VMS V5) on VMS V3.7, after the version
for V4.7 (`YODRIVER_V47_backport.md`).

**Result:** it works. DEC's test passes on all 8 lines of a simulated KMS11-B on vax780, and V3.7 and
V4.7 exchange X.25 link level (LAPB) frames over TCP. The five errors of DEC's driver that are
corrected in the V4.7 version are corrected here, too.

The patched driver, the test program and the firmware are DEC software. They are **not** in the
fork or the project; the tape goes to Ulli only. The programs that build it are on the branch
`notes`, `tools/yndriver_v47/`: `ynport.py` (last argument `3.7`), `yotest37.py`, `mktape37.py`, `vms37/`.

## 1. Installing

Simulator (vax780):

```
SET KMS ENABLE
SET KMS MODEL=KMS11-B
SET TU ENABLE
ATTACH -R TU0 yodriver_v37.tap
```

VMS V3.7, as SYSTEM. The tape is an ordinary ANSI tape, not a BACKUP save set:

```
MOUNT MTA0: YOV37
COPY MTA0:YOINSTAL.COM []
@YOINSTAL
DISMOUNT MTA0:
SET DEFAULT SYS$SYSTEM
RUN AUTHORIZE
MODIFY SYSTEM/ASTLM=100/BIOLM=100/DIOLM=100/BYTLM=65535
EXIT
RUN SYSGEN
USE CURRENT
SET MAXBUF 8204
WRITE CURRENT
EXIT
```

Add `$ @SYS$MANAGER:YOSTART` to `SYS$MANAGER:SYSTARTUP.COM`, shut down and reboot. Then the test:

```
@SYS$SYSROOT:[SYSTEST]YOIVP
```

VMS V3 allows 9 letters and digits in a file name. The names on the tape:

| Tape | DEC's name | Goes to |
|---|---|---|
| YODRIVER.EXE | same | SYS$SYSTEM |
| X25.TSK | same | SYS$SYSTEM |
| YOTEST.EXE | YO$TEST.EXE | [SYSTEST] |
| YORESULT.DAT | YO$RESULT.DAT | [SYSTEST] |
| YOSTART.COM, YOIVP.COM, YOCMDS.DAT, YOINSTAL.COM | new, not DEC's | SYS$MANAGER, [SYSTEST] |

`YOSTART.COM` uses the vector 340 and the CSR 760420, the values of vax780 with its default 32
DZ11 lines. For others: `@SYS$MANAGER:YOSTART vector csr`, both octal; `SHOW -O KMS` shows them.

A connection between two systems: `YODRIVER_V47_backport.md`, section 5, with `RUN YOTEST`.

## 2. Differences between V4.7 and V3.7 that the driver needs

| Item | V3.7 | V4.7 |
|---|---|---|
| UCB offsets | own table in `ynport.py` | |
| IDB$L_UCBLST | 14 | 18 |
| PCB$L_PHD, PCB$L_JIB, JIB$L_BYTCNT | 64, 78, 10 | 6C, 80, 20 |
| Size of an I/O request packet | A0 | A8 and more |
| DPT version | 3 | 4 |
| DDT offset 24 | size of the function table | cloned UCB routine; the size is at 28 |
| IPL of SYNCH and the timer | 7 | 8 |
| EXE$ALONONPAGED | destroys R3 | keeps R3 |

Two small routines are appended to the driver for the last two. The DDT difference made SYSGEN crash
the system at the first CONNECT, until `ynport.py` moved the size.

The test program: header version 0204, link flags and section descriptors as V3's linker
writes them, VMSRTL in place of LIBRTL (LIB$GET_INPUT 508, LIB$TPARSE B58), and entries of 56
bytes, not 64, in the list of shared libraries.

## 3. Tests

On copies of Ulli's VMS V3.7 disk, vax780.

| Test | Result |
|---|---|
| Installation from the tape, reboot, start from SYSTARTUP.COM, YOIVP | "tested successfully" |
| YOIVP, 5 runs in a row | same; memory and quotas unchanged |
| V3.7 <-> V4.7 over TCP with modem control | frames arrive in both directions |
| Program exits with a receive pending; new start and connection | works |
| Partner disappears | error count of YOA0 is 1; quotas return; no crash |
| 1, 2, 129, 500 and 1024 bytes, lines 0 and 7, maintenance loop | received text same as sent |
| Forced: INIT answered by a connection; no memory; no connection; frame too long | right status, no crash |
| YOIVP with `pdp11_kms.c` v5, 4 runs | "tested successfully" |
| V4.7 drivers built with the changed `ynport.py` | byte for byte as before |

Not tested: attention ASTs, SREAD, power failure, other VAXes, other V3 versions, V3.7 against V5.5-2,
VAX-11 PSI. SYE counts entries of an unknown type but does not list YOA0 by name.

## 4. EXIT with an open connection

After EXIT with the line still connected, the next command can end with "Improperly
handled condition". DEC's original driver and program do the same on V5.5-2. The cause was not
looked for. `DEINIT` the line before EXIT.

## 5. DEC's own support in V3

Table E-1 of the V3 DECnet manual (scan from Ulli) names two KMS11 lines: KMX (KMS11-BD/BE) and KMY (KMS11-PX),
both "with X.25 level 2 microcode", for VAX-11 PSI only, not for DECnet-VAX. The table names
no drivers. SYSGEN of V3.7 knows the KMS11, but its disk has no driver for it.
