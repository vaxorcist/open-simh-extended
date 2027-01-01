<!-- open-simh-extended/README.md  v56 (v56: branch boot-offline-warning: BOOT warns if the drive is not ready; v55: branch vax780-blowers: sounds of the VAX-11/780; v54: branch vsv21: VSV21 graphics controller; v53: KMV1A: runs DEC's driver and X.25 software for VMS; v52: branch kmv1a: KMV1A programmable communications controller; v51: KMS11: no more lost frames with DEC's KMS11-HDLC V2.0; v50: KMS11: runs DEC's KMS11-X.25 V2.0; v49: SHOW ENABLED shows the enabled units, too; v48: KMS11: DMS11-DA line unit by its option description; v47: KMS11: runs DEC's KMS11-HDLC V2.0 for VMS V5; v46: branch kms11: KMS11 synchronous communications processor; v45: branch vax750-boot-smallmem: 256K, 512K and 768K of memory on the vax750 and vax780, BOOT alone on the vax750; v44: branch set-all-disabled: SET ALL DISABLED and SHOW ENABLED; v43: branch xxdp-fixes: DEC's XXDP diagnostics pass on the synchronous interfaces; v42: SET PCL SPEED; v41: XPDRIVER and DECnet over the PCL11; v40: PCL11-B corrected with DEC's diagnostics; v39: branch pcl11: PCL11-B Parallel Communications Link; v38: branch dmc-unattached: a DMC11 that is not attached; v37: branch fload-message: FLOAD reports the bytes loaded; v36: branch uba-odd: Unibus DMA to odd addresses; v35: SET CPU VMB= on all VAXen whose BOOT starts VMB, branches io-abort (a cancelled disk or tape transfer) and vmb-option; v34: branch bad-block: the bad block table fills the whole last track; v33: Ulli's T10 on a 4-core host; v32: the multiprocessing paragraph brought up to date (step S9): hosts, interprocessor interrupts, breakpoints, user guide; v31: SET CPU MPIDLE for MP=TURNS; v30: MP=PROCESSES on the VAX 6600 too, the time window (MPWINDOW); v29: MP=PROCESSES on the VAX 8300 (VMS V4.7 multiprocessing) and with VMS V4.7 on the 8800; v28: MP=PROCESSES runs VMS V5.5 SMP on the VAX 6200-6500 too (with the FV64A), debug file per CPU process; v27: MP=PROCESSES runs VMS V5.5 SMP on the VAX 8800 family; v26: multiprocessor VAXen: SET CPU MP=PROCESSES (experimental, first steps), branch mp-processes; v25: vax6000: a DWMBA/DWMBB only with VAXBI devices, SET XBI DISABLED; v24: up to six DEMNAs (EX, EXB-EXF); v23: vax6000: DEMNA XMI Ethernet adapter (EX); v22: vax6000: tapes on the KDM70 (KDMT-KDMDT, TA81/TA90); v21: new simulator vax6000 (VAX 6200, 6300, 6400, 6500, 6600; FV64A vector processors; MS62A/MS65A memory; DWMBA/DWMBB with the VAXBI devices; KDM70; native console; VMS V5.5 SMP); shared SSC module; branches ssc-shared, vax6000; v20: SET CPU PRIMARY: another CPU of a VAX 8800/8820-8840 as the primary; v19: the two generations Nautilus and Polarstar, VAX 8810, 8820N/8810N; v18: VAX 8820/8830/8840 models of vax8800; v17: VAX 8800 with two NBIs and four VAXBIs; v16: new simulator vax8800 (VAX 8500/8550/8700/8800, two CPUs, NBI, VAXBI devices, console storage); branches bi-shared, vax8800; v15: VAX 8200/8300 battery-backed watch chip, no date prompt at every boot; branch ka820-toy; v14: VMS SHUTDOWN from the KDB50 no longer hangs at OPCCRASH (crash dump of physical page 0); branch rq-map0; v13: a saved KA820 EEPROM image (DEC's EBUCA EEPROM.IMA) attaches as it is, the console RCX50 as the diagnostics check it; v12: VAX 8200 runs DEC's VAX Diagnostic Supervisor (EVSBA, EBKAX); branch ka820-vds; v11: HELP and SHOW checked for every PDP-11 and VAX simulator; branch help-show; v10: v10: loopback test connectors and maintenance loops; branch loopback; v9: DECnet-RSX runs on every SIMH synchronous device of a Unibus PDP-11 (KMC11, DMP11, DU11 fixes); branch rsx-sync; v8: DU11/DUV11 with BOOT DUn/DUVn; branch list brought up to date (m9312-roms ... duv11); v7: DMC11 switch packs and remote load detect; v6: DMP11 and DMR11 switch packs and boot, HELP BOOT, RQ XTIME, topic branches rq-xtime, help-boot, dmp-dmr-boot; v5: SET DMVn PROGRAM; v4: VMS V4.7 loads a PDP-11 over the DMV11; v3: DMV11 switch packs and MOP boot of the PDP-11; all topic branches listed; v2: VAX 8200/8300 VAXBI devices: second CPU, DMB32, KDB50, DEBNA, KLESI-B, VAXBI-only mode; branches; v1: integration branch: fork introduction above the Open SIMH README) -->
# open-simh-extended

