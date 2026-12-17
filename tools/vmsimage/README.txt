# open-simh-extended/tools/vmsimage/README.txt  v1, 2026-12-17
# Small tools for looking into VMS images and files taken from a system disk
# (with tools/vhd2raw.py and tools/rx50/f11dir.py), used for the VAX 8800
# console protocol (docs/VAX8800_console_design.md).  They only read their
# input.  Files extracted from DEC's disks are DEC software: they stay out of
# the fork and the project; only facts in our own words go into the docs.
#
#   vaxdis.sh FILE START END   disassembles a byte range (hex file offsets)
#                              with SIMH's VAX disassembler (EXAMINE -m); the
#                              simulator is $VAXSIM (default BIN/vax8200)
#                                VAXSIM=BIN/vax8200 tools/vmsimage/vaxdis.sh 'SYSLOA8NN.EXE;3' 200 43FF > d47.txt
#   rng.py LISTING START END   prints the lines of a vaxdis.sh listing in an
#                              address range
#   stbsyms.py FILE [REGEX]    symbol definitions (name, value) of a VMS
#                              object or symbol table file (SYS.STB, SYSDEF.STB)
#   loavec.py SYSLOA SYS.STB   the SYSLOAxxx vector entries with their SYS.STB
#                              names (first entries; the 8-byte/6-byte slot
#                              sizes are not exact: check the alignment)
#   varrec.py FILE ...         prints a Files-11 variable length record text
#                              file (count word, data, pad to even)
