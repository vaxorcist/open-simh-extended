<!-- open-simh-extended/docs/YNDRIVER_V37_backport.md  v1, 2026-12-31 -->
# YNDRIVER (KMS11-HDLC) for VMS V3.7

Ulli asked on 2026-12-31 for DEC's KMS11-HDLC driver V2.0 (VMS V5) on VMS V3.7, after YODRIVER
(`YODRIVER_V37_backport.md`).

**Result:** it works. DEC's test passes on all 8 lines of a simulated KMS11-B on vax780, and V3.7 and
V4.7 exchange frames over TCP. The errors of DEC's driver that are corrected in the V4.7 version
(`YNDRIVER_V47_backport.md`, section 2) are corrected here, too.

**Use `pdp11_kms.c` v5 or later** (`integration` of 2026-12-31): older versions of the simulated KMS11
lose about one HDLC frame in 250, see section 3.

The patched driver, the test program and the firmware are DEC software. They are **not** in the
fork or the project; the tape goes to Ulli only. The programs that build it are on the branch
`notes`, `tools/yndriver_v47/`: `ynport.py`, `yotest37.py`, `mktape37.py` v2, `vms37/`. The differences between
V3.7 and V4.7 are those of `YODRIVER_V37_backport.md`, section 2.

## 1. Installing

Simulator (vax780):

```
SET KMS ENABLE
SET KMS MODEL=KMS11-B
SET TU ENABLE
ATTACH -R TU0 yndriver_v37.tap
```

VMS V3.7, as SYSTEM:

```
MOUNT MTA0: YNV37
COPY MTA0:YNINSTAL.COM []
@YNINSTAL
DISMOUNT MTA0:
```

Set the quotas and MAXBUF as for YODRIVER (`YODRIVER_V37_backport.md`, section 1), unless this is done
already. Add `$ @SYS$MANAGER:YNSTART` to `SYS$MANAGER:SYSTARTUP.COM`, shut down and reboot. Test:

```
@SYS$SYSROOT:[SYSTEST]YNIVP
```

`YNSTART.COM` uses the vector 340 and the CSR 760420, the values of vax780 with its default 32 DZ11
lines. For others: `@SYS$MANAGER:YNSTART vector csr`, both octal.

One KMS11 runs either YNDRIVER with KMUX.TSK or YODRIVER with X25.TSK, not both: call only one of
YNSTART and YOSTART. Both can be installed.

A connection between two systems: `KMS11_design.md`, section 6, with `RUN YNTEST`.

## 2. Tests

On copies of Ulli's VMS V3.7 disk, vax780, `pdp11_kms.c` v5.

| Test | Result |
|---|---|
| Installation from the tape, reboot, start from SYSTARTUP.COM, YNIVP | "tested successfully" |
| YNIVP, 8 runs in a row | same; memory and quotas unchanged |
| 1600 frames on one line, maintenance loop | all received |
| V3.7 <-> V4.7 over TCP, KMUX.TSK with modem control | frames arrive in both directions |
| Program exits with a receive pending; new start and connection | works |
| Partner disappears, then DISCONN | pending request ends with 204C, no crash |
| 2 to 1024 bytes, odd lengths, too | arrive with the right length |
| Forced: no memory; no connection; frame longer than the buffer; MODEM after INIT | right status, no crash |

The firmware refuses receive buffers of odd length (status EF, `ODD_LEN`). It delivers no frames of 1 byte.
V4.7 behaves the same.

Eight lines that send at the same time with the internal clock (56000 bits/s each) give
receiver overruns (ED) and transmitter underruns (EE), on V4.7, too. Measured with v4 of
the simulated KMS11; I think that is too much for the microprocessor, but did not check it further.

Not tested: attention ASTs, SREAD, power failure, other VAXes, other V3 versions, V3.7 against V5.5-2.

## 3. The lost frames

The first YNIVP on V3.7 failed: line 3 did not receive its frame. V4.7 lost frames, too. The cause
was in the simulated DMS11-DA line unit; `KMS11_design.md`, section 4, describes it.