**A fork of [Open SIMH](https://github.com/open-simh/simh) with new devices and
features for the DEC simulators.**

This repository is based on Open SIMH (commit 87eb7d5). Its `master` branch is
kept identical to Open SIMH; the additions are on separate branches, one per
topic, so that each can be offered back to Open SIMH as its own pull request.
This branch, `integration`, has all of them together.

The work is by Ulli (vaxorcist), developed with Claude (Anthropic).

## What's added

- **DMV11 and DMP11** synchronous communications controllers (Qbus MicroVAXen,
  Unibus VAXen, PDP-11), with DDCMP multipoint: control station and up to
  12 (DMV11) or 32 (DMP11) tributaries. Tested with VMS V3.5–V4.7 DECnet.
  The DMV11 and DMP11 have their switch packs (`SET DMVn MODE`, `TRIBUTARY`,
  ..., `SHOW DMVn SWITCHES`) and, in the PDP-11 simulator, the primary MOP
  boot (`BOOT DMVn`/`BOOT DMPn`, remote load detect, invoke primary MOP);
  VMS V4.7 `NCP LOAD NODE` loads a PDP-11 over a DMV11, a secondary loader
  or (`SET DMVn PROGRAM=SYSTEM`) the load file itself.
- **DU11/DUV11** single line synchronous interfaces (`DU` on the Unibus,
  `DUV` on the Qbus: PDP-11, MicroVAX I, MicroVAX II, MicroVAX 3900),
  modelled from DEC's manuals, maintenance modes bit by bit; DDCMP to any
  of SIMH's synchronous devices. `BOOT DUn`/`BOOT DUVn` on the PDP-11 runs
  DEC's own SECDUV/TERDUV down-line load chain.
- **DECnet-RSX** (RSX-11M-PLUS V4.6) runs on every synchronous device SIMH
  has for a Unibus PDP-11: DMC11, DMR11, DMP11, DU11, DUP11 and KMC11/DUP11
  (KDP), tested line by line against VMS V4.7, after fixes to the KMC11
  (vector count, kill report), the DMP11's address decoding and the DU11
  receiver.
- **PCL11-B** Parallel Communications Link (`PCL`) for the PDP-11 and the
  Unibus VAXen (730, 750, 780, 8200, 8600, 8800, 6000): up to 4 units per
  computer on time division buses, which run over UDP between simulators
  (`HELP PCL`). Passes DEC's diagnostics CZPLB (stand-alone) and CZPLA
  (exerciser, two and three simulators); DEC's driver XPDRIVER and DECnet run
  over it on VMS V3.7. `SET PCL SPEED` limits it to the bandwidth
  of the real bus.
- **KMS11** synchronous communications processor (`KMS`) for the PDP-11 and
  the Unibus VAXen: a KMC11-B microprocessor that executes the microcode
  software loads into it, with the M8203 line unit (KMS11-P, one line) or the
  DMS11-DA line unit and DM11-BA modem control (KMS11-BD/BE, eight lines); lines run
  over TCP or UDP (`HELP KMS`). Passes DEC's diagnostics CZDMR and CZDMS for the
  M8203. DEC's KMS11-HDLC V2.0 and KMS11-X.25 V2.0 (driver and firmware, VMS
  V5.5-2) pass their installation tests and exchange frames between two VAXes.
