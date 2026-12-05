<!-- open-simh-extended/docs/SIMH_overview.md  v89, 2026-12-05 (v89: patch 38, VAX 8200/8300 battery-backed watch chip, VMS no longer asks for the date at every boot (known issue 185), branch ka820-toy, tests/todr_8200; v88: patch 37, VMS SHUTDOWN from the KDB50 no longer hangs at OPCCRASH (known issue 184), branch rq-map0, tests/shutdown_8200; v87: patch 36 v3, SET KAn EEPROM=WRITE|NOWRITE works (known issue 183); v86: patch 36 v2: KA820 DTYPE and patches from the attached EEPROM, ATTACH -R KAn/CSn, the console RCX50 as EBKAX checks it with a real EEPROM (known issues 178-182); v85: tools/rx50 for the VAX 8200/8300 floppies and KA820 EEPROM images; v84: patch 36, the KA820 and MS820 for DEC's VAX Diagnostic Supervisor (EVSBA, EBKAX; known issues 159-177), branch ka820-vds, tests/vds_8200, docs/KA820_VDS_design.md; v83: patch 35 v2, SET of a display-only item: "Non-settable parameter" (known issue 158); v82: v82: patch 35, HELP and SHOW from the audit (known issues 153-157), branch help-show, tests; v81: v81: HELP/SHOW audit of the PDP-11 and VAX simulators (docs/HELP_SHOW_audit.md, tests/help_audit); v80: v80: patch 34, loopback test connectors (ATTACH ... LOOPBACK kept through device resets, H325/H315 modem leads, no PEER needed) and the DZ11/DL11/DH11/DHU11 maintenance loops (known issues 146-151), branch loopback, tests/loopback; v79: patch 33, DECnet-RSX (RSX-11M-PLUS V4.6, PDP-11/94) on every SIMH synchronous device: KMC11 vector count and kill report, DMP DIB, DU11/DUV11 receive preamble (known issues 142-145), branch rsx-sync, tests/rsx_decnet; v78: patch 32 v2: HELP DU/DUV names the device's board (known issue 141); VMS V4.7 loads a PDP-11 over the DUV11 (MicroVAX II DMV11, VAX-11/780 DMC11); v77: patch 32, DU11/DUV11 (device DU on Unibus PDP-11s, DUV on Qbus PDP-11s and MicroVAX I/II/3900), BOOT DUn/DUVn with DEC's SECDUV/TERDUV chain, shared MOP bootstrap part, DUP11 fixes (known issues 134-138), branch duv11, tests/duv11, docs/DUV11_design.md; v76: patch 30 v2, HELP DMC/DMP/DMV Configuration Set Peer names NOPEER; where the DMP/DMV mode help is; v75: patch 31, listening sockets always reusable except on Windows: a port can be attached again at once after a simulator exited (known issue 132), branch listen-reuse; v74: patch 30, SET DMCn/DMPn/DMVn NOPEER, SET DMF-SYNC NOPEER, SET DMB-SYNC NOPEER clear a PEER (known issue 131), branch nopeer; v73: patch 29 v4, BOOT DUPn answers VMS's MOP code 12 and Enter MOP Mode at once: down-line loads over a VAX DMF32 sync line work (known issue 129); v72: patch 29 v3, the DMP/DMV report a maintenance message received while starting or running as 012: VMS serves a PDP-11 DMV11 that boots on its own, point-to-point and multipoint (known issue 128); v71: patch 29 v2, HELP DUP Booting example gives the other end in ATTACH (the DUP has no PEER); v70: patch 29, a booting DMV11/DMP11/DMR11 answers the load host's Enter MOP Mode at once: VMS loads a multipoint tributary (known issue 127), branch dmv-mp-boot, tests/dmc_boot/vmsdmvmp.sh; v69: patch 28, BOOT DUPn: a MOP bootstrap written for SIMH for the Unibus DUP11, SET DUPn PROGRAM; DUP fixes for DEC's DUP11 loaders: CRC inhibit (known issue 124) and TXDBUF byte writes (126), trace crash (125); VMS V4.7 loads SECDUP, TERDUP and BRU over a DUP11 (tests/dmc_boot/vmsdup.sh), branch dup-boot; v68: patch 27 v3: DELQA system ID source address (known issue 121) and a software reset adds the station address to the filter (123): DEQNA, DELQA and DELQA-T PDP-11s net boot RSX-11M standalone BRU from VMS V4.7 (tests/deuna_boot B13); v67: patch 27, BOOT XQ/XQB with the DEQNA, DELQA, DELQA-T boot ROMs and the sim_ether double free (known issues 118-120), branch xq-boot, tests/xq_boot, pair.sh v9 DEV=QNA|DEQNA; v66: patch 26, the realism mode's waits at the prompt end on Ctrl-E or Ctrl-C, HELP SET REALISM describes SET -N (known issue 117), branch wait-interrupt, tests/wait_interrupt; v65: patch 25, sim_tmxr: a per-line listener discards incoming connections the peer has already closed (known issue 116 fixed), branch tmxr-peer; v64: known issue 116 is the crossing PEER connections; BOOT DMCn system loads 3 of 3 with one connection; v63: patch 24, BOOT DMCn: a MOP bootstrap written for SIMH in place of the 'XM' ROM for the DMC11/DMR11 (PDP-11), known issues 115 (fixed), 116 (open), branch dmc-bootstrap, tests/dmc_boot; v62: patch 23 v2, SIMH's BOOT XU (built-in bootstrap as DEC's 'XE' ROM) and a HELP XU Booting topic (PDP-11); v61: patch 23, DEUNA/DELUA BOOT port command (SIMH does the UNA secondary loader's work; DEC's TERUNA loads a system), XU fixes (known issues 109, 111-114), branch deuna-boot, tests/deuna_boot; v60: patch 22, PDP-11 cache hit/miss register, console DL11 maintenance loopback and RESET, TTI debug NUL (known issues 106-108, 110), branch m9312-roms; v59: DEC's M9312 console/diagnostic ROMs (248F1, 446F1, 616F1, 774F1) and boot ROMs PR/TT, XE, ZZ run in SIMH, tests/m9312_roms, tools/m9312_lst2bin.py v2, known issues 106-110; v58: patch 21 v4, a master clear keeps DTR (known issues 103, 105), VMS pairs over DMC11/DMR11 too; v57: patch 21 v3, DEC's M9312 DECnet boot ROM boots a PDP-11 over the DMR11/DMC11, tools/m9312_lst2bin.py, known issues 101-104; v56: patch 21 v2, the DMC11 switch packs and remote load detect (known issue 99); v55: patch 21, DMP11 and DMR11 switch packs and boot on one board model with the DMV11, known issue 90 fixed, branch dmp-dmr-boot; v54: patch 20, PDP-11 HELP BOOT and HELP DMV modes, branch help-boot; v53: patch 19, RQ XTIME 1000 on the VAX (known issue 97 fixed), branch rq-xtime; v52: cause of known issue 97; v51: DMV/DMP VMS regressions after patch 18 v3 PASS, tests/dmv_regress; v50: patch 18 v3, SET DMVn PROGRAM, remwrt loaded over the DMV11, known issue 97; v49: patch 18 v2, VMS V4.7 loads a PDP-11 over the DMV11, DDCMP maintenance transmit fix (known issues 92-96), tests/dmv11_vmsload; v48: patch 18, DMV11 switch packs and primary MOP boot (PDP-11), branch dmv-boot, docs/DMV11_switches_boot_design.md, known issues 88-91; v47: patch 17, TS realism mode shows the ON-LINE switch (known issues 87), branch ts-online; v46: VMS V5.5's SIDRIVER backported to VMS V4.7 (DMB32 sync line under V4.7, POINT and TRIBUTARY), docs/SIDRIVER_V47_backport.md; v45: patch 16, DMB32 sync line CTS follows RTS: DDCMP tributary under VMS V5.5 (known issues 84), branch dmb32-trib; v44: patch 15, KA820 interval timer at IPL 16 (VMS V5.5 SMP crash, known issues 81) and IPIR (82), branch ka820-clock; v43: patch 14, configurable VAXBI nodes and twelve MS820 memory boards, branch vaxbi-config; v42: patch 11 v3 (KLESI-B TU81 only in the realism mode, known issues 77), patch 13 (SET REALISM ENABLED/DISABLED, known issues 76), topic branches restacked, branch realism; v41: patch 12, DMB32 sync line, DMF32 sync line on the shared code; v40: patch 10 v2, DEBNA with VMS V5.5 (known issues 74, 75); v39: patch 9 v4, KDB50 per its microcode listing (known issues 73); v38: patch 9 v3, VMS V5.5 boots from the KDB50 (known issues 71, 72, 9); v37: patch 11, KLESI-B (TB) and SET UBA DISABLE; v36: patch 10, DEBNA; v35: patch 9 v2, SDI rule (known issues 68); v34: patches 8 (DMB32) and 9 (KDB50); v33: patch 7, VAX 8300 dual KA820; v32: patch 5 v38, realism THROTTLE for every VAX; v31: patch 5 v37, 780 BOOT CS unit; v30: patch 5 v36, realism throttle starts at once; v29: patch 3 third commit, BOOT CS on the VAX 8200; v28: patch 5 v35, TU58; v27: patch 5 v34, VAX 8200 console floppy track 0 fix; v26: patch 5 v33, VAX 8600 console RL02; v25: patch 5 v32, VAX 8200 console RX50; v24: patch 5 v31, RX50, RX50 controller rules; v23: patch 5 v30, RX01 (RX, 11/780 console floppy); v22: patch 5 v29, RX02 density error on Read Status (VMS MOUNT); v21: patch 5 v28, RY debug flags; v20: patch 5 v27, RX02 floppy; v19: patch 5 v26, RA81 start 20 s, RA80 40 s; v18: patch 5 v25, SDI bus rule; v17: patch 5 v24, SDI rules, RA80 capacity; v16: patch 5 v23, the fixed RA drives, RA facts; v15: patch 5 v22; next the RA disks; v14: patch 5 v21; v13: patch 5 v20, smooth TK50 sounds; v12: patch 5 v19, TQ position fix; v11: patch 5 v18, TK50, MicroVAX II THROTTLE; v10: patch 5 v17; v9: patch 5 v16, tapes TS11/TSV05, TS facts; v8: patch 6 v2: one RB80, patch 5 v15, RB730 facts; v7: patch 1 v11: DMV11 on the MicroVAX I; v6: patch 5 v14, default sounds; v5: patch 5 v13; v4: 2026-11-06 RC25, patch 5 v12; v3: 2026-11-05 fork and branches; v2: 2026-11-01) -->
# SIMH project – current state

Read this first in every new session. It says what is current; the other docs
are background or history.

## Working rules (Ulli)

- The work lives in Ulli's fork **vaxorcist/open-simh-extended** on GitHub
  (forked from open-simh/simh on 2026-11-05). Claude pushes there; nothing is
  pushed to open-simh/simh or to any other repository. Work on Mark
  Pizzolato's simh fork stays out of it.
- **Patch files:** no path or version comment line at the top, and no
  path/version marker lines added to the source files.
- **Other files** Claude creates or changes: complete path and version number as
  a comment in the first line, and detailed comments.
- When naming files, always give the **complete path**.
- **Every file created or changed is delivered.** Before sending, compare the
  modification times in the output folder with what was already sent. The
  closing summary lists exactly the files sent in that turn.
- NCP commands are given **without the `NCP>` prompt**, ready to paste.

## Base and patch chain

Base: Open SIMH commit **87eb7d5** (= `master` of the fork). The sources use
CR LF, so apply with `git am --keep-cr`, in this order (the files are in
`patches/` of this branch):

| # | Patch file | Content | Applies to |
|---|---|---|---|
| 1 | `opensimh_1_dmv11_v11.patch` | DMV11 (Qbus, also the MicroVAX I) / DMP11 (Unibus) host interface, multipoint with listening control station, DMP device on all Unibus VAXen and the PDP-11, select flag discipline and polling of tributaries | 87eb7d5 |
| 2 | `opensimh_2_dmf32_v6.patch` | DMF32, all four functions (units DMF-ASYNC, DMF-PRINT, DMF-SYNC, DMF-PAR) | after 1 |
| 2s | `opensimh_2_dmf32_v6_standalone.patch` | the same DMF32, without patch 1 | 87eb7d5, instead of 1 + 2 |
| 3 | `opensimh_3_vax8200_uba_fix.patch` | VAX 8200 DWBUA interrupt delivery and Unibus init, BOOT CS (console RX50) (3 commits) | 87eb7d5, independent |
| 4 | `opensimh_4_dmc_ultrix_v8.patch` | DMC11/DMR11 fixes for the ULTRIX-32 V1.1 `if_dmc` driver | after 1 |
| 6 | `opensimh_6_rb730_v2.patch` | RB730: DEC logical block order, SIMH disk library, status, seek and range fixes, at most one RB80 | 87eb7d5, independent |
| 5 | `opensimh_5_sound_v38.patch` | common SDL2 sound support and the realism mode (RK07, RL01/02, Massbus packs, RA60, RA70–RA92, RC25/RCF25, RB02/RB80; tapes: TS11/TSV05, TK50 cartridge streamer; floppies: RX02, RX01, VAX-11/780 console RX01, RX50, VAX 8200 console RX50; VAX 8600 console RL02; TU58 (PDP-11 TDC, VAX-11/730/750 console); MicroVAX II THROTTLE 450K); without the Visual Studio project files | after 6 |
| 7 | `opensimh_7_vax8300_mp_v1.patch` | VAX 8300: the second KA820 (SET KA1 ENABLE) runs; VMS V4.4+ START/CPU (attached processor); CPU core with one context per processor (8200 only) | after 5 |
| 8 | `opensimh_8_dmb32_v1.patch` | VAX 8200/8300: DMB32 VAXBI communications interface (device DMB, node 5): 8 async lines, printer port (sync line: registers only, waits for SIDRIVER); BI nodes supply their own vector; DMF32 and DMB32 printers share `vax_combo_lib.c`; `BICSR_HES` fix | after 7 |
| 9 | `opensimh_9_kdb50_v4.patch` | VAX 8200/8300: KDB50 VAXBI disk controller (device KDB, node 6 (4 since patch 14), enabled by default; RQ on the DWBUA stays), BOOT KDBn; RQ memory access per controller; shared BI DMA (`vax_bi_dma.c`); v3: 30-bit ring descriptor addresses and IP write polls (VMS V5.5 boots from the KDB50), COMPARE bad host address; v4: DTYPE, versions and poll after interrupt per the KDB50 microcode | after 8 |
| 10 | `opensimh_10_debna_v2.patch` | VAX 8200/8300: DEBNA VAXBI Ethernet adapter (device ET, node 7, disabled by default; VMS ETA0, DECnet line BNT-0); BI VAX Port (BVP) NI port through sim_ether | after 9 |
| 11 | `opensimh_11_klesib_v3.patch` | VAX 8200/8300: KLESI-B VAXBI tape adapter (device TB, node 8 (6 since patch 14), disabled by default, TU81; in the realism mode TU81 only, as on the real KLESI (v2, v3: SET TB ENABLE, known issues 77); VMS "BI - LESI Adapter"); TQ code shared by several TMSCP controllers; SET UBA DISABLE (VAXBI-only mode) | after 10 |
| 12 | `opensimh_12_dmb32_sync_v1.patch` | VAX 8200/8300: DMB32 synchronous line, DDCMP (unit DMB-SYNC; VMS V5.5 SIDRIVER, SIA0, DECnet line DMB-0); link and DDCMP framing shared with the DMF32 sync line (`vax_combo_lib.c`) | after 11 |
| 13 | `opensimh_13_realism_v1.patch` | The realism mode under its own name: SET REALISM ENABLED/DISABLED and SHOW REALISM (SET SOUND ENABLED/DISABLED stays as a synonym; volume, mute, power, path and sound files stay SET SOUND); the devices' enable checks run as a dry run first, so a refused SET REALISM ENABLED changes nothing (known issues 76) | after 12 |
| 14 | `opensimh_14_vaxbi_config_v1.patch` | VAX 8200/8300: every VAXBI node configurable (`SET dev NODE=n`; defaults DWBUA 0, KA1 1, KA0 2, KDB50 4, DMB32 5, KLESI-B 6, DEBNA 7), twelve MS820 memory boards MCTL0-MCTL11 (type and node each; `SET CPU nM` from a table), `SHOW BI`, `SHOW MCTL`, configuration rules (KLESI-B, DEBNA, storage options; realism: DEBNA above KLESI-B) | after 13 |
| 15 | `opensimh_15_ka820_clock_v1.patch` | VAX 8200/8300: the KA820 interval timer interrupts at IPL 16 as in the KA820 manual (was 18; VMS V5.5 SMP crashed with SPLRELERR at THROTTLE 400K / in the realism mode, known issues 81); IPIR adds inter-processor interrupt requests (82); the 8200 diagnostic test skips EVKAA (it expects the clock above IPL 17) | after 14 |
| 16 | `opensimh_16_dmb32_trib_v1.patch` | VAX 8200/8300: the DMB32 sync line's CTS follows RTS (as with a modem or null-modem cable), so VMS V5.5 SIDRIVER works as a DDCMP multipoint tributary (DECnet line DMB-0 TRIBUTARY; known issues 84) | after 15 |
| 17 | `opensimh_17_ts_online_v1.patch` | TS realism mode: SHOW TS shows the ON-LINE switch (on-line/off-line), SET TS LOAD says that the transport stays off-line until SET TS ONLINE (known issues 87) | after 16 |
| 18 | `opensimh_18_dmv11_boot_v3.patch` | DMV11 switch packs E101/E113 (`SET DMVn MODE`, `TRIBUTARY`, `BOOTUNIT`, `{NO}POWERONBOOT`, `{NO}REMOTELOAD`, `SHOW DMVn SWITCHES`; defaults as in the manual) and, in the PDP-11 simulator, the primary MOP boot (remote load detect, power-on boot with `BOOT DMVn`, invoke primary MOP); multipoint MOP messages carry the tributary address (known issues 88); v2: DTR rule of the technical manual for remote load detect, MOP debug, and the fix for all DMC/DMR/DMP/DMV types that a sent DDCMP maintenance message was never returned to the host (VMS NCP LOAD NODE hung, known issues 92); v3: `SET DMVn PROGRAM={SECONDARY|TERTIARY|SYSTEM}` (MOP program type requested, default secondary loader; SYSTEM loads the LOAD FILE directly), the started program gets SP 774 | after 17 |
| 19 | `opensimh_19_rq_xtime_v1.patch` | RQ (VAX simulators): default transfer time `XTIME` 1000 instructions (was 200), so a disk read never completes within a few hundred instructions: VMS V4.7 froze at boot when its 60 KB read of F11BXQP.EXE did (known issues 97, also plain Open SIMH); the PDP-11 keeps 500 | after 18 |
| 20 | `opensimh_20_help_boot_v1.patch` | PDP-11 `HELP BOOT` (syntax, CPU types per bus, a run-time table of every bootable device with Unibus/Qbus/Qbus <=256K/Massbus and whether it can be booted now); `HELP DMV` lists and explains every `SET DMVn MODE=` | after 19 |
| 21 | `opensimh_21_dmp_dmr_boot_v4.patch` | DMP11 switch packs E121/E134 and primary MOP boot (power-on boot `BOOT DMPn`, remote load detect, invoke primary MOP; MOP device type 18); DMR11 (`TYPE=DMR`) switch packs E121/E134 and remote load detect (restart into a boot ROM at 173000+offset, or its own MOP load with device type 40 when no ROM answers); v2: DMC11 (`TYPE=DMC`) line unit switch packs no. 2 (password) and no. 3 (boot ROM word offset), remote load detect as the DMR11, own load with Request Program 8,12,1 (known issue 99); v3: a reset keeps the connection poll (known issue 102: DEC's M9312 DECnet ROM now boots over the DMR11/DMC11), the DMP/DMV description names the device (101), HELP BOOT and HELP ROM (image format); v4: a master clear keeps DTR as the DMC11 manual says (known issue 103), a maintenance mode request enters maintenance mode at once (105); one board model for DMV11/DMP11/DMR11/DMC11 (SET/SHOW, SHOW SWITCHES, boot, help); fix of known issue 90 (`SHOW DMV0` said `DMP0`) | after 20 |
| 22 | `opensimh_22_pdp11_console_cache_v1.patch` | PDP-11: the 11/44, 11/60, 11/70 cache hit/miss register reports hits unless both cache halves are forced to miss (known issue 106); console DL11 maintenance loopback, XCSR bit 2 (107); a reset lets the character being sent go out (108); TTI debug no longer aborts on a NUL (110). Found with DEC's M9312 ROMs (`tests/m9312_roms`) | after 21 |
| 23 | `opensimh_23_deuna_boot_v2.patch` | DEUNA/DELUA (XU) BOOT port command: primary load of a secondary loader by MOP, then SIMH does the work of DEC's UNA secondary loader (tertiary into host memory, host started through 2/4/6) (known issue 109, `docs/DEUNA_boot_design.md`); STOP/START per the DELUA UG (111), counter list length (112), Read Load Server Address (113), SET XU MAC (114); v2: `BOOT XU` (a built-in bootstrap doing what the 'XE' ROM does, no ROM image needed) and a HELP XU Booting topic with the ROM route as the alternative (PDP-11) | after 22 |
| 24 | `opensimh_24_dmc_bootstrap_v1.patch` | DMC11/DMR11 `BOOT DMCn` (PDP-11): a MOP bootstrap written for SIMH (`PDP11/pdp11_dmc_boot.mac`, generated `pdp11_dmc_boot.h`) in place of DEC's 'XM' ROM, copied to the 8 KB below 160000: maintenance mode, Request Program (device type 12/40, SET DMCn PROGRAM), Memory Loads, start with R1 = CSR; HELP DMC and HELP BOOT; a transmit buffer too many no longer crashes SIMH (known issue 115) | after 23 |
| 25 | `opensimh_25_tmxr_peer_v1.patch` | TMXR: a per-line listener discards an incoming connection that the peer has already closed and tries the next one in the same poll (`sim_peek_closed_sock()` in sim_sock.c); with PEER on both sides, closed attempts waiting in the listen queue kept the live connection from being taken for many polls (known issue 116) | after 24 |
| 26 | `opensimh_26_wait_interrupt_v1.patch` | Sound/realism: the waits at the sim> prompt (spindle spin-up/down, tape load/unload/rewind) put the console into run mode and end early on the WRU character (Ctrl-E) or Ctrl-C, the drive going on in the background (known issue 117); HELP SET REALISM describes the waits, SET -N and SHOW SPINDLE/TRANSPORT, HELP SET SOUND points there | after 25 |
| 27 | `opensimh_27_xq_boot_v3.patch` | XQ (DEQNA/DELQA): a setup or loopback packet is received 400 instructions after its transmission instead of 400 usecs of host time, and a loopback packet's status uses the receiver enable bit at its transmission, so the boards' boot ROMs pass their self-test (`BOOT XQ` with a DEQNA always halted, a DELQA on fast hosts; known issue 120); `BOOT XQB` uses CSR 174460 (118); sim_ether writer thread: no double free when the device closes (119); v2: a DELQA's MOP system ID never has source address 0 (121); v3: a software reset adds the board's station address to the address filter, so the DELQA/DELQA-T boot ROMs receive the load host's Memory Loads (123) | after 26 |
| 28 | `opensimh_28_dup_boot_v1.patch` | DUP11 (PDP-11, Unibus): `BOOT DUPn` copies a MOP bootstrap written for SIMH (`pdp11_dup_boot.mac`, the board's CRC, MOP device type 10) and starts it; `SET DUPn PROGRAM={SECONDARY|TERTIARY|SYSTEM}`; HELP DUP Booting, HELP BOOT; `SET DUP DEBUG=DATA`. Fixes: DEC mode with CRC inhibit appends no CRC (known issue 124); a byte write to the TXDBUF character clears TSOM/TEOM (126); no crash of the TRC trace when SEND ends a message (125). With them DEC's SECDUP/TERDUP load a PDP-11 from VMS | after 27 |
| 29 | `opensimh_29_dmv_mp_boot_v4.patch` | DMV11/DMP11/DMR11 boot: an Enter MOP Mode from the load host is answered with Request Program at once, also before the first poll of a multipoint tributary: VMS NCP LOAD NODE now loads a PDP-11 tributary (known issue 127); v2: the HELP DUP Booting example gives the other end in ATTACH (`port,CONNECT=host:port`), the DUP has no PEER; v3: the DMP11/DMV11 report a maintenance message received while starting or running with 012, not 014 ("while halted"), so VMS serves a PDP-11 that boots on its own over a DMV11/DMP11 (known issue 128); v4: BOOT DUPn answers VMS's MOP code 12 and Enter MOP Mode at once, so VMS loads it over a DMF32 sync line too (known issue 129) | after 28 |
| 30 | `opensimh_30_nopeer_v2.patch` | DMC11/DMR11/DMP11/DMV11, DMF32 and DMB32 sync line: `SET <unit> NOPEER` clears a PEER (only while detached), so a station that had a PEER can listen again; before, no command could clear it (known issue 131); `combo_sync_clear_peer()`; HELP texts; v2: HELP DMC/DMP/DMV Configuration Set Peer names NOPEER | after 29 |
| 31 | `opensimh_31_listen_reuse_v1.patch` | SOCK: every listening socket gets SO_REUSEADDR (not on Windows, which keeps SO_EXCLUSIVEADDRUSE unless -U): a port can be attached again at once after a simulator with connections on it exited; before "bind error 98 - Address already in use" for about a minute, -U only helped on both simulators (known issue 132); HELP of the multiplexer attach | after 30 |
| 32 | `opensimh_32_duv11_v2.patch` | DU11 (Unibus, device DU) and DUV11 (Qbus, device DUV; PDP-11, MicroVAX I, II, 3900): new `PDP11/pdp11_duv.c` from DEC's manuals: registers, character-level synchronous/isochronous engine with fill/DNA, sync search, strip sync, overrun, parity; maintenance modes bit by bit; whole DDCMP messages on the line (framer by the header count); `BOOT DUn`/`BOOT DUVn` (PDP-11) with a MOP bootstrap written for SIMH (`pdp11_duv_boot.mac`, software CRC, device type 2); the MOP part of the DUP/DUV bootstraps shared (`pdp11_mop_boot.mac`), `ddcmp_msg_size()` shared with the DUP; DUP11 fixes: W3, SET ADDRESS, description, HELP (known issues 134-138); v2: HELP DU/DUV names the device's board (141); VMS V4.7 loads SECDUV, TERDUV and a system over the DUV11 | after 31 |
| 33 | `opensimh_33_rsx_sync_v1.patch` | DECnet-RSX on every SIMH synchronous device (four commits): KMC11 DIB vector count per KMC, `SHOW KDP VECTOR` for all KMCs (known issue 142); the disabled DMV no longer sizes the DMP's shared DIB (143); KMC11 transmit kill reports the descriptor in use (144); DU11/DUV11 receive a message after 8 sync characters, a message kept across a resync, character time 1000 at SPEED=0 (145) | after 32 |
| 34 | `opensimh_34_loopback_v1.patch` | Loopback test connectors and maintenance loops: `sim_tmxr.c` keeps the connector of `ATTACH ...,Loopback` apart from the device's own loop, so resets and maintenance modes no longer remove it, and loops the modem leads as DEC's H325; `ATTACH DMCn/DMPn/DMVn LOOPBACK` without PEER or port; DU11/DUV11 `SET CONNECTOR=H315\|H325\|DEFAULT`; DZ11 CSR MAINT, DL11 transmitter maintenance bit, DH11 SCR maintenance bit, DHU11/DHV11 automatic echo and remote loopback; HELP (known issues 146-151) | after 33 |
| 35 | `opensimh_35_help_show_v2.patch` | HELP and SHOW from the audit of every PDP-11 and VAX simulator (`docs/HELP_SHOW_audit.md`): `HELP <dev> SET` lists the line settings of the sync devices with one line (`set DMC0 ...`, known issue 153); the DMC/DMP/DMV show every setting in plain SHOW, SHOW name CORRUPTION on the DMC (154); line ends of SHOW RLn OPEN/LOAD (155) and SHOW CPU NOAUTOBOOT (156); HELP VH on the Unibus VAXen (157); attach help, descriptions and SET help texts for the devices that had none; v2: SET of a display-only item says "Non-settable parameter" and HELP SET no longer lists it, in every simulator (158) | after 34 |
| 36 | `opensimh_36_ka820_vds_v3.patch` | VAX 8200 for DEC's VAX Diagnostic Supervisor (`docs/KA820_VDS_design.md`): KA820 boot RAM and EEPROM (`ATTACH KAn file`, `SET KAn EEPROM=WRITE`; EVSBA and EBKAX took a machine check, known issue 159), machine check logout (160, also the 780's VA), MFPR NICR (161), serial-line units 1-3 as device SLU with telnet/serial lines (162), the 8200 watch chip as on the PCI bus (163, 164), control store patches (165), KA820 BIIC registers and byte/word writes (166, 177), IPINTR mask (167), RXCD to the own node (168), PCntl CSR writes (169), passive release (170), cache disable and forced parity (171), MS820 ECC diagnostic mode derived from EBKAX (172), RCX50 byte lanes (173); v2: `ATTACH -R KAn` (178), DTYPE loaded from the EEPROM and ATTACH/DETACH of the EEPROM as a power-up (179; a saved `EEPROM.IMA` of DEC's EBUCA attaches as it is), the console RCX50 as EBKAX tests 33/34 check it (180: identification register, an interrupt for every function with RXIE, busy null bytes, ERROR bit, status registers, Maintenance Mode pattern, extended functions), `ATTACH -R CSn` (182); v3: `SET KAn EEPROM=WRITE\|NOWRITE` works (183) | after 35 |
| 37 | `opensimh_37_rq_map0_v1.patch` | RQ mapped transfers (the KDB50 on the VAX 8200/8300): physical address 0 is a valid map result, so the VMS crash dump of page frame 0 is written; a write whose first word cannot be fetched ends with a host buffer access error instead of never completing. VMS V4.7 and V5.5 SHUTDOWN (also with automatic reboot) from a KDB50 system disk no longer hang at `RUN SYS$SYSTEM:OPCCRASH` (known issue 184) | after 36 |
| 38 | `opensimh_38_ka820_toy_v1.patch` | VAX 8200/8300: the KA820 watch chip is battery-backed: valid from power-up, a reset leaves it alone, without a TODR file it starts from the host's time with VMS's year 82, with `ATTACH TODR file` it keeps the time the program last set across simulator runs (TOY file 20 bytes); VMS no longer asks for the date and time at every boot (known issue 185); HELP WTC, HELP TODR ATTACH | after 37 |

Patch 6 comes before patch 5; patches 7 to 38 come last, in that order. The whole series:

```
git checkout -b <branch> 87eb7d5
git am --keep-cr opensimh_1_dmv11_v11.patch opensimh_2_dmf32_v6.patch opensimh_3_vax8200_uba_fix.patch \
                 opensimh_4_dmc_ultrix_v8.patch opensimh_6_rb730_v2.patch opensimh_5_sound_v38.patch \
                 opensimh_7_vax8300_mp_v1.patch opensimh_8_dmb32_v1.patch opensimh_9_kdb50_v4.patch \
                 opensimh_10_debna_v2.patch opensimh_11_klesib_v3.patch opensimh_12_dmb32_sync_v1.patch \
                 opensimh_13_realism_v1.patch opensimh_14_vaxbi_config_v1.patch \
                 opensimh_15_ka820_clock_v1.patch opensimh_16_dmb32_trib_v1.patch \
                 opensimh_17_ts_online_v1.patch opensimh_18_dmv11_boot_v3.patch \
                 opensimh_19_rq_xtime_v1.patch opensimh_20_help_boot_v1.patch \
                 opensimh_21_dmp_dmr_boot_v4.patch opensimh_22_pdp11_console_cache_v1.patch \
                 opensimh_23_deuna_boot_v2.patch opensimh_24_dmc_bootstrap_v1.patch \
                 opensimh_25_tmxr_peer_v1.patch opensimh_26_wait_interrupt_v1.patch \
                 opensimh_27_xq_boot_v3.patch opensimh_28_dup_boot_v1.patch \
                 opensimh_29_dmv_mp_boot_v4.patch opensimh_30_nopeer_v2.patch \
                 opensimh_31_listen_reuse_v1.patch opensimh_32_duv11_v2.patch \
                 opensimh_33_rsx_sync_v1.patch opensimh_34_loopback_v1.patch \
                 opensimh_35_help_show_v2.patch opensimh_36_ka820_vds_v3.patch \
                 opensimh_37_rq_map0_v1.patch opensimh_38_ka820_toy_v1.patch
```

The same work as git branches of the fork:

| Branch | Content | Built on |
|---|---|---|
| `master` | Open SIMH 87eb7d5, unchanged | |
| `dmv11-dmp11` | patch 1 | `master` |
| `dmf32` | patch 2 | `dmv11-dmp11` |
| `dmc-ultrix` | patch 4 | `dmv11-dmp11` |
| `vax8200-uba` | patch 3 | `master` |
| `rb730` | patch 6, as 5 separate commits | `master` |
| `sound` | patch 5 (with the Visual Studio project changes): a root snapshot commit 2f3bbe8 (the `rb730` tree plus sound up to patch 5 v15), then one commit each for the TS tapes, the TS fixes, the TK50, the TQ position fix, the smooth TK50 sounds and the fixes of 2026-11-09 (sim_tape position, calibration marker, throttle), SHOW TRANSPORT during moves, the audible reposition and the STRSHIFT register, the fixed RA drives, the SDI rules, the SDI bus rule, the RA81/RA80 start times, the RX02 floppy; its tree is `rb730` + patch 5 | `rb730` (tree, not history) |
| `vax8300-mp` | patch 7, as work commits | `integration` |
| `dmb32` | patch 8, as work commits | `vax8300-mp` |
| `kdb50` | patch 9, as work commits | `dmb32` |
| `debna` | patch 10 | `kdb50` |
| `klesib` | patch 11 | `debna` |
| `dmb32-sync` | patch 12 (two commits: DMB32 sync line, DMF32 on the shared code) | `klesib` |
| `realism` | patch 13 (two commits: enable checks as a dry run, SET REALISM) | `dmb32-sync` |
| `vaxbi-config` | patch 14 (two commits: nodes, boards, SHOW BI; the warning above 8 boards) | `realism` |
| `ka820-clock` | patch 15 (two commits: clock IPL 16 and the diagnostic test; IPIR) | `vaxbi-config` |
| `dmb32-trib` | patch 16 (CTS follows RTS on the DMB32 sync line) | `ka820-clock` |
| `ts-online` | patch 17 (TS ON-LINE switch visible) | `dmb32-trib` |
| `dmv-boot` | patch 18 (four commits: switch packs and boot; line kept up, SP 404; DTR rule, MOP debug, maintenance transmit fix; PROGRAM, SP 1000) | `ts-online` |
| `rq-xtime` | patch 19 (RQ XTIME 1000 on the VAX) | `dmv-boot` |
| `help-boot` | patch 20 (PDP-11 HELP BOOT, HELP DMV modes) | `rq-xtime` |
| `dmp-dmr-boot` | patch 21 (four commits: DMP11/DMR11 switches and boot, known issue 90; DMC11 switch packs, known issue 99; HELP BOOT/ROM, connection poll, known issues 101, 102; DTR kept at master clear, known issues 103, 105) | `help-boot` |
| `m9312-roms` | patch 22 (PDP-11 hit/miss register, console DL11 maintenance loopback and RESET, TTI debug NUL) | `dmp-dmr-boot` |
| `deuna-boot` | patch 23 (DEUNA/DELUA BOOT port command, XU fixes; BOOT XU, HELP XU Booting) | `m9312-roms` |
| `dmc-bootstrap` | patch 24 (BOOT DMCn MOP bootstrap, known issue 115) | `deuna-boot` |
| `tmxr-peer` | patch 25 (closed incoming connections discarded, known issue 116) | `dmc-bootstrap` |
| `wait-interrupt` | patch 26 (the prompt's waits end on Ctrl-E/Ctrl-C, HELP SET REALISM: SET -N, known issue 117) | `tmxr-peer` |
| `xq-boot` | patch 27 (three commits: BOOT XQ/XQB with the boards' boot ROMs, sim_ether double free, known issues 118-120; system ID source address, 121; station address after a software reset, 123) | `wait-interrupt` |
| `dup-boot` | patch 28 (five commits: CRC inhibit, 124; BOOT DUPn with SET DUPn PROGRAM and HELP; trace crash, 125; TXDBUF byte write, 126, DEBUG=DATA; HELP BOOT) | `xq-boot` |
| `dmv-mp-boot` | patch 29 (four commits, the fourth: BOOT DUPn answers code 12, known issue 129; Enter MOP Mode answered while booting, known issue 127; HELP DUP example; control response 012, known issue 128) | `dup-boot` |
| `nopeer` | patch 30 (two commits: SET ... NOPEER, known issue 131; HELP Configuration Set Peer) | `dmv-mp-boot` |
| `listen-reuse` | patch 31 (listening sockets reusable, known issue 132), then the second commit of patch 30 again (cherry-picked; same tree as the patch series) | `nopeer` (first commit) |
| `duv11` | patch 32 v2 (two commits: DU11/DUV11, BOOT DUn/DUVn, shared MOP bootstrap part, DUP11 fixes 134-138; HELP DU/DUV fix 141) | `listen-reuse` |
| `rsx-sync` | patch 33 (four commits: KMC11 vector count, 142; DMP/DMV DIB, 143; KMC11 kill report, 144; DU11/DUV11 receive preamble, 145) | `duv11` |
| `loopback` | patch 34 (loopback connectors and maintenance loops, known issues 146-151) | `rsx-sync` |
| `help-show` | patch 35 v2 (two commits: HELP and SHOW from the audit, known issues 153-157; "Non-settable parameter", 158) | `loopback` |
| `ka820-vds` | patch 36 v3 (three commits: KA820/MS820 for the VAX Diagnostic Supervisor, known issues 159-177; EEPROM DTYPE/power-up, RCX50, 178-182; EEPROM switch, 183) | `help-show` |
| `ka820-eeprom` | the work commits of patch 36 v1 (same tree as the first commit of `ka820-vds`; may be deleted) | `help-show` |
| `rq-map0` | patch 37 (RQ mapped transfers from physical address 0, known issue 184) | `ka820-vds` |
| `ka820-toy` | patch 38 (battery-backed KA820 watch chip, known issue 185) | `rq-map0` |
| `integration` | patches 1, 2, 3, 4, 6, 5, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36 (as work commits) | `master` |
| `notes` | these docs, tools, tests and patch files (no SIMH code) | |

The chain `kdb50` → `debna` → `klesib` → `dmb32-sync` → `realism` was restacked on 2026-11-17 (the fixes of that day had gone onto `kdb50` and `debna` separately); the top of the chain has the same code as the patch series and `integration`.

A failed `git am` leaves `.git/rebase-apply`; clear it with `git am --quit`
(not `--abort`, which moves the branch back) before trying again.

## Device facts settled so far

- **RB730 (VAX-11/730 IDC)**, from EK-RB730-TD-001 (Sep 1982): at most **one R80 and up to three RL02, or four RL02** (figure 3-2); SIMH refuses a second RB80 (patch 6 v2). Drive addresses: the 2-bit drive select (control word bits 8-9) gives addresses 0-3; each RL02 gets its address from the address plug in the drive, the R80 from the logic plug on its operator panel (reported over R80 SELECT ADDRESS 1/2, valid only with R80 PLUG VALID). No address is reserved for the R80: it may be any of 0-3. If the R80 and an RL02 have the same address the IDC selects the R80 (address compare); the RL02 status has a Drive Select Error bit for "multiple drives responding to one address". In SIMH the unit number is the address, so duplicates cannot occur.
- **TS device (realism mode):** on the Unibus a TS11 (TS04 transport, EK-OTS11-TM-003: 45 in/s, start/stop for every record, rewind 150 in/s), on the Qbus a TSV05 (TS05 transport, EK-TSV05-UG-003: 25 in/s streaming, rewind 130–180 in/s, load 30 s, unload 15 s). VMS V4.7 names it MSA0 on both. A subsystem initialize with the ON-LINE switch on rewinds the tape (TS11 manual). The TS11 manual's scan lacks pages 4-4/4-5 (loading); TS11 load/unload 8 s each are provisional.
- **TK50 (TQ device, realism mode):** TQK50 on the Qbus, TUK50 on the Unibus (EK-OTK50-TM-002, EK-TUK50-OM-001): 75 in/s, 45 KB/s, 22 serpentine tracks on 600 ft, rewind about 80 in/s (up to 90 s), load 10–15 s, calibration of a new cartridge about 2 min, unload 9 s; 32 KB buffer and 60 in back-up after Ulli's TZ30 recording (provisional). In SIMH the Unibus VAXen default to the TU81: `SET TQ TK50` selects the TUK50. VMS V4.7 starts the TMSCP port only at the end of the startup (MUA0 about 30 s after the login).
- **RA drives (RQ device, realism mode):** every RA drive has a RUN/STOP switch, the fixed ones too (RA80/RA81 User Guides EK-0RA80-UG-001, EK-0RA81-UG-001; RA90/RA92 User Guide EK-ORA90-UG-002; RA7x/SA7x Pocket Reference Guide EK-RSA7X-PG-002). Published: RA80 3600 rpm, seek 6/25/50 ms, start 40 s (UG max., 15 s typical; brochure 50 s), stop 20 s; RA81 3600 rpm, 7/28/50 ms (UG maxima; brochure 6/28/52), start 20 s, stop 20 s (UG maxima; brochure start 50 s); the drive manuals win over the brochure; RA82 (Computer History Wiki) 3600 rpm, 6/24/38 ms, 50 s / 20 s; RA90 3600 rpm, 5.5/18.5/31.5 ms, start 40 s; RA92 3405 rpm, 3/16/29 ms, start 40 s; RA70 4000 rpm, average 19.5 ms, start 59 s, stop 15 s (CHW); RA71/RA73 3600 rpm (RA72 not stated), spindle at speed within 15 s; no RA71/72/73 seek times found (provisional from the RF72: average 13.3 ms). SIMH's RA80 has 237,212 LBNs, 248 more than the User Guide, as a real RA80 reports (known issues 41, DONE). In the realism mode RA (SDI) drives only on a UDA50, UDA50A, KDA50 or KDB50, at most 4 drives each, the UDA50/UDA50A only on the Unibus and the KDA50 only on the Qbus (Ulli, 2026-11-10); an SDI controller only connects SDI drives: SET REALISM ENABLED and SET RQ <SDI type> disable unattached other units (e.g. the default RD54 units) with a message, an attached one is refused; enable a unit again with SET RQn ENABLED, one at a time, before giving it an RA type (Ulli, 2026-11-16, known issues 68). VMS V4.7 cannot mount its system disk on an RA90 or RA92 (also unmodified SIMH, normal mode). In the realism mode RX50 drives only on an RQDX1/RQDX3/RQDX4 or RUX50, a RUX50 only with RX50 drives; RX50 units on other controllers are disabled with a message; two RX50 units with consecutive unit numbers are one drive (Ulli, 2026-11-11). A PDP-11 keeps the RQDX3 after SET CPU 11/70 (known issues 50), so there is no bus rule for the RX50 controllers.
- **VAX 8600 console RL02 (CS):** an RL02 on the RLV12 of the console processor (a T-11); the VAX moves one 512-byte block per transfer, a word at a time, through STXCS/STXDB; VMS calls it CSA1 (SYSGEN CONNECT CONSOLE). Standard RL02 pack format (4.3BSD crl(4)). In the realism mode it has the RL02's LOAD button (SET CS ONLINE/OFFLINE, 40 s / 30 s); with the drive stopped VMS MOUNT asks the operator and completes when it comes up.
- **TU58 (TDC, VAX-11/730/750 console TD):** 512 blocks on two tracks of 1024 records of 128 bytes, read/write 30 in/s, search 60 in/s, 38.4 kbaud (TU58 User's Guide EK-0TU58-UG-004); in the realism mode a random block takes about 9 s, an RT-11 boot from TU58 about 3 min (record order inferred: 1:2 interleave). VMS V4.7 reaches the console TU58 as CSA1 after SYSGEN CONNECT CONSOLE. RT-11 needs DD.SYS (in the V5.3 kit, not in Ulli's V5.7 RX02 kit); `tests/tu58/mkdd.ini` builds a bootable RT-11 TU58.
- **DMB32 sync line (DMB-SYNC, VAX 8200/8300)**, EK-DMB32-UG-001 and EK-DMB32-TD-001 (`docs/DMB32_VAX8200_design.md` section 11): DDCMP framing only (the host runs the protocol), two buffers per direction, completions in SBUF; VMS V5.5 SIDRIVER, device SIA0, DECnet line and circuit DMB-0. VMS V4.7 has no SIDRIVER; the V5.5 driver backported by binary patching (Ulli's copy only, `docs/SIDRIVER_V47_backport.md`) works under V4.7 as DDCMP POINT and TRIBUTARY. SIDRIVER does not support DDCMP CONTROL (NCP: "Invalid parameter value, Protocol", V5.5 too). `SET DMB-SYNC PEER=host:port`, `ATTACH DMB-SYNC port`, partners DMC/DMR/DMP/DMV/DMF/DMB. VMS V4.7 calls the DMV11 line DMP-0.
- **DEBNA (ET, VAX 8200/8300)**, EK-DEBNX-IN-001 and the NetBSD driver, settled with VMS V4.7 (`docs/DEBNA_VAX8200_design.md` section 9): DTYPE 410F, BVP NI port; VMS shows "BI - AIE Adapter with NI port only", device ETA0, DECnet line/circuit **BNT-0** (not ET-0). Tested with DECnet to a MicroVAX II (DELQA) over a SIMH UDP link (`tests/debna/`). The 8200 family can boot from the network (`B ETx0`, console EEPROM boot program ET), but SIMH's built-in VMB has no DEBNA driver (known issues 69).
- **KLESI-B (TB, VAX 8200/8300)**, from the ULTRIX V2.0 sources (`bla.c`, `buareg.h`), settled with VMS V4.7 (`docs/KLESIB_VAX8200_design.md`): BI type 0103, the DWBUA's registers and map, a TMSCP port at 774500 on its internal Unibus, interrupt vector = vector offset register | port vector. VMS V4.7 shows "BI - LESI Adapter"; its port is PTB (MUB, TQ stays PTA/MUA) or, without the DWBUA, PTA/MUA. The TQ code serves both controllers (TQ = controller 0, TB = controller 1). **SET UBA DISABLE** (VAXBI-only mode) removes the DWBUA and disables every enabled Unibus device (refused while one is attached); SET UBA ENABLE restores them (Ulli, 2026-11-16). No boot from TB (the 8200's VMB has no tape driver).
- **VAXBI configuration (VAX 8200/8300, patch 14):** 16 nodes, all configurable (`SET dev NODE=n`, 0-15 or A-F, refused when used). Defaults as on a real machine: DWBUA 0, KA1 1, KA0 2 (VMS: primary CPU 02), KDB50 4, DMB32 5, KLESI-B 6, DEBNA 7, MCTL0-MCTL7 on 15-8. Memory: MS820-AA 2MB (T1008), MS820-BA 4MB (T1019), MS820-CA 16MB (T1040), all BI device type 0001; up to 12 boards; `SET CPU` 4M 2xAA, 8M 2xBA, 16M 4xBA, 32M 2xCA, 48M 3xCA, 64M 4xCA, 128M 8xCA (realism: the end), 256M/512M on SIMH-only 128MB boards. VMS (V4.7, V5.5) uses at most 8 memory boards (known issues 80). Rules: at most 3 KLESI-B, 2 DEBNT/DEBNA, 4 storage options; realism: DEBNA above every KLESI-B. `SHOW BI`, `SHOW MCTL`, `HELP MCTL` (`docs/VAXBI_config_VAX8200_design.md`).
- **KA820 interrupt levels** (EK-KA820-TM-003 tables 5-1, 5-2; patch 15): interval timer IPL 16 (not the 11/7xx's 18; VMS V5.5 SMP relies on it, known issues 81), VAXBI devices 14-17, IPINTR, RXCD, console RX50 and serial lines 14, CRD 1A. DEC's generic EVKAA expects the clock above IPL 17 and is skipped on the 8200.
- **PDP-11 boot devices** (`HELP BOOT`, patch 20): Unibus and Qbus: RL, RX, RP/RS/TU (Massbus; SIMH also on the Qbus), RQ-RQD, TQ, TS, TDC, ROM; Unibus and 18-bit Qbus (at most 256 KB): RK, HK, RY, RR, TM; Unibus only: RF, TC, TA; Qbus only: XQ, XQB (`BOOT XQ`: the board copies its boot ROM, a copy of DEC's in SIMH, into memory and it boots by MOP; works since patch 27 with the DEQNA, DELQA, DELQA-T), DMV; Unibus only, since patch 21: DMP; since patch 23 v2: XU (`BOOT XU`, a bootstrap in place of the 'XE' ROM); since patch 24: DMC (`BOOT DMCn` for the DMC11 and DMR11, a MOP bootstrap written for SIMH in place of the 'XM' ROM; also remote load detect into a boot ROM or the board's own load); since patch 28: DUP (`BOOT DUPn` for the Unibus DUP11, a MOP bootstrap written for SIMH; the board has no boot logic).
- **PDP-11 boot ROMs** (2026-11-22): SIMH has no images of its own; `BOOT CPU` starts the image attached to ROM0. The ROM device takes a flat file of 16-bit words, low byte first, the file size being the ROM size (`SET ROM0 ADDRESS=17773000`, `ATTACH ROM0 file`). DEC's M9312 boot ROMs: Don North's (AK6DN) listings and PROM files (github.com/ak6dn/ak6dn.github.io, PDP-11/M9312); `tools/m9312_lst2bin.py` builds an image and checks it against the PROM files. The DECnet set 'XM' (23-862A9/863A9/864A9, sockets 1-3, entry 173004 for unit 0) boots a PDP-11 over a DMR11 (`BOOTOFFSET=4`) or DMC11 (`BOOTOFFSET=2`, words): Request Program 8,12,1,0, one Memory Load with Transfer Address stored at 0 and started at 6. The images (DEC firmware) are not in the repository.
  Console/diagnostic ROMs (1024x4 PROMs, 256 words at 165000-165777, `SET ROM0 ADDRESS=17765000`, boot ROMs then on ROM1) also work: 23-248F1 (11/04, 11/34: diagnostics, console prompt `@`, L/E/D/S, boot by device code such as `XM0`), 23-446F1 (11/44) and 23-616F1 (11/60, 11/70; switch register boot at 165744) diagnostics, 23-774F1 (11/24) diagnostics; boot ROMs 'PR/TT' 23-760A9 (bootstrap loader, PC11 or console), 'ZZ' 23-ZZZA9 (continuous diagnostics with the 248F1) and 'XE' 23-E32A9/E33A9 (DEUNA/DELUA, up to the address printout). SIMH limits found: hit/miss register always 0 (616F1 cache test halted), no console DL11 maintenance loopback (774F1), a RESET dropped the console character in progress (known issues 106-108, fixed in patch 22), no DEUNA BOOT port command (109, implemented in patch 23: the 'XE' ROMs now boot a PDP-11 over Ethernet, also with DEC's own UNA loaders SECUNA/TERUNA from DECnet-11M V4.2, `tests/deuna_boot`). Tests and image recipes: `tests/m9312_roms/`.
- **DMV11** only on Qbus (MicroVAX I, MicroVAX II, MicroVAX 3900, Qbus PDP-11): `SET DMV ENABLE`.
  One DMV11 board is one synchronous line; `SET DMV LINES=n` gives n boards.
- **DMV11 switch packs and boot** (EK-DMVQM-UG-003, patch 18, `docs/DMV11_switches_boot_design.md`):
  E101 (mode enable, boot unit, auto answer, power-on boot, remote load detect,
  mode SW6-8, speed, interface) and E113 (tributary address/password); every
  switch ON by default. The mode switches act at master clear. The address
  switch is `TRIBUTARY=n`, because `ADDRESS` is the CSR address. The MOP boot
  is PDP-11 only (a MicroVAX cannot boot from a DMV11, Ulli): MOP device type
  34, Request Program for a secondary loader, takeover through the
  power-fail vector 24.
- **Test CPUs (Ulli, 2026-11-07):** Qbus changes are tested on the **microvax2** (the one Ulli uses most); a change for specific CPUs (e.g. the DMV11 on the MicroVAX I) is tested on the affected CPU(s).
  **DMP11** only on Unibus (VAX-11/730/750/780, 8200, 8600, Unibus PDP-11):
  `SET DMP ENABLE`. There is no DMP11 on Qbus VAXen. The DMC device has only
  `TYPE={DMC,DMR}`; `TYPE=DMP` was removed.
- **Tributary limits:** DMV11 12, DMP11 32 (VMS reports DEVICEFULL beyond).
  VMS NCP `DEFINE EXECUTOR MAXIMUM CIRCUITS` defaults to 16.
- **No SET DROPS.** A DMP/DMV line attached without a PEER listens for as many
  stations as the controller has tributaries.
- **Select flag:** a selected tributary owns the line until it sends a message
  with the select flag; meanwhile the control station sends to it without
  selecting it again. Selection timer 10 s (VMS V3.5 with a DMF32 holds the
  line about 3 s after a poll, so 3 s was too short). Without this, a DMF32
  tributary under VMS V3.5 restarted the line on every new logical link
  ("Line synchronization lost"). Patch 1 v9.
- **Polling:** the control station polls a tributary that has returned the
  line (ACK with select flag) after 0.5 s. A software DDCMP tributary may only
  transmit when selected; without polling its hellos could only follow the
  control station's, and every ~2 hours (beat of the two 15 s hello timers)
  the control station's 30 s listen timer expired ("adjacency down, listener
  receive timeout"). Patch 1 v10.
- VMS V3.5 does not adapt its listen timer (30 s) to the neighbour's hello
  timer: raising the control station's hello timer beyond 30 s makes the
  tributary drop the adjacency.
- **DMF32:** sync line and parallel interface poll once per clock tick (the
  former 1 ms poll prevented `SET CPU IDLE`). `SHOW DMF-SYNC` shows its own
  connection. VMS DMF32 sync driver: XGDRIVER, circuit DMF-0.
- **Idle:** VMS V3.5 needs `SET CPU IDLE=VMS`; `IDLE=OLDVMS` does not idle
  (unpatched Open SIMH too).
- `SET <dev> CORRUPTION=5` makes VMS DECnet copies fail on DMC, DMP and DMV
  alike (general behaviour, not investigated).
- SIMH prints `SHOW <unit>` without a space after a unit name
  (`DMF-SYNCattached`, `DZ-RCV-CONattached`): core behaviour, left alone.

## Tests that passed with the current chain

- dmctest kit (VMS V4.7 DMC/DMR/DMP/DMF/DMF+DMC, V3.7 DMC/DMR/DMP): PASS
  (DMP and DMF rerun on patch 1 v9).
- Multipoint mp3 (control station listening, tributaries 2 and 3, routing,
  copies, circuit off/on) on VAX-11/780 DMP11 and MicroVAX II DMV11: PASS.
- Two DMV11s in one MicroVAX II: PASS.
- VAX-11/730 DMF32 tributary under VMS V3.5 with a VAX-11/780 DMP11 control
  station under VMS V4.7: node hopping with SET HOST, 10 rounds, no restart;
  remote copies with 0 differences; idle line with the tributary's hello
  timer at 25 s: no adjacency loss in 10 min with polling (a loss without).
  Test scripts in Claude's workspace: hop.sh, hello25.sh, restart1.sh,
  restart4.sh (delivered to Ulli).
- VMS V3.5 on the VAX-11/730 with DMF-SYNC attached: 1.2 % host CPU.
- DECnet-RSX (Ulli's RSX-11M-PLUS V4.6, PDP-11/94, after a NETGEN for every
  SIMH sync device, two lines each) against VMS V4.7 (VAX-11/780 DMC11),
  `tests/rsx_decnet/synctest.py` v4: DMC-0..3 (DMC11, DMR11), DMP-0/1, DU-0/1,
  DUP-0/1, KDP-0-0/1: adjacency, LOOP NODE and NFT PASS, 12 of 12
  (2026-11-29, patch 33).  The KDZ lines load but do not run (no COMM IOP-DZ
  in SIMH).  `tests/duv11` all PASS (U2 v2).
- Loopback connectors (patch 34): RSX-11M-PLUS DECnet `NCP LOOP CIRCUIT`
  with `ATTACH ... LOOPBACK` on all 12 sync lines (`tests/rsx_decnet/loopconn.py`
  v6; the DU lines with `SET DUn CONNECTOR=H325`) PASS; `tests/loopback` L1-L7
  (DZ11, DU11, DL11, DH11, DHU11 maintenance modes and connectors) PASS
  (2026-12-01).
- HELP/SHOW (patch 35): the audit of the 22 PDP-11 and VAX simulators
  (`tests/help_audit`) run again: no SET item missing from HELP SET, no SET
  item without text, no SHOW without a line end, every attachable device with
  attach help, every device with a description; builds of all 22 with their
  diagnostics, `tests/dmv11_boot` (run_tests.sh v11), `tests/duv11`,
  `tests/loopback`, `tests/nopeer`: PASS (2026-12-01).
- VAX Diagnostic Supervisor on the VAX 8200 (patch 36, `tests/vds_8200`,
  Ulli's SYSMAINT-APR-86.RK07): EBKAX 56 of 58 tests pass at host speed with
  `SET CLOCK NOCATCHUP`, test 45 at THROTTLE 400K, test 47 has the known MAR/PC
  differences (known issue 174); EVSBA sizes KA0, its serial lines, the DWBUA
  and KDB50; the SLU telnet echo test PASS.  Regressions: VMS V4.7 on the 8200
  (boot, console floppy `tests/rx50_8200` vms1/t0, `tests/klesib` b1), V5.5 SMP
  on the 8300 (`tests/vax8300` smp55c.ini, smp55.ini at THROTTLE 400K), V4.7
  on the MicroVAX II, built-in diagnostics of vax8200, vax780, vax730,
  microvax3900: PASS (2026-12-02).  The V4.7 8300 START/CPU test needs
  VMS047_1.R81 again.
- Patch 36 v2 (2026-12-02): with the EEPROM image of a real KA820 (BL-FG80D's
  `EEPROM.IMA`, `tests/vds_8200/eeprom.ini`) EBKAX has the same 3 errors (45,
  47) as with SIMH's defaults (v1: 7, tests 33/34 on the RCX50, known issue
  180) and EVSBA 0; `tests/ka820_eeprom/dtype.ini` (DTYPE 282B0105 defaults,
  202B0105 and 903B0105 from the two real images, patches loaded at ATTACH);
  console RCX50 with VMS V4.7: vms1.ini unchanged, t0.ini, STABACKIT
  stab1.ini, BOOT CS0 into standalone BACKUP (`tests/rx50_8200/boot1.ini`,
  new); `tests/klesib` b1, `tests/vax8300` mp3 boot, smp55c.ini, vax8200
  diagnostics: PASS.
- Patch 37 (2026-12-05, known issue 184, `tests/shutdown_8200`): VMS V4.7
  SHUTDOWN from the KDB50 in Ulli's configuration (sd_kdb.ini) reaches
  "SYSTEM SHUTDOWN COMPLETE" (before: hung at OPCCRASH), with automatic
  reboot and CONHALT it boots again (sd_reboot.ini); VMS V5.5 on the 8300
  stops CPU 1 and reboots (sd_v55.ini); VMS V4.7 on the MicroVAX II (RQDX3)
  shuts down (sd_uv2.ini); builds of vax8200, microvax2, vax780, pdp11 with
  their built-in tests (vax8200 and vax780 diagnostics, register sanity
  checks; the MicroVAX II has no diagnostics): PASS.
- Patch 38 (2026-12-05, known issue 185, `tests/todr_8200`): VMS V4.7 on the
  8200 without a TODR file boots and reboots without a date prompt at today's
  date (T1); with `ATTACH TODR` the time VMS set comes back in the next
  simulator run (T2); VMS V5.5 on the 8300 boots and reboots without a
  prompt (`tests/shutdown_8200` v2, sd_r1.ini v2: the second boot is seen at
  the login prompt), sd_reboot and sd_uv2 PASS; EBKAX as before (tests 45,
  47; watch chip tests 48/49 pass); builds of vax8200, microvax2,
  microvax3900 with their built-in tests: PASS.  New rule (Ulli): test shutdown as well as boot.
- DMV11 switch packs and MOP boot, PDP-11 (`tests/dmv11_boot/run_tests.sh`,
  T1-T6): PASS; DMV11 master clear signature on microvax1/2/3900: PASS
  (2026-11-20, again 2026-11-21 with v2).
- VMS V4.7 froze after the date at boot when SIMH completed its 60 KB
  read of F11BXQP.EXE within a few hundred instructions (known issues 97,
  also plain Open SIMH). Fixed by patch 19 (RQ `XTIME` 1000): SET NOASYNCH
  3 of 3 boots (before 0 of 3), two simultaneous boots without IDLE 10 of
  10, with SET NOASYNCH 6 of 6 (`tests/vms_boot_freeze/`). Disk regressions
  with patch 19 (2026-11-21): RA console ra1-ra7 and RC25 c1-c10 as before,
  RA VMS N1, RX50 VMS vms1 (0 differences), DMV11 (microvax2) and DMP11
  (vax780, UDA50) pair runs PASS.
- VMS V4.7 (MicroVAX II) loads a PDP-11/73 over a DMV11 with `NCP LOAD NODE`
  (`tests/dmv11_vmsload/run.sh`): PASS (2026-11-21). VMS sends the secondary
  loader as one Memory Load with Transfer Address at address 6, so it must be
  position independent. With `SET DMV0 PROGRAM=SYSTEM` VMS sends the
  `LOAD FILE`: Ulli's remwrt (32548 bytes, 128 Memory Loads) loads and runs.
- VMS V4.7 DECnet regressions after patch 21 v4 (`tests/dmv_regress/pair.sh` v7):
  DMC11, DMR11 (vax780), DMV11 (microvax2), DMP11 (vax780) point-to-point,
  DMV11 and DMP11 multipoint: PASS (2026-11-22).
- DEC's M9312 console/diagnostic and boot ROMs (`tests/m9312_roms/run_tests.sh`,
  C1-C7, P1-P3, Z1, X1): PASS (2026-11-22, with the known issues 106-109 as
  expected results); `tests/dmv11_boot/` with mopctl.py v10: T1-T6, P1-P4,
  R1-R7 PASS. After patch 22: C1-C7, P1-P3, Z1, X1, D1, L1 and the
  dmv11_boot tests PASS (no PDP-11 OS image in the workspace for a boot).
- DEUNA/DELUA BOOT (`tests/deuna_boot/run_tests.sh`, B2-B8): PASS
  (2026-11-22, patch 23), B7 with DEC's SECUNA/TERUNA; VMS V4.7 DECnet over
  a DEUNA, two vax780 (`tests/dmv_regress/pair.sh` v8, `DEV=UNA`): PASS.
- BOOT DMCn (patch 24): `tests/dmv11_boot/` T1-T6, P1-P4, R1-R10 PASS
  (2026-11-23); VMS V4.7 as the load host over a DMC11
  (`tests/dmc_boot/vmsdmc.sh`): secondary loader PASS, system load 3 of 3
  with one connection; with patch 25 also 4 of 4 with PEER on both sides
  (before 2 of 4, known issue 116); VMS DECnet
  pair over a DMC11 (`pair.sh` `DEV=DMC`): PASS.
- Patch 25 (sim_tmxr): VMS DECnet pairs DMC11, DMR11, DMP11 (vax780), DMV11
  (microvax2): PASS; `tests/dmc_boot` d1/deadconn PASS (2.9 s, before
  15.5 s); dmv11_boot and deuna_boot tests PASS (2026-11-23).
- Net boot of a PDP-11/83 from VMS V4.7 (VAX-11/780, DEUNA) over a DEQNA, DELQA and
  DELQA-T with SECQNA/TERQNA and Ulli's RSX-11M standalone BRU (`tests/deuna_boot/vmshost_xq.sh`,
  B13): PASS with patch 27 v3 (2026-11-25); Ulli: DEUNA (11/70) and DEQNA (11/83) PASS.
- Patch 27 (XQ boot): `tests/xq_boot` Q1-Q6 PASS; VMS V4.7 DECnet pairs on two
  MicroVAX II over a DELQA and a DEQNA (`pair.sh` v9 `DEV=QNA|DEQNA`): PASS;
  `tests/deuna_boot` PASS (2026-11-24).
- VMS V4.7 DECnet regressions after patch 18 v3 (`tests/dmv_regress/pair.sh`,
  two nodes, copies there and back, circuit off/on, `SET CPU IDLE=VMS`):
  DMV11 and DMP11, point-to-point and multipoint: PASS (2026-11-21).

## Other docs on this branch

| File | What it is |
|---|---|
| `tests/dmv_regress/`, `tests/dmv11_vmsload/` | VMS V4.7 DECnet regression for the DMV11/DMP11 (pair.sh, point-to-point and multipoint) and, since v7, the DMC11/DMR11 (DEV=DMC|DMR); VMS V4.7 loading a PDP-11 over the DMV11 |
| `tests/dmc_boot/`, `tools/dmc_bootstrap/mkdmcboot.py` | BOOT DMCn (patch 24) with VMS V4.7 as the load host over a DMC11/DMR11 (`vmsdmc.sh`); the converter from the bootstrap's object file to `PDP11/pdp11_dmc_boot.h`; design in `docs/DMV11_switches_boot_design.md` section 10 |
| `docs/DEUNA_boot_design.md`, `tests/deuna_boot/` | the DEUNA/DELUA BOOT port command (patch 23): facts from the DEUNA TM, the DELUA UG and DEC's UNA loaders, design, tests B2-B8 with a Python MOP load host (`mophost.py`) |
| `tools/m9312_lst2bin.py`, `tests/m9312_roms/` | builds a PDP-11 ROM device image from M9312 boot and console PROM listings, checked against the PROM programmer files (v2: 1024x4 console PROMs, PC-relative words); tests of DEC's console/diagnostic and boot ROMs in SIMH (C1-C7, P1-P3, Z1, X1; `mkbstape.py` makes bootstrap tapes) |
| `docs/DMV11_switches_boot_design.md`, `tests/dmv11_boot/` | the DMV11 switch packs and primary MOP boot (patch 18): manual facts, commands, implementation, tests T1-T6 with a Python MOP control station |
| `docs/SIDRIVER_V47_backport.md`, `tools/sidriver_v47/` | VMS V5.5's SIDRIVER (DMB32 sync line) backported to VMS V4.7: method, patches, installation, tests (the patched driver itself goes to Ulli only) |
| `docs/VAXBI_config_VAX8200_design.md`, `tests/vaxbi/` | the VAXBI configuration of the VAX 8200/8300 (patch 14): nodes, memory boards, rules, VMS results (VMS uses at most 8 memory boards) |
| `docs/KLESIB_VAX8200_design.md`, `tests/klesib/` | the KLESI-B (TB) and the VAXBI-only mode: design, decisions, VMS V4.7 tests (b1-b4) |
| `tools/rx50/` | VAX 8200/8300 RX50 floppy images: RT-11/EXCHANGE and Files-11 (ODS-2, ODS-1) listers and extractors, KA820 EEPROM image decoder; EBUCA's saved `EEPROM.IMA` attaches as SIMH's EEPROM file (`ATTACH KAn`) |
| `tests/shutdown_8200/` | VMS SHUTDOWN tests (patch 37, known issue 184): V4.7 from the KDB50 in Ulli's configuration, with automatic reboot, V5.5 on the 8300 with reboot, V4.7 on the MicroVAX II; every test boots, logs in and shuts down |
| `tests/todr_8200/` | the VAX 8200 watch chip and VMS's date prompt (patch 38, known issue 185): T1 without a TODR file, T2 with one over two simulator runs |
| `tests/loopback/` | loopback test connectors and maintenance loops (patch 34): DZ11, DU11, DL11, DH11, DHU11, ATTACH ... LOOPBACK of the sync devices |
| `docs/HELP_SHOW_audit.md`, `tests/help_audit/` | audit of HELP and SHOW for every PDP-11 and VAX simulator (2026-12-01): a throw-away build with `audit_dump.c` dumps every device's SET/SHOW table, `audit_run.py` compares it with HELP dev, HELP dev SET/SHOW/ATTACH and SHOW output; findings B1-B5 (known issues 153-157) and D1-D8 |
| `tests/rsx_decnet/` | DECnet-RSX NETGEN driver and the line-by-line test against VMS (patch 33); Ulli's pdp11.ini/comms.ini for the regenerated image |
| `docs/SIMH_known_issues.md` | the numbered list of known bugs and suspicious code (DONE cases kept) |
| `docs/SIMH_Sound_design.md`, `docs/SIMH_Sound_handover.md` | the sound system: design and current state |
| `docs/SIMH_Sound_devices.ods` | the devices prepared for sound, with rotation speed and access times; sheet Tapes (generated by `tools/make_sound_devices_ods.py`) |
| `tools/make_tape_sounds.py`, `tests/ts11/` | the tape sound generator; the TS11/TSV05 VMS tests (tstest.py) |
| `tools/make_spindle_sounds.py`, `tests/ra/` | the spindle sound generator; the RA console tests and VMS tests (ratest.py) |
| `docs/VMS35_4MB_pool_stall.md` | finding: the VMS V3.5 4 MB stall (a hand-tuned WSMAX, not a SIMH bug) |
| `tests/dmctest_kit.txt` | the two-node DECnet test kit (run_pair.sh, vcon.py, dmctest.conf, README) as text |
| `docs/DMV11_OpenSIMH_handover.md` | background: how the DMV11 was built (older patch names) |
| `docs/DMF32_OpenSIMH_handover.md` | background: how the DMF32 was built (older unit names DMF0–DMF4) |
| `docs/DMV11_similarity_report.md` | comparison with Mark Pizzolato's DMV11-Test branch |
| `docs/DMP11_VMS37_tributary_finding.md` | finding: DMP11 tributary with VMS V3.7 |
| `docs/DMC_v7_VMS_regression.md` | DMC v7 regression with VMS V4.7 / V3.7 |
| `docs/ULTRIX11_VAX780_install_log.md` | ULTRIX-32 V1.1 install on the VAX-11/780 |
| `tests/vms_pair_test_harness.txt`, `tests/dmv11_test_harness.txt` | earlier test harnesses, replaced by the dmctest kit |

The manual `simh_new_comm_devices.odt` (revision 1.6, 01-Nov-2026) is not
here; Ulli has the delivered copy.
