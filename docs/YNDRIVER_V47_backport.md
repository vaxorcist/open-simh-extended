<!-- open-simh-extended/docs/YNDRIVER_V47_backport.md  v3, 2026-12-31 (v3: the programs also handle YODRIVER, see YODRIVER_V47_backport.md; v2: corrected driver for VMS V5) -->
# YNDRIVER (KMS11-HDLC) for VMS V4.7

DEC's KMS11-HDLC V2.0 needs VMS V5.0 or later. Ulli asked on 2026-12-30 for a backport of
its driver to VMS V4.7, as was done with SIDRIVER.

**Result:** the patched driver works under VMS V4.7 on the VAX-11/780 simulator with the
simulated KMS11-B. DEC's installation test passes on all 8 lines, and V4.7 exchanges
frames with VMS V5.5-2 over TCP.

The driver, the test program and the firmware are DEC software from Ulli's disk. The
patched files and the tape are **not** in the fork or the project; they go to Ulli only.
The branch `notes` has the programs that build them, `tools/yndriver_v47/`.

## 1. What was changed

`ynport.py` reads the V5 driver, checks each place before it changes it, and writes the
V4.7 image. The driver has 2935 instructions, and all of its code was read. Not a single
instruction moved.

| Area | Change |
|---|---|
| System routines and cells | 51 addresses of V5.5-2, V4.7 addresses by name |
| SMP | 80 x `BLBC @#SMP$GL_FLAGS` -> `BRW` (always uniprocessor); 29 x IPL from the device lock -> `MTPR #15,#IPL` (hex; BR5) |
| System process | `MMG$AR_SYSPCB` (a pointer) -> address of `MMG$AL_SYSPCB` (the PCB itself) |
| Byte count quota | `EXE$DEBIT_BYTCNT_ALO` -> a routine of 34 bytes appended to the driver: EXE$BUFFRQUOTA, EXE$ALLOCBUF, JIB$L_BYTCNT |
| UCB | 81 offsets of the common part by field name; the driver's own part begins at A4 as before |
| CRB, IDB | 18 and 14 offsets (INTD 50 -> 24, INTD2 88 -> 48, AUXSTRUC 6C -> 10, UCBLST 1C -> 18) |
| Error log entry | 17 offsets: V4.7's header is 20 (hex) bytes shorter, its device name 16 bytes instead of 32 |
| DPT, init table, DDT | V4.7 formats; lock index IOLOCK8 -> fork IPL 8 |
| Image header | that of a V4.7 driver |

IRP, IRPE, timer queue and attention AST blocks are the same in both versions as far as the
driver uses them.

`yntest47.py` changes one byte in YN$TEST.EXE: it asks for LIBRTL 1.14 (V5), V4.7 has 1.13.
The program calls only two routines of LIBRTL, and V4.7 has both.

## 2. Errors in DEC's driver V2.0

They are in the V5 driver as well. The V4.7 version has them corrected, and so has the V5
version of section 6.

| Address in the driver | Error | Effect |
|---|---|---|
| 2C86 | `MOVL` into a cell of one byte | overwrites the error routine: VMS crashes on every error the firmware reports (seen on V5.5-2) |
| 314, 34F, 37B, 39B, 3BB, 3DB, 447, 4AC, 545 | jump to EXE$ABORTIO relative to the address 0 | jump to a random address when no IRP extension can be allocated |
| 2012 | status is read from address 1 of the driver instead of the constant 1 | status depends on the load address, when a request already has its IRP extension |
| DF0, 124F | the same with the codes 1C and 838 | wrong error status |
| 19E0 | IRP extension loaded into R0, used through R9 | reads through an undefined register while a line is shut down |
| 2029 | returns byte count quota that was never charged | quota grows when memory is short |

The first one was seen in a test. The jump was tested on V5.5-2 by making the allocation of
the IRP extension fail from the simulator: the original driver crashes VMS, the corrected one
returns SS$_INSFMEM. The others were found by reading the code.

Not corrected: the reload of the firmware after a power failure (13A4) calls a routine that
restores registers the caller never saved. I expect it to crash; it was not tested.

## 3. Installing

Simulator:

```
SET KMS ENABLE
SET KMS MODEL=KMS11-B
SET TS ENABLE
ATTACH -R TS yndriver_v47.tap
```

VMS V4.7, as SYSTEM:

```
$ MOUNT/FOREIGN MSA0:
$ BACKUP/LOG MSA0:YNV47.BCK/SAVE_SET SYS$SYSROOT:[*...]/NEW_VERSION
$ DISMOUNT MSA0:
$ SET DEFAULT SYS$SYSTEM
$ MCR AUTHORIZE MODIFY SYSTEM/ASTLM=100/BIOLM=100/DIOLM=100/BYTLM=65536
$ RUN SYS$SYSTEM:SYSGEN
USE CURRENT
SET MAXBUF 8204
WRITE CURRENT
EXIT
```

Add `MIN_MAXBUF = 8204` to `SYS$SYSTEM:MODPARAMS.DAT`, so that AUTOGEN keeps the value, and
`$ @SYS$MANAGER:YN$STARTUP` to `SYS$MANAGER:SYSTARTUP.COM`. Reboot.

`YN$STARTUP.COM` (new, not DEC's) connects YNA0 to YNA7 with the CSR 760420 and the vector
340, the values of vax780 with its default 32 DZ11 lines. For others:
`@SYS$MANAGER:YN$STARTUP vector csr`, both octal. `SHOW -O KMS` in SIMH prints them.

Test: `$ @SYS$SYSROOT:[SYSTEST]YN$IVP YNA`

A connection to another system: see KMS11_design.md, section 6.

## 4. Tests

All on vax780 with VMS V4.7, on copies of the disks.

| Test | Result |
|---|---|
| Installation from the tape on a fresh system, reboot, YN$IVP | "tested successfully", 8 lines |
| V4.7 <-> V5.5-2 over TCP, KMUX.TSK with modem control | frames arrive in both directions |
| Program exits with a receive pending; new start | the request is cancelled, the restart works |
| MODEM after INIT (the firmware refuses it) | SS$_CTRLERR, error logged, no crash |
| Partner goes away, then DISCONNECT | pending requests end with 204C, no crash |
| 15 x load, connect, transfer, error, exit | nonpaged pool and quotas unchanged |
| ANALYZE/ERROR | formats the entries of the driver |

## 5. Limits

- Not tested: attention ASTs, read of the firmware memory (SREAD), power failure, the
  hardware diagnostics function, VAXes other than the 11/780, VMS versions other than V4.7.
- The addresses are those of V4.7. Other V4 versions need `ynport.py` with their SYS.MAP
  and SYSDEF.STB.
- UETKMSS00, the kit's UETP test for VMS V5, has not been run and is not on the tape.

## 6. Corrected driver for VMS V5

`ynfix55.py` corrects the six kinds of error of section 2 (15 places) in DEC's
YNDRIVER.EXE V2.0. It needs the original file, not one patched before. The result goes to
Ulli only, as tape `yndriver_v55.tap`:

```
$ MOUNT/FOREIGN MSA0:
$ BACKUP/LOG MSA0:YNV55.BCK/SAVE_SET SYS$COMMON:[SYS$LDR]/NEW_VERSION
$ DISMOUNT MSA0:
```

Then reboot. The older versions of the file stay.

Tested on V5.5-2 (vax780), installed from the tape: YN$IVP "tested successfully" on 8 lines;
RECEIVE and TRANSMIT without carrier return SS$_CTRLERR and are logged, no crash; failed
allocation as described in section 2. The power failure problem is not corrected here either.