- **KMV1A** (KMV11-A, M7500) programmable communications controller (`KMV`) for the
  Q-bus: PDP-11, MicroVAX I, II and 3900. The simulator executes the PDP-11 code of
  the board's DCT11 processor, with its RAM, ROM, uPD7201 line controller (HDLC,
  byte synchronous, asynchronous), timer, ports and DMA; lines run over TCP or UDP
  (`HELP KMV`). DEC's ROM was not available: the root firmware, the self-test and the
  kernel that DEC's application firmware calls are new code. Passes DEC's diagnostics
  VKMA, VKMB and VKMC, and runs DEC's KMV1A driver and X.25 link level software for
  VMS (V5.5-2; the driver V2.0 needs `tools/uwdriver/UWFIX.COM` of the notes branch).
- **VSV21** (M7656) colour graphics controller (`VSV`) for the Q-bus: PDP-11, MicroVAX
  I, II and 3900. SDL2 window with 640x480, 640x240, 512x512 or 512x256 dots, 16
  colours of 4096; HD63484 graphics chip, 68000 processor, DMA, interrupts, four
  serial ports, NVRAM. Its VT220 terminal can be the console of the simulated
  computer, with copy and paste (`HELP VSV`). Passes DEC's diagnostics CZVSWB0
  (PDP-11) and NAVVA (MicroVAX). DEC's ROM and graphics software (VCP, VIVID) were not
  available: the firmware is new code, and VIVID does not run yet.
- **DEC's XXDP+ diagnostics** run without errors on the DU11, DUV11, DMC11,
  DMR11, DUP11, DPV11, DMP11, DMV11 and PCL11, except for tests that need the
  board's own ROM or microprocessor. The DUP11's maintenance modes and the DPV11's
  maintenance mode work bit by bit, SDLC included; the DMC11 and DMR11 have their
  base table in memory with the error counters, Resume, and their error messages.
