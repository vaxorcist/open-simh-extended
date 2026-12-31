<!-- open-simh-extended/docs/YODRIVER_V47_backport.md  v1, 2026-12-31 -->
# YODRIVER (KMS11-X.25) for VMS V4.7

DEC's KMS11-X.25 V2.0 needs VMS V5.0 or later. Ulli asked on 2026-12-31 for a test with the
simulated KMS11 and for a backport of its driver to VMS V4, as with YNDRIVER (KMS11-HDLC).

**Result:** the original kit works on VMS V5.5-2 with the simulated KMS11-B, and the patched
driver works on VMS V4.7. DEC's installation test passes on all 8 lines of both, and V4.7 and
V5.5-2 exchange X.25 link level (LAPB) frames over TCP.

The driver, the test program and the firmware are DEC software from Ulli's disk. The patched
files and the tapes are **not** in the fork or the project; they go to Ulli only. The branch
`notes` has the programs that build them, `tools/yndriver_v47/`: `ynport.py`, `yntest47.py` and
`ynfix55.py` handle both drivers.

## 1. What was changed

YODRIVER is a sister of YNDRIVER: 2717 of its 3031 instructions are the same. All of its other
code was read, too. The changes for V4.7 are those of YNDRIVER_V47_backport.md, section 1:

| Area | Number |
|---|---|
| Addresses of system routines and cells | 50 |
| SMP branches, IPL of the device lock | 85, 32 |
| Offsets in UCB, CRB, IDB, error log entry | 83, 18, 14, 17 |
| Quota routine appended to the driver | 5 calls |
| System process, DDT, DPT, init table, image header | as YNDRIVER |

Each place that is patched in YNDRIVER is also patched at the same instruction of YODRIVER;
this was checked by program. YO$TEST.EXE needs the one byte for LIBRTL 1.13, as YN$TEST.EXE.

## 2. Errors in DEC's driver V2.0

Corrected in the V4.7 version and in the corrected V5 version:

| Address in the driver | Error | Effect |
|---|---|---|
| 314, 34F, 37B, 39B, 3BB, 3DB, 447, 4AC, 545 | jump to EXE$ABORTIO relative to the address 0 | crash when no IRP extension can be allocated |
| 210A, E40 | status read from address 1 or 124 of the driver instead of the constant | wrong status |
| 2121 | returns byte count quota that was never charged | quota grows when memory is short |
| 2807 | INIT answered by a connection: the request stays in the UCB, its status is not set | INIT fails with 54, the line stays blocked (2C4) |
| 2D63 | the fork routine returns after a statistics request, with other requests still in its queue | they wait for the next interrupt |

The first and the fourth were tested on V5.5-2 and V4.7 by changing a register at a breakpoint: DEC's
driver fails as described, the corrected ones work. The others were found by reading the code.

The errors of YNDRIVER at 2C86 (error routine overwritten) and 19E0 are not in YODRIVER.

Not corrected: the reload of the firmware after a power failure, as in YNDRIVER (here 13E7).

## 3. Installing on VMS V4.7

Simulator:

```
SET KMS ENABLE
SET KMS MODEL=KMS11-B
SET TS ENABLE
ATTACH -R TS yodriver_v47.tap
```

VMS V4.7, as SYSTEM:

```
MOUNT/FOREIGN MSA0:
BACKUP/LOG MSA0:YOV47.BCK/SAVE_SET SYS$SYSROOT:[*...]/NEW_VERSION
DISMOUNT MSA0:
SET DEFAULT SYS$SYSTEM
MCR AUTHORIZE MODIFY SYSTEM/ASTLM=100/BIOLM=100/DIOLM=100/BYTLM=65536
RUN SYS$SYSTEM:SYSGEN
USE CURRENT
SET MAXBUF 8204
WRITE CURRENT
EXIT
```

Add `MIN_MAXBUF = 8204` to `SYS$SYSTEM:MODPARAMS.DAT` and `$ @SYS$MANAGER:YO$STARTUP` to
`SYS$MANAGER:SYSTARTUP.COM`. Reboot. Then the test:

```
@SYS$SYSROOT:[SYSTEST]YO$IVP YOA
```

`YO$STARTUP.COM` (new, not DEC's) uses the CSR 760420 and the vector 340, the values of vax780
with its default 32 DZ11 lines. For others: `@SYS$MANAGER:YO$STARTUP vector csr`, both octal.

One KMS11 runs either YNDRIVER with KMUX.TSK or YODRIVER with X25.TSK, not both.

## 4. Corrected driver on VMS V5

```
MOUNT/FOREIGN MSA0:
BACKUP/LOG MSA0:YOV55.BCK/SAVE_SET SYS$COMMON:[SYS$LDR]/NEW_VERSION
DISMOUNT MSA0:
```

(tape `yodriver_v55.tap`), then reboot. DEC's version ;1 of the file stays.

The kit's `SYS$STARTUP:YO$STARTUP.COM` has the vector 330; change `%O330` to `%O340` in all 8
lines (vax780 with 32 DZ11 lines), as for the HDLC kit.

## 5. A connection between two systems

Commands of YO$TEST; IVPFIRM.TSK or X25.TSK in the default directory. PA and SA are the two
link addresses: exchange them on the other side (`PA=1/SA=3`).

```
ASSIGN YOA0:
LSTART IVPFIRM.TSK
MODEM/W=1
INIT 0/MODE=1/PA=3/SA=1/W=1
ENABLE 0
CONNECT 0/W=5
RECEIVE 0
TRANSMIT 0/W=2
```

- After `MODEM` the firmware wants a carrier: INIT needs the other simulator to be connected
  already. Otherwise it reports F5, INIT ends with a timeout (22C), and the driver resets the
  KMS11 with all lines. Without `MODEM`, INIT works at any time.
- `MODE=3` selects the internal clock: a line then only hears itself.
- CONNECT without a partner ends with KMS status F8 after the retries.

## 6. Tests

All on vax780, on copies of the disks.

| Test | Result |
|---|---|
| V5.5-2, DEC's original driver: YO$IVP, 7 runs in a row | all "tested successfully", no retries |
| V4.7: installation from the tape on a fresh system, reboot, YO$IVP; 7 runs in a row | same |
| V5.5-2, corrected driver from the tape, reboot, YO$IVP | "tested successfully" |
| V4.7 <-> V5.5-2 over TCP with modem control | frames arrive in both directions |
| Program exits with a receive pending; new start and connection | works |
| Frames of 1, 2, 129, 500 and 1024 bytes on lines 0 and 7 | byte counts right, no errors |
| 16 x load, connect, transfer, exit | nonpaged pool and quotas unchanged |
| Forced errors, see section 2 | corrected drivers work |

The test found an error in the simulated line unit, corrected in `pdp11_kms.c` v4: see
KMS11_design.md, section 4.

Not tested: attention ASTs, SREAD, power failure, VAXes other than the 11/780, VMS versions other
than V4.7 and V5.5-2, a connection to other X.25 software.
