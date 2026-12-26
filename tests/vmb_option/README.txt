open-simh-extended/tests/vmb_option/README.txt  v1, 2026-12-26

Known issue 250: SET CPU VMB={file|BUILTIN} on every VAX whose BOOT starts VMB
(patch 47, branch vmb-option).

option.ini    the option itself, run with vax730, vax750, vax780, vax8200,
              vax8600, vax8800, vax6000 (needs any small file x.exe in the
              current directory).

Guest tests (2026-12-26; DEC software, not in this repository):
- vax750, stand-alone DSC of VMS V2.0 on the console TU58, BOOT TD0: with the
  built-in VMB HALT at 80002BD3; with SET CPU VMB=<V2.0's VMB.EXE> both
  volumes load and DSC2> appears.
- VMS V4.7 on an RA81, BOOT RQ0 (vax8800: KDB0) with the VMB from a file:
  boots on vax730, vax8200, vax8600, vax8800.
Not repeated: a VMS boot of the vax6000 with a VMB file (built, option and
HELP checked only; the load code is the one it had before).