- **Loopback test connectors** for DEC diagnostics and DECnet's LOOP CIRCUIT:
  `ATTACH <unit> LOOPBACK` stays until DETACH (also through resets and the
  board's maintenance modes), loops the modem leads like DEC's H325 (DU11:
  H315), and needs no PEER on the DMC11/DMR11/DMP11/DMV11; the DZ11, DL11,
  DH11 and DHU11/DHV11 maintenance loop modes work.
- **`SET ALL DISABLED`** and **`SHOW ENABLED`** in every simulator: the first
  disables all devices and units that can be disabled (RQ and RQ0, RQ1, ...),
  except the console, so that a configuration file enables only what its machine
  had; the second shows only the enabled devices, each with its enabled units
  (`HELP SET ALL`). Nothing changes for configuration files that do not use
  them.
- **HELP and SHOW** checked for every PDP-11 and VAX simulator: `HELP <dev> SET`
  lists the line settings of the sync devices with one line (`set DMC0 ...`),
  the DMC/DMP/DMV show all their settings, ATTACH help and descriptions for
  the devices that had none, missing line ends fixed.
- **DMF32** multi-function interface for the Unibus VAXen: 8 asynchronous
  lines, a synchronous line (DDCMP, HDLC/SDLC), a line printer port and a
  DR11-C compatible parallel interface.
- **DMC11/DMR11** fixes that make the ULTRIX-32 V1.1 `if_dmc` driver work.
  The DMC11 and DMR11 have their switch packs (`SET DMCn PASSWORD`,
  `BOOTOFFSET`) and remote load detect in the PDP-11 simulator: a restart
  into a boot ROM at 173000+offset (ROM device), or their own MOP load when
  no ROM is there.
  A DMC11 that is not attached behaves as a board without a cable; it no
  longer stops VMS V1 (`dmc-unattached`, `pcl11`).
- **PDP-11** `HELP BOOT`: every bootable device per bus.
- **RQ** on the VAX: default transfer time 1000 instructions (VMS V4.7 froze
  after the date when a large read completed too fast).
- **VAX 8200**: DWBUA Unibus adapter fixes; VMS V4.7 now boots.
- **VAX 8300**: the second KA820 runs (`SET KA1 ENABLE`; VMS `START/CPU`).
- **VAX 8200 for DEC's VAX Diagnostic Supervisor**: the KA820's boot RAM and
  EEPROM (`ATTACH KAn file`, `SET KAn EEPROM=WRITE`), its serial-line units
  1-3 (`SLU`, also on telnet or serial ports), control store patches, the
  watch chip as on the PCI bus, BIIC registers, passive release, the cache
  as software sees it, the machine check logout, and the MS820's ECC
  diagnostic mode: the autosizer EVSBA sizes the system and the CPU cluster
  exerciser EBKAX passes (one test with documented differences), also with
  a real machine's EEPROM image saved by DEC's EEPROM utility (EEPROM.IMA,
  attached as it is: device register and microcode patches from it) and
  with the console RCX50 controller's self-test checks.
- **VAX 8200/8300 VAXBI devices**: DMB32 communications interface (`DMB`),
  KDB50 disk controller (`KDB`, bootable), DEBNA Ethernet adapter (`ET`,
  DECnet under VMS) and KLESI-B tape adapter (`TB`, TU81). `SET UBA DISABLE`
  removes the DWBUA for a VAXBI-only system.
- **VMS shutdown from the KDB50**: SHUTDOWN (also with automatic reboot)
  no longer hangs at OPCCRASH: the crash dump write of physical page 0
  completes (an MSCP mapped-transfer fix in the RQ code).
- **VAX 8200/8300 watch chip battery-backed**: VMS no longer asks for the
  date and time at every boot; with `ATTACH TODR file` the chip keeps the
  time VMS set across simulator runs.
- **VAX 8800 family** (new simulator `vax8800`): VAX
  8500, 8550, 8700 and 8800 (`SET CPU MODEL=`) with the NMI bus, the memory
  controller, up to two NBIs with four VAXBIs (`SET dev BI=b`) and the
  VAX 8200's VAXBI devices
  (KDB50, DWBUA with the Unibus devices, DMB32, DEBNA, KLESI-B), the console
  services VMS uses (TODR, console disks CSA1-CSA3 as `CS`, reboot) and the
  second CPU of the 8800: VMS V4.7 multiprocessing (`START/CPU` with DEC's
  multiprocessing key) and VMS V5.5 SMP. The VAXBI code is shared with the
  VAX 8200 (`vax_bi.c`). Also the second generation,
  Polarstar: VAX 8810, 8820, 8830 and 8840 (`SET CPU MODEL=8840`: 1-4
  CPUs, a third NBI with six VAXBIs; VMS V5.5 SMP on four CPUs); the
  first generation (Nautilus) also by its later names 8820N and 8810N.
  `SET CPU PRIMARY` makes another CPU the primary (8820-8840: `PRIMARY=n`,
  8800: `PRIMARY=LEFT|RIGHT`).
- **VAX 6000 family** (new simulator `vax6000`) on the XMI bus, with
  `SET CPU MODEL=`:
  - VAX 6210-6240 (KA62A, CVAX, one to four CPUs), 6310-6360 (KA62B, one
    to six) and 6410-6460 (KA64A, Rigel, one to six), with MS62A memory;
  - VAX 6510-6560 (KA65A, one to six) and 6610-6660 (KA66A, NVAX, one to
    six), XMI-2 systems with MS65A memory up to 512 MB;
  - FV64A vector processors on the 6400 and 6500 (`SET CPU VECTOR=1|2`):
    VMS V5.5 gives the CPUs the VECTOR capability, and DEC's UETVECTOR
    runs without errors;
  - VAXBI 0-3 through DWMBA adapters (DWMBB on the 6500 and 6600) with the
    VAX 8200/8800 VAXBI devices: KDB50 (bootable), DWBUA with the Unibus
    devices, DMB32, DEBNA, KLESI-B; an adapter is there only while a VAXBI
    device is enabled on its VAXBI, and `SET XBI DISABLED` removes them all
    (an XMI-only system, e.g. booting from a KDM70);
  - up to four KDM70 XMI disk and tape controllers (disks `KDM`-`KDMD`,
    bootable; TA81 or TA90 tapes `KDMT`, `KDMBT`, `KDMCT`, `KDMDT`);
  - up to six DEMNA (DEC LANcontroller 400) XMI Ethernet adapters (`EX`,
    `EXB`-`EXF`, VMS `EXA0`-`EXF0`; LAT tested against a MicroVAX 3900 over
    a UDP link);
  - where DEC's manuals give no register-level detail (KA64A, KA65A,
    KA66A, KDM70), it was worked out from VMS V5.5's own code;
  - a SIMH-native console: `BOOT` with SIMH's built-in VMB or VMS's own
    `VMB.EXE` (`SET CPU VMB=file`, needed for the 6600 and the KDM70), the
    console communications area, restart and reboot, CTRL/P, and the
    console commands VMS sends to the secondary CPUs.

  VMS V5.5 boots, runs SMP on all CPUs (`STOP/CPU`, `START/CPU`) and shuts
  down on all five families; SAVE/RESTORE works while it runs. DEC's CVAX
  diagnostic EHKAA passes on the 6200. Not yet: tape and network boot,
  32-bit physical addresses on the 6600; DEC's console
  ROMs are not used. The CVAX SSC is now a shared module (`vax_ssc.c`),
  also used by the MicroVAX 3900, as are the XMI bus (`vax_xmi.c`) and the
  vector processor (`vax_vector.c`).
