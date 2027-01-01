<!-- open-simh-extended/README.md  v30 (branch notes, 2027-01-01; v30: patch 60, BOOT warns if the drive is not ready; v29: VAX-11/780 blower sounds: tools/make_three_blowers.py, patch 59, tests/sound/blowers780.ini; v28: patch 58 v3; v26: VSV21: docs/VSV21_design.md, patch 58, tests/vsv21; v25: KMV1A with DEC's VMS software: docs/KMV1A_design.md v2, patch 57 v2, tools/uwdriver; v24: KMV1A: docs/KMV1A_design.md, patch 57, tests/kmv1a; v23: KMS11-HDLC for VMS V3.7: docs/YNDRIVER_V37_backport.md, patch 56 v5, tests/kms11/dms_static.py v3; v22: KMS11-X.25 for VMS V3.7: docs/YODRIVER_V37_backport.md; v21: KMS11-X.25: docs/YODRIVER_V47_backport.md, tools/yndriver_v47 for YODRIVER, too, patch 56 v4, tests/kms11/dms_static.py v2; v20: SHOW ENABLED shows the enabled units: patch 54 v2, tests/set_all_disabled/check.py v2; v19: DMS11-DA by its manual: tests/kms11/dms_static.py, patch 56 v3; v18: tools/yndriver_v47/ynfix55.py, corrected YNDRIVER for VMS V5; v17: YNDRIVER for VMS V4.7: docs/YNDRIVER_V47_backport.md, tools/yndriver_v47; v16: KMS11 with DEC's KMS11-HDLC V2.0, patch 56 v2; v15: KMS11: docs/KMS11_design.md, tests/kms11, patch 56; v14: PCL11-B passes DEC's diagnostics, patch 52 v2; v13: PCL11-B: docs/PCL11_design.md, tests/pcl11, patch 52; v12: tools/swpslot is not needed, V1 has SYSGEN INSTALL; v11: tools/swpslot; v10: tests/dmc_unattached; v9: tests/fload; v8: tests/io_abort, tests/vmb_option; v7: tests/bad_block; v6: patch 6 v2 (one RB80), patch 5 v15; v5: patch 1 v11, DMV11 on the MicroVAX I; v4: patch 5 v14; v3: patch 5 v13; v2: RC25, patch 5 v12) -->
# open-simh-extended: notes, tools and tests

This is the `notes` branch of **vaxorcist/open-simh-extended**, a fork of
[Open SIMH](https://github.com/open-simh/simh) with new devices and features
for the DEC simulators. The branch holds no SIMH code. It has the
documentation of the work, the tools that go with it, the test scripts and
the patch files. The code is on the other branches.

The work was done by Ulli (vaxorcist) with Claude (Anthropic). Everything is
meant to go back to Open SIMH as separate pull requests, one per topic.

## What's new compared to Open SIMH

| Topic | Branch | Simulators |
|---|---|---|
| DMV11 (Qbus) and DMP11 (Unibus) synchronous interfaces, with multipoint (control station and tributaries) | `dmv11-dmp11` | MicroVAX I, MicroVAX II, MicroVAX 3900, VAX-11/730/750/780, VAX 8200, VAX 8600, PDP-11 |
| DMF32 multi-function interface: 8 asynchronous lines, synchronous line, line printer, parallel interface | `dmf32` | VAX-11/730/750/780, VAX 8200, VAX 8600 |
| DMC11/DMR11 fixes for the ULTRIX-32 V1.1 `if_dmc` driver | `dmc-ultrix` | all with the DMC device |
| VAX 8200 DWBUA: interrupts at all BI levels, Unibus init on self-test (VMS V4.7 boots) | `vax8200-uba` | VAX 8200 |
| RB730: DEC logical block order (RB02 images interchangeable with the RL11), SIMH disk library (VHD, autosize), status, seek and range fixes | `rb730` | VAX-11/730 |
| Common SDL2 sound system and a realism mode (`SET SOUND ENABLED`): power and blower sounds, RUN/STOP buttons, spin-up/spin-down, realistic seek and transfer times and seek sounds for the RK06/07, RL01/02, Massbus packs (RP04–RP07, RM03/05/80), RA60, RC25/RCF25 and RB02/RB80 | `sound` | all (sound for the disks above) |

The branch `integration` has all of it together, in the right order. It is
the one to build and run:

```sh
git clone -b integration https://github.com/vaxorcist/open-simh-extended
cd open-simh-extended
make vax780              # or any other simulator; SDL2 development files for sound
```

`master` is kept identical to Open SIMH (currently commit 87eb7d5).

## Branches

| Branch | Content | Built on |
|---|---|---|
| `master` | Open SIMH 87eb7d5, unchanged | |
| `dmv11-dmp11` | DMV11/DMP11 (patch 1) | `master` |
| `dmf32` | DMF32 (patch 2) | `dmv11-dmp11` |
| `dmc-ultrix` | DMC/ULTRIX fixes (patch 4) | `dmv11-dmp11` |
| `vax8200-uba` | VAX 8200 DWBUA fixes (patch 3) | `master` |
| `rb730` | RB730 fixes (patch 6, as separate commits) | `master` |
| `sound` | sound system (patch 5, as separate commits) | `rb730` |
| `integration` | patches 1, 2, 3, 4, 6, 5 | `master` |
| `notes` | this branch | |

## Directories

| Directory | What's in it |
|---|---|
| `docs/` | descriptions, handover notes and findings (Markdown), and the sound device table |
| `tools/` | scripts to run |
| `tests/` | test harnesses and test scripts |
| `patches/` | the same work as patch files, for use without git |

### docs/

| File | What it is |
|---|---|
| `SIMH_overview.md` | **read this first**: current state, patch order, settled device facts, tests passed |
| `SIMH_known_issues.md` | numbered list of known bugs and suspicious code; fixed cases stay in the list, marked DONE |
| `SIMH_Sound_design.md` | the agreed design of the sound system |
| `SIMH_Sound_handover.md` | the sound system's current state: commands, devices, timing, tests |
| `SIMH_Sound_devices.ods` | the devices prepared for sound, with rotation speed, access and spin times (generated, see `tools/`) |
| `DMV11_OpenSIMH_handover.md` | how the DMV11/DMP11 was built (uses older patch names) |
| `DMV11_similarity_report.md` | comparison with Mark Pizzolato's DMV11-Test branch |
| `DMF32_OpenSIMH_handover.md` | how the DMF32 was built (uses older unit names DMF0–DMF4), with the VAX 8200 fix |
| `DMP11_VMS37_tributary_finding.md` | finding: a VMS V3.7 DMP11 tributary that stayed in "synchronizing" |
| `DMC_v7_VMS_regression.md` | regression of the DMC/ULTRIX fixes with VMS V4.7 and V3.7 |
| `ULTRIX11_VAX780_install_log.md` | installing ULTRIX-32 V1.1 on the VAX-11/780 simulator |
| `KMS11_design.md` | KMS11 synchronous communications processor: use, sources, findings, tests, open points |
| `KMV1A_design.md` | KMV1A programmable communications controller: use, sources, the ROM and its kernel, tests, limits |
| `VSV21_design.md` | VSV21 graphics controller: use, sources, structure, host interface, tests, limits, next stage |
| `YNDRIVER_V47_backport.md` | DEC's KMS11-HDLC driver for VMS V4.7: changes, errors in the original, installation, tests |
| `YODRIVER_V47_backport.md` | DEC's KMS11-X.25 driver: test on VMS V5.5-2, version for VMS V4.7, errors in the original, installation, tests |
| `YODRIVER_V37_backport.md` | The same driver for VMS V3.7: installation, differences, tests |
| `YNDRIVER_V37_backport.md` | DEC's KMS11-HDLC driver for VMS V3.7: installation, tests |
| `PCL11_design.md` | PCL11-B Parallel Communications Link: use, simulation of the TDM bus, tests, open points |
| `VMS35_4MB_pool_stall.md` | finding: the VMS V3.5 stall on a 4 MB system (a hand-tuned WSMAX, not a SIMH bug) |

### tools/

| File | What it does |
|---|---|
| `rb730_layout_convert.py` | converts RB02/RB80 images between the old RB730 layout of earlier SIMH versions and the standard layout (DEC logical block order): `python3 -I tools/rb730_layout_convert.py {old2std\|std2old} {rb02\|rb80} <input> <output>` |
| `make_three_blowers.py` | makes the system sounds of the VAX-11/780 (three blowers) from the recordings of the VAX-11/750 blower: `python3 tools/make_three_blowers.py <dir of default_cpu> <output dir>`; speed, level, tone, phase and switching delays of each blower are at its top |
| `make_spindle_sounds.py` | generates the synthetic spindle sounds of the disks, with the drive characteristics as parameters |
| `make_vmb_seek_disk.py` | makes a raw MSCP disk image whose VMB boot block loads N blocks at a given LBN (drives realistic transfers from the MicroVAX console): `python3 -I tools/make_vmb_seek_disk.py <image> <blocks> <lbn> <size>` |
| `make_sound_devices_ods.py` | builds `docs/SIMH_Sound_devices.ods`; when a device gets sound support, add it there and run `python3 tools/make_sound_devices_ods.py docs/SIMH_Sound_devices.ods` |
| `uwdriver/UWFIX.COM` | corrects DEC's KMV1A driver UWDRIVER V2.0 for VMS V5.5-2 (runs under VMS) |

### tests/

| File | What it is |
|---|---|
| `dmctest_kit.txt` | the two-node DECnet test kit for the DMC11/DMR11/DMP11/DMF32 (`run_pair.sh`, `run_all.sh`, `vcon.py`, `dmctest.conf`, README), all files in one text file; each starts with a `===== FILE: path =====` line |
| `dmv11_test_harness.txt` | the earlier DMV11 test harness (MicroVAX II), same format |
| `vms_pair_test_harness.txt` | the earlier VMS pair test scripts, replaced by the dmctest kit |
| `rb730/rbtest.py` | RB730 regression: VMS V3.5 on the VAX-11/730 (RB80 and RB02), then the RB02 cartridge on the VAX-11/750 RL11. The VMS disk images are not included; give their paths in `RBTEST_RB80` and `RBTEST_RP06` |
| `rb730/mkvhd.ini`, `rb730/mkvhd31.ini` | copy an RB80 image into a VHD container (for the VHD test runs) |
| `rb730/realism.ini` | realism mode on the VAX-11/730: RB80 and RB02 with RUN/STOP, mount verification and seek sounds |
| `bad_block/` | bad block table on the last track of new disk images (known issue 249): `lasttrack.py`; see `bad_block/README.txt` |
| `io_abort/` | a disk or tape transfer cancelled by a reset (known issue 252): `rqabort.ini`; see `io_abort/README.txt` |
| `vmb_option/` | `SET CPU VMB=file` (known issue 250): `option.ini`; see `vmb_option/README.txt` |
| `fload/` | FLOAD of the vax780 (known issue 255), and `mkrt11rx.py`, which makes RT-11 console floppy images; see `fload/README.txt` |
| `dmc_unattached/` | a DMC11 or DMR11 that is not attached (known issue 256): `port.ini`; see `dmc_unattached/README.txt` |
| `kms11/` | KMS11: `kms_test.py`, frames through lines and memory with small microprograms; `dms_static.py`, static test of the DMS11-DA line unit; `xxdp_kms.py`, DEC's diagnostics |
| `kmv1a/` | KMV1A: DEC's diagnostics, two boards over the network, DMA and interrupts on the Q-bus VAXen, tool for the ROM; see `kmv1a/README.txt` |
| `vsv21/` | VSV21: DEC's diagnostic CZVSWB0, also its operator tests; checks of the graphics chip; see `vsv21/README.txt` |
| `pcl11/` | PCL11-B: `pcl_test.py`, 18 tests with one to three simulators; see `pcl11/README.txt` |
| `rc25/` | RC25 realism tests on the MicroVAX 3900 console (`c1`–`c9b`); see `rc25/README.txt` |

### patches/

Base: Open SIMH commit 87eb7d5. The sources use CR LF line ends, so apply the
patches with `git am --keep-cr`, in this order:

```sh
git checkout -b mywork 87eb7d5
git am --keep-cr patches/opensimh_1_dmv11_v11.patch \
                 patches/opensimh_2_dmf32_v6.patch \
                 patches/opensimh_3_vax8200_uba_fix.patch \
                 patches/opensimh_4_dmc_ultrix_v8.patch \
                 patches/opensimh_6_rb730_v2.patch \
                 patches/opensimh_5_sound_v15.patch
```

- Patch 6 must come before patch 5.
- Patch 3 and patch 6 also apply on their own; patches 2 and 4 need patch 1.
- `opensimh_2_dmf32_v6_standalone.patch` is the DMF32 without the
  DMV11/DMP11; use it instead of patches 1 and 2, not together with them.
- Patch 5 (v15) leaves out the Visual Studio project files, so a Visual
  Studio build does not compile `sim_sound.c` yet. The makefile, CMake and
  `descrip.mms` builds are complete. The `sound` branch still has the
  Visual Studio changes.
- The "trailing whitespace" and "quoted CRLF" warnings of `git am` come from
  the CR LF line ends and are harmless.
- If `git am` stops, `git am --skip` drops the failed patch and goes on with
  the next one; `git am --abort` ends the whole session and puts the branch
  back where it was.

## License

The SIMH code is under the SIMH license (see the code branches). The new
sound recordings and synthetic sounds are under the SIMH license too.
