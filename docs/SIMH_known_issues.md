<!-- open-simh-extended/docs/SIMH_known_issues.md  v162 (v162: cases 279 and 280, fixed in patch 60; case 281, open; v161: case 278, fixed in patch 58 v2; v160: case 276, fixed in patch 58; case 277, open; v159: case 275, fixed in patch 57; v158: cases 257-273 from DEC's XXDP diagnostics, fixed in xxdp-fixes, patch 53; case 274; v157: case 256 fixed (an unattached DMC11 stopped VMS V1); v155: case 255 FIXED, fload-message 5214eb82, patch 50; v154: case 255 (FLOAD refuses a file that reaches the last sector of the floppy); v153: case 254 (Unibus DMA to odd addresses wrote to the wrong physical page: VMS V2.0 GPTFULL on an RK07; FIXED, uba-odd 81315883, patch 48); v152: case 250 (SET CPU VMB= on all VAXen whose BOOT starts VMB; FIXED, vmb-option 34ae85ac, patch 47), case 252 (a transfer cancelled by a reset left its completion flag set: RP, RQ, TQ; FIXED, io-abort 0ea8884a, patch 46), case 253 (console input and a tape rewind stall after a second BOOT in the same run; OPEN); v151: cases 249-252, from the stand-alone DSC work with the VMS V1.5 and V2.0 tapes: 249 (bad block table filled only 10 sectors of the last track; FIXED, bad-block e9de2ce5, patch 45), 250 (BOOT TD of VMS V2.0 on the VAX-11/750 with the built-in VMB; OPEN), 251 (V2.0 autoconfiguration crashes with RK07 unit 7; not SIMH), 252 (V1.5 shutdown on Massbus disks ends in a HALT; unsettled); v150: case 248 (MP=PROCESSES: CPU processes for CPUs the model lacks; context numbers instead of the guest's CPU numbers on the VAX 8800; FIXED, mp-processes 6842f22); v149 (v149: case 247 (MP=PROCESSES: VMS CPU time of a process on a secondary can exceed its elapsed time; OPEN), from the MPVUPS.COM tests; v148 (v148: case 243: option 2 done (Ulli): interprocessor interrupts reach their target at once in both modes, VMS V4.7 STOP/CPU passes (mp-processes 2e1bc68, patch 44 v10); cases 245 (VAX 6000 interrupt request words changed non-atomically by several CPU processes; FIXED) and 246 (MP=PROCESSES deadlock: the primary spun for the interlock while the holder waited for its I/O access; FIXED); v147 (v147: case 243 analysed: the STOP/CPU code of VMS V4.7 (MP_8SS.EXE, MP_8NN.EXE) does not wait for the attached processor; the simulators' 100-instruction turns make the race likely; the earlier QUANTUM 1/1000 runs were void (SET CPU QUANTUM does not exist); case 244 (CONTINUE after a secondary's breakpoint stopped again at once; FIXED, mp-processes 1df8a90); v146 (v146: case 243 narrowed down: the process on the attached processor dies, only with a second busy process, more often with short turns; v145: case 243 (VMS V4.7 STOP/CPU while the attached processor executes: improperly handled condition in DCL; OPEN); v144: cases 241 (SAVE/RESTORE of a running multiprocessor guest lost the secondaries; FIXED, mp-processes bc8082a) and 242 (SCP: a SAVEDATA register is saved as one byte; OPEN, upstream code); v143: case 238 FIXED (mp-processes a6177dc); v142: cases 239 (MP=PROCESSES: a CPU process did not count simulated time, its timer units never ran; FIXED) and 240 (MP=PROCESSES: shared state copied with a size rounded to 8, overwriting the next variable; FIXED), mp-processes 8a9ca34; v141: cases 237 (MP=PROCESSES: a console deposit to a halted secondary was lost when the run ended before its START; VAX 6400 secondaries started with SP 0; FIXED, mp-processes 7f067e9) and 238 (MP=PROCESSES: the time stamps in a CPU process's debug file are not the simulated time); case 225 seen with MP=PROCESSES too; v140: case 221 traced: a VMS V5.5 SYSGEN bug (its XMI loop reads one entry too many), not the simulator; a one-byte SYSGEN patch tested; DONE (no SIMH change), Ulli; v139: case 235: up to six DEMNAs (EX, EXB-EXF, vax6000 01fe0d2); case 236 (a VAX 6000 always had VAXBI 0's DWMBA/DWMBB, XBI could not be disabled; FIXED, ssc-shared a8fc10e, vax6000 907a847, patches 42 v8 and 43 v13), Ulli; v138: case 235 (the DEMNA modelled from EK-DEMNA-TM-001 and VMS V5.5's EXDRIVER: what is chosen and what is missing), vax6000 ce61faf; v137: case 232 FIXED (tapes on the KDM70: KDMT-KDMDT, TA81/TA90, vax6000 c78e93f, patch 43 v11); case 234 (HELP KDM/KDB listed RQ's controller types and non-SDI drive types; FIXED, same commit), Ulli; v136: case 233 (a plain SHOW XMI, SHOW XBI or SHOW KA on the vax6000 showed nothing or empty lines; FIXED, ssc-shared eb2b6ee and vax6000 27d383e, patches 42 v7 and 43 v10), Ulli; v135: cases 231 (the KDM70 modelled from VMS V5.5's use: registers +10, +2C, +4C, IDEST +48, IP and NHALT semantics, self-test, slot rules) and 232 (no tapes on the KDM70: its TMSCP connection answers with no units), from the KDM70 work; v134: cases 228 (SAVE crashed on the vax6000: register arrays VR and IND named whole rows of multi-dimensional arrays; NEXREQ/NREQ of the vax6000 and vax8800 read and restored past nexus_req; FIXED), 229 (RESTORE of a SAVE file with another VAX 6000 model or vector configuration kept the old XMI layout; FIXED), 230 (KA65A, KA66A, MS65A and DWMBB modelled from the manuals and from VMS's use), case 225 seen on the 6560 and 6660, from the VAX 6000-500/600 work; v133: case 227 (the FV64A vector processor is modelled synchronously: what differs from the real module), from the VAX 6400 vector work; v132: case 225, observations with five and six CPUs (VAX 6460, 6350); v131: cases 224 (KA64A registers modelled from VMS's use, no register-level manual), 225 (VAX 6420-6440: the secondaries join about ten seconds after the boot), 226 (Open SIMH makefile: a changed header does not rebuild the simulator), from the VAX 6400 work; v130: cases 220 (VAX 6220-6240: CPUSPINWAIT bug checks, VMS V5.5 spin wait counts overflowed on fast hosts; FIXED with SSC_MAX_IPUS), 221 (SYSGEN SHOW/ADAPTER lists "Unknown0" under each DWMBA), 222 (no BOOT from Unibus disks other than the UDA50 behind the DWBUA), 223 (no tape or network boot on the vax6000), found in the VAX 6000 phases 5 and 6; v129: case 219 (VMS V5.5 disables the VAX 6000's second-level cache after its probing machine checks), found in the VAX 6000 phase 4 work; v128: cases 217 (SCP IF with a register array element: an error, then the ELSE line runs) and 218 (SHOW XMI CONFIG showed the table of the last reset, FIXED), case 216: the VAX 6000 stubs removed in phase 3, found in the VAX 6000 phase 3 work; v127: cases 215 (SCP IF with conditions joined outside one pair of parentheses checks only the first) and 216 (the common VAX code needs the Unibus/Qbus library), found in the VAX 6000 phase 2 work; v126: case 22, 2026-12-21 observations from the shared SSC work (also on a first self-test on an idle host, test 0A, rates of the old and new build); case 214, wrong comments in the SSC timer bitfield table; v125: case 213 FIXED, SET ET HWVERSION; v124: case 213, the DEBNA guide and revision matrices checked; v123: case 213, DEBNA adapter parameters in the PQB (ULTRIX "aie revision level 0"); v122: known-issue work of 2026-12-20 (branch issues, patch 41): FIXED 9 (heading), 10, 13, 26, 29-36, 43, 46, 48-50, 52, 58, 59, 83, 98, 104, 133, 152, 197, 199, 207; DONE 6, 12, 14, 25, 61, 95, 96, 139, 174; 53 in part; attempts noted on 11, 17, 22, 42, 44, 60, 69, 70, 79, 86, 89, 91, 93, 94, 100, 130, 172, 175, 176, 181; new cases 211 and 212 (buffer overflows, FIXED); v121: case 210 (SHOW BI NODES / SHOW NBI NODES ended without a line end) FIXED in the vax8800 branch, commit 0f7a593, patch 40 v3; v120: case 209 (VAX 8800 CS units kept the size of the last attached file after DETACH; SHOW CS2 showed "0MB" without a file) FIXED in the vax8800 branch, commit 3d52894, patch 40 v2; v119: case 208 (VAX 8800: the secondary CPU was started at the RPB restart address, not at RPB+100: START/CPU of VMS V4.7 multiprocessing ended in the bug check HALT on the secondary) FIXED in the vax8800 branch, commit 19e4306; v118: case 207 (cmake/generate.py stops with KeyError 'linc': the CMake files cannot be regenerated from the makefiles), found when adding vax8800; v117: case 206 (tools/rx50/f11dir.py: garbage entries from unused headers, stop on BL-FH67K, no large disks) FIXED in f11dir.py v3; v116: cases 199-205 - register-sampling dither code (Open SIMH), the HSC70 stall at a concurrent VAX boot made likely by the panel's sampling, the K.ci passing a host's port reset/start to the HSC software, the cache-clear packet after HOSTSHUT, a SYSBOOT machine check under host CPU load, the lowercase node name, REMOVE_NODE on VMS V5.5-2H4 (not a simulator bug); v115: case 198: the HSC console shows "VC closed ... due to request from K.ci" only when the HSC error level allows it (SET ERROR INFO; level FATAL suppresses it), Ulli; patch 6 v2; v114: case 198 (the HSC70 kept the circuit to a host that had gone away: the K.ci path polling was not emulated; origin CI-Mulligan; FIXED by cimulligan patch 6); v113: case 197 (a master Remote Console's BOOT or RUN loses the throttle: simulator runs unthrottled; origin Open SIMH; fixed in CI-Mulligan by cimulligan patch 5, open in our fork); v112: case 195 (SET PIO INIT left the Fault switch pressed for the rest of the run; FIXED by cimulligan patch 4) and 196 (the simulated HSC70 reports soft fault code 10, P.ioj cache failure, at every boot), origin CI-Mulligan; case 194: patch 4 renames the unmarked lamps and adds the STATE LED; v111: case 194 FIXED (SHOW PIO LAMPS, CI-Mulligan commit d2d769c, cimulligan_3_pio_lamps_v1.patch); the FAULT lamp is lit after every HSC70 start-up (a stored fault code), noted in case 194; v110: cases 193 (make pdp11 fails: PDP11_OPT lacks -I DEC for dec_uqssp.h) and 194 (HSC70 OCP lamps written by the HSC software not displayed; the Online switch's handling in CIMGR analysed), origin CI-Mulligan, Ulli; v109: case 192 (HSC70 tape requestor K.sti not functional: service start, units 1-3, start-up check, data path), origin CI-Mulligan, from code reading, Ulli; v108: case 191 (SET KS KSI8 leaves the K.si 8-port data channel with 4 units: type code K_SI8_MICRO set, K_SI8 tested), origin CI-Mulligan, Ulli; v107: cases 186-190 from checking the list against pocketprobe/open-simh branch CI-Mulligan (10287f2) on 2026-12-11: RF Compare Host Data disabled, HELP RF is the RQ text, hsc70 SHOW CPU repeats a phrase, HELP CI SET NODE/GROUP without text, ks_read_rbn empty; new origin CI-Mulligan; v106: case 97: the VMS code that misses the completion traced (lost wake-up in MMG paging code around EXE$BLDPKTSWPR/MMG$RESRCWAIT), and a frozen system revived from sim>; v105: case 185 (VAX 8200/8300 asked for the date at every boot: battery-backed watch chip) FIXED in patch 38; v104: case 184 (VMS SHUTDOWN hung at OPCCRASH with the system disk on the KDB50: mapped transfer from physical address 0) FIXED in patch 37; v103: case 183 (SET KAn EEPROM=WRITE|NOWRITE: Invalid argument) FIXED in patch 36 v3; v102: cases 178 and 179 FIXED in patch 36 v2 (Ulli: fix both); case 180 (console RCX50: identification register, interrupts, ERROR bit, status registers; EBKAX tests 33/34 with a real EEPROM) FIXED, case 181 (RCX50 parts not modelled) OPEN; case 182 (ATTACH -R CSn refused) FIXED; v101: cases 178 (ATTACH -R KAn refused) and 179 (KA820 DTYPE revision not taken from the attached EEPROM), OPEN, found with the saved EEPROM images EEPROM.IMA of Ulli's VAX 8200/8300 utility floppies; v100: v100: cases 159-177 from the VAX Diagnostic Supervisor on the VAX 8200 (EVSBA, EBKAX; Ulli's SYSMAINT-APR-86.RK07): FIXED in patch 36 except 172 (derived MS820 ECC), 174 (EBKAX test 47 MAR/PC), 175 (timing note), 176 (writes to nonexistent VAXBI addresses); v99: case 158 FIXED in patch 35 v2 (Ulli: option 1, in SCP: "Non-settable parameter", HELP SET no longer lists such items; also MicroVAX I SET MCTL ADDRESS and rows of other simulator families); v98: v98: cases 153-157 FIXED in patch 35 (branch help-show, Ulli's decisions of 2026-12-01 on the HELP/SHOW audit); case 158 (SET DMCn/DMPn/DMVn QUEUES and DDCMP accepted, doing nothing) OPEN; v97: v97: HELP/SHOW audit of all PDP-11 and VAX simulators (docs/HELP_SHOW_audit.md): case 153 affects exactly DMC, DMP, DMV, DUP, DPV, DU, DUV; case 154 confirmed; new cases 155 (SHOW RLn OPEN/LOAD no line end), 156 (SHOW CPU AUTOBOOT/NOAUTOBOOT no line end), 157 (HELP VH offers DHV mode on the Unibus VAXen); v96: v96: cases 153 (HELP dev SET omits every unit setting when only unit 0 is enabled) and 154 (DMC/DMP/DMV CORRUPTION: SHOW name, plain SHOW, line end), Ulli; v95: cases 146-151 FIXED in patch 34 (branch loopback, Ulli: fix all loopback issues); case 152 (DH11 registers out of the console's reach after SET DH ENABLE) OPEN; v94: case 151: LOOPBACK needs a PEER on the DMC/DMR and is refused without one on the DMP/DMV; v93: case 151, ATTACH ... LOOPBACK of the sync devices undocumented (Ulli); cases 146 and 149 say so; v92: cases 146-150, software loopback connectors (ATTACH ... LOOPBACK) and maintenance loopback modes, found with NCP LOOP CIRCUIT on RSX-11M-PLUS DECnet (tests/rsx_decnet/loopconn.py); v91: cases 142-145 from configuring DECnet-RSX (RSX-11M-PLUS V4.6, PDP-11/94) for every SIMH synchronous device (patch 33, fixed): KMC11 DIB vector count, DMP/DMV shared DIB sized by the disabled sibling, KMC11 kill report, DU11/DUV11 receive preamble; v90: case 141, HELP DU/DUV named the board after the CPU's bus (patch 32 v2, fixed); v89: cases 134-140 from the DU11/DUV11 work (patch 32): DUP11 W3 clear option, SET DUP ADDRESS modulus, DUP description, HELP DUP SET PEER, stray prototypes (fixed), macro11 .INCLUDE delimiters (open), mopctl.py NameError (fixed); case 130: TERDUV on a PDP-11/73 with 256 KB too; v88: summary table: new column Origin for every case; v87: case 131: patch 30 v2, HELP DMC/DMP/DMV Configuration Set Peer names NOPEER; the Chaosnet devices' PEER left as is; case 133 (VAX diagnostic tests of a parallel build share console port 65432) OPEN; v86: case 132 (a listening port could not be attached again for a minute after a simulator exited) FIXED in patch 31; v85: case 131 (a PEER could not be cleared) FIXED in patch 30 (SET ... NOPEER); v84: case 129 (BOOT DUPn too slow for VMS over a DMF32) FIXED in patch 29 v4, case 130 (TERDUP on an 11/84 with 64 KB) OPEN; v83: case 128 FIXED in patch 29 v3: the DMP/DMV reported a maintenance message received while starting or running as "while halted" (014 instead of 012), so VMS never served a Request Program from the PDP-11, point-to-point and multipoint; v82: case 127 (a booting DMV11 ignored Enter MOP Mode: no load over a multipoint tributary line), FIXED in patch 29; case 128 (VMS does not answer a tributary's own Request Program), OPEN; v81: case 124 FIXED in patch 28 (tested with DEC's SECDUP/TERDUP and VMS V4.7); cases 125 (DUP trace crash) and 126 (DUP TXDBUF byte write kept TSOM) found and FIXED in patch 28; v80: case 124, SIMH's DUP11 ignores PARCSR CRC inhibit (found in DEC's SECDUP.SYS, not tested); v79: cases 121 and 123 FIXED in patch 27 v2/v3 (Ulli); v78: case 122 corrected: not VMS, a SIMH bug (case 123: a DELQA/DEQNA software reset kept the stale address filter, so the DELQA boot ROM never received the load host's memory loads); v77: cases 121 (DELQA system ID with source address 0 during the boot ROM's self-test) and 122 (VMS V4.7 cannot load a DELQA or DELQA-T client: MOP device types 37 and 75 unknown); v76: cases 118, 119, 120 FIXED in patch 27 (Ulli: fix all); v75: cases 119 (sim_ether writer thread: a write request freed twice at DETACH/EXIT) and 120 (BOOT XQ with TYPE=DEQNA halts in the boot ROM's self-test); case 118: device types per board type; v74: case 118, BOOT XQB uses the wrong CSR; v73: case 117, the realism mode's waits at the prompt could not be interrupted, FIXED in patch 26; v72: case 116 FIXED in patch 25 (sim_tmxr.c: closed incoming connections discarded at once), case 93 probably the same cause; v71: case 116 newly analysed: crossing PEER connections, not the receive path; v70: cases 115 (DMC transmit buffer too many crashed SIMH, FIXED in patch 24) and 116, found with BOOT DMCn; v69: case 109, patch 23 v2 adds SIMH's BOOT XU and a HELP XU Booting topic; v68: case 109 FIXED (patch 23, DEUNA/DELUA BOOT), cases 111-114 (XU STOP/START, counter length, load server address, SET XU MAC), found with DEC's TERUNA and fixed in patch 23; v67: case 109, option 1 decided, UNA loaders found, design doc; v66: case 109, the manuals' description of BOOT; v65: cases 106, 107, 108 and 110 FIXED (patch 22, Ulli's decisions), case 109 waits for the DEUNA/DELUA manuals (uploaded), what the manuals say about BOOT; v64: cases 106-110 (11/60-70 hit/miss register, console DL11 maintenance loopback, console character lost at RESET, DEUNA/DELUA BOOT port command, TTI debug of a NUL aborts), found running DEC's M9312 console/diagnostic and boot ROMs (tests/m9312_roms); heading of case 103 corrected to FIXED; v63: case 103 FIXED (Ulli: keep DTR at master clear), case 105 (maintenance mode request started DDCMP on a connected line, fixed with it); v62: cases 101-104 (HELP BOOT DMP description, DMC connection poll starved by RESET, master clear drops DTR, ROM device byte order), found while booting DEC's M9312 DECnet ROM; v61: case 99 FIXED (patch 21 v2, DMC11 switch packs from the line unit manuals and the DMC11 diagnostics), case 100: DMC11 INIT; v60: case 90 FIXED (patch 21), cases 99 and 100, DMP11/DMR11/DMC11 switches and boot; v59: case 97 FIXED (patch 19, RQ XTIME 1000), case 98; v58: case 97 cause found: a disk read that completes too fast; v57: case 97: no hang with SET CPU IDLE=VMS, also when node B boots after A has logged in; v56: case 95 effect seen with remwrt running (patch 18 v3); v55: case 97, two MicroVAX II booting VMS V4.7 at once sometimes hang after the date; case 94 may be related; v54: cases 92-96, VMS V4.7 as load host for a PDP-11 over the DMV11 (patch 18 v2); v53: cases 88-91, DMV11 switch packs and MOP boot work (patch 18); v52: case 87, TS realism mode ON-LINE switch not visible (patch 17); v51: case 86, circuit fault when DMB-0 is turned off (SIDRIVER, V5.5 and the V4.7 backport); summary rows 84 and 85 in number order; v50: case 85, the fix done the AUTOGEN way (Ulli); v49: case 85, TMSCPLOAD SERVE_ERR at VMS V5.5 startup (VMS parameters, not SIMH), remark in case 72 corrected; v48: case 84 FIXED, DMB32 sync line CTS follows RTS (patch 16); v47: case 83, SEND string overflow; case 84, DMB32 sync line as DDCMP tributary under VMS V5.5; v46: cases 81 and 82, KA820 clock IPL and IPIR (patch 15); v45: cases 78-80, VAXBI configuration and memory boards (patch 14); v44: cases 76 and 77, realism mode checks and the KLESI-B TU81 rule; the realism mode is now switched with SET REALISM ENABLED/DISABLED (SET SOUND ENABLED/DISABLED, named in the older cases, still works); v43: cases 74 and 75, DEBNA with VMS V5.5; v42: case 73, KDB50 per its microcode listing; v41: case 72 answered by the KDB50 microcode listing; v40: case 72 open question, tests; v39: case 9 FIXED, cases 71 and 72, VMS V5.5 boot from the KDB50; v38: case 70, KLESI-B work; v37: case 69 stays open (Ulli); v36: case 69, VMS V4.7's VMB.EXE has no DEBNA driver either; v35: case 69, no network boot on the VAX 8200 (DEBNA); v34: case 68 FIXED (patch 9 v2), SDI rule in the realism mode; v33: case 68, SDI controllers accept non-SDI drives in the realism mode; v32: cases 66 and 67 (fixed in patch 8, DMB32 work); v31: case 65 DONE, the second KA820 runs (patch 7); v30: case 65, VAX 8200 second CPU (KA1) never runs; v29: case 64 (fixed), BOOT CS unit on the VAX-11/780; v28: case 63 (fixed), realism throttle measurement and VMS delay loops; v27: case 62 checked by Ulli; v26: case 62 (fixed), BOOT CS on the VAX 8200; v25: cases 55-61, TU58 realism work; v24: case 54 (fixed), VAX 8200 console floppy physical track 0; v23: cases 51 (fixed), 52 and 53, VAX 8600 console RL02; v22: case 50, PDP-11 RQ controller type after SET CPU; v21: case 49, RY boot with the RX enabled; v20: case 47 (fixed), VMS MOUNT of a double density RX02 diskette, and case 48; v19: cases 45 (fixed) and 46, RX02 Set Media Density; v18: cases 43 and 44, RX/RY Initialize; summary rows 41-42 added; v17: case 42, RX18 tracks per group; v16: case 41 DONE, SIMH is right; v15: case 41, RA80 capacity; v14: case 38 widened, cases 39 and 40; v13: case 38, TQ position beyond the recorded data stops the simulator; v12: case 37, asynchronous tape I/O and sim_activate; v11: cases 29-36, TS11/TSV05; v10: case 28; v9: case 27; v8: cases 18, 23, 24 done, 22 narrowed down, case 26; v7: case 25; v6: cases 22-24, case 18 confirmed by the RC25 User Guide) -->
# Open SIMH: known bugs and suspicious code

Started 2026-11-04 for Ulli (vaxorcist).

This list collects every bug, suspicious spot and limitation found while working on the Open SIMH clone (sound project and others). Ulli decides what happens with each case. Nothing is fixed unasked, except problems in Claude's own new code.

How the list is kept:
- Each case keeps its number for good.
- Fixed cases stay in the list, marked **DONE**, with the fix and the patch it is in.
- New cases are added at the end.

Kinds of case:
- **Bug:** wrong behaviour.
- **Suspicious:** looks wrong or fragile, but the effect is not proven.
- **Limitation:** a missing feature that affects users.

Origin of a case (column Origin of the summary; every new case gets one):
- **Open SIMH:** in the vanilla Open SIMH code (commit 87eb7d5, the fork's `master`).
- **Open SIMH, latent:** vanilla code, but shown only by settings of our work (the realism mode's throttle without warm-up, our use of asynchronous I/O callbacks).
- **ours:** in code of our patches (devices, sound and realism mode, bootstraps, build files).
- **both:** in vanilla code and in ours alike.
- **not SIMH:** not a SIMH bug (VMS or RT-11 behaviour, remwrt, macro11, a test script of ours, a question that SIMH answered right).
- **unsettled:** not investigated far enough to tell.
- **CI-Mulligan:** in the CI code of Kyle Brown's (pocketprobe) Open SIMH fork, branch `CI-Mulligan` (Matt Burke's CI adapters and built-in HSC/RF MSCP server, Kyle's HSC70 simulator in `HSC/`); not in Open SIMH 87eb7d5 (no `DEC/` or `HSC/` directory there) and not in our fork.

Until case 99 the descriptions did not always say where a bug came from; those cases were classified on 2026-11-28 from their descriptions, and 102 and 105 by checking the code in 87eb7d5.

Line numbers refer to the sound branch (patch v8 plus work in progress) and are only a guide; the function names are the reliable reference.

## Summary

| No. | Status | Origin | Kind | Where | Short description |
|---|---|---|---|---|---|
| 1 | DONE | Open SIMH | Bug | `VAX/vax730_rb.c` `rb_svc` (GET STATUS, RB02) | Operator precedence: the RB02 status bits are never reported |
| 2 | DONE | Open SIMH | Bug | `VAX/vax730_rb.c` `rb_svc` (READ HEADER) | Read Header returns no track or cylinder |
| 3 | DONE | Open SIMH | Suspicious | `VAX/vax730_rb.c` `rb_rd32`, `rb_wr32` | Drive ready set although no cartridge is loaded |
| 4 | DONE | Open SIMH | Bug (confirmed) | `VAX/vax730_rb.c` `GET_DA` | RB image layout head-major, not DEC logical block order: RB02 images are not binary copies of a cartridge and not interchangeable with RL02 images |
| 5 | DONE | Open SIMH | Suspicious | `VAX/vax730_rb.c` `rb_svc` | No cylinder range check on seeks and transfers |
| 6 | DONE | Open SIMH | Suspicious | `VAX/vax730_rb.c` `rb_svc` (SEEK) | Undocumented seek with disk address 0xFFFFFFFF |
| 7 | DONE | Open SIMH | Limitation | `VAX/vax730_rb.c` | RB730 does not use SIMH's disk library (sim_disk): no VHD, no FORMAT/autosize/metadata |
| 8 | DONE | ours | Bug | `VAX/vax730_rb.c` / `sim_sound.c` | SET SOUND ENABLED/DISABLED allowed while an RB drive is attached |
| 9 | FIXED | Open SIMH | Bug | `PDP11/pdp11_rq.c` `rq_svc` (COMPARE) | Wrong bus address stored after a memory error during Compare |
| 10 | FIXED | Open SIMH | Suspicious | `PDP11/pdp11_rq.c` `rq_avl` | AVAILABLE with spin-down detaches bypassing `rq_detach`. Fixed in commit 744572ba (patch 41) |
| 11 | OPEN | Open SIMH | Suspicious | `PDP11/pdp11_rq.c` / `sim_disk.c` | After an unload, the container was reported as RAW format at the next ATTACH (not verified) |
| 12 | DONE | Open SIMH | Suspicious | `PDP11/pdp11_rq.c` `rq_rw_valid` | LBN plausibility check commented out |
| 13 | FIXED | Open SIMH | Minor | `PDP11/pdp11_rq.c` `rq_help` | HELP RQ always says "UDA50A", whatever the controller type. Fixed in commit 744572ba (patch 41) |
| 14 | DONE | Open SIMH | Minor | `PDP11/pdp11_rl.c` RL seek | Open TBD: head switch sector position |
| 15 | DONE | ours | Bug | `PDP11/pdp11_rl.c` `rl_show_spindle` | SHOW RLn SPINDLE printed no line end |
| 16 | DONE | Open SIMH, latent | Bug | `sim_timer.c` `sim_throt_svc` | Throttle started with a stale start time when THROT_DELAY is 0 |
| 17 | OPEN | Open SIMH | Suspicious | `sim_timer.c` `sim_activate_after` | During a throttled boot, events can be tied to a much later timer tick |
| 18 | DONE | Open SIMH | Bug | `PDP11/pdp11_rq.c` RC25/RCF25 definitions | Geometry 50 sectors × 8 surfaces × 1260 cylinders did not match the 50,902 LBNs (31 × 2 × 821) |
| 19 | DONE | Open SIMH | Suspicious | `VAX/vax730_rb.c` `rb_svc` | RB02 without a cartridge ends commands with INCMP only, which VMS reports as "parity error" or "fatal controller error" instead of "medium offline" |
| 20 | DONE | Open SIMH | Bug | `VAX/vax730_rb.c` RB80 geometry | SIMH's RB80 has 32 sectors per track, VMS uses 31: the image is not in logical block order even in the standard layout |
| 21 | DONE | Open SIMH | Bug | `VAX/vax730_rb.c` `rb_svc` (seek done) | A finishing seek re-reads the controller's current command: overlapped seeks can execute another drive's command on the wrong drive |
| 22 | OPEN | Open SIMH | Suspicious | MicroVAX 3900 (KA655) console / SIMH timing, **not the RQ** | Self-test error `?53 2 xx` at BOOT CPU after a failed VMB boot (also on plain Open SIMH with nothing attached) |
| 23 | DONE | ours | Bug | `sim_sound.c` `sim_spindle_init` | More than 32 spindles failed silently; the drive then never became ready (now no fixed limit) |
| 24 | DONE (realism mode) | Open SIMH | Minor | `PDP11/pdp11_rq.c` RC25 | RC25/RCF25 accepted on every MSCP controller type; KLESI specifics not simulated |
| 25 | DONE | Open SIMH | Suspicious | `PDP11/pdp11_rq.c` `rq_avl` (normal mode) | DISMOUNT/UNLOAD of an RC25 cartridge detaches it while the fixed platter on the same spindle keeps running |
| 26 | FIXED | Open SIMH | Suspicious | `PDP11/pdp11_rq.c` `rq_set_plug` | A unit number is "in use" while a disabled unit holds it: on the VAX, `SET RQ0 UNIT=8` is refused because of the disabled RQ8. Fixed in commit 744572ba (patch 41) |
| 27 | DONE | ours | Bug | `sim_sound.c` unit loops, run hooks | Fixed tables of 64 unit loops and 8 run hooks: a unit loop beyond 64 got no power-on restore |
| 28 | DONE | ours | Bug | Visual Studio `MicroVAX2.vcxproj`, `VAX.vcxproj` (+ `.filters`) | The DMV11 patch added `pdp11_dmc.c` only to the old `.vcproj` files: a Visual Studio 2010+ build of the MicroVAX II and 3900 could not link `dmv_dev` |
| 29 | FIXED | Open SIMH | Suspicious | `PDP11/pdp11_ts.c` `ts_svc` (FNC_INIT) | The Initialize command rewinds the tape; both manuals say it is a no-op (a status update) unless microdiagnostic errors are shown. Fixed in commit 744572ba (patch 41) |
| 30 | FIXED | Open SIMH | Suspicious | `PDP11/pdp11_ts.c` `ts_svc` (FNC_WRIT), `fnc_mod` | Write Data Retry is mode 2 (0010) in both manuals; SIMH runs it as mode 1 and rejects mode 2 as an illegal command. Fixed in commit 744572ba (patch 41) |
| 31 | FIXED | Open SIMH | Suspicious | `PDP11/pdp11_ts.c` `ts_svc` (FNC_CTL mode 4) | Control mode 4 is the TSV05's "rewind with immediate interrupt" (not in the TS11 repertoire); SIMH accepts it on the Unibus TS11 too. Fixed in commit 744572ba (patch 41) |
| 32 | FIXED | Open SIMH | Suspicious | `PDP11/pdp11_ts.c` `ts_svc` (FNC_CTL mode 1) | Rewind and Unload calls `sim_tape_detach` directly, bypassing `ts_detach`: no attention message when the drive goes off-line (normal mode). Fixed in commit 744572ba (patch 41) |
| 33 | FIXED | Open SIMH | Minor | `PDP11/pdp11_ts.c` `ts_description` | The Qbus description says "TSV11/TSV05"; there is no TSV11. Fixed in commit 744572ba (patch 41) |
| 34 | FIXED | Open SIMH | Minor | `PDP11/pdp11_ts.c` `ts_help` | HELP TS mentions "type options" and a "bad block option" that the TS device does not have (copied from a disk driver). Fixed in commit 744572ba (patch 41) |
| 35 | FIXED | Open SIMH | Suspicious | `scp.c` SET (and help listing) | For a single-unit device, HELP lists unit-only modifiers as `SET dev ...` (e.g. `set TS LOCKED`), but SET at device level refuses them ("Invalid argument"); `SET TS0 LOCKED` works. Fixed in commit a59e1f23 (patch 41) |
| 36 | FIXED | Open SIMH | Minor | `PDP11/pdp11_ts.c` `ts_rd`, `ts_wr` debug | The REG debug lines name the registers the wrong way round (the base address, TSBA/TSDB, is shown as TSSR and vice versa). Fixed in commit 744572ba (patch 41) |
| 37 | FIXED (patch 5) | Open SIMH, latent | Pitfall | `scp.c` AIO migration, `sim_sound_activate_us` | SCP activates a unit before calling its asynchronous I/O completion callback, so `sim_activate` in the callback is ignored; `sim_activate_abs` replaces the activation |
| 38 | FIXED (patch 5) | Open SIMH | Bug | `PDP11/pdp11_tq.c` `tq_svc`, OP_POS | Spacing beyond the last record (end of medium) or into an invalid record (invalid record length, format error) returns SCPE_IOERR and stops the simulator, e.g. a VMS DIRECTORY of a tape with an interrupted BACKUP |
| 39 | FIXED (patch 5) | Open SIMH | Bug | `sim_tape.c` `sim_tape_rdlntf` | After an invalid record length the position is set 2 GB too far back when the bad record marker has bit 31 set; the attach scan reports "2149429608 bytes of unexamined data" for a 2 MB image |
| 40 | FIXED (patch 5) | Open SIMH, latent | Bug | `sim_timer.c` `sim_throt_svc` | Throttle without warm-up (THROT_DELAY 0, set by the sound realism mode): a 10 ms measurement while idling or starting up disables the throttle ("Host CPU is too slow"); the too-fast recalibration loops forever without a measured peak rate |
| 41 | DONE (no change) | not SIMH | Question | `PDP11/pdp11_rq.c` `RA80_LBN` | RA80 capacity 237,212 blocks in SIMH, 236,964 in the User Guide: SIMH matches a real RA80 |
| 42 | OPEN | Open SIMH | Suspicious | `PDP11/pdp11_rq.c` `RX18_TPG` | RX18 "tracks per group" is `RD33_SURF` (7), a copy/paste slip |
| 43 | FIXED | Open SIMH | Suspicious | `PDP11/pdp11_ry.c` `ry_svc` (INIT_COMPLETE) | Initialize reads track 1 sector 1 of drive 0 with single-density size and offset, also from a double-density diskette. Fixed in commit 419747f1 (patch 41) |
| 44 | OPEN | Open SIMH | Suspicious | `PDP11/pdp11_rx.c`, `pdp11_ry.c` Initialize | A drive without a diskette is reported as "failed to see home" (codes 0010/0020); the RX01 without a diskette in drive 0 also does not set Initialize Done |
| 45 | FIXED (patch 5) | Open SIMH | Bug | `PDP11/pdp11_ry.c` `ry_svc` (SDXFR) | Set Media Density on a drive without a diskette writes through a NULL buffer: SIMH crashes (segmentation fault) |
| 46 | FIXED | Open SIMH | Limitation | `scp.c` `detach_unit` with `PDP11/pdp11_ry.c` | A new RX02 image formatted with Set Media Density stays an empty file (the zeroed buffer equals the original, so nothing is written); its density is not recorded. Fixed in commit 419747f1 (patch 41) |
| 47 | FIXED (patch 5) | Open SIMH | Bug | `PDP11/pdp11_ry.c` Read Status, `ry_done` | Read Status never sets the density error, so VMS DYDRIVER reads a double density diskette in single density: MOUNT fails with %MOUNT-F-DRVERR; error bits left in RX2ES by an earlier function also set RX2CS Error on the next Read Status/Read Error Code |
| 48 | FIXED | Open SIMH | Suspicious | `PDP11/pdp11_ry.c` `ry_svc` (ESXFR) | Extended status word 4 bit 5 (0040) is set when the drive has a diskette; the RX02 manual defines it as the head load bit. Fixed in commit 419747f1 (patch 41) |
| 49 | FIXED | Open SIMH | Pitfall | `PDP11/pdp11_io_lib.c` autoconfig, `pdp11_ry.c` `ry_boot`, RT-11 boot block | With RX and RY both enabled the RX gets CSR 177170 and the RY a floating CSR (160270); BOOT RY0 loads the RT-11 boot block, which hardcodes 177170 and so talks to the empty RX: the simulator stops with "Unexpected I/O error … RX0 - Unit not attached" (vanilla 87eb7d5 the same). Fixed in commit 419747f1 (patch 41) |
| 50 | FIXED | Open SIMH | Suspicious | `PDP11/pdp11_rq.c` `rq_reset` (DEFAULT_CTYPE), PDP-11 `SET CPU` | The default MSCP controller type is resolved at the first reset with the default CPU (11/73, Qbus): after `SET CPU 11/70` the RQ stays an RQDX3, a Qbus controller on a Unibus machine (plain Open SIMH too). Fixed in commit 744572ba (patch 41) |
| 51 | FIXED (patch 5) | Open SIMH | Bug | `sim_disk.c` `sim_disk_pdp11_bad_block` (path without a sim_disk context), `VAX/vax860_stddev.c` `rlcs_attach` | A new VAX 8600 console RL02 image created with ATTACH -Y gets its bad block table in the middle of the pack (byte 5,237,760 of 10,485,760; the ten copies overlap): the capacity in 16-bit words is used as a byte offset |
| 52 | FIXED | Open SIMH | Pitfall | `scp.c` `get_yn` with `pdp11_bad_block` / `sim_disk_attach` | `ATTACH -N` (new file) also answers the "Overwrite last track?" question with No (switch N), so a new RL/RK/RP/console RL02 image never gets a bad block table that way; ATTACH -Y or an interactive Y does. Fixed in commit a59e1f23 (patch 41) |
| 53 | OPEN | Open SIMH | Suspicious | `VAX/vax860_stddev.c` `rlcs_svc` (RL_STATUS, RL_MP) | The console RL02's drive status never has the RL02 bit (0200) nor the volume check bit (kept in `STAT` but not reported) |
| 54 | FIXED (patch 5) | Open SIMH | Bug | `VAX/vax820_stddev.c` `CALC_SC`, `CALC_DA` | VAX 8200 console RX50: a Read/Write Sector of physical track 0 (the last logical track, blocks 790-799) computes a negative disk address and SIMH dies with a segmentation fault (VMS @SYS$UPDATE:STABACKIT CSA1:, Ulli) |
| 55 | FIXED (patch 5) | ours | Bug | `sim_sound.c` `sim_sound_rt_us` | The realism clock divided all instructions since the last start by the current rate estimate: on unthrottled simulators it jumped by seconds after a long run (TU58 records taken as passed: 13-20 s searches) |
| 56 | FIXED (patch 5) | Open SIMH | Bug | `PDP11/pdp11_td.c` `td_process_packet` | A TU58 command for a unit number the controller does not have (2-255) schedules `ctlr->uptr + unitno`: another controller's unit, or memory outside the unit array of the VAX console TD (1 unit) |
| 57 | FIXED (patch 5) | Open SIMH | Suspicious | `PDP11/pdp11_td.c` `td_svc` (READ1, WRITE2) | A cartridge removed (DETACH) during a TU58 transfer leaves `filebuf` NULL; the next data packet is built from / written to the NULL buffer |
| 58 | FIXED | Open SIMH | Bug | `VAX/vax730_stddev.c`, `vax750_stddev.c` `td_reg` | Every register of the console TD points to the same dummy `td_regval`: EXAMINE shows nothing real, DEPOSIT (e.g. CTIME, XTIME) changes nothing. Fixed in commit 91d59151 (patch 41) |
| 59 | FIXED | Open SIMH | Limitation | `PDP11/pdp11_td.c` `td_process_packet` | The TU58 command modifier byte is ignored: the special address mode (record numbers 0-2047 instead of blocks) is not supported, write/verify only gets its time in the realism mode. Fixed in commit 91d59151 (patch 41) |
| 60 | OPEN | Open SIMH | Limitation | `VAX/vax730_sys.c` BOOT TD with the internal VMB | A VAX-11/730 console cartridge (RT-11 volume, e.g. the diagnostic supervisor) cannot be booted: VMB looks for a standalone boot file, `%BOOT-F-Unable to locate BOOT file` |
| 61 | DONE | not SIMH | Pitfall | RT-11 V5.7 with the PDP-11 TDC | RT-11 V5.7 installs the serial printer handler LS at CSR 176500, the TDC's default address |
| 62 | FIXED (patch 3) | Open SIMH | Bug | `VAX/vax820_bi.c` `vax820_boot_parse` | BOOT CS0 on the VAX 8200 fails with "Invalid argument": the parser rejects devices without a DIB, although CS is in the boot table |
| 63 | FIXED (patch 5) | ours | Bug | `sim_timer.c` `sim_throt_svc` (INIT, no warm-up) | The realism throttle measured the host by running the guest at full speed; VMS calibrated its delay loops meanwhile: TIMEWAIT 10-100 times too long (SYSGEN CONNECT CONSOLE on the 750 hung for minutes) |
| 64 | FIXED (patch 5) | Open SIMH | Bug | `VAX/vax780_sbi.c` `vax780_boot_parse` | BOOT CS passes unit 0 in R3; the VMS console floppy driver takes its console ID from it: standalone VMS writes floppy commands with ID 8 and data to the terminal (garbage after the banner, loops) |
| 65 | DONE (patch 7) | Open SIMH | Limitation | `VAX/vax820_ka.c` (KA1, `VAX_MP`), VAX CPU core | VAX 8200: `SET KA1 ENABLE` only adds the second KA820 as a BI node; it never executes instructions, so VMS cannot start it (`START/CPU`: %SYSTEM-F-DEVOFFLINE) |
| 66 | FIXED (patch 8) | Open SIMH | Bug | `VAX/vax_bi.h` `BICSR_HES` | The hard error summary bit is defined as 0x4000, the same as the soft error summary `BICSR_SES`; it is bit 15 (0x8000). Not used anywhere yet |
| 67 | FIXED (patch 8) | Open SIMH | Limitation | `VAX/vax820_bi.c` `get_vector` | Every BI node other than the DWBUA got a fixed vector `100 + level*40 + node*4`; a BI node that supplies its own vector (DMB32: `100 + type*40 + node*4`, type = function) could not be simulated |
| 68 | FIXED (patch 9) | ours | Suspicious | `PDP11/pdp11_rq.c` `rq_rlz_rules` (realism mode) | The SDI rule only keeps SDI drives (RA, ESE) off non-SDI controllers; an SDI controller (UDA50, UDA50A, KDA50, KDB50) accepts RD, RX33 and other non-SDI drives, which a real one cannot connect |
| 69 | OPEN | Open SIMH | Limitation | `VAX/vax820_bi.c` boot, built-in VMB of the `vax8200` | No network boot: the built-in VMB has no driver for the DEBNA (VMB device code 98, `BTD$K_AIE_NI`) and halts; a real 8200 boots with its console EEPROM boot program ET (`B ETx0`). `BOOT ET` is not offered |
| 70 | OPEN | ours | Limitation | `VAX/vax820_uba.c` `uba_enbdis`, SCP `SET dev ENABLE` | After SET UBA DISABLE a Unibus device can still be enabled by hand; it has no adapter and SET UBA ENABLE does not know it |
| 71 | FIXED | ours | Bug | `PDP11/pdp11_rq.c` `rq_getpkt`, `rq_putpkt` (KDB50) | Ring descriptor addresses masked to 22 bits (Qbus width) on the VAXBI: VMS V5.5 cannot boot from the KDB50 (EXECINIT error loading PROCESS_MANAGEMENT.EXE, reboot loop) |
| 72 | FIXED | ours | Bug | `PDP11/pdp11_rq.c` `kdb_wr` (KDB50) | A write to IP did not poll: VMS V5.5's PUDRIVER starts the port by writing IP and hung, resetting the node every 50 s |
| 73 | FIXED | ours | Suspicious | `PDP11/pdp11_rq.c` KDB50 | DTYPE microcode byte, reported versions and the poll after each ring interrupt differed from the KDB50 microcode |
| 74 | FIXED | ours | Bug | `VAX/vax_debna.c` `et_message`, `et_load_pqb` (DEBNA) | VMS V5.5 has no message free queue (length 0): every message response got a negative length and was never written; DECnet start: %SYSTEM-F-TIMEOUT on line BNA-0 |
| 75 | FIXED | ours | Bug | `VAX/vax_debna.c` `et_transmit` (DEBNA) | Immediate datagrams (BVP opcode 3, the frame in the queue entry) read as a buffer list: VMS V5.5's hellos went out as garbage, no DECnet adjacency |
| 76 | FIXED | ours | Bug | `sim_sound.c` `snd_set_enabled`, enable checks of RQ and TB | A refused SET REALISM ENABLED (KLESI-B TU81 rule) left the RQ units disabled that the SDI rule had already disabled |
| 77 | FIXED | ours | Bug | `PDP11/pdp11_tq.c` `tb_reset` (KLESI-B) | SET TB ENABLE kept a TK50 type chosen while TB was disabled, in the realism mode |
| 78 | FIXED | Open SIMH | Limitation | `VAX/vax820_mem.c`, `vax820_defs.h` (VAX 8200) | Memory was two fixed controllers at nodes 2 and 3, each half the memory, with CSR1's size field always all ones; all BI nodes fixed at compile time; SHOW CPU MEMORY empty |
| 79 | OPEN | ours | Limitation | `VAX/vax820_uba.c` (VAX 8200, patch 14) | With the DWBUA on another node than 0, SHOW dev ADDRESS and SHOW UBA IOSPACE show the Unibus addresses in node 0's window |
| 80 | DONE (warning) | not SIMH | Pitfall | VMS V4.7/V5.5 with more than 8 MS820 boards | VMS uses at most 8 memory boards; with 12 x MS820-CA V5.5 counted 128MB and its SHOW MEMORY broke |
| 81 | FIXED | Open SIMH | Bug | `VAX/vax820_defs.h` `IPL_CLKINT`, `vax820_bi.c` (VAX 8200/8300) | KA820 interval timer at IPL 18 instead of 16: VMS V5.5 SMP on the 8300 crashes (SPLRELERR, or "Exception in interrupt or exception") with THROTTLE 400K / realism mode |
| 82 | FIXED | ours | Bug | `VAX/vax820_bi.c` `WriteIPR` (IPIR) | A write of IPIR replaced the pending inter-processor interrupt requests of both processors instead of adding to them |
| 83 | FIXED | Open SIMH | Bug | `scp.c` `send_cmd` | A SEND (also as an EXPECT action) with a quoted string longer than CBUFSIZE (about 4.2 KB on Linux) overflows stack buffers: "stack smashing detected", SIMH dies. Fixed in commit a59e1f23 (patch 41) |
| 84 | FIXED | ours | Bug | `VAX/vax_dmb.c` sync line (DMB-SYNC), VMS V5.5 SIDRIVER | As a DDCMP multipoint tributary the DMB-0 circuit stayed in -starting: CTS did not follow RTS, so SIDRIVER waited for CTS off after its first transmission. Fixed in patch 16 |
| 85 | DONE (no SIMH change) | not SIMH | Pitfall | VMS V5.5 parameters TMSCP_LOAD / VAXCLUSTER | `%TMSCPLOAD-E-SERVE_ERR, error serving device MUAn:, R0 status = 00000084` at every startup: TMSCP_LOAD 1 on a node with VAXCLUSTER 0; the TMSCP server is cluster code and is not loaded, CONFIGURE still tries to serve the tapes |
| 86 | OPEN | ours | Suspicious | `VAX/vax_dmb.c` sync line, VMS SIDRIVER | Turning the DMB-0 circuit off logs "circuit down, circuit fault, Line synchronization lost" instead of an operator stop; VMS V5.5 and the V4.7 backport alike |
| 87 | FIXED | ours | Limitation | `PDP11/pdp11_ts.c` realism mode (patch 17) | After ATTACH and SET TS LOAD the transport stays off-line (as a real TS04/TS05), but neither SHOW TS nor SET TS LOAD said so: VMS MOUNT MSA0: only asked the operator to mount the device |
| 88 | FIXED | ours | Bug | `PDP11/pdp11_dmc.c` `dmp_mp_send_session` (patch 18) | Multipoint DMP/DMV: maintenance (MOP) messages kept DDCMP address 1, so a receiving multipoint station handed them only to tributary 1 |
| 89 | OPEN | ours | Limitation | `PDP11/pdp11_dmc.c` DMV11 boot | The unit number for booting (E101 SW2, `SET DMVn BOOTUNIT`) is not passed to the loaded program: the manual does not say how the program learns it |
| 90 | FIXED | ours | Suspicious (cosmetic) | `PDP11/pdp11_dmc.c` DMP/DMV shared units, PDP-11 simulator (patch 21) | `SHOW DMV0` printed the unit as `DMP0`: the DMP and DMV devices share their units, and the unit name was taken from the DMP device; the units now take the device in use |
| 91 | OPEN | unsettled | Suspicious | `sim_tmxr.c` / `sim_sock.c` outgoing connections | A line's outgoing connection (PEER) to a plain listening TCP socket (a Python test script) was reported "Outgoing Line Connection ... failed" and closed, although the script had accepted it; seen in Claude's workspace only, not investigated |
| 92 | FIXED | Open SIMH | Bug (also upstream) | `PDP11/pdp11_dmc.c` `dmc_complete_transmit` (patch 18 v2) | DMC/DMR/DMP/DMV: a sent DDCMP maintenance (MOP) message stayed on the ack-wait queue and was never returned to the host; VMS NCP `LOAD NODE`/`TRIGGER NODE` hung after Enter MOP Mode |
| 93 | OPEN | unsettled | Suspicious | `sim_tmxr.c` peer connections, DMV11 pair | With `PEER` on both DMV11s (MicroVAX II and PDP-11), the TCP line kept connecting and closing (crossing connections, "aborting outgoing line connection attempt"); with `PEER` on one side only the line is stable |
| 94 | OPEN | unsettled | Suspicious | VMS V4.7 STARTNET with the DMV11, `PDP11/pdp11_dmc.c` | Once in five runs `SET LINE DMP-0` failed with "Operation failure, fatal hardware error"; the debug log shows only the master clear; not reproduced with REG/CMD debug |
| 95 | DONE | not SIMH | Finding (not SIMH) | `remwrt.mac` (Lee Gleason, from Ulli) | `mov #^X8000,b.eol` lacks `(r5)` and writes 100000 into location 14 (BPT vector); `crlf` is `.byte 13,15` in octal, i.e. VT CR, not LF CR |
| 96 | DONE | not SIMH | Finding (not SIMH) | `macro11` v0.3 (github.com/shattered/macro11) | 5-digit local labels (`10000$`) give "Bad branch target" unless `-ysl 8`; `^X0FF` (hex starting with a digit) is read as a global symbol; `.ASCIZ <15><12>/TEXT/` is read as 12 divided by TEXT |
| 97 | FIXED | Open SIMH | Bug | `PDP11/pdp11_rq.c` `RQ_XTIME` (VAX), VMS V4.7 boot (patch 19) | VMS froze after the date (SYSINIT in RWAST) when its 60 KB read of F11BXQP.EXE completed within a few hundred instructions (SIMH's XTIME 200; always with SET NOASYNCH, sometimes on a fully loaded host; also plain Open SIMH); XTIME now 1000. Traced 2026-12-09: lost wake-up in VMS MMG paging code (completion AST queued before the process enters MWAIT); a frozen system can be revived by calling SCH$RAVAIL from sim> |
| 98 | FIXED | not SIMH | Test script | `tests/ra/ratest.py` (realism tests R1, U1, T1) | The VMS realism tests predate the SDI rule (case 68): the RA units are disabled ("Unit disabled: RQ0", "RQ1") and VMB fails; the same with the build before patch 19; N1 (normal mode) passes. Fixed in notes (ratest.py v4 and 23 more scripts) |
| 99 | FIXED | ours | Limitation | `PDP11/pdp11_dmc.c` DMC11 (TYPE=DMC) (patch 21 v2) | The DMC11's line unit switch packs 2 and 3 (password, boot ROM offset) and its remote load detect were not simulated; now pack 2 (register 15) is the password, pack 3 (register 16) the boot ROM word offset; ROM or own load as on the DMR11 |
| 100 | OPEN | ours | Limitation | `PDP11/pdp11_dmc.c` DMC11/DMR11/DMP11 boot (patch 21) | Not modelled: the DMR11's answers to an invalid Enter MOP Mode (guide Table 3-8), its rule that only the first two units can bootstrap, the BSEL1 lockout switch (M8207 E85 SW1, M8200 E76 SW9), the Unibus INIT of the DMC11's own load, and which DMC11 switch setting selects ROM or own load |
| 101 | FIXED | ours | Bug (cosmetic) | `PDP11/pdp11_dmc.c` `dmp_description` (patch 21 v3) | The DMP/DMV description depended on the CPU's bus, not on the device: `HELP BOOT` on a Qbus CPU listed the DMP device as "DMV11 Synchronous network controller" (Ulli) |
| 102 | FIXED | Open SIMH | Bug | `PDP11/pdp11_dmc.c` `dmc_reset` (patch 21 v3) | Every reset restarted the 2-second connection poll: a program that executes RESET more often (DEC's M9312 DECnet boot ROM retrying) starved it, so a dropped line was never connected again |
| 103 | FIXED | Open SIMH | Suspicious | `PDP11/pdp11_dmc.c` `dmc_process_master_clear` (also upstream; patch 21 v4) | A master clear (also the bus INIT of a RESET instruction) dropped DTR, which closes the TCP line; the DMC11 manual says the board keeps DTR and asserts it again at master clear. Now DTR is kept (Ulli's decision) |
| 104 | FIXED | Open SIMH | Suspicious | `PDP11/pdp11_rom.c` `rom_rd`, `rom_attach` (upstream) | The ROM image is read as host-order 16-bit words (wrong on a big-endian host); a file of odd size makes the last word read one byte past the buffer. Fixed in commit dff239e3 (patch 41) |
| 105 | FIXED | Open SIMH | Bug | `PDP11/pdp11_dmc.c` `ddcmp_UserStartup` (patch 21 v4) | On a connected line a maintenance mode request (CONTROL IN with MAINT, DMP key MAINT) started DDCMP (rule 1 before rule 2); maintenance mode came only with the peer's MOP message |
| 106 | FIXED | Open SIMH | Limitation | `PDP11/pdp11_cpumod.c` `HITMISS` (upstream; patch 22) | The 11/60 and 11/70 hit/miss register always reads 0 (no cache model): DEC's M9312 diagnostic ROM 23-616F1 halts in its cache test at 165554 (CONTINUE goes on with the cache off) |
| 107 | FIXED | Open SIMH | Limitation | `PDP11/pdp11_stddev.c` `tto_wr` (upstream; patch 22) | The console DL11 has no maintenance loopback (XCSR bit 2 not writable, no loopback): DEC's 11/24 diagnostic ROM 23-774F1 waits for ever in its console test |
| 108 | FIXED | Open SIMH | Bug (minor) | `PDP11/pdp11_stddev.c` `tto_reset` (upstream; patch 22) | A bus INIT (RESET instruction) cancels the console character being sent; a real DL11 finishes sending it: the last character before a RESET is lost |
| 109 | FIXED | Open SIMH | Limitation | `PDP11/pdp11_xu.c` port command BOOT (upstream; patch 23) | The DEUNA/DELUA BOOT port command is not implemented ("BOOT command not implemented!"): DEC's M9312 'XE' boot ROMs print the Ethernet address and then wait for ever |
| 110 | FIXED | Open SIMH | Bug | `PDP11/pdp11_stddev.c` `tti_svc` debug (upstream; patch 22) | With SET TTI DEBUG=DAT, a received NUL byte aborts the simulator: the debug line formats the character with %c, and `sim_debug` aborts on an embedded NUL |
| 111 | FIXED | Open SIMH | Bug | `PDP11/pdp11_xu.c` `xu_port_command` STOP/START (upstream; patch 23) | STOP outside the running state and START in the running state gave a port command error; the DELUA UG says they are no-ops that set DNI (DEC's TERUNA failed on it) |
| 112 | FIXED | Open SIMH | Bug | `PDP11/pdp11_xu.c` `xu_command` FC_RDCTR/FC_RDCLCTR (upstream; patch 23) | Read (and Clear) Counters always wrote 68 bytes, ignoring the UDB length in PCB+6: it overwrote memory behind a short UDB (TERUNA's MOP message) |
| 113 | FIXED | Open SIMH | Bug | `PDP11/pdp11_xu.c` `xu_command` FC_RLSA (upstream; patch 23) | Read Load Server Address returned the load assistant multicast exactly when a load server was set (test inverted: eth_mac_cmp is 0 when equal) |
| 114 | FIXED | Open SIMH | Bug (minor) | `PDP11/pdp11_xu.c` `xu_setmac` (upstream; patch 23) | SET XU MAC= changed only the address used after the next reset: a GO right after SET MAC/ATTACH received nothing for the new address |
| 115 | FIXED | Open SIMH | Bug | `PDP11/pdp11_dmc.c` `dmc_process_input_transfer_completion` (upstream; patch 24) | DMC11/DMR11: a transmit BA/CC IN when no buffer is free dereferenced NULL: the simulator died with a segmentation fault |
| 116 | FIXED | Open SIMH | Bug | `sim_tmxr.c` `tmxr_poll_conn` per-line listener (upstream; patch 25) | A line with PEER and its own port took one pending incoming connection per poll, also attempts the peer had given up long ago (closed): the peer's live connection, already used by the peer, was taken many polls later and what it carried arrived in a burst; with BOOT DMCn VMS V4.7 then gave up 2 of 4 system loads |
| 117 | FIXED | ours | Bug | `sim_sound.c` `sim_spindle_wait`, `sim_reel_wait`, `sim_strm_wait` (ours, sound patch; patch 26) | Realism mode: a SET ONLINE/OFFLINE/LOAD/UNLOAD/REWIND at the sim> prompt waited up to a minute for the spindle or tape without looking at the keyboard: neither Ctrl-E nor Ctrl-C ended it |
| 118 | FIXED | Open SIMH | Bug | `PDP11/pdp11_xq_bootrom.h` `boot_rom[]` (upstream; patch 27) | PDP-11 `BOOT XQB`: the host bootstrap selects the second DEQNA/DELQA at 177460 instead of 174460 and halts at once (PC 020212); `BOOT XQ` works |
| 119 | FIXED | Open SIMH | Bug | `sim_ether.c` `_eth_writer` (upstream; patch 27) | At DETACH/EXIT the writer thread can leave a write request on the request list and also put it on the free list; `eth_close()` frees it twice: "double free or corruption", SIMH aborts |
| 120 | FIXED | Open SIMH | Bug | `PDP11/pdp11_xq.c` setup/loopback receive delay and loopback status (upstream; patch 27) | `BOOT XQ` with TYPE=DEQNA halts at 002330 (R0 = 011102) after two loopback frames: the DEQNA boot ROM's self-test fails in SIMH; the DELQA and DELQA-T boot ROMs pass it and send MOP requests |
| 121 | FIXED | Open SIMH | Bug (minor) | `PDP11/pdp11_xq.c` `xq_system_id` (upstream; patch 27 v2) | A DELQA's periodic MOP system ID goes out with source address 00-00-00-00-00-00 while the guest's setup packet holds a zero address (seen once during the boot ROM's self-test) |
| 122 | DONE (wrong conclusion withdrawn, see 123) | not SIMH | Finding | VMS V4.7 as load host for a DELQA/DELQA-T client | "Aborted service request, Line open error, Line communication error" when a DELQA boots: first put down to VMS V4.7 not knowing MOP device types 37/75; the real cause is SIMH's software reset (case 123) |
| 123 | FIXED | Open SIMH | Bug | `PDP11/pdp11_xq.c` `xq_sw_reset` (upstream; patch 27 v3) | A software reset (CSR SR) keeps the address filter of the last setup packet; the DELQA boot ROM leaves a test address (7F-00-2B-...) there and, after its reset, expects its station address: VMS's memory loads were dropped, BOOT XQ with a DELQA/DELQA-T never loaded |
| 124 | FIXED | Open SIMH | Bug | `PDP11/pdp11_dup.c` `dup_put_msg_bytes` (upstream; patch 28) | In DEC mode the DUP appended its own CRC at the end of a message even with PARCSR CRC inhibit set; DEC's DUP11 loaders (SECDUP/TERDUP) compute both DDCMP CRCs themselves and add trailing sync characters. Now sent as written, cut at the DDCMP count |
| 125 | FIXED | Open SIMH | Bug | `PDP11/pdp11_dup.c` `dup_put_msg_bytes` trace (upstream; patch 28) | `SET DUP DEBUG=TRC` crashes (NULL dereference) when a program ends a message by clearing SEND |
| 126 | FIXED | Open SIMH | Bug | `PDP11/pdp11_dup.c` `dup_wr` (upstream; patch 28) | A byte write to the TXDBUF character kept TSOM from the last word write: DEC's SECDUP.SYS (TSOM with a word write, then MOVB) sent nothing, so a down-line load through DEC's DUP11 loaders stopped at the secondary loader |
| 127 | FIXED | ours | Bug | `PDP11/pdp11_dmc.c` `dmv_boot_mop` (ours, patch 18; patch 29) | A booting DMV11/DMP11/DMR11 ignored the load host's Enter MOP Mode; as a multipoint tributary it only sent after a DDCMP poll: NCP LOAD NODE from a VMS control station timed out ("Line communication error") |
| 128 | FIXED | ours | Bug | `PDP11/pdp11_dmc.c` `dmp_ddcmp_event` (ours, patch 1; patch 29) | A DMP11/DMV11 reported a maintenance message received in Run, ISTRT or ASTRT with 014 ("while halted") instead of 012: VMS never served a Request Program the PDP-11 sent on its own (BOOT DMVn), point-to-point and multipoint |
| 129 | FIXED | ours | Bug | `PDP11/pdp11_dup_boot.mac` (ours, patch 28; patch 29) | BOOT DUPn repeated its Request Program only every 5 s; over a VAX DMF32 VMS switches to maintenance, sends MOP code 12 and waits 4 s for a new request: on a slow PDP-11 (11/84 in the realism mode) the load was aborted (Receive error, Line communication error) |
| 130 | OPEN | unsettled | Suspicious | DEC's TERDUP.SYS / TERDUV.SYS on a 22-bit PDP-11 with little memory | SECDUP and TERDUP load on an 11/84 with 64 KB, SECDUV and TERDUV on an 11/73 with 256 KB, then the PDP-11 stops with "Trap vector fetch abort" (PC 125434/125436) during the system load; 384 KB and more work, an 11/34 with 64 KB works |
| 131 | FIXED | both | Missing command | `PDP11/pdp11_dmc.c`, `VAX/vax_dmf.c`, `VAX/vax_dmb.c` (upstream DMC/DMP/DMV and ours; patch 30) | A PEER, once set, could not be cleared: `SET <unit> PEER=` with no value is refused. New: `SET DMCn/DMPn/DMVn NOPEER`, `SET DMF-SYNC NOPEER`, `SET DMB-SYNC NOPEER` |
| 132 | FIXED | Open SIMH | Bug (also upstream) | `sim_sock.c` `sim_master_sock_ex` (patch 31) | After a simulator that had connections on a listening port exited, the port could not be attached again for about a minute ("Sockets: bind error 98 - Address already in use"); ATTACH -U helped only when the earlier simulator had used -U too. Listening sockets now always get SO_REUSEADDR, except on Windows |
| 133 | FIXED | Open SIMH | Pitfall (also upstream) | `VAX/tests/vax-diag_test.ini` with `make -j` | The diagnostic test of every VAX simulator sets its console Telnet port to localhost:65432; in a parallel build several run at once and all but one print "Sockets: bind error 98 - Address already in use" (the tests still pass). Fixed in commits 34dca9f7 and 5b3a6c70 (patch 41) |
| 134 | FIXED | Open SIMH | Bug (also upstream) | `PDP11/pdp11_dup.c` `dup_clear`, `dup_reset` (patch 32) | With the DUP11's jumper W3 removed (`SET DUPn NOW3`) a device reset cleared DTR and RTS and kept every other RXCSR bit, the reverse of the manual (W3 removed: DTR, RTS, SEC XMIT are not cleared, the rest is); BUS INIT ignored W3 |
| 135 | FIXED | Open SIMH | Bug (also upstream) | `PDP11/pdp11_dup.c` (DUP, DPV) `SET ADDRESS` (patch 32) | `SET DUP ADDRESS` required a 16-byte boundary: the DUP11's own factory and floating addresses such as 760010 were "Invalid argument" (8-byte devices) |
| 136 | FIXED | Open SIMH | Bug (also upstream) | `PDP11/pdp11_dup.c` `dup_description` (patch 32) | The description of DUP and DPV followed the current bus, so HELP BOOT on a Qbus CPU called the Unibus DUP "DPV11 bit synchronous interface" |
| 137 | FIXED | Open SIMH | Documentation (also upstream) | `PDP11/pdp11_dup.c` HELP DUP (patch 32) | HELP DUP Configuration described `SET DUPn PEER=host:port` and `SET DUPn CONNECTPOLL=n`, which do not exist (the peer is given in ATTACH ...,CONNECT=) |
| 138 | FIXED | Open SIMH | Suspicious (also upstream) | `PDP11/pdp11_dup.c` (patch 32) | Prototypes of `dup_update_rcvi` and `dup_update_xmti`, functions that do not exist ("declared static but never defined" with -Wall) |
| 139 | DONE | not SIMH | Tool deviation | macro11 v0.3 (github.com/shattered/macro11) | `.INCLUDE` takes the file name only between `<...>` or `^/.../`, not DEC's `/file/` ("Unable to open .INCLUDE file /x/"); the shared MOP bootstrap part is included as `<pdp11_mop_boot.mac>` |
| 140 | FIXED | ours | Bug | `tests/dmv11_boot/mopctl.py` (v12) | After "PASS: program loaded and started" mopctl.py ended with NameError (`s.close()` of an undefined name), exit code 1; run_tests.sh looks at the PASS line, so no test result was wrong |
| 141 | FIXED | ours | Bug | `PDP11/pdp11_duv.c` `duv_help` (patch 32 v2) | HELP DU/DUV named the board and bus after the CPU's bus, not the device: `HELP DU` on the default PDP-11/73 described "the DUV11 ... of the Qbus" |
| 142 | FIXED | Open SIMH | Bug (also upstream) | `PDP11/pdp11_kmc.c` `kmc_setDeviceCount`, DIB (patch 33) | `SET KDP DEVICES=n` set the DIB's vector count to 2n, which the I/O library multiplies by the number of KMCs again: with two KMCs 8 vectors were claimed, so the device whose vectors follow (the DMP11) was refused at RESET/BOOT/GO ("interrupt vector conflict with KDP"), and the slot loop put vectors into the interrupt bits after the KMC's |
| 143 | FIXED | ours | Bug | `PDP11/pdp11_dmc.c` `dmc_reset` (patch 33) | The DMP11 and DMV11 share their units and one DIB; the reset of the disabled DMV after the DMP's sized the DIB for the DMV (16 bytes), so every DMP line from 1 on was decoded as line 0 after the first RESET |
| 144 | FIXED | Open SIMH | Bug (also upstream) | `PDP11/pdp11_kmc.c` `kmc_txBufferIn` (patch 33) | A transmit kill on a KMC11 line that was not transmitting answered CONTROL OUT 26 (kill complete) with buffer descriptor address 0, not the descriptor in use (COMM IOP-DUP Programming Manual): RSX-11M-PLUS DECnet's KDP driver crashed the system (IOT) on it |
| 145 | FIXED | ours | Bug | `PDP11/pdp11_duv.c` receiver (patch 33) | The DU11/DUV11 delivered a received message right after the previous one's two fill characters, with no leading sync characters: RSX DECnet's DU driver, which resynchronizes after every message, cut back-to-back messages (adjacency up, LOOP failed); with 400 instructions per character it also had receive overruns |
| 146 | FIXED | Open SIMH | Bug (also upstream) | `PDP11/pdp11_dmc.c` `dmc_process_command` end (DMC11/DMR11/DMP11/DMV11); `sim_tmxr.c` (patch 34) | `ATTACH DMCn LOOPBACK` is undone as soon as the board runs: the line's loopback is set to follow the LU LOOP bit (SEL0 11, the board's internal loop), so the attach option, the software loopback connector, is cleared ("Disabling loopback mode"): RSX `NCP LOOP CIRCUIT DMC-0` with the connector fails |
| 147 | FIXED | ours | Bug | `PDP11/pdp11_duv.c` master reset, maintenance mode change (patch 32; fixed in patch 34) | `ATTACH DUn/DUVn LOOPBACK` is undone by the first master reset (and by any maintenance mode change): RSX `NCP LOOP CIRCUIT DU-0` with the connector fails |
| 148 | FIXED | Open SIMH | Suspicious (also upstream) | `PDP11/pdp11_dup.c` `dup_wr` TXCSR (device reset, maintenance select); fixed in `sim_tmxr.c` (patch 34) | The same pattern on the DUP11/DPV11: a device reset or a return to normal maintenance mode clears the attach option LOOPBACK. RSX's DUP and KDP drivers do neither, so `LOOP CIRCUIT DUP-0` and `KDP-0-0` passed with it; a driver or diagnostic that resets the board would lose the connector |
| 149 | FIXED | ours | Limitation | `PDP11/pdp11_dmc.c` `dmc_attach` (DMP/DMV without PEER, patch 1; fixed in patch 34) | A DMP11/DMV11 without a PEER attaches as a listening hub with up to 32 drop lines, so `ATTACH DMPn LOOPBACK` is refused ("Ambiguous Loopback specification"); with a PEER it is accepted (then case 146 applies) |
| 150 | FIXED | Open SIMH | Suspicious / Limitation (also upstream) | `sim_tmxr.c` `tmxr_set_get_modem_bits` (loopback lines); `PDP11/pdp11_dz.c`, `pdp11_dl.c`, `pdp11_dh.c`, `pdp11_vh.c` (patch 34) | Loopback connector and maintenance modes for DEC diagnostics: (a) a looped line reports DSR and carrier with DTR on and CTS with RTS, but ring only while DTR is off (an H325 connector wires ring to DTR); (b) not modelled: the DZ11/DZV11 maintenance bit (CSR 3, must be zero in SIMH), the DLI lines' DL11 maintenance bit (XCSR 2, stored only), the DH11 maintenance bit, the DHU/DHV auto echo and remote loopback modes (local loopback is) |
| 151 | FIXED | both | Documentation (also upstream) | HELP DMC/DMP/DMV, DUP/DPV (upstream), DU/DUV (ours, patch 32), DMF, DMB (patch 34) | `ATTACH <unit> LOOPBACK` is accepted by these devices only because they pass the attach text on to the multiplexer library, which knows the option; none of their HELP texts names it (only the multiplexer devices' attach help, e.g. HELP DZ ATTACH, describes `Line=n,Loopback`) |
| 152 | FIXED | Open SIMH | Bug (also upstream) | `PDP11/pdp11_dh.c` `dh_reset` | After `SET DH ENABLE` and `RESET` the console cannot reach the DH11's registers (EXAMINE/DEPOSIT 17760020: "Address space exceeded") until the CPU has run: `dh_reset` does not call `auto_config`, so the I/O page dispatch is built before the DH gets its floating address (SHOW CPU IOSPACE already shows it). Fixed in commit dff239e3 (patch 41) |
| 153 | FIXED | Open SIMH | Documentation bug (also upstream) | `scp.c` `fprint_set_help_ex` | `HELP <dev> SET` lists no unit setting (`set DMCn PEER=`, `SPEED=`, `CORRUPTION=`, `TYPE=` ...) when a multi-unit device has only its unit 0 enabled, the usual case of DMC, DMP, DMV, DUP, DPV, DU, DUV with LINES=1 (the audit of 2026-12-01 found no other device with this pattern): the device part skips unit-only settings because the device has several units, the unit part skips them because only unit 0 is enabled. With `SET DMC LINES=2` they appear as `set DMCn ...` |
| 154 | FIXED | Open SIMH | Bug (also upstream) | `PDP11/pdp11_dmc.c` CORRUPTION modifiers, `dmc_showcorrupt` | DMC/DMR/DMP/DMV corruption factor: on the DMC the SHOW name is `CORRUPT` while SET takes `CORRUPTION` (`SHOW DMC0 CORRUPTION`: "Non-existent parameter"); the setting is `MTAB_NMO`, so plain `SHOW DMC0`/`SHOW DMP0` never shows it; `dmc_showcorrupt` prints no line end, so the next output or prompt follows on the same line. The DUP/DPV and DU/DUV show it in plain SHOW ("No Corruption") |
| 155 | FIXED | Open SIMH | Bug (also upstream) | `PDP11/pdp11_rl.c` OPEN and LOAD modifiers | `SHOW RLn OPEN` ("cover closed") and `SHOW RLn LOAD` ("load reset") print no line end, so the prompt follows on the same line (PDP-11 and every VAX with an RL); both are `MTAB_NMO`, for which SCP adds none (cf. case 15) |
| 156 | FIXED | Open SIMH | Bug (also upstream) | `VAX/vax_sysdev.c`, `VAX/vax630_sysdev.c` AUTOBOOT/NOAUTOBOOT display | `SHOW CPU AUTOBOOT` and `SHOW CPU NOAUTOBOOT` print "AUTOBOOT" or "NOAUTOBOOT" without a line end (MicroVAX 3900, MicroVAX II, rtVAX 1000) |
| 157 | FIXED | Open SIMH | Documentation bug (also upstream) | `PDP11/pdp11_vh.c` `vh_help` | On the Unibus VAXen (730, 750, 780, 8200, 8600) the VH has no DHV mode (DHU is the only one), but HELP VH says the DHV11 mode is the default and shows `SET VHn DHV`, which gives "Non-existent parameter - DHV" |
| 158 | FIXED | Open SIMH | Suspicious (also upstream) | `scp.c` `set_cmd`, `fprint_set_help_ex` (patch 35 v2); rows in `PDP11/pdp11_dmc.c` (QUEUES, DDCMP), `VAX/vax610_mem.c` (ADDRESS) and other families | `SET DMCn QUEUES` and `SET DMCn DDCMP` (DMP, DMV the same) were accepted and did nothing: display-only items with a SET name but neither a SET routine nor a value; the same for `SET MCTL ADDRESS` on the MicroVAX I, which HELP MCTL SET even listed. Now "Non-settable parameter" |
| 159 | FIXED | Open SIMH | Bug (also upstream) | `VAX/vax820_bi.c` register table, `VAX/vax820_ka.c` (patch 36) | VAX 8200: no KA820 boot RAM (2009 0000) and EEPROM (2009 8000): the Diagnostic Supervisor's autosizer EVSBA (SIZE reads the logical console node at 2009 8178) and the CPU cluster exerciser EBKAX (boot RAM at 2009 0000) stop with "Machine check exception through SCB vector: 04", type code 10 |
| 160 | FIXED | Open SIMH | Bug (also upstream) | `VAX/vax820_bi.c` `machine_check`, `VAX/vax780_sbi.c` `machine_check` | Machine check logout: VA and VA' are addresses on the stack (each `Write` of the logout sets `mchk_va`), MAR 0, status "invalid", PC at failure the handler's address (VAX 8200); the VAX-11/780's VA is a stack address too |
| 161 | FIXED | Open SIMH | Bug (also upstream) | `VAX/vax820_bi.c` `ReadIPR` | MFPR NICR (write-only, KA820 TM appendix F) returns a value instead of a reserved operand fault (EBKAX test 3) |
| 162 | FIXED | Open SIMH | Limitation (also upstream) | `VAX/vax820_bi.c` `ReadIPR`/`WriteIPR` | The KA820's serial-line units 1-3 (RXCS1-TXDB3) are constants: no loopback, no done/ready, no interrupts, no lines (EBKAX tests 40, 41). Now device SLU with telnet/serial lines |
| 163 | FIXED | Open SIMH | Bug (also upstream) | `VAX/vax_watch.c` `wtc_rd_pa`/`wtc_wr_pa` (VAX 8200 only) | KA820 watch chip: `(pa & 63) >> 1` reaches only registers 0-31 (the RAM at 200B 8040 aliases the clock), data not in the address's byte lane (odd registers read 0), no PCI bus bit rotation (TM figure 6-6), time writes ignored (EBKAX tests 48-50) |
| 164 | FIXED | Open SIMH | Suspicious (also upstream) | `VAX/vax820_defs.h` `WATCHSIZE` | The watch chip range is `1 << REGAWIDTH` (128 KB, up to 200D 8000) instead of `1 << WATCHWIDTH` (128 bytes) |
| 165 | FIXED | Open SIMH | Limitation (also upstream) | `VAX/vax820_bi.c` WCSA/WCSD/WCSL | No control store patches: WCSL ignored, WCSD a constant (EBKAX test 51) |
| 166 | FIXED | both | Bug | `VAX/vax820_ka.c` `ka_rdreg`/`ka_wrreg`, `VAX/vax820_mem.c` | KA820 BIIC: BCICSR, WSTAT, FIPSCMD, UINTRCSR, GPRs missing (EBKAX: machine check reading 2000 4028), SADR/EADR read 0, DTYPE read-only; byte/word writes to KA820 and MS820 BIIC registers land as longwords |
| 167 | FIXED | ours | Bug | `VAX/vax820_bi.c` MT_IPIR, `VAX/vax820_ka.c` | IPINTRs ignore the receiver's IPINTR mask; IPINTRSRC stores the written value instead of write-1-to-clear (EBKAX test 55) |
| 168 | FIXED | ours | Limitation | `VAX/vax820_ka.c` `rxcd_wr`/`rxcd_rd` | MTPR RXCD to the processor's own node goes to the emulated console of the attached processor instead of the own RXCD register (EBKAX test 56) |
| 169 | FIXED | Open SIMH | Bug (also upstream) | `VAX/vax820_ka.c` `pcsr_wr` | PCntl CSR writes can only clear bits (`&= ~WR \| (val & WR)`): CONIE, CRDEN, WWPE, WWPO, ENPIPE can never be set; CRDCLR ignored |
| 170 | FIXED | Open SIMH | Limitation (also upstream) | `VAX/vax_cpu.c` interrupt dispatch, `VAX/vax820_mem.c` | No VAXBI passive release: a vector 0 is taken as "no interrupt"; the MS820's UINTRCSR (forced interrupts) is missing (EBKAX test 53) |
| 171 | FIXED | Open SIMH | Limitation (also upstream) | `VAX/vax820_bi.c` CADR, CACHEX | CADR and CACHEX do nothing: disabling the cache changes no timing, forced wrong cache parity (PCntl CSR WWPE/WWPO) gives no machine check (EBKAX tests 45, 47) |
| 172 | OPEN | Open SIMH | Limitation | `VAX/vax820_mem.c` (patch 36) | MS820 ECC diagnostic mode: modelled from EBKAX tests 29/30 (code columns, address parity term 49, CSR2 positions); the MS820 technical manual would confirm it |
| 173 | FIXED | Open SIMH | Bug (also upstream) | `VAX/vax820_stddev.c` `fl_rd` | RCX50 (console floppy) registers at addresses with bit <1> set (RX5CS1, CS3, CS5) read as 0 with MOVB/MOVW: the byte is not in the address's lane |
| 174 | DONE | not SIMH | Limitation | `VAX/vax820_ka.c` cache model | EBKAX test 47 (forced cache parity): code, VA, VA' and status right, but EBKAX expects MAR and PC at failure = 6009 0668 for every subtest, and one subtest's odd-byte read an error too (KA820 prefetch and microcode timing; Ulli: leave it, documented) |
| 175 | OPEN | Open SIMH, latent | Limitation | `sim_timer.c` catch-up ticks | Diagnostics that time with the interval clock see extra catch-up ticks (EBKAX 41, 49 failed): run them with `SET CLOCK NOCATCHUP`; EBKAX test 45 needs a real KA820's speed (`SET THROTTLE 400K`) |
| 176 | OPEN | Open SIMH | Suspicious (also upstream) | `VAX/vax820_bi.c` `WriteReg` | A write to a nonexistent VAXBI address is ignored; a real KA820 gets NO ACK and a machine check |
| 177 | FIXED | both | Bug | `VAX/vax820_uba.c` `uba_wrreg` (upstream), `VAX/vax820_klesib.c` `kb_wrreg` (ours) | Byte and word writes to the DWBUA's and KLESI-B's BIIC registers land as longwords (as case 166) |
| 178 | FIXED | ours | Bug | `VAX/vax820_ka.c` KA unit flags (patch 36; fixed in v2) | `ATTACH -R KAn file` is refused ("Read Only operation not allowed"): the unit lacks `UNIT_ROABLE`, although `ka_eep_wr` is written for a read-only attach |
| 179 | FIXED | ours | Bug | `VAX/vax820_ka.c` `ka_reset`, `ka_attach` (patch 36; fixed in v2) | The KA820 BIIC DTYPE (revision <31:16>) comes from the compile-time `VAX820_REV`/`VAX820_PATCH`, not from the EEPROM (2009 8168/816C) as the processor initialization microcode loads it (KA820 TM, processor initialization step 23, appendix D.1): with a real machine's EEPROM attached the revision stays rev 5, patch 21 |
| 180 | FIXED | Open SIMH | Bug (also upstream) | `VAX/vax820_stddev.c` `fl_rd`, `fl_svc`; `vax820_bi.c`, `vax820_ka.c` PCntl CSR (patch 36 v2) | Console RCX50: register 0 (200B 0000) read 0 (EBKAX expects 4); only Read/Write Sector interrupted, without RXIE; a busy controller's registers were readable; the ERROR bit was never set and an error code stayed until a reset; RX5CS3/RX5CS4 always 0; Maintenance Mode and the extended functions did nothing (an extended function never completed). EBKAX tests 33/34 failed with a real machine's EEPROM (RCX50 self-test enabled) |
| 181 | OPEN | Open SIMH | Limitation | `VAX/vax820_stddev.c` (console RCX50) | Not modelled: Read Address (header bytes), extended functions 2, 3 (format parameters) and 5 (read and compare), interrupts on a drive status change (RX INTRB), the deleted data mark; the version reported by extended function 4 is not known (register VERSION, default 1) |
| 182 | FIXED | both | Bug | `VAX/vax820_stddev.c` `fl_unit` (upstream), HELP CS ATTACH (ours, patch 35) | `ATTACH -R CSn` was refused ("Read Only operation not allowed"): the units lack `UNIT_ROABLE`, although HELP CS ATTACH (written in the HELP audit) says -R makes the diskette read only |
| 183 | FIXED | ours | Bug | `VAX/vax820_ka.c` KA0/KA1 modifiers (patch 36; fixed in v3) | `SET KAn EEPROM=WRITE` and `EEPROM=NOWRITE` gave "Invalid argument": the switch was two plain modifiers named "EEPROM=WRITE"/"EEPROM=NOWRITE", and SCP splits the argument at "=" before matching names, so the EEPROM could never be written from a guest (Ulli, with DEC's EBUCA: "UNSUCCESSFUL EEPROM WRITE-CHECK UPDATE SWITCH") |
| 184 | FIXED | Open SIMH | Bug | `PDP11/pdp11_rq.c` `rq_map_ba`, `rq_svc` write top end (patch 37) | VMS SHUTDOWN from a KDB50 system disk hung at `RUN SYS$SYSTEM:OPCCRASH` (plain and automatic reboot): `rq_map_ba` used 0 as its failure value, so a mapped transfer from physical address 0 (page frame 0, the crash dump) counted as a failed fetch, and a write whose first word could not be fetched never completed |
| 185 | FIXED | both | Bug | `VAX/vax820_stddev.c` `clk_reset`, TODR file; `VAX/vax_watch.c` KA820 power-up (patch 38) | VMS on the VAX 8200/8300 asked for the date and time at every boot: a reset marked the watch chip invalid without a TODR file (Open SIMH), the KA820 chip loaded the host's year instead of VMS's 82 since patch 36 (ours), and the TODR file did not keep the chip's time (Open SIMH) |
| 186 | OPEN | CI-Mulligan | Bug | `DEC/dec_rf.c` `rf_svc` bottom end (Compare, RW_WBAL) | The built-in HSC's MSCP server never compares: the Compare Host Data loop is inside `#if 0`, so a compare always ends with success; the host buffer address updates after a non-existent memory error and after each transfer are commented out (`//FIXME`) |
| 187 | OPEN | CI-Mulligan | Documentation | `DEC/dec_rf.c` `rf_help`, controller type modifiers | HELP RF is the RQ text ("UDA50A MSCP Disk Controller (RF)", four controllers RQ-RQD) and SET RF offers the RQ controller types (RQDX3, UDA50, KDA50, KRQ50, KRU50, KLESI, RUX50), which mean nothing for an HSC |
| 188 | OPEN | CI-Mulligan | Bug (cosmetic) | `PDP11/pdp11_cpu.c` QUIET/NOQUIET modifiers, `cpu_show_quiet` (HSC70 build) | `SHOW CPU` on the hsc70 prints "the console-log lanes are on" twice in one line: both entries have the display routine |
| 189 | OPEN | CI-Mulligan | Documentation | VAX CI devices, `HELP CI SET` | The lines for `SET CI NODE` and `SET CI GROUP` have no description |
| 190 | OPEN | CI-Mulligan | Suspicious | `HSC/hsc_ks.c` `ks_read_rbn` | The routine that reads replacement blocks (RBNs) has an empty body: the DMA buffer is left as it was, so the HSC software would get stale data for an RBN (probably unfinished) |
| 191 | OPEN | CI-Mulligan | Bug | `HSC/hsc_ks.c` `ks_set_ctype`, KSI8 modifier | `SET KS KSI8` makes the K.sdi a K.si 8-port data channel only in name: the modifier passes `K_SI8_MICRO` (0007), but `ks_set_ctype` enables units KS4-KS7 only for `K_SI8` (0212), so SHOW KS says "K.si 8-port data channel, 4 units" and `SET KS4 ENABLE` gives "Command not allowed" |
| 192 | OPEN | CI-Mulligan | Bug | `HSC/hsc_kt.c` `kt_init`, `kt_svc`, `kt_process_frb` | The HSC70's tape requestor (K.sti, KT) is very probably not functional: its service is started with the `sim_clock_coschedule (..., tmxr_poll)` pattern that never fired for the K.sdi (A447), only KT0 is started, `kt_init` lacks the K.sdi's no-home check (A295), reads take a new tape record per 512-byte buffer and cut longer records, writes ignore the record size and write 512-byte records, tape status (mark, end of tape) is never reported. Code reading only, not tested |
| 193 | OPEN | CI-Mulligan | Bug | `makefile` `PDP11_OPT` | `make pdp11` fails: `pdp11_rq.c` and `pdp11_tq.c` include `dec_uqssp.h`, which this branch moved to `DEC/`, but `PDP11_OPT` has no `-I ${DECD}` (the VAX and HSC70 options have it) |
| 194 | FIXED | CI-Mulligan | Limitation | `HSC/hsc70_pio.c` switch/display register (170042), SHOW PIO (fixed: SHOW PIO LAMPS, cimulligan patch 3) | The OCP lamps the HSC software writes into the switch/display register (Online indicator among them) are not displayed anywhere; `SHOW PIO STATUS` shows only the Online switch position |
| 195 | FIXED | CI-Mulligan | Bug | `HSC/hsc70_pio.c` `pio_reset`, `pio_wr` (SDR) | `SET PIO INIT` ORed the Fault switch into SDR <11> at reset, where no write cleared it, so the switch stayed pressed for the rest of the run (and an SDR write cleared only the unit flag); fixed by cimulligan patch 4 (switch held in register OCPSW until SET PIO NOINIT or a front panel releases it) |
| 196 | OPEN | CI-Mulligan | Bug | HSC70 simulator, J-11 instruction cache (HSC software's P.ioj cache test) | The simulated HSC70 reports OCP soft fault code 10 (P.ioj cache failure: the J-11 instruction cache failed its test during subsystem initialisation, the cache is disabled) at every boot: the FAULT lamp is lit after each start-up |
| 197 | FIXED | Open SIMH | Bug | `scp.c` `run_cmd` setup-only path (`SIM_SW_HIDE`), `sim_console.c` `sim_rem_con_poll` | After a BOOT or RUN from a master Remote Console (e.g. a SIMH frontpanel API program) the simulator runs unthrottled, whatever SET THROTTLE says: `sim_run_boot_prep` empties the event queue (throttle event included) and the setup-only `run_cmd` returns before `sim_throt_sched`; the console then resumes the paused run without scheduling the throttle. Fixed in commit 34dca9f7 (patch 41) |
| 198 | FIXED | CI-Mulligan | Bug | `HSC/hsc_kh.c` `kh_set_vc`, announcer `kh_announce_tick` | The HSC70 kept the virtual circuit to a host that had gone away (its simulator stopped or exited) forever - SHOW VIRT still listed it with both paths, the ONLINE lamp stayed lit: the K.ci path polling (ID requests to every node, unanswered path goes bad, both bad -> "VC closed ... due to request from K.ci") was not emulated, the port always reported both paths good; fixed by cimulligan patch 6 (path poller, SET KH POLL/NOPOLL, SHOW KH PATHS) |
| 199 | FIXED | Open SIMH | Suspicious | `sim_console.c` register sampling (`sim_rem_collect_cmd_setup`, `sim_rem_con_smp_collect_svc`) | The DITHER percentage of a remote-console COLLECT/sampling setup is parsed and range-checked but never stored (`smp_sample_dither_pct` is only read), so dither never applies; if it were stored, the formula computes only the +/- variation (`((rand() % (2*pct)) - pct) * interval / 100`) instead of interval +/- variation, giving delays around zero or negative; and the first sample is scheduled with the interval from before the setup (0 the first time). Fixed in commit 34dca9f7 (patch 41) |
| 200 | OPEN | CI-Mulligan | Bug | HSC70 simulator (disk path; exact place unknown) | When two VAXen boot concurrently from one HSC70, the HSC can stop answering their disk requests (both VAXen hang in the VMS idle loop); a timing race: the SIMH register sampling hscpanel uses (every 20000 instructions) makes it likely - on Ulli's machine every time, here 2 of 11 runs; with `hscpanel -s 0,0` or hsc70 run directly it did not occur; every form of tracing so far made it disappear |
| 201 | OPEN | CI-Mulligan | Bug | `HSC/hsc_kh.c` `kh_receive` | The simulated K.ci hands a host's port reset (RST) and port start (STRT) packets to the HSC software as ordinary received messages; the HSC software finds no valid SCS op code and closes that host's circuit ("VC closed ... due to invalid SCS op code"); on a real HSC "a host sending a reset causes the K.pli to generate the HOST INIT signal", which reboots the P.ioj (HSC50/70 Hardware Technical Manual EK-HS571-TM-001, p. 2-23); VMS sends RST+STRT about every 4 min to an HSC that stops answering (case 200) |
| 202 | OPEN | CI-Mulligan | Suspicious | `VAX/vax_ci.c` / `DEC/dec_ci.c` (closed-circuit packet handling) | In a REMOVE_NODE shutdown, the cache-clear packet (PPD with the cache-clear bit) VAXCI1 sent to the leaving VAXCI3 after its HOSTSHUT, on an already closed circuit, went by multicast and was not received or logged by VAXCI3 (which did log a START 1.4 s later); whether a real CI780 discards it is not checked |
| 203 | OPEN | CI-Mulligan | Finding | VAX-11/780 BOOT CI from the HSC70 under host CPU load | Seen once: with one host CPU kept busy (`yes > /dev/null`, 2 cores, hsc70 + 2 vax780 + hscpanel), VAXCI3 stopped in its boot with "%SYSBOOT-F-Unexpected Machine Check"; not analysed |
| 204 | OPEN | CI-Mulligan | Finding | HSC software V8.30 CIMGR poller (010570-010612) | The HSC software writes a host's stored node name in lowercase ("vaxci1") after its poller saw a change in the path state of an open circuit; seen before "VC closed ... due to START received" without any path message being logged before it; why the poller saw a change is not found |
| 205 | OPEN | CI-Mulligan | Finding (not SIMH) | VMS V5.5-2H4 SHUTDOWN option REMOVE_NODE | Shutting down one of two VAXen (1 vote each) with REMOVE_NODE did not lower the quorum: the remaining VAX lost quorum and blocked; traced: every packet between the VAXen arrived unchanged and in order, the quorum stayed 2 after the REMOVE_NODE state transition - VMS's own behaviour (REMOVE_NODE said to work only from VMS V6.2); workaround SET CLUSTER/EXPECTED_VOTES=1 before the shutdown, or IPC Q (DEPOSIT SISR 1000 on the 780) |
| 207 | FIXED | ours (fork) | Bug | `cmake/generate.py`, `cmake/simgen/packaging.py` | The CMake generator stops with `KeyError: 'linc'`: the makefile builds simulators (linc, tt2500, ...) that `packaging.py` has no entry for, so `VAX/CMakeLists.txt` and the other generated CMake files cannot be regenerated from the makefiles. Fixed in commit 6292ae14 (patch 41) |
| 208 | FIXED | ours (fork) | Bug | `VAX/vax8800_sysdev.c` `cpu_boot_other` (phase 6) | The console's secondary start (F05, VMS `START/CPU`) began the secondary at the RPB's restart address (RPB+4) instead of RPB+100 ("VMS entry at RPB+100" in SECBOO.COM; RPB$L_WAIT, a JMP through RPB+FC): VMS V5.5 SMP survived it, VMS V4.7 multiprocessing (MP_8NN) bug-checked "HALT, Halt instruction restart" on the secondary. Fixed in commit 19e4306 |
| 209 | FIXED | ours (fork) | Bug | `VAX/vax8800_stddev.c` CS device (phase 5) | After DETACH a console storage unit kept the size of the last file attached (CS0/CS1 only ever grew, CS2 kept the old file's size) and SHOW CS showed it for the detached unit; an unattached CS2 (CSA3) was shown as "0MB". Fixed in commit 3d52894 (patch 40 v2): DETACH restores the default sizes, SHOW CS2 says "size of the attached file" |
| 210 | FIXED | ours (fork) | Bug | `VAX/vax_bi.c` `bi_show_nodes` (VAXBI configuration work, VAX 8200; shared with the VAX 8800) | SHOW BI NODES (VAX 8200) and SHOW NBI NODES (VAX 8800) printed their last line, "configuration rules: met", without a line end: the next output followed on the same line. Fixed in commit 0f7a593 (patch 40 v3) |
| 211 | FIXED | Open SIMH | Bug | `PDP11/pdp11_ry.c` Set Media Density | A single-density image set to double density was read and written beyond its unit buffer (attach_unit sized the buffer for the old density). Fixed in commit 419747f1 (patch 41) |
| 212 | FIXED | Open SIMH | Bug | `PDP11/pdp11_td.c` Read/Write | A TU58 Read or Write that reached the end of the tape read or wrote beyond the unit buffer. Fixed in commit 91d59151 (patch 41) |
| 213 | FIXED | ours | Bug | `VAX/vax_debna.c` PQB adapter parameters | The DEBNA writes none of the adapter fields of the PQB (max datagram/message size, software and hardware type and version at PQB+10C-127); ULTRIX V2.0 reads the hardware version as 0 and warns "aie revision level 0 out of date (MUST be 100 or greater)". The values a real DEBNA writes are not known; the hardware version is settable (SET ET HWVERSION=h, default 0). Fixed in commit 53571f5a (patch 41 v2) |
| 214 | FIXED | Open SIMH | Minor | `VAX/vax_sysdev.c` `tmr_csr_bits` (now `VAX/vax_ssc.c`) | In the debug bitfield table of the SSC timer control/status register, DON and ERR were both commented "Xmit Ready" (copy-paste); names and bit positions were right, only the comments were wrong. Fixed with the move to `vax_ssc.c` (VAX 6000 phase 1) |
| 215 | OPEN | Open SIMH | Suspicious | `scp.c` IF command | `IF (a) \|\| (b) command` evaluates only `(a)`: when it is false the line is skipped, when it is true the rest, "\|\| (b) command", is run as a command ("Unknown command"). A test script written that way never checks (b). Writing the whole condition in one pair of parentheses works |
| 216 | OPEN | Open SIMH | Suspicious | `VAX/vax_cpu.c` `cpu_reset`, `VAX/vax_stddev.c` | The common VAX code calls `auto_config` (`cpu_reset`) and the console devices use `show_vec`, routines of the Unibus/Qbus library `pdp11_io_lib.c`: a VAX model without Unibus or Qbus devices must supply them itself (the VAX 6000 did so in phase 2; since phase 3 it links the library) |
| 217 | OPEN | Open SIMH | Suspicious | `scp.c` IF command | `IF (DEV.REG[n] ...) command` with a register array element is "Invalid Expression Element"; the IF line is skipped and a following ELSE line runs, so a test check written that way reports PASSED whatever the value |
| 218 | FIXED | ours | Minor | `VAX/vax_xmi.c` SHOW XMI CONFIG | SHOW XMI CONFIG showed the XMI node table of the last reset: after SET dev BI=b a new DWMBA was missing until RUN/BOOT/RESET. Fixed in phase 3 (commit a64beee): the command rebuilds the tables first |
| 219 | OPEN | ours | Minor | `VAX/vax6000_ka.c` machine check frame / VMS V5.5 SYSLOA9CC | Every VMS V5.5 boot on the vax6000 prints "Secondary cache disabled for XCP @ XMI node 21880000": the machine checks of VMS's own protected node probes (empty XMI nodes, empty VAXBI nodes) go through its machine check handler as not protected and set its cache error flag. VMS runs normally (the simulator has no cache) |
| 220 | FIXED | ours | Major | `VAX/vax_ssc.c` TIR read, `VAX/vax6000_defs.h` SSC_MAX_IPUS | VAX 6220-6240 with VMS V5.5: CPUSPINWAIT bug checks at most boots on a fast host. VMS multiplies a spinlock's wait time (up to 3 000 000 x 10 us) with its SSC-timer-calibrated delay loop counts (UBDELAY, TENUSEC) into a 32-bit count, which overflowed (negative): the first wait for a busy spinlock timed out at once. Fixed: TIR reads imply at most 25 instructions per microsecond on the vax6000 |
| 221 | DONE (no SIMH change) | not SIMH | Finding | VMS V5.5 `SYSGEN.EXE` (SHOW/ADAPTER) | SHOW/ADAPTER lists "0010 16 Unknown0" on every vax6000 boot and shows every VAXBI nexus one too high (UB0 at D3 for VMS's D2). Cause: SYSGEN's table builder runs its XMI node loop with an inclusive end test (AOBLEQ) over the 16 entries of EXE$GL_XMI_NEXUS_ARRAY, so it takes a 17th, zero entry from its own buffer (type 0, "Unknown", number 0, index 16) and every later CONFREGL index is shifted by one. The same would show on a real VAX 6000 with VMS V5.5; not changeable in the simulator. A one-byte SYSGEN patch (AOBLEQ to AOBLSS) removes both, tested (Ulli) |
| 222 | OPEN | ours | Limitation | `VAX/vax6000_con.c` boot table | BOOT works from the KDB50 and from UDA50s behind the DWBUA only. Tried: RK07 (VMB's DCLR without the drive type bit fails, VMB halts at 1801), RK06 (VMB loops at E82); not added |
| 223 | OPEN | ours | Limitation | `VAX/vax6000_con.c` | No tape boot (KLESI-B, TK50) and no network boot (DEBNA) on the vax6000: no bootable tape image and no MOP load host to test with (as case 69 for the 8200) |
| 224 | OPEN | ours | Limitation | `VAX/vax6000_ka.c` (KA64A) | The KA64A (VAX 6400) registers come from EK-624EA-MG-001 (names, addresses) and from what VMS V5.5's SYSLOA9RR does with them; there is no register-level KA64A manual. Guessed: PCSTS bit meanings (<12:5> write 1 to clear, bit 11 a bus error), RCSR and the cache IPRs kept as written, the RSSC interval counter read as 0, SID microcode revision 1, the EEPROM table header beyond what VMS reads |
| 225 | OPEN | ours | Minor | `VAX/vax6000_con.c` / VMS V5.5 SYSLOA9RR | VAX 6420-6460: the secondaries join about ten seconds after the boot, a restarted one up to about 30 s after START/CPU ("CPU 02 is in INIT state" until then; STOP/CPU meanwhile gives CPUSTARTIP). SYSLOA9RR sends each console command (D/G E, S) after checking that the previous one was taken, and checks again only on a VMS timer; the 6200's SYSLOA9CC does not wait. Works; not changed |
| 226 | OPEN | Open SIMH | Minor | `makefile` | `make <simulator>` does not rebuild when only a header file changed (the binary depends on the .c files): a changed `VAX/vax6000_defs.h` left the old binary in place until a .c file was touched. Found when a KA64A change seemed to have no effect |
| 227 | OPEN | ours | Limitation | `VAX/vax_vector.c`, `VAX/vax6000_ka.c` | The FV64A vector processor (VAX 6400) runs every vector instruction to completion inside the scalar instruction: no asynchronous execution (VPSR<BSY> never set, no overlap, a vector instruction costs one scalar instruction time), no hard error interrupt for an illegal vector instruction, the VIO bit is never set (vector references to I/O space are UNPREDICTABLE), MOD_REV and the load/store chip revision are chosen values, the vector cache and its registers are not modelled. VMS V5.5's vector instruction emulator (VVIEF) not tried |
| 228 | FIXED | ours | Bug | `VAX/vax_vector.c`, `VAX/vax6000_xbi.c`, `VAX/vax8800_nbi.c` | SAVE on the vax6000 crashed (segmentation fault, the SAVE file cut short, RESTORE "I/O error"), since the FV64A commit: the registers VR and IND named `vec_vr` and `vec_ind` themselves, so SCP took a whole row of the multi-dimensional array as one element and read far past it. NEXREQ (vax6000) and NREQ (vax8800) had the same fault with `nexus_req` (two dimensions): SAVE read and RESTORE wrote past the array without a crash. The registers now start at the first element |
| 229 | FIXED | ours | Bug | `VAX/vax6000_ka.c` | RESTORE of a SAVE file made with another VAX 6000 model, number of CPUs or vector configuration (e.g. a 6420 with VECTOR=2 restored into a fresh 6210) kept the old layout: CPU 1 at node 2 instead of 4, the XMI node table of the old model, ACCS<0> clear. RESTORE runs no reset; the configuration is now laid out again after the command (sim_vm_post) when it changed |
| 230 | OPEN | ours | Limitation | `VAX/vax6000_ka.c`, `VAX/vax6000_ka66.c`, `VAX/vax6000_mem.c`, `VAX/vax6000_xbi.c` | The VAX 6500 (KA65A) and 6600 (KA66A, NVAX) with MS65A memory and DWMBB adapters are modelled from the manuals' register tables and from what VMS V5.5's SYSLOA1202 and SYSLOA1302 do with them: no caches, no hardware errors (the cache, NDAL and error registers keep what is written), 30-bit physical addresses only (PAMODE kept, not acted on), the DWMBB in DWMBA compatibility mode only (page map registers kept), MS65A interleave and STADR/ENADR kept, not decoded. The 6600 needs VMS's VMB.EXE for BOOT; the 6500 uses the built-in VMB through a KA64A SID at the VMB's SID read. SAVE files hold CPU 0's registers only (as before) |
| 231 | OPEN | ours | Limitation | `PDP11/pdp11_rq.c` (KDM70) | The KDM70 (vax6000) is modelled from what VMS V5.5's PUDRIVER, SYSLOA1202 and VMB do with it; there is no register-level manual. Chosen: register +48 (named IDEST here) as CPU mask <15:0> and one-hot level mask <19:16>; +10, +2C, +4C read 0; a non-zero IP write initializes the port, NHALT has no effect; the self-test passes at once; XDEV revision 1E11; the reversed module order and the 6000-400 slot rule (T2022 not in 5-A) are not checked |
| 232 | FIXED | ours | Limitation | `PDP11/pdp11_rq.c`, `PDP11/pdp11_tq.c` (KDM70) | No tapes on the KDM70. Now its tape side is the TQ code in a hosted context per KDM70 (devices KDMT, KDMBT, KDMCT, KDMDT; TA81 or TA90; VMS MUAn); with the tape device disabled the old "no units" answer stays |
| 233 | FIXED | ours | Bug | `VAX/vax_xmi.c`, `VAX/vax6000_xbi.c`, `VAX/vax6000_ka.c` | A plain SHOW XMI, SHOW XBI or SHOW KA (without a modifier) showed nothing or empty lines on the vax6000: the device lists had only named SHOW entries. Now SHOW XMI lists the nodes (as SHOW XMI CONFIG), SHOW XBI the adapters, SHOW KA the model and each unit's SSC timer (Ulli) |
| 234 | FIXED | ours | Bug | `PDP11/pdp11_rq.c` (KDB50, KDM70) | HELP KDM and HELP KDB listed RQ's controller types (SET KDM RQDX1 ... RUX50, all refused) and the non-SDI drive types, with RQ's help text; the KDM70 also listed SET BI. Now both have their own SET/SHOW list (SDI drives only) and HELP text (Ulli) |
| 235 | OPEN | ours | Limitation | `VAX/vax_demna.c` (DEMNA) | The DEMNA (vax6000, device EX) is modelled from the technical manual's register pages and from what VMS V5.5's EXDRIVER does; the Programmer's Guide with the command formats is not available. Chosen: XDEV revision 060A, XPUD, default node E, the names of commands 1 (SYSID) and 3 (RCCNTR), USTART flag 80 as all multicasts, zero counters. Not modelled: maintenance commands (error 1), MOP and 802 TEST/XID answered by the port, console monitor, error interrupts, 40-bit physical modes, BOOT. Up to six DEMNAs (EX, EXB-EXF) since vax6000 01fe0d2 (Ulli) |
| 236 | FIXED | ours | Limitation | `VAX/vax6000_xbi.c`, `VAX/vax_bi.c` | VAXBI 0's DWMBA (DWMBB on the 6500/6600) was always at XMI node D, also with every VAXBI device disabled, and SET XBI DISABLED was not allowed. Now an adapter is there only while a VAXBI device is enabled on its VAXBI; SET XBI DISABLED removes all of them and is refused while VAXBI devices are enabled (Ulli) |
| 237 | FIXED | ours | Bug | `VAX/vax_mp.c` (MP=PROCESSES) | A console deposit (D/G) to a halted secondary was lost when the run ended before the secondary's START; the VAX 6400's secondaries then started with SP 0 and never joined |
| 238 | FIXED | ours | Minor | `VAX/vax_mp.c` (MP=PROCESSES) | The time stamps (DBG(n)) in a CPU process's debug file are not the simulated time (negative numbers) |
| 239 | FIXED | ours | Bug | `VAX/vax_cpu.c` (MP=PROCESSES) | A CPU process did not count its instructions as simulated time: the timer units of a secondary never ran in its process (no interval timer interrupts on the 8800's and 6000's secondaries; the 8300's attached processor waited for its console output) |
| 240 | FIXED | ours | Bug | `VAX/vax_mp.c` `mp_share` | Shared state was copied with its size rounded up to 8 bytes: a 4-byte variable's copy overwrote the next variable in memory (the 8300's KA1 ICCS was lost) |
| 241 | FIXED | ours | Bug | `VAX/vax_cpu.c`, `vax6000_ka.c`, `vax8800_*.c`, `vax820_ka.c` | SAVE/RESTORE of a running multiprocessor guest lost the secondaries: their registers, run state and per-CPU hardware state were not saved; a restored VMS V5.5 SMP bug-checked with CPUSANITY (MP=TURNS too) |
| 242 | OPEN | upstream | Bug | `scp.c` (SAVEDATA) | A SAVEDATA register is saved by sim_save as one value of 8 bits: only the first byte of the blob reaches the save file |
| 243 | DONE | not SIMH | Bug | VAX 8300/8800, VMS V4.7 multiprocessing (MP_8SS.EXE, MP_8NN.EXE) | STOP/CPU while the attached processor executes a process: "Improperly handled condition" in that process. VMS's stop code does not wait for the attached processor; the simulators now deliver interprocessor interrupts before the sender goes on (Ulli: option 2), so VMS wins the race as on the hardware: 0 errors in 18 runs |
| 244 | FIXED | ours | Bug | `VAX/vax_cpu.c`, `VAX/vax_mp.c` | MP=TURNS and MP=PROCESSES: a breakpoint hit by a secondary CPU stopped the run again at once on every CONTINUE (the secondary never got past it) |
| 245 | FIXED | ours | Bug | `VAX/vax6000_ka.c`, `vax6000_defs.h` | MP=PROCESSES: a VAX 6000 CPU's interrupt request word of IPL 15/16 was changed with plain read-modify-writes by several processes (IP IVINTR from another CPU, CPU 0's clock tick, the CPU itself): a request could be lost |
| 246 | FIXED | ours | Bug | `VAX/vax_mp.c` (`mp_ilock_take`) | MP=PROCESSES deadlock: a CPU process in an interlocked instruction that reads I/O space waits for the primary, which spins for the interlock and serves no mailbox |
| 247 | OPEN | ours | Limitation | `VAX/vax_mp.c` (timer units of a CPU process) | MP=PROCESSES: VMS counts more CPU time for a process on a secondary than its elapsed time (seen up to 132%): the secondary's interval timer ticks with its own instructions, the system clock with the primary |
| 248 | FIXED | ours | Bug | `VAX/vax_mp.c`, `vax_cpu.c`, the three models | MP=PROCESSES started a CPU process for every CPU of KA_NUM, also for CPUs the model lacks (a VAX 6220: five processes for one secondary); SHOW CPU MP listed them, and it and the messages used context numbers (VAX 8800: "CPU 1" for the guest's CPU 0); SET CPU MPSTART started a disabled KA1 |
| 249 | FIXED (patch 45) | Open SIMH | Bug | `sim_disk.c` `sim_disk_pdp11_bad_block` | The DEC standard 144 bad block table was written to 10 sectors of the last track only; the user's part of the table stayed zero, which means "block 0 is bad": VMS V1 DSC made RK07 and RM03 disks from which VMS V1.5 does not boot |
| 250 | OPEN | Open SIMH | Pitfall | `VAX/vax_vmb_exe.h` (built-in VMB), `vax750` BOOT TD | VMS V2.0 from the console TU58 of the VAX-11/750 halts at 80002BD3 with the built-in VMB: its TU58 boot driver is larger than the 4 pages V2.0's INIT maps. With V2.0's own VMB.EXE it boots |
| 251 | CLOSED | not SIMH | Pitfall | VMS V2.0 SYSGEN/STASYSGEN, `ACF$RK611` | VMS V2.0's autoconfiguration crashes (INVEXCEPTN) when RK07 unit 7 exists; `SET HK7 DISABLED` avoids it |
| 252 | OPEN | unsettled | Suspicious | VMS V1.5 shutdown, `vax780`, RP | The shutdown of VMS V1.5 from an RP06 or RM03 ends in a HALT at 80008257 without the bugcheck text that appears on an RK07 |
| 206 | FIXED | ours | Bug | `tools/rx50/f11dir.py` v2 (fixed in v3) | The Files-11 lister showed unused file headers as files with garbage names (`61M61M61M.61M`, `QVFQVFQVF.QVF` on the VAX 8800 console floppies), stopped with `struct.error` on BL-FH67K, read only the first 409600 bytes of an image and assumed the index file headers start at VBN 3 + bitmap size (wrong for cluster sizes > 1, so system disks showed nothing) |

## Details

### 1 — DONE — Bug: RB02 GET STATUS never reports the drive's status bits
- **Where:** `VAX/vax730_rb.c`, `rb_svc`, GET STATUS for an RB02:
  `rbmp = uptr->STAT | (uptr->flags & UNIT_ATT)? RB02DS_ATT: RB02DS_UNATT;`
- **Problem:** `?:` binds weaker than `|`, so this is `(STAT | ATT) ? RB02DS_ATT : RB02DS_UNATT`.
- **Effect:** volume check, spin error and write gate error never reach the host. A drive with no cartridge but a left-over error in `STAT` reports "locked on, heads out", as if a cartridge were loaded.
- **Probable intent:** `rbmp = uptr->STAT | ((uptr->flags & UNIT_ATT) ? RB02DS_ATT : RB02DS_UNATT);`
- **Caution:** VMS would then see volume check after ATTACH, which it may not see today. A fix needs a test.
- **Found:** 2026-11-04 (RB02 realism work). The realism changes leave the line untouched.
- **Fixed:** branch `rb730` (RB730 patch `opensimh_6_rb730_v1.patch`), commit 6d9c3aa (`rbmp = uptr->STAT | ((ATT) ? RB02DS_ATT : RB02DS_UNATT)`), 2026-11-04. Tested with the regression set `rbtest/rbtest.py` (VMS V3.5 on the 730 and the RL11 of the 750).

### 2 — DONE — Bug: RB READ HEADER returns no track or cylinder
- **Where:** `VAX/vax730_rb.c`, `rb_svc`, READ HEADER: `rbmp = (uptr->TRK & RBDA_TRACK) | GET_SECT (rbda);`
- **Problem:** a seek stores only the cylinder in `TRK` (`uptr->TRK = newc << RBDA_V_CYL`), so `TRK & RBDA_TRACK` is always 0 and the cylinder is masked out.
- **Effect:** the header always reads cylinder 0, track 0. Software that checks the header (diagnostics, some drivers) gets wrong data.
- **Found:** 2026-11-04.
- **Fixed:** branch `rb730` (RB730 patch `opensimh_6_rb730_v1.patch`), commit 6d9c3aa (seeks and transfers keep the head in `TRK`; READ HEADER returns cylinder, head and sector), 2026-11-04. Tested with the regression set `rbtest/rbtest.py` (VMS V3.5 on the 730 and the RL11 of the 750).

### 3 — DONE — Suspicious: RB drive ready without a cartridge
- **Where:** `VAX/vax730_rb.c`, `rb_rd32` and `rb_wr32`, RBCS.
- **Problem:** DRDY depends only on "unit busy" (`sim_is_active`) and `UNIT_DIS`, so a drive with no cartridge reports ready. Commands then fail with a spin error.
- **Effect:** probably harmless (VMS copes with it), but not what the hardware does.
- **Note:** in the realism mode, an RB02 whose cartridge is attached but not up to speed now reports DRDY off (Claude's code). The case of no cartridge at all is unchanged.
- **Found:** 2026-11-04.
- **Fixed:** branch `rb730` (RB730 patch `opensimh_6_rb730_v1.patch`), commit 6d9c3aa (no drive ready without a cartridge), 2026-11-04. Tested with the regression set `rbtest/rbtest.py` (VMS V3.5 on the 730 and the RL11 of the 750).

### 4 — DONE — Bug (confirmed 2026-11-04): RB image layout is not DEC logical block order
- **Where:** `VAX/vax730_rb.c`, `GET_DA`: `track * cylinders * sectors * words + cylinder * sectors * words + sector * words`. The file holds all of surface 0, then all of surface 1 (head-major).
- **The RL11** (`pdp11_rl.c`) stores `(cylinder * 2 + head) * 40 + sector`, which is cylinder-major.
- **Verified with VMS V3.5:**
  1. VAX-11/730, RB02 volume RB02T: `DUMP/HEADER` puts the contiguous file X.TMP at LBN 63..158. Virtual block 21 = LBN 83 = 256-byte sectors 166/167.
     - Cylinder-major decomposition (DEC's usual order): cylinder 2, head 0, sector 6.
     - The bytes of that block (from `DUMP/BLOCK`) are at sector 86 of the image file = `0*512*40 + 2*40 + 6`. So VMS's DQDRIVER maps logical blocks cylinder-major, exactly like an RL11 driver.
     - With a head-major LBN mapping in DQDRIVER, the block would be at sector 166. It is not.
  2. VAX-11/750, RL11, VMS V3.5 (DLDRIVER):
     - the same RB02 image converted to the RL layout (`tools/rl02_rb02_convert.py rb2rl`) mounts as RB02T; DIRECTORY lists all files; virtual block 21 of X.TMP dumps byte for byte the same as on the 730;
     - the unconverted image fails: `%MOUNT-W-IDXHDRBAD`, `%MOUNT-F-FILESTRUCT`.
- **Conclusion:**
  - DEC's drivers for both controllers put a logical block on the same cylinder, head and sector, so real RL02/RB02 cartridges are interchangeable.
  - SIMH's RL11 layout is DEC logical block order (a binary copy of a cartridge read in LBN order). The RB730 layout is not.
  - This matches Ulli's experience that SIMH RL02 images can be written to a real RL02.
- **Also affects the RB80:** its image is head-major as well, so it is not in LBN order. Host tools that read an image in LBN order (ODS-2 readers, SIMH's own file-system detection at ATTACH) cannot read RB images.
- **Workaround:** `tools/rl02_rb02_convert.py {rl2rb|rb2rl}` converts RL02 images between the two layouts; a round trip is identical.
- **Decision (Ulli):** fix the layout, keep old images usable with a temporary `SET RBn LAYOUT=OLD`, and provide the converter. The older `GET_DA` in the comment was also wrong (`*` instead of `+`).
- **Found:** 2026-11-04. **Confirmed:** 2026-11-04 (layout tests l1/l2).
- **Fixed:** branch `rb730` (RB730 patch `opensimh_6_rb730_v1.patch`), commit cfddc9c (standard layout; `SET RBn LAYOUT=OLD` for old images; converter `tools/rb730_layout_convert.py` for the RB02 and RB80, which replaces `rl02_rb02_convert.py`), 2026-11-04. Tested with the regression set `rbtest/rbtest.py` (VMS V3.5 on the 730 and the RL11 of the 750).

### 5 — DONE — Suspicious: no RB cylinder range check
- **Where:** `VAX/vax730_rb.c`, `rb_svc`, seek and transfer.
- **Problem:** cylinders above 511 (RB02) or 558 (RB80) are accepted; `RBDA_M_CYL` is 0xFFFF.
- **Effect:** reads past the end of the file return zeros; writes extend the image file.
- **Found:** 2026-11-04.
- **Fixed:** branch `rb730` (RB730 patch `opensimh_6_rb730_v1.patch`), commit 2bd1b66 (a seek stops at the last cylinder; a track beyond the last head gives a header error), 2026-11-04. Tested with the regression set `rbtest/rbtest.py` (VMS V3.5 on the 730 and the RL11 of the 750).

### 6 — DONE — Suspicious: RB seek with disk address 0xFFFFFFFF
- **Where:** `VAX/vax730_rb.c`, `rb_svc`, SEEK: `if ((uint32)rbda == 0xFFFFFFFF) swait = rb_swait;`
- **Problem:** the heads don't move and the case is not documented. It may be a recalibrate or drive-select-only seek.
- **Effect:** in the realism mode this seek keeps the old timing and plays no sound.
- **Found:** 2026-11-04.
- **Observed 2026-11-04:** VMS V3.5 (DQDRIVER) issues this seek during error recovery, right after GET STATUS following a failed transfer; the heads stay where they are, and VMS then repeats the transfer. Kept as is.
- **Closed (2026-12-20):** documented in `rb_svc` (no head motion; VMS error recovery uses it), kept as is.

### 7 — DONE — Limitation: RB730 does not use SIMH's disk library
- **Where:** `VAX/vax730_rb.c` uses `attach_unit` and `sim_fseek`/`sim_fread`/`sim_fwrite` directly.
- **Effect:**
  - no VHD for any RB unit (RB80 or RB02): a VHD file would be misread;
  - no `SET RBn FORMAT`, no autosize, no SIMH metadata footer, no sim_disk debug;
  - the device is not `DEV_DISK` (see case 8).
- Ulli cannot create a VHD RB80 image for this reason and uses flat files.
- **Found:** 2026-11-04.
- **Fixed:** branch `rb730` (RB730 patch `opensimh_6_rb730_v1.patch`), commit 13006f4 (sim_disk: SIMH/VHD/RAW, FORMAT, autosize RB02/RB80, metadata, DISK debug, bad block table on new images, file system detection, DEV_DISK), 2026-11-04. Tested with the regression set `rbtest/rbtest.py` (VMS V3.5 on the 730 and the RL11 of the 750).

### 8 — DONE — Bug: SET SOUND ENABLED allowed while an RB drive is attached
- **Where:** `sim_sound.c`, `snd_attached_storage_unit`, which only looked at `DEV_DISK`/`DEV_TAPE` devices. The RB device is neither (case 7).
- **Fix:** new `sim_sound_register_storage (DEVICE *)`; `rb_reset` registers the RB device.
- **In:** the next sound patch (after v8). This was Claude's own code, so it was fixed directly.
- **Found and fixed:** 2026-11-04.
- **Superseded 2026-11-04:** with the RB730 on sim_disk (case 7) the device is `DEV_DISK`, so the SET SOUND check covers it without the registration. `sim_sound_register_storage` was removed again (sound patch v10).
- **2026-11-12:** `sim_sound_register_storage` is back (sound patch v33) for the VAX 8600 console RL02, which does not use sim_disk and so is not `DEV_DISK`.

### 9 — FIXED — Bug: MSCP Compare stores a wrong bus address after a memory error
- **Where:** `PDP11/pdp11_rq.c`, `rq_svc`, Compare branch, non-existent memory:
  `PUTP32 (pkt, RW_WBCL, bc - i); PUTP32 (pkt, RW_WBAL, bc - i); /* adj ba */`
- **Problem:** the buffer address is set to the byte count.
- **Probable intent:** `ba + i`, as in the read and write branches.
- **Effect:** wrong address in the end packet or error log; only after a memory error during Compare.
- **Found:** 2026-11-04.
- **Fixed:** 2026-11-16, integration commit "RQ: compare host data reports the right bad host address" (`ba + i`), during the KDB50 work (cases 71 and 72), as fixing in code being worked on is fine (Ulli).
- **Fixed (2026-12-20):** the heading still said OPEN; the summary already said FIXED (integration commit of 2026-11-16, `ba + i`, present in the vax8800 branch).

### 10 — FIXED — Suspicious: MSCP AVAILABLE with spin-down bypasses rq_detach
- **Where:** `PDP11/pdp11_rq.c`, `rq_avl`, `sim_disk_unload (uptr)` for removable media. `sim_disk_unload` calls `sim_disk_detach` directly.
- **Problem:** `rq_detach` is not called, so `UNIT_ATP` is not cleared and the spindle state is not reset.
- **Effect:** the realism mode avoids this path for the RA60, but it still applies in normal mode and to the other removable types (RX50, RX33, CD-ROM).
- **Found:** 2026-11-04.
- **Fixed (2026-12-20):** commit 744572ba, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): an AVAILABLE with spin-down that unloads a removable medium ends like DETACH (attention pending cleared, realism state reset).

### 11 — OPEN — Suspicious: format lost after an MSCP unload (not verified)
- **Observed:** an RA60 container created by ATTACH (SIMH format), then unloaded by VMS `DISMOUNT/UNLOAD` in normal mode (case 10's path), was shown as "RAW format" at the next ATTACH.
- **Possible cause:** `sim_disk_unload` sets `media_removed` and detaches, and the SIMH metadata footer may not be written.
- **Effect:** to be checked; the data seemed intact.
- **Found:** 2026-11-04 (test t1/t0, RA60 under VMS 3.5).
- **2026-12-20 (fix attempt):** not reproduced with the current code (DETACH writes the VHD footer); a VMS reproduction is needed.

### 12 — DONE — Suspicious: MSCP LBN plausibility check commented out
- **Where:** `PDP11/pdp11_rq.c`, `rq_rw_valid`:
  `// if (lbn & 0xF0000000) return (ST_CMD | I_LBN);`
- **Effect:** probably none, because the range checks that follow catch large LBNs. Worth a look.
- **Found:** 2026-11-04.
- **Closed (2026-12-20):** no code change: the range checks that follow cover large LBNs; a comment says so (commit 744572ba).

### 13 — FIXED — Minor: HELP RQ names the wrong controller type
- **Where:** `PDP11/pdp11_rq.c`, `rq_help`: `"UDA50A MSCP Disk Controller (%s)"`, fixed text.
- **Effect:** wrong title for RQDX3, KDA50, KLESI and the other types; `rq_description` uses the real type.
- **Found:** 2026-11-04.
- **Fixed (2026-12-20):** commit 744572ba, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): HELP RQ names the controller type (rq_description).

### 14 — DONE — Minor: open TBD in the RL11 seek
- **Where:** `PDP11/pdp11_rl.c`, seek: `/* TBD: if a head switch, sector should be RL_NUMSC/2? */`
- **Effect:** none known.
- **Found:** 2026-11-04.
- **Closed (2026-12-20):** the TBD resolved in a comment: a head switch keeps the angular position (commit 744572ba).

### 15 — DONE — Bug: SHOW RLn SPINDLE printed no line end
- **Where:** `PDP11/pdp11_rl.c`, `rl_show_spindle`, an `MTAB_NMO` entry (SCP adds no line end for those).
- **Effect:** "no cartridgesim>".
- **Fix:** the routine ends the line itself. Patch v8.
- **Found:** 2026-11-03. **Fixed:** 2026-11-04.

### 16 — DONE — Bug: throttle measured with a stale start time
- **Where:** `sim_timer.c`, `sim_throt_svc`, INIT state.
- **Problem:** with `THROT_DELAY 0`, the first measurement used a start time from before the delay.
- **Effect:** wrong throttle rate at the start, and the warning "Host CPU could be too slow".
- **Fix:** take a fresh start reading and measure (state TIME). Patch v3 (sound project; the realism mode sets `THROT_DELAY 0`).
- **Found and fixed:** 2026-11-02.

### 17 — OPEN — Suspicious: sim_activate_after during a throttled boot
- **Where:** `sim_timer.c`, `sim_activate_after` (timer calibration).
- **Problem:** while the throttle and the timer calibration settle (boot), an event scheduled with `sim_activate_after` can be tied to a much later timer tick than asked.
- **Effect:** in the sound project, realistic device times are converted to instructions by the devices themselves (`sim_sound_activate_us`), so the sound devices avoid it. Other devices may still see long delays.
- **Found:** 2026-11-02 (VMS mount verification on the RK07).
- **2026-12-20 (fix attempt):** not worked on: a timing investigation with long runs.

### 18 — DONE — Bug: RC25/RCF25 geometry does not match the capacity
- **Where:** `PDP11/pdp11_rq.c`, `RC25_SECT 50`, `RC25_SURF 8`, `RC25_CYL 1260` (the same for RCF25). These are reported to the host in GET UNIT STATUS (track, group, cylinder sizes).
- **Problem:** 50 × 8 × 1260 = 504,000 blocks, while `RC25_LBN` is 50,902. The comment table in the same file, and the Computer History Wiki, give 31 sectors × 2 surfaces × 821 cylinders = 50,902, matching the LBN count. The define's own comment says `/* ? 50*8*1260 ? */`.
- **Effect:** wrong geometry in GET UNIT STATUS, which the host may use for layout or bad block handling. The realism timing for the RC25 (next step) uses the real geometry.
- **Found:** 2026-11-04 (RC25 realism preparation).
- **Confirmed 2026-11-06** by the RC25 Disk Subsystem User Guide (EK-ORC25-UG-002): 26,061,824 bytes per platter = 50,902 blocks of 512 bytes; spiral read 50 s per platter = 1642 tracks (821 × 2) × 31 ms. (The guide writes "50,902 1Kb blocks" for both platters together; that is a slip, it is 50,902 blocks of 512 bytes per platter.) The RC25 realism timing (sound patch v12) uses 31 × 2 × 821; the geometry reported to the host is still unchanged.

- **Fixed:** 2026-11-07, decided by Ulli: `RC25_SECT`/`RCF25_SECT` 31, `_SURF` 2, `_CYL` 821 (sound patch v13; both modes, since it describes the drive). VMS V3.5 `F$GETDVI` on the RCF25: before 50/8/128 sectors/tracks/cylinders, now 31/2/821 (MAXBLOCK 50902 both times); the VMS tests N1 and R1 still pass.

### 19 — DONE — Suspicious: RB02 without a cartridge reports a parity or controller error
- **Where:** `VAX/vax730_rb.c`, `rb_svc`, not attached: `rb_set_done (RBCS_ERR | RBCS_INCMP)`; drive ready stays on (case 3).
- **Observed:** with the drive stopped but treated like this, VMS 3.5 reported `%MOUNT-F-CTRLERR, fatal controller error` for MOUNT, and `-SYSTEM-F-PARITY` for a COPY from a mounted volume, without starting mount verification.
- **What made VMS see "medium offline" in the realism mode:** drive ready off plus drive error (`RBCS_DRE`), as the RL11 does. For a stopped RB02 with a cartridge, MOUNT then asks the operator, and a mounted volume goes into mount verification.
- **Effect:** the case without a cartridge at all is unchanged and presumably still gives the controller or parity error.
- **Found:** 2026-11-04 (RB02 realism tests).
- **Fixed:** branch `rb730` (RB730 patch `opensimh_6_rb730_v1.patch`), commit 6d9c3aa (drive error; VMS now reports %MOUNT-F-MEDOFL, or asks the operator), 2026-11-04. Tested with the regression set `rbtest/rbtest.py` (VMS V3.5 on the 730 and the RL11 of the 750).

### 20 — DONE — Bug: RB80 with 32 sectors per track, VMS uses 31
- **Where:** `VAX/vax730_rb.c`, `RB80_NUMSC 32` (`RB80_SIZE` = 559 × 14 × 32 sectors).
- **Observed with VMS V3.5:**
  - every RB80 transfer in the command trace starts at sectors 0–30, and none touches sector 31;
  - INITIALIZE gave "Max. files allowed 60651" = 242,606 / 4, and 242,606 = 559 × 14 × 31. That is the RM80's capacity, and the R80 is the same drive.
- **Effect:** each track of the image has an unused 512-byte gap, so even in the standard layout the RB80 image is not in logical block order. SIMH's file-system detection does not find the ODS-2 volume, and the image differs from an RM80 image.
- **Proposal (accepted by Ulli):**
  - standard layout with 31 sectors per track (124,214,272 bytes), in logical block order like an RM80 image;
  - the converter drops sector 31 of each track;
  - LAYOUT=OLD keeps 32 sectors.
- **Found:** 2026-11-04 (RB730 step 2 tests).
- **Fixed:** branch `rb730` (RB730 patch `opensimh_6_rb730_v1.patch`), commit c2304ad, 2026-11-04. With the 31-sector standard layout SIMH now finds the ODS-2 volume ("Sectors In Volume: 242606"); `tools/rb730_layout_convert.py` v2 drops the unused sector 31 (it was zero on Ulli's image). Regression set passed with the flat, the VHD and the old-layout image.

### 21 — DONE — Bug: a finishing seek executes the current command of another drive
- **Where:** `VAX/vax730_rb.c`, `rb_svc`. The second activation of a seek ("seek done") first decodes the *current* controller registers (`rbcs` function, `rbda`, `GET_DRIVE (rbcs)`) and only then looks at the unit's seek-in-progress flag (`SIP`). It also sets DONE for the controller.
- **Problem:** VMS overlaps seeks on different drives. If VMS has meanwhile started a transfer on another drive, the seek completion of the first drive runs that transfer with the first drive's unit.
- **Seen:** 3 times in the RB realism test (seek times of 15–100 ms): "Invalid cylinder" with an RB80 address on the RB02, then VMS retries. In normal mode the window is small (300+ instructions), but it exists.
- **Effect:** wrong-drive errors and retries, error log entries; in the worst case a transfer on the wrong drive.
- **Proposal (accepted by Ulli):** when a seek finishes, only set the drive's attention bit (drive = unit number), and request an interrupt only if the controller is idle. Leave the current command alone.
- **Found:** 2026-11-04 (analysis of the RB realism trace testRB/r1.dbg).
- **First attempt (failed):** only raising the attention bit broke the RB02. VMS writes the next command for a drive while it is still seeking, and the controller holds it until the seek is done, which the old code did by accident. INITIALIZE then timed out or gave a parity error.
- **Fixed:** branch `rb730` (RB730 patch `opensimh_6_rb730_v1.patch`), commit c2304ad, 2026-11-04. A finishing seek raises its own drive's attention. It executes the current command only if that command is for the same drive, and signals done only if the controller is idle.
- **Tested:** regression set passed; in the RB realism test (sound branch rebased on the fix) the "Invalid cylinder" errors went from 3 to 0.

### 22 — OPEN — Suspicious: console self-test error after a failed VMB boot (not the RQ)
- **Where:** MicroVAX 3900 (KA655) console with an MSCP controller (`PDP11/pdp11_rq.c`).
- **Observed:** a VMB boot fails (`?4D DEVOFFLINE`), the controller stays initialized. Then a unit becomes available (ATTACH, or SET RQn ONLINE of an RA60/RC25), and BOOT CPU runs the self-test again: `?53 2 05 FF 00 0000` (also test 07 or 0A seen). The next VMB boot works.
- **Seen with:** the RA60 in normal mode with ATTACH (no RUN/STOP button, no sound: test `tests/rc25/c9b.ini`), so the code path is the one of plain Open SIMH; with SET RQ0 ONLINE (`c9.ini`) the same.
- **Possible cause:** the "available" attention message of the unit (UNIT_ATP, sent by `rq_tmrsvc` while the controller is up) is posted and interrupts while the console self-test runs. Not proven.
- **Also:** SET DEBUG output during the self-test causes `?53` errors by itself (timing); the RC25 tests switch debugging on after the self-test.
- **Found:** 2026-11-06 (RC25 tests).

- **Narrowed down 2026-11-07 (tests e1–e3, `tests/rc25/README.txt`):**
  - Reproduced with **plain Open SIMH 87eb7d5** (no patches) and **nothing attached**: BOOT DUA0 fails (`?4D DEVOFFLINE`), BOOT CPU → `?53 2 07`. So it has nothing to do with the RQ, ATTACH, the RUN/STOP button or the sound work.
  - The "available" attention theory is wrong: `rq_reset` clears UNIT_ATP on every unit.
  - The failing test number changes from run to run (05, 07, 0A), and the error also came on a *first* self-test when the host was busy (a build running at the same time) or with SET DEBUG output: it looks timing dependent, e.g. the KA655 self-test measuring the clock or SSC timers against SIMH's calibrated timer after the long VMB wait. `sysd_reset` does reset the SSC timers; the memory controller registers are only reset at power-up. Not proven.
  - Proposal: a separate investigation of the KA655 self-test timing (sim_timer calibration after BOOT CPU), outside the sound work. The console continues after the error and the next boot works.
- **2026-12-20 (fix attempt):** not worked on: a timing investigation with long runs.
- **2026-12-21 (shared SSC, VAX 6000 phase 1):** in this workspace (2 host CPUs, nothing else running) the error comes on the **first** self-test after start-up too, always as `?53 2 0A FF 00 0000` with r1 = 2014 0110 (SSC timer 1's control/status register): plain `integration` (2b16653) passed 14 of 21 runs, the build with the shared SSC (`VAX/vax_ssc.c`) 11 of 19, alternating runs of `BOOT` to `>>>` (`tests/ssc_shared/rom.ini`). The same failure on both builds, at the same rate within the spread: the refactoring does not cause it. VMS V5.5 boots after it ("Normal operation not possible", then `BOOT DUA0` works). Still not investigated.
### 23 — DONE — Bug: more than 32 spindles failed silently
- **Where:** `sim_sound.c`, `sim_spindle_init`: at most 32 spindles (`SND_MAX_SPINDLES`); for the next one `sp->uptr` stayed NULL without a message.
- **Effect:** such a drive's spindle state is always "stopped": an RA60 or RC25 would report offline even in the normal mode. A PDP-11 uses 20 at reset (HK 8, RL 4, RP 8), each RQ unit with a RUN/STOP button one more.
- **Fix (Claude's own code):** limit 64 and a message naming the unit; the RQ treats a drive without a spindle slot as one without realism (ready when attached). HK, RL, RP and RB set up their spindles at reset and stay below the limit. Sound patch v12.
- **Found and fixed:** 2026-11-06.

- **Final fix 2026-11-07 (decided by Ulli: "limits are given by the controller"):** spindles are registered in chunks of 32, each chunk with its own internal timer device (INT-SPINDLE, INT-SPINDLE2, ...), so a timer unit never moves while it is on the event queue; the timer finds its spindle through `up7`. Tested with 120 spindles on the PDP-11 (HK 8, RL 4, RP 8, 100 RA60 on RQ and RQB): the last one spins up. Sound patch v13.
### 24 — DONE (realism mode) — Minor: RC25 on any MSCP controller type
- **Where:** `PDP11/pdp11_rq.c`. The header (29-Jan-11, HUH) says the KLESI controller and port types are "not yet implemented"; `SET RQ KLESI` only sets the name and type.
- **Effect:** RC25/RCF25 units can be set on an RQDX3, UDA50, etc.; a real RC25 only works with its KLESI adapter. The KLESI specifics in Appendix A of the RC25 User Guide (command limit 14, vector 154, controller timeout 15 s, no NV bit in step 1, ...) are not simulated. VMS does not seem to care; untested.
- **Found:** 2026-11-06 (RC25 realism work).

- **Fixed for the realism mode 2026-11-07 (decided by Ulli: SET SOUND ENABLED means "as realistic as possible"; normal mode unchanged):**
  - RC25 drives only on a KLESI, which only connects RC25 drives, at most 4 units; RC25 pairs at even/odd units with even/odd unit numbers. SET SOUND ENABLED refuses other configurations; while sound is enabled SET RQ <ctype>, SET RQn <type>, SET RQn UNIT=, DRIVES= and ATTACH keep to the rules (details in the handover).
  - KLESI: controller timeout 15 s (SET CONTROLLER CHARACTERISTICS), ABORT only of queued commands.
  - Already as the RC25 before (no change needed): step 1 without NV, with DI and (Q-bus) QB; 15 command credits (= 14 + 1 immediate); DETERMINE ACCESS PATHS, COMPARE CONTROLLER DATA and FLUSH are NOPs; CSR 172150.
  - Not simulated (no effect in SIMH): error log format and limits, multi-host, the burst field, host bus error handling.
  - Sound patch v13.
### 25 — DONE — Suspicious: RC25 cartridge unloaded while its fixed platter runs (normal mode)
- **Where:** `PDP11/pdp11_rq.c`, `rq_avl`: AVAILABLE with spin-down on a removable unit calls `sim_disk_unload` (detach). The RC25 is a removable type (`RQDF_RMV`), the RCF25 is not.
- **Observed (VMS V3.5 on the VAX-11/730, test N1):** with the system disk on the fixed platter DUA1, `DISMOUNT/UNLOAD DUA0:` (and plain `DISMOUNT`, which unloads by default) detaches the cartridge image while DUA1 keeps working.
- **Real drive:** the cartridge can only be ejected with the spindle stopped, and that would stop the fixed platter too; with the system disk on it, the drive would rather stay running (see the realism mode).
- **Realism mode (Claude's code):** sound patch v12 spun the drive down only if the other unit was not online (nothing stopped here); since sound patch v13 (decided by Ulli 2026-11-07) the whole drive stops as on the real one, the system disk DUA1 goes into mount verification until SET RQ0 ONLINE, and the cartridge stays attached (test R1 v3).
- **Effect:** none harmful; the old normal-mode behavior (an RC25 is unloaded like an RX50) is kept on purpose.
- **Found:** 2026-11-06 (RC25 VMS tests).
- **Closed (2026-12-20):** kept on purpose (Ulli, 2026-11-07).

### 26 — FIXED — Suspicious: unit numbers held by disabled units
- **Where:** `PDP11/pdp11_rq.c`, `rq_set_plug`: the uniqueness check looks at all units of the controller, including the disabled ones (units 4–253). On the VAX their unit numbers equal their index, so `SET RQ0 UNIT=8` is refused with "Unit Plug 8 Already In Use on RQ8" although RQ8 is disabled.
- **Effect:** small unit numbers above 3 cannot be used on the VAX without first renumbering the disabled unit that holds them (on the PDP-11 the disabled units have numbers from 4 × 4 on, so it is less visible). For an RC25 drive numbered 8/9 (realism mode) the same applies; Ulli: hardly anyone would want that.
- **Found:** 2026-11-07 (RC25 realism rules, test c10).
- **Fixed (2026-12-20):** commit 744572ba, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): SET RQn UNIT=p takes a number held only by a disabled unit; that unit gets the old number (message "disabled RQn takes unit plug p").

### 27 — DONE — Bug: fixed tables of unit loops and run hooks
- **Where:** `sim_sound.c`, `SND_MAX_UNITLOOPS` 64 and `SND_MAX_RUNHOOKS` 8 (Claude's own code).
- **Problem:** every spindle registers a unit loop when it loads its sounds; beyond 64 the loop was silently not registered, so `SET SOUND POWER=ON` (or RUN/BOOT after a power off) did not bring its running sound back. The same pattern as case 23. The run hooks (one per device type) were far below 8, but fixed as well.
- **Fix:** both registries are arrays of pointers that grow as needed (nothing in use moves). Sound patch v14.
- **Found and fixed:** 2026-11-07 (default sounds work, while checking for more fixed limits after case 23).

### 28 — DONE — Bug: pdp11_dmc.c missing from the Visual Studio .vcxproj files
- **Where:** `Visual Studio Projects/MicroVAX2.vcxproj`, `VAX.vcxproj` and their `.vcxproj.filters` (Claude's own change in the DMV11 patch).
- **Problem:** the DMV11 patch (up to v10) added `pdp11_dmc.c` to `MicroVAX2.vcproj` and `VAX.vcproj` (Visual Studio 2008 format) only. Visual Studio 2010 and later use the `.vcxproj` files, which lacked it, while `vax630_syslist.c` and `vax_syslist.c` reference `dmv_dev`.
- **Effect:** a Visual Studio build of the MicroVAX II and MicroVAX 3900 simulators fails to link (unresolved `dmv_dev`). makefile and CMake builds were fine. Not tested on Windows (no Windows host here).
- **Fix:** `pdp11_dmc.c` in the `.vcxproj` and `.filters` of MicroVAX2 and VAX (and MicroVAX1 with the new DMV11). DMV11 patch v11.
- **Found and fixed:** 2026-11-07 (adding the DMV11 to the MicroVAX I).

### 29 — FIXED — Suspicious: the TS Initialize command rewinds the tape
- **Where:** `PDP11/pdp11_ts.c`, `ts_svc`, case `FNC_INIT`: it rewinds the tape (`sim_tape_rewind`, MOT set) and then sends the end packet like Get Status.
- **Manuals:** TS11 Technical Manual EK-OTS11-TM-003, 5.2.2.8: "The drive initialize command is a no-op. It results in a message update, just like a get status, if there are no microdiagnostic or runaway errors. However, if errors are displayed, the command does the same thing as a write to the TSSR." TSV05 User's Guide EK-TSV05-UG-003, 5.3.4.9: the same. A write to the TSSR (subsystem initialize) does rewind ("auto-load sequence and positions the tape at BOT", if on-line).
- **Effect:** a driver that issues the Initialize command loses its tape position. Not changed: in the realism mode the rewind takes its real time (as SIMH's semantics stand).
- **Found:** 2026-11-07 (TS11 sound work).
- **Fixed (2026-12-20):** commit 744572ba, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): Drive Initialize is a status update without rewind (TS11 Technical Manual).

### 30 — FIXED — Suspicious: Write Data Retry mode
- **Where:** `PDP11/pdp11_ts.c`, `ts_svc`, case `FNC_WRIT` (mode 1 = "rewrite": space reverse, write) and `fnc_mod[5] = 2` (modes 0 and 1 allowed).
- **Manuals:** Write command modes 0000 = write data, 0010 = write data retry (space reverse, erase, write data) in both manuals (TS11 table 5-10 and figure 5-11, TSV05 table 5-2 and the mode table). Write Tape Mark Retry is mode 0010 in SIMH and the manuals alike.
- **Effect:** a driver's write retry (mode 2) gets an illegal command (ILC) termination; mode 1 is accepted though undefined. Drivers retry only after errors, which SIMH never produces, so this is hardly ever seen.
- **Found:** 2026-11-07.
- **Fixed (2026-12-20):** commit 744572ba, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): Write Data Retry is mode 2 (space reverse, then write), mode 1 illegal.

### 31 — FIXED — Suspicious: Control mode 4 (rewind) on the TS11
- **Where:** `PDP11/pdp11_ts.c`, `ts_svc`, case `FNC_CTL` mode 4 (and `fnc_mod[012] = 5`).
- **Manuals:** the TS11 manual lists Control modes 0 (message buffer release), 1 (rewind and unload) and 2 (clean) only. The TSV05 manual adds mode 4, "rewind with immediate interrupt" (marked "extended function, not part of the TS11/TS04 repertoire"): the end packet comes at the start of the rewind, a following motion command waits for BOT.
- **Effect:** the Unibus TS11 accepts a TSV05-only function. Not changed; in the realism mode mode 4 behaves as the TSV05 function on both buses (ends at once, the tape rewinds, a following motion command waits for BOT).
- **Found:** 2026-11-07.
- **Fixed (2026-12-20):** commit 744572ba, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): Control mode 4 only on the TSV05 (illegal command on the Unibus TS11).

### 32 — FIXED — Suspicious: Rewind and Unload bypasses ts_detach
- **Where:** `PDP11/pdp11_ts.c`, `ts_svc`, case `FNC_CTL` mode 1: `sim_tape_detach (uptr)` instead of `ts_detach`.
- **Effect:** in the normal mode the drive goes off-line without the attention message that `ts_detach` sends (when attention interrupts are enabled); the same pattern as case 10 on the RQ. In the realism mode the command no longer detaches (the tape rewinds and unloads, the transport goes off-line with an attention message).
- **Found:** 2026-11-07.
- **Fixed (2026-12-20):** commit 744572ba, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): Rewind and Unload ends the command, then detaches through ts_detach (attention message).

### 33 — FIXED — Minor: ts_description says "TSV11/TSV05"
- **Where:** `PDP11/pdp11_ts.c`, `ts_description`: the Qbus text is "TSV11/TSV05 magnetic tape controller". There is no TSV11; the Qbus subsystem is the TSV05 (M7196 controller, TS05 transport).
- **Found:** 2026-11-07.
- **Fixed (2026-12-20):** commit 744572ba, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): description "TSV05 magnetic tape controller" on the Qbus.

### 34 — FIXED — Minor: HELP TS mentions options the device does not have
- **Where:** `PDP11/pdp11_ts.c`, `ts_help`: "The type options can be used only when a unit is not attached to a file.  The bad block option can be used only when a unit is attached to a file." The TS device has neither (text from a disk driver).
- **Found:** 2026-11-07.
- **Fixed (2026-12-20):** commit 744572ba, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): HELP TS without the disk options.

### 35 — FIXED — Suspicious: SET of unit modifiers on a single-unit device
- **Where:** `scp.c`, `set_cmd`: a device-level SET (`SET TS LOCKED`) refuses an extended modifier that has only `MTAB_VUN` (`((lvl & mptr->mask) & ~MTAB_XTD) == 0` → "Invalid argument"), while the help listing (`fprint_set_help_ex`) prints such modifiers as `set TS LOCKED` for single-unit devices. `SET TS0 LOCKED` works.
- **Effect:** the documented command fails for TS LOCKED, WRITEENABLED, FORMAT, CAPACITY (and the same pattern on other single-unit devices). The new TS panel modifiers (LOAD, ONLINE, OFFLINE, REWIND, UNLOAD, REEL, TRANSPORT) have `MTAB_VDV` as well, so `SET TS ONLINE` works.
- **Found:** 2026-11-07 (TS11 sound work, first panel test).
- **Fixed (2026-12-20):** commit a59e1f23, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): SET <dev> of a unit-only modifier on a one-unit device applies it to unit 0 (SET TS LOCKED works).

### 36 — FIXED — Minor: TS debug output names the registers the wrong way round
- **Where:** `PDP11/pdp11_ts.c`, `ts_rd` and `ts_wr`: `((PA >> 1) & 01) ? "TSBA" : "TSSR"` (and `"TSDB" : "TSSR"`), while the code below decodes PA<1> = 0 as TSBA/TSDB and PA<1> = 1 as TSSR.
- **Effect:** `SET TS DEBUG=REG` shows a write of the command pointer (TSDB, base address) as "TSSR" and a read of TSSR as "TSBA"; misleading when tracing a driver. Behaviour is not affected.
- **Found:** 2026-11-07 (TS realism debugging under VMS V4.7).
- **Fixed (2026-12-20):** commit 744572ba, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): debug register names TSSR/TSBA and TSSR/TSDB.

### 37 — FIXED IN PATCH 5 (sim_sound) — Pitfall: sim_activate from an asynchronous I/O completion callback is ignored
- **Where:** `scp.c` / `sim_defs.h`, the AIO migration (`AIO_UPDATE_QUEUE`): for a completed asynchronous `sim_tape`/`sim_disk` operation SCP first activates the unit (`a_activate_call`, usually with delay 0) and only then calls the device's completion callback (e.g. `tq_io_complete`). A plain `sim_activate` inside the callback finds the unit already queued and does nothing.
- **Effect:** a device cannot replace the completion delay from its callback with `sim_activate`; the bottom half runs at once. In the sound realism mode of the TK50 every tape command ended immediately (rewinds took no time, the guest did not wait for the tape), while the transport model's clock ran ahead.
- **Fix (patch 5):** `sim_sound_activate_us` uses `sim_activate_abs`, which replaces an existing activation. The other callers (RL, RP, RQ, HK, RB) call it in their service or command-start paths, where the unit is not queued, so nothing changes for them. Plain SIMH is not affected (its devices do not reschedule from the callback); worth knowing for any future device that does.
- **Found:** 2026-11-08 (TK50 realism mode under VMS V4.7, with `SET TQ DEBUG=TRACE`).

### 38 — FIXED IN PATCH 5 — Bug: a TQ position beyond the recorded data stops the simulator
- **Where:** `PDP11/pdp11_tq.c`, `tq_svc`, OP_POS bottom half: every `sim_tape_position` status other than OK, TMK, BOT and LEOT goes to `tq_mot_err`, which returns `SCPE_IOERR`. `MTSE_EOM` (spacing ran off the last record) is one of them.
- **Effect:** "%SIM-ERROR: Unexpected internal error while processing event for TQ0 which returned 66 - I/O error"; the simulator stops. Seen by Ulli on the MicroVAX II (VMS V4.7): MOUNT/OVERRIDE=IDENTIFICATION, then DIRECTORY of a TK50 whose BACKUP had been interrupted with Ctrl/Y (no closing tape marks: DIRECTORY skips 2 files and runs beyond the data). Plain Open SIMH 87eb7d5 has the same code; the normal mode fails the same way.
- **Fix (patch 5):** MTSE_EOM ends the command normally with the mapped status (ST_DAT, serious exception, position lost), as a read there does. 2026-11-09: widened to MTSE_INVRL and MTSE_FMT (spacing into the remains of an older, longer recording behind the data, which SIMH does not erase; Ulli's `test-interrupt.tap`); only MTSE_IOERR and MTSE_RECE (as in the read path) still go to `tq_mot_err`. VMS then reports `-SYSTEM-F-TAPEPOSLOST, magnetic tape position lost` and lists the save set; the simulator keeps running.
- **Found:** 2026-11-08 (Ulli, TK50 tests).

### 39 — FIXED IN PATCH 5 — Bug: sim_tape position 2 GB off after an invalid record length
- **Where:** `sim_tape.c`, forward record read, SIMH format: the position is advanced by the masked, padded record length (`MTR_L`, without the error flag bit 31); on a mismatch of the trailing length (MTSE_INVRL) it was set back by the unmasked marker value without the padding (`pos -= 4 + *bc + 4`).
- **Effect:** for a garbage marker with bit 31 set (MTR_ERF) the position ends 2^31 bytes before the record. The attach scan prints e.g. "After processing 184400 bytes of tape data … invalid record length … 2149429608 bytes of unexamined data remain" for a 2,130,360 byte image (2^31 + the true 1,945,960 bytes). The guest's next command after such an error starts from that position as well. Plain Open SIMH 87eb7d5 has the same code.
- **Fix (patch 5):** back to the leading record marker, `pos = saved_pos - sizeof (t_mtrlnt)` (position not updated, as the PNU flag says). Checked with a synthetic image (an interrupted BACKUP and a marker 0x80001000 behind it): old build "2147995652 bytes … remain", fixed "512004"; VMS MOUNT/OVERRIDE=IDENTIFICATION + DIRECTORY: TAPEPOSLOST, then the save set listed, in the normal and the realism mode.
- **Found:** 2026-11-09 (Ulli: "the tap file is 2 MB only").

### 40 — FIXED IN PATCH 5 — Bug: throttle without warm-up disabled or looping
- **Where:** `sim_timer.c`, `sim_throt_svc`. The sound realism mode sets THROT_DELAY 0 (realistic speed from power-on; patch 5 already took a fresh start reading in that case).
- **Effect 1:** the only measurement covered about 10 ms. When the CPU idled in it (console ROM at `>>>`) or the host was busy starting (SDL, threads), the rate came out low: "Host CPU is too slow to simulate 450,000 instructions per second … Throttling disabled." on fast hosts (Ulli's MicroVAX II, 2026-11-09; also sporadically in our tests with several simulators).
- **Effect 2:** when a later 10 s recalibration found the CPU much too fast, the restart loop computed the wait from `sim_throt_peak_cps`, which no warm-up ever set (0): the wait stays 0 and the loop never ends (a test run wrote 20 GB of debug output).
- **Fix (patch 5):** without a warm-up the measurement lasts at least 100 ms; one that idled, was below the wanted rate or below 1.25 times it is repeated with a longer window (at most 10 s of the wanted rate); a warning only after 30 repetitions without idling, and the throttle keeps trying. The measured rate feeds the peak; the restart loop uses the current rate when no peak above the wanted one exists. Checked: four MicroVAX II boots in parallel, measurements of 244K and 286K repeated, throttle 450K reached, no warning.
- **Found:** 2026-11-09.

### 41 — DONE (no change needed) — RA80 capacity: 237,212 blocks in SIMH, 236,964 in the User Guide
- **Where:** `PDP11/pdp11_rq.c`, `RA80_LBN 237212`, with the old comment `/* 31*14*546 */` (31 × 14 × 546 is 236,964).
- **Published:** RA80 User Guide EK-0RA80-UG-001, Table 1-1: 31 sectors, 14 heads, 561 tracks per head, 546 logical cylinders, **236,964 LBNs**; the DEC RA60/RA80/RA81 brochure (Aug 1982): 31 user sectors, 14 tracks per logical cylinder, 546 logical cylinders.
- **Real drives:** a real RA80 reports **237,212** LBNs in its MSCP unit status (Usenet comp.periphs: "the RA80 reports 237212 … 237212-236964 == 248 == 31*8"); a 4.3BSD site used 237,212 blocks for the whole disk and read the end without problems (comp.bugs.4bsd, Dec 1986, "4.3/newfs/RA80 sizes"). The 4.2/4.3BSD disktab (nc#559, 242,606 blocks) used the R80 Massbus geometry and was wrong for the RA80 (comp.unix.wizards, Jul 1986, "4.3 UDA50 problem with RA80").
- **Same HDA:** the R80 drive is the RM80 on the Massbus, the RA80 on SDI and the RB80 on the RB730 (Computer History Wiki, R80): 561 tracks per head; RM80/RB80 in SIMH 31 × 14 × 559 = 242,606 blocks (no DSA replacement and table areas), the RA80 546 logical cylinders + 8 tracks = 237,212 LBNs.
- **Result:** SIMH matches the real drive; no change. The comment now says `31*14*546 + 248, as a real RA80 reports`, and the drive table comment explains the difference (sound patch v24).
- **Found:** 2026-11-10; **closed:** 2026-11-10 (Ulli: "try to find out, e.g. using RM80 RB80 R80 information").

### 42 — OPEN — Suspicious: RX18 "tracks per group" copied from the RD33
- **Where:** `PDP11/pdp11_rq.c`, `#define RX18_TPG RD33_SURF` (= 7); the drive table comment above says `tpg 9`, the RX18 has 1 surface (`RX18_SURF 1`).
- **Effect:** GET UNIT STATUS reports 7 tracks per group for the RX18. Every other drive uses its own value (mostly its `_SURF`); 7 matches neither the RX18's surfaces (1) nor the comment (9). Likely a copy/paste slip from the RD33 entry added in the same commit (2396fd03, Nov 2023). Harmless for most host software, which ignores the group size of a diskette.
- **Not changed:** the real value is not documented (the RX18 is the VT180 "Robin" RX180 diskette, which the MSCP specification only lists as possible); `RX18_SURF` (1) would be consistent. Decision for Ulli.
- **Found:** 2026-11-10 (question about the RX18).
- **2026-12-20 (fix attempt):** the RX18 tracks per group were not found in the documentation at hand; no value is set without it.

### 43 — FIXED — Suspicious: RX02 Initialize reads the boot sector in single density
- **Where:** `PDP11/pdp11_ry.c`, `ry_svc`, case `INIT_COMPLETE`. `ry_reset` clears `ry_csr`, so `bps` in `ry_svc` is `RX_NUMBY` (128) and `CALC_DA (1, 1, bps)` computes the single-density offset 26 × 128 = 3328.
- **Manual:** RX02 Technical Manual EK-0RX02-TM-001, 4.3.2.1 (RX2CS bit 14): after a successful Initialize the RX02 "will also read sector 1 of track 1 on drive 0 into the buffer" — in the diskette's density.
- **Effect:** with a double-density diskette in drive 0 the buffer gets 128 bytes from track 0 sector 14 (offset 3328 of a 256-byte-sector image) instead of the 256 bytes of track 1 sector 1. Only software that empties the buffer right after Initialize without a Read Sector sees it (SIMH's own bootstrap issues Read Sector).
- **Probable intent:** use drive 0's density (`UNIT_DEN`) for `bps` in INIT_COMPLETE.
- **Found:** 2026-11-11 (floppy sound preparation).
- **Fixed (2026-12-20):** commit 419747f1, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): Initialize reads track 1 sector 1 of drive 0 in drive 0's density (RX02 Technical Manual).

### 44 — OPEN — Suspicious: Initialize without a diskette reports "failed to see home"
- **Where:** `PDP11/pdp11_rx.c` (`rx_reset`, `rx_svc` INIT_COMPLETE) and `PDP11/pdp11_ry.c` (`ry_reset`, `ry_svc` INIT_COMPLETE).
- **Code:** drive 0 without a diskette → error code 0010 ("Drive 0 failed to see home on Initialize"); drive 1 without a diskette → error code 0020 set *after* `rx_done`/`ry_done` (no error bit). On the RX01 the drive-0 case calls `rx_done (0, 0010)` without `RXES_ID`, so Initialize Done is not set; the RX02 sets `RYES_ID`.
- **Real drive:** the home (track 0) sensor works without a diskette, so the heads do find home; what fails is the read of track 1 sector 1 (no index pulses, drive not ready). The RX211 error code list has codes for that kind of failure (0110 "More than 40 µs and no SEP clock seen", 0120 "A preamble could not be found"); which one a real RX02 gives without a diskette is not documented and not verified on real hardware. SIMH itself uses 0110 for a Read/Write Sector on an empty drive.
- **Effect:** small: only a program that reads the error code after Initialize sees a misleading code; RT-11 and VMS just look at drive ready.
- **Found:** 2026-11-11 (floppy sound preparation).
- **2026-12-20 (fix attempt):** what a real controller reports for a drive without a diskette is not documented in the manuals at hand.


### 45 — FIXED IN PATCH 5 — Bug: RX02 Set Media Density on an empty drive crashes SIMH
- **Where:** `PDP11/pdp11_ry.c`, `ry_svc`, states SDCNF/SDXFR: the erase loop `for (i = 0; i < capac; i++) fbuf[i] = 0;` runs without checking `UNIT_BUF`; `capac` is set for an unattached unit (`RY_SIZE` in the unit definition), `filebuf` is NULL.
- **Effect:** a guest that issues Set Media Density (function 4, confirmed with "I") on a drive without a diskette kills the simulator with a segmentation fault. Reproduced with plain Open SIMH (the unchanged sound branch): `tests/rx02/sd0.ini` (PDP-11/70) exit status 139.
- **Fix (patch 5 v27):** without a diskette the command ends with error 0110 (as a Read Sector on an empty drive does), in both modes; in the realism mode after the time a real RX02 needs to give up (head load, two revolutions). `tests/rx02/sd1.ini`: RYCS 104050, RYERR 110.
- **Found and fixed:** 2026-11-11 (RX02 realism work).

### 46 — FIXED — Limitation: a freshly formatted RX02 image stays an empty file
- **Where:** `scp.c`, `detach_unit`: a buffered unit (`UNIT_BUFABLE`/`UNIT_MUSTBUF`) is written back only if the buffer differs from the copy taken at ATTACH. A new image (ATTACH -N) is all zeros, and Set Media Density writes zeros, so nothing is written: the file stays 0 bytes. The density chosen by Set Media Density (`UNIT_DEN`) is not stored anywhere; the next ATTACH autosizes a 0-byte file to the unit's current setting.
- **Effect:** after formatting a new diskette in single density and re-attaching it, SIMH may treat it as double density (or the reverse) until data has been written. Same in plain Open SIMH (`tests/rx02/sd2.ini`, old and new build).
- **Possible fix:** write the whole image when Set Media Density ran (e.g. mark the buffer as changed), so the file gets its full size, which autosize recognizes.
- **Found:** 2026-11-11 (RX02 realism work).
- **Fixed (2026-12-20):** commit 419747f1, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): DETACH writes the whole image in its new size after Set Media Density, so the next ATTACH autosizes it right; sd2.ini now leaves a 512512-byte file; VMS V4.7 vms2/vms3 (vax750): DYA0 512512 bytes double, DYA1 256256 bytes single density, both mounted.

### 47 — FIXED IN PATCH 5 — Bug: VMS cannot mount a double density RX02 diskette (MOUNT-F-DRVERR)
- **Where:** `PDP11/pdp11_ry.c`, Read Status (function 5, state CMD_COMPLETE) and `ry_done`.
- **How VMS finds the density:** DYDRIVER V4.7 (disassembled from the running system with SDA and the SIMH examine command) issues at PACKACK (MOUNT) a **single density** Read Status and switches the unit to double density only when RX2ES bit 4 (density error) comes back set; bit 1 then selects double sided. This matches the RX02 manual 4.1.4.6: Read Status loads the head, reads the first data mark and "possibly sets the density error bit".
- **Bug:** the RY never set the density error on Read Status, so VMS read the home block in single density, got density error 0240 on every retry and gave up: `INITIALIZE/DENSITY=DOUBLE DYA0: RX02T` worked (it sets the density explicitly), `MOUNT DYA0: RX02T` failed with `%MOUNT-F-DRVERR, fatal drive error`. Same in plain Open SIMH (normal mode). A second fault made it worse: `ry_done` set RX2CS Error whenever error bits were in RX2ES, and only Read/Write cleared them, so after the density error the following Read Error Code and Read Status also ended with Error.
- **Fix (patch 5 v29):** Read Status starts with fresh error bits and sets the density error when a diskette is in the drive and its density differs from the function density (RX2CS Error is not asserted for it). RX2CS Error now reports the errors of the current function only. Fill/Empty Buffer and Set Media Density clear RX2ES at initiation (manual 4.3.3.1, 4.3.3.2, 4.3.3.5).
- **Test:** `tests/rx02/vms2.ini` (normal) and `tests/rx02/vms3.ini` (realism) with VMS V4.7 on the VAX-11/750: INITIALIZE double (DYA0) and single (DYA1), MOUNT, COPY LOGINOUT.EXE, DIRECTORY, DISMOUNT; both mounts succeed, no errors. RT-11 tests n1, r1, t1, t2, sd0, sd1 unchanged.
- **Found and fixed:** 2026-11-11 (Ulli's VMS V4.7 test of the RX02 realism work).

### 48 — FIXED — Suspicious: extended status word 4 bit 5 is "diskette in drive", not "head loaded"
- **Where:** `PDP11/pdp11_ry.c`, `ry_svc` state ESXFR: `estat[6]` bit 0040 is set from `UNIT_ATT` of the selected unit.
- **Manual:** RX02 manual 4.3.3.8, Read Error Code: Word 4 <5> is the Head Load Bit (<7> unit select, <6>/<4> drive densities, <0> density of the Read Error Code command).
- **Effect:** none seen (VMS DYDRIVER and RT-11 do not use the bit for decisions as far as tested); diagnostics that check it may complain. In the realism mode the real head state is known (`SND_FLOPPY`) and could be reported.
- **Found:** 2026-11-11 (diagnosis of case 47).
- **Fixed (2026-12-20):** commit 419747f1, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): Read Error Code word 4 bit 5 is the head-load bit: realism mode the drive's head, normal mode "a diskette is there".

### 49 — FIXED — Pitfall: BOOT RY0 with the RX also enabled stops in the RX
- **Reported by Ulli (2026-11-11):** PDP-11, `SET RX ENABLED` while RY is enabled, `ATTACH RY0 RT11.RX2`, `BOOT RY0` → `%SIM-ERROR: Unexpected I/O error while processing event for RX0 - Unit not attached`, stop at PC 000352. Same with plain Open SIMH 87eb7d5.
- **What happens:** autoconfig has one slot for RX11/RX211 (`{ "RX", "RY" }`, fixed CSR 177170, vector 264). With both enabled the first, RX, gets the fixed CSR and the RY floats to the next free address (160270, vector 340); `SHOW CPU IOSPACE` shows both, no conflict. SIMH's RY boot ROM is patched with the RY's CSR (160270, word at 2026) and reads the boot block correctly. The RT-11 boot block (block 0 of the diskette) then uses its own CSR: `240: MOV #177170,R5` (and the word at 242 for the polling), i.e. the RX. The RX has no diskette and STOP_IOE set, so its command stops the simulator.
- **So:** the addressing is right (a second RX-type controller floats, as DEC's autoconfiguration rules say); the guest's boot block expects the standard CSR. On real hardware the same boot block would talk to the RX11 too (it would fail, not stop).
- **Workarounds:** `SET RX DISABLED` (the RY then gets 177170 and vector 264), or swap the two controllers by hand (this switches autoconfiguration off; the RT-11 DY handler also expects vector 264): `SET RX ADDRESS=17777150`, `SET RX VECTOR=340`, `SET RY ADDRESS=17777170`, `SET RY VECTOR=264`. Checked: RT-11 then boots from RY0 and lists the directory.
- **Possible SIMH changes (decision for Ulli):** (a) `BOOT RY0`/`BOOT RX0` warn when the controller is not at 177170 ("an RT-11 boot block expects the standard CSR 177170; RX is there"); (b) the RX (like the RY in the realism mode) ends a command on an empty drive with an error instead of stopping the simulator (STOP_IOE default).
- **Found:** 2026-11-11 (Ulli).
- **Fixed (2026-12-20):** commit 419747f1, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): BOOT RX/RY warns when the controller is not at 177170, the CSR an RT-11 boot block uses (decided by Claude, for review).

### 50 — FIXED — Suspicious: a Unibus PDP-11 keeps the Qbus RQDX3
- **Where:** `PDP11/pdp11_rq.c`, `rq_reset`: `if (cp->ctype == DEFAULT_CTYPE) cp->ctype = (UNIBUS ? UDA50A_CTYPE : MICROVAX1 ? RQDX1_CTYPE : RQDX3_CTYPE);`. The first reset (start-up) runs with the default PDP-11 CPU, an 11/73 (Qbus), so the controller becomes an RQDX3; `SET CPU 11/70` (Unibus) does not change it, nor does a later reset.
- **Seen:** plain Open SIMH 87eb7d5: `SHOW RQ` gives `RQDX3` before and after `SET CPU 11/70` and `RESET`. The VAX simulators are not affected (their bus is fixed).
- **Effect:** the guest sees an RQDX3 (MSCP controller model 19) on a Unibus machine; drivers that look at the model may behave differently from a real UDA50. In the sound realism mode this is why there is no bus rule for the RX50 controllers (RQDXn Qbus, RUX50 Unibus): it would refuse every Unibus PDP-11 configuration (decided 2026-11-11 while adding the RX50).
- **Possible fix:** when the CPU model changes the bus (`cpu_set_model`), a controller still at its resolved default type gets the new bus's default, or keep DEFAULT_CTYPE until a type is set explicitly and resolve it at each reset.
- **Found:** 2026-11-11 (RX50 controller rules).
- **Fixed (2026-12-20):** commit 744572ba, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): a controller type never set by hand follows the PDP-11 model's bus at every reset (UDA50A on a Unibus CPU, RQDX3 on a Qbus CPU); a type set by hand stays.

### 51 — FIXED IN PATCH 5 — Bug: the VAX 8600 console RL02 bad block table lands in the middle of a new image
- **Where:** `sim_disk.c`, `sim_disk_pdp11_bad_block`, the branch for a unit without a sim_disk context (`uptr->disk_ctx == NULL`). Only the VAX 8600 console RL02 (`VAX/vax860_stddev.c` `rlcs_attach`, `attach_unit`, no sim_disk) takes it; every other caller has a context and writes through `sim_disk_wrsect`.
- **Bug:** `da = capac - sec * wds` counts 16-bit words (the unit's capacity is in words), but the branch uses it as the byte offset of `sim_fseek` and steps it by `wds` (128) while writing 256 bytes per copy. A new console RL02 created with `ATTACH -Y CS file` therefore got the table at byte 5,237,760 (the middle of the 10,485,760-byte pack, block 10230), the ten copies overlapping, and the file was only 5.2 MB long.
- **Fix (patch 5 v33):** the branch converts the word offset to bytes (`da * sizeof (uint16)`, not for DEV_SECTORS devices). Checked: the table now starts at byte 10,475,520 (cylinder 511, head 1, sector 0), ten 256-byte copies, as the sim_disk path writes it.
- **Found and fixed:** 2026-11-12 (8600 console RL02 realism work).

### 52 — FIXED — Pitfall: ATTACH -N never writes a bad block table
- **Where:** `scp.c` `get_yn`: switch Y answers yes, switch N answers no, before asking. `pdp11_bad_block` (and `sim_disk_attach` for new images with a PDP-11 track size) asks "Overwrite last track? [N]" with `get_yn`.
- **Effect:** `ATTACH -N` means "create a new file" to attach, but get_yn takes the same N as the answer No: a new image never gets the DEC standard bad block table that way. `ATTACH -Y` (or a plain ATTACH of a new file with Y typed at the prompt) writes it. In a command file without input the default (No) applies too. VMS INITIALIZE then warns `%INIT-W-NOBADDATA` (seen in the RL02/RP06 tests); EXCHANGE does not care.
- **Possible change:** a separate switch for the bad block question, or ask only when the file existed before.
- **Found:** 2026-11-12 (8600 console RL02 realism work).
- **Fixed (2026-12-20):** commit a59e1f23, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): a new PDP-11-style image gets the bad block table without the question (sim_disk_pdp11_bad_block_new); SET dev BADBLOCK still asks.

### 53 — OPEN — Suspicious: the 8600 console RL02 status lacks the RL02 and volume check bits
- **Where:** `VAX/vax860_stddev.c`, `rlcs_svc`, RL_STATUS / RL_MP: an attached, ready drive reports `RLDS_ATT` (heads out, brushes home, lock on = 035); `RLDS_RL02` (0200) is never set; `rlcs_attach` keeps volume check in `STAT`, which is never reported or cleared.
- **Effect:** none seen (VMS V4.7 CSDRIVER mounts and uses the drive). Software that checks the drive type (RL01/RL02) or volume check in the console's RL status would see an RL01 without volume check. The realism mode reports the drive state (load, spin-up, spin-down) while the drive is not up to speed.
- **Found:** 2026-11-12 (8600 console RL02 realism work).
- **2026-12-20 (fix attempt):** the RL02 bit is FIXED (commit 61135528, patch 41 (opensimh_41_known_issues_v1.patch, branch issues); VMS V4.7 vax8600 CSA1: DIFFERENCES 0); the volume check part stays open: how the 8600 console's status protocol reports and resets it is not documented.

### 54 — FIXED IN PATCH 5 — Bug: the VAX 8200 console RX50 crashes SIMH on physical track 0
- **Reported by Ulli (2026-11-12):** VAX 8200, VMS V4.7, `@SYS$UPDATE:STABACKIT` to CSA1: with copy verification; after "Copying the first 136 blocks of SYS.EXE to SYSTEM_1" SIMH ended with `Segmentation fault`.
- **Where:** `VAX/vax820_stddev.c`, `CALC_SC (t,s)` = `fl_intl[((t) - 1) % FL_INTL][...]` and `CALC_DA (t,s)` = `(((t) - 1) * FL_NUMSC + CALC_SC (t,s)) * FL_NUMBY`, used by Read Sector and Write Sector in `fl_svc`.
- **Bug:** the guest gives physical tracks 0-79; the macros take physical track t as logical track t - 1. For track 0 that is -1: `fl_intl[-1]` is read out of bounds, the disk address is negative (stored in a `uint32`), and `fbuf[da + i]` accesses memory about 4 GB away from the diskette buffer. The RX50 keeps the last logical track (blocks 790-799) on physical track 0 (the RQDX maps it the same way), so VMS reaches it as soon as a diskette is nearly full. Plain Open SIMH 87eb7d5 has the same code and crashes the same way.
- **Fix (patch 5 v34):** physical track t holds logical track (t + 79) % 80; the interleave row follows the logical track. The image is in RX50 block order, the same as an RQ RX50 image.
- **Tests:**
  - `tests/rx50_8200/t0.ini`: one Read Sector of track 0 sector 1 from an image with the block number in every block: plain Open SIMH and the old build exit 139 (segmentation fault), the fixed build reads block 791 (logical track 79, skew 8, as the RQDX).
  - `tests/rx50_8200/stab1.ini`: Ulli's STABACKIT (three diskettes, copy verification) on the old integration build: segmentation fault at the same place; on the fixed one "The kit is complete.", 47 verified copies, no errors. `stab3.ini`: the same in the realism mode (5.5 min VMS time, 20 operations on track 0).
  - `tests/rx50_8200/stab2.ini`: the kit diskette SYSTEM_1 read by VMS on the MicroVAX II as an RX50 on an RQDX3: mounts, ANALYZE/DISK_STRUCTURE only reports the missing QUOTA.SYS and the storage control block of a kit volume, VMB.EXE identical; SYS.EXE's first extent is LBN 727-799 and its blocks on track 0 (LBN 790-799) are identical to the copy STABACKIT verified (host-side comparison with the RA81 image).
- **Found and fixed:** 2026-11-12 (Ulli).

### 55 — FIXED IN PATCH 5 — Bug: the realism clock jumped on unthrottled simulators
- **Where:** `sim_sound.c`, `sim_sound_rt_us` (Claude's own code, since sound patch v16): while the CPU ran it returned `base + (sim_gtime () - gbase) / sim_sound_inst_per_us ()`, i.e. all instructions since the last start divided by the *current* rate estimate.
- **Effect:** without a THROTTLE (VAX-11/730, PDP-11, ...) SIMH's instruction rate estimate changes about every second by up to ±20 %; after a long run a 1 % change moves the clock by seconds. Found with the TU58 model (VAX-11/730 console TU58 under VMS, PDP-11 RT-11): consecutive records were taken as already passed and the tape searched back, 13-20 s instead of 0.1 s. The same clock drives the floppy rotation and the tape models, which could show the same on unthrottled simulators. With a THROTTLE (VAX-11/750 300K, MicroVAX II 450K) the rate is fixed and nothing happened.
- **Fix (patch 5 v35):** piecewise linear: when the rate estimate changes, the time so far is kept (computed with the old rate) and a new segment starts. Tests: `tests/tu58/vms4.ini` (VAX-11/730) and `rt2.ini` (PDP-11) without long searches between consecutive records; RX02 RT-11 realism test unchanged.
- **Found and fixed:** 2026-11-12 (TU58 realism work).

### 56 — FIXED IN PATCH 5 — Bug: TU58 command for a unit the controller does not have
- **Where:** `PDP11/pdp11_td.c`, `td_process_packet`: `ctlr->unitno = ctlr->ibuf[4]` (any value 0-255) and then `sim_activate (ctlr->uptr+ctlr->unitno, ...)`; `td_svc` uses that unit and its `up7`.
- **Effect:** a guest that sends a command for unit 2 or more (a TU58 has drives 0 and 1) schedules another controller's unit (PDP-11 TDC: the units of all controllers are one array) or, on the VAX-11/730/750 console TD (one unit), memory outside the unit array. Plain Open SIMH 87eb7d5 has the same code. Not seen with VMS or RT-11 (they only use valid units).
- **Fix (patch 5 v35):** such a command ends with the TU58's "bad unit number" success code (0370, -8) in its end packet, in both modes.
- **Found and fixed:** 2026-11-12 (code reading for the TU58 realism work).

### 57 — FIXED IN PATCH 5 — Suspicious: a TU58 cartridge removed during a transfer
- **Where:** `PDP11/pdp11_td.c`, `td_svc`, states READ1 and WRITE2: `fbuf = uptr->filebuf` is used without checking that the unit is still attached; `td_test_xfr` checks only at the start of the command.
- **Effect:** a DETACH between the data packets of a transfer (possible from the sim> prompt or a script) frees the buffer; the next data packet would be built from or copied into a NULL buffer. Not reproduced (the window is short in the normal mode); in the realism mode a transfer of several blocks takes seconds.
- **Fix (patch 5 v35):** the transfer ends with "no cartridge" (0367) instead, in both modes (as when a real cartridge is pulled: UG 2.5.2).
- **Found and fixed:** 2026-11-12 (code reading).

### 58 — FIXED — Bug: the console TD registers of the VAX-11/730 and 750 are dummies
- **Where:** `VAX/vax730_stddev.c` and `VAX/vax750_stddev.c`, `td_reg[]`: ECODE, BLOCK, RX_CSR, ..., CTIME, STIME, XTIME, ITIME all point to the same `int32 td_regval` ("temp location used in reg declarations"); the real values live in `pdp11_td.c` (`td_ctlr[TD_NUMCTLR]`, `td_ctime`, ...).
- **Effect:** EXAMINE TD shows the dummy for every register; DEPOSIT TD CTIME etc. has no effect; SAVE/RESTORE of the console TU58 state saves nothing. The new realism registers STARTMS, TURNMS, RUNUP and BAUD do point to the real variables (patch 5 v35).
- **Possible fix:** export the variables from `pdp11_td.c` (as done for the realism registers) or build the console register table there.
- **Found:** 2026-11-12.
- **Fixed (2026-12-20):** commit 91d59151, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): the console TD register entries of the 730/750 point at the console controller's fields and timing variables, by name, with their real sizes (EXAMINE/DEPOSIT of CTIME/ITIME work).

### 59 — FIXED — Limitation: TU58 command modifiers ignored
- **Where:** `PDP11/pdp11_td.c`, `td_process_packet`: the modifier byte (command packet byte 3) is not looked at.
- **Effect:** the special address mode (modifier bit 7: the block number field holds a 128-byte record number 0-2047, User's Guide 3.2.3.1) is executed as a block number, so such a request reads or writes the wrong place; write/verify (modifier 1 of the Write command) gets its read-back time only in the realism mode (the data are not verified, which cannot fail in SIMH anyway); read with decreased sensitivity (Read modifier 1) is a plain read (fine).
- **Found:** 2026-11-12.
- **Fixed (2026-12-20):** commit 91d59151, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): special address mode (modifier bit 7, 128-byte record numbers) for Read, Write and Position; not exercised by a guest yet.

### 60 — OPEN — Limitation: a VAX-11/730 console cartridge cannot be booted
- **Where:** `VAX/vax730_sys.c` BOOT TDn with SIMH's internal VMB.
- **Seen:** Ulli's 11/725-730 diagnostic supervisor cartridge (BE-T175I-DE, RT-11 volume: DIAGBO.EXE, ENSAA.EXE, DEFBOO.CMD): `BOOT TD0` and `BOOT TD0/R5:10` both end in VMB's standalone-kit dialog ("Insert the first standalone system volume") and then `%BOOT-F-Unable to locate BOOT file`; plain Open SIMH 87eb7d5 the same. A real 730 boots its console cartridge through the console microcode, which reads the RT-11 volume.
- **Effect:** the console and diagnostic cartridges of the 730 can only be used as data volumes (VMS CSA1, `tests/tu58/vms6.ini`).
- **Found:** 2026-11-12.
- **2026-12-20 (fix attempt):** how the VAX-11/730 console microcode boots an RT-11 cartridge is not documented at hand.

### 61 — DONE — Pitfall: RT-11 V5.7 LS handler on the TDC address
- **Seen:** Ulli's RT-11 V5.7 RX02 system (`SHOW DEVICES`): `LS Installed 176500 470 474 300 304`, the serial printer handler on the CSR and vector 300 of the PDP-11 TDC (TU58), which this kit has no handler for (no DD.SYS). RT-11 V5.3 installs XL at 176500.
- **Effect:** a TDC at its default address shares it with an installed handler for another device; use the DD handler (`tests/tu58/mkdd.ini` builds an RT-11 V5.3 TU58) or move the TDC (`SET TDC ADDRESS=`).
- **Found:** 2026-11-12.
- **Closed (2026-12-20):** not a SIMH bug; the pitfall stays documented here (decided by Claude, for review).

### 62 — FIXED IN PATCH 3 — Bug: BOOT CS0 on the VAX 8200 gives "Invalid argument"
- **Reported by Ulli (2026-11-12):** `BOOT CS0` with the STABACKIT diskette SYSTEM_1 attached: `Invalid argument`.
- **Where:** `VAX/vax820_bi.c`, `vax820_boot_parse`: `if (dibp == NULL) return SCPE_ARG;`. The console floppy CS has no DIB, but it is in the boot table (`BOOT_CS`, device code 64), so it could never be booted. Plain Open SIMH 87eb7d5 since the 8200 was added (1d159661). The VAX-11/780 (`vax780_sbi.c`) and 8600 (`vax860_abus.c`) parsers use base address 0 for a device without a DIB.
- **Fix (patch 3, third commit):** the same as on the 780 and 8600. `BOOT CS0` loads VMB from the console RX50; VMB reads SYSTEM_1 and asks for the standalone system volumes.
- **Checked by Ulli (2026-11-12, integration build):** `ATTACH CS0 STABA047_1.RX50`, `BOOT CS0`; at "Insert the first standalone system volume" YES (SYSTEM_1 stays in); at "Insert the next standalone system volume" Ctrl/E, `ATTACH CS0 STABA047_2.RX50`, CONTINUE, YES; date and time; at "Insert the standalone application volume" Ctrl/E, `ATTACH CS0 STABA047_3.RX50`, CONTINUE, YES: `%BACKUP-I-IDENT, Stand-alone BACKUP V4.7`, `$` prompt.
- **Found and fixed:** 2026-11-12.

### 63 — FIXED IN PATCH 5 — Bug: realism throttle measurement makes VMS delay loops far too long
- **Reported by Ulli (2026-11-13):** VAX-11/750, VMS V4.7, sound enabled: `MC SYSGEN`, `CONNECT CONSOLE` hung at PC 8017E73D (`SOBGTR (SP)`), the TU58 did not move; it went on after about 10 minutes.
- **Where:** `sim_timer.c`, `sim_throt_svc`, state INIT with THROT_DELAY 0 (my change of case 40): the host rate was measured by running the guest unthrottled for at least 100 ms (repeated with longer windows when too low).
- **Effect:** VMS calibrates EXE$GL_TENUSEC and EXE$GL_UBDELAY at boot; the part of the boot that ran during the measurement (24-35 MIPS) gave TENUSEC 3-4 and UBDELAY 19-150 instead of 1. The TIMEWAIT that holds BREAK on the console TU58 line for 0.4 s took 8 s to minutes; all other VMS timed waits were too long by the same factor. How much of the boot fell into the measurement varied: time at the `sim>` prompt before the boot made it worse.
- **Fix (patch 5 v36):** with a fixed rate (xK, xM) and no warm-up the throttle starts throttling at once (one 1 ms sleep per 1/1000 of the wanted rate) and recalibrates after 1 s. Checked: 750 (300K) TENUSEC 1, UBDELAY 1, BREAK 0.67 s; MicroVAX II (450K) 1 and 3; Ulli's sequence no longer hangs; TU58 vms2 test 0 differences.
- **Found and fixed:** 2026-11-14.

### 64 — FIXED IN PATCH 5 — Bug: standalone VMS cannot read the VAX-11/780 console floppy after BOOT CS
- **Reported by Ulli (2026-11-14):** VAX-11/780, `ATTACH CS STABA047-1.RX1`, `B CS`; VMB loads SYSTEM_1 to SYSTEM_3 (diskette changes as asked), then after the VMS V4.7 banner the console shows garbage (`+`, later `)(<?9<?9...`) and VMS loops (PC 80008B1F). Plain Open SIMH 87eb7d5 does the same, in both modes.
- **Trace (TXDB writes):** VMB uses floppy commands `0x09xx` (ID 9) and data bytes `0x01xx` (ID 1). After the banner standalone VMS's console floppy driver writes `0x0800` and data bytes `0x00xx`: the same protocol with bit 8 missing, so the command goes to ID 8 (ignored) and the sector/track bytes to the terminal (the garbage: `<` = track 60, `?` 63, `9` 57); VMS retries.
- **Cause:** `vax780_boot_parse` puts the unit number (0 for the single-unit CS device) into R3. The VMS driver builds the ID from the boot unit (unit 1 = CSA1: ID 9 and 1). The 780's console floppy is CSA1.
- **Fix (patch 5 v37):** BOOT CS passes unit 1 in R3. The VAX 8600 (console RL02, R3 0) and 8200 (CS0/CS1) boot standalone BACKUP with their unit numbers (Ulli's tests), so they are unchanged.
- **Tests:** `tests/rx01/stab1.ini` (normal) and `stab2.ini` (realism): four diskettes, `%BACKUP-I-IDENT, Stand-alone BACKUP V4.7`, `$`; VAX-11/780 diagnostics passed.
- **Found and fixed:** 2026-11-14.

### 65 — DONE (patch 7) — Limitation: the VAX 8200's second CPU (KA1) never runs
- **Reported by Ulli (2026-11-14):** VAX 8200 with `SET KA1 ENABLE`, VMS V4.7 with a multiprocessing license: `START/CPU` gives `%SYSTEM-F-DEVOFFLINE, device is not in configuration or not available`.
- **Where:** `VAX/vax820_ka.c`. KA1 is only a BI node: it answers reads of its BIIC registers (device type KA820, CSR, BER, EICR, IDEST), so VMS sees a second processor on the BI. The console commands a primary uses to start a secondary through the RXCD register (`D` deposit a register, `S` start) are parsed, but the calls that would act on them, `cpu_setreg (cpu, ...)` and `cpu_start (cpu, ...)`, are inside `#if defined (VAX_MP)`; `VAX_MP` is defined nowhere and those functions do not exist. `cur_cpu` is never set (always 0). The SIMH VAX CPU core has one register set, one TLB and one instruction loop, so the secondary never executes, never reports in, and VMS leaves it offline.
- **Same in plain Open SIMH 87eb7d5** (the code is Matt Burke's original 8200 support, 2019).
- **What a fix needs:** a second CPU context (registers, PSL, IPRs, TLB, per-CPU interrupt state, interval timer, the KA820 inter-processor interrupt), interleaved execution on the host thread (switching contexts every few instructions or at events), per-CPU console registers (TXCS/RXCS, PCSR already per `cur_cpu`), and `cpu_start`/`cpu_setreg` for the RXCD commands. A large change to the VAX CPU core.
- **Found:** 2026-11-14.
- **Done 2026-11-15 (patch 7 `opensimh_7_vax8300_mp_v1.patch`, branch `vax8300-mp`, design and results in `docs/VAX8200_dual_CPU_design.md` v2):** the CPU core keeps one context per processor (only for the 8200, `VAX_MP`); the processors take turns every CPU QUANTUM instructions; the RXCD start commands, the BIIC IPINTR registers, per-processor interrupts and KA1's interval timer are implemented. VMS V4.7 (`DEFINE/SYSTEM/EXEC MP MP8SS`): START/CPU, SHOW CPU IDLE/EXECUTE, STOP/CPU, START/CPU again; two CPU-bound jobs run in parallel. The "DEVOFFLINE" of Ulli's first try also had a VMS side: the logical name MP and the image MP8SS.EXE were missing.
- **Also found and fixed on the way (in patch 7):** SIMH's infinite-loop stop for a jump to itself at IPL 31 must not apply to an attached processor (VMS parks a stopped one that way).

### 66 — FIXED IN PATCH 8 — Bug: BICSR hard error summary bit
- **Where:** `VAX/vax_bi.h`: `#define BICSR_HES 0x00004000`, the same value as `BICSR_SES` on the next line.
- **Right value:** bit 15, 0x00008000 (DMB32 User Guide 3.3.2, VAXBICSR: <15> HES, <14> SES; same in every BIIC description).
- **Effect:** none so far: no simulator uses `BICSR_HES`.
- **Same in plain Open SIMH 87eb7d5.**
- **Found:** 2026-11-15, while writing the DMB32 BI node. **Fixed** in the DMB32 patch (patch 8).

### 67 — FIXED IN PATCH 8 — Limitation: BI nodes cannot supply their own interrupt vector
- **Where:** `VAX/vax820_bi.c` `get_vector`: the DWBUA gets its vector from `uba_get_ubvector`; every other nexus gets `SCB_NEXUS + (level << 6) + (node << 2)`.
- **Why it matters:** a VAXBI node's BIIC may send any vector (UINTRCSR, or the node's own logic with EX.VECTOR). The DMB32 sends `100 + type*40 + node*4` at BR4, with the type telling the function (0 BIIC error, 1 sync, 2 async, 3 printer); the fixed formula would give every DMB32 interrupt the same vector 100 + node*4, and type 1 would collide with the formula's level-15 slot.
- **Fix (patch 8):** a per-nexus acknowledge routine (`nexusA[]`, filled from the DIB's `ack[0]` in `build_nexus_tab`); `get_vector` asks the node for its vector when it has one. The existing nexus (KA820, memory, DWBUA) have none and keep the formula.
- **Found and fixed:** 2026-11-15 (DMB32 work, design `docs/DMB32_VAX8200_design.md`).

### 68 — FIXED (patch 9 v2) — Suspicious: SDI controllers accept non-SDI drives in the realism mode
- **Where:** `PDP11/pdp11_rq.c`, `rq_rlz_rules` (Claude's realism rules, sound patch v24/v25): an SDI drive (RA family, ESE) needs an SDI controller (UDA50, UDA50A, KDA50, now the KDB50); the reverse is not checked.
- **Effect:** with SET SOUND ENABLED an RD54 (an ST506 drive of the RQDX controllers) is accepted on a UDA50, KDA50 or KDB50, which a real SDI controller cannot connect. Found while testing the KDB50 (tests/kdb50/p5.ini v1 expected a refusal).
- **Decision for Ulli:** add "an SDI controller only connects SDI drives" to the realism rules (the RX50 rule already works that way for the RX50), or keep it permissive.
- **Found:** 2026-11-15 (KDB50 work).
- **Decision (Ulli, 2026-11-16):** add the rule; "disable unattached, refuse attached" (like the RX50 rule), and "keep disabling": a unit the rule disabled is enabled again with SET RQn ENABLED before it gets an SDI type.
- **Fix:** kdb50 e297df39 / integration de132fd0, in patch 9 v2. `rq_rlz_rx50_disable` (called at SET SOUND ENABLED and SET RQ <ctype>) also disables unattached non-SDI units on an SDI controller, with a message such as "RQ0 disabled: a KDA50 only connects SDI drives (RA family, ESE), RQ0 is an RD54"; `rq_rlz_rules` refuses an attached one, SET RQn <non-SDI type> and ATTACH ("a KDB50 only connects SDI drives ..."). HELP RQ describes it.
- **Consequences:** with sound enabled, the default RD54 units of the Unibus VAXen (UDA50A) and of a KDA50 are disabled; enable a unit and retype it one at a time (SET RQ0 ENABLED, SET RQ0 RA81, SET RQ1 ENABLED, ...), because the rules check all enabled units. An unattached RC25 on a UDA50 is now disabled by SET SOUND ENABLED instead of being refused. A unit stays disabled after SET RQ <non-SDI type> or SET SOUND DISABLED.
- **Tests:** tests/kdb50/sdi_rule.sh v1 (new); ra1.ini v2, ra5.ini v2, rx50/c1.ini v2, rx50/c2.ini v2, rc25/c10.ini v3 adapted (output otherwise unchanged).

### 69 — OPEN — Limitation: no network boot on the VAX 8200 (DEBNA)
- **Where:** `VAX/vax820_bi.c` (`vax820_boot_parse`, boot table) and the built-in VMB of the `vax8200` simulator.
- **Effect:** the DEBNA works under VMS (patch 10), but the 8200 cannot boot from the network. A trial with `BOOT ET` (R0 = 98 = `BTD$K_AIE_NI`, R1 = node, as for the KDB50 with 33) halted VMB at once (PC 00005374, R2 = 98): the built-in VMB has no DEBNA driver. `BOOT ET` was therefore taken out of the boot table again.
- **Real hardware:** the 8200 family boots from the network with the console's EEPROM boot program "ET" (EK-DEBNX-IN-001 appendix C: `B ET50` on a VAX 8250; an 8350 EEPROM lists "Boot device type ET - Version 104: DEBNK, DEBNA"; NetBSD port-vax 2000: `>>>T`, then `B ETx0` MOP-boots). VMS V4.7 knows the code (`BTD$K_AIE_NI = 98`, and `BTD$K_AIE_TK50 = 35` for the DEBNK tape).
- **Possible ways (decision for Ulli):** (a) VMS V4.7's `VMB.EXE` from the system disk, loaded instead of the built-in one; (b) a MOP client in the simulator (the console's ET boot program). Both need a MOP load host (VMS with a DECnet downline-load database, or a host `mopd`) and a loadable image.
- **Tried (a), 2026-11-16 (Ulli: "Try the VMB.EXE from my VMS V4.7 disk"):** VMB.EXE (57 blocks, contiguous at LBN 31716 of VMS047_1.R81, taken off the VHD image with `tools/vhd_read_blocks.py`) loaded by hand at 200 (`LOAD -O`, R0..R5, `GO 200`) boots VMS from the KDB50 (R0 = 33, R1 = 6), so the method works; with R0 = 98, R1 = 7 it halts at once (PC 3AE6, R2 = 62) without touching the DEBNA. Its boot driver table (at 380B, entries of 0x28 bytes: CPU type, device code, routines) has the device codes 0, 1, 2, 3, 17, 33 (KDB50), 64 (console) and a generic entry, but no 98: VMS V4.7's VMB has no DEBNA driver. That fits the real 8200, whose network boot is the console EEPROM program ET. Left: (b), or a VMB of a later VMS version that has the AIE_NI driver.
- **Decision (Ulli, 2026-11-16):** network boot stays open until further notice.
- **Found:** 2026-11-16 (DEBNA work, phase P5).
- **2026-12-20 (fix attempt):** stays open (Ulli).

### 70 — OPEN — Limitation: Unibus devices can be enabled while the UBA is disabled
- **Where:** `VAX/vax820_uba.c` `uba_enbdis` (patch 11) and SCP's `SET dev ENABLE`.
- **Effect:** SET UBA DISABLE (VAXBI-only mode) disables every enabled Unibus device. Afterwards SET RQ ENABLE (or any other Unibus device) is still accepted. The device is then enabled but has no adapter: its registers are not reachable (the DWBUA window is gone), so the guest does not see it. SET UBA ENABLE re-enables only the devices it disabled itself; the one enabled by hand simply stays enabled.
- **Possible ways (decision for Ulli):** (a) leave it (harmless: the device is unreachable); (b) refuse SET dev ENABLE for Unibus devices while the UBA is disabled. That needs a check in each Unibus device's reset, or a hook in SCP.
- **Found:** 2026-11-16 (KLESI-B work).
- **2026-12-20 (fix attempt):** needs a decision on the SCP side (a hook for SET dev ENABLE); not done.

### 71 — FIXED — Bug: KDB50 ring descriptors masked to 22 bits
- **Where:** `PDP11/pdp11_rq.c`, `rq_getpkt` and `rq_putpkt`: `addr = desc & UQ_ADDR` (`UQ_ADDR` = 0x003FFFFE, the Qbus/Unibus width), also for the KDB50 (patch 9).
- **Effect:** VMS V5.5 did not boot from the KDB50: `%EXECINIT-F-Error loading system file - PROCESS_MANAGEMENT.EXE R0 = 00000810`, then a reboot loop. When SYSBOOT relocates the VMB boot driver, the driver initializes the KDB50 again with its rings and packets near the top of memory (PA 00FA8D74 with 16 MB); the KDB50 fetched the command packets from 003A8D84 (zeros) and answered every command with an error. VMS V4.7 was not hit (its packets stay below 4 MB with 16 MB). The same image boots from the UDA50 behind the DWBUA and from a KDA50 on the MicroVAX II.
- **Fix:** `RQ_DESC_ADDR (cp, desc)`: 30 bits (`KDB_DESC_ADDR` = 0x3FFFFFFE) on the KDB50, `UQ_ADDR` on the other controllers. The KLESI-B (TB) is not affected: its port sees 18-bit Unibus addresses through the adapter's map.
- **Commit:** integration "RQ: KDB50 ring descriptors carry 30-bit VAXBI addresses".
- **Found and fixed:** 2026-11-16 (Ulli's report, VMS V5.5 on the VAX 8200).

### 72 — FIXED — Bug: the KDB50 ignored writes to IP
- **Where:** `PDP11/pdp11_rq.c`, `kdb_wr` (patch 9): "IP: writing has no effect".
- **Effect:** after case 71, VMS V5.5 got through EXECINIT but hung without the date prompt. Its PUDRIVER initializes the KDB50 (steps 1-4: communication area at PA 00000610, step 4 = 0403) and then starts it by **writing** 0 to IP (bb+F2). The KDB50 never polled the command ring; PUDRIVER timed out after about 40 s, reset the node (BICSR NRST) and started over, for ever. VMS V4.7's PUDRIVER and the VMB boot driver read IP, so this did not show before.
- **Fix:** a write to IP (a word or byte write to bytes 2-3 of GPR0, or a longword write of GPR0) polls like a read. On the KDB50 the port is re-initialized through BICSR NRST, so an IP write has no initialization meaning (unlike the UDA50).
- **Result:** VMS V5.5 boots from the KDB50 through the startup (date prompt, SYSTEM job terminated).
- **Question answered (2026-11-17):** the KDB50 User Guide (chapter 3) says an IP write has no effect; the KDB50 microcode listing (KDB50 microcode of 22-Apr-1988, listing of Sep 1988, Ulli's copy) shows no periodic ring scan: the idle loop (U.IDLE) reads the command ring only when a hardware POLL condition ("IP accessed") is set, and the BDA code clears that condition when it starts reading the ring. The condition is set by a BI access to the node's IP address that the board detects itself (the microcode's poll self-test sets it with a BI read of its own IP and clears it with a BI abort); it is not the BIIC write-status bit the board uses for SA. The listing does not say whether a host write sets it, but nothing else starts a poll, so VMS V5.5, which only writes IP, can only work on a real KDB50 if a write does. **Conclusion:** "a write polls" fits the listing and stays, unless Ulli decides otherwise. Also seen: after each ring interrupt to the host the microcode reads its own IP to poll again (comment "biicd goof"); SIMH does not need that so far. Tests: `tests/kdb50/v55_1.ini` - `v55_3.ini` (8200 and 8300), see `docs/KDB50_VAX8200_design.md` section 11. The `%TMSCPLOAD-E-SERVE_ERR ... MUA0: ... MUA3:, R0 status = 00000084` messages at the end of the startup are not a KDB50 matter: see case 85 (VMS parameters TMSCP_LOAD 1 with VAXCLUSTER 0).
- **Commit:** integration "RQ: KDB50: a write to IP polls like a read".
- **Found and fixed:** 2026-11-16.

### 73 — FIXED — Suspicious: KDB50 identity and polling differed from its microcode
- **Where:** `PDP11/pdp11_rq.c`, KDB50 (patch 9): `KDB_DTYPE` 0511010E (a guess), versions `RQ_HVER` 1 / `RQ_SVER` 3 for every controller, `rq_ring_int`.
- **Found in the KDB50 microcode listing** (version 19 = V2.0, 22-Apr-1988; Ulli's copy, facts only):
  - at self-test the microcode puts its version into DTYPE<31:24>: 13 hex;
  - it reports software version 19 and, as hardware version, the board revision byte DTYPE<23:16> (SET CONTROLLER CHARACTERISTICS, error log and last fail packets); step 4 sends the version modulo 16 (3, as SIMH already did) with model 18;
  - after each ring interrupt to the host it reads its own IP and so polls the command ring again (a driver may queue a command after an interrupt without touching IP).
- **Effect:** none seen with VMS V4.7 or V5.5; a driver that relies on the poll after an interrupt would stall, and the versions shown differ from a real KDB50.
- **Fix:** DTYPE 1311010E; `RQ_HVER_OF`/`RQ_SVER_OF`: 0x11/19 on the KDB50, 1/3 on the other controllers; `rq_ring_int` polls again after the interrupt on the KDB50 when the port is up.
- **Tests:** V5.5 `tests/kdb50/v55_1.ini` (8200) and `v55_3.ini` (8300), V4.7 P2 and P3: pass. The new VMS047_1.R81 runs START/CPU in its startup, which gives `%SYSTEM-F-DEVOFFLINE` on an 8200 without KA1 (not a KDB50 matter).
- **Commit:** integration "RQ: KDB50 identity and polling as in its microcode (version 19)"; patch 9 v4.
- **Found and fixed:** 2026-11-17.

### 74 — FIXED — Bug: DEBNA message responses with VMS V5.5 (DECnet start times out)
- **Reported by Ulli (2026-11-17):** VMS V5.5, DECnet start on the DEBNA: `%NCP-W-OPEFAI, Operation failure`, `%SYSTEM-F-TIMEOUT, device timeout`, `%NCP-W-UNRCMP, Unrecognized component, Circuit BNA-0`.
- **Where:** `VAX/vax_debna.c` (patch 10): `et_message` clamped every message response to the entry length of free queue 0 (the message free queue), which `et_load_pqb` read once at port INIT.
- **Cause:** VMS V5.5's ETDRIVER does not use free queue 0: its length is 0, and V5.5 allocates its message entries itself (the response goes back into the same entry). The clamp gave a negative length, so the response to WRITE PARAMETERS, WRITE SYSTEM ID and SET PTDB was never written (debug: "memory error 00 at 00000000"); VMS timed out and counted an error on ETA0. V5.5 also sets free queue 2's length only after INIT (with its first PTDB). VMS V4.7 sets all lengths before INIT and uses free queue 0.
- **Fix:** `et_load_fq_len` reads the lengths at INIT and again before each command queue is worked; a message response is clamped to the message free queue's length only when the host gave one, otherwise to the command entry's own length.
- **Commit:** integration "DEBNA: VMS V5.5 message entries and late free queue lengths"; patch 10 v2.
- **Found and fixed:** 2026-11-17.

### 75 — FIXED — Bug: DEBNA immediate datagrams (BVP opcode 3)
- **Where:** `VAX/vax_debna.c`, `et_transmit` (patch 10): opcode 3 (`OPC_DGRAMI`) was handled like opcode 1, reading a buffer list at 0x1C.
- **Cause:** VMS V5.5 sends its small frames (DECnet hellos, Ethernet loopback) as immediate datagrams: the frame (destination, source, type, data) is in the queue entry from offset 0x1C, and its end is 0x12 + the entry's length word, so the frame has LEN - 10 bytes (e.g. 0x35 - 10 = 43 for an endnode hello). Read as a buffer list, these gave garbage frames (type 7FFF to 7F-FF-7F-FF-7F-FF, 768/1024 bytes) or "transmit failed, status 13". After case 74 the circuit came up, but no adjacency: "remote node is not currently reachable". VMS V4.7 only uses opcode 1.
- **Fix:** opcode 3 sends the frame from the entry; opcode 1 keeps the buffer list.
- **Tests:** VMS V5.5 on the 8200, DECnet over the DEBNA to a MicroVAX II (`tests/debna/p55_8200.ini` with `p2.sh` v3): adjacency up, HELPLIB.HLB (5675 blocks) there and back with 0 differences, remote DIRECTORY, NCP LOOP NODE 1.2, SET HOST; line counters: about 3.4 MB each way, no failures. VMS V4.7 P2: PASS.
- **Commit:** integration "DEBNA: immediate datagrams (BVP opcode 3)"; patch 10 v2.
- **Found and fixed:** 2026-11-17.

### 76 — FIXED — Bug: a refused SET REALISM ENABLED left RQ units disabled
- **Where:** `sim_sound.c`, `snd_set_enabled`, with the devices' enable checks (`sim_sound_register_enable_check`): `PDP11/pdp11_rq.c` (`rq_rlz_enable_check`, SDI rule, patch 9 v2) and `PDP11/pdp11_tq.c` (`tb_rlz_enable_check`, KLESI-B TU81 rule, patch 11 v2).
- **Cause:** the checks ran one after the other and each applied its changes at once. On the VAX 8200 with its default RQ (UDA50A with RD54 and RX50 units) and TB set to TK70, the RQ check disabled RQ0–RQ3 with its messages, then the TB check refused the command. SET REALISM ENABLED failed, but the RQ units stayed disabled.
- **Fix:** the check function takes `t_bool apply`. SET REALISM ENABLED first runs every check as a dry run (`apply` FALSE: the RQ check works on a snapshot of its units and restores them, without messages), and runs them again with `apply` TRUE only if none refuses. A refusal now changes nothing.
- **Tests:** `tests/sound/enable_dryrun.ini` (refused: RQ0–RQ3 stay enabled; with TB a TU81: accepted, RQ0–RQ3 disabled with one message each), `tests/kdb50/sdi_rule.sh` unchanged.
- **Commit:** integration "Sound: SET SOUND ENABLED checks the devices as a dry run first"; patch 13 v1 (with the SET REALISM rename).
- **Found and fixed:** 2026-11-17.

### 77 — FIXED — Bug: SET TB ENABLE kept a TK50 TB in the realism mode
- **Where:** `PDP11/pdp11_tq.c`, `tb_reset` (patch 11 v2, KLESI-B TU81 rule).
- **Cause:** TB is disabled by default, and the realism check skips a disabled device. SET TB TK50 while TB was disabled, then SET REALISM ENABLED, then SET TB ENABLE gave an enabled TB with the TK50 type in the realism mode. ATTACH still refused it, so no TK50 could be used, but SHOW TB and the unit data said TK50.
- **Fix:** `tb_reset` (run by SET TB ENABLE and every reset) switches an enabled TB of another type to TU81 in the realism mode and says so ("TB: realism mode: TK50 replaced by TU81"). A reset cannot refuse, so this follows the SDI rule, which disables units instead of refusing.
- **Tests:** `tests/klesib/tu81_rule.ini` step 4; VMS V4.7 on the KDB50 with the TU81 on the KLESI-B in the realism mode (`tests/klesib/b1r.ini`): BACKUP to MUB0, restore, DIFFERENCES 0.
- **Commit:** integration "TQ: realism mode: SET TB ENABLE makes a TB of another type a TU81"; patch 11 v3.
- **Found and fixed:** 2026-11-17.

### 78 — FIXED — Limitation: VAX 8200 memory and VAXBI nodes fixed
- **Where:** `VAX/vax820_mem.c`, `VAX/vax820_defs.h` (Open SIMH 87eb7d5, Matt Burke's 8200 code; unchanged until patch 14).
- **What it was:** two memory controllers MCTL0 and MCTL1 at BI nodes 2 and 3, each answering with half of the memory (`SET CPU nM` up to 512M); their CSR1 size field was always all ones (0x7FF, about 512MB per board), CSR2 always 0, the BIIC CSR 0; `SHOW CPU MEMORY` printed nothing ("TODO"). The nodes of KA0 (0), KA1 (1), the memory (2, 3) and the DWBUA (4) were compile-time constants; a real 8200/8300 has the primary at node 2 and the DWBUA at node 0 (field service rules), and its memory is MS820 boards of 2, 4 or 16MB, one node each.
- **Fix (patch 14, Ulli's compromise of 2026-11-17):** twelve MS820 boards MCTL0–MCTL11 with their own type and node, `SET CPU nM` from a table, contiguous addresses, CSR1 with size and RAM type, `SHOW MCTL`, `SHOW CPU MEMORY`; every BI node configurable (`SET dev NODE=n`), new defaults DWBUA 0, KA1 1, KA0 2, KDB50 4, DMB32 5, KLESI-B 6, DEBNA 7, memory 15 down; `SHOW BI`; rules (see `docs/VAXBI_config_VAX8200_design.md`).
- **Tests:** `tests/vaxbi/` (c1.ini, mem47.ini, mem55.ini), the 8200 regression (design doc section 4).
- **Commit:** integration "VAX8200: configurable VAXBI nodes, twelve MS820 memory boards, SHOW BI"; patch 14 v1.
- **Found and fixed:** 2026-11-17.

### 79 — OPEN — Limitation: Unibus addresses shown in node 0's window
- **Where:** `VAX/vax820_uba.c`, `vax820_defs.h` (patch 14).
- **What:** the Unibus devices' addresses (DIBs, autoconfiguration) are constants in the canonical window of node 0 (`UBADDRBASE`); the DWBUA's real window follows its node (`SET UBA NODE=n`) and `ReadIO`/`WriteIO` translate. VMS and VMB are not affected (they use the real window), but with the DWBUA on another node `SHOW dev ADDRESS`, `SET dev ADDRESS=` and `SHOW UBA IOSPACE` use node 0's window (e.g. 2043F468 for the UDA50's IP, where VMS sees 204FF468 with the DWBUA at node 3).
- **Possible fix:** show and parse Unibus addresses relative to the DWBUA's window in the 8200's address display, or Unibus addresses (774500 style) for the 8200.
- **Found:** 2026-11-17.
- **2026-12-20 (fix attempt):** needs a decision on how SHOW should report the DWBUA's node addresses; not done.

### 80 — DONE (warning) — Pitfall: VMS uses at most 8 memory boards
- **Seen:** VMS V5.5 on the VAX 8200 with twelve MS820-CA (192MB, `tests/vaxbi/m192.do`): SYSGEN SHOW/ADAPTER gives the size of only 8 boards (those on the 8 lowest nodes), SHOW MEMORY/PHYSICAL_PAGES says "Main Memory (128.00Mb)" with more free pages than memory and overflowed fields (VMB's page bitmap covers the whole 192MB). The field service handbook gives the same limit for VMS V4 (8 memory controllers, 128MB on the 24-slot systems). Not a size limit: VMS V5.5 runs with 512MB on four SIMH-128MB boards.
- **Decision (Ulli, 2026-11-17):** up to 12 boards stay allowed (the 24-slot backplane takes 12); `SET MCTLn` (when a board goes in) and BOOT warn while more than 8 are present.
- **Found:** 2026-11-17.

### 81 — FIXED — Bug: KA820 interval timer at IPL 18 (VMS V5.5 SMP crashes)
- **Reported by Ulli (2026-11-18):** VAX 8300 (SET KA1 ENABLE), 8 × MS820-CA, SET REALISM ENABLED, VMS V5.5 (`300BI_128M_VMS055_001.log`): while reading SYSGEN HELP PARAMETERS the simulator stopped with `Exception in interrupt or exception, PC: 86CFAB6E (CLRQ -(SP))`.
- **Reproduced:** with Ulli's image and configuration, in the realism mode and in the normal mode with `SET THROTTLE 400K` alone, in about half of the runs: the same stop, or VMS bugcheck **SPLRELERR** ("Spinlock to be released is not owned", CPU 02, PC 86CFAC1E, spinlock at 86CFAFA0: IPL 22). Also with the build before patch 14, so not caused by it. Never at normal speed or THROTTLE 2M, also not with the processors switching every 2 instructions.
- **Analysis:** the PCs are in VMS's SMP synchronization code (spinlock acquire with its wait loop, and release). VMS V5.5 finds the running processor's per-CPU database from the interrupt stack pointer (`MFPR #4` and a mask) and treats an acquire by the owner as a nested one (only a count goes up). The lock at 86CFAFA0 has IPL 22, the clock's level in VMS. SIMH delivered the KA820 interval timer at IPL 18 (24), above that lock: a tick could interrupt the holder on the same processor, its clock code got the lock "again" as the owner, and a later release found it free. At 400K a tick comes every few thousand instructions, so it happens often; at host speed rarely.
- **Source:** KA820/KA825 Processor Technical Manual EK-KA820-TM-003, table 5-2: vector C0 "Interval timer", IPL 16 (table 5-1: VAXBI devices IPL 14-17; IPINTR, RXCD, RCX50, serial lines IPL 14; CRD 1A).
- **Fix (patch 15 `opensimh_15_ka820_clock_v1.patch`, branch `ka820-clock`):** `IPL_CLKINT` 0x16. IPL 16 is also a VAXBI device level: `eval_int` checks the clock inside the hardware level loop (after IPL 17 devices, first within IPL 16), `get_vector` takes IPL 16 as the clock only if the processor's clock is pending.
- **Diagnostic test:** DEC's generic hardcore test EVKAA, test 13.5, raises the IPL to 17 and waits for the interval timer (the 11/7xx's architectural IPL 18), so it fails with IPL 16. Decision (Ulli, 2026-11-18): IPL 16 as in the manual; `VAX/tests/vax-diag_test.ini` skips EVKAA on the VAX 8200 (EVKAB, EVKAC run and pass).
- **Tests (`tests/vax8300/smp55.ini`, `smp55_rep.sh`, Ulli's VMS055_1.R82 copy):** before the fix about 5 of 8 slow runs (THROTTLE 400K or realism mode) crashed; with the clock at IPL 16 all 8 passed (4 × THROTTLE 400K with the clock change alone; with patch 15: 3 × THROTTLE 400K, 1 × realism mode). Also with patch 15: VMS V4.7 8300 `tests/kdb50/p4.ini` (with the clock change), VMS V5.5 8300 `tests/kdb50/v55_2.ini` (with the clock change), VMS V5.5 8200 `tests/kdb50/v55_1.ini`, VMS V4.7 `tests/dmb32/p3.ini` (UDA50 behind the DWBUA, printer files identical to patch 14), the 8200 diagnostics EVKAB and EVKAC.
- **Found and fixed:** 2026-11-18.

### 82 — FIXED — Bug: IPIR replaced pending inter-processor interrupts
- **Where:** `VAX/vax820_bi.c`, `WriteIPR`, MT_IPIR (patch 7; patch 14 added the node to processor mapping): `ipir = 0`, then the target bits (before patch 14 `ipir = val`).
- **Problem:** a write of IPIR sends an IPINTR to the nodes in its mask; it does not cancel anything. SIMH replaced the pending requests, so a request the other processor had not yet taken was lost when a processor sent its own.
- **Effect:** none seen: a counter in the VMS V5.5 SMP runs of 2026-11-18 (case 81) found no such loss. Found while looking for case 81.
- **Fix (patch 15):** requests are added; a request is cleared when its processor takes the interrupt or writes its PCSR (as before).
- **Found and fixed:** 2026-11-18.

### 83 — FIXED — Bug: SEND with a long string overflows SIMH's stack buffers
- **Where:** `scp.c`, `send_cmd`: the quoted string is copied into `char gbuf[CBUFSIZE]` (`get_glyph_quoted`) and decoded into `uint8 dbuf[CBUFSIZE]` (`sim_decode_quoted_string`) without a length check. `CBUFSIZE` is `128 + PATH_MAX` (4224 on Linux).
- **Seen (2026-11-18):** a test script typed a 5 KB DCL file into VMS with one `expect ... send "..."` action: `*** stack smashing detected ***: terminated`, the simulator died. Plain Open SIMH has the same code.
- **Workaround:** split long texts into several SEND actions below 4 KB (each EXPECT rule triggered by the echo of the previous part).
- **Possible fix:** check the length in `get_glyph_quoted`/`send_cmd` and refuse too long strings ("String too long"), or allocate the buffers dynamically.
- **Found:** 2026-11-18 (test of `tests/dmb32/dmb_trib.com`).
- **Fixed (2026-12-20):** commit a59e1f23, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): SEND refuses a string of CBUFSIZE or more with a message ("SEND string too long ... split it").

### 84 — FIXED — Bug: DMB32 sync line as DDCMP tributary (VMS V5.5) did not come up
- **Reported by Ulli (2026-11-18):** VAX 8200, VMS V5.5, DECnet line/circuit DMB-0 as DDCMP tributary 4 (`tests/dmb32/dmb_trib.com`), on a multipoint line with a VAX-11/780 DMP11 as control station (VMS V4.7, line DMP-0 `DDCMP CONTROL`, circuits DMP-0.2/.3/.4). The TCP links are up; tributary 2 (another VAX-11/780 with a SIMH DMP11) works on the same line; circuit DMB-0 stays `on -starting`.
- **What the logs show** (`SET DMB DEBUG=SYNC;PXMT;PRCV;REG;MDM` on the 8200, `SET DMP DEBUG=INFO;WARN;CONNECT;DATASUM` on the 780):
  - the control station sends STRT (select) to tributary 4 on its drop line 1; SIDRIVER answers STACK (select); the control station switches to Run ("Tributary 4 answers on drop line 1"), sends ACK with the select flag and data message 1 (12 bytes, DECnet routing init) without select (the tributary holds the line);
  - the DMB32 receives both with good CRCs and completes them to SIDRIVER, which only re-arms its receive buffers;
  - SIDRIVER then sends nothing (no ACK of data message 1, no routing init, nothing returning the select); after about 5 s it aborts both receive buffers (error 61), resets the line (LPR1 LINE.RESET) and starts over with STRT, about every 10 s; the control station returns tributary 4 to Halt on that STRT.
- **How SIDRIVER sets up the DMB32 as a tributary** (DMB32 User Guide EK-DMB32-UG-001, 3.3.34, 3.3.35, 3.3.42): LPR1 = 00040E09 (RX.ENABLE, **RX.PRIMARY = 1: secondary station**, 2 sync characters), LPR2 protocol 0 (DDCMP), **RTS (LPR2 bit 4) raised before each transmission and dropped after it**, LPR3 = 00040096 (SYNC.CHAR 96, **ADDRESS1 = 04**, the tributary address for address matching). Modem inputs constant B3 (Rx clock, Tx clock, CTS, DCD, DSR); LPR1 MODEM.SUPPRESS clear.
- **SIMH:** the DMB32 sync line keeps LPR1 RX.PRIMARY and LPR3 ADDRESS1/2 but does not act on them (no secondary station behaviour, no address matching), and its modem inputs do not follow RTS. The User Guide names the bits but does not describe what the hardware does in DDCMP secondary mode. Point-to-point DDCMP on the same line works (patch 12).
- **Cause (found by tracing SIDRIVER, VMS V5.5):** the DMB32 hardware itself does nothing for DDCMP multipoint (it ignores the select flag; DMB32 Technical Description EK-DMB32-TD-001, 2.7.2.3 and 2.7.2.5); SIDRIVER does it in software. SIDRIVER received the ACK and data message 1 correctly and passed the data to DECnet, but its transmit routine only queues a message to the DMB32 in line states that allow transmitting. As a tributary it drives an RTS/CTS handshake through a modem state machine (UCB offset 219, next state chosen from the LPR2 modem inputs): idle → RTS on → wait for CTS on → transmit → RTS off → **wait for CTS off** → idle. SIMH kept CTS on all the time, so after its first transmission (the STACK) SIDRIVER stayed in the "wait for CTS off" state, never sent DECnet's reply, and restarted the line after 5 s.
- **Fix (patch 16, `opensimh_16_dmb32_trib_v1.patch`, branch `dmb32-trib`):** while the sync line is up (connected or looped), CTS follows RTS (LPR2 bit 4), as with a modem or a null-modem cable. A write of LPR2 updates the inputs immediately, and a CTS change posts a modem status entry in SBUF (unless LPR1 MODEM.SUPPRESS is set). Point-to-point operation keeps RTS on and is unchanged.
- **Tests:** VAX 8200, VMS V5.5, tributary 4 (`tests/dmb32/dmb_trib.com`) against a VAX-11/780 VMS V4.7 DMP11 control station: circuit up (event 4.10, adjacency 1.2), `NCP LOOP NODE 1.2 COUNT 20 LENGTH 500`, DIRECTORY and COPY to the 780; no circuit downs, no selection timeouts. DMB32 point-to-point against a MicroVAX II DMV11 (`tests/dmb32/p4.sh`): PASS.
- **Note for file specs:** RMS does not accept `1.2::`; use the node name or `1026::` (area 1 × 1024 + 2).
- **Found:** 2026-11-18.

### 85 — DONE (no SIMH change) — Pitfall: %TMSCPLOAD-E-SERVE_ERR at the VMS V5.5 startup
- **Reported by Ulli (2026-11-18):** VAX 8300, VMS V5.5 (VMS055_1.R82), KLESI-B (TB) with four TU81 units, VAXBI-only: at every startup `%TMSCPLOAD-E-SERVE_ERR, error serving device MUA0:, R0 status = 00000084`, the same for MUA1-MUA3. The tapes work.
- **Checked:**
  - the same with a tape attached to MUA0, and on the MicroVAX II with a TK50 on the TQ (the same disk): not the KLESI-B, the TU81 or the 8200;
  - no TMSCP command reaches the controller while the messages appear (`SET TB DEBUG=TRACE;REQ;RSP`): VMS refuses before any I/O;
  - status 84 is SS$_DEVOFFLINE. It comes from SYS$SYSTEM:CONFIGURE.EXE (the cluster configure process), from the routine that hands a tape to the TMSCP server: it returns DEVOFFLINE when the TMSCP server is not loaded (its system pointer is 0);
  - the system has **TMSCP_LOAD 1 and VAXCLUSTER 0** (MSCP_LOAD 0, no cluster interconnect). TMSCP.EXE is cluster code (class CLUS, like SYS$CLUSTER.EXE and MSCP.EXE), which SYSBOOT loads only when the cluster code is loaded; with VAXCLUSTER 0 it is not. CONFIGURE's start-up call does not load the server, skips the "enabled automatic tape serving" message, but returns with a success status left in R0, so the serving AST still runs and every tape gets DEVOFFLINE. VMS behaviour, independent of SIMH.
- **Fix (VMS side):** TMSCP_LOAD 0 (a TMSCP server is only useful in a VAXcluster). Checked with a conversational boot (`BOOT KDB0/R5:1`, `SYSBOOT> SET TMSCP_LOAD 0`, `CONTINUE`): no TMSCPLOAD messages, MUA0-MUA3 online. Permanently (Ulli, the proper way): `TMSCP_LOAD = 0` in SYS$SYSTEM:MODPARAMS.DAT, then `@SYS$UPDATE:AUTOGEN GETDATA GENPARAMS` and `@SYS$UPDATE:AUTOGEN SETPARAMS REBOOT`. A MODPARAMS.DAT entry alone does nothing until AUTOGEN runs; a SYSGEN `WRITE CURRENT` alone would be overwritten by the next AUTOGEN. Serving tapes would need the node in a cluster (VAXCLUSTER 2), which is not wanted here.
- **Also corrected:** case 72 attributed the messages to empty TK50 drives.
- **Found:** 2026-11-18.

### 86 — OPEN — Suspicious: turning the DMB-0 circuit off logs a circuit fault
- **Seen (2026-11-19, `tests/dmb32/p4g_8200.ini` with VMS V4.7 and the backported SIDRIVER, `p4h_8200.ini` with VMS V5.5):** `NCP SET CIRCUIT DMB-0 STATE OFF` on a running point-to-point circuit logs `DECnet event 4.7, circuit down, circuit fault` with the reason `Line synchronization lost`, not an operator stop. Turning the line and circuit on again brings the circuit up; the data transfers afterwards are clean.
- **Same with both VMS versions**, so it comes from SIDRIVER's handling of the stop together with the SIMH DMB32, not from the backport. When the circuit is turned off, SIDRIVER aborts its receive and transmit buffers (DMA abort in TLNCTRL/RLNCTRL). The SIMH DMB32 completes them with the host abort error code (61, as in the User Guide). The driver may report that to DECnet as a line error.
- **Open question:** what a real DMB32 reports in SBUF for an aborted buffer, and whether SIDRIVER then logs the same event. Not checked: no real hardware and no V5.5 SIDRIVER sources.
- **Effect:** a misleading event in the operator log when the operator stops the circuit; nothing else. `tests/dmb32/p4.sh` v3 accepts a circuit fault right after `STATE OFF`.
- **Found:** 2026-11-19 (SIDRIVER backport to VMS V4.7).
- **2026-12-20 (fix attempt):** what a real DMB32 does when the circuit is turned off is not known; not changed.

### 87 — FIXED — Limitation: the TS ON-LINE switch was not visible
- **Reported by Ulli (2026-11-19):** VAX 8300, realism mode, `SET TS ENA`, `ATT TS sidriver47.tap`, `SET TS LOAD`. VMS V4.7 `MOUNT/OVERRIDE=IDENTIFICATION MSA0:` answered `%MOUNT-I-OPRQST, Please mount device _MSA0:`; with the TK50 (TQ0) it worked.
- **Reproduced** (`ts1.ini`): `SET TS LOAD` threads the tape to BOT but leaves the transport off-line, as on a real TS04/TS05, where ON-LINE is a separate switch. That is intended (sound patch v16 and later, `HELP TS`: "SET TS ONLINE ... loads the tape first if needed"). `SET TS ONLINE` while MOUNT waits completes the mount (`%MOUNT-I-RQSTDON ... mount completed successfully`), and COPY MSA0: then reads the 49 blocks. But `SHOW TS` showed only the reel, and `SET TS LOAD` said nothing about the switch.
- **Fix (patch 17, `opensimh_17_ts_online_v1.patch`, branch `ts-online`, Claude's own code):** in the realism mode `SHOW TS` ends the reel line with `, on-line` or `, off-line`, and `SET TS LOAD` reports `TS: tape loaded, the transport is off-line (SET TS ONLINE)`. The normal mode is unchanged.
- **Note for tapes without labels:** use `MOUNT/FOREIGN` (with `/BLOCKSIZE=512/RECORDSIZE=512` for a file copied block by block), not `/OVERRIDE=IDENTIFICATION`.
- **Tests:** `ts2.ini` (console: LOAD, SHOW, ONLINE, SHOW, OFFLINE, SHOW); VMS V4.7 on the VAX 8300 in the realism mode (`ts1.ini`): MOUNT, then ONLINE, mount completes, COPY.
- **Found and fixed:** 2026-11-19.

### 88 — FIXED — Bug: multipoint MOP messages carried DDCMP address 1
- **Where:** `PDP11/pdp11_dmc.c` `dmp_mp_send_session()` (patch 1): for maintenance (DLE) messages the tributary address was not put into the DDCMP header; `ddcmp_build_maintenance_packet()` sets address 1.
- **Effect:** a multipoint DMP11/DMV11 control station's MOP messages for tributary n went out with address 1. The receiving emulated station routes every message by its address (`dmp_mp_receive()`), so only tributary 1 got them; with several tributaries on a hub they went to whichever drop answered as 1. A DMV11 tributary must find its own address (and password) in the control station's Enter MOP Mode message (EK-DMVQM-UG-003 4.7.1).
- **Fix (patch 18, `opensimh_18_dmv11_boot_v1.patch`, branch `dmv-boot`):** the tributary address goes into every message of a session, maintenance messages included. Point-to-point is unchanged (address 1).
- **Not tested with VMS yet** (multipoint MOP, e.g. `NCP LOOP CIRCUIT` on a tributary circuit).
- **Found and fixed:** 2026-11-20.

### 89 — OPEN — Limitation: the DMV11 unit number for booting is not passed on
- **Where:** `PDP11/pdp11_dmc.c`, DMV11 primary MOP boot (patch 18).
- **What:** E101 SW2 selects unit 0 or 1 "for booting", so that the loaded program can tell which of two DMV11s booted it (EK-DMVQM-UG-003 Table 2-6, 4.7.4). The manual does not say how the program learns it (a register, a CSR, a MOP field). `SET DMVn BOOTUNIT` keeps and displays the switch only.
- **Needed:** the DMV11 technical manual or a program that uses it (e.g. a DECnet-11 secondary loader for the DMV11).
- **Found:** 2026-11-20.
- **2026-12-20 (fix attempt):** the manual's description of how the unit number reaches the loader is needed; not available.

### 90 — FIXED — Suspicious (cosmetic): SHOW DMV0 says DMP0 in the PDP-11 simulator
- **Seen:** `pdp11`, `SET CPU 11/73`, `SET DMV ENABLE`, `SHOW DMV0` → `DMP0    not attached, peer=unspecified, ...`. `SHOW DMV` names the device correctly.
- **Cause (likely):** the DMP and DMV devices share their units (`dmp_units`, see the comment at `dmp_dev`); SCP finds the DMP device first when it names a unit. Only the PDP-11 simulator has both devices.
- **Effect:** cosmetic.
- **Found:** 2026-11-20 (DMV11 switch work).
- **Cause (confirmed):** `sim_uname()` names a unit after `find_dev_from_unit()`, which takes the first device in the device list that has the unit (DMP) and caches it in `uptr->dptr` and `uptr->uname`.
- **Fix (patch 21, branch `dmp-dmr-boot`):** `dmc_reset()` sets `dptr` and the name of every shared unit (lines, polling and timer unit) to the device in use: DMP on a Unibus, DMV on a Qbus. A `SET CPU` that changes the bus resets the devices and so renames the units.
- **Tests:** PDP-11 `SET CPU 11/73`, `SET DMV ENABLE`, `SHOW DMV0` → `DMV0 ...`; then `SET CPU 11/70`, `SET DMP ENABLE`, `SHOW DMP0` → `DMP0 ...`; MicroVAX II `SHOW DMV0` and VAX-11/780 `SHOW DMP0` name their own device.
- **Fixed:** 2026-11-22.

### 91 — OPEN — Suspicious: outgoing PEER connection to a plain TCP listener reported as failed
- **Seen (Claude's workspace, 2026-11-20):** a DMV11 line with `PEER=127.0.0.1:21001` (and also `localhost`) connected to a Python script listening on that port. The script accepted the connection, but the simulator logged `tmxr_poll_conn() - Outgoing Line Connection to 127.0.0.1:21001 failed` and closed it, again on every retry. A connection from the script to the simulator's ATTACH port works.
- **Possibly:** `sim_check_conn()` sees the socket in the exception set of `select()`, or `getpeername()` fails. It could also be the workspace's network setup. SIMH-to-SIMH pairs work, because each side also accepts the other's incoming connection.
- **Effect:** none for SIMH pairs; test scripts connect to the ATTACH port instead (`tests/dmv11_boot/`).
- **Found:** 2026-11-20, not investigated.
- **2026-12-20 (fix attempt):** not reproduced: an outgoing connection made with sim_connect_sock_ex and checked with sim_check_conn against a Python listener succeeds (127.0.0.1 and localhost; test harness in the workspace). The closes seen with a DZ or DMC line without DTR are by design (ATTACH tests the destination and closes it while DTR is off).

### 92 — FIXED — Bug: DDCMP maintenance messages never completed for the host (also in upstream Open SIMH)
- **Where:** `PDP11/pdp11_dmc.c`, `dmc_complete_transmit()`; the same code is in upstream Open SIMH 87eb7d5.
- **What:** a sent transmit buffer of type `TransmitData` always went to the ack-wait queue. A DDCMP maintenance message (DLE, MOP) has no sequence number and is never acknowledged, so it stayed there: the host never got the transmit completion.
- **Seen:** VMS V4.7 on a MicroVAX II, DMV11 circuit DMP-0, `NCP LOAD NODE PDP` and `NCP TRIGGER NODE PDP`: the DMV sent Enter MOP Mode, the PDP-11's DMV11 answered with Request Program, VMS put it in a receive buffer, but NCP hung. The debug log showed `ACKW:1` from the Enter MOP message on.
- **Fix (patch 18 v2, commit 70290323 on `dmv-boot`):** a sent maintenance message goes straight to the completion queue. Afterwards VMS answered the Request Program with a Memory Load with Transfer Address and the PDP-11 program ran.
- **Also affects:** `NCP LOOP CIRCUIT` over a DMC11/DMR11/DMP11/DMV11 (not re-tested yet; the DMF32 has its own code and worked before).
- **Found and fixed:** 2026-11-21.

### 93 — OPEN — Suspicious: two DMV11s that both have PEER keep reconnecting
- **Seen (2026-11-21):** MicroVAX II (VMS V4.7) `SET DMV0 PEER=127.0.0.1:21202`, `ATTACH DMV0 21201`; PDP-11/73 `SET DMV0 PEER=127.0.0.1:21201`, `ATTACH DMV0 21202`, remote load detect on. The PDP-11 log had nine "Outgoing Line Connection ... established", each followed shortly by `tmxr_close_ln()`; the VMS log had crossing incoming connections ("aborting outgoing line connection attempt"). The Enter MOP Mode message never arrived.
- **Possibly:** the DTR drop of each VMS master clear closes the line, and then both sides connect to each other at the same time.
- **Workaround:** `PEER` on one side only. Without `PEER` on the PDP-11 (it only listens) the line was stable in every run.
- **Found:** 2026-11-21, not investigated.
- **2026-12-20 (fix attempt):** needs two simulators running VMS under host load; not attempted.

### 94 — OPEN — Suspicious: "fatal hardware error" at SET LINE DMP-0, once
- **Seen (2026-11-21):** VMS V4.7, MicroVAX II with DMV11 (`SET DMV DEBUG=INFO;WARN;CONNECT;MODEM`), `@SYS$MANAGER:STARTNET` while a PDP-11 simulator ran on the same host: `%NCP-I-NMLRSP, listener response - Operation failure`, `%SYSTEM-F-ABORT, abort, fatal hardware error`; then the circuit was unknown. The debug log ended with "DMV8: Master clear". Four other runs (two of them with `REG;CMD` debug) started the line normally.
- **Possibly:** a timing dependency in the master clear/RUN handshake under host load.
- **2026-11-21:** case 97 shows how a fully loaded host makes asynchronous completions arrive within very few simulated instructions; this case was also seen only with two simulators running without IDLE, so it may be the same kind of timing problem. Not seen with `SET CPU IDLE=VMS`.
- **Found:** 2026-11-21, not investigated.
- **2026-12-20 (fix attempt):** needs two simulators running VMS under host load; seen once; not attempted.

### 95 — DONE — Finding (not SIMH): two slips in remwrt.mac
- **Where:** `remwrt.mac` (Lee Gleason, rsx11.blogspot.com, January 2024), as Ulli sent it.
- **Line 728:** `mov #^X8000,b.eol` has no `(r5)`. It assembles to `MOV #100000,14` (PC-relative), so it writes 100000 into location 14, the BPT vector, instead of the buffer descriptor. The neighbouring lines use `b.sw1(r5)` and `b.sw2(r5)`.
- **Line 1411-1413:** `crlf: .byte 13, 15` with the comments "line feed" and "carriage return". The default radix is octal, so 13 is VT, not LF (12): every new line on the console is VT CR.
- **Effect:** on a console, lines are not advanced by LF; the BPT vector is overwritten. Possibly what the blog's warning about the console output refers to.
- **Seen (2026-11-21):** remwrt loaded over the DMV11 by VMS V4.7 (`SET DMV0 PROGRAM=SYSTEM`, patch 18 v3) printed its banner and prompt all on one console line.
- **Found:** 2026-11-21.
- **Closed (2026-12-20):** not a SIMH bug (remwrt.mac); documented (decided by Claude, for review).

### 96 — DONE — Finding (not SIMH): macro11 v0.3 cross assembler
- **Where:** github.com/shattered/macro11 v0.3, used to assemble remwrt.mac (Ulli allowed it).
- **Local labels:** 5-digit local labels such as `10000$` give "Bad branch target" by default; `-ysl 8` (symbol length 8) fixes it.
- **Hex numbers:** `^X0FF` (hex starting with a digit) was read as the global symbol `0FF`. Fixed locally in `parse.c` (hex digit check before the numeric branch); the diff is in `tests/dmv11_vmsload/macro11_v0.3_local.diff`.
- **Strings:** `.ASCIZ <15><12>/TEXT/` (valid MACRO-11: bytes in angle brackets, then a delimited string) is read as the expression 12 divided by the symbol `TEXT`. Not fixed; worked around with separate `.BYTE` and `.ASCII` lines.
- **Found:** 2026-11-21.
- **Closed (2026-12-20):** not a SIMH bug (macro11); documented (decided by Claude, for review).

### 97 — FIXED — Bug: VMS V4.7 boot freezes when an MSCP read completes too fast
- **Seen (2026-11-21, Claude's workspace, DMV11 regressions):** two `microvax2` simulators (VMS V4.7, copies of VMS047.R81) started together. After `PLEASE ENTER DATE AND TIME` is answered, one node (sometimes both) prints nothing more; SIGINT shows PC 80008B1F (`BRB 80008B1F`, the VMS null loop). Not the DMV11: also without a DMV11, with the build before patch 18, and with plain Open SIMH 87eb7d5.
- **Reproducible on one node:** `SET NOASYNCH` (synchronous disk I/O) freezes every boot at the same place, without a second simulator (`/home/claude/vmsreg/single.py`; upstream 87eb7d5 too).
- **State at the freeze** (`hangprobe.py`, VMS symbols from SDA on a healthy node): the clock runs and its interrupts are taken (about 100 ticks/s acknowledged), the system time advances, no Qbus interrupt is pending, the console terminal is idle (TTO DONE, IE), the MSCP rings are empty (every command slot host-owned, every response slot controller-owned, no packets busy). The only process besides NULL and SWAPPER, PID 00010002 (SYSINIT), is in MWAIT with resource 1 (RSN$_ASTWAIT, "RWAST"); nothing is computable, so VMS idles for ever.
- **The trigger** (RQ `TRACE;REQ` debug, frozen and healthy boot compared): both boots issue exactly the same 535 MSCP commands. The 535th is `READ lbn=34113 bc=F000` (60 KB): LBN 34113 is block 2 of **F11BXQP.EXE** (the Files-11 XQP), read again after the date. In the healthy boot (asynchronous I/O) its response comes about 2,800 instructions after the poll and VMS goes on with `READ lbn=94CF`; in the frozen one (synchronous) it comes about 200 instructions after the poll, and VMS never issues another command.
- **Timing threshold:** with `SET NOASYNCH`, `DEP RQ XTIME 200` (the default) freezes, 400 and 1000 boot normally. With asynchronous I/O (the default build) the completion time in instructions depends on the host: when both host cores are busy (two simulators without IDLE on the 2-core workspace), the CPU thread gets so little time that the I/O thread's completion arrives within a few hundred simulated instructions, hence the occasional freezes; `SET CPU IDLE=VMS` frees the host and they disappear.
- **Cause:** a timing assumption in VMS V4.7 (MicroVMS) when SYSINIT reads the XQP image: a response within a few hundred instructions of the poll is never possible on a real RQDX3/UDA50 (milliseconds), but SIMH's default RQ timing (`QTIME` 100, `XTIME` 200 instructions) allows it. The VMS code that misses the completion was traced on 2026-12-09, see **Traced** below.
- **Workarounds:** `SET CPU IDLE=VMS` (the usual setting anyway), or a slower RQ: `DEP RQ XTIME 1000`. Not affected: the realism mode, which gives the RQ real drive times.
- **Possible fix (decision for Ulli):** raise the RQ's default `XTIME` (e.g. 1000 instructions, still far below real hardware) or make the minimum completion time per transfer larger; would affect every simulator with an MSCP controller.
- **Fix (patch 19, `opensimh_19_rq_xtime_v1.patch`, branch `rq-xtime`, Ulli's decision):** `RQ_XTIME` 1000 instructions on the VAX (was 200; the PDP-11 keeps 500). `rq_io_complete()` schedules a completion not before `iostarttime + XTIME`, so this is also the minimum with asynchronous I/O.
- **Tests:** SET NOASYNCH 3 of 3 boots (before 0 of 3); two simultaneous boots without IDLE 10 of 10 (before about half froze); with SET NOASYNCH 6 of 6 (before 0 of 6). Disk regressions: RA console tests ra1-ra7 and RC25 c1, c2, c4, c5, c6, c10 give the same results as the build before (c6 only differs in a `?53` self-test error of case 22, on the old build at another place); RA VMS test N1, RX50 VMS test vms1 (both diskettes mounted, 0 differences); DMV11/DMP11 pair runs.
- **Found and fixed:** 2026-11-21.
- **Traced (2026-12-09, Claude's workspace, plain Open SIMH 87eb7d5 plus logging/injection hooks in `pdp11_rq.c`, branch `case97-inj`, test build only):**
  - **Reproduction:** on the uploaded `VMS047.R81` and `VMS047-1.R81` the old setting (`SET NOASYNCH`, `XTIME` 200) no longer froze (20 boots; on these disks the XQP read is the 387th MSCP command, not the 535th). With `SET NOASYNCH` and `DEP RQ QTIME 1` + `DEP RQ XTIME 1` (and `QTIME 10` + `XTIME 1`) every boot freezes the same way: after the date, PC 80008B1F. `QTIME` or `XTIME` 50 or more booted normally on these disks.
  - **When the response arrives:** in both freezes the response to `READ lbn=8541 bc=F000` was taken while SYSINIT was still running: once at PC 80218A22, IPL 8 (the port driver, right after its poll of IP at 80218A17), once at PC 80005FE1, IPL 2 (inside `MMG$RESRCWAIT`). In healthy boots the CPU is already in the null loop when the command arrives.
  - **What SYSINIT waits for** (frozen system at `sim>`, `EXAMINE -V`, offsets and symbols from SDA with SYSDEF.STB/SCSDEF.STB on a healthy V4.7 node; script `probe.py`): SYSINIT (PCB 801E98F0, PID 00010002) is in MWAIT, EFWM 1 (`RSN$_ASTWAIT`, shown as RWAST), DIOCNT 18 = DIOLM, ASTCNT 24, PCB$V_ASTPEN clear. Its AST queue holds one entry: the IRP 802B37A0 of the 60 KB read itself, queued as a special kernel AST (RMOD 80, KAST routine 8001AA8F). The IRP is complete: function 000C (`IO$_READPBLK`), byte count F000, IOST1 F0000001 (SS$_NORMAL, F000 bytes). The I/O post queue is empty, the DUA0 UCB queue and the CDDB queues are empty. So the read completed normally and its completion AST is queued; only the wake-up is missing.
  - **The VMS code** (SDA `EXAMINE/INSTRUCTION`, saved PC 8001AA34 at IPL 8, R7 = the IRP): an MMG paging-read loop just after `MMG$RET_BYT_QUOTA` (+08E..+0C2). It builds and queues the read with `JSB EXE$BLDPKTSWPR` (KAST routine `MMG$RET_BYT_QUOTA+109`), then, at IPL 2, puts the process into the resource wait without looking first (`MOVL #1,R1`, `JSB MMG$RESRCWAIT`: EFWM = 1, INSQUE into `SCH$GQ_MWAIT`), raises IPL to 8 and waits (`JSB MMG$SVPCTX` → `SCH$WAITM`). Only after a wake-up does it scan its own AST queue for the IRP; if the IRP is there it lowers IPL to 2 so the AST runs.
  - **Cause:** a lost wake-up. If the read completes between `EXE$BLDPKTSWPR` and the process entering the MWAIT queue, I/O post processing queues the AST to the *current* process: there is nothing to wake, and the AST cannot be delivered at IPL 2. SYSINIT then puts itself into MWAIT for an event that has already happened, and nothing reports it again. On a real RQDX3/UDA50 the read takes milliseconds, far longer than these few dozen instructions, so VMS V4.7 never meets this. In SIMH the response comes QTIME + XTIME instructions after the command; the freeze needs the path from the port driver's poll to the IPL raise to be longer than that. On the earlier disk state that happened with the old 300 instructions; why the path was longer there (an interrupt in the window would lengthen it) was not checked.
  - **Revival from `sim>`** (tested): call `SCH$RAVAIL` (resource available) for resource 1 from the null loop: `DEPOSIT -V 80000C3C 80008B1F` (return address, the null loop), `DEPOSIT SP 80000C3C` (SP was 80000C40), `DEPOSIT R0 1`, `DEPOSIT PC 8000AE75` (`SCH$RAVAIL`), `CONTINUE`. SYSINIT became computable, found its IRP, and the startup procedure ran to `job terminated`; login and `SHOW SYSTEM` work. The addresses are those of this VMS V4.7 system (SP from `EXAMINE SP` at the freeze).
  - **Consequence for the fix:** patch 19 (`XTIME` 1000) keeps the response well outside this window; any MSCP timing that can answer within a few hundred instructions of the poll can freeze VMS V4.7 here.
  - **Not useful:** a forced crash dump (PC FFFFFFFF, PSL 041F0000) bugchecks correctly, but the dump was not written to `SYSDUMP.DMP` (SDA found only an old 16 MB dump); not investigated.

### 98 — FIXED — Test script: ratest.py realism tests predate the SDI rule
- **Where:** `tests/ra/ratest.py` (v4 or older), tests R1, U1, T1.
- **Seen (2026-11-21, disk regressions for patch 19):** R1, U1 and T1 log `%SIM-ERROR: Unit disabled: RQ0` / `RQ1` many times; VMB then cannot boot, and the script goes on typing DCL lines at `>>>` (T1 waited for ever). N1 (normal mode) passes. The build before patch 19 (`old18`) gives exactly the same R1 log (28 "Unit disabled" lines), so it is the script, not the RQ change.
- **Cause (likely):** the SDI rule of 2026-11-16 (case 68) disables unattached non-SDI units at SET REALISM ENABLED; the console tests ra1 and ra5 were adapted then (`SET RQn ENABLED` before giving a unit an RA type), ratest.py's generated .ini files were not.
- **Needed:** adapt ratest.py like ra1/ra5 (enable each unit again before `SET RQn RA81`, one at a time).
- **Found:** 2026-11-21.
- **Fixed (2026-12-20):** notes branch: ratest.py v4 (SET RQn ENABLED before each RA type). The same gap was found in 21 more realism .ini scripts (ra2, ra4, c5, rl02_8600 vms2/vms3, rx01 vms5, rx02 vms1/vms3, rx50 stab2/vms2, rx50_8200 stab3/vms2, sound d1, ts11 sp1, tu58 connect1/vms2/vms4/vms5/vms6, vax8300 mp2/reboot1) and in ts11/tstest.py (P1, E1, R1, Q1) and broken_saveset.py (realism: also a KDA50); all adapted. ra5, c10 and rx50 c2 test the rule itself and stay as they are. rx02/vms3 passes again (2 volumes mounted).

### 99 — FIXED — Limitation: DMC11 line unit switches and remote load detect
- **Where:** `PDP11/pdp11_dmc.c`, lines of the DMC device with `TYPE=DMC`.
- **What:** the DMC11 IPL microprocessor maintenance manual (EK-DMCMP-MM-001) says that the line unit (M8201/M8202) has two 8-switch packs read by the microcode (IBUS registers 15 and 16) whose meaning the microcode defines, and that on an Enter MOP Mode with the right password (4 equal bytes after code 6) the DMC11 either triggers a ROM bootstrap with an offset, starts a down-line load itself (INIT, CPU in a tight loop, Request Program 8,12,1, Memory Load with Transfer Address) or passes the message on, depending on these switches. Which switch means what is not in the uploaded manuals.
- **Now:** `SET DMCn PASSWORD/BOOTOFFSET/PROGRAM` and `SHOW DMCn SWITCHES` refuse on a DMC11 with "The DMC11 line unit switches are not simulated (SET DMCn TYPE=DMR for a DMR11)"; the DMR11 (`TYPE=DMR`) has its switches and boot.
- **Needed:** a DMC11 line unit manual (or the DMC11 user's guide) with the meaning of switch packs 2 and 3; Ulli will upload one.
- **Found:** 2026-11-22.
- **What the line unit manuals say** (EK-DMCLU-OP-001 and EK-DMCLU-MM-001, uploaded 2026-11-22; scanned, read with OCR): switch pack no. 2 is register 15 (E87 on the M8201, E90 on the M8202), no. 3 is register 16 (E88 / E91); both are shipped all OFF (377); they serve the down-line loading, and the microcode (the microprocessor manual, chapter 3) decides their meaning. Neither manual has a bit table.
- **Which pack is which:** the DMC11 diagnostic MAINDEC-11-DZDMG-C-D (CROM and jump tests, bitsavers) reads the packs with two microinstructions, 320 named the line number switch and 340 the BM873 address; 320 and 340 address IBUS registers 15 and 16. Its configuration table keeps them as "switch pack 1 (DDCMP line number)" and "switch pack 2 (BM873 boot address)". So register 15 (pack no. 2) is the value repeated in the Enter MOP Mode message, the password, and register 16 (pack no. 3) the boot ROM offset; the microprocessor manual (3.4.11) calls it an 8-bit word offset. This is the same assignment as on the DMR11 (E134 = register 15 password, E121 = register 16 offset).
- **Not documented:** which switch setting makes the DMC11 start the ROM, load the system itself (the later microcode: INIT, tight loop, Request Program 8,12,1, Memory Load with Transfer Address) or pass the message on.
- **Fix (patch 21 v2, branch `dmp-dmr-boot`, commit 88102133):** the DMC11 is a board of the shared model: `SET DMCn PASSWORD=n`, `BOOTOFFSET=n` (octal; both 377 by default, as shipped), `PROGRAM`, `SHOW DMCn SWITCHES`, registers `SP2`, `SP3`. Password 377 passes the message on. With another password, an Enter MOP Mode with four matching password bytes starts the boot ROM at 173000 + 2 × offset if one answers there (power-fail vector, as the DMR11), otherwise the DMC11 loads the system itself with Request Program `08 0C 01` (MOP device type 12; with `PROGRAM` other than SECONDARY the program type is added). The same rule as Ulli's decision for the DMR11.
- **Tests:** `tests/dmv11_boot/` R3 (defaults 377/377, word offset 010 = 173020), R4 (DMC11 loads the test program itself, wrong password first), R5 (DMC11 with a ROM at 173000, offset 010 words: CPU restarted at 173020); T1-T6, P1-P4, R1-R2 unchanged: PASS. VAX-11/780: SHOW DMC0 SWITCHES works, the boot switches are refused.
- **Fixed:** 2026-11-22.

### 100 — OPEN — Limitation: DMR11/DMP11 boot details not modelled
- **Where:** `PDP11/pdp11_dmc.c`, patch 21.
- **What is not modelled:**
  - the DMR11's answers to an Enter MOP Mode that is not a boot (wrong password, password 377, bad CRC; EK-DMR11-UG-002 Table 3-8: halted or initialized no action; running: halt and report a maintenance message; maintenance mode: a CRC error is counted). In the simulation such a message goes the normal way (the DDCMP engine's maintenance message handling), or is dropped while the host gives no receive buffer;
  - the guide's remark that only DMR11s at the first two unit addresses can use the bootstrap (the M9301-YJ offsets 356/374 are for units 0 and 1); the simulation boots any line;
  - the BSEL1 lockout switch (M8207 E85 SW1 on the DMP11/DMR11, M8200 E76 SW9 on the DMC11): with it OFF the maintenance functions are inhibited and the run bit stays set; the simulation behaves as with lockout off;
  - the DMC11's own load initializes all Unibus peripherals (INIT) before it takes the CPU over (EK-DMCMP-MM-001 3.4.11); the simulation does not reset the other devices (as with the DMV11 boot engine);
  - which DMC11 switch setting selects the boot ROM, the own load or passing the message on (case 99): the simulation starts a ROM that answers at the boot address, else loads itself.
- **Effect:** none for the normal use (VMS, RSX DECnet, the boot itself).
- **Found:** 2026-11-22 (DMP11/DMR11 boot work).
- **2026-12-20 (fix attempt):** the manuals' description of these answers is needed; not available.

### 101 — FIXED — Bug (cosmetic): HELP BOOT called the DMP device a DMV11
- **Reported by Ulli (2026-11-22):** `HELP BOOT` in the PDP-11 simulator (default CPU 11/73, Qbus) showed `DMP     yes    -    -      -        bus   DMV11 Synchronous network controller`.
- **Where:** `PDP11/pdp11_dmc.c`, `dmp_description()` (patch 1, used by the DMP and the DMV device): it chose the text by the CPU's bus (`UNIBUS`), not by the device. On a Qbus CPU both devices said DMV11, on a Unibus CPU both DMP11. The columns of the line were right (Unibus only, "bus": not on the current Qbus CPU).
- **Fix (patch 21 v3):** the text follows the device (`dptr == &dmv_dev`). `HELP BOOT` also names `BOOT DMPn` and the remote load detect of the DMC11/DMR11 now, and says that SIMH has no boot ROM images of its own.
- **Found and fixed:** 2026-11-22.

### 102 — FIXED — Bug: the DMC/DMP/DMV connection poll was starved by frequent resets
- **Where:** `PDP11/pdp11_dmc.c`, `dmc_reset()`: it cancelled every unit of the device, the connection poll unit included, and started the poll again `DMC_CONNECT_POLL` (2) seconds of simulated time later.
- **Seen (2026-11-22):** DEC's M9312 DECnet boot ROM ('XM', 23-862A9/863A9/864A9) started by a DMR11 remote load detect executes RESET at every retry, about every half second. Each RESET dropped the line (case 103), and as every RESET pushed the poll out again, the load host's new connection was never accepted: the ROM's Request Programs stayed on the transmit queue.
- **Fix (patch 21 v3):** a reset cancels only the line units and keeps a scheduled poll; it starts the poll only when none is scheduled.
- **Tests:** `tests/dmv11_boot/` R6 (DMR11) and R7 (DMC11): the M9312 ROM boots the test program; T1-T6, P1-P4, R1-R5 unchanged; VMS V4.7 DECnet pairs DMV11 and DMP11, point-to-point and multipoint (`tests/dmv_regress/pair.sh`): PASS (3 of 3 compares each).
- **Found and fixed:** 2026-11-22.

### 103 — FIXED — Suspicious (decision for Ulli): a master clear drops DTR and closes the line
- **Where:** `PDP11/pdp11_dmc.c`, `dmc_process_master_clear()`: `dmc_clr_modem_dtr()` unless a DMV11 boot keeps the line; with modem control passed through, DTR off closes the TCP connection. The same in upstream Open SIMH. A bus INIT (RESET instruction, `dmc_reset()`) master-clears the board too.
- **Manual:** DMC11 microprocessor manual EK-DMCMP-MM-001 3.4.14: the microprocessor keeps Data Terminal Ready on all the time, drops it after Data Set Ready goes off or after a procedure error, and asserts it again when the device is master cleared. So a master clear does not hang up the line. (The DMV11 technical manual describes its own DTR rules, used since patch 18 v2.)
- **Effect:** every RESET of a program, e.g. DEC's M9312 DECnet boot ROM at each retry, closes the TCP line to the load host, which must connect again (a SIMH peer with PEER does; the test station `mopctl.py --rom` does). Probably also a few extra line restarts when an operating system master-clears its DMC.
- **Possible change:** keep DTR at a master clear (DMC11/DMR11; the DMP11 and DMV11 by their manuals); would change the behaviour of every DMC/DMR/DMP/DMV line and needs the DECnet regressions. Not done: Ulli decides.
- **Found:** 2026-11-22.
- **Decision (Ulli, 2026-11-22):** keep DTR at master clear, for every DMC/DMR/DMP/DMV line.
- **Fix (patch 21 v4, commit 7a82c0a1):** `dmc_process_master_clear()` no longer drops DTR and asserts it on an attached line (not on a multipoint hub's shared line, which its sessions handle). The deliberate drops stay: the HALT command, the DMP/DMV station halt, the DMC's "drop DTR" microinstruction (used by the VMS driver). DTR was also the DMC11's sign that the host had started the line (`ddcmp_UserStartup`); with DTR kept, that sign is now the host's start itself for every board (case 105).
- **Tests:** `tests/dmv11_boot/` T1-T6, P1-P4, R1-R7 PASS; in R6/R7 the M9312 ROM's RESETs no longer drop the line. VMS V4.7 DECnet pairs (`tests/dmv_regress/pair.sh` v7, two nodes, copies there and back, circuit off/on): DMC11 and DMR11 (vax780, new in v7), DMV11 (microvax2) and DMP11 (vax780) point-to-point and multipoint: all six PASS (3 of 3 compares each).
- **Fixed:** 2026-11-22.

### 104 — FIXED — Suspicious: ROM device image byte order and odd sizes
- **Where:** `PDP11/pdp11_rom.c` (upstream): `rom_rd()` reads `((uint16 *)filebuf)[offset >> 1]`, the file's bytes as host-order words; `rom_attach()` takes the file size as the ROM size.
- **Effect:** on a little-endian host (x86, ARM) the image is little-endian words, as in PDP-11 memory (HELP ROM now says so); on a big-endian host the bytes of every word would be swapped. A file of odd size makes the last word read one byte past the buffer.
- **Possible fix:** build the word from the bytes (`b[off] | (b[off+1] << 8)`), and refuse or pad odd sizes.
- **Found:** 2026-11-22 (Ulli's question about the ROM format).
- **Fixed (2026-12-20):** commit dff239e3, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): ATTACH refuses an image of odd size. The byte order needed no change: attach_unit reads the image with sim_fread in 16-bit items, which yields little-endian words on any host.

### 105 — FIXED — Bug: a maintenance mode request started DDCMP on a connected line
- **Where:** `PDP11/pdp11_dmc.c`, the DDCMP state table: in the Halt state rule 1 (`UserStartup && LineConnected` → IStart, send STRT) is tested before rule 2 (`UserMaintenanceMode` → Maintenance). `ddcmp_UserStartup()` was true for a DMC11/DMR11 whenever DTR was on, and for a DMP/DMV whenever the host had started the line, also with a maintenance mode request (CONTROL IN with MAINT, DMP key MAINT).
- **Effect:** on a connected line a request for maintenance mode started DDCMP: the board sent STRT and stayed in IStart; it reached maintenance mode only when the peer's MOP message arrived (rule 8). VMS as a load host (which sends first) did not notice; DEC's M9312 DECnet ROM, which sends its Request Program first, was stuck with its message queued once DTR was kept at master clear (case 103) and the line stayed connected.
- **Fix (patch 21 v4, with case 103):** `ddcmp_UserStartup()` is false while a maintenance mode request is being dispatched, and for every board requires that the host started the line (state Running: CONTROL IN, the first transmit buffer, DMP START), since DTR is no longer a sign of that.
- **Found and fixed:** 2026-11-22.

### 106 — FIXED — Limitation: the 11/60 and 11/70 hit/miss register always reads 0
- **Where:** `PDP11/pdp11_cpumod.c`: `HITMISS` is only cleared and read, never set; SIMH has no cache model. The same in upstream Open SIMH.
- **Seen (2026-11-22):** DEC's M9312 diagnostic ROM 23-616F1 (11/60, 11/70; started by its switch register boot at 165744 with SR = 000006, i.e. the XM boot ROM's entry with diagnostics) writes and reads memory with the cache on and then rotates the hit/miss register (177752), expecting a hit in bit 0. With 0 it halts at 165554. CONTINUE takes the ROM's own way on: it forces cache misses (cache control 177746 = 14) and continues; the boot then works. On the 11/44 the 23-446F1 has no such test and runs through.
- **Possible change:** report hits while the cache is not forced to miss (CCR bits 2-3), e.g. read the hit/miss register as all ones (the six most recent accesses hits). Real hit/miss behaviour would need a cache model; programs that only check for hits would be satisfied.
- **Tests:** `tests/m9312_roms/` C4 (11/70), C5 (11/60) expect the halt and continue.
- **Found:** 2026-11-22.
- **Fixed (patch 22, branch `m9312-roms`, commit 152182d5; Ulli's decision of 2026-11-22):** the 11/44, 11/60 and 11/70 hit/miss register reads 077 (the last six references hits) unless CCR bits 2 and 3 force misses in both cache halves (then 0); the value is also kept in HITMISS for EXAMINE. The J11 keeps its own rule. The 11/70's two cache halves have one force-miss bit each (bits 2, 3); 616F1 expects hits with one half forced and turns both off (CCR 14) after a failure.
- **Tests (patch 22):** C4 and C5 run through without a halt; C1-C7, P1-P3, Z1, X1 and `tests/dmv11_boot/` T1-T6, P1-P4, R1-R7 PASS.

### 107 — FIXED — Limitation: the console DL11 has no maintenance loopback
- **Where:** `PDP11/pdp11_stddev.c`: `TTOCSR_RW` is only the interrupt enable; the DL11's maintenance bit (XCSR bit 2), which connects the transmitter output to the receiver input, is not modelled. The same in upstream Open SIMH.
- **Seen (2026-11-22):** DEC's 11/24 diagnostic ROM 23-774F1 sets the maintenance bit, sends every byte 0-377 and waits for each in the receiver (165626-165702): in SIMH it waits for ever (PC 165652). Skipped with a breakpoint, the rest of the ROM works.
- **Possible change:** a writable maintenance bit; while it is set, a transmitted character goes to the receiver buffer (with receiver done) instead of the terminal. The same applies to the DL11 lines of the DLI device (`pdp11_dl.c`) and probably the VAX console.
- **Tests:** `tests/m9312_roms/` C7 skips the loopback test.
- **Found:** 2026-11-22.
- **Fixed (patch 22, branch `m9312-roms`, commit 152182d5; Ulli's decision of 2026-11-22):** XCSR bit 2 is readable and writable; while it is set, a transmitted character goes to the receiver buffer (receiver done, interrupt if enabled) instead of the terminal, and typed input is dropped (the line is disconnected). Only the console DL11; the DLI lines (`pdp11_dl.c`) and the VAX consoles are unchanged.
- **Tests (patch 22):** C7 without the breakpoint (774F1 runs through); L1 (no image): a program loops 'A' back and reads it, nothing reaches the terminal.

### 108 — FIXED — Bug (minor): a RESET drops the console character being sent
- **Where:** `PDP11/pdp11_stddev.c`, `tto_reset()`: `sim_cancel (&tto_unit)` discards the character in progress. The same in upstream Open SIMH.
- **Manual behaviour:** a DL11's transmitter finishes shifting out the character it has; bus INIT clears the registers, not the line.
- **Seen (2026-11-22):** DEC's 23-774F1 prints the memory size in 8 octal digits (01000000 for 256 KB) and returns to the boot ROM, which executes RESET at once: SIMH shows 0100000, the last digit is lost. Any program that ends with a message and a RESET (or a boot ROM started right after a console message) loses the last character.
- **Possible fix:** at a bus INIT let a pending output event finish (output the character, keep the transmitter "busy" until then) instead of cancelling it; a power-up or SIMH RESET command may still cancel.
- **Tests:** `tests/m9312_roms/` C7 expects 0100000 for now.
- **Found:** 2026-11-22.
- **Fixed (patch 22, branch `m9312-roms`, commit 152182d5; Ulli's decision of 2026-11-22):** `tto_reset()` outputs a character still being sent (unless the line is looped back) before it clears the registers, at every reset.
- **Tests (patch 22):** C7 shows all 8 digits (01000000); L1: 'Z' sent right before RESET appears.

### 109 — FIXED — Limitation: DEUNA/DELUA port command BOOT not implemented
- **Where:** `PDP11/pdp11_xu.c`, `xu_port_command()`, `CMD_BOOT`: prints "BOOT command not implemented!". The same in upstream Open SIMH.
- **Seen (2026-11-22):** DEC's M9312 'XE' boot ROMs (23-E32A9 + 23-E33A9) start the port, read the default physical address (port function 2, PCBB at 700), print ETHERNET PHYSICAL ADDRESS = 08-00-2B-12-34-56 (correct), give BOOT and wait at location 2 (BR .) with the CSR at 4 for the board to load the system. In SIMH nothing comes.
- **Possible change:** implement the board's MOP boot (Request Program on the Ethernet, Memory Loads by DMA into memory, start of the loaded program as the DEUNA/DELUA documentation defines it). Needs the DEUNA/DELUA user's guide for the details (which program is requested, where it goes, how the CPU's loop at 2 is ended) and a MOP load host for tests (a Python one over SIMH's UDP Ethernet transport, or VMS/RSX).
- **Tests:** `tests/m9312_roms/` X1 expects the address printout and the refusal.
- **Found:** 2026-11-22.
- **Decision (Ulli, 2026-11-22):** implement it with the manuals; Ulli uploaded the DEUNA Technical Manual EK-DEUNA-TM-PRE and the DELUA User's Guide EK-DELUA-UG-002 (DEC copyright: facts only).
- **What the manuals say (DELUA UG chapter 5, DEUNA TM 4.3):** BOOT (port command 5) puts the board into the primary load state (DNI set). The board sends a MOP Request Program (code 8; DELUA device type 11, program type 0, processor 0 = system; software ID from write system ID, function 23; to the load server address, function 25, else the load assistant multicast AB-00-00-01-00-00), repeats it every 5 s up to 8 times, then (system software) with software ID 0 to the multicast address every 30 s. The answer is a Memory Load with Transfer Address whose image (the secondary loader) the board stores in **its own internal memory** and runs on its own processor; that program fetches a tertiary loader into host memory and starts it; the tertiary (a DEUNA/DELUA port driver) loads the operating system. For a remote boot frame (MOP remote console 60-02, code 6, verification code) with BOOT SEL = system load the board first takes the host over: it writes a small program at 2-34 (2: BR ., 4: its PCSR0 address, 24/26: power-fail vector 30/340, 30: MOV #1000,SP, 34: BR 2) and asserts ACLO, so the CPU loops at 2. The manuals do not describe the secondary loader's own requests or how the host's loop at 2 is ended.
- **Decision (Ulli, 2026-11-22):** option 1, SIMH plays the board's secondary loader. The UNA loaders SECUNA.SYS and TERUNA.SYS were found on Ulli's DECnet-11M V4.2 kit tape ([136,54]); SECUNA (code for the board's own processor) shows the whole protocol: Request Program type 1 for the tertiary, Memory Loads into host memory answered by Request Memory Load, start of the host by writing 000137/transfer address at 6/10 and 012701 at 2 (R1 = CSR from location 4). Design: `docs/DEUNA_boot_design.md`.
- **Fixed (patch 23, branch `deuna-boot`, commit e2fc1426):** BOOT puts the board into the primary load state and asks for a secondary loader (Request Program type 0, device type 1/11, every 5 s, after 8 tries every 30 s to the multicast with software ID 0); once one arrives SIMH does the UNA secondary loader's work (tertiary into host memory, load host = load server address, host start through 2/4/6). `SET XU DEBUG=BOOT`.
- **Tests (patch 23):** `tests/deuna_boot/` B2-B8 PASS: BOOT from a program and through DEC's 'XE' ROMs, retries, a repeated load, the DELUA, refusal without a network, and DEC's own SECUNA/TERUNA: TERUNA runs on the PDP-11, drives the DEUNA through its normal port and loads a test system. `tests/m9312_roms` X1 v2 and the other ROM tests PASS. VMS V4.7 DECnet over a DEUNA on two VAX-11/780s (`tests/dmv_regress/pair.sh` v8, `DEV=UNA`): PASS (3 of 3 compares).
- **Patch 23 v2 (2026-11-23, Ulli asked for it):** SIMH's `BOOT XU` (and `BOOT XUB`) puts a bootstrap at 002000 that does what the 'XE' ROM does, so no DEC ROM image is needed; HELP XU has a Booting topic (PDP-11) naming the ROM route as the alternative. `tests/deuna_boot` B10-B12 PASS.

### 110 — FIXED — Bug: SET TTI DEBUG=DAT aborts the simulator on a NUL byte
- **Where:** `PDP11/pdp11_stddev.c`, `tti_svc()`: `sim_debug (DBG_DATA, ..., "Received data: 0x%02X '%c'\n", c, c)`; for c = 0 the formatted line has a NUL, and `_sim_vdebug()` (`scp.c`) prints "has an imbedded \0 character. DON'T DO THAT!" and calls `abort()`. The same in upstream Open SIMH.
- **Seen (2026-11-22):** typing the bootstrap tape for the M9312 'PR/TT' ROM's TT entry into the console (SEND of 8-bit data with NULs) with TTI debugging on: the simulator aborted. Reproduced with `send "A\x00B"`.
- **Possible fix:** print the character only when it is printable (`isprint`), e.g. `'%c'` with `(c >= 040 && c < 0177) ? c : '.'`.
- **Found:** 2026-11-22.
- **Fixed (patch 22, branch `m9312-roms`, commit 152182d5; Ulli's decision of 2026-11-22):** the debug line prints '.' for a non-printable character.
- **Tests (patch 22):** D1 (no image): bytes E9, 41, NUL, 42 typed with TTI debugging on; the simulator reads all four, the log shows `0x00 '.'`.

### 111 — FIXED — Bug: DEUNA/DELUA STOP when not running, START when running
- **Where:** `PDP11/pdp11_xu.c`, `xu_port_command()`: CMD_STOP outside the running state and CMD_START in the running state set PCEI (port command error). The same in upstream Open SIMH.
- **Manual:** DELUA User's Guide table 4-1: STOP not in the running state "acts as a NO-OP and sets the done interrupt (DNI)"; START in the running state "does nothing but set the done interrupt".
- **Seen (2026-11-22):** DEC's UNA tertiary loader TERUNA.SYS (DECnet-11M V4.2) gives STOP first; with PCEI its command helper failed and it went into its error loop.
- **Fix (patch 23):** both set DNI as the manual says.
- **Found and fixed:** 2026-11-22.

### 112 — FIXED — Bug: DEUNA/DELUA counters written beyond the UDB
- **Where:** `PDP11/pdp11_xu.c`, `xu_command()`, FC_RDCTR/FC_RDCLCTR: `Map_WriteW(udbb, 68, ...)` whatever UDB length the PCB gives. The same in upstream Open SIMH.
- **Manual:** DELUA User's Guide 4.5.8: PCB+6 <15:01> is the length of the UDB in words, up to 55; with a shorter length the board returns a truncated list.
- **Seen (2026-11-22):** TERUNA reads and clears the counters into a 4-word UDB right below its transmit buffer; SIMH's 68 bytes overwrote its MOP Request Program (the frame went out as zeros with one 04).
- **Fix (patch 23):** the transfer is PCB+6 bytes (bit 0 cleared), at most 110.
- **Found and fixed:** 2026-11-22.

### 113 — FIXED — Bug: DEUNA/DELUA Read Load Server Address inverted
- **Where:** `PDP11/pdp11_xu.c`, `xu_command()`, FC_RLSA: `if (eth_mac_cmp(load_server, eth_mac_any))` returns the multicast address "if not set", but eth_mac_cmp is 0 when equal, so the multicast came back exactly when a load server was set (and the zero address when none was). The same in upstream Open SIMH.
- **Seen (2026-11-22):** after the boot (which sets the load server address as DEC's UNA secondary loader does) TERUNA asked the multicast address for the system instead of its load host (before patch 23: the zero address).
- **Fix (patch 23):** the test is `!eth_mac_cmp(...)`.
- **Found and fixed:** 2026-11-22.

### 114 — FIXED — Bug (minor): SET XU MAC= effective only after a reset
- **Where:** `PDP11/pdp11_xu.c`, `xu_setmac()`: sets the default address (`mac`), which a reset copies to the current physical address (`setup.macs[0]`) and the receive filter; ATTACH applies the filter from `setup.macs`. The same in upstream Open SIMH.
- **Effect:** SET XU MAC=, ATTACH and GO (no reset; BOOT and RUN do reset) left the board receiving on its old address. Seen with the BOOT tests started by a program (`tests/deuna_boot` B2): the load host's answers were not received.
- **Fix (patch 23):** SET XU MAC= also sets the current physical address.
- **Found and fixed:** 2026-11-22.

### 115 — FIXED — Bug: a DMC11/DMR11 transmit buffer too many crashed SIMH
- **Where:** `PDP11/pdp11_dmc.c`, `dmc_process_input_transfer_completion()`, BA/CC IN transmit: `dmc_buffer_queue_add()` returns NULL when no buffer is free, and the code used the result without a check. The same in upstream Open SIMH.
- **Seen (2026-11-23):** the first version of the BOOT DMCn bootstrap repeated its Request Program every few seconds while the line had no peer; each repeat gave the board another transmit buffer; after the 14 buffers were used up the simulator died with a segmentation fault (gdb: `dmc_process_input_transfer_completion`).
- **Real hardware:** the DMC11 takes a limited number of buffers (the microprocessor manual names the limit; a host must not give more). What a real board does with one too many is not described in the manuals we have.
- **Fix (patch 24, branch `dmc-bootstrap`):** the command is dropped (the debug log has the "Failed to queue ... queue full" warning); the bootstrap itself now gives the board at most one transmit buffer.
- **Found and fixed:** 2026-11-23.

### 116 — FIXED — Bug: with PEER on both sides a DMC11 line's messages waited in a connection the other side did not use yet
- **Seen (2026-11-23):** BOOT DMCn (patch 24) on a PDP-11/34 with VMS V4.7 on a VAX-11/780 as the load host over a DMC11 (`tests/dmc_boot/vmsdmc.sh`, `PROGRAM=SYSTEM`), both sides with PEER (VAX: listens 21301, PEER 21302; PDP-11: listens 21302, PEER 21301). In 2 of 4 runs VMS gave up the load with "Load, Line protocol error" and tried again 6 times, always the same; the other runs loaded.
- **What the CONNECT/DATASUM debug logs show:** the PDP-11's outgoing connection to the VAX was "established" at once, and the PDP-11 sent its Request Program on it, again every few seconds. The VAX's own outgoing attempts to the PDP-11 "failed" (the PDP-11 answered "Line connection busy", its line being up), and the VAX read nothing from the PDP-11's connection for a long time while it sent its DDCMP STRTs. When it finally did, all the waiting Request Programs arrived at once; VMS switched the circuit to maintenance mode on the first, started the load, and in the failing runs read one of the old Request Programs where it expected a Request Memory Load.
- **Check:** with the PDP-11's PEER pointing to a port where nobody listens (only the VAX's connection is used), 3 of 3 system loads PASS. So the cause is the crossing connections, as in case 93 (DMV11 pair), not the DMC11 itself.
- **Side note:** first this was put down to `dmc_buffer_fill_receive_buffers()`, which reads a point-to-point line only while the board runs and has a receive buffer, so messages that arrive meanwhile also wait. Ulli then decided to drop such messages as a real line would; the logs above showed that this was not the cause here, so that change was not made (asked again, 2026-11-23).
- **Workaround:** PEER on the load host only, the booting PDP-11's PEER pointing nowhere (a DMC line needs a PEER to ATTACH). `vmsdmc.sh` does so by default (`PDPPEER`).
- **Possible change:** see why the VAX side did not take the PDP-11's incoming connection while its own outgoing attempts failed (`sim_tmxr.c`, `tmxr_poll_conn()`), together with case 93.
- **Found:** 2026-11-23.
- **Cause (Ulli: investigate sim_tmxr, 2026-11-23):** the VAX's listen queue held several connections from the PDP-11: attempts the PDP-11 had made and closed again before its live one (at ATTACH and at the BOOT reset; a test listener that accepts late saw two closed ones before the live one). `tmxr_poll_conn()` takes one pending incoming connection per poll (a DMC line is polled for connections every 2 s of simulated time while it has none); each closed one was taken as the line, sent a STRT, found closed (`tmxr_close_ln`) and dropped, and the next poll took the next. The PDP-11's live connection, which its side had reported "established" at once (the kernel completed the handshake), was taken only after all of them; meanwhile the PDP-11's Request Programs waited in it.
- **Fix (patch 25, branch `tmxr-peer`):** `sim_peek_closed_sock()` (sim_sock.c) tells without taking data whether the peer has already closed or reset a connection; `tmxr_poll_conn()` discards such a per-line incoming connection at once ("Incoming connection already closed by the peer, discarded") and tries the next one in the same poll. The same in upstream Open SIMH.
- **Tests:** `tests/dmc_boot/deadconn.py` with `d1.ini` (three closed connections, then a live one): the Request Program comes after 2.9 s (before the fix 15.5 s). VMS V4.7 system loads over a DMC11 with PEER on both sides (`vmsdmc.sh PDPPEER=21301`): 4 of 4 PASS (before 2 of 4), each with the closed connections discarded in one poll. `tests/dmv11_boot` (20) and `tests/deuna_boot` (10) PASS; VMS V4.7 DECnet pairs (`pair.sh`, PEER on both sides): DMC11, DMR11, DMP11 (vax780) and DMV11 (microvax2) PASS, 3 of 3 compares each.
- **Case 93** (two DMV11s with PEER, crossing connections, reconnecting) probably had the same cause; not tested again.

### 117 — FIXED — Bug: the realism mode's waits at the prompt could not be interrupted
- **Where:** `sim_sound.c`, `sim_spindle_wait()`, `sim_reel_wait()`, `sim_strm_wait()` (our sound patch): a loop of `sim_os_ms_sleep (50)` until the drive is ready or at rest. The console stays in command mode, where the WRU character is an ordinary character, and nothing reads the keyboard.
- **Seen (Ulli, 2026-11-24):** "While a disk is spinning up I cannot interrupt SIMH using CTRL-E" (an RL02 spin-up takes about 40 s).
- **Fix (patch 26, branch `wait-interrupt`):** the three waits put the console into run mode (`sim_ttrun`) and poll the keyboard every 50 ms: the WRU character sets `stop_cpu` (as during RUN), and Ctrl-C, an ordinary character in run mode, is taken as an interrupt too. The wait then ends with e.g. "RL0: wait interrupted, still spinning up (35 s left; SHOW RL0 SPINDLE)"; the drive goes on in the background, and a DO script stops there (`stop_cpu` stays set until the next prompt). Other keys typed during a wait are dropped.
- **HELP:** HELP SET REALISM now describes the waits, the switch -N (return at once), SHOW <unit> SPINDLE/TRANSPORT and the interrupt; HELP SET SOUND points there. Before, SET -N was only in each device's own help.
- **Tests:** `tests/wait_interrupt/w.py` (pseudo terminal, pdp11): W1-W5 PASS (before W1-W3 FAIL); `tests/rl02_8600/c1.ini` (vax8600, no keyboard) unchanged.
- **Found and fixed:** 2026-11-24.

### 118 — FIXED — Bug: BOOT XQB uses the wrong CSR address
- **Where:** `PDP11/pdp11_xq_bootrom.h`, `boot_rom[]` (the small host bootstrap that `xq_boot()` copies to 020000 on the PDP-11): word 0012 `mov #177460,r1`, with the comment "select device at DEQNA #2" and the comment block above it naming 174460. The same in upstream Open SIMH.
- **Seen (2026-11-24, Ulli's question whether a PDP-11/83 can boot from the XQ):** `SET XQB ENABLED` (CSR 17774460), `ATTACH XQB udp:...`, `BOOT XQB`: "HALT instruction, PC: 020212" at once. The bootstrap's software reset goes to 177460, where nothing answers as a DEQNA, so its status check fails and it halts at its error label. `BOOT XQ` (R0 = 4, CSR 174440) works: the DELQA's extended primary boot (from SIMH's copy of the board's boot ROM) runs and sends MOP Request Program frames to the load assistant multicast AB-00-00-01-00-00 (program type 1, data link buffer size 1514; device type 37 with TYPE=DELQA, 75 with the default DELQA-T), with system ID messages to AB-00-00-02-00-00.
- **Fix (patch 27, branch `xq-boot`, Ulli: fix all, 2026-11-24):** `0174460` in that word. `tests/xq_boot` Q4, Q5: BOOT XQB runs the boot ROM, which sends its MOP requests.
- **Found and fixed:** 2026-11-24.

### 119 — FIXED — Bug: a write request freed twice when the Ethernet device closes
- **Where:** `sim_ether.c`, `_eth_writer()` (the asynchronous writer thread) and `eth_close()`. The same in upstream Open SIMH.
- **Cause:** the inner loop takes `request = dev->write_requests` and then, when `dev->handle` is NULL (shutting down), breaks before taking it off the request list. After the loops, "if we exited these loops with a request allocated", the same request is put on the free list too. `eth_close()` frees both lists, so that buffer is freed twice.
- **Seen (2026-11-24):** PDP-11/83, XQ (DELQA) attached to `udp:` with no listener on the other side, `BOOT XQ` (the boot ROM sends MOP requests in a tight loop), stopped by a breakpoint, then `DETACH XQ` or `EXIT`: "double free or corruption (!prev)" and SIMH aborts, 6 of 6 runs; valgrind: "Invalid free" in `eth_close` from `xq_detach`. It needs write requests still queued when the device closes, so a busy sender (or a slow or failing transport) makes it likely.
- **Fix (patch 27):** the loop takes the head of the request list only after the shutdown check, so a request is on exactly one list when the thread ends. `tests/xq_boot` Q6: 5 of 5 runs without the abort (before 0 of 5).
- **Found and fixed:** 2026-11-24.

### 120 — FIXED — Bug: BOOT XQ with a DEQNA halts in the boot ROM's self-test
- **Where:** `PDP11/pdp11_xq.c`, DEQNA (SET XQ TYPE=DEQNA), with SIMH's copy of the DEQNA boot ROM (`pdp11_xq_bootrom.h`). The same in upstream Open SIMH.
- **Seen (2026-11-24, Ulli's 11/83 configuration):** `SET XQ TYPE=DEQNA`, ATTACH (UDP transport), `BOOT XQ`: the boot code sends two loopback test frames (Ethernet type 9000, one to FE-FF-FF-FF-FF-FE, one to its own address), then "HALT instruction, PC: 002332" with R0 = 011102 and location 12 = 0: its boot routine returned an error, and with no fallback address at 12 the code halts. Normal and realism mode alike, with and without SET XQ MAC. With TYPE=DELQA or DELQA-T the same bootstrap passes and sends MOP Request Program frames until a load host answers (no halt in 280 s).
- **Cause (XQ debug trace, 2026-11-24):** two things.
  1. `xq_process_xbdl()` schedules the "reception" of a setup or loopback packet with `sim_activate_after_abs(..., 400)`, 400 usecs of host time (added upstream in 2016, "like the real hardware"). SIMH's rate estimate on this host was 43 million instructions per second, so the packet came about 17,000 instructions later; the DEQNA ROM polls for its looped-back setup packet about 500 times (some 2,000 instructions) and then gives up with R0 = 011102. The DELQA ROM waits longer, which is why it passed here; on a faster host it fails the same way, which fits Ulli's DELQA halt at 002316 with R0 = 011100 (2026-11-24).
  2. With the packet received in time, the DEQNA ROM's internal loopback test failed next (R0 = 040004): it sends a short loopback packet with the receiver disabled (CSR RE clear) and enables the receiver right after the transmission; SIMH decided the packet's "internal loopback unsuccessful" (runt) status from RE at reception, so the packet that was sent with RE clear came back as unsuccessful.
- **Fix (patch 27, branch `xq-boot`):** the setup/loopback packet is received 400 instructions after its transmission (`XQ_LOOPBACK_DELAY`; about 400 usecs on the ~1 MIPS CPUs that carry these boards), and a loopback packet's runt status uses RE as it was at its transmission (kept in the queue item's status, unused for loopback items before).
- **Tests:** `tests/xq_boot` Q1-Q6 PASS (DEQNA, DELQA, DELQA-T, XQB, realism mode); before Q1, Q4, Q5, Q6 failed. VMS V4.7 DECnet pairs on two MicroVAX II over a DELQA and over a DEQNA (`tests/dmv_regress/pair.sh` v9, `DEV=QNA`, `DEV=DEQNA`, UDP link, line QNA-0): PASS, 3 of 3 compares each. `tests/deuna_boot` B2-B12 PASS (sim_ether change).
- **Found and fixed:** 2026-11-24.

### 121 — FIXED — Bug (minor): a DELQA system ID with source address 0
- **Where:** `PDP11/pdp11_xq.c`, `xq_system_id()`: the source address is `setup.macs[0]` whenever a setup packet is valid, otherwise the board's address. The same in upstream Open SIMH.
- **Seen (2026-11-25, `tests/deuna_boot/vmshost_xq.sh`, XQ PACKET debug):** during the DELQA boot ROM's self-test the guest's setup packet holds zeros for a moment; the periodic system ID sent then (to AB-00-00-02-00-00) had source 00-00-00-00-00-00. A real DELQA sends its own station address.
- **Fix (patch 27 v2, branch `xq-boot`, Ulli: fix it):** the setup address is the source only when it is not zero, otherwise the board's station address. `tests/xq_boot` run_tests.sh v2 checks every frame for source address 0: before Q2-Q4 failed, now 6 of 6 PASS. VMS DECnet pair over DELQAs: PASS.
- **Found and fixed:** 2026-11-25.

### 122 — DONE (wrong conclusion withdrawn, see 123) — Finding: a DELQA or DELQA-T client was not loaded by VMS
- **Seen (Ulli, 2026-11-25):** PDP-11/83 with `SET XQ TYPE=DELQA`, `BOOT XQ`, VMS V4.7 on a VAX-11/780 (DEUNA, circuit UNA-0) as the load host: every few seconds OPCOM "DECnet event 0.7, aborted service request ... Circuit UNA-0, Line open error, Line communication error, Node = 1.20 (PDPNET)"; the PDP-11 keeps asking (PC 010616-010620). With TYPE=DEQNA the same setup loads SECQNA/TERQNA and his standalone BRU (BRUSYS.SYS).
- **Reproduced** with `tests/deuna_boot/vmshost_xq.sh` (B13; VMS V4.7 on a vax780, UDP link): DEQNA PASS (TERQNA, then BRUSYS.SYS loaded, BRU's banner); DELQA FAIL as Ulli saw it, with SERVICE DEVICE QNA and without any SERVICE DEVICE.
- **What goes over the wire (XQ PACKET/DATA debug):** the boot ROM multicasts Request Program (code 08) to AB-00-00-01-00-00; VMS answers with an Assistance Volunteer (code 03) to the PDP-11; the ROM sends its Request Program directly to VMS; with a DEQNA VMS then sends the Memory Loads, with a DELQA it aborts. The only difference in the requests is the MOP device type: DEQNA 5 (QNA), DELQA 37 (hex 25), DELQA-T 75 (hex 4B; also in DEQNA-lock mode the DELQA ROM sends 37). VMS V4.7's NCP does not know a newer device name for them either (`SET NODE ... SERVICE DEVICE LQA`: command syntax error).
- **Conclusion (withdrawn 2026-11-25):** first put down to VMS V4.7 not knowing device types 37 and 75. It was wrong: VMS V5.5 (whose NCP accepts `SERVICE DEVICE LQA`) failed the same way with QNA and LQA, and the load host's packet trace showed that VMS did send the first Memory Load, which the DELQA never received. The cause is SIMH's software reset (case 123); with it fixed, VMS V4.7 loads a DELQA and a DELQA-T client with SERVICE DEVICE QNA.
- **Found:** 2026-11-25.

### 123 — FIXED — Bug: a DEQNA/DELQA software reset keeps the stale address filter
- **Where:** `PDP11/pdp11_xq.c`, `xq_sw_reset()` (CSR SR): it rebuilds the Ethernet filter from the addresses of the last setup packet (`setup.macs`). A bus reset (`xq_reset()`) filters on the board's own station address only. The same in upstream Open SIMH; the software reset was made to keep the filter in 2011, reading "N/A" in Table 3-6 of the DELQA manual as "not affected" (history in the file).
- **Seen (2026-11-25, Ulli's DELQA boot and `tests/deuna_boot/vmshost_xq.sh`):** the DELQA boot ROM's self-test leaves 7F-00-2B-12-34-56 (a test pattern, 0177 in the first byte) in all 14 setup entries. The bus reset that follows makes SIMH filter on 08-00-2B-12-34-56 again, so VMS's Assistance Volunteer arrives. The ROM then sets SR and sends its Request Program to VMS; SIMH's software reset restored the 7F filter, so VMS's Memory Load (TERQNA) was dropped (the load host's trace shows it sent), the ROM went back to its multicast requests, and VMS gave up: "aborted service request, Line open error, Line communication error". The DEQNA ROM's self-test ends with its real address in the setup, so it was not hit.
- **Fix (patch 27 v3, branch `xq-boot`, Ulli: keep the fix, 2026-11-25):** a software reset keeps the setup packet's addresses in the filter and adds the board's own station address, last in the list (`sim_ether` takes the first unicast address as the physical address in use, e.g. the DECnet address). Two earlier versions were tried: the station address alone (as a bus reset does) made VMS fail (node unreachable after a circuit restart: VMS relies on the setup addresses surviving a reset); the station address first in the list made sim_ether take it as the physical address.
- **Tests:** `tests/deuna_boot/vmshost_xq.sh` (VMS V4.7 on a VAX-11/780, SERVICE DEVICE QNA, LOAD FILE BRUSYS.SYS): DEQNA, DELQA, DELQA-T PASS (before: DELQA and DELQA-T FAIL). `tests/xq_boot` 6 of 6. VMS V4.7 DECnet pairs (`pair.sh` v9): DEQNA PASS; DELQA: 6 of 7 runs PASS with the final code (the one failed run: node B's first copy, "remote node is not currently reachable", probably a start-up race of the test; the old build passed 4 of 4).
- **Doubts (told to Ulli):** the real board's filter after a software reset is not documented in the manuals we have; the fix is inferred from DEC's boot ROM and VMS. After a software reset the board also accepts frames to its station address when the setup does not list it. Not tested with RSX DECnet, ULTRIX, RT-11 or the DELQA-T turbo mode (its filter code is separate and unchanged).
- **Found and fixed:** 2026-11-25.

### 124 — FIXED — Bug: SIMH's DUP11 ignores CRC inhibit
- **Where:** `PDP11/pdp11_dup.c`, `dup_put_msg_bytes()`: in DEC (character) mode, at the end of a message (TXDBUF TEOM, or TXCSR SEND cleared) it appends a CRC-16 to the bytes the host wrote, whatever PARCSR bit 9 (CRC inhibit) says; only leading sync characters are dropped. The same in upstream Open SIMH.
- **Found (2026-11-25, designing BOOT DUPn, `docs/DUP11_boot_design.md` section 1.4):** DEC's DUP11 secondary loader SECDUP.SYS (DECnet-11M V4.2 kit) sets DEC mode with CRC inhibit (PARCSR 101226), computes the DDCMP header and data CRCs itself, writes 4 sync characters, the message and several trailing sync characters with TSOM on the first byte, and ends by clearing SEND (no TEOM). In SIMH such a message would go out with SECDUP's CRCs, the trailing sync characters and an extra CRC.
- **Effect (expected, not tested):** depends on whether the receiving DDCMP code takes the message by its header count; if not, a down-line load through DEC's SECDUP over a SIMH DUP11 fails at the secondary stage. RSX/DECnet drivers that use the board's CRC are not affected.
- **Manual (EK-DUP11-OP-002, TXCSR SEND/TEOM):** in DEC mode the board sends the CRC check character automatically at the end of a message only when CRC is not inhibited; with CRC inhibit the last character written is the last one sent. So SIMH deviates from the hardware here.
- **Decision (Ulli, 2026-11-25: model the real hardware):** fix it as the first step of BOOT DUPn (`docs/DUP11_boot_design.md` v3): with CRC inhibit no CRC is appended and the message is sent as written, ending at the DDCMP header count (trailing sync characters dropped).
- **Fix (patch 28, branch `dup-boot`):** as decided: in DEC mode with CRC inhibit no CRC is appended; a DDCMP message is cut at 8 header bytes plus count plus 2 (its own data CRC), a control message at 8 bytes.
- **Tests (2026-11-25, `tests/dmc_boot/vmsdup.sh`):** VMS V4.7 on a VAX-11/780 (DMC11) loads a PDP-11/34 over its DUP11 through DEC's SECDUP.SYS and TERDUP.SYS (both use CRC inhibit): every message of the loaders arrives with good CRCs; Load Successful for the secondary, tertiary and the load file (HELLO, and Ulli's BRUSYS.SYS: BRU's banner). It needed case 126 fixed as well.
- **Found:** 2026-11-25. **Fixed:** 2026-11-25.

### 125 — FIXED — Bug: SET DUP DEBUG=TRC crashes at the end of a message
- **Where:** `PDP11/pdp11_dup.c`, `dup_put_msg_bytes()`: its DBG_TRC line prints `*bytes`, but clearing TXCSR SEND ends a message with `dup_put_msg_bytes(dup, NULL, 0, FALSE, TRUE)`. The same in upstream Open SIMH.
- **Seen (2026-11-25, testing BOOT DUPn):** with `SET DUP DEBUG=TRC` the simulator died with a segmentation fault (gdb: in `dup_put_msg_bytes`, from `dup_wr`) as soon as a program cleared SEND, e.g. DEC's DUP11 loaders and SIMH's new bootstrap. Without TRC debugging nothing happens.
- **Fix (patch 28, branch `dup-boot`):** the trace line prints 0 when there is no byte. Checked: BOOT DUP0 with DEBUG=TRC runs through several messages.
- **Found and fixed:** 2026-11-25.

### 126 — FIXED — Bug: a byte write to the DUP11's TXDBUF keeps TSOM
- **Where:** `PDP11/pdp11_dup.c`, `dup_wr()`: a byte write is merged with the other byte of the register, so a MOVB to the TXDBUF character byte kept the high byte's control bits (TSOM, TEOM, ...) from the last word write. The same in upstream Open SIMH.
- **Seen (2026-11-25, `tests/dmc_boot/vmsdup.sh`, PROGRAM=SECONDARY):** VMS loaded DEC's SECDUP.SYS over the DUP11 and SECDUP started, but its Request Program for the tertiary loader never went out; VMS sent the load five times and gave up ("aborted service request, Line open error, Successful"); SECDUP waited for an answer for ever. Register trace (SECDUP alone against `tests/dmv11_boot/mopctl.py`): SECDUP writes `MOV #TSOM+SYN,TXDBUF` and then every further character with MOVB; SIMH showed TSOM with each character, so each began the message anew and at the end only one byte was left: nothing was sent.
- **Manual (EK-DUP11-OP-002, TXDBUF TSOM, DDCMP transmit):** TSOM is held through the SYNC characters and cleared when the first data character is loaded; the board has no other way to leave TSOM. DEC's loaders, which run on real DUP11s, load all further characters with byte writes, so on the real board a write to the character byte leaves TSOM clear.
- **Fix (patch 28, branch `dup-boot`):** a byte write to the low byte of the DUP11's TXDBUF loads the character with the control bits clear (the DPV11 is not changed). Inferred from DEC's loaders and the manual: the manuals do not describe byte writes to TXDBUF. A program that sets TEOM with a byte write to the high byte and then writes the character with a byte write would lose TEOM; none is known.
- **Tests:** `tests/dmc_boot/vmsdup.sh` SECONDARY PASS (SECDUP, TERDUP, HELLO; also with BRUSYS.SYS); SYSTEM PASS; `tests/dmv11_boot` all PASS (D1-D3 new). Also: `SET DUP DEBUG=DATA` shows packet contents (with PKT).
- **Found and fixed:** 2026-11-25.

### 127 — FIXED — Bug: a booting DMV11 ignored Enter MOP Mode
- **Where:** `PDP11/pdp11_dmc.c`, `dmv_boot_mop()` (our boot engine of patch 18, shared by the DMV11, DMP11 and DMR11): an Enter MOP Mode received while booting was ignored ("the request is on its way"); a multipoint tributary sent its first Request Program only after a DDCMP poll (STRT).
- **Seen (Ulli, 2026-11-26):** PDP-11, `SET DMV0 TRIBUTARY=4`, `MODE=FDXTRIBUTARY`, `POWERONBOOT`, `BOOT DMV0` against VMS V4.7 on a VAX-11/780 with a DMP11 control station: the PDP-11 waits at PC 000046 (BR 44, the board's hold loop), no DECnet event. Reproduced with `tests/dmc_boot/vmsdmvmp.sh`. With `NCP LOAD NODE` VMS sent Enter MOP Mode (`06 04 00 00 00`, select flag, address 4); the board took no notice, VMS gave up: "aborted service request, Line open error, Line communication error", %SYSTEM-F-TIMEOUT.
- **Fix (patch 29, branch `dmv-mp-boot`):** an Enter MOP Mode for the station counts as the poll before the first request (the Request Program goes out at once) and makes an outstanding request go out again at once.
- **Tests:** `vmsdmvmp.sh LOAD=1` (with `SET DMV0 REMOTELOAD`, NCP `SERVICE PASSWORD 4`): VMS loads the secondary loader over the multipoint line, the program starts; also with the PDP-11 in the realism mode (`PDPREALISM=1`). `tests/dmv11_boot` all PASS.
- **Found and fixed:** 2026-11-26.

### 128 — FIXED — Bug: VMS did not serve a Request Program from a DMV11 client (DMP/DMV reported the wrong control response)
- **Where:** `PDP11/pdp11_dmc.c`, `dmp_ddcmp_event()` (the translation of the shared DDCMP engine's events into DMP/DMV control responses, patch 1). The DDCMP rules for a maintenance message received in Run, ISTRT and ASTRT (rules 21, 8, 17) run `ResetVariables`, which sets the state to Halt, before `NotifyMaintRcvd`; the translation looked at the current state and so always reported **014** ("maintenance message received while halted") instead of **012** ("received while running or starting: the tributary is now in the maintenance state, its buffers are returned"; DMV11 TM Table 3-7, 3-8).
- **Seen (2026-11-26, `tests/dmc_boot/vmsdmvmp.sh`; Ulli: multipoint and point-to-point):** a PDP-11 DMV11 client that boots on its own (`BOOT DMV0`, power-on boot) sends Request Program; the VAX-11/780's DMP11 (VMS V4.7) passed each to VMS with 014, and VMS took the 4 bytes but never started the service: no event, circuit "on -starting". The same on a multipoint tributary circuit (DMP-0.4) and point-to-point (DMP-0). Started from the VAX with `NCP LOAD NODE` the load worked (with case 127 fixed). The DMC11 is not affected (its control-out bit does not distinguish the state).
- **Fix (patch 29 v3, branch `dmv-mp-boot`):** the dispatcher keeps the state a rule fired in (`link.rule_state`); the translation decides 012/014 by it.
- **Tests:** `vmsdmvmp.sh` without LOAD: point-to-point (`P2P=1`) and multipoint PASS: VMS logs "DECnet event 5.1, remotely initiated state change ... Running → Maintenance", sends the secondary loader, the PDP-11 runs it. `tests/dmv11_boot` all PASS; VMS V4.7 DECnet pairs (`pair.sh`): DMP11 point-to-point and multipoint (vax780), DMV11 multipoint (microvax2) PASS, 3 of 3 compares each.
- **Found and fixed:** 2026-11-26.

### 129 — FIXED — Bug: BOOT DUPn too slow for VMS over a DMF32
- **Where:** `PDP11/pdp11_dup_boot.mac` (our bootstrap, patch 28): a MOP message other than a load was ignored; the Request Program was repeated only after about 5 s.
- **Seen (Ulli, 2026-11-28):** VMS V4.7 on a VAX-11/780 with a DMF32 sync line (DMF-SYNC, circuit DMF-0) as load host, PDP-11/84 in the realism mode, BOOT DUP0: "DECnet event 5.1 ... Running → Maintenance", then after 5 s "aborted service request, Circuit DMF-0, Receive error, Line communication error, %SYSTEM-F-DEVINACT", again and again. Ulli's register trace (SET DMF DEBUG=...;REG;INT): VMS's XGDRIVER, which runs DDCMP in software, master-resets the DMF32 sync line when it switches to maintenance, sends a 1-byte maintenance message (MOP code 12) and waits for a new Request Program; after about 4 s (the line's service timer, 4000 ms) it gives up and master-resets the line with the receiver off, so the bootstrap's repeat, 5 s of the slow PDP-11 later, was dropped ("sync message dropped, receiver disabled"). In my runs (11/34) the repeat came just in time. Over a DMC11 VMS answers the first request directly.
- **Fix (patch 29 v4, branch `dmv-mp-boot`):** the bootstrap repeats its last message at once on MOP code 12 and on Enter MOP Mode (code 6, NCP LOAD NODE). A first version repeated on every other message; over a DMC11 VMS also sends a DECnet routing message after the switch, the extra request made VMS send SECDUP twice and the load failed: now other messages are ignored again.
- **Tests (`tests/dmc_boot/vmsdup.sh` v3, `VAXDEV=DMF`, `PDPCPU`, `PDPMEM`, `PDPREALISM`, `MINNODE`):** DMF32 SECONDARY on an 11/34 and on an 11/84 with 1 MB in the realism mode PASS (SECDUP, TERDUP, HELLO, three "Load, Successful"); DMC11 SECONDARY and SYSTEM PASS; `tests/dmv11_boot` D1-D3, R8-R10 PASS. So the DMF32 can be used for down-line loads (Ulli remembered a manual saying it cannot; the DATADOC and VMS V4.4 Networking Manual say nothing of the kind).
- **Found and fixed:** 2026-11-28.

### 130 — OPEN — Suspicious: TERDUP/TERDUV on a 22-bit PDP-11 with little memory
- **Seen (2026-11-28, `vmsdup.sh VAXDEV=DMF PDPCPU=11/84 PDPREALISM=1`, default PDPMEM 64k):** SECDUP and TERDUP are loaded ("Load, Successful" twice), then the PDP-11 stops with "Trap vector fetch abort, PC: 125434" (SP 124566) during the system load; VMS: "Load, Line communication error". The same with 1 MB works, and an 11/34 with 64 KB works.
- **Not known:** whether DEC's TERDUP (which uses memory management to move itself to the top of memory) just needs more memory on a 22-bit machine, or whether SIMH's 11/84 does something wrong with 64 KB. Not investigated; a real 11/84 has at least 512 KB.
- **Also (2026-11-29, `tests/duv11` B2, DEC's SECDUV/TERDUV over a DUV11 with `mophost.py`):** a PDP-11/73 with 256 KB stops the same way (PC 125436, SP 124574, MMR3 20, KIPAR0 010701: kernel page 0 mapped above the end of memory) during the system load; 384 KB, 512 KB, 1 MB and 4 MB work; a PDP-11/34 with 64 KB (DU11, B4) works.  TERBOT sizes memory correctly (it probes in 8 KB steps with the stack just below each probe; with 256 KB KIPAR5 ends at 07710).  So the mapping above memory comes later, in the system load; still not known whether DEC's loader needs more than 256 KB on a 22-bit CPU or SIMH differs from a KDJ11.
- **Found:** 2026-11-28.
- **2026-12-20 (fix attempt):** not attempted (needs DEC's TERDUP/TERDUV analysed).

### 131 — FIXED — Missing command: a PEER could not be cleared
- **Where:** `PDP11/pdp11_dmc.c` `dmc_setpeer` (upstream, DMC11/DMR11/DMP11/DMV11), `VAX/vax_combo_lib.c` `combo_sync_set_peer` (ours, DMF32 and DMB32 sync line): `SET <unit> PEER=` without a value is "Invalid argument", and there was no other command. A DMP/DMV that had a PEER could not be turned back into a listening station (control station) without leaving the simulator; the only way was `DEPOSIT DMP PEER[n*512] 0`.
- **Seen (Ulli, 2026-11-28):** "How to UNSET SET DMP0 PEER=127.0.0.1:21302?"
- **Fix (patch 30, branch `nopeer`):** new commands, each refused while the unit is attached ("Unit already attached") and with a value ("Invalid argument"): `SET DMCn NOPEER`, `SET DMPn NOPEER`, `SET DMVn NOPEER`, `SET DMF NOPEER` / `SET DMF-SYNC NOPEER`, `SET DMB-SYNC NOPEER` (on the DMB's async units: "Command not allowed"). `combo_sync_clear_peer()` serves the DMF32 and DMB32. HELP DMC/DMP/DMV Attach, HELP DMF and HELP DMB name the command.
- **Patch 30 v2 (2026-11-28, Ulli asked whether the help covers NOPEER on every device with a PEER):** v1 named it in HELP DMC/DMP/DMV Attach and in the SET lists of HELP DMF and HELP DMB, but not in the DMC/DMP/DMV topic Configuration Set Peer; v2 adds it there (with: a DMP11/DMV11 without a peer only listens, a DMC11/DMR11 needs one to be attached). Not changed: the Chaosnet interfaces (PDP-11 `CH`, KA10 `CH10`, KS10 `CH11`, upstream), which also have `SET CH PEER=`: their ATTACH needs a peer, so clearing it has no use; a new `SET CH PEER=` replaces the old one.
- **Tests (`tests/nopeer/`):** `n1_vax780.ini` (DMC, DMR, DMP units 0 and 1, DMF and DMF-SYNC, refusals), `n2_microvax2.ini` (DMV), `n3_pdp11.ini` (DMC, DMP on an 11/34, DMV on an 11/73, attach after NOPEER listens), `n4_vax8200.ini` (DMB-SYNC, refusal on DMB0): all PASS, on the branch and on `integration`. `tests/dmv11_boot` T1-T6, P1-P4, R1-R5, R8-R10, D1-D3 PASS (R6, R7 SKIP: no ROM image).
- **Found and fixed:** 2026-11-28.

### 132 — FIXED — Bug: a listening port could not be attached again after a simulator exited
- **Where:** `sim_sock.c`, `sim_master_sock_ex()` (upstream): SO_REUSEADDR only with the switch -U (`sim_master_sock` in `sim_sock.h`); otherwise none, and on Windows SO_EXCLUSIVEADDRUSE.
- **Seen (Ulli, 2026-11-28):** a simulator with `ATTACH DMP0 127.0.0.1:1111` exits (EXIT); the same or another simulator gives `ATTACH DMP0 127.0.0.1:1111` a few seconds later: "Sockets: bind error 98 - Address already in use", "%SIM-ERROR: Can't open network port: 127.0.0.1:1111".
- **Cause:** the connections the first simulator had accepted on the port wait in TIME_WAIT (when it closed first) or FIN_WAIT2 (the other end still open) for up to a minute. Linux lets a new listener bind meanwhile only if the old sockets and the new one both have SO_REUSEADDR. Checked: `ATTACH -U` on the second simulator alone fails too; only with -U on both it works.
- **Fix (patch 31, branch `listen-reuse`):** on every system but Windows, `sim_master_sock_ex()` always sets SO_REUSEADDR. With POSIX semantics it only allows binding while earlier connections shut down; it never allows two listeners on the same address and port (Linux: EADDRINUSE as before). Windows keeps SO_EXCLUSIVEADDRUSE unless -U, because there SO_REUSEADDR would let a second program take over a port in use (not tested on Windows). HELP of the multiplexer attach (sim_tmxr.c, two places) says -U is needed on Windows only. Applies to every listening port of every simulator (multiplexers, DMC/DMP/DMV, DMF32/DMB32 sync lines, console Telnet).
- **Tests (`tests/listen_reuse/r.sh`):** before L1 (TIME_WAIT), L2 (FIN_WAIT2), L4 (PDP-11 DMV11) FAIL, L3 (a second listener while the first listens: refused) PASS; after 4 of 4 PASS, on the branch and on `integration`. `tests/dmv11_boot` T1-T6, P1-P4, R1-R5, R8-R10, D1-D3 PASS (R6, R7 SKIP: no ROM image); `tests/dmc_boot` deadconn.py/d1.ini PASS (2.9 s). Built: vax780, pdp11, microvax2, vax8200, altairz80.
- **Found and fixed:** 2026-11-28.

### 133 — FIXED — Pitfall: the VAX diagnostic tests of a parallel build share a console port
- **Where:** `VAX/tests/vax-diag_test.ini` (upstream), run by the makefile after each VAX simulator is built (`RegisterSanityCheck ... vax-diag_test.ini`): `set -qu console telnet=localhost:65432,telnet=buffered`.
- **Seen (2026-11-28, `make -j8 vax780 pdp11 microvax2 vax8200`, also before patch 31):** one "Sockets: bind error 98 - Address already in use" in the build output: the tests of several VAX simulators run at the same time and want the same port; only one gets it (patch 31 does not and should not change that: two listeners on one port stay refused). The tests still end with "0 errors detected"; the one without the port runs with its console on the terminal.
- **Possible fix:** a port per simulator in the test (e.g. derived from the simulator name), or no Telnet console in the test.
- **Found:** 2026-11-28.
- **Fixed (2026-12-20):** commits 34dca9f7 and 5b3a6c70, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): the quiet console of vax-diag tries the Telnet ports 65432-65439 in turn (SET NOON while trying, IF ... GOTO after each try; the first version nested IFs, which SCP refuses, and tried only 65432). Checked with 65432 and 65433 held by another program: vax780 and vax8600 at once took 65434 and 65435, both PASSED.

### 134 — FIXED — Bug: DUP11 jumper W3 removed cleared the wrong RXCSR bits
- **Where:** `PDP11/pdp11_dup.c` `dup_clear` (upstream): the device reset with W3 removed (`flag` FALSE) did `RXCSR &= ~(DTR|RTS)` under the comment "else save dtr & rts"; `dup_reset` (BUS INIT) always cleared everything.
- **Manual (DUP11 User's Manual EK-DUP11-OP-002, W3):** with the jumper removed, SEC XMIT, RTS and DTR (RXCSR 3-1) cannot be cleared by DEVICE RESET or BUS INIT; with it installed everything but TX done is cleared.
- **Fix (patch 32):** W3 removed keeps exactly RXCSR 3-1 and clears the rest, at device reset and at BUS INIT (Unibus DUP11; the DPV11 has no W3).
- **Test:** `tests/duv11/k1.ini` (K1) PASS.
- **Found and fixed:** 2026-11-29 (reading pdp11_dup.c for the DUV11).

### 135 — FIXED — Bug: SET DUP ADDRESS refused 8-byte boundaries
- **Where:** `PDP11/pdp11_dup.c` MTAB `ADDRESS` (DUP and DPV) with modulus 020 (upstream).
- **Seen:** `SET DUP ADDRESS=17760010` (the start of the floating address space, where a single DUP11 sits) was "Invalid argument"; the DUP11 is an 8-byte device in the floating space.
- **Fix (patch 32):** modulus 010.  Test K1.
- **Found and fixed:** 2026-11-29.

### 136 — FIXED — Bug: the DUP device described itself after the current bus
- **Where:** `PDP11/pdp11_dup.c` `dup_description` (upstream) returned the DUP11 or DPV11 text by `UNIBUS`, not by the device asked.
- **Seen:** HELP BOOT on the default 11/73 listed "DUP ... DPV11 bit synchronous interface".
- **Fix (patch 32):** by the device.  Test K1.
- **Found and fixed:** 2026-11-29.

### 137 — FIXED — Documentation: HELP DUP described commands that do not exist
- **Where:** `PDP11/pdp11_dup.c` `dup_help` (upstream): Configuration Set Peer (`SET DUPn PEER=host:port`) and Connectpoll (`SET DUPn CONNECTPOLL=n`); the DUP has neither (the peer is given with `ATTACH DUPn port,CONNECT=host:port`, the connection poll is fixed at 2 s).
- **Fix (patch 32):** the Peer topic now explains the ATTACH way and the 2 s poll; Connectpoll removed.
- **Found and fixed:** 2026-11-29.

### 138 — FIXED — Suspicious: prototypes of functions that do not exist
- **Where:** `PDP11/pdp11_dup.c` (upstream): `static void dup_update_rcvi (void);` and `dup_update_xmti` were declared and never defined or used (gcc -Wall: "declared 'static' but never defined").
- **Fix (patch 32):** removed.
- **Found and fixed:** 2026-11-29.

### 139 — DONE — Tool deviation: macro11's .INCLUDE delimiters
- **Where:** macro11 v0.3 (github.com/shattered/macro11), `getstring()`/`brackrange()`: a file name is taken between `<` and `>` or `^x...x`; DEC's form `.INCLUDE /file/` gives "Unable to open .INCLUDE file /file/" (the slashes become part of the name).
- **Impact:** `PDP11/pdp11_dup_boot.mac` and `pdp11_duv_boot.mac` use `.INCLUDE <pdp11_mop_boot.mac>` (assemble in the PDP11 directory).  Not a SIMH bug; no change needed unless the sources must assemble with DEC's MACRO-11 too.
- **Found:** 2026-11-29.
- **Closed (2026-12-20):** not a SIMH bug (macro11); no change needed (decided by Claude, for review).

### 140 — FIXED — Bug: mopctl.py ended with NameError after PASS
- **Where:** `tests/dmv11_boot/mopctl.py` v11 (ours): the last line `s.close()` named a variable that does not exist; after printing "PASS: program loaded and started" the script raised NameError (exit code 1).  `run_tests.sh` judges by the PASS line, so no result was wrong.
- **Fix:** v12 closes `line.s`.
- **Found and fixed:** 2026-11-29.

### 141 — FIXED — Bug: HELP DU/DUV named the board after the CPU's bus
- **Where:** `PDP11/pdp11_duv.c` `duv_help` (ours, patch 32 v1): the board name and bus in the help text followed `UNIBUS` (the CPU's bus), not the device.  On the default PDP-11/73 (Qbus) `HELP DU` began "The DUV11 is a single line synchronous interface of the Qbus"; on an 11/70 `HELP DUV` described the DU11.
- **Fix:** patch 32 v2 (second commit on `duv11`): the text follows the device (DU: DU11, Unibus; DUV: DUV11, Qbus), as `duv_description` already did.
- **Found:** 2026-11-29, Ulli's question which device name the DU11 has (on the vax780 `HELP DU` shows the DUMP command: the Unibus VAXen have no DU device, see `docs/DUV11_design.md` section 4).

### 142 — FIXED — Bug: KMC11 DIB vector count doubled
- **Where:** `PDP11/pdp11_kmc.c` (upstream): the DIB and `kmc_setDeviceCount` set `vnum` to 2 x the number of KMCs; the I/O library (`build_ubus_tab`, the conflict check, SHOW CPU IOSPACE) multiplies `vnum` by `lnt/ulnt` (the number of KMCs) again.  With `SET KDP DEVICES=2` the KDP claimed 8 vectors: a DMP11 autoconfigured behind it was refused at RESET, BOOT and GO ("Device DMP interrupt vector conflict with KDP at 0550"); the slot loop also put KDP vectors into the interrupt bits after KMCB (UCB, CH).
- **Fix (patch 33):** `vnum` 2 (vectors A and B of one KMC); `SHOW KDP VECTOR` shows the vectors of all KMCs (new `kmc_showVector`, as the DZ's `dz_show_vec`).
- **Found:** 2026-11-29, configuring DECnet-RSX on a PDP-11/94 with every SIMH synchronous device (two KMC11: KDP-0 and KDZ-0).

### 143 — FIXED — Bug: the disabled DMV sized the DMP's DIB
- **Where:** `PDP11/pdp11_dmc.c` `dmc_reset` (ours, patch 1): the DMP11 (Unibus) and DMV11 (Qbus) share their units and one DIB, and each reset sized the DIB for the device being reset.  The PDP-11 simulator has both; RESET runs the DMV's reset after the DMP's, so the DIB got the DMV's 16-byte unit length and DMP1 decoded as DMP0 (SHOW CPU IOSPACE: "DMP ... 1" instead of 2 units).
- **Fix (patch 33):** only the enabled one of the two sizes the DIB.
- **Found:** 2026-11-29, the same work (DECnet line DMP-1 never came up).

### 144 — FIXED — Bug: KMC11 kill report without the descriptor
- **Where:** `PDP11/pdp11_kmc.c` `kmc_txBufferIn` (upstream): a TX BUFFER IN with Kill (no Buffer Enable) on a line that was not transmitting answered CONTROL OUT 26 (Kill complete) with buffer descriptor address 0.  The COMM IOP-DUP Programming Manual (AA-5670A-TC) says the address is that of the descriptor in use when the kill was executed.  RSX-11M-PLUS DECnet's KDP driver kills a transmit that cannot go out (a line with no connection: the walker waits for CTS) and then crashed the system (IOT at 075610) on address 0.
- **Fix (patch 33):** the report carries the descriptor the walker has taken, else the first one of the oldest list queued, else 0; the deferred kill (transmission in progress) already reported it.
- **Found:** 2026-11-29, booting the new DECnet-RSX configuration with the KDP lines not connected.

### 145 — FIXED — Bug: DU11/DUV11 messages without a sync preamble
- **Where:** `PDP11/pdp11_duv.c` (ours, patch 32): in internal sync mode a received message's leading sync characters were implied; the receiver went active and the next message's first byte came right after the previous one's two fill characters.  RSX-11M-PLUS DECnet's DU driver turns search sync off and on after every message to resynchronize; with messages back to back (ACK, ACK, data) it lost the start of the second one: adjacency up, `LOOP CIRCUIT` failed.  With `SPEED=0` the fixed character time of 400 instructions also gave receive overruns (DDCMP NAK reason 9).
- **Fix (patch 33):** a received message is preceded by 8 sync characters (`DUV_LEADSYN`), as a DDCMP sender sends them; the receiver hunts in them (two in a row, one with ONESYNC, give receiver active); a message whose preamble is still running when search sync goes off waits and is found when it comes on again.  The character time at SPEED=0 is 1000 instructions; HELP DU/DUV Speed says so.  Test U2 v2 discards the second fill character of the previous message before its "nothing received" check (v1 relied on that fill having overrun the first).
- **Found:** 2026-11-29, LOOP CIRCUIT DU-0/DU-1 from RSX to VMS V4.7 (VAX-11/780 DMC11); after the fix DU-0/1 PASS (loop and NFT), `tests/duv11` all PASS.

### 146 — FIXED — Bug: the DMC11/DMR11/DMP11/DMV11 cancel ATTACH ... LOOPBACK
- **Where:** `PDP11/pdp11_dmc.c`, end of the command processing (upstream): `if (tmxr_get_line_loopback (line) ^ dmc_is_lu_loop_set (controller)) tmxr_set_line_loopback (line, dmc_is_lu_loop_set (controller))`. The board's LU LOOP bit (internal loop, used by EVDCA and NCP `SET LINE ... CONTROLLER LOOPBACK`) and the attach option `LOOPBACK` (an external loopback connector) share one tmxr flag; the first command with LU LOOP clear removes the connector.
- **Seen (2026-11-30, `tests/rsx_decnet/loopconn.py`):** RSX-11M-PLUS DECnet, `ATTACH DMC0 LOOPBACK` (SHOW: "attached to loopback"), circuit in SERVICE, `NCP LOOP CIRCUIT DMC-0 COUNT 10 LENGTH 32`: "Loop failed, line communication error, Receiver Unlooped count = 10"; the debug log shows "DMC0: Disabling loopback mode" right after the start. The same for DMC-2 (DMR11) and DMP-0 (with a PEER). Note: Table 4-1 of AA-EB28B-TC says LOOP CIRCUIT does not work with a DMR11 and a connector (use LOOP NODE); for the DMC11 and DMP11 it lists external loopback.
- **Possible fix (decision for Ulli):** keep the connector (attach option) separate from the board's internal loop: the line is looped while either is on.
- **Note:** the attach option is not a documented DMC feature (case 151): `dmc_attach` builds `Line=n,Connect=peer,<attach text>` and the multiplexer library takes `LOOPBACK` from it.
- **Found:** 2026-11-30.
- **Fixed (patch 34, branch `loopback`, Ulli: "Fix all LOOPBACK related issues", 2026-12-01):** `sim_tmxr.c` keeps two sources of a line's loopback: the connector of `ATTACH ...,Loopback` (`loopback_connector`, until DETACH) and the device's own maintenance loop (`loopback_device`, `tmxr_set_line_loopback`); the line is looped while either is on, so a device reset or a maintenance mode change no longer removes the connector (`tmxr_get_line_loopback_connector()` tells devices about it). A connector loops the modem leads as DEC's H325 (DTR to DSR and RI, RTS to CTS and DCD). `ATTACH <unit> LOOPBACK` needs no PEER and no port on the DMC/DMR/DMP/DMV (a DMP/DMV opens no hub); the DMC/DMR's LU LOOP is synchronized with the device flag only. SHOW names the connector ("attached to Loopback"); SHOW CONNECTIONS says "Device Loopback" for a device loop. HELP Attach of DMC/DMP/DMV, DUP/DPV, DU/DUV, DMF, DMB and the multiplexer attach help describe it.
- **Tests (2026-12-01):** `tests/rsx_decnet/loopconn.py` v6 on RSX-11M-PLUS DECnet (NCP LOOP CIRCUIT with the connector): DMC-0, DMC-1 (DMC11), DMC-2, DMC-3 (DMR11), DMP-0, DMP-1, DU-0, DU-1 (SET DUn CONNECTOR=H325), DUP-0, DUP-1, KDP-0-0, KDP-0-1: 12 of 12 PASS (before: DMC, DMR, DMP, DU FAIL). `tests/loopback` L1-L7 PASS. Regressions: `tests/duv11` 9 of 9, `tests/dmv11_boot` 21 PASS (R6, R7 SKIP), `tests/nopeer` 4 of 4; normal operation RSX to VMS V4.7 (`tests/rsx_decnet/synctest.py`: DMC-0, DMC-2, DMP-0, DU-0, DUP-0, KDP-0-0: adjacency, LOOP NODE, NFT) 6 of 6; builds pdp11, vax780, microvax1/2/3900, vax8200, pdp10-ks, h316 without warnings.

### 147 — FIXED — Bug: the DU11/DUV11 cancel ATTACH ... LOOPBACK
- **Where:** `PDP11/pdp11_duv.c` (ours, patch 32): the master reset calls `tmxr_set_line_loopback (FALSE)`, and a maintenance mode change sets it to "external loop" (the H315A test connector is modelled through the same flag).
- **Seen (2026-11-30, loopconn.py):** `ATTACH DU0 LOOPBACK`, `NCP LOOP CIRCUIT DU-0`: "Loop failed, line communication error, Receiver Unlooped count = 10"; RSX's DU driver master-resets the board when the line starts.
- **Possible fix:** as 146: the attach option stays, the maintenance modes add to it.
- **Found:** 2026-11-30.
- **Fixed (patch 34, branch `loopback`, Ulli: "Fix all LOOPBACK related issues", 2026-12-01):** `sim_tmxr.c` keeps two sources of a line's loopback: the connector of `ATTACH ...,Loopback` (`loopback_connector`, until DETACH) and the device's own maintenance loop (`loopback_device`, `tmxr_set_line_loopback`); the line is looped while either is on, so a device reset or a maintenance mode change no longer removes the connector (`tmxr_get_line_loopback_connector()` tells devices about it). A connector loops the modem leads as DEC's H325 (DTR to DSR and RI, RTS to CTS and DCD). `ATTACH <unit> LOOPBACK` needs no PEER and no port on the DMC/DMR/DMP/DMV (a DMP/DMV opens no hub); the DMC/DMR's LU LOOP is synchronized with the device flag only. SHOW names the connector ("attached to Loopback"); SHOW CONNECTIONS says "Device Loopback" for a device loop. HELP Attach of DMC/DMP/DMV, DUP/DPV, DU/DUV, DMF, DMB and the multiplexer attach help describe it.
- **Tests (2026-12-01):** `tests/rsx_decnet/loopconn.py` v6 on RSX-11M-PLUS DECnet (NCP LOOP CIRCUIT with the connector): DMC-0, DMC-1 (DMC11), DMC-2, DMC-3 (DMR11), DMP-0, DMP-1, DU-0, DU-1 (SET DUn CONNECTOR=H325), DUP-0, DUP-1, KDP-0-0, KDP-0-1: 12 of 12 PASS (before: DMC, DMR, DMP, DU FAIL). `tests/loopback` L1-L7 PASS. Regressions: `tests/duv11` 9 of 9, `tests/dmv11_boot` 21 PASS (R6, R7 SKIP), `tests/nopeer` 4 of 4; normal operation RSX to VMS V4.7 (`tests/rsx_decnet/synctest.py`: DMC-0, DMC-2, DMP-0, DU-0, DUP-0, KDP-0-0: adjacency, LOOP NODE, NFT) 6 of 6; builds pdp11, vax780, microvax1/2/3900, vax8200, pdp10-ks, h316 without warnings.

### 148 — FIXED — Suspicious: the DUP11/DPV11 can cancel ATTACH ... LOOPBACK
- **Where:** `PDP11/pdp11_dup.c` `dup_wr` (upstream): TXCSR device reset ("must also clear loopback if it was set") and a change of the maintenance select bits back to normal clear the line's loopback, the attach option included.
- **Seen (2026-11-30, loopconn.py):** not with RSX: `LOOP CIRCUIT DUP-0` and `LOOP CIRCUIT KDP-0-0` with `ATTACH DUPn LOOPBACK` PASS (the RSX DUP driver and the KMC11 microcode in SIMH do not reset the DUP). A diagnostic that resets the board or leaves a maintenance mode would lose the connector.
- **Found:** 2026-11-30 (code reading after 146/147).
- **Fixed (patch 34, branch `loopback`, Ulli: "Fix all LOOPBACK related issues", 2026-12-01):** `sim_tmxr.c` keeps two sources of a line's loopback: the connector of `ATTACH ...,Loopback` (`loopback_connector`, until DETACH) and the device's own maintenance loop (`loopback_device`, `tmxr_set_line_loopback`); the line is looped while either is on, so a device reset or a maintenance mode change no longer removes the connector (`tmxr_get_line_loopback_connector()` tells devices about it). A connector loops the modem leads as DEC's H325 (DTR to DSR and RI, RTS to CTS and DCD). `ATTACH <unit> LOOPBACK` needs no PEER and no port on the DMC/DMR/DMP/DMV (a DMP/DMV opens no hub); the DMC/DMR's LU LOOP is synchronized with the device flag only. SHOW names the connector ("attached to Loopback"); SHOW CONNECTIONS says "Device Loopback" for a device loop. HELP Attach of DMC/DMP/DMV, DUP/DPV, DU/DUV, DMF, DMB and the multiplexer attach help describe it.
- **Tests (2026-12-01):** `tests/rsx_decnet/loopconn.py` v6 on RSX-11M-PLUS DECnet (NCP LOOP CIRCUIT with the connector): DMC-0, DMC-1 (DMC11), DMC-2, DMC-3 (DMR11), DMP-0, DMP-1, DU-0, DU-1 (SET DUn CONNECTOR=H325), DUP-0, DUP-1, KDP-0-0, KDP-0-1: 12 of 12 PASS (before: DMC, DMR, DMP, DU FAIL). `tests/loopback` L1-L7 PASS. Regressions: `tests/duv11` 9 of 9, `tests/dmv11_boot` 21 PASS (R6, R7 SKIP), `tests/nopeer` 4 of 4; normal operation RSX to VMS V4.7 (`tests/rsx_decnet/synctest.py`: DMC-0, DMC-2, DMP-0, DU-0, DUP-0, KDP-0-0: adjacency, LOOP NODE, NFT) 6 of 6; builds pdp11, vax780, microvax1/2/3900, vax8200, pdp10-ks, h316 without warnings.

### 149 — FIXED — Limitation: no loopback connector on a DMP11/DMV11 without a PEER
- **Where:** `PDP11/pdp11_dmc.c` `dmc_attach` (ours, patch 1): a DMP/DMV without a PEER opens a listening hub with one drop line per possible tributary; tmxr refuses `LOOPBACK` on a multi-line attach ("Ambiguous Loopback specification").
- **Workaround:** set a PEER (any address) first; then `ATTACH DMPn LOOPBACK` is accepted (case 146 then cancels it).
- **Found:** 2026-11-30.
- **Fixed (patch 34, branch `loopback`, Ulli: "Fix all LOOPBACK related issues", 2026-12-01):** `sim_tmxr.c` keeps two sources of a line's loopback: the connector of `ATTACH ...,Loopback` (`loopback_connector`, until DETACH) and the device's own maintenance loop (`loopback_device`, `tmxr_set_line_loopback`); the line is looped while either is on, so a device reset or a maintenance mode change no longer removes the connector (`tmxr_get_line_loopback_connector()` tells devices about it). A connector loops the modem leads as DEC's H325 (DTR to DSR and RI, RTS to CTS and DCD). `ATTACH <unit> LOOPBACK` needs no PEER and no port on the DMC/DMR/DMP/DMV (a DMP/DMV opens no hub); the DMC/DMR's LU LOOP is synchronized with the device flag only. SHOW names the connector ("attached to Loopback"); SHOW CONNECTIONS says "Device Loopback" for a device loop. HELP Attach of DMC/DMP/DMV, DUP/DPV, DU/DUV, DMF, DMB and the multiplexer attach help describe it.
- **Tests (2026-12-01):** `tests/rsx_decnet/loopconn.py` v6 on RSX-11M-PLUS DECnet (NCP LOOP CIRCUIT with the connector): DMC-0, DMC-1 (DMC11), DMC-2, DMC-3 (DMR11), DMP-0, DMP-1, DU-0, DU-1 (SET DUn CONNECTOR=H325), DUP-0, DUP-1, KDP-0-0, KDP-0-1: 12 of 12 PASS (before: DMC, DMR, DMP, DU FAIL). `tests/loopback` L1-L7 PASS. Regressions: `tests/duv11` 9 of 9, `tests/dmv11_boot` 21 PASS (R6, R7 SKIP), `tests/nopeer` 4 of 4; normal operation RSX to VMS V4.7 (`tests/rsx_decnet/synctest.py`: DMC-0, DMC-2, DMP-0, DU-0, DUP-0, KDP-0-0: adjacency, LOOP NODE, NFT) 6 of 6; builds pdp11, vax780, microvax1/2/3900, vax8200, pdp10-ks, h316 without warnings.

### 150 — FIXED — Suspicious / Limitation: loopback connector modem leads and the async maintenance modes
- **(a) Modem leads of a looped line** (`sim_tmxr.c` `tmxr_set_get_modem_bits`, upstream): with DTR on, a looped line reports DSR and carrier, CTS follows RTS; ring is reported only while DTR is off (the rule for an incoming network connection). DEC's loopback connectors wire the modem leads back: the H325 (DZ, DUP, DV, DMC; AA-EB28B-TC figure 4-13, our reading of a poor scan) DTR to DSR and ring, RTS to CTS and carrier; the H315 (DU, DL11-E; figure 4-12) differently. With an H325 a DZ11 sees ring with DTR on, SIMH reports it with DTR off, so a diagnostic that checks the modem leads may fail. Not checked with a diagnostic.
- **(b) Maintenance (internal) loop modes not modelled:** PDP-11/Unibus and Qbus DZ11/DZV11/DZQ11 (`pdp11_dz.c`, also the VAXen with a DZ): the MAINT bit (CSR 3) reads as zero (in `CSR_MBZ`); DLI lines (`pdp11_dl.c`): the DL11 maintenance bit (XCSR 2) is stored but has no effect (the console DL11 has it since patch 22); DH11 (`pdp11_dh.c`): the maintenance bit is not used; DHU11/DHV11 (`pdp11_vh.c`): local loopback works, auto echo and remote loopback do nothing. The VAXstation DZ (`vax4xx_dz.c`), the DMF32 and DMB32 async lines (ours) and the DMB32 sync line have their maintenance loops.
- **Effect:** DEC diagnostics that run their internal loop tests fail on these devices; tests with the external connector (`ATTACH ... Line=n,Loopback`) can work, the modem lead checks aside.
- **Found:** 2026-11-30 (Ulli's question which SIMH devices have a loopback connector; code reading).
- **Fixed (patch 34, branch `loopback`, 2026-12-01):**
  - (a) a line with a loopback connector reports the modem leads as the H325 wires them (DTR to DSR and RI, RTS to CTS and DCD), and they drop with DTR/RTS; the DZ11 shows carrier and ring of such a line together (the DZ's own rule for a telnet session shows ring only while DTR is off) and passes a DTR drop to it also without `-a`. The DU11/DUV11 take their connector from `SET DUn/DUVn CONNECTOR=H315|H325|DEFAULT` (the board's: DU11 H315, figure 4-12 of AA-EB28B-TC; DUV11 H325, table 4-1): H315 DTR to carrier and CTS, RTS to ring, SEC XMIT to DSR and SEC RCV; H325 DTR to DSR and ring, RTS to CTS and carrier, SEC XMIT to SEC RCV; the external loop maintenance mode has the H315A of the DUV11 manual. RSX DECnet's DU driver waits for DSR and never sets SEC XMIT, so with the H315 its LOOP CIRCUIT gets no answer (loopconn.py: DU-0 FAIL with the default H315, PASS with CONNECTOR=H325) - as a real DU11 with an H315 would do, if our reading of the scanned figure is right.
  - (b) DZ11/DZV11/DZQ11: CSR bit 3 (MAINT) turns every line of the board around (DZ11 User's Guide EK-DZ110-UG-002: "All lines are turned around"): a transmitted character goes into the silo as received on its line (if its receiver is enabled), cut to the line's character length; the lines' input is dropped; CLR and BUS INIT clear it. DL11 lines (DLI/DLO): transmitter status bit 2 sends the character into the line's own receiver (done, overrun, interrupt) and drops line input, as on the console (patch 22). DH11: SCR bit 9 loops all 16 lines (DH11 User's Manual EK-ODH11-OP-002 3.3.8): a DMA character becomes the next received character of its line. DHU11/DHV11: automatic echo (01) and remote loopback (11) per the DHU11 User's Guide EK-DHU11-UG-002; local loopback (10) now ignores line input. HELP DZ, DLI, VH describe them (the DH has no HELP).
  - Not modelled: the staggered connectors (H3271, H3277: line pairs 0-1, 2-3, ...), timing, parity and framing errors in the loops; the DZ silo is 16 entries in SIMH (the real one 64).
- **Tests:** `tests/loopback` L1 (DZ MAINT, 5-bit characters, CLR, H325 carrier and ring), L2 (DU H315/H325, master reset keeps the connector), L3 (DL11 maintenance, overrun), L4 (DH11 maintenance by a program), L5 (DHU11 echo, remote, local, normal with a TCP client): PASS.

### 151 — FIXED — Documentation: ATTACH ... LOOPBACK of the sync devices is not documented
- **Where:** HELP of DMC/DMP/DMV and DUP/DPV (upstream) and DU/DUV (ours, patch 32). `dmc_attach` builds `Line=n,Connect=peer,<attach text>`, the DUP and DU pass their attach text on as well, so `tmxr_open_master` accepts its generic option `LOOPBACK` (SHOW: "attached to loopback"). None of the device HELP texts names it; `HELP DMC`, `HELP DMP`, `HELP DUP`, `HELP DU` (PDP-11) and `HELP DMF` (VAX-11/780) have no "loopback" at all. Only the multiplexers' attach help (e.g. `HELP DZ ATTACH`: `ATTACH DZ Line=n,Loopback`, with the modem lead rule) describes it. The DMF32/DMB32 sync lines were not checked.
- **Seen:** Ulli, 2026-12-01 ("there's no ATTACH DMCn LOOPBACK option ... not in the SIMH help"); my answer of 2026-11-30 had called it a device option.
- **PEER required (Ulli, 2026-12-01):** `ATTACH DMC0 LOOPBACK` without a PEER gives "Peer must be specified before attach"; a DMP/DMV without a PEER refuses it as ambiguous (case 149). A looped line has no partner, so the PEER is meaningless for it; set to any address it is only carried along. `ATTACH DMCn SYNC=...` already needs no PEER.
- **Fix with 146-149:** `ATTACH <unit> LOOPBACK` accepted without a PEER (and without a port) on every sync device, as with SYNC=; the connector kept apart from the board's own loop; documented in each device's Attach help (with the board's own loop modes).
- **Found:** 2026-12-01.
- **Fixed (patch 34, branch `loopback`, Ulli: "Fix all LOOPBACK related issues", 2026-12-01):** `sim_tmxr.c` keeps two sources of a line's loopback: the connector of `ATTACH ...,Loopback` (`loopback_connector`, until DETACH) and the device's own maintenance loop (`loopback_device`, `tmxr_set_line_loopback`); the line is looped while either is on, so a device reset or a maintenance mode change no longer removes the connector (`tmxr_get_line_loopback_connector()` tells devices about it). A connector loops the modem leads as DEC's H325 (DTR to DSR and RI, RTS to CTS and DCD). `ATTACH <unit> LOOPBACK` needs no PEER and no port on the DMC/DMR/DMP/DMV (a DMP/DMV opens no hub); the DMC/DMR's LU LOOP is synchronized with the device flag only. SHOW names the connector ("attached to Loopback"); SHOW CONNECTIONS says "Device Loopback" for a device loop. HELP Attach of DMC/DMP/DMV, DUP/DPV, DU/DUV, DMF, DMB and the multiplexer attach help describe it.
- **Tests (2026-12-01):** `tests/rsx_decnet/loopconn.py` v6 on RSX-11M-PLUS DECnet (NCP LOOP CIRCUIT with the connector): DMC-0, DMC-1 (DMC11), DMC-2, DMC-3 (DMR11), DMP-0, DMP-1, DU-0, DU-1 (SET DUn CONNECTOR=H325), DUP-0, DUP-1, KDP-0-0, KDP-0-1: 12 of 12 PASS (before: DMC, DMR, DMP, DU FAIL). `tests/loopback` L1-L7 PASS. Regressions: `tests/duv11` 9 of 9, `tests/dmv11_boot` 21 PASS (R6, R7 SKIP), `tests/nopeer` 4 of 4; normal operation RSX to VMS V4.7 (`tests/rsx_decnet/synctest.py`: DMC-0, DMC-2, DMP-0, DU-0, DUP-0, KDP-0-0: adjacency, LOOP NODE, NFT) 6 of 6; builds pdp11, vax780, microvax1/2/3900, vax8200, pdp10-ks, h316 without warnings.

### 152 — FIXED — Bug: DH11 registers out of the console's reach after SET DH ENABLE
- **Where:** `PDP11/pdp11_dh.c` `dh_reset` (upstream): unlike the DZ and the other floating devices it does not call `auto_config`. After `SET DH ENABLE` and `RESET` the I/O page dispatch is built while the DH has no address yet; `SHOW CPU IOSPACE` shows it at 17760020, but `EXAMINE`/`DEPOSIT 17760020` give "Address space exceeded" until the CPU has run (the run rebuilds the dispatch). Programs are not affected.
- **Found:** 2026-12-01 (`tests/loopback` L4 writes the DH registers with a program for this reason).
- **Fixed (2026-12-20):** commit dff239e3, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): dh_reset runs auto_config; `SET CPU 11/70`, `SET DH ENABLE`, `RESET`, `EXAMINE 17760020` gives 000000 (the old build: "Address space exceeded").

### 153 — FIXED — Documentation bug: HELP <dev> SET omits the unit settings
- **Where:** `scp.c` `fprint_set_help_ex` (upstream). The device part skips extended modifiers that are unit-only (`MTAB_VUN` without `MTAB_VDV`) when the device has more than one unit; the unit part skips every modifier when exactly one unit is enabled and it is unit 0 (`if ((enabled_units == 1) && (found_unit == 0)) continue;`). A device with several units of which only unit 0 is enabled falls between the two.
- **Seen (Ulli, 2026-12-01):** `SET DMC0 CORRUPTION=10` works, but `HELP DMC SET` (PDP-11, default `SET DMC LINES=1`) lists only LINES, CONNECTPOLL, ADDRESS, VECTOR, ENABLE/DISABLE and DEBUG. The same for the DUP (no SPEED, CORRUPTION, W3/W5/W6, PROGRAM), the DU (no SPEED, CORRUPTION, CLEAR, ONESYNC, SYSCLOCK, CONNECTOR, PROGRAM), the DMP and the DMV. After `SET DMC LINES=2` the list has `set DMCn PEER=`, `NOPEER`, `SPEED=`, `MICRODIAG=`, `TYPE=`, `STATS`, `CORRUPTION=`, `BOOTOFFSET=`, `PASSWORD=`, `PROGRAM=`.
- **No per-unit help:** `HELP DMC0` gives the same text as `HELP DMC` (SCP takes the unit's device); the unit settings belong in `HELP DMC SET` as `set DMCn ...` lines.
- **Possible fix:** list the unit settings in the unit part also when only unit 0 is enabled, as `set DMC0 ...` (a unit name, since a device-level SET refuses unit-only settings, case 35).
- **Found:** 2026-12-01.
- **Audit (2026-12-01, `docs/HELP_SHOW_audit.md` B1):** of the 22 PDP-11 and VAX simulators exactly seven devices have the pattern: DMC, DMP, DMV, DUP, DPV, DU, DUV. The per-device list of missing settings is in the audit document. `HELP dev SHOW` is not affected.
- **Fixed (patch 35, branch `help-show`, Ulli: fix it, 2026-12-01):** `fprint_set_help_ex` names the unit (`DMC0`) when only unit 0 of a device of several units is enabled, and its unit part lists the unit-only extended settings that the device part skipped. `HELP DMC SET` on the PDP-11 now has `set DMC0 PEER=`, `NOPEER`, `SPEED=`, `MICRODIAG=`, `TYPE=`, `STATS`, `CORRUPTION=`, `BOOTOFFSET=`, `PASSWORD=`, `PROGRAM=`; the same for DMP, DMV, DUP, DPV, DU, DUV. The audit run after the fix (`tests/help_audit/summary_after.txt`) finds no unit setting missing.

### 154 — FIXED — Bug: the DMC/DMP/DMV corruption factor in SHOW
- **Where:** `PDP11/pdp11_dmc.c` (upstream): the DMC's modifier is `{ ..., "CORRUPT", "CORRUPTION=factor ..." }` (SHOW name CORRUPT, SET name CORRUPTION; the DMP/DMV entries use CORRUPTION for both); all three have `MTAB_NMO`; `dmc_showcorrupt` prints "Corruption=n milligulps (...)" or "No Corruption" without a line end (SCP adds none for `MTAB_NMO`, cf. case 15).
- **Seen (Ulli, 2026-12-01):** `SET DMC0 CORRUPTION=10`, then `SHOW DMC0` does not show it; `SHOW DMC0 CORRUPT` shows it with the prompt on the same line; `SHOW DMC0 CORRUPTION` gives "Non-existent parameter: CORRUPTION"; `SHOW DMP0 CORRUPTION` gives "No Corruption" without a line end.
- **Possible fix:** SHOW name CORRUPTION on the DMC too, no `MTAB_NMO` (shown in plain SHOW as on the DUP and DU), a line end where SCP needs one.
- **Found:** 2026-12-01.
- **Audit (2026-12-01, `docs/HELP_SHOW_audit.md` B2, D1):** confirmed on every simulator with these devices. The DMC/DMP/DMV hide further settings from plain SHOW (`MTAB_NMO`): MODE (upstream), BOOTOFFSET, PASSWORD, TRIBUTARY, BOOTUNIT, POWERONBOOT, REMOTELOAD, PROGRAM (ours), while the DUP/DU/DUV show all theirs; options in the audit document, D1.
- **Fixed (patch 35, Ulli: fix it and show all settings, 2026-12-01):** the DMC's SHOW name is CORRUPTION; CORRUPTION, MODE, TRIBUTARY, BOOTUNIT, POWERONBOOT, REMOTELOAD, PROGRAM, BOOTOFFSET and PASSWORD are no longer `MTAB_NMO`, so plain `SHOW DMCn`/`DMPn`/`DMVn` lists them as the DUP and DU list theirs (`No Corruption, mode=SOFTWARE, tributary=0, bootunit=0, nopoweronboot, noremoteload, program=SECONDARY`; DMC: `bootoffset=377, password=377, program=SECONDARY`); the display routines print no line end of their own (SCP adds it for SHOW <unit> <item>). SHOW ... SWITCHES, STATS, QUEUES, DDCMP stay named reports. HELP DMC/DMP/DMV Switches, Boot switches and Corruption say where the values are shown. `tests/dmv11_boot` R3 expects the lower case items (run_tests.sh v11).

### 155 — FIXED — Bug: SHOW RLn OPEN and SHOW RLn LOAD print no line end
- **Where:** `PDP11/pdp11_rl.c`, the OPEN and LOAD modifiers (upstream), shared by the PDP-11 and every VAX with an RL (MicroVAX I/II/3900, rtVAX 1000, 730, 750, 780, 8200, 8600).
- **Seen (audit, 2026-12-01):** `SHOW RL0 OPEN` prints "cover closed", `SHOW RL0 LOAD` prints "load reset", each without a line end; the next output or the prompt follows on the same line. Both items are `MTAB_NMO`; SCP adds a line end only to items without it, so the display routine must print one (as for SPINDLE, case 15).
- **Possible fix:** the display routines print a line end.
- **Found:** 2026-12-01 (`docs/HELP_SHOW_audit.md` B3).
- **Fixed (patch 35):** both display routines end their line. Checked: `SHOW RL0 OPEN` "cover closed", `SHOW RL0 LOAD` "load reset", each on its own line.

### 156 — FIXED — Bug: SHOW CPU AUTOBOOT and NOAUTOBOOT print no line end
- **Where:** the AUTOBOOT/NOAUTOBOOT modifiers of `VAX/vax_sysdev.c` (MicroVAX 3900) and `VAX/vax630_sysdev.c` (MicroVAX II, rtVAX 1000), upstream.
- **Seen (audit, 2026-12-01):** `SHOW CPU NOAUTOBOOT` and `SHOW CPU AUTOBOOT` print the current state ("NOAUTOBOOT" or "AUTOBOOT") without a line end. In plain `SHOW CPU` the item is correct.
- **Possible fix:** a line end when the item is shown by name.
- **Found:** 2026-12-01 (`docs/HELP_SHOW_audit.md` B4).
- **Fixed (patch 35):** `sysd_show_halt` ends the line for the NOAUTOBOOT item (match 1, named only); the AUTOBOOT item in the plain SHOW CPU is unchanged.

### 157 — FIXED — Documentation bug: HELP VH offers the DHV mode on the Unibus VAXen
- **Where:** `PDP11/pdp11_vh.c` `vh_help` (upstream). The DHV entry of the modifier table is inside `#if !UNIBUS`, so the VAX-11/730, 750, 780, 8200 and 8600 have the DHU mode only (default and only mode).
- **Seen (audit, 2026-12-01):** HELP VH on these simulators says "By default, the DHV11 mode is selected" and shows `sim> SET VHn DHV`; `SET VH DHV` and `SET VH0 DHV` give "Non-existent parameter - DHV"; `SHOW VH` shows "DHU mode".
- **Possible fix:** the help names the DHV mode only where it exists.
- **Found:** 2026-12-01 (`docs/HELP_SHOW_audit.md` B5).
- **Fixed (patch 35):** on the Unibus VAXen HELP VH says the controllers are DHU11s and always use the DHU mode; the DHV text and `SET VHn DHV` remain where the DHV mode exists (Qbus VAXen, PDP-11).

### 158 — FIXED — Suspicious: SET DMCn QUEUES and DDCMP do nothing
- **Where:** `PDP11/pdp11_dmc.c` (upstream), the modifiers `{ MTAB_XTD|MTAB_VUN|MTAB_NMO, 0, "QUEUES", "QUEUES", NULL, &dmc_showqueues, ... }` and the same for DDCMP, in the DMC, DMP and DMV tables.
- **Seen (HELP/SHOW audit, 2026-12-01):** both have a SET name but no SET routine and no value pointer; SCP's SET then ends without doing anything and without a message (`SET DMC0 QUEUES`: no output). HELP DMC SET does not list them (SCP skips extended items without a SET routine), so only a user who guesses the command meets it.
- **Possible fix:** no SET name (NULL mstring) for the two reports, so `SET DMC0 QUEUES` gives "Non-existent parameter".
- **Found:** 2026-12-01.
- **Decision (Ulli, 2026-12-01):** a message "Non-settable parameter", done in SCP for every simulator (option 1), not by removing the SET names.
- **All rows with the pattern** (source scan of the whole tree, `/tmp/hs/scan158.py`): `PDP11/pdp11_dmc.c` QUEUES, DDCMP; `VAX/vax610_mem.c` ADDRESS (MicroVAX I MCTL: `HELP MCTL SET` listed `set MCTL ADDRESS`, `SET MCTL ADDRESS=1000` did nothing); `AltairZ80/ibc.c`, `s100_adcs6.c` VECTABLE; `AltairZ80/s100_jair.c`, `sol20.c` PORT; `B5500/b5500_mt.c` DENSITY; `I7000/i7000_ht.c` LENGTH; `PDP18B/pdp18b_g2tty.c` DEVNO.
- **Fixed (patch 35 v2, second commit on `help-show`):** `set_cmd` refuses such an item with `Non-settable parameter: <name>` (status SCPE_NOFNC, so a DO script sees an error); `fprint_set_help_ex` no longer lists it. SHOW of the items is unchanged. Checked: `SET DMC0 QUEUES`, `SET DMC0 DDCMP`, `SET MCTL ADDRESS(=1000)` give the message, `SHOW DMC0 QUEUES` works, HELP DMC SET and HELP MCTL SET no longer list them; builds pdp11, microvax1, vax780 (diagnostics PASSED), altairz80, b5500, i7090, pdp15; `tests/dmv11_boot` 21 PASS (R6, R7 SKIP).

### 159 — FIXED — Bug: no KA820 boot RAM and EEPROM (VDS machine check)
- **Where:** `VAX/vax820_bi.c` register table (upstream): nothing at 2009 0000-2009 FFFF.
- **Seen (Ulli, 2026-12-01):** DEC's Diagnostic Supervisor (ZZ-EBSAA 10.2-633, SYSMAINT-APR-86.RK07): `LOAD EVSBA.EXE`, `SET FLAGS QUICK`, `START /SECTION:MANUAL`, `SIZE`, and `LOAD EBKAX`, `START` both end in "Machine check exception through SCB vector: 04(X)", type code 10 (BI ERR). With a temporary trace: EVSBA reads 2009 8178 (EEPROM: logical console node), EBKAX 2009 0000 (boot RAM).
- **Fixed (patch 36, branch `ka820-vds`):** boot RAM (8 KB, repeated to 2009 7FFF) and EEPROM (16 KB, a byte per even address) per KA820, EEPROM defaults from the KA820 TM appendix H, `ATTACH KAn file`, `SET KAn EEPROM=WRITE|NOWRITE` (Ulli's decisions: defaults and a file; attach and switch); `docs/KA820_VDS_design.md` 3.1. EVSBA and EBKAX run (`tests/vds_8200`).

### 160 — FIXED — Bug: machine check logout fields
- **Where:** `machine_check` in `VAX/vax820_bi.c` and `VAX/vax780_sbi.c` (upstream).
- **Seen:** the logout printed by the supervisor for case 159: VA 0003D1DC, VA' 0003D1E0 (addresses on the stack: `Write (SP + 8, ...)` sets `mchk_va` before the VA push reads it), MAR 0, status 00400000 ("status word invalid"), PC at failure 00027B60 (the handler: `intexc` had loaded PC). EBKAX test 32 states the expected logout of a nonexistent memory read (VA 1FFFFFF0, VA' 1FFFFFF4, MAR DFFFFFF0, status 005A0003, PC at failure the PC at detection).
- **Fixed (patch 36):** the VA is taken before the pushes; the 8200 logout is as TM 5.2.1 with MAR and status from the failing VAXBI read (`bi_mchk`, design doc 3.2); the 780 VA likewise. EBKAX test 32 passes.

### 161 — FIXED — Bug: MFPR NICR readable
- **Where:** `ReadIPR` in `VAX/vax820_bi.c` (upstream).
- **Seen:** EBKAX test 3: "Expected RESERVED OPERAND FAULT did not occur during MFPR from a write only processor register address", register 19 (NICR). The KA820 TM appendix F marks NICR "illegal to read"; the other registers it marks illegal already faulted.
- **Fixed (patch 36):** reserved operand fault.

### 162 — FIXED — Limitation: KA820 serial-line units 1-3 are constants
- **Where:** `ReadIPR`/`WriteIPR` in `VAX/vax820_bi.c` (upstream): RXCSn 0, TXCSn ready, writes ignored.
- **Seen:** EBKAX test 40 (loopback: no done, no interrupts), 41 (baud rates).
- **Fixed (patch 36):** device SLU (design doc 3.4): loopback bus, edge interrupts at IPL 14, baud rates in simulated time; Ulli: also telnet/serial lines (TMXR) in this session. Test 41 needs `SET CLOCK NOCATCHUP` (case 175). `tests/vds_8200/slu_echo_test.py` PASS.

### 163 — FIXED — Bug: the KA820 watch chip
- **Where:** `wtc_rd_pa`/`wtc_wr_pa` in `VAX/vax_watch.c` (upstream; used only by the 8200).
- **Seen:** EBKAX tests 48 (written fields not kept), 49 (the clock does not run from a written time), 50 (RAM at 200B 8040 returned the seconds). Reading the code: `(pa & 63) >> 1` (registers 0-31 only), the data not shifted into the byte lane (registers at addresses with bit <1> set read 0 with MOVB), no one-bit rotation of the PCI bus (TM figure 6-6: software reads year 82 as A4), time writes ignored (host clock).
- **Fixed (patch 36, 8200 only, Ulli's decision):** design doc 3.5. Tests 48-50 pass with `SET CLOCK NOCATCHUP`. The other VAXen keep the host clock.

### 164 — FIXED — Suspicious: watch chip range 128 KB
- **Where:** `WATCHSIZE` in `VAX/vax820_defs.h` (upstream): `(1u << REGAWIDTH)`, so 200B 8000 - 200D 7FFF went to the watch chip; the comment and `WATCHWIDTH` (7) say 200B 8000 - 200B 807F.
- **Fixed (patch 36):** `1u << WATCHWIDTH`.

### 165 — FIXED — Limitation: no control store patches
- **Where:** WCSA/WCSD/WCSL in `VAX/vax820_bi.c` (upstream): WCSD returned FF, WCSL was ignored.
- **Seen:** EBKAX test 51 "Control Store Read Error" at ROM addresses 1555 and 2AAA (expected AAAAAAAAAA and 5555555555).
- **Fixed (patch 36):** patch RAM, CAM, WCSL loader with checksum, WCSA/WCSD read-back, EEPROM primary patches at power-up, the two ROM test words (derived; design doc 3.6).

### 166 — FIXED — Bug: KA820 BIIC registers, byte and word writes
- **Where:** `ka_rdreg`/`ka_wrreg` in `VAX/vax820_ka.c` (upstream registers, ours for IMSK/FIDEST/ISRC), `mctl_wrreg` in `VAX/vax820_mem.c` (ours).
- **Seen:** after EBKAX test 53 a machine check reading 2000 4028 (BCICSR); test 53 writes a word to bb+0E (EINTRCSR <31:16>), which `ka_wrreg` stored as a longword in the low bits.
- **Fixed (patch 36):** design doc 3.7; `bi_merge_write`.

### 167 — FIXED — Bug: IPINTR mask ignored, IPINTRSRC not write-1-to-clear
- **Where:** MT_IPIR in `VAX/vax820_bi.c`, BI_ISRC in `VAX/vax820_ka.c` (ours, patch 7).
- **Seen:** EBKAX test 55 "IP interrupt not blocked by mask".
- **Fixed (patch 36):** `ka_send_ipintr`. VMS V5.5 SMP on the 8300 (sets the masks) works at normal speed and THROTTLE 400K; the V4.7 START/CPU test needs VMS047_1.R81 (not uploaded this time).

### 168 — FIXED — Limitation: RXCD to the own node
- **Where:** `rxcd_wr`/`rxcd_rd` in `VAX/vax820_ka.c` (ours, patch 7).
- **Seen:** EBKAX test 56: "No RXCD interrupt detected", "RXCD Data Error", "Error in source Node ID".
- **Fixed (patch 36):** the processor's own RXCD register (BUSY, sender, data; console interrupt with PCntl CSR CONIE); between the 8300's processors unchanged.

### 169 — FIXED — Bug: PCntl CSR writes can only clear bits
- **Where:** `pcsr_wr` in `VAX/vax820_ka.c` (upstream): `ka_pcsr &= ~(PCSR_WR) | (val & PCSR_WR)`.
- **Seen:** reading the code while doing case 168 (CONIE never set).
- **Fixed (patch 36):** writable bits replaced; CRDCLR clears the CRD interrupt.

### 170 — FIXED — Limitation: no VAXBI passive release
- **Where:** interrupt dispatch in `VAX/vax_cpu.c` (`if (vec)`), MS820 BIIC in `VAX/vax820_mem.c` (upstream).
- **Seen:** EBKAX test 53 "Passive Release condition undetected": it forces an interrupt from an MS820's UINTRCSR to KA0 and withdraws it; the KA820 then takes SCB vector 0.
- **Fixed (patch 36):** MS820 UINTRCSR, IDENT answer through `nexusA`, `VEC_PASSREL` (8200 only) in the CPU core; design doc 3.9.

### 171 — FIXED — Limitation: cache disable and forced cache parity
- **Where:** CADR, CACHEX in `VAX/vax820_bi.c` (upstream).
- **Seen:** EBKAX test 45 ("Statistical Cache Error": no time difference with the cache off), 47 ("Cache Parity Error not machine checked").
- **Fixed (patch 36):** design doc 3.10. Test 45 passes at THROTTLE 400K, test 47 see case 174. A higher cost per bus access made the supervisor's delay calibration (done with the cache off) explode in the built-in diagnostic test: one instruction time.

### 172 — OPEN — Limitation: MS820 ECC diagnostic mode derived, not documented
- **Where:** `VAX/vax820_mem.c` (patch 36).
- **Seen:** EBKAX tests 29 (single-bit errors: detection, correction, CRD interrupt) and 30 (double-bit: RDS machine check) failed.
- **Fixed as far as known (patch 36, Ulli: derive from EBKAX):** design doc 3.11; both tests pass. The address term rests on two data points, the CSR2 layout on what EBKAX accepted. Needs: the MS820 technical manual (Ulli has none).
- **2026-12-20 (fix attempt):** the real derived MS820 ECC code needs the MS820 technical manual; not available.

### 173 — FIXED — Bug: RCX50 byte lanes
- **Where:** `fl_rd` in `VAX/vax820_stddev.c` (upstream).
- **Seen:** reading the code while fixing case 163 (same bus rule).
- **Fixed (patch 36):** the byte in its lane. `tests/rx50_8200` vms1.ini (VMS V4.7 EXCHANGE INITIALIZE/COPY, DIFFERENCES 0) and t0.ini (block 791) as before.

### 174 — DONE — Limitation: EBKAX test 47 MAR and PC at failure
- **Where:** `VAX/vax820_ka.c` cache model (patch 36).
- **Seen:** test 47 forces wrong cache parity on even bytes and reads; the machine check, type code 08, VA, VA' and status 4003 match, but EBKAX expects MAR = PC at failure = 6009 0668 for every subtest (the faulting MOVBs are at 6009 0665 and 6009 0646; SIMH gives the last bus read 6009 0664 and the PC 6009 0667), and a subtest reading the odd byte AEC01 expects an error too. A whole-longword check made the supervisor fail in its own exception handling.
- **Decision (Ulli, 2026-12-02):** leave it, documented.
- **Closed (2026-12-20):** left as is, documented (Ulli, 2026-12-02).

### 175 — OPEN — Limitation: catch-up ticks and real speed in diagnostics
- **Where:** `sim_timer.c` (upstream catch-up ticks).
- **Seen:** EBKAX tests 41 (characters per tick-counted window) and 49 (watch chip seconds) were off by about a factor of 2 with catch-up ticks (SHOW CLOCKS: "Catchup Ticks Sched: 392"); test 45 times a loop that at host speed takes less than one 10 ms tick.
- **Workaround:** `SET CLOCK NOCATCHUP` for diagnostic runs; test 45 at `SET THROTTLE 400K` (`tests/vds_8200/nocatchup.ini`, `throttle.ini`).
- **2026-12-20 (fix attempt):** a change of the catch-up design; the workaround stays documented; not done.

### 176 — OPEN — Suspicious: writes to nonexistent VAXBI addresses ignored
- **Where:** `WriteReg` in `VAX/vax820_bi.c` (upstream): a write that no node takes is dropped silently.
- **Expected on a real KA820:** NO ACK, machine check with the write memory bit (status <21>). Not changed: no program seen that depends on it.
- **2026-12-20 (fix attempt):** the KA820 write-error semantics (MCST_WMEM) need the KA820 technical manual; not available.

### 177 — FIXED — Bug: byte and word writes to the DWBUA's and KLESI-B's BIIC registers
- **Where:** `uba_wrreg` in `VAX/vax820_uba.c` (upstream), `kb_wrreg` in `VAX/vax820_klesib.c` (ours, patch 11).
- **Seen:** checking the other VAXBI devices after case 166 (the DMB32, DEBNA and KDB50 merge correctly).
- **Fixed (patch 36):** `bi_merge_write` for the BIIC registers.

### 178 — FIXED — Bug: ATTACH -R KAn is refused
- **Where:** `VAX/vax820_ka.c` (ours, patch 36): the KA0/KA1 units have `UNIT_ATTABLE` but not `UNIT_ROABLE`, so SCP refuses `ATTACH -R` with "Read Only operation not allowed". `ka_eep_wr` already checks `UNIT_RO` (no file write) and `ka_attach` skips writing the defaults for a read-only file, so the rest is ready for it.
- **Seen (2026-12-02):** attaching a copy of a saved KA820 EEPROM image (`EEPROM.IMA` from Ulli's utility floppy BL-FG80D) read-only, to keep it unchanged.
- **Workaround:** attach a writable copy; with `SET KAn EEPROM=NOWRITE` (the default) the file is not written (checked: the copy stays byte for byte the same after a power-up).
- **Possible fix:** `UNIT_ROABLE` in the KA units' flags.
- **Fixed (patch 36 v2, Ulli: fix both, 2026-12-02):** the KA units have `UNIT_ROABLE`; `ATTACH -R KA0 file` attaches read only, the file stays unchanged (`tests/ka820_eeprom/dtype.ini` T2).

### 179 — FIXED — Bug: the KA820 DTYPE revision does not come from the attached EEPROM
- **Where:** `ka_reset` in `VAX/vax820_ka.c` (ours, patch 36): `dtype = (ka_eep_rev () << 16) | DTYPE_KA820`, with `ka_eep_rev()` built from the constants `VAX820_REV` (5) and `VAX820_PATCH` (21) in `vax820_defs.h`. The same function fills the EEPROM defaults, so without an attached file the two agree.
- **Real KA820 (TM EK-KA820-TM-003):** processor initialization loads the Device Register from the EEPROM (initialization step 23; appendix D.1: CPU revision <31:27>, patch revision <26:17> and the secondary patch bit <16> written by the initialization microcode from EEPROM location 2009 816C; device type <15:0> from 2009 8168).
- **Seen (2026-12-02):** the saved EEPROM images on Ulli's utility floppies hold other revisions: BL-FG80D `EEPROM.IMA` 202B (CPU rev 4, patch rev 21, 233 patches), BL-FG80I `EEPROM.IMA` 903B (CPU rev 18 = KA825, patch rev 29, 423 patches). Attached, SIMH loads their patches (checksum 69696969) but still reports DTYPE 282B0105 (rev 5, patch 21). Software that compares the patch revision in DTYPE with the patches it finds (EBUCA, the diagnostics, VMS's secondary patch loading) sees a mismatch.
- **Possible fix:** at power-up, load DTYPE <31:16> from EEPROM 2009 816C/816E and <15:0> from 2009 8168/816A, as the microcode does; the constants then only fill the defaults.
- **Also:** SIMH's power-up reset runs at start-up, before an ini file's `ATTACH KA0`, and BOOT does no power-up, so an attached EEPROM's control store patches took effect only after `RESET -P`.
- **Fixed (patch 36 v2, Ulli: fix both, 2026-12-02):** every KA reset loads DTYPE from the EEPROM (`ka_eep_dtype`); ATTACH and DETACH of an EEPROM file act as a power-up of that processor (DTYPE and the primary control store patches, as changing the EEPROM on a real module needs a power cycle). HELP KAn ATTACH says so. `tests/ka820_eeprom/dtype.ini`: defaults 282B0105, BL-FG80D's image 202B0105 (233 patches loaded at ATTACH), after RESET the same, after DETACH 282B0105, BL-FG80I's image 903B0105 (423 patches).

### 180 — FIXED — Bug: the console RCX50 as EBKAX checks it
- **Where:** `VAX/vax820_stddev.c` `fl_rd`, `fl_svc`, `fl_maint_status`, `fl_xfer_status` (upstream, Matt Burke's 8200 code), the RCX50 interrupt in `VAX/vax820_bi.c` and the PCntl CSR in `VAX/vax820_ka.c`.
- **Seen (2026-12-02):** EBKAX with the EEPROM image saved on a real VAX 8200 (Ulli's utility floppy BL-FG80D; case 179) failed tests 33 and 34: "Incorrect device identification" (expected 4, actual 0) and "No RX50 Interrupt received". That EEPROM enables the RCX50 self-test (2009 8176 = 08); SIMH's default EEPROM disables it (10), and EBKAX then skips most of the RCX50 checks, so the default runs passed.
- **What the tests check** (traced and disassembled in the running supervisor): test 33 reads byte 200B 0000 (a register the TM's table does not list) and expects 4; Initialize and then Maintenance Mode on each unit must end with DONE, no ERROR and exactly one interrupt; after Maintenance Mode the test reads 512 bytes from RX5EB (without clearing the buffer address first) and expects 00, 01, ... FF, FF, FE, ... 00. Test 34: Initialize, then extended function 4 (version in RX5CS2), each with DONE, no ERROR and one interrupt.
- **SIMH before:** register 0 read 0; only Read/Write Sector set the interrupt, without looking at RXIE (PCntl CSR bit 7), and PCntl CSR bit 5 (RX IRQ) never showed it; the maintenance functions completed without an interrupt; an extended function never completed (no DONE, no interrupt); the ERROR bit (RX5CS0 bit 7) was never set and the error code stayed in RX5CS1 until a reset; RX5CS3/RX5CS4 were always 0 ("FIXME"); a busy controller's registers could be read (CS0 even showed DONE while busy, from the written extended motor timeout bit).
- **Fixed (patch 36 v2; KA820 TM 6.5 and appendix E, EBKAX where the TM says nothing):** register 0 reads 4; every function ends with RX IRQ, which interrupts KA0 only with RXIE set, shows in PCntl CSR bit 5 and is cleared by writing bit 6 or by the interrupt; while a function runs every register reads as a null byte (TM 6.5.2.2); each function starts with no error and an error sets ERROR; maintenance status: RX5CS3 the selected unit's available, ready and write protected bits and the volume changed bits (set by Initialize for the diskettes found and by ATTACH/DETACH, reported and cleared by Read Status), RX5CS4 the configuration; data transfer status: RX5CS3 the current sector; Maintenance Mode leaves the pattern in the buffer with the buffer address 0; extended functions 0 (read with retries), 1 (write) and 4 (version, register VERSION); drive 1 (RX5CS0 bit 2) does not exist, a transfer there gives error 90. HELP CS describes it.
- **Tests:** EBKAX tests 33/34 with the real EEPROM: 0 errors (before 4); all of EBKAX with the real EEPROM and with SIMH's defaults: 3 errors each (45 and 47, cases 174/175, as before); VMS V4.7 console floppy (`tests/rx50_8200/vms1.ini`): output as before; STABACKIT (`tests/rx50_8200/stab1.ini`: the kit is complete, 47 verified copies) and BOOT CS0 from the kit (`boot1.ini`, new: standalone BACKUP V4.7 reaches its prompt).

### 181 — OPEN — Limitation: parts of the console RCX50 not modelled
- **Where:** `VAX/vax820_stddev.c` (upstream code; case 180 left these out for lack of documentation).
- **Not modelled:** Read Address (the six header bytes in RX5EB); extended functions 2 and 3 (report/set format parameters of non-native diskettes) and 5 (read a sector and compare it with the buffer): they end without an error and do nothing; the RCX50 interrupt on a drive status change (RX INTRB, TM appendix E); the deleted data mark of extended function 1. The version reported by extended function 4 is not documented: register VERSION, default 1 (EBKAX only displays it).
- **2026-12-20 (fix attempt):** the RCX50 manual is needed; not available.

### 182 — FIXED — Bug: ATTACH -R CSn refused
- **Where:** `fl_unit` in `VAX/vax820_stddev.c` (upstream: no `UNIT_ROABLE`); HELP CS ATTACH (`fl_attach_help`, ours, patch 35, HELP/SHOW audit) says "with -R it is read only".
- **Seen (2026-12-02):** `tests/rx50_8200/boot1.ini` attaching the standalone BACKUP kit read only: "%SIM-ERROR: CS0: Read Only operation not allowed", then VMB "%BOOT-F-Unable to read console volume".
- **Fixed (patch 36 v2):** both units have `UNIT_ROABLE`; the RCX50 reports a read-only diskette as write protected (RX5CS3 bit 3; a write gives error B0). Checked: boot1.ini boots standalone BACKUP from the three diskettes attached read only, the files stay unchanged.

### 183 — FIXED — Bug: SET KAn EEPROM=WRITE gave "Invalid argument"
- **Where:** `ka0_mod[]`, `ka1_mod[]` in `VAX/vax820_ka.c` (ours, patch 36): `{ UNIT_EEPWE, UNIT_EEPWE, ..., "EEPROM=WRITE", ... }` and the same for NOWRITE, plain modifiers whose match names contained "=". `set_cmd` cuts the argument at "=" (name "EEPROM", value "WRITE") before it compares names, so neither entry ever matched; a value on a plain modifier is "Invalid argument".
- **Seen (Ulli, 2026-12-02):** DEC's EEPROM utility EBUCA under the diagnostic supervisor: "Put control panel switch in update position", then "%%ERROR-UNSUCCESSFUL EEPROM WRITE-CHECK UPDATE SWITCH"; `SET KA0 EEPROM=WRITE` at the sim> prompt: "Invalid argument". Not found before because the tests never wrote the EEPROM from a guest and HELP only listed the command.
- **Fixed (patch 36 v3):** one extended device modifier EEPROM with the value WRITE or NOWRITE (`ka_set_eep`, `ka_show_eep`); a wrong or missing value is refused with a message; SHOW KAn shows "EEPROM writes enabled" or "EEPROM write protected". `tests/ka820_eeprom/switch.ini`: a program's EEPROM write is ignored with NOWRITE (default) and lands in the attached file with WRITE (one byte changed); vax8200 diagnostics and dtype.ini PASS.

### 184 — FIXED — Bug: VMS SHUTDOWN hung at OPCCRASH with the system disk on the KDB50
- **Where:** `rq_map_ba` and the write top end of `rq_svc` in `PDP11/pdp11_rq.c` (Open SIMH code; reached here first through the KDB50 of patch 9, which uses mapped transfers with the PTEs that VMS hands to the controller).
- **Seen (Ulli, 2026-12-05):** VAX 8200/8300, VMS V4.7 from the KDB50: `@SYS$SYSTEM:SHUTDOWN` stopped after `$ RUN SYS$SYSTEM:OPCCRASH`, with and without automatic reboot, KA1, `SET THROTTLE`, `SET CPU IDLE=VMS` or `SET CPU CONHALT`; "SYSTEM SHUTDOWN COMPLETE" never appeared. The same system disk on the RQ (UDA50 on the DWBUA) shut down normally, so the earlier tests, which booted from the RQ and never shut down, did not show it.
- **Cause:** OPCCRASH writes the crash dump through the boot driver at IPL 31 and polls the response ring. The KDB50 maps the buffer through the PTEs; for the dump of the first page of memory the PTE is valid with page frame 0 (PTE 80000000), so the physical address is 0. `rq_map_ba` returned the physical address and 0 for "invalid", so the transfer looked like a failed fetch. The write top end then started nothing and returned without a response: the command stayed in progress for ever, and every later command queued behind it. (Debug: the write at LBN 609E3 entered `rq_svc` top and never reached `sim_disk_wrsect`; the map entry read 80000000.)
- **Fixed (patch 37):** `rq_map_ba` returns TRUE/FALSE and the address through a pointer; a write whose first word cannot be fetched ends with a host buffer access error (non-existent memory, with an error log message), as the bottom end already did for a later word.
- **Tests:** `tests/shutdown_8200/`: Ulli's configuration (4 MB, IDLE=VMS, KDB50, DMB32, DZ, his EEPROM, the RCX50 diskette) shuts down to "SYSTEM SHUTDOWN COMPLETE" (before: stuck at IPL 31, PC 801AD46C); with automatic reboot and CONHALT it boots again; VMS V5.5 on the 8300 (KA1 enabled) shuts down, stops CPU 1 and reboots; VMS V4.7 on the MicroVAX II (RQDX3) shuts down as before.

### 185 — FIXED — Bug: VMS on the VAX 8200/8300 asked for the date and time at every boot
- **Where:** `clk_reset` and the TODR file in `VAX/vax820_stddev.c` (Open SIMH), the KA820 power-up load of the watch chip in `VAX/vax_watch.c` (`wtc_update`, ours, patch 36).
- **Seen (Ulli, 2026-12-05):** "PLEASE ENTER DATE AND TIME (DD-MMM-YYYY  HH:MM)" at every boot of his 8300 (no TODR file); in the shutdown tests also after an automatic reboot in the same run.
- **Cause:** VMS reads the KA820 watch chip (CSR A, B, D, then year, month, time) and asks when the chip is invalid or its year is not VMS's marker 82; VMS keeps only month, day and time in the chip and takes the year from the system disk. (1) Without a TODR file `clk_reset` marked the chip invalid at every reset (Open SIMH; before patch 36 CSR A also read 0). (2) Since patch 36 the KA820's chip loads the host's time at power-up with the host's year (26), not the year 82 that the VMS mode of the other VAXen returns (ours); VMS then wrote year 0 (invalid) and asked. (3) With ATTACH TODR the chip was valid, but the file kept only the TODR, so the 8200's chip started from the host's year again at every simulator run (Open SIMH).
- **Fixed (patch 38, Ulli's choice "battery-backed"):** the KA820's chip is valid from power-up and a reset leaves it alone; without a file it starts from the host's time in VMS mode with year 82 and VMS's 1982 calendar (the leap-day rule of `wtc_rd`, now shared as `wtc_vms_date`); with ATTACH TODR the chip's time is saved as the difference to the host's local time whenever the program sets the chip (CSR B with SET clear) and loaded from it at power-up; a new file starts with the host's real year (STD mode), so VMS asks once. The TOY file grows from 12 to 20 bytes (an old file attaches, its new fields read 0). HELP WTC and HELP TODR ATTACH describe it.
- **Facts found:** VMS V4.7 writes the chip on SET TIME and at SHUTDOWN, not at the boot's date prompt; it did not write the chip for a date earlier than the one its system disk last knew.
- **Tests:** `tests/todr_8200` T1 (no file: no prompt, today's date, no prompt after an automatic reboot) and T2 (file: the time VMS set, 01-MAR-2027, comes back in the next simulator run) PASS; VMS V5.5 on the 8300 boots and reboots without a prompt; the shutdown tests (`tests/shutdown_8200` v2: the second boot is now seen at the login prompt) PASS; the MicroVAX II asks as before (unchanged); EBKAX as before (tests 45, 47), watch chip tests 48/49 pass.
- **Note:** reading CSR D through `wtc_rd` still calls `wtc_set_valid`, which also forces CSR A's divider and CSR B's binary/24-hour bits (all VAXen; left as it is, EBKAX passes).

### 186 — OPEN — Bug: the built-in HSC's MSCP server never compares host data
- **Where:** `DEC/dec_rf.c`, `rf_svc`, bottom end (CI-Mulligan; the RF server is a copy of `PDP11/pdp11_rq.c` adapted to SCS).
- **What:** the Compare branch (`cmd == OP_CMP`) is inside `#if 0`: a Compare Host Data command, or a read or write with compare, ends with success whatever the host buffer holds. The host buffer address updates are commented out with `//FIXME` (`PUTP32 (pkt, RW_WBAL, ...)` after a non-existent memory error on a write or read, and after each transfer), so an end packet after a partial transfer carries the original buffer address. (The disabled loop also contains the `bc - i` slip of case 9.)
- **Effect:** VMS data checks (`/DATA_CHECK`, DUDRIVER compare functions) against a disk served by the built-in HSC never find a difference. Not tested.
- **Possible fix:** a compare that reads the host buffer through `scs_read` (as the write path does) and compares it with the disk data; the RW_WBAL updates if the SCS buffer descriptors need them.
- **Found:** 2026-12-11, checking this list against pocketprobe/open-simh branch `CI-Mulligan` at 10287f2 for cases relevant to the CI software (Ulli's request; the spreadsheet "CI-Mulligan known issues relevance", sheet New observations, and the project doc `CI_Mulligan_known_issues_relevance.md`). Not in Open SIMH 87eb7d5 or our fork: the CI code exists only in that branch (squashed into Kyle Brown's commit fea8368 there).

### 187 — OPEN — Documentation: HELP RF is the RQ text
- **Where:** `DEC/dec_rf.c`, `rf_help` and the MTAB controller type entries (CI-Mulligan).
- **Seen (vax780 at 10287f2):** `HELP RF` begins "UDA50A MSCP Disk Controller (RF)" and describes four controllers RQ, RQB, RQC and RQD; `HELP RF SET` offers `set RF RQDX3`, `UDA50`, `KDA50`, `KRQ50`, `KRU50`, `KLESI`, `RUX50`; `SHOW RF` says "UDA50, 4 units". The RF device is the HSC's MSCP server on the CI, so none of this applies; also every RQ drive type is offered, the RC25 (KLESI only) and the RX/RD drives included (cases 13 and 24 for the RQ).
- **Possible fix:** a help text of its own for the built-in HSC, without the controller types and with the drive types an HSC served.
- **Found:** 2026-12-11, checking this list against pocketprobe/open-simh branch `CI-Mulligan` at 10287f2 for cases relevant to the CI software (Ulli's request; the spreadsheet "CI-Mulligan known issues relevance", sheet New observations, and the project doc `CI_Mulligan_known_issues_relevance.md`). Not in Open SIMH 87eb7d5 or our fork: the CI code exists only in that branch (squashed into Kyle Brown's commit fea8368 there).

### 188 — OPEN — Bug (cosmetic): SHOW CPU on the HSC70 repeats a phrase
- **Where:** HSC70 simulator, CPU display (CI-Mulligan; the console-log lanes and SET CPU QUIET/NOQUIET came with Kyle Brown's commit 279425e of 2026-12-04).
- **Seen:** `SHOW CPU` prints `CPU     HSC70, the console-log lanes are on, the console-log lanes are on`; `SHOW DEV` the same.
- **Cause:** in `PDP11/pdp11_cpu.c` both modifier entries, QUIET and NOQUIET, have the display routine `cpu_show_quiet` (`PDP11/pdp11_cpumod.c`), and both are shown in plain SHOW CPU.
- **Possible fix:** the display routine on one of the two entries only (or `MTAB_NMO` on the other).
- **Found:** 2026-12-11, checking this list against pocketprobe/open-simh branch `CI-Mulligan` at 10287f2 for cases relevant to the CI software (Ulli's request; the spreadsheet "CI-Mulligan known issues relevance", sheet New observations, and the project doc `CI_Mulligan_known_issues_relevance.md`). Not in Open SIMH 87eb7d5 or our fork: the CI code exists only in that branch (squashed into Kyle Brown's commit fea8368 there).

### 189 — OPEN — Documentation: HELP CI SET has no text for NODE and GROUP
- **Where:** the VAX CI devices' modifier tables (CI-Mulligan; `VAX/vax780_ci.c`, `VAX/vax_cibci.c`, `VAX/vax_cibca.c`).
- **Seen (vax780 at 10287f2):** `HELP CI SET` lists `set CI NODE` and `set CI GROUP` with an empty description (the BOOTNODE/BOOTUNIT lines of our BOOT CI patch have one).
- **Possible fix:** help strings naming the node number range (`ci_set_node` takes 0 to `CI_MAX_NODES`) and the form of the multicast group address.
- **Found:** 2026-12-11, checking this list against pocketprobe/open-simh branch `CI-Mulligan` at 10287f2 for cases relevant to the CI software (Ulli's request; the spreadsheet "CI-Mulligan known issues relevance", sheet New observations, and the project doc `CI_Mulligan_known_issues_relevance.md`). Not in Open SIMH 87eb7d5 or our fork: the CI code exists only in that branch (squashed into Kyle Brown's commit fea8368 there).

### 190 — OPEN — Suspicious: ks_read_rbn has an empty body
- **Where:** `HSC/hsc_ks.c`, `ks_read_rbn` (CI-Mulligan, the HSC70's K.sdi disk data channel).
- **What:** `void ks_read_rbn (UNIT *uptr, uint32 dma, uint32 lbn) { }`: reading a replacement block (RBN) leaves the HSC's data buffer unchanged, while `ks_read_lbn` reads RCT blocks through `ks_read_rct` for LBNs beyond the host area. If the HSC software reads an RBN (bad block replacement, RCT handling) it gets stale data. Probably unfinished; not tested.
- **Found:** 2026-12-11, checking this list against pocketprobe/open-simh branch `CI-Mulligan` at 10287f2 for cases relevant to the CI software (Ulli's request; the spreadsheet "CI-Mulligan known issues relevance", sheet New observations, and the project doc `CI_Mulligan_known_issues_relevance.md`). Not in Open SIMH 87eb7d5 or our fork: the CI code exists only in that branch (squashed into Kyle Brown's commit fea8368 there).

### 191 — OPEN — Bug: SET KS KSI8 leaves the K.si 8-port data channel with 4 units
- **Where:** `HSC/hsc_ks.c`, `ks_set_ctype` and the KSI8 entry of `ks_mod` (CI-Mulligan, the HSC70's disk requestor).
- **What:** the KSI8 modifier passes the type code `K_SI8_MICRO` (0007, "microcode loaded"); `ks_set_ctype` stores it and then enables units 4-7 only when the code is `K_SI8` (0212, "no microcode loaded"), otherwise it disables them and clears `UNIT_DISABLE`. The two codes never match, so the 8-port mode always keeps 4 drives.
- **Seen (hsc70 at 10287f2):** `SET KS KSI8`, `SHOW KS`: "KS slot=2, halted, K.si 8-port data channel, 4 units"; `SET KS4 ENABLE`: "Command not allowed".
- **Possible fix:** test for both codes (`(dibp->sts == K_SI8) || (dibp->sts == K_SI8_MICRO)`); which code the HSC software expects in the requestor status before and after its microcode load is to be checked.
- **Context:** the HSC70 simulator has one disk requestor (KS, slot 2), one tape requestor (KT, slot 3) and the K.ci (KH, slot 1). `kg_init` (`HSC/hsc_kg.c`) would give further HSC devices slots 4-15, but the KS code uses its single `ks_dib` and `ks_unit[]` globally, so a second disk requestor needs a second device and per-instance code; until then a simulated HSC70 has at most 4 disk drives, or 8 once this case is fixed.
- **Found:** 2026-12-12, answering Ulli's question whether Kyle's HSC70 has more than one disk requestor; added at Ulli's request. Not in Open SIMH 87eb7d5 or our fork.

### 192 — OPEN — Bug: the HSC70's tape requestor (K.sti) is very probably not functional
- **Where:** `HSC/hsc_kt.c` (CI-Mulligan): `kt_init`, `kt_svc`, `kt_process_frb`; compared with the disk requestor `HSC/hsc_ks.c`, which Kyle Brown reworked in many numbered steps while `hsc_kt.c` is still essentially the code of the squash commit fea8368 (one later commit, b95dbdb, only moved console output to the log lanes).
- **Service start:** `kt_init` starts unit 0 with `sim_clock_coschedule (&kt_unit[0], tmxr_poll)`, and `kt_svc` re-arms itself the same way (line ~1305). Kyle's note A447 in `hsc_ks.c` records that this pattern "NEVER FIRED" for the K.sdi (four startup lines, then no service) and replaced it with the requestor's own timer (`sim_activate_abs (..., KS_SVC_TICK)`).
- **Units:** only KT0 is started and halted; the calls for KT1-KT3 are commented out (the K.sdi starts all four).
- **Start-up check:** `kt_init` writes KG$RSL/KG$VRS at `kt_dib.cma` without the K.sdi's A295 check (no start while the HSC software has not given the module its control memory home; before that check the K.sdi wrote into low control memory).
- **Read record forward (`kt_process_frb`, opcode 027):** for each of the FRB's buffers it calls `sim_tape_rdrecf` for a new record and copies only the first 512 bytes into the 512-byte buffer: a record longer than 512 bytes (BACKUP's 8 KB and larger blocks) is cut, and a multi-buffer read takes one record per buffer instead of spreading one record over the buffers. The read return code is ignored, so a tape mark, end of tape or end of data is never reported to the HSC.
- **Write record (opcode 0216):** the record size from the FRB (`rsb`) is read but not used; every buffer is written as a 512-byte record of its own (`sim_tape_wrrecf (uptr, xbuf, 512)`), the return code is ignored.
- **Loose ends:** `TA85_CAP` is a placeholder (`FIXME: should be 2.6GB capacity`); the drive diagnostic command `kt_diag` has `TODO: check this`.
- **What exists:** the STI drive commands (online, rewind, disconnect, get characteristics and status, position, tape mark, set unit characteristics, ...) are implemented.
- **Expected effect:** a VMS host may see a TA drive come online through the HSC70, but reading or writing a real save set would fail or give wrong data.
- **Not tested.** A test needs the HSC70 with a TA tape image attached and VMS on a CI VAX (MOUNT, BACKUP to and from the tape).
- **Found:** 2026-12-12, answering Ulli's question whether the HSC70's tape requestor is functional (code reading of CI-Mulligan at 10287f2); added at Ulli's request. Not in Open SIMH 87eb7d5 or our fork.

### 193 — OPEN — Bug: make pdp11 fails (dec_uqssp.h not found)
- **Where:** `makefile`, `PDP11_OPT` (CI-Mulligan at 10287f2).
- **Seen:** `make pdp11` stops with `./PDP11/pdp11_tq.c:90:10: fatal error: dec_uqssp.h: No such file or directory`; `pdp11_rq.c` (line 131) includes it as well.
- **Cause:** the header is in `DEC/dec_uqssp.h` in this branch (the CI work's `DEC/` directory), and `VAX_OPT`, `VAX780_OPT` and `HSC70_OPT` have `-I ${DECD}`, but `PDP11_OPT = -DVM_PDP11 -I ${PDP11D} ...` has not. Other simulators that build `pdp11_rq.c`/`pdp11_tq.c` without `-I ${DECD}` fail the same way (not checked one by one; the CMake build not checked).
- **Possible fix:** add `-I ${DECD}` to `PDP11_OPT` (and to every other option set whose sources include a header from `DEC/`).
- **Found:** 2026-12-12, building a PDP-11 simulator to disassemble the HSC software; added at Ulli's request. Not in Open SIMH 87eb7d5 or our fork: there the header is `PDP11/pdp11_uqssp.h` (renamed and moved to `DEC/` in this branch).

### 194 — FIXED — Limitation: the HSC70's OCP lamps are not displayed
- **Where:** `HSC/hsc70_pio.c`, switch/display register SWDR (virtual 170042, P.ioj offset 021), PIO modifiers (CI-Mulligan).
- **What:** the simulator gives the HSC software the Online switch (`SET PIO ONLINE/OFFLINE`: bit 02000 on every read) and the Fault switch (`SET PIO INIT`: bit 04000), but the lamp bits the software writes (bits <4:0>, the five-bit OCP display: INIT, FAULT, Online indicator, two blank lamps) are shown nowhere; `SHOW PIO STATUS` reports the switch position, not the Online indicator.
- **How the HSC software uses the switch and lamp (V8.30, `CIMGR.SYM`, disassembled 2026-12-12 with the hsc70 simulator's EXAMINE -m, image loaded at 0; Kyle Brown's disassembly archive `notes/` named the cells):**
  - Offset 6272/6274 holds the pair (170042, 2000) = the Online switch; only CIMGR tests it, in two places:
  - 14234: called for incoming START and STACK packets; switch out -> the packet is discarded (no new virtual circuit); switch in -> node number and a per-node table (142360) are checked, then the packet is processed.
  - 20100: SCS connect request; switch out -> the request is rejected at once (reply built with R1 = 12), without searching the registered services; switch in -> the list at 142342 is searched by the 16-byte service name.
  - Existing virtual circuits and connections are not touched; nothing polls the switch, so a change is seen only at the next circuit or connection attempt. This matches the HSC50 operator manual (2.2.6 Online Switch: no new virtual circuits; the indicator goes off when the last circuit is broken) and Ulli's test (a booted VAX kept being served after SET PIO OFFLINE).
  - Online indicator (reading, not proven): 17214 counts a cell 6270 up and sets lamp bit value 4 (`BIS #4,@#170042`), 26410 counts it down and clears the lamp at 0; Kyle's notes call 6270 a port-idle watchdog.
- **Tests (2026-12-12, hsc70 + vax780 at 10287f2, VMS V5.5-2H RA82 on KS0):** HSC70 started with SET PIO OFFLINE: the 780's BOOT CI did not get through within 7 minutes; control run with SET PIO ONLINE: VMS at STDRV after 123 s. Switching offline while the HSC runs and then booting a VAX was not completed.
- **Possible fix:** show the lamps, e.g. `SHOW PIO LAMPS` (INIT, FAULT, ONLINE, the fault code), and optionally a debug line when the software changes them.
- **Found:** 2026-12-12, analysing Ulli's question what SET PIO OFFLINE does; added at Ulli's request.
- **Fixed (2026-12-12, at Ulli's request):** `SHOW PIO LAMPS` (CI-Mulligan branch `pio-lamps`, commit d2d769c, `cimulligan_3_pio_lamps_v1.patch`) prints `INIT=off FAULT=on ONLINE=on BLANK1=off BLANK0=off (lamp bits 14)`; MTAB_NMO, so a plain SHOW PIO is unchanged; HELP PIO SHOW lists it.
- **Lamp assignment found for the fix:** bit 4 INIT (boot ROM `BIS #20` after the CPU tests); bit 3 FAULT (boot ROM error display `BIC #17`/`BIS #10`; the executive's clock-tick routine at EXEC 15412-15756 sets it while the byte at 7762, its fault-code buffer, is non-zero, and shows the stored code on all five lamps when the Fault switch <11> is pressed); bits <2:0> are a copy of the lamp image byte 142116 that the executive makes when it changes, where CIMGR sets bit 2 (ONLINE, `BISB #4,@#142116` next to `BIS #4,@#170042`); bits 1 and 0 are the two blank lamps.
- **Tests (hsc70 + vax780, VMS V5.5-2H on KS0):** before the boot all lamps off; after the HSC start-up `FAULT=on`, ONLINE off (one run) or on (a run in which the VAX had already started); with the VAX booted and running `FAULT=on ONLINE=on`.
- **Open question (not investigated further):** the FAULT lamp is on after every start-up of the simulated HSC70, so the executive holds a fault code, but no message appears on the HSC console. Reading the code failed: `SET PIO INIT` (the simulated Fault switch) after start-up changed nothing on the lamps, and EXAMINE of 7756-7777 (physical and -v) showed instructions from 7764 on, so the executive's own mapping was probably not the one in effect at the stop. Not checked whether the simulated Fault switch can work after the boot at all (`pio_wr` releases it at the next switch/display register write).
- **Changed by cimulligan patch 4 (2026-12-12):** `SHOW PIO LAMPS` also shows the STATE LED (Pio CSR <3>) and names the unmarked lamps UNMARKED1 (bit 1) and UNMARKED2 (bit 0), as the HSC70 Service Manual (Figure 6-1: first and second unmarked lamp) does; they were BLANK1/BLANK0. The open question about the FAULT lamp is answered in case 196.

### 195 — FIXED — Bug: SET PIO INIT left the Fault switch pressed for the rest of the run
- **Where:** `HSC/hsc70_pio.c` (CI-Mulligan at 10287f2): `pio_reset` did `if (UNIT_INIT) SDR = SDR | SDR_SW3`; `pio_wr` (switch/display register) did `pio_unit.flags &= ~UNIT_INIT` and `SDR = (SDR & ~0377) | (data & 0377)`, so it kept <11>; `pio_rd` returned `SDR & 07777`. Nothing else assigns SDR.
- **Effect:** after one reset with `SET PIO INIT` the HSC software sees the Fault switch pressed until the simulator exits; `SET PIO NOINIT` does not release it. A held Fault switch means: the media reset at every later boot, and the executive's fault code display (which starts on the switch's release) can never run.
- **Fixed:** cimulligan patch 4 (`cimulligan_4_ocp_panel_v1.patch`, commit 91883a4 on branch `ocp-panel`): the switches are kept in the register `PIO OCPSW`, ORed into SDR reads; `SET PIO INIT` presses and holds the Fault switch until `SET PIO NOINIT` (or the front panel `hscpanel`) releases it; an SDR write no longer touches the switches. Not tested: the media reset at boot with SET PIO INIT (the switch is held at boot as before).
- **Found:** 2026-12-12, building the OCP switch registers for hscpanel; Ulli's request to build the panel.

### 196 — OPEN — Bug: the simulated HSC70 reports soft fault code 10 (P.ioj cache failure) at every boot
- **Where:** HSC70 simulator (CI-Mulligan): the HSC software's test of the J-11 instruction cache during subsystem initialisation fails; the exact cause in the simulated cache (`PDP11/pdp11_cpu.c` / `pdp11_cpumod.c`, the HSC70 CPU model; Kyle's notes mention CCR = 000014, forced miss) not investigated.
- **Seen (hscpanel, 2026-12-12, hsc70 at d2d769c + patch 4):** the FAULT lamp lights during start-up (SHOW PIO LAMPS: FAULT=on); holding the Fault switch lit all lamps (lamp test), releasing it showed the code on the five lamps: only the FAULT lamp (code bit 3) = octal 10; then the FAULT lamp went out. Seen after every boot, also after INIT from the panel. After the ONLINE switch and the key switch had been changed, FAULT came on again; a short press then showed no code that the 0.5 s samples caught (not analysed).
- **Meaning (HSC70 Service Manual, p. 4-6, Fault Codes 10, 11, 12 - soft errors):** "Fault Code 10 - P.ioj cache failure - results in disabling the cache and displaying this soft fault code for any failure detected in the J-11 instruction cache during HSC70 subsystem initialization while the HSC70 continues operation." Soft codes do not suspend operation; up to eight are buffered; once displayed they cannot be recalled.
- **Effect:** the HSC70 runs with its cache disabled (no difference in a simulator) and the FAULT lamp is lit after every start-up.
- **Possible fix:** make the simulated J-11 cache (CCR, hit/miss register, cache diagnostic modes) pass the HSC software's test, or find what the test expects.
- **Found:** 2026-12-12, testing hscpanel; the executive's lamp logic: EXEC 15412-15756 (lamp image 142116 to lamps <2:0>, FAULT lamp while the fault buffer at 7762 is non-zero, code display on the switch's release).

### 197 — FIXED — Bug: a master Remote Console's BOOT or RUN leaves the simulator unthrottled
- **Origin:** Open SIMH (87eb7d5: `scp.c` 9318-9319 setup-only return, 9360 `sim_throt_sched`); the same in CI-Mulligan (unchanged files). Our fork: not fixed yet. CI-Mulligan: fixed by cimulligan patch 5 (`cimulligan_5_throttle_remote_boot_v1.patch`, commit baa870d on branch `throttle-master`, on top of patch 4); the patch also applies to Open SIMH 87eb7d5 (`patch --dry-run`: hunk at 9315, offset 18).
- **Seen (2026-12-12/13):** hsc70 with `set throttle 350k` under the frontpanel API (hscpanel, and test programs): simulated time about 15 million per second (sampling on or off). Standalone the same configuration runs at about 355,000 (`SHOW CLOCKS` Execution Rate). The same setup by hand (`set remote -u telnet=4610`, `set remote master`, BOOT ROM over the remote console): `SHOW CLOCKS` Execution Rate about 14-15 million, `SHOW THROTTLE` "Throttle State: Waiting for Init - wait: 0" before and after the BOOT, and no `INT-CLOCK` THROT debug output at all.
- **Cause (traced):** the master loop's `run_cmd (RU_GO)` schedules the throttle once (state INIT, time 0). The remote console executes BOOT (and RUN) as `run_cmd` with `SIM_SW_HIDE` ("setup only", `sim_console.c` around 1737): `sim_run_boot_prep` cancels every queued event (`while (sim_clock_queue != QUEUE_LIST_END) sim_cancel (...)`), resets all devices, boots, and `run_cmd` returns at `if (sim_switches & SIM_SW_HIDE) return SCPE_OK;` - before `sim_throt_sched ()` and the `sim_flush_unit` activation further down. The console then turns the command into a CONTINUE of the run it paused (`sim_rem_con_poll`, around 1837: `sim_is_running = TRUE; sim_start_timer_services ();`), which does not schedule the throttle. Traced with temporary prints: `throt_sched` at time 0, the setup-only return with `flag=5` (BOOT) and `sim_is_running=0`, then no further throttle activity until `throt_cancel` at exit.
- **Fix (patch 5):** in the setup-only branch, for RU_RUN and RU_BOOT (the only ones that empty the queue), activate `sim_flush_unit` and call `sim_throt_sched ()` again. GO and CONTINUE are left alone (`sim_activate` on an active unit does nothing, but `sim_throt_sched` in the THROTTLE state would restart the calibration reference).
- **Tested:** under the API after BOOT ROM: 2.4 million per second in the first 10 s (calibration), then about 345,000 per second; hscpanel + vax780 booting VMS V5.5-2H from the HSC70: STDRV after 123 s, as before.
- **Effect elsewhere:** every simulator driven by a frontpanel program (e.g. PiDP-style panels) or a master remote console runs unthrottled after the console's BOOT or RUN; the periodic flush of buffered files is also missing after it.
- **Found:** 2026-12-13, Ulli's request to find out why the hsc70 ran at 15 million instructions per second under hscpanel.
- **Fixed (2026-12-20):** commit 34dca9f7, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): the same change as cimulligan patch 5 (tested there): a hidden RUN/BOOT queues the throttle and the flush timer again.

### 198 — FIXED — Bug: the HSC70 kept the circuit to a host that had gone away
- **Origin:** CI-Mulligan (10287f2, `HSC/hsc_kh.c`). Fixed by cimulligan patch 6 (`cimulligan_6_kci_path_poll_v2.patch`, commit 768c6c3 on branch `kci-poll`; v2 only corrects a comment, on top of patch 5; applies to 10287f2 alone as well).
- **Seen (2026-12-13, Ulli):** after the VAX node was shut down and its simh exited, the HSC70's ONLINE lamp stayed lit and `SHOW VIRT` went on listing "1 (VAXCI1) Path A Path B". Reproduced: more than 5 minutes after the VAX's exit the circuit was still open.
- **What the real HSC does (HSC70 Service Manual, error messages pp. 8-73/8-74):** the K.ci microcode polls: "the node sends out IDREQ (ID Request) packets to all nodes and receives successful IDRSP ID Response messages"; a hard error such as "Unrecoverable NORSP" takes a path from good to bad ("Node nn Path (A or B) has gone from good to bad"); with both paths bad: "VC closed with node nn due to request from K.ci". CERF's other circuit-closing reasons (START received, disconnect timeout, unexpected disconnect, spinlock timeout, disabled remote port, invalid SCS op code, credit request timeout, RTNDAT/CNF timeout) all need an event or an outstanding request; none closes the circuit to an idle host. CIMGR's poller only checks that the K.ci runs ("K.ci is hung").
- **The HSC software's side (V8.30 CIMGR 010146-011130, traced):** about every 100 s (34.4 million instructions at throttle 350k, measured with `SET KH DEBUG=LCMD`) it asks the K.ci for the VC flags of every node 15..0 (local command 1, mask 0), keeps bits 3 and 2 of the answer, and for a node whose circuit it holds open (node state 2 or 3) logs a change of bit 3 with path letter 'A' (0101) and of bit 2 with 'B' (0102) (CERF message 000144, "Path !AI has gone from good to bad"); with both clear it closes the circuit with reason 000470 (CERF: "VC closed ... due to request from K.ci"). It writes 014 into the flags when it opens a circuit and 0 when it closes one (mask 017).
- **Cause:** `kh_set_vc` answered with the firmware's own flags, so both paths were good forever. The CI layer (`DEC/dec_ci.c` `ci_link_fail`) closes its own link when the host's socket closes but tells the firmware only through an error on its next send, which an idle HSC never makes.
- **Fix (patch 6):** the port's announcer (A460: an ID request to every node about every 10 s, alternating path A and B) is now also the poller: it marks that path of every other node as under test; an ID received on a path makes it good (`kh_receive`); a path still under test at the next tick has gone bad (the rule of the built-in HSC's `ppd_timer`, `DEC/dec_ppd.c`). `kh_set_vc` answers with the firmware's flags minus the bad paths (bit 3 = path A, bit 2 = path B). Opening a circuit restarts its paths as good. `SET KH POLL` (default) / `SET KH NOPOLL` (every path stays good, the old behaviour), `SHOW KH POLL`, `SHOW KH PATHS`; path changes are traced with `SET KH DEBUG=CONN`.
- **Tested:** hsc70 (V8.30, throttle 350k) + vax780 booting VMS V5.5-2H with BOOT CI, twice: while the VAX ran, no path went bad; after the VAX's exit both paths went bad (path B, then path A 3.5 million instructions = one poll tick later) and the HSC software closed the circuit at its next sweep (VC flags 0 mask 017, ONLINE lamp off) 29 s and 33 s after the exit; the next BOOT CI opened it again (ONLINE lamp on, VMS reached STDRV). SHOW KH POLL, SHOW KH PATHS, SET KH NOPOLL/POLL and HELP KH SET checked on an idle hsc70.
- **Console messages (Ulli, 2026-12-13):** with the HSC's error level at FATAL (`SHOW ERROR` showed "Fatal Error") the HSC console showed no "VC closed" message; after `SET ERROR INFO` (SETSHO: "Specifies the maximum severity of message that will be printed on the console terminal"; add /PERM to keep it across reboots) it shows "VC closed with node nn due to request from K.ci". In my own test runs the level was not changed, so no message appeared there.
- **Note:** a VAX simulator stopped at the `sim>` prompt does not answer ID requests either, so after about two minutes there the HSC closes its circuit too; `SET KH NOPOLL` avoids that.
- **Found:** 2026-12-13, Ulli's observation after shutting down the VAX; the polling was added at his request.

### 199 — FIXED — Suspicious: register-sampling dither in `sim_console.c`
- **Origin:** Open SIMH (`sim_console.c`, present in CI-Mulligan 43ce4e9). Found 2026-12-14 while looking for the cause of case 200.
- **What:** the remote console's sampling setup (`sim_rem_collect_cmd_setup`, the COLLECT command a front panel sends through `sim_panel_set_sampling_parameters`; `sim_frontpanel.c` asks for 5 % dither by default) parses DITHER and checks its range, but never assigns it to `rem->smp_sample_dither_pct`; that field is only read. So the sampling interval is never dithered.
- **If it were stored:** `sim_rem_con_smp_collect_svc` computes `event_time = (((rand() % (2*pct)) - pct) * event_time) / 100`, the variation alone; with an interval of 20000 and 5 % that is -1000..+800 instructions instead of 19000..21000.
- **Also:** the setup schedules the first sample with `event_time = rem->smp_sample_interval` read before the new interval is set (0 at the first setup).
- **Effect today:** none known (dither never applies). Not the cause of case 200.
- **Fixed (2026-12-20):** commit 34dca9f7, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): the DITHER percentage is stored and dithers the interval around its value.

### 200 — OPEN — Bug: the HSC70 stops serving two VAXen that boot concurrently
- **Origin:** CI-Mulligan (HSC70 simulator; exact place unknown). Seen first by Ulli on 2026-12-14 with 43ce4e9 + cimulligan patches 3-6.
- **Seen:** HSC70 (node 15) booted and idle under hscpanel; VAXCI1 (node 1) and VAXCI3 (node 3), VAX-11/780s with VMS V5.5-2H4 on one disk, started at about the same time. Both finish or nearly finish their start-up, then stop answering (VMS idle loop, PC 80299CDF / 80296ADF). Later the HSC closes their circuits "due to invalid SCS op code" about every 4 min 40 s, alternating (case 201).
- **Panel sampling:** on Ulli's machine it happened every time with hscpanel, never with hsc70 run directly or with `hscpanel -s 0,0` (lamp sampling off). Here (2 cores): 11 runs; it failed with hscpanel (sampling every 20000 instructions) 1 of 3 times and with a windowless copy of the panel sampling every 500 instructions 1 of 3 times; never without sampling. SIMH's sampling only adds an event that reads PIO SDR and PCSR, so it shifts timing rather than being the fault: a timing race in the HSC simulation.
- **Tracing hides it:** CI debug on the HSC from the start, the HSC's console-log lanes (SET CPU NOQUIET), and CI debug on both VAXen each made it disappear.
- **From the VAX traces of the failing run** (debug switched on once the hang had started): the HSC stopped answering both VAXen right after the cluster formed; about every 4 min each VAX's VMS then sends the HSC a port reset (RST, flags 0x81) and a port start (STRT); case 201 follows.
- **Likely related:** Kyle's open note in 43ce4e9 about an unexplained stall under VMS load ("the 13:09 stall is unfilmed").
- **Workaround:** `hscpanel -s 0,0`.
- **Material:** write-up and traces in the zip for Kyle (2026-12-15), `HSC70_concurrent_boot_stall.md`.

### 201 — OPEN — Bug: the K.ci passes a host's port reset and port start to the HSC software
- **Origin:** CI-Mulligan (`HSC/hsc_kh.c` `kh_receive`: only CNF, RETDAT and IDREQ are handled by the port; everything else goes to `kh_receive_int`, i.e. to the HSC software).
- **What happens:** VMS sends RST (flags 0x81) and STRT to an HSC that stopped answering (case 200). The HSC software receives them as messages, finds no valid SCS op code and closes that host's circuit: "VC closed with node n. (...) due to invalid SCS op code" (CERF message), then reopens it after the next START.
- **What a real HSC does:** "The HOST INIT signal initializes the P.ioc/P.ioj causing it to reboot. A host sending a reset causes the K.pli to generate the HOST INIT signal." (HSC50/70 Hardware Technical Manual EK-HS571-TM-001, section 2.3.9, p. 2-23). So a host's reset reboots the HSC.
- **Fix (not done):** on a received RST the K.ci should reboot the HSC (as an INIT), not deliver it; STRT handling to be decided from the same source. The VAX side's CI780 model (`VAX/vax_ci.c`) decides RST/STRT by port state.
- **Found:** 2026-12-14 in the VAX traces of case 200.

### 202 — OPEN — Suspicious: cache-clear packet after HOSTSHUT not received
- **Origin:** CI-Mulligan (`VAX/vax_ci.c`, `DEC/dec_ci.c`).
- **Seen:** in both REMOVE_NODE trace runs (2026-12-13, `REMOVE_NODE_quorum_trace.md`), after VAXCI3's HOSTSHUT VAXCI1's VMS closed its circuit to node 3 and sent a cache-clear packet (PPD message type with the cache-clear bit) to node 3. The CI layer sent it by multicast (only SCS messages and datagrams are refused on a closed circuit). VAXCI3, which had closed its circuit to node 1, neither received nor logged it, while it logged VAXCI1's START 1.4 s later.
- **Open:** whether a real CI780 discards such a packet on a closed circuit. No effect on the case traced (it came after VAXCI3 had left).

### 203 — OPEN — Finding: "%SYSBOOT-F-Unexpected Machine Check" at BOOT CI under host CPU load
- **Seen once** (2026-12-14): Ulli's configuration, hscpanel, both VAXen started together, with one of the 2 host CPUs kept busy by `yes > /dev/null`; VAXCI3 stopped during its boot with "%SYSBOOT-F-Unexpected Machine Check" and HALT. Not analysed, not repeated.

### 204 — OPEN — Finding: the HSC writes a host's node name in lowercase
- **Seen:** "VC closed with node 1. (vaxci1  ) due to START received" (Ulli, 2026-12-13; reproduced in the REMOVE_NODE traces), and in case 200/201 "VC closed with node 3. (vaxci3  ) due to invalid SCS op code".
- **What the HSC software does:** CIMGR's poller (V8.30, 010570-010612) sets bit 040 in the 8 bytes of the stored node name when its sweep finds a change in the path state of an open circuit, then logs "Path A/B has gone from good to bad" for each changed path bit.
- **Open:** in the REMOVE_NODE case no path message was logged before the lowercase name appeared, and the K.ci command trace showed only queries from the sweeps; which change the poller saw is not found.

### 205 — OPEN — Finding (not SIMH): REMOVE_NODE did not lower the quorum on VMS V5.5-2H4
- **Seen:** Ulli, 2026-12-13: two VAXen (VAXCI1 VOTES 1 EXPECTED_VOTES 1, VAXCI3 VOTES 1 EXPECTED_VOTES 2, no quorum disk), VAXCI3 shut down with REMOVE_NODE; VAXCI1: "Lost connection" + "Timed-out lost connection" at once, VAXCI3 removed, 4 s later "Quorum lost, blocking activity".
- **Traced** (`REMOVE_NODE_quorum_trace.md`): reproduced twice with Ulli's disk and configurations. VAXCI3 proposed the quorum modification and VAXCI1 completed that state transition; VAXCI1's CLUSTER_QUORUM stayed 2 before and after. All 367 / 393 packets VAXCI3 sent to VAXCI1 arrived byte-identical and in order (HOSTSHUT included). So VMS V5.5-2H4 itself kept the quorum; an HPE forum member recalls REMOVE_NODE working only from VMS V6.2.
- **Workaround:** SET CLUSTER/EXPECTED_VOTES=1 on the remaining node before the shutdown; afterwards IPC on the 780 (`DEPOSIT SISR 1000`, `CONT`, `IPC> Q`, Ctrl-Z); or a quorum disk.

### 206 — FIXED — Bug: tools/rx50/f11dir.py listed garbage, stopped on BL-FH67K, could not read system disks
- **Where:** `tools/rx50/f11dir.py` v2 (ours, written for the VAX 8200 floppies, 2026-12-02).
- **Seen (2026-12-17):** on Ulli's VAX 8800 console floppies: entries such as `61M61M61M.61M;58853` (BL-FH41K) and dozens of `QVFQVFQVF.QVF;28086` (BL-FI48H) with impossible block numbers; on BL-FH67K a stop with `struct.error` (identification area offset read from such a header); on the VMS system disks (raw copies of VMS047_1.R81 and VMS055.R82) an IndexError.
- **Cause:** (1) a header was taken as a file when its first byte and file number were not 0; unused headers keep old data, so they need the checksum (word 255 = sum of words 0-254) and the file number check; (2) the image was cut at 409600 bytes; (3) the headers were looked for at VBN 3 + bitmap size; the home block's index bitmap VBN (H2$W_IBMAPVBN) is 4 times the cluster size + 1, so on a disk with cluster size 3 every header was missed; (4) the segment number was not checked, so extension headers would have been listed as files.
- **Fixed (f11dir.py v3):** headers checked by checksum and file number, header VBN from the home block, extension headers followed (ODS-2), the whole image read, a name filter (`f11dir.py IMAGE OUTDIR|- PATTERN`); a SIMH VHD file is refused with a pointer to the new `tools/vhd2raw.py`. Checked: all eight VAX 8800 floppies list without garbage (BL-FH43H: 121 files, the model directories [8500]-[8800] hold copies of the same names), BL-FH67K lists all 24 files; VMS047_1 (690 files) and VMS055 (1234 files) list and extract (e.g. SYSLOA8NN.EXE). Not re-run: Ulli's VAX 8200 floppies (not in this workspace).

### 207 — FIXED — Bug: cmake/generate.py stops with KeyError 'linc'
- **Where:** `cmake/generate.py` line 179, `cmake/simgen/packaging.py` (fork, branch ka820-toy / vax8800, 2026-12-17).
- **Seen (2026-12-17):** `cd cmake; python3 generate.py` (run to add the new `vax8800` to `VAX/CMakeLists.txt`) ends with `KeyError: 'linc'` at `SPKG.package_info[sim].encountered()`; nothing is written.
- **Cause:** the makefiles name simulators for which `packaging.py` has no `package_info` entry (at least `linc`; the loop stops at the first one).
- **Effect:** the generated CMake files cannot be brought in step with the makefile by the generator; new simulators must be added to them by hand (the VAX 8800 gets its CMake entry with phase 4, when it joins the makefile's `ALL` list).
- **Fix proposal:** add the missing `package_info` entries (family of each new simulator) to `cmake/simgen/packaging.py`, then regenerate and compare.
- **Fixed (2026-12-20):** commit 6292ae14, patch 41 (opensimh_41_known_issues_v1.patch, branch issues): `package_info["linc"]` (default_family) added; no other entry was missing. The regenerated files differ from the checked-in ones in VAX and PDP11 only by order; PDP8 gains pdp8_dpy.c with FEATURE_VIDEO/FEATURE_DISPLAY, as the makefile's PDP8 list names it (a new finding); linc gains FEATURE_VIDEO. CMake configure and the builds of pdp8, linc, pdp11 and vax8800 succeed.

### 208 — FIXED — Bug: VAX 8800 secondary CPU started at the wrong address
- **Where:** `VAX/vax8800_sysdev.c`, `cpu_boot_other` (fork, branch `vax8800`, phase 6 commit 4d03684).
- **Seen (2026-12-18):** VMS V4.7 on `MODEL=8800` with the multiprocessing key VMSMPN044 installed (workspace copy of Ulli's disk): `START/CPU` ended in the fatal bug check "HALT, Halt instruction restart", printed by the secondary CPU.
- **Cause:** the simulator's version of SECBOO.COM set the secondary's PC to the RPB's restart address (RPB+4), the restart routine of the primary. V4.7's restart routine reads the halt code in AP, finds 6 (the console's "secondary boot", in V4.7's restart table a HALT instruction) and bug-checks. SECBOO.COM says "VMS entry at RPB+100": VMS keeps the attached processor's entry there (RPB$L_WAIT, NetBSD `rpb.h`: "Bugcheck loop code for attached processor"), a `JMP @RPB+FC`, where RPB+FC holds the SMP boot page's physical address. V4.7 and V5.5 both keep that JMP at RPB+100 (checked in memory after START/CPU); V5.5's restart routine copes with AP 6, which is why phase 6 passed with V5.5.
- **Fix:** PC = RPB+100 (SP = RPB+200 and AP = 6 as before). V4.7: attached processor IDLE after START/CPU, EXECUTE with two DCL loops (each ~10 s CPU in 10 s), STOP/CPU, START/CPU, SHUTDOWN stops it. V5.5 SMP passes again.

### 209 — FIXED — Bug: VAX 8800 CS unit sizes after DETACH, "0MB" for CS2
- **Where:** `VAX/vax8800_stddev.c`, CS device (console block storage CSA1-CSA3; fork, branch `vax8800`, phase 5).
- **Seen (2026-12-18):** Ulli asked what `SHOW CS2` with "0MB" is. Checking it: `ATTACH CS0` a 1000-block file, `DETACH CS0`: SHOW CS still said 512KB for CS0; the same for CS2 (10MB after DETACH).
- **Cause:** `cs_attach` sets the unit's capacity from the file (CS2 always, CS0/CS1 only upwards), and there was no detach routine to put it back. CS2 has no size of its own (capacity 0), which SCP shows for a fixed-size unit as "0MB".
- **Fix:** `cs_detach` restores 800 blocks (CS0, CS1) or 0 (CS2); the units are no longer UNIT_FIX, a SIZE display (SHOW CSn SIZE, also in SHOW CS) shows the size or, for CS2 without a file, "size of the attached file". HELP CS and HELP CS ATTACH explain the sizes. Tested: SHOW before/after ATTACH and DETACH; VMS V4.7 mounts and lists CSA1 and CSA3; BOOT CS2 reads CSA3's home block and index file.

### 210 — FIXED — Bug: SHOW BI NODES without a line end at the end
- **Where:** `VAX/vax_bi.c`, `bi_show_nodes` (from `vax820_bi.c`, the VAX 8200 VAXBI configuration work; shared with the VAX 8800 since patch 39).
- **Seen (2026-12-18):** while testing the second VAXBI: `SHOW NBI NODES` followed by another command printed "configuration rules: met/tmp/b.ini-12> ..." on one line; the same on the VAX 8200 (`SHOW BI NODES`).
- **Fix:** a line end after "configuration rules: met" (with or without "(realism mode)"); the "rule broken" lines already had one (sim_messagef).

### 211 — FIXED — Bug: RX02 Set Media Density to double density overflowed the unit buffer
- **Where:** `PDP11/pdp11_ry.c`, Set Media Density (found with case 46).
- **Problem:** attach_unit allocates the buffer for the image's density at ATTACH; Set Media Density from single to double density then read and wrote the double-density size in the single-density buffer.
- **Fix (2026-12-20):** `ry_sden_buffer()` gives filebuf and filebuf2 the size of the new density; commit 419747f1, patch 41. Checked: a single-density file set to double density grows to 512512 bytes.

### 212 — FIXED — Bug: TU58 transfer past the end of the tape overflowed the unit buffer
- **Where:** `PDP11/pdp11_td.c`, Read and Write (found with cases 58 and 59).
- **Problem:** a transfer that reached the end of the tape went on beyond the buffer.
- **Fix (2026-12-20):** it ends with partial operation (end of medium, status 376); commit 91d59151, patch 41.

### 213 — FIXED — Bug: the DEBNA writes no adapter parameters into the PQB
- **Where:** `VAX/vax_debna.c` (ours), port initialization (INIT/ENABLE).
- **Seen:** ULTRIX V2.0-1 on the vax8800 (MODEL=8800, DEBNA `ET` enabled at its default VAXBI 0 node 7) prints at boot, after `aie0 at vaxbi0 node 7` and `bvpni0 at aie0`: `Warning aie revision level 0 out of date (MUST be 100 or greater)`. Reproduced 2026-12-21 on a workspace copy of Ulli's ULT020_VHD_GENERIC.R82; the same message is in a boot log on that disk.
- **Traced:** the ULTRIX driver (`vaxbi/aie.c`, shipped as `aie.o`) takes bits <31:16> of the longword at PQB+11C (`EXTZV #10,#10,11C(R0)` at 800422A5, R0 = the PQB's virtual address, 80AE0E00 in the run) and warns when it is below 100 (hex). ULTRIX's `vaxbi/bvp_ni.h` (on the disk) gives the PQB layout: 5 queue heads (0x00-0x27), then the NI part: vector/level 0x28, free queues 0x2C, FQB 0x30, BVP level 0xD0, PQB 0xD4, BDT 0xD8/0xDC, SPT 0xE0/0xE4, GPT 0xE8/0xEC, `func_mask` 0xF0, reserved 0xF4-0x10B, **`ad_max_dg` 0x10C (word), `ad_max_msg` 0x10E (word), `ad_sw_type` 0x110, `ad_sw_vers` 0x114, `ad_hw_type` 0x118, `ad_hw_vers[3]` 0x11C-0x127**, `qe_logout[54]` 0x128. The `ad_` fields are written by the adapter; the simulator writes none of them, so the version reads 0. NetBSD's `if_nireg.h` leaves these offsets unnamed; VMS V4.7/V5.5 show no use of them (their `HW_VERS`/`SW_VERS` strings belong to the SCS system block).
- **2026-12-21, documents from Ulli checked:** the DEBNA/DEBNK Installation Guide (EK-DEBNX-IN-001, Aug 87: device register B.1, port registers B.3, PUDR B.4) does not describe the PQB or the adapter fields; its device register gives <31:24> module type (2 = T1034), <23:16> revision level (hex 0-FF), <15:0> 410F. The revision matrices (K-RM-DEBNA-M-0 rev E, Aug 1991; K-RM-DEBNA-Mini rev A, Mar 1991) list the T1034 microcode releases 2.34, 2.43 (ECO MK004, rev E, the DEC-O-LOG FCO for the queue-corruption machine checks), 2.47, 2.48, 2.50, 2.56 and the TK50 code versions 42-49, but not how the microcode or hardware version is encoded in the PQB.
- **Open:** the values a real DEBNA writes (sizes, types, versions) and their encoding are in no document at hand.
- **Fixed (2026-12-21, Ulli's decision):** `SET ET HWVERSION=h` (hex 0-FFFF, default 0; register HWVERS, kept by SAVE/RESTORE): at INIT the port writes h << 16 into PQB+11C; with 0 nothing is written (as before). New `bi_mem_wl` in `vax_bi_dma.c`. HELP ET explains it. Commit 53571f5a, patch 41 v2, also on `integration` (2b166531). Tests (vax8800): ULTRIX V2.0 warns with the default ("level 0") and with FF ("level ff"), not with 100; VMS V5.5 boots and shuts down with the DEBNA at 0 and at 100; VMS V4.7 with 100: INIT, ENABLE and queue instructions as usual when STARTNET starts the line (DECnet itself stops at the disk's NOLICENSE, as on 2026-12-18); SET/SHOW/EXAMINE/SAVE/RESTORE and wrong values checked. The other adapter fields (sizes, types, versions at PQB+10C-118, 120-127) stay unwritten. Whether ULTRIX uses `ad_max_dg`/`ad_max_msg` for its Ethernet traffic is not checked yet (ULTRIX Ethernet over the DEBNA not tested).
### 214 — FIXED — Minor: wrong comments in the SSC timer bitfield table
- **Where:** `VAX/vax_sysdev.c` (MicroVAX 3900), `tmr_csr_bits`: the BITFIELD table used for SSC timer debug output (`SET SYSD DEBUG=REGR;REGW`) and for EXAMINE of TCSR0/TCSR1.
- **Seen:** the entries for bit 7 (DON, done) and bit 31 (ERR, error) both carried the comment "Xmit Ready", copied from a console table. The names DON/ERR and the bit positions are right, so the output was never wrong; only the source comments were.
- **Fixed:** 2026-12-21, when the table moved to `VAX/vax_ssc.c` (shared SSC, `docs/VAX6000_plan.md` phase 1): comments "done" and "error".

### 215 — OPEN — Suspicious: SCP IF with conditions joined outside one pair of parentheses
- **Where:** `scp.c`, the IF command's expression parsing (Open SIMH).
- **Seen (2026-12-21):** while writing the VAX 6000 phase 2 tests (`tests/vax6000_phase2`): `if (PC != 0x418) || (R1 != 1) echof "FAILED"` printed "Unknown command" for the text "|| (R1 != 1) echof ..." when the first comparison was true, and passed silently when it was false: the expression ends with the first closing parenthesis, the rest is taken as the command.
- **Effect:** a test written that way checks only its first condition and reports PASSED although later conditions fail. `if ((a) || (b)) command` works as intended (checked: a wrong expectation in a later condition gives FAILED).
- **Checked:** no test script in the fork or the notes branch uses the bad form (grep for `if (...) ||` on 2026-12-21); the phase 2 tests were corrected before their first commit.
- **Proposal:** SCP could report an error when the expression is followed by an operator (`||`, `&&`, `==`...) instead of running it as a command.

### 216 — OPEN — Suspicious: the common VAX code needs the Unibus/Qbus library
- **Where:** `VAX/vax_cpu.c`, `cpu_reset` (calls `auto_config (NULL, 0)` at the first reset), and `VAX/vax_stddev.c` (the TTI, TTO and CLK devices' VECTOR display uses `show_vec`); both routines are in `PDP11/pdp11_io_lib.c` (Open SIMH).
- **Seen (2026-12-21):** the first VAX 6000 build (phase 2) has no Unibus or Qbus devices and so does not link `pdp11_io_lib.c`, whose other routines need a Unibus adapter's tables (`int_vec`, `int_ack`, `iodispR/W`, `iodibp`); the link failed on these names.
- **Now:** `VAX/vax6000_ka.c` supplies `auto_config` (does nothing), `show_vec` and `show_mapped_addr` until the VAX 6000's VAXBI/Unibus devices bring `pdp11_io_lib.c` (phases 3 and 6); they will then be taken out.
- **Proposal:** `cpu_reset` could call auto_config only where a bus library is linked (a model flag), so that a model without one needs no stubs.

### 216 — update (2026-12-22)
- VAX 6000 phase 3 links `pdp11_io_lib.c` (with the DWBUA's Unibus devices); the stubs in `VAX/vax6000_ka.c` are gone (commit b40e6d4). The general point (a VAX model without a bus library needs stubs) stays open.

### 217 — OPEN — Suspicious: SCP IF with a register array element runs the ELSE line
- **Where:** `scp.c`, the IF command's expression evaluation (Open SIMH).
- **Seen (2026-12-22):** in a VAX 6000 phase 3 test, `if (XBI.BER[0] != 0x00020000) echof "FAILED"` followed by `else echof "PASSED"`: SCP prints `%SIM-ERROR: Invalid Expression Element` (the `[0]` is not accepted in an expression), skips the IF line and then runs the ELSE line. Reproduced with `==` and `!=`: both print the ELSE text.
- **Effect:** a check on a register array element reports PASSED whatever the value. An error in the condition should not let the ELSE branch run.
- **Workaround in our tests:** the value is read by the simulated CPU into a general register (R0-R11), which IF can test (`tests/vax6000_phase3`).
- **Proposal:** SCP could accept `REG[n]` in expressions, and an IF whose condition has an error should skip its ELSE too.

### 218 — FIXED — Minor: SHOW XMI CONFIG showed the table of the last reset
- **Where:** `VAX/vax_xmi.c` (ours), `xmi_show_config`.
- **Seen (2026-12-22):** after `SET KDB BI=1` the DWMBA of VAXBI 1 (XMI node E) was missing from SHOW XMI CONFIG until the next reset, although SHOW XBI NODES already showed VAXBI 1.
- **Fixed:** SHOW XMI CONFIG calls `build_dib_tab` first (commit a64beee, patch 42 v3).

### 219 — OPEN — Minor: VMS V5.5 disables the VAX 6000's second-level cache at every boot
- **Where:** `VAX/vax6000_ka.c` (ours: machine check frame, XBER/CSR1 contents), as VMS V5.5's SYSLOA9CC sees them.
- **Seen (2026-12-22, phase 4):** every boot prints `Secondary cache disabled for XCP @ XMI node 21880000` after the SYSLOA banner.
- **Traced:** SYSLOA9CC probes the XMI node spaces (nodes 0-F) and the VAXBI node spaces with machine check protection (mask 5). Each probe of an empty node ends in a machine check (CNAK for XMI, read error response for VAXBI, as the manual says). VMS's handler asks EXE$MCHK_TEST with class 8000 0003; for our frames the answer is "not protected", the handler goes through its error path, which pushes 1 and stores it in its cache error byte (image offset 6BDC, bit 0); when the cache is evaluated later (offset 6633), that bit disables the second-level cache with this message. The probes themselves are then completed by VMS (the boot goes on). Before the fix of the CCA revision (2) the message was "CCA flags indicate secondary cache should not be enabled"; that one is gone.
- **Open:** what in a real KA62A's machine check frame (state 1/2, MSER, XBER) or in the protection test makes the probe count as protected. Not traced further: the simulator has no cache, so the effect is only the message.

### 220 — FIXED — Major: VAX 6220-6240: CPUSPINWAIT bug checks (VMS spin wait counts overflowed)
- **Where:** `VAX/vax_ssc.c` (`ssc_tmr_tir_rd`), as VMS V5.5 on the `vax6000` uses it; fixed with the model hook `SSC_MAX_IPUS` (`VAX/vax6000_defs.h`: 25).
- **Seen (2026-12-22, phase 5):** VAX 6240 boots of VMS V5.5 ended in `CPUSPINWAIT, CPU spinwait timer expired` (crash CPU the primary or a secondary) about as the secondaries joined, in roughly 2 of 3 runs; the rate changed with the host's speed (fewer failures with a breakpoint set, which slows the simulator).
- **Traced:** the waiting CPUs were in VMS's spinlock wait loop (loaded image, 8032D370 in this boot): its loop count is the spinlock's wait time (the lock's offset 48, here 3 000 000 x 10 us) x the CPU's UBDELAY x TENUSEC (per-CPU database offsets 274/270, copied to EXE$GL_UBDELAY/EXE$GL_TENUSEC). SYSLOA9CC calibrates these with SSC timer 0 (20000 loop passes, the TIR read gives the microseconds). On a host running about 70 instructions per microsecond UBDELAY came out at B0-C5 hex: 3 000 000 x 4 x 180 = 2 160 000 000, past 2^31, so the count was negative, SOBGTR fell through, and when the lock's owner had not changed the timeout routine (8032C6CF, SMP$CONTROLP_CPUS, then BUG_CHECK) ran on the first pass. Runs with UBDELAY up to 9D passed. With SYSGEN TIME_CONTROL 4 (no spin wait checks) six of six boots passed in 29 s each: no lock was really held long.
- **Fix (2026-12-22):** with `SSC_MAX_IPUS` defined, a TIR read of a running timer reports at least (instructions since the timer was scheduled) / SSC_MAX_IPUS microseconds (never past the overflow). The interrupt time is unchanged. On the vax6000 UBDELAY is now 4C and TENUSEC 4 (product with 30 s: 912 000 000). Ten of ten 6240 boots passed, also with other simulators running beside them. The MicroVAX 3900 (same SSC code) does not define the hook and is unchanged.
- **Remark:** a real KA62A runs about 3 instructions per microsecond; any VMS SMP simulator on a fast host meets this product. VMS's own SYSGEN TIME_CONTROL 4 would also hide it, but no longer needed.

### 221 — DONE (no SIMH change) — Finding: SYSGEN SHOW/ADAPTER lists "Unknown0" (a VMS V5.5 SYSGEN bug)
- **Where:** VMS V5.5 `SYS$SYSTEM:SYSGEN.EXE`, the routine that builds the SHOW/ADAPTER table (image address 16F39 ff.; workspace disassembly, facts only).
- **Seen (2026-12-22, phase 6):** `0010   16   Unknown0` after the XMI lines on every vax6000 boot, with one, three or no DWMBA (also on an XMI-only system with a KDM70 only). Also: every VAXBI nexus is shown one too high (DWMBA/B at D2, UB0 at D3, KDB50 at D5, while VMS's ADPs and EXE$GL_CONFREGL have D1, D2, D4).
- **Traced (2026-12-23, Ulli: "Please fix known issue 221"):** SYSGEN copies EXE$GL_XMI_NEXUS_ARRAY (EXE$GL_NUM_XMI_NEXUS = 16 entries, set as a constant by SYSLOA9CC; the simulator's array was checked with SDA: CPU 8001 at 1, MS62A 4001 at 9 and A, KDM70 0C22 at B, DWMBA/A 2001 at D, the rest -1) and EXE$GL_CONFREGL into its own buffers, then builds one table over both with the same loop. The loop's end test is inclusive (AOBLEQ R1,R0 at image address 17043): the XMI pass takes entries 0-16, and entry 16 is past the copied array, a zero longword of SYSGEN's own buffer. Type 0 is not in its name table, so it becomes "Unknown" with number 0; the printer gives index 16 the nexus 16 (0010). The CONFREGL pass then starts at index 17, and the printer's nexus (index - 16) is one too high for every VAXBI node. The VMS ADP list (SDA) is right: KDM70 TR B0, the DWMBA's ADP TR D1, the DWBUA's UBA ADP TR D2.
- **So:** a VMS V5.5 SYSGEN bug that a real VAX 6000 with VMS V5.5 shows the same way; nothing in the simulator feeds it, and nothing the simulator could change would remove it. VMS runs normally.
- **Patch (tested, for Ulli's own copy of VMS; not part of the fork):** in SYSGEN.EXE, the byte at image address 17043 (opcode F3, AOBLEQ) becomes F2 (AOBLSS). On a workspace copy of the V5.5 disk: SHOW/ADAPTER on a 6210 then shows no "Unknown0" and the VAXBI nexus numbers VMS uses (DWMBA/B D1, UB0 D2); on a MicroVAX 3900 the output is the same as before (UB0 at 0000). Made with the VMS PATCH utility or by changing that byte of the file; keep the original SYSGEN.EXE.

### 222 — OPEN — Limitation: no BOOT from RK06/07 or RL01/02 behind the DWBUA
- **Where:** `VAX/vax6000_con.c` (boot table), SIMH's built-in VMB.
- **Tried (2026-12-22, phase 6):** boot table entries HK (VMB device code 1) and RL (2) with the Unibus CSR in R2 as for the UDA50. An RK07 image: VMB's HK driver writes DCLR to HKCS1 without the RK07 drive type bit, the RK611 reports a drive type error, VMB halts at 1801. An RK06 image: VMB loops at E82 (`MOVW #8000,(R7)`) until the run limit. Taken out again; HELP CPU and BOOT name only KDB and RQ.
- **Note:** VMS V5.5 does not fit on these disks anyway; the cases would matter for other software.

### 223 — OPEN — Limitation: no tape or network boot on the vax6000
- **Where:** `VAX/vax6000_con.c` (boot table).
- **Effect:** BOOT TB (KLESI-B tape), BOOT TQ (TK50 behind the DWBUA) and BOOT ET (DEBNA) are not offered: there is no bootable tape image to test with (decision D-8: only the V5.5 disk), and network boot needs a MOP load host (as case 69 for the 8200). VMS V5.5 configures the KLESI-B (MUB0), the TQK50 (MUA0) and the DEBNA (ETA0) once booted (phase 6 tests).

### 224 — OPEN — Limitation: KA64A registers modelled from VMS's use
- **Where:** `VAX/vax6000_ka.c` (`ka64_ipr_rd`, `ka64_ipr_wr`, `ka64_bus_err`, `ka64_mchk`, `ka64_eep_init`, the RSSC decode).
- **Facts used:** EK-624EA-MG-001 tables 4-9 (machine check frame), 4-11 (IPRs), 4-12, 4-13 (XMI and private-space registers), SHOW CONFIGURATION examples (KA64A 8082, revision 0007). From VMS V5.5 SYSLOA9RR (workspace disassembly, facts only): the private pages it maps (2000 0000, 2004 0000, 2014 0000, 2101 0000, 2008 0000), the node ID in RSSC + 40 <3:0>, EEPROM writes as longwords with data <7:0> and byte number <9:8> after SSCCNR <6:4> = 5, the EEPROM table header (checksum, area list, VMS area type 9, diagnostic area type A), and the machine check analysis for code 11 (PCSTS <11>, PCERR = XFADR <29:0>, XBER ES, TTO and CNAK, FCMD 1 or 2).
- **Not known, chosen:** the meaning of the other PCSTS bits (VMS writes 8, E and E8), RCSR, BCSTS/BCCTL and the other cache registers (kept as written), the RSSC interval counter (reads 0), the SID microcode revision (1), the console ROM's own EEPROM areas (not built).

### 225 — OPEN — Minor: VAX 6420-6460 secondaries join about ten seconds after the boot
- **Where:** `VAX/vax6000_con.c` (`con_poll`, once per clock tick) with VMS V5.5 SYSLOA9RR's secondary start.
- **Seen (2026-12-22):** after a 6440 boot, SHOW CPU lists CPUs 02-04 "in INIT state" for about ten seconds; STOP/CPU then answers CPUSTARTIP. They join and work normally afterwards.
- **Traced:** SYSLOA9RR copies the next console command (D/G E, then S) into a secondary's CCA buffer only when RXRDY of the previous one is clear, and when it is still set it checks again from a VMS timer (scheduled with a 30-second limit). The console takes a command at the next clock tick, so every command waits for VMS's next check. A real console also takes some microseconds, so the real 6400 waits too; how long is not known.
- **Seen again (2026-12-22, five and six CPUs):** on a 6460 (SYSLOA9RR) all five secondaries joined within the 30 s the test waits; after STOP/CPU 6 and START/CPU 6, CPU 06 was still missing from SHOW CPU 20 s later and joined only after that. On a 6350 (SYSLOA9CC) CPU 05 joined within 20 s of START/CPU, as before on the 6200/6300. The test `tests/vax6000_phase8/six.ini` waits 30 s and 20 s.
- **Seen on the XMI-2 models (2026-12-22):** on a 6560 (SYSLOA1202) and a 6660 (SYSLOA1302) all five secondaries join at the boot; a CPU restarted with START/CPU joined more than 20 s later (6560: during the following SHUTDOWN; 6660: within 90 s). `tests/vax6000_500_600/smp.ini` waits 90 s.
- **Seen with MP=PROCESSES (2026-12-23):** the same with each secondary in its own host process (6440, 6460, 6560); with six CPU processes on a host with two cores the secondaries joined later still (6460: after the second SHOW CPU of tests/vax6000_phase5/smp.ini).

### 226 — OPEN — Minor (Open SIMH): `make` ignores changed header files
- **Where:** `makefile`: each simulator's binary depends on its .c files only.
- **Seen (2026-12-22):** after `MT_MAX` and `SSCSIZE` were changed in `VAX/vax6000_defs.h`, `make vax6000` said "Nothing to be done"; the old binary went on failing. `touch` of a .c file, or `make` after a .c change, rebuilds. Not changed (upstream makefile design); the test procedure now touches a .c file after header changes.

### 227 — OPEN — Limitation: the FV64A vector processor is modelled synchronously
- **Where:** `VAX/vax_vector.c` (shared), `VAX/vax6000_ka.c` (SET CPU VECTOR), `docs/VAX6000_vector_design.md`.
- **What differs from the real FV64A:** DEC STD 032 lets a vector processor run asynchronously; the simulator completes each vector instruction inside the scalar instruction that issues it. So VPSR<BSY> is never set, SYNC/MSYNC/VSYNC and VMAC have nothing to wait for, arithmetic exceptions are reported on the very next vector instruction (the architecture allows later), memory management faults are always synchronous (the FV64A's method too), and a vector instruction takes one instruction time however long the vector. Not modelled: the hard error interrupt the FV64A posts for an illegal vector instruction (VCTL_ILL and VPSR<IVO> are set, the vector processor is disabled), the VIO fault parameter bit (vector references to I/O space are UNPREDICTABLE in the architecture), the vector data cache (its control registers are kept and returned), parity and hardware errors. MOD_REV (VECTL revision 2, module revision 2) and the LSX_CCSR load/store chip revision (2) are chosen values.
- **Tested (2026-12-22):** VMS V5.5 on 6410/1, 6420/2 and 6440/1: VECTOR capability, a MACRO-32 test of 19 vector instruction kinds against scalar results, divide by zero reported as %SYSTEM-F-VARITH, UETVECTOR DEVICE_TEST ONE-PASS without errors on one and two vector processors (`tests/vax6000_vector`). Not tried: VMS's vector instruction emulator VVIEF on a CPU without an FV64A.


### 228 — FIXED — Bug: SAVE crashed on the vax6000 (register arrays over whole rows)
- **Where:** `VAX/vax_vector.c` (registers VR, IND), `VAX/vax6000_xbi.c` (NEXREQ), `VAX/vax8800_nbi.c` (NREQ).
- **Seen (2026-12-22):** `tests/vax6000_phase2/save.ini` ended with a segmentation fault; restore.ini then said "I/O error" and "Can't restore memory: KA1". The previous commit (e3e4201, the FV64A) shows the same, the one before it did not.
- **Cause:** the register macros take the element size from `sizeof (*(loc))`. `BRDATAD (VR, vec_vr, ...)` with `t_uint64 vec_vr[VEC_NUM][16][64]` made one element a whole 16 x 64 block, so SAVE stepped 8 KB per element and left the data segment. IND (`vec_ind[VEC_NUM][0x400]`), NEXREQ and NREQ (`nexus_req[NEXUS_HLVL][BI_REQ_WORDS]`) had the same fault with smaller rows: they read, and RESTORE wrote, past their arrays.
- **Fixed:** the registers start at the first element (`vec_vr[0][0]`, `vec_ind[0]`, `nexus_req[0]`). SAVE/RESTORE of the vax6000 (phase 2 test, a 6610, a 6520 with two FV64As) and of the vax8800 checked.

### 229 — FIXED — Bug: RESTORE kept the old VAX 6000 layout
- **Where:** `VAX/vax6000_ka.c` (`ka_vm_post`).
- **Seen (2026-12-22):** a 6420 with VECTOR=2 saved, restored into a simulator still at its default 6210: SHOW KA CPUS gave CPU 1 at node 2 (should be 4), SHOW XMI CONFIG the 6210's nodes, ACCS<0> clear.
- **Cause:** the XMI nodes of the processors, the module names, the FV64As and the XMI node table are laid out at reset; RESTORE runs no reset.
- **Fixed:** after each command SCP calls the model's `sim_vm_post`; the vax6000 compares the configuration (model, CPUs, vectors, memory size) with the one it last laid out and lays it out again when it changed. The 6420/6520 and 6610 restores now give the right nodes.

### 230 — OPEN — Limitation: VAX 6500 and 6600 modelled from the manuals and VMS's use
- **Where:** `VAX/vax6000_ka.c` (KA65A, XMI-2 node registers), `VAX/vax6000_ka66.c` (KA66A), `VAX/vax6000_mem.c` (MS65A), `VAX/vax6000_xbi.c` (DWMBB), `VAX/vax6000_con.c` (BOOT).
- **Facts used:** EK-650EA-HR-001 tables 4-2 to 4-6, EK-660EA-TM-001 tables 2-8, 2-9, 2-14, 2-25, 2-26, 2-32, 2-33, figure 2-20, chapter 3 (MS65A), EK-600EA-TM-001 chapter 3 (DWMBB), the SHOW CONFIGURATION examples (KA65A 0006 8080, KA66A 0006 8087, MS65A 0084 4001, DWMBB/A 0001 2002, DWMBB/B 210F revision A); VMS V5.5 SYSBOOT, VMB, SYSLOA1202 and SYSLOA1302 (workspace disassembly, facts only): what their machine check analysis expects after a probe, the NEXMI RAM test, the EEPROM table header, the watch chip checks. Details: `docs/VAX6000_500_600_design.md`.
- **Not modelled:** caches and their errors, NDAL and XMI hardware errors, 32-bit physical addresses (PAMODE), DWMBB address translation, MS65A interleave, the KA66A UART as a second console path. Chosen values: KA65A microcode revision 3, MCAREV 1; KA66A microcode revision 6; the ICR rate. SAVE files hold CPU 0's registers only.

### 231 — OPEN — Limitation: the KDM70 modelled from VMS V5.5's use
- **Where:** `PDP11/pdp11_rq.c` (the KDM70 section, `RQ_KDM`), `VAX/vax6000_ka.c` (interrupts, node table), `VAX/vax6000_con.c` (BOOT KDMn), `docs/VAX6000_KDM70_design.md`.
- **Facts used:** EK-KDM70-UG-003 (configuration only), EK-6234A-UP-001 (SHOW ALL, boot primitive), DEC's firmware table (3.00 [1E11]); VMS V5.5: STARLET definitions (NDT$_KDM70 3106, AT$_KDM70 29, MSCP$K_CM_KDM70 27, BTD$K_KDM70 43), SYSLOA1202 (adapter initialization, SCB vectors 100 + 4n), PUDRIVER (IP +40, SA +44, the reset sequence with IP = 1 and NHALT or NRST, +48 with the primary CPU's mask and 2, step 1 without <15>, purge/poll test, mapped descriptors), VMB.EXE (node from R1<7:4>, its reset and step sequence).
- **Chosen (Claude, for review):** IDEST <19:16> as a one-hot level mask (2 = IPL 15); +10, +2C, +4C (read by PUDRIVER's error log) read 0; a non-zero IP write initializes the port (VMB and PUDRIVER write 1 with NHALT and then expect step 1), NHALT is kept but does nothing; NRST: self-test passes at once; XDEV 1E11 0C22; IDEST cleared at reset; interrupts after the DWMBAs, lowest node first.
- **Not checked:** the reversed module order (SI module in the lower slot), the 6000-400 slot rule; the SI module's slot must be the next one and free.
- **Tested (2026-12-22):** tests/vax6000_kdm70 (6210 boot, 6220 SMP full startup with two KDM70s and disk work, SAVE/RESTORE), 6510 and 6610 boots.

### 232 — FIXED — Limitation: no tapes on the KDM70
- **Where:** `PDP11/pdp11_rq.c` (`rq_tmscp_none`).
- **What:** the real KDM70 serves TA-series tapes on its STI ports through a TMSCP server on the same UQSSP port. The simulator's KDM70 runs SIMH's MSCP disk server only. VMS V5.5's PUDRIVER connects to the TMSCP server for model 27 (a fatal "invalid connection" port error followed before the stub); now SET CONTROLLER CHARACTERISTICS and ABORT succeed and every unit command ends with "unit offline", the end packets returning the command's own credit only. SYSGEN creates MUAn with no units. BTD$K_KDM70TAPE (44) is not in VMS V5.5's VMB either.
- **Possible:** a TMSCP server on the KDM70 from `pdp11_tq.c` (shared port, connection 1), if tapes on the KDM70 are wanted.
- **Fixed (2026-12-23, Ulli: "Please add the tape side to the KDM70"):** devices KDMT, KDMBT, KDMCT, KDMDT in `pdp11_tq.c`: a hosted TQ context per KDM70 whose commands come from the KDM70's port and whose responses go back through it (with the tape server's credits), mapped buffers, TA81 (default) or TA90, unit numbers 0-255 / 0-9999; realism mode port rules. Details in `docs/VAX6000_KDM70_design.md` section 7. Still not done: TA78/TA79/TA91, a second TA90 formatter (eight drives), BOOT from tape (not in VMS V5.5's VMB). Commit vax6000 c78e93f, patch 43 v11. Tested: tests/vax6000_kdm70 tape.ini, tape90.ini, tqtb.ini.

### 233 — FIXED — Bug: a plain SHOW XMI, SHOW XBI or SHOW KA showed nothing
- **Where:** `VAX/vax_xmi.c` (`xmi_show_config`, the XMI device's MTAB), `VAX/vax6000_xbi.c` (SHOW XBI), `VAX/vax6000_ka.c` (`ka_show_model`, `ka_show_timer`).
- **Found by:** Ulli, 2026-12-23: "SHOW XMI (without CONFIG) shows nothing - that is irritating".
- **Cause:** SCP's plain SHOW of a device lists only the MTAB entries that have a display name and are not NMO. The XMI device had only SHOW XMI CONFIG (NMO); the XBI and KA devices showed empty lines.
- **Fix:** an MTAB entry with the empty display name "" (shown by a plain SHOW, left out of HELP) on each: SHOW XMI prints "n nodes:" and the node lines, SHOW XBI the DWMBA lines, SHOW KA the model ("VAX 6210, 1 CPU (KA62A)", with the FV64As) and, per unit, the SSC timer it uses or why it is not used. HELP XMI names SHOW XMI and SHOW XMI CONFIG.
- **Commits:** ssc-shared eb2b6ee, vax6000 27d383e, integration acd8ab5; patches 42 v7 and 43 v10.
- **Tested:** the phase 2 tests (halt, intr, nodes, xmi_nxm, SAVE and RESTORE) and tests/vax6000_kdm70 boot.ini.

### 234 — FIXED — Bug: HELP KDM and HELP KDB listed RQ's controller types
- **Where:** `PDP11/pdp11_rq.c` (`rq_mod`, `rq_help`; the KDB50 and KDM70 devices).
- **Found by:** Ulli, 2026-12-23: HELP KDM listed SET KDM RQDX1, RQDX3, RQDX4, UDA50, UDA50A, KDA50, KRQ50, KRU50, KLESI, RUX50, "which is wrong".
- **Cause:** the KDB50 and KDM70 used RQ's SET/SHOW list; SET of another controller type is refused on them, but HELP listed it, also the non-SDI drive types (RX, RD, RC25, RF, CDROM), a NODE help naming both controllers, SET BI on the KDM70, and RQ's help text ("SET RQn ...", RC25, RX50).
- **Fix:** `rq_nat_mod_build` makes the lists `rq_kdb_mod` and `rq_kdm_mod` from `rq_mod` at the first reset: without the controller types, with SDI drive types only (RA60-RA92, ESE20-ESE58, RAUSER, RA8U), the device's NODE help, no BI on the KDM70.  `rq_help_nat`: HELP text for the native controllers after their introduction.  SET KDM0 RD54 now says "Non-existent parameter".
- **Commit:** vax6000 c78e93f (with the KDM70 tape side), patch 43 v11.

### 235 — OPEN — Limitation: the DEMNA modelled from the TM and VMS V5.5's use
- **Where:** `VAX/vax_demna.c`, `docs/VAX6000_DEMNA_design.md`.
- **Facts used:** EK-DEMNA-TM-001 (register map and fields, port states and qualifiers, ring release, the command list, PDB and ring outlines); VMS V5.5 EXDRIVER (PDB fields, 32-byte command and 16-byte receive entries, the command codes and buffers, the start-up sequence, error codes, the CRC in the receive length).
- **Chosen (Claude, for review):** XDEV revision 060A (VMS checks for more than 0604), XPUD FFFF 0000, default node E, commands 1 = SYSID and 3 = RCCNTR (inferred from their buffers), USTART flag 80 = all multicasts, counters returned as zero, a transmit with a zero source address gets the port's address, an interrupt after every batch of released entries.
- **Not modelled:** the maintenance commands (READ$xxx, EE$xxx: error 1), MOP, loopback and 802 TEST/XID answered by the port itself, the console monitor program, error interrupts, the 40-bit physical modes, BOOT through the DEMNA.
- **Tested (2026-12-23):** tests/vax6000_demna (LAT between a 6210 and a MicroVAX 3900 over UDP: service seen, SET HOST/LAT login, DIRECTORY over LAT).
- **More than one DEMNA (2026-12-23, Ulli: "Add all allowed DEMNAs, please!"):** EK-600EB-IN-002 table 3-3 allows up to 6 DEMNAs in a VAX 6000, EK-DEMNA-IN-001 XMI slots 1-4 and B-E. Devices EX, EXB, EXC, EXD, EXE, EXF (default nodes E, C, B, 4, 3, 2); SET dev NODE refuses other slots; two DEMNAs at one node are refused with both names. VMS names them EXA0, EXB0, ... in XMI node order, not by SIMH name. Commit vax6000 01fe0d2, patch 43 v13. Tested: tests/vax6000_demna six.ini (all six online under VMS V5.5, LAT links on two at once, a login from the MicroVAX 3900) and two.ini (EX and EXB; LAT over EXB).

### 236 — FIXED — Limitation: VAXBI 0's DWMBA could not be removed
- **Where:** `VAX/vax6000_xbi.c` (`xbi_bi_there`, `xbi_bi_devs`, `xbi_reset`, `xbi_build_tab`), `VAX/vax6000_ka.c` (`build_dib_tab`), `VAX/vax_bi.c` and `VAX/vax_bi.h` (`bi_host.bi_there`).
- **Found by:** Ulli, 2026-12-23: "How to disable the DWMBB in SIMH?"
- **Cause:** phase 3 made VAXBI 0 and its adapter at XMI node D always present (the shared `bi_present` treats VAXBI 0 so, as on the VAX 8200 and 8800); the XBI device had no DEV_DISABLE ("Command not allowed").
- **Fix (both proposals, Ulli):** (1) a VAXBI and its DWMBA/DWMBB are there only while a VAXBI device (KDB, UBA, DMB, ET, TB) is enabled on it, VAXBI 0 included; (2) SET XBI DISABLED removes all adapters, refused while VAXBI devices are enabled ("XBI: these VAXBI devices need a DWMBA, disable them first: KDB, UBA"); a VAXBI device enabled afterwards is refused at RESET and BOOT with a message naming it. The shared code gets an optional model hook `bi_host.bi_there`; the VAX 8200 and 8800 leave it out and behave as before.
- **Commits:** ssc-shared a8fc10e, vax6000 907a847, integration 5f42878; patches 42 v8 and 43 v13.
- **Tested (2026-12-23):** console checks (6210 and 6510: SHOW XBI "no DWMBA", SHOW XMI without node D, the refusals, KDB alone on VAXBI 1 gives only node E, SAVE/RESTORE); VMS V5.5 boots from the KDM70 with SET XBI DISABLED (no VAXBI adapter in SHOW/ADAPTER) to SHUTDOWN COMPLETE (tests/vax6000_kdm70/noxbi.ini); phase 2, 3 and 6 tests (xbi3: three DWMBAs under VMS) pass; SHOW BI NODES on the vax8200 and SHOW NBI NODES on the vax8800 unchanged.

### 237 — FIXED — Bug: MP=PROCESSES lost a console deposit across the end of a run
- **Where:** `VAX/vax_mp.c` (`mp_start_reg`, `mp_run_start`, `mp_run_end`).
- **Found by:** Claude, 2026-12-23, VAX 6440/6460/6560 with MP=PROCESSES: VMS V5.5 started the secondaries, none joined.
- **Cause:** the console deposits of a halted secondary (D/G) wait in the control block for its START; VMS on the 6400/6500 gives D/G and START to the secondaries' consoles about 700 million instructions apart, and a run ended in between (each expect action of a script ends a run). The next run start cleared the deposits; the secondaries started with SP 0 and machine checked at the first instruction after MAPEN, with the stack in nonexistent memory.
- **Fix:** at the end of a run the primary puts deposits and a start that a halted CPU process has not taken into that CPU's state. Commit mp-processes 7f067e9, integration 098b508; patch 44 v3.
- **Tested (2026-12-23):** VMS V5.5 SMP with MP=PROCESSES on 6440 (all join), 6460 and 6560 (all join, SHUTDOWN COMPLETE); 6220, 6240 and VAX 8840 unchanged.

### 238 — FIXED — Minor: debug time stamps of a CPU process
- **Where:** `VAX/vax_mp.c` (`mp_child_init`), SCP's `sim_gtime`.
- **Seen (2026-12-23):** with SET DEBUG and MP=PROCESSES the debug files of the CPU processes (`<file>-cpuN`) show DBG(-1000000) and the like: the CPU process starts with an empty event queue and its own instruction counter, so the time stamps are not the simulated time of the primary's file and cannot be used to line the files up.

- **Cause (2026-12-24):** a CPU process empties its copy of the event queue by unlinking it; SCP's count for an empty queue (`noqueue_time`, static in scp.c) still had the primary's old value, so the next time update jumped (and, before case 239, a CPU process counted no time at all).
- **Fix:** `mp_child_init` takes the time before and after emptying the queue and puts the difference into `sim_interval`, so the next update takes the jump back and the CPU process's time goes on from the primary's at the fork (no change to scp.c). Commit mp-processes a6177dc; patch 44 v6.
- **Tested (2026-12-24):** tests/vax_mp/dbgfiles.ini: CPU 1's first line DBG(1) (before: DBG(-1000000)); T2 exact on 6460, 8840, 8200; VMS V5.5 SMP 8840 and 6240 PROCESSES and VMS V4.7 8300 PROCESSES: SHUTDOWN COMPLETE.

### 239 — FIXED — Bug: MP=PROCESSES: no simulated time in a CPU process
- **Where:** `VAX/vax_cpu.c` (the instruction loop: `sim_interval` was counted only for CPU 0).
- **Found by:** Claude, 2026-12-24, VAX 8300 with VMS V4.7 multiprocessing (Ulli's VMSMPS044 kit): the attached processor stayed in INITIALIZE; it waited for TXCS DONE after its first console character, and its console output unit, active in its own event queue, never ran (gdb: `sim_interval` stuck at 100).
- **Consequence before the fix:** the timer units of every secondary in MP=PROCESSES (the 8800's TMR1, the 6000's SSC timers) never ran in its process: no interval timer interrupts on the secondaries. VMS V5.5 SMP still booted, joined and shut down; CPU time accounting and scheduling on the secondaries were wrong. Speed measurements with MP=PROCESSES made before this fix (VUP figures of 2026-12-23) need repeating.
- **Fix:** a CPU process counts its own instructions as simulated time. Commit mp-processes 8a9ca34; patch 44 v4.
- **Tested:** see case 240.

### 240 — FIXED — Bug: MP=PROCESSES: shared state copied with a rounded size
- **Where:** `VAX/vax_mp.c` (`mp_share`).
- **Found by:** Claude, 2026-12-24: after case 239 the 8300's attached processor got no clock interrupts; its ICCS (MTPR by the KA1) read 0 after the run, with MP=TURNS 41. A test program (MTPR #41,#ICCS on the KA1) reproduced it.
- **Cause:** the copy into and out of the shared pool used the size rounded up to 8 bytes; for a 4-byte variable the copy back also wrote the 4 bytes after it, an older value of whatever the compiler put there.
- **Fix:** the exact size is copied; only the pool offsets are rounded. Commit mp-processes 8a9ca34.
- **Tested (2026-12-24):** T2 exact on 8200, 8840, 6460; VMS V4.7 multiprocessing on the 8800 and 8300 in both modes (tests/vax_mp/v47); VMS V5.5 SMP 6240 and 6460 PROCESSES, 6240 TURNS, 8840 PROCESSES: SHUTDOWN COMPLETE, all CPUs joined.

### 241 — FIXED — Bug: SAVE/RESTORE of a multiprocessor guest lost the secondaries
- **Where:** `VAX/vax_cpu.c` (cpu_ctx, cpu_mp_run had no registers), `vax6000_ka.c` (only CPU 0's KA state had registers), `vax8800_sysdev.c`/`vax8800_stddev.c` (MCSTS/NICTRL/COR of CPUs 2-3, halt codes, the secondaries' console registers), `vax820_ka.c` (no BIIC, PCSR, RXCD, CADR, control store registers at all).
- **Found by:** Claude, 2026-12-24, test T7 of the MP design: VMS V5.5 SMP on a 6240, SAVE at a DCL prompt, RESTORE, SHUTDOWN: FATAL BUG CHECK CPUSANITY (CPUs 2-4 not participating), with SAVE and RESTORE both in MP=TURNS as well; after RESTORE `SHOW CPU MP` listed the secondaries as halted.
- **Fix:** hidden registers (REG_HRO) with every CPU's state: MPCTX, MPRUN in the CPU device; C_ registers of KA (vax6000), TMR1 and NMI (vax8800), KA0 (vax8200).  Not with SAVEDATA (case 242). Commit mp-processes bc8082a; patch 44 v7.
- **Tested (2026-12-24, tests/vax_mp/t7):** 6240 VMS V5.5 SMP: SAVE TURNS -> RESTORE TURNS, PROCESSES -> TURNS, TURNS -> PROCESSES: all four CPUs active after RESTORE, SHUTDOWN COMPLETE.  8840 VMS V5.5 SMP: PROCESSES -> TURNS, TURNS -> PROCESSES: the same.  8300 VMS V4.7 with the attached processor started: PROCESSES -> TURNS, TURNS -> PROCESSES: SHOW CPU IDLE, STOP/CPU, START/CPU, SHUTDOWN COMPLETE.  The 8800 and 8300 were not tried with only the generic part of the fix.
- **Not covered:** the KA66A's B-cache tags and system support RAMs, and other devices' per-CPU state not named above.

### 242 — OPEN — Bug (upstream SCP): SAVEDATA saves one byte
- **Where:** `scp.c` sim_save: a register made with `SAVEDATA (name, loc)` has width 8 and depth 1 (sim_defs.h), and sim_save writes `depth` values of the register's width, so only the first byte of the blob is saved.
- **Found by:** Claude, 2026-12-24: a first version of case 241's fix used SAVEDATA for `cpu_mp_run` (24 bytes); the save file held one byte of it (01) and RESTORE left CPUs 1-5 halted.
- **Users in the tree:** `VAX/vax_xs.c` (SETUP), `PDP11/pdp11_xq.c` (SETUP_MACS, STATS); not checked whether they lose state in practice.
- **Not changed** (upstream SCP code); the fix of case 241 uses typed array registers instead.

### 243 — DONE — VMS V4.7: STOP/CPU while the attached processor executes
- **Where:** VMS V4.7's multiprocessing code, MP_8SS.EXE (VAX 8300) and MP_8NN.EXE (VAX 8800): the same code in both.  Not a simulator bug; the simulators' MP=TURNS turns of 100 instructions (and in MP=PROCESSES the attached processor's late look at its interrupt request) make VMS lose a race that the hardware nearly always wins.
- **Seen by:** Claude, 2026-12-24, looking through the logs of tests/vax_mp/v47 (m83.ini, m88.ini): after `STOP/CPU` with the two DCL loops running (the attached processor in the EXECUTE state), the console session prints "Improperly handled condition, bad stack or no handler specified" (signal 0000000C, access violation, PC in P1 space 7FF8xxxx; another signal number in one traced run).  VMS goes on: SHOW CPU gives DEVOFFLINE (stopped), START/CPU restarts it, SHUTDOWN completes.
- **In which runs:** 8300 MP=TURNS (m83_turns, r83_turns), 8300 MP=PROCESSES (t83p, w83p, r83_processes; not in m83_processes), 8300 TURNS with MPIDLE (i83), 8800 TURNS (m88_turns, r88_turns, i88b), 8800 PROCESSES (w88p; not in r88_processes, m88_processes).  It was in the logs of the tests reported on 2026-12-24 as passing; I overlooked it then.
- **Narrowed down (2026-12-24, vax8200 8300, MP=TURNS, tests/vax_mp/v47/x83*.ini):**
  - The attached processor stops itself as VMS intends: it executes a HALT (code 06) at PC 801F91AC after STOP/CPU; the simulator does not force it.
  - STOP/CPU while the attached processor is IDLE: no error (3 STOP/START cycles, 2 runs).  With one DCL loop running (on the attached processor): no error (2 runs).
  - With two loops (one on each CPU): the error in 4 of 9 runs; the process that dies is the one that was on the attached processor (SHOW SYSTEM: it is gone after STOP/CPU, the other goes on).
  - **Correction:** the runs reported in v146 as "QUANTUM 1" and "QUANTUM 1000" (x83q1.ini, x83q1000.ini) all ran with the default 100: `SET CPU QUANTUM=n` does not exist (QUANTUM is a register; the line gave "Non-existent parameter", which the script did not notice).  So those six runs are three plain runs each; their counts (2 of 3, 0 of 3) are part of the 4 of 9 above.
- **The stop path (from disassembling MP_8SS.EXE and MP_8NN.EXE from Ulli's installed kit, workspace copies only, deleted afterwards; facts in our own words, nothing copied):**
  - The multiprocessing code lives in a nonpaged pool block (EXE$GL_MP points to it; 801F7C00 in these runs).  It keeps the state of the attached processor in a longword (MPS$GL_STATE): 1 = idle, no process; 2 = it has saved its process's context and waits for the primary to take the process back; 3 = the primary has given it a process; 4 = it executes that process; 6 = stopped.  MPS$GL_CURPCB is the process it holds.  MPS$GL_STOPFLAG bit 0 asks it to stop, bit 1 is its acknowledgement.
  - STOP/CPU calls the kernel-mode unload routine (MPS$UNLOADK) on the primary, at IPL 8.  It sets the stop request bit, sends an IPINTR to the attached processor (MTPR to IPIR), then is meant to wait up to a time-out for the acknowledgement bit.  Then: unless the state is 1, it puts MPS$GL_CURPCB back into the scheduler's computable queue (state COM), sets the state to 6, requests a reschedule, unhooks the multiprocessing code and gives its pool block back.
  - The attached processor's interrupt routine for that IPINTR (MPS$SINTSR): if the state is 4, it saves the process context (SVPCTX) and sets the state to 2; in any case it sets the acknowledgement bit and executes HALT (the HALT at 801F91AC).
  - **The bug:** the wait loop's test has the wrong sense.  It uses BBCCI on the acknowledgement bit and branches out of the loop, with success, when the bit is still clear.  So the primary leaves the "wait" at its first test, before the attached processor has answered, unless an acknowledgement happened to be there already.  The primary then requeues the process while the state is still 4 and sets the state to 6.  When the attached processor then takes the IPINTR, it finds state 6, does not save the context and halts.  The process resumes on the primary from the context saved at its last start on the attached processor (stale registers, PC and stack pointers against its current memory): an access violation or worse.
  - (A smaller slip next to it: the time-out is computed from CLU$GW_RECNXINT, a word, read as a longword; with the blanks of an empty quorum disk name it is always the 180 s maximum.  Harmless, since the wait never waits.)
  - On the hardware the race is nearly always won by the attached processor: it takes the IPINTR within a few instruction times and needs about 4 instructions to reach its state test; the primary needs about 25 instructions from its MTPR IPIR to its state write.  In MP=TURNS the attached processor gets no instruction until the primary's turn of 100 instructions ends, so the primary is through before it.  In MP=PROCESSES the attached processor's process notices an IPINTR set by the primary at the end of its turn, or earlier only if it re-evaluates its interrupts for another reason (an REI, an IPL change), and the host may not run it at all just then.
- **Traces (TURNS, breakpoints on the primary's stop code and history):** at the primary's requeue, the state was still 4 and the attached processor still executing DCL (PC 7FF89xxx, supervisor mode); in another run the primary had already set state 6 when the attached processor entered its interrupt routine, whose interrupt frame held the process's DCL PC.  With DEPOSIT CPU QUANTUM 1 (one instruction per turn; the IPINTR is delivered at the attached processor's next instruction): no error in 3 of 3 runs, both processes alive; with 100: the error in 4 of 10 runs (the 9 above and one more with the case 244 build).
- **Options (Ulli decides; nothing changed):**
  1. Leave it: a VMS V4.7 bug that the simulators expose; documented here.
  2. MP=TURNS: end the sender's turn when it writes an IPIR that interrupts another CPU, so the target runs next (as on the hardware, where the IPINTR arrives within about a microsecond).  MP=PROCESSES: let the receiving CPU process look at the IPINTR request at once (or the sender wait, bounded, until the target has taken it).  This would make the simulators deliver IPINTRs as promptly as the hardware for every guest, not only for this case.
  3. Patch VMS V4.7's MP_8SS.EXE/MP_8NN.EXE (one branch).  Not proposed (Ulli's earlier rule: no fixes in VMS).
- **Decision (Ulli, 2026-12-24):** option 2, both modes.
- **Done (mp-processes 2e1bc68, patch 44 v10):** the models call `cpu_mp_ipi (target)` when the running CPU sends an IPI (KA820 IPIR, VAX 8800 INOP and NBW, VAX 6000 IP IVINTR).
  - MP=TURNS: the sender's turn ends after the instruction and the target runs next (it takes the interrupt at its first instruction unless its IPL blocks it, as on the hardware).
  - MP=PROCESSES: the control block has per CPU an IPI count and an acknowledgement, one cache line each.  The target compares the count at every instruction, re-evaluates its interrupts, and acknowledges after 20 more instructions of its own; while it waits (for the primary's answer to an I/O access, at the time window, halted) it acknowledges at once.  The sender waits for the acknowledgement, at most 10 ms, except when the target is the primary or the sender is the primary answering a CPU process's request.  Only noticing the IPI at once was not enough: in the first test with that alone the 8300 still lost the race (the host does not run the target the moment it is needed).  SHOW CPU MP shows per sending CPU the IPIs waited for and the waits that timed out; HELP CPU describes it.
- **Tested (workspace, 2 host cores):**
  - VMS V4.7, two DCL loops, STOP/CPU (tests/vax_mp/v47): 8300 m83.ini TURNS 3 of 3 and PROCESSES 3 of 3, x83c.ini TURNS 2 and PROCESSES 2 (+ x83cs.ini PROCESSES 2), 8800 m88.ini TURNS 3 and PROCESSES 3: no error in any run, both processes alive after STOP/CPU (SHOW SYSTEM), DEVOFFLINE, START/CPU, SHUTDOWN COMPLETE.  x83cs.ini (SHOW CPU MP at the end): CPU 0 waited for 6 IPIs, none timed out.
  - VMS V5.5 SMP, both modes: 8840 (s8840.ini), 6240 and 6460 (smp6p.ini), 6660 (smp66.ini): SHUTDOWN COMPLETE, no bug check; all secondaries joined (the 6460's late join of case 225 as before).
  - T2 exact: 6460 both modes, 8840, 8300.  t7/bk.ini both modes.
  - Speed (8840 VMS V5.5, one DCL loop of 20000, the other CPUs idle, vup8.ini all nompidle; host noise is large): MP=TURNS before 21.8, 22.5, 22.1, 38.7, 31.6 s, after 24.5, 31.3, 23.7, 25.9 s; MP=PROCESSES before 25.5, 21.2 s, after 27.5, 23.2 s.  No difference beyond the noise can be shown here; TURNS may be a little slower (more turn switches).
- **What stays:** the bug in VMS V4.7 is still there; the simulators now give the attached processor the head start the hardware gives it.  With MP=PROCESSES a target that the host does not run within 10 ms still loses (counted as a time-out).

### 245 — FIXED — Bug: VAX 6000 interrupt request words changed non-atomically by several CPU processes
- **Where:** `VAX/vax6000_ka.c` (`ka_ivintr`, `ka_clk_tick`, `ka_ssc_tmr_int`, `get_vector`, the ICCS write, reset), `VAX/vax6000_defs.h` (STD_SET_INT/STD_CLR_INT).  Origin: ours (MP=PROCESSES, step S7).
- **Problem:** a CPU's request words (`cpu_int_rp[c][level]`, shared between the processes) were changed with plain read-modify-writes.  IPL 16 holds both the interval timer and the IP IVINTR request: CPU 0's clock tick sets a secondary's timer bit in the primary, another CPU sets IPINT in its own process, and the CPU itself clears the bit it takes.  Two at once could lose one change (an IPI or a clock tick lost, or a cleared request back).
- **Found:** 2026-12-24, by Claude, reading the code for case 243; not seen in a test.
- **Fixed:** mp-processes 2e1bc68: KA_ISET/KA_ICLR (an atomic OR/AND while CPU processes run, plain otherwise) for every change of these words.  Tested with the VAX 6000 runs of case 243.

### 246 — FIXED — Bug: MP=PROCESSES deadlock between the interlock and an I/O access
- **Where:** `VAX/vax_mp.c`, `mp_ilock_take`.  Origin: ours (step S2/S3).
- **Problem:** a CPU process that executes an interlocked instruction holds the interlock for the whole instruction; when the instruction reads I/O space, the read goes through its mailbox to the primary.  If the primary meanwhile starts an interlocked instruction itself, it spins for the interlock and serves no mailbox: both wait for ever.
- **Found:** 2026-12-24, by Claude: a VMS V4.7 8300 run (m83.ini, MP=PROCESSES, the build with the first part of case 243's change) hung after START/CPU; gdb showed the primary in mp_ilock_take and the CPU process in mp_io from a BBSSI/BBCCI.  Which I/O address the instruction read was not found (no symbols).  The code path existed before the case 243 change; whether that change only made it likelier is not known.
- **Fixed:** mp-processes 2e1bc68: the primary serves the mailboxes while it spins for the interlock (the served access never takes the interlock).  Tested with all runs of case 243 (no hang in 18 V4.7 and 8 V5.5 runs).

### 244 — FIXED — Bug: CONTINUE after a secondary CPU's breakpoint stops again at once
- **Where:** `VAX/vax_cpu.c` (`sim_instr`, the breakpoint test), MP=TURNS and MP=PROCESSES.  Origin: ours.
- **Problem:** SCP passes over a breakpoint on CONTINUE only when the simulated time is the same as when it fired.  The simulated time runs with the primary's instructions.  After a stop at a secondary's breakpoint the run resumes with the primary (MP=TURNS) or with new CPU processes (MP=PROCESSES), so the time has moved on when the secondary tests its PC again: it stops again at the same breakpoint, at every CONTINUE.  The secondary never gets past it.
- **Found:** 2026-12-24, by Claude, tracing case 243 with a breakpoint on the attached processor of the 8300 (470,000 stops at one PC); confirmed on the 6220 in both modes (tests/vax_mp/t7/bk.ini).
- **Fixed:** mp-processes 1df8a90 (patch 44 v9): a secondary that stopped the run at a breakpoint does not test the breakpoint at its first instruction of the next run if it is still at that PC (MP=PROCESSES: the primary notes it from the CPU process's stop reason and PC).  Tested: t7/bk.ini (CPU 1 now goes on past the breakpoint, the run ends at CPU 0's HALT) and t7/bp.ini (a breakpoint in a loop still stops again on the next pass), both modes; T2 exact on 6460 (both modes), 8840, 8300.

### 247 — OPEN — Limitation: MP=PROCESSES, CPU time on a secondary can exceed the elapsed time
- **Where:** `VAX/vax_mp.c`, the timer units of a CPU process (design section 6: a secondary's interval timer is driven by its own instruction count, at the primary's calibrated rate).  Origin: ours.
- **Seen:** 2026-12-24, by Claude, with tests/vax_mp/mpvups/MPVUPS.COM on a simulated VAX 8840 (VMS V5.5, 4 CPU processes on 2 host cores): a worker's CPU time (F$GETJPI CPUTIM) was up to 132% of its elapsed time (F$TIME, the primary's clock, which follows the host clock).  With MP=TURNS: at most 100%.
- **Why:** VMS charges CPU time at each interval timer tick of the CPU the process runs on.  A secondary's timer ticks after a fixed number of its own instructions; when it runs faster than the primary (in instructions per host second), its ticks come faster than the primary's clock advances.
- **Effect:** CPU times and anything VMS bases on a secondary's ticks (CPU time limits, quantum ends, the SMP sanity timer's view) run fast or slow by the speed ratio of the processes.  Elapsed times are right.
- **Possible change (for Ulli):** tick a secondary's timer by host time (as the primary's), or scale its tick interval by its speed relative to the primary's within the time window.  Not done.

### 248 — FIXED — Bug: MP=PROCESSES: processes for CPUs the model lacks; context numbers in messages
- **Where:** `VAX/vax_mp.c` (run start, SHOW CPU MP, messages, debug file names, MPSTART), `VAX/vax_cpu.c` (the stop message), `vax6000_ka.c`, `vax8800_sysdev.c`, `vax820_ka.c`.  Origin: ours (steps S1-S8).
- **Problem:** the core counted CPUs by `KA_NUM`, the most the simulator has (6 for vax6000, 4 for vax8800, 2 for vax8200), not by the model: a VAX 6220 with MP=PROCESSES ran five CPU processes, four of them for CPUs it does not have (they waited halted, each a host process, and wrote debug files `-cpu2` to `-cpu5`); SHOW CPU MP listed them.  The core named CPUs by their context number: on the VAX 8800, whose primary is the right CPU (the guest's CPU 1), "CPU 1" in SHOW CPU MP, the stop messages and MPSTART meant the guest's CPU 0.  SET CPU MPSTART=1 also started the KA1 of a VAX 8200 whose KA1 was disabled.
- **Found:** 2026-12-25, by Claude, checking SHOW CPU MP and the debug files for step S9.
- **Fixed:** mp-processes 6842f22 (patch 44 v11): the models give the core the number of their CPUs and (VAX 8800) the guest's CPU numbers; processes, SHOW CPU MP, messages, debug file names and MPSTART follow them.  tests/vax_mp/t2_vax8200.ini v2 enables the KA1 (v1 relied on MPSTART starting a disabled one).  Tested: T2 (6460 both modes, 8840, 8300), t7/bk.ini both modes, dbgfiles.ini (one debug file for the 6220's secondary), VMS V4.7 m88.ini (8800, both modes) and m83.ini (8300, MP=PROCESSES), VMS V5.5 s8840.ini and smp6p.ini 6240 with MP=PROCESSES: all pass.

### 249 — FIXED IN PATCH 45 — Bug: the bad block table fills only 10 sectors of the last track
- **Where:** `sim_disk.c`, `sim_disk_pdp11_bad_block` (`i < 10`), used by SET BADBLOCK and by ATTACH of a new image: RK06/07 (HK), RL01/02 (RL), RM03/05/80 and RP07 (RP), RB02/RB80 (RB730), the console RL02 of the VAX 8600.  Origin: Open SIMH (the same loop in 87eb7d5).
- **Problem:** the first 10 blocks of the last track hold the factory table, all the other blocks the table of the bad sectors found by the user: RL01 10 of 20 blocks, RK06/07 12 of 22, RM03 22 of 32 (listing DSCBD of VMS V1's DSC, UBDAT1/UBDAT6/UBDAT3).  SIMH left them zero.  Zeros are not an empty list (that is -1): they mean cylinder 0, track 0, sector 0 is bad.  On the RL01/02 (256-byte sectors) 10 sectors were only half of the factory part.
- **Effect:** stand-alone DSC of VMS V1 restores to a new RK07 or RM03 with "OUTPUT DISK ... IS NOT BOOTABLE", the home block at LBN 4 instead of 1; VMS V1.5 does not boot from it ("%BOOT-F-Unable to locate BOOT file").  VMS V2.0's DSC and INITIALIZE do not mind.
- **Found:** 2026-12-25, by Claude, testing the original stand-alone DSC with Ulli's V1.5 tape.
- **Fixed:** bad-block e9de2ce5 (patch 45): all sectors of the track get the empty table; HELP HK, RL, RP and RB describe it.  Existing images keep their track; SET <unit> BADBLOCK writes the table again (before restoring or initialising the disk).
- **Tested:** `tests/bad_block/lasttrack.py` (16 disk type and simulator combinations, whole track valid, image size and the sector before the track unchanged); V1.5 on a new RK07 and RM03 with the old and the fixed vax780 (fails / boots); V2.0 on a new RK07 (vax780) and RM03 (vax750); V2.0 INITIALIZE of RK07, RK06, RL02 gives the same output as before.  Not tested in a guest: RM05, RM80, RP07, RL01, RB02, RB80, the 8600's RL02, PDP-11 systems.

### 250 — FIXED IN PATCH 47 — Pitfall: VMS V2.0 does not boot from the VAX-11/750 console TU58 with the built-in VMB
- **Where:** `BOOT TD` on the vax750 loads the built-in VMB (from a later VMS).  Origin: Open SIMH.
- **Problem:** VMB hands its boot driver to VMS; V2.0's EXE$INIT maps exactly 4 pages for it.  The TU58 driver of the built-in VMB is larger: access violation in INIT (8001361B), and the bugcheck calls the CPU-dependent code (SYSLOA750) that is not loaded yet: HALT at 80002BD3 (EXE$LOAD_ERROR).  Booting V2.0 from an RP06 or RM03 on the same simulator works.
- **Found:** 2026-12-25, by Claude; it is the HALT Ulli met in his stand-alone DSC tests of 2024.
- **Fixed:** vmb-option 34ae85ac (patch 47): `SET CPU VMB=file` (and `VMB=BUILTIN`, `SHOW CPU VMB`) on the 730, 750, 780, 8200 and 8600; the 8800 and 6000 had it, each with its own copy: now one implementation in `VAX/vax_cpu.c`, with its text in HELP CPU.  For V2.0 on the 750's TU58: `SET CPU VMB=<V2.0's VMB.EXE>`, `BOOT TD0`.  The built-in VMB stays the default, so without the option the HALT is still there.  On the 750 the option is for the SIMH device names (TD0, RP0, ...); the boot ROM names (DDA0, DBA0, ...) do not load a VMB from SIMH.  No spaces in the file name (SET splits there).
- **Tested:** 2026-12-26: V2.0 stand-alone DSC from the TU58 to `DSC2>`, built-in VMB: HALT as before; VMS V4.7 with a VMB file on vax730, vax8200, vax8600, vax8800; the option and HELP on all seven (`tests/vmb_option/`).  Not repeated: a VMS boot of the vax6000 with a VMB file.

### 251 — CLOSED — Pitfall, not SIMH: VMS V2.0 autoconfiguration crashes with RK07 unit 7
- **Where:** VMS V2.0, SYSGEN and STASYSGEN, module AUTOCONFG, `ACF$RK611`.  Origin: not SIMH.
- **Problem:** after the last unit the routine clears the controller through R1, which the caller has destroyed when unit 7 was delivered to it: a write to address 0 at raised IPL, INVEXCEPTN.  If unit 7 does not exist, R1 is intact.  SIMH's HK always has 8 units.
- **Way around:** `SET HK7 DISABLED` for VMS V2.0 (the HK can stay enabled).  Seen on vax780 and vax750 on 2026-12-25; checked in DEC's listing.

### 252 — FIXED IN PATCH 46 — Bug: a disk or tape transfer cancelled by a reset leaves its completion flag set
- **Where:** `PDP11/pdp11_rp.c` (`rp_reset`, spin-down), `PDP11/pdp11_rq.c` (`rq_reset`, ABORT), `PDP11/pdp11_tq.c` (reset, ABORT).  Origin: Open SIMH; the spin-down of the RP is ours.
- **Seen:** 2026-12-25, by Claude, vax780, VMS V1.5, minimum startup: `@SYS$SYSTEM:SHUTDOWN` with the system disk on an RP06 or RM03 ended with "HALT instruction, PC: 80008257" after "LOGFILE CLOSED", or with a wrong bugcheck (INVEXCEPTN).
- **Problem:** a transfer has two parts; the end of the disk access sets `io_complete`, and the unit's next service call finishes the transfer.  When an MBA INIT (or a controller reset) came between them, the unit was cancelled but the flag stayed.  The next transfer took itself for the second part: no disk access, and the old buffer went to memory without an error.
- **Effect here:** OPCCRASH writes the modified pages to the page file and crashes at once.  The bugcheck resets the adapter during such a write and reads the bugcheck code from SYS.EXE; it got the page file data and executed it.  The RK07 (`pdp11_hk.c`) has no such flag.  The cancelled write itself had completed (trace); the disks were not checked further.  A write as the next transfer would have been lost without an error (from the code, not seen).
- **Fixed:** io-abort 0ea8884a (patch 46): every cancel clears the flag, in all three controllers; also a unit that became not ready (RP) or write protected (RQ) between the two parts.
- **Tested:** V1.5 shutdown on RP06, RM03, RK07: the OPERATOR bugcheck text on all.  RQ: BOOT with a transfer pending (`tests/io_abort/rqabort.ini`): before "%SYSBOOT-F-Unexpected Machine Check", now VMS V4.7 boots; V4.7 shutdown.  Not tested in a guest: TQ, ABORT, spin-down.

### 253 — OPEN — Suspicious: console input and a tape rewind stall after a second BOOT in the same run
- **Seen:** 2026-12-26, by Claude, vax780, VMS V4.7 on an RA81, `SET CPU IDLE=VMS`, TU81 on the TQ: while VMS runs, Ctrl/E and `BOOT RQ0`.  VMS boots to the login prompt again, but most logins then failed ("Error reading command input, Timeout period expired").  In one run the login worked, and the MOUNT of a tape then hung for at least 60 s: the rewind (`sim_activate_after_d`) did not end.  Other runs were normal.
- **Origin:** unsettled; the same with and without patch 46.  Input typed by a test script, so the script may have a part in it; the hanging rewind does not depend on it.  Suspected: simulated time after the second BOOT (compare case 17).
- **Way around:** leave the simulator and start it again.

### 254 — FIXED IN PATCH 48 — Bug: Unibus DMA to an odd address goes to the wrong physical page
- **Where:** `uba_map_addr` and `Map_ReadW`/`Map_WriteW` in `VAX/vax730_uba.c`, `vax750_uba.c`, `vax780_uba.c` (also the 8600), `vax820_uba.c` (8200, 8800, 6000).  Origin: Open SIMH.  Also `kb_map_addr` in `vax820_klesib.c` (ours, copied).
- **Problem:** for a buffer at an odd address the driver sets the byte offset bit in the map registers.  SIMH chose the map register first and added the byte afterwards: at the end of the first page the transfer went on in the next physical page, whoever owned it, instead of the next mapped one.  Behind an odd first part the words were also taken one byte off.
- **Seen:** 2026-12-26, by Ulli, vax750, VMS V2.0 on an RK07: "%SYSTEM-F-GPTFULL, global page table is full" at every boot, also with a larger GBLPAGES.  SYSINIT reads 3 blocks of SYSDUMP.DMP to an odd address; the first page of the global page table was overwritten, so its free list was empty.  With a dump file never written (freshly restored disk) the first plain boot looped in SYSINIT, and SYSGEN USE file and WRITE CURRENT hung.  Not on Massbus disks (RP06).
- **Fixed:** uba-odd 81315883 (patch 48): the byte offset carries into the next map register; an odd position is always transferred by bytes.
- **Tested:** used and freshly restored V2.0 RK07 on vax750 and vax780: no GPTFULL, the free list as on an RP06; plain first boot; SYSGEN WRITE CURRENT; V4.7 on vax730, vax8200, vax8600, vax8800; V2.0 stand-alone DSC from the TU58.  Not tested: odd addresses on vax730, vax8200, vax8800, vax6000 (vax6000 not rebuilt), KLESI-B, and odd writes to disk.

### 255 — FIXED IN PATCH 50 — Bug (minor): FLOAD refuses a file that reaches the last sector of the floppy
- **Where:** `VAX/vax780_fload.c`, `rtfile_read`: `(pos + 128) >= capac` instead of `>`.  Origin: Open SIMH.
- **Problem:** the sector that ends exactly at the end of the image (track 76, last sector) counts as "off end of disk", so `FLOAD` ends with "Format error".  Only files in the last blocks of a full RX01 are affected.
- **Seen:** 2026-12-26, by Claude, vax780, an RT-11 floppy image with one file in blocks 14-493.  No real floppy with such a file is known.
- **Fixed:** fload-message 5214eb82 (patch 50).
- **Tested:** `tests/fload/lastsector.py`: a file up to the last sector is loaded unchanged; one that goes past the end is still refused.

### 256 — FIXED IN PATCH 51 — Bug: starting a DMC11 that is not attached stops VMS V1 completely
- **Where:** `PDP11/pdp11_dmc.c`, `dmc_process_master_clear`: RUN is set only when the line is attached.  Origin: Open SIMH.
- **Seen:** 2026-12-26, by Claude, vax780, VMS V1.0, DECnet-VAX V1: `SET DMC ENABLE` without ATTACH, then NCP `SET STATE LINE DMC11_0 ON`.  The system stands still at IPL 22, also after 25 s; SEL0 = 0083.
- **Problem:** without RUN, SIMH still answers a port request (RQI) with RDI, but never takes the command and never clears RDI (`dmc_process_input_transfer_completion` needs RUN).  V1's XMDRIVER waits for RDI to go off in a loop without a limit.  On a DMC11 the microprocessor runs after a master clear, whether or not a cable is connected (EK-DMCMP-TM-002 3.4.2.3, Table 3-2).
- **Fixed:** dmc-unattached 901096e4: RUN always comes on for a DMC11; a DMC11/DMR11 without RUN gives no RDI.  An unattached DMR11 still reports a failed line unit test without RUN, as EK-DMR11-TM-002 3.2.2 describes it.  ATTACH and DETACH while the guest uses a DMC11 act as plugging the cable in and out.
- **Tested:** VMS V1.0: unattached DMC11 and DMR11 (no hang), ATTACH afterwards (the line comes up by itself, LOOP), DETACH, new ATTACH with OFF/ON; attached pair V1.0-V1.5; `tests/dmc_unattached/port.ini`; `tests/dmv11_boot` (R6, R7 skipped).  Not tested: later VMS versions, ULTRIX and RSX with an unattached line.

### 257 — FIXED IN PATCH 53 — Bug: DU11/DUV11 maintenance modes are one bit off
- **Where:** `PDP11/pdp11_duv.c`. Origin: ours.
- **Seen:** 2026-12-29, DEC's CZDUA to CZDUF and CZDUQ to CZDUV: characters shifted by one bit, no synchronization with 5 bits, TXDBUF and TXCSR bit 10 wrong.
- **Problem:** the empty receive shift register counted as line bits; the first clock pulse of a start was not swallowed; the external loop used other clock edges than the board.
- **Fixed:** 5097443c. All twelve programs: 0 errors.

### 258 — FIXED IN PATCH 53 — Bug: DU11 interrupts at BR4 instead of BR5; one request for two conditions
- **Where:** `PDP11/pdp11_defs.h`, `PDP11/pdp11_duv.c`. Origin: ours.
- **Problem:** the DU11 is a BR5 device (the DUV11 is not). The two conditions of a vector (character and modem change) shared one request, so the second was lost.
- **Fixed:** 5097443c. To make room, XU shares its slot with XQ (never on the same bus), and CH moved.

### 259 — FIXED IN PATCH 53 — Bugs: SET VECTOR refuses the last vector; RS disk adapter shows a wrong INT register
- **Where:** `PDP11/pdp11_io_lib.c` (`set_vec`), `PDP11/pdp11_rh.c`. Origin: Open SIMH.
- **Problem:** a device with two vectors could not be put at 770, the last place. The register RSINT showed the TU's interrupt flag.
- **Fixed:** 5097443c.

### 260 — FIXED IN PATCH 53 — Bug: DMC11/DMR11 internal loop never receives its own start message
- **Where:** `PDP11/pdp11_dmc.c`. Origin: Open SIMH.
- **Seen:** CZDMI (DMR11), CZDMH (DMC11): time out in every test with LU LOOP.
- **Fixed:** aa58b665. The loop also runs in simulated time (instructions), because the programs time out with counting loops.

### 261 — FIXED IN PATCH 53 — Bug: DMC11/DMR11 writes behind a receive buffer that is too short
- **Where:** `PDP11/pdp11_dmc.c`. Origin: Open SIMH.
- **Problem:** a message longer than the buffer was stored in full and overwrote what followed in the host's memory. A buffer in non-existent memory gave no error.
- **Fixed:** aa58b665: the board stops and reports it, as DEC's manual describes.

### 262 — FIXED IN PATCH 53 — Missing: DMC11/DMR11 base table, Resume, thresholds, procedure errors
- **Where:** `PDP11/pdp11_dmc.c`. Origin: Open SIMH.
- **Problem:** the base table in memory was never written, so the guest saw no error counters; Resume, the threshold messages and the procedure errors did not exist; Halt was not answered; the DMR11 had no DMR mode and none of its additional commands.
- **Fixed:** aa58b665. The unit of the REP timer (1/8 s) is an inference: the manuals do not give it.

### 263 — FIXED IN PATCH 53 — Bug: DMC family sends a repeated message behind newer ones
- **Where:** `PDP11/pdp11_dmc.c`. Origin: Open SIMH.
- **Problem:** after a NAK or REP the message to repeat was queued behind messages not yet sent, so the other side got them out of order and answered with NAK.
- **Fixed:** aa58b665.

### 264 — FIXED IN PATCH 53 — Bug: DMC family delays ACK, NAK and REP behind a line with a speed limit
- **Where:** `PDP11/pdp11_dmc.c`. Origin: Open SIMH.
- **Problem:** a control message that waited for the end of a transmission was sent only at the next event, not when the transmission ended.
- **Fixed:** aa58b665.

### 265 — FIXED IN PATCH 53 — Bug: sim_tmxr leaves the break flags of an enlarged receive buffer undefined
- **Where:** `sim_tmxr.c`, two places after `realloc`. Origin: Open SIMH.
- **Problem:** the flags of the added part were not cleared, so a character could be taken for a line break.
- **Fixed:** aa58b665. Found by reading; no guest was seen to fail.

### 266 — FIXED IN PATCH 53 — Bug: DMP11/DMV11 holds back responses while the program keeps RQI set
- **Where:** `PDP11/pdp11_dmc.c`. Origin: ours. CZDMT test 15; EK-DMP11-TM-001 4.2.1.
- **Fixed:** 7deb5040: a waiting response comes out between two commands.

### 267 — FIXED IN PATCH 53 — Bug: DMP11/DMV11 refuses a second mode definition that changes half/full duplex
- **Where:** `PDP11/pdp11_dmc.c`. Origin: ours. CZDMT test 16.
- **Fixed:** 7deb5040: error 104 only for another kind of station.

### 268 — FIXED IN PATCH 53 — Missing: DMP11 interface diagnostic (request key 022)
- **Where:** `PDP11/pdp11_dmc.c`. Origin: ours. CZDMT test 11; EK-DMP11-TM-001 appendix E.
- **Fixed:** 7deb5040.
- **Not SIMH:** the program loads the priority for its interrupt vectors through a wrong address (`MOV @2470` instead of the value). On the simulated 11/40 it gets an invalid PSW and stops, so test 11 needs a correction in memory (`tests/xxdp/sync.py`).

### 269 — FIXED IN PATCH 53 — Bug: DMP11/DMV11 multipoint reads nothing from the line without a receive buffer
- **Where:** `PDP11/pdp11_dmc.c`. Origin: ours. CZDMT tests 23 and 30.
- **Problem:** a start or acknowledge message needs no buffer, but waited for one.
- **Fixed:** 7deb5040: only a data message waits.

### 270 — FIXED IN PATCH 53 — Missing: DMP11/DMV11 station address and latched polling state in the tributary status
- **Where:** `PDP11/pdp11_dmc.c`. Origin: ours. CZDMT tests 24 and 29.
- **Fixed:** 7deb5040. Only the two polling values that the program checks are known: the manual's appendix G is missing in the scan.

### 271 — FIXED IN PATCH 53 — Bug: KMC11 byte writes to SEL4 and SEL6 overwrite the whole word
- **Where:** `PDP11/pdp11_kmc.c`. Origin: Open SIMH. CZKCC test 26.
- **Fixed:** 73357588. The tests after 26 need the KMC11's microprocessor, which is not simulated.

### 272 — FIXED IN PATCH 53 — Missing and bugs: DUP11 maintenance modes, SEC RX, reset
- **Where:** `PDP11/pdp11_dup.c`. Origin: Open SIMH.
- **Problem:** the maintenance modes looped whole DDCMP messages; there was no single step clock and no SDLC. A device reset cleared DTR and RTS in the register but not on the line. The H325's path from SEC TX to SEC RX was missing. A character not read did not interrupt again.
- **Fixed:** 9445774e: bit by bit after the logic in chapter 4 of EK-DUP11-MM. The mode table in DEC's manuals is wrong: 01 is system test, 10 external, 11 internal (the logic and the diagnostics agree). CZDPB, CZDPC, CZDPD, CZDPE: 0 errors.
- **Changed behaviour:** external maintenance mode now needs `ATTACH DUPn LOOPBACK`; before, it looped without a connector.

### 273 — FIXED IN PATCH 53 — Missing: DPV11 maintenance mode and loopback connector at bit level
- **Where:** `PDP11/pdp11_dup.c`. Origin: Open SIMH.
- **Problem:** as 272; also no characters shorter than 8 bits, parity, abort, go-ahead, assembled bit count, SYNC detect or overrun.
- **Fixed:** 50f56ad8: a model of the board's USYNRT chip. CVDPV tests 1-43: no errors, internal and with the connector. On a TCP line the DPV11 works with whole messages, as before.

### 274 — OPEN — Suspicious: sim_tmxr marks a looped line as connected when DTR goes off
- **Where:** `sim_tmxr.c`, `tmxr_set_get_modem_bits`: for a looped line `lp->conn` becomes the inverse of DTR. Origin: Open SIMH.
- **Seen:** 2026-12-29, by reading. No failure known, not changed.

### 275 — FIXED IN PATCH 57 — Bug: MicroVAX I, DMA to memory that doesn't exist is a machine check of the CPU
- **Where:** `VAX/vax610_io.c`, `Map_ReadB`, `Map_ReadW`, `Map_WriteB`, `Map_WriteW`. Origin: Open SIMH.
- **Problem:** the routines read and wrote memory without a check and always returned 0. A device that used a bad address stopped the CPU with a machine check and never saw its timeout.
- **Found:** 2026-12-31, KMV1A test with 2 MB of memory.
- **Fixed:** they return the number of bytes not transferred, as those of the MicroVAX II and 3900 do. Checked with `tests/kmv1a/kmv_vax.py`.

### 276 — FIXED IN PATCH 58 — Bug: SCREENSHOT without a window hangs the simulator
- **Where:** `sim_video.c`. Origin: Open SIMH.
- **Problem:** the command waited for a window that does not exist. Also, events of a window just closed gave error messages.
- **Found:** 2026-12-31, VSV21 tests.
- **Fixed:** the command reports an error at once; late events are ignored.

### 277 — OPEN — MicroVAX II: the MicroVAX Diagnostic Monitor sometimes hangs at its start
- **Seen:** 2027-01-01, about 1 start in 4, after the banner, when the two system floppies have been changed. Also without the VSV21, so that device is not the cause. Cause unknown; starting again helps.

### 278 — FIXED IN PATCH 58 v2 — Bug: crash when a video window gets another size, or is closed and opened again
- **Where:** `sim_video.c`. Origin: Open SIMH; rarely seen there, because hardly any device does this. Seen with `SET VSV0 SCALE` and `RESOLUTION`.
- **Problem:** (1) except on macOS, size, logical size and fullscreen were set by the simulator's thread while the window's thread could be drawing: both freed the same memory. (2) the memory of a window opened with `vid_open_window` was not cleared, and closing it freed a cursor that never existed. (3) closing reported "ready" before everything was freed.
- **Found:** 2027-01-01, by Ulli: segmentation fault.
- **Fixed:** the window's thread does all three, memory is cleared, closing waits for the end. Checked with AddressSanitizer and 60 random changes of size, resolution, number of boards and window on/off.

### 279 — FIXED IN PATCH 60 — Limitation: BOOT waited without a message for a drive that is not ready
- **Where:** the BOOT commands (`scp.c`, VAX-11/730/750/780, 8200, 8600, 8800, 6000, MicroVAX I). Origin: ours for the realism mode (ATTACH only puts the pack in, `SET RP0 ONLINE` starts the drive); Open SIMH for a drive with nothing attached on a VAX.
- **Problem:** VMB waits for the RP, HK and RL disks without a message until the drive is ready. That is what the boot code does, but the user saw nothing. MSCP disks end with a message of the boot program.
- **Found:** 2027-01-01, boot test of the VAX-11/780 blower sounds. Ulli: there should be a warning.
- **Fixed:** BOOT prints `%SIM-WARNING: RP0 is offline (not running), the boot will wait or fail.` and how to go on (Ctrl-E, `SET RP0 ONLINE`, CONTINUE or BOOT again); also for "spinning up, ready in n s", "nothing is attached" (VAX), a tape that is not loaded or off-line (TS, TQ) and an RL switched off line. The boot itself is unchanged. Not with `BOOT -Q`. HELP SET REALISM shows ATTACH, ONLINE, BOOT. Drives: RP, HK, RL, RB02, RQ and KDB50/KDM70, console RL02 of the VAX 8600, TS, TQ.
- **Limit:** not for simulators whose console program chooses the device (e.g. `BOOT CPU` on the MicroVAX II and 3900).
- **Tests:** 780: RP06 offline, then ONLINE and CONTINUE boots VMS V3.0; spinning up, spinning down, running (no warning), RL02, RK07, RA60; 750 (also BOOT alone), 730 (RB02), 8600 (RP06, CS), 8200 and 8800 (KDB50), 6000 (KDM70), MicroVAX I, PDP-11 (RL01, TS11, TK50); VAX diagnostics passed on the 730, 750, 780, 8200, 8600 and MicroVAX I.

### 280 — FIXED IN PATCH 60 — Bug: SHOW RLn says "on line" while the cartridge stands still
- **Where:** `PDP11/pdp11_rl.c`. Origin: ours (sound work, realism mode).
- **Problem:** SHOW printed only the drive select flag. In the realism mode a cartridge that had not been started was shown "on line".
- **Found:** 2027-01-01, with case 279.
- **Fixed:** "off line" until the drive is up to speed. Without the realism mode nothing changes.

### 281 — OPEN — Suspicious: VAX-11/750, BOOT with a ROM device name always loads the built-in boot ROM again
- **Where:** `VAX/vax750_cmi.c` `vax750_boot_parse`. Origin: Open SIMH.
- **What:** it compares the name typed (e.g. `DB`) with the first two bytes of the boot ROM to see whether the right ROM is there, but the ROM holds the letters swapped (`BD`), so they only agree for `DD`. Harmless with the built-in ROMs; a boot ROM file loaded by the user would be replaced. Read in the code, not tested.
- **Found:** 2027-01-01, with case 279.