- **Multiprocessor VAXen on host cores** (`vax8200`, `vax8800`, `vax6000`):
  `SET CPU MP=PROCESSES` (experimental) runs every secondary CPU in a host
  process of its own, with guest memory in shared memory and atomic
  byte/word stores and interlocked instructions; the primary keeps the
  devices and the console. `MP=TURNS` (all CPUs in turns in one host
  thread, exact and repeatable) stays the default. Runs VMS V5.5 SMP on
  the VAX 8800 family and the VAX 6200-6600 (vector processors included)
  and VMS V4.7 multiprocessing on the VAX 8800 and 8300, in both modes.
  `SET CPU MPWINDOW=n` keeps the CPU processes within n instructions of
  each other; interprocessor interrupts reach their target before the
  sender goes on, as on the hardware; breakpoints, SAVE/RESTORE (across
  the modes) and debug files per CPU process work. With MP=TURNS,
  `SET CPU MPIDLE` ends an idle CPU's turn at once. Needs a POSIX host
  with `shm_open`; tested on Linux x86-64. On Ulli's 4-core host an 8840
  with VMS V5.5 gave 206-230 VUPs over four CPUs with MP=PROCESSES against
  57-61 with MP=TURNS (`MPVUPS.COM`, four workers). User guide: `docs/SIMH_MP_processes_user.md`,
  design: `docs/SIMH_MP_processes_design.md` (both on the `notes`
  branch); `HELP CPU`.
- **Small memories**: `SET CPU 256K`, `512K` and `768K` on the VAX-11/750 and
  VAX-11/780. VMS V1.5 and V2.0 run in 256K (with MINIMUM.PAR), V3.7 in 512K.
- **VAX-11/750 `BOOT`** without a device boots from the front panel's boot
  device switch (`SET CPU BOOTDEV`), as the real machine does.
- **`SET CPU VMB=file`** on the VAX-11/730, 11/750, 11/780, 8200, 8600, 8800
  and 6000: `BOOT` starts a `VMB.EXE` of your own instead of SIMH's built-in
  one (needed e.g. for VMS V2.0 on the 11/750's console TU58).
- **VAX-11/730 RB730**: disk images in DEC logical block order (an RB02
  cartridge is interchangeable with an RL02 on the RL11), the SIMH disk
  library (VHD, autosizing), and status, seek and range fixes.
- **Sound**: a common SDL2 sound system for all simulators, with a realism mode
  (`SET REALISM ENABLED`): power and blower sounds (one blower on the
  VAX-11/750, three on the VAX-11/780), RUN/STOP buttons with
  spin-up and spin-down, realistic seek and transfer times, and seek sounds
  for the RK06/07, RL01/02, RP04–RP07, RM03/05/80, RA60 and RB02/RB80.

## Branches

| Branch | Content |
|---|---|
| `integration` | everything below, together (default branch) |
| `dmv11-dmp11`, `dmf32`, `dmc-ultrix`, `vax8200-uba`, `rb730`, `sound`, `vax8300-mp`, `dmb32`, `kdb50`, `debna`, `klesib`, `dmb32-sync`, `realism`, `vaxbi-config`, `ka820-clock`, `dmb32-trib`, `ts-online`, `dmv-boot`, `rq-xtime`, `help-boot`, `dmp-dmr-boot`, `m9312-roms`, `deuna-boot`, `dmc-bootstrap`, `tmxr-peer`, `wait-interrupt`, `xq-boot`, `dup-boot`, `dmv-mp-boot`, `nopeer`, `listen-reuse`, `duv11`, `rsx-sync`, `loopback`, `help-show`, `ka820-vds`, `rq-map0`, `ka820-toy`, `bi-shared`, `vax8800`, `ssc-shared`, `vax6000`, `mp-processes`, `bad-block`, `io-abort`, `vmb-option`, `uba-odd`, `fload-message`, `dmc-unattached`, `pcl11`, `xxdp-fixes`, `set-all-disabled`, `vax750-boot-smallmem`, `kms11`, `kmv1a`, `vsv21`, `vax780-blowers`, `boot-offline-warning` | one topic each (`vax8800` builds on `bi-shared`, `vax6000` on `ssc-shared`, `mp-processes` on `integration`, `bad-block` on `mp-processes`, `xxdp-fixes`, `set-all-disabled`, `vax750-boot-smallmem`, `kms11`, `kmv1a`, `vax780-blowers` and `boot-offline-warning` on `integration`) |
| `notes` | documentation, tools, test scripts and the same work as patch files |
| `master` | Open SIMH, unchanged |

## Building

    git clone https://github.com/vaxorcist/open-simh-extended
    cd open-simh-extended
    make vax780        # or any other simulator (vax8200, vax8800, vax6000, ...);
                       # install the SDL2 development files for sound

The descriptions, known issues and test results are in the
[`notes` branch](https://github.com/vaxorcist/open-simh-extended/tree/notes).

---

*The original Open SIMH README follows.*

# Open SIMH machine simulator

This is the codebase of SIMH, a framework and collection of computer system simulators.

SIMH was created by Bob Supnik, originally at Digital Equipment Corporation, and extended by contributions of many other people.  It is now an open source project, licensed under an MIT open source license (see [LICENSE.txt](LICENSE.txt) for the specific wording).  The project gatekeepers are the members of the [SIMH Steering Group](SIMH-SG.md).  We welcome and encourage contributions from all.  Contributions will be covered by the project license.

The Open SIMH code base was taken from a code base maintained by Mark Pizzolato as of 12 May 2022.  From that point onward there is no connection between that source and the Open SIMH code base.  A detailed listing of features as of that point may be found in [SIMH-V4-status](SIMH-V4-status.md).

## PLEASE NOTE

**Do not** contribute material taken from `github.com/simh/simh` unless you are the author of the material in question.

<a href="https://scan.coverity.com/projects/open-simh-simh">
  <img alt="Coverity Scan Build Status"
       src="https://scan.coverity.com/projects/29458/badge.svg"/>
</a>
