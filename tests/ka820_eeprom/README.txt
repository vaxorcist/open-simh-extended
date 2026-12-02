# open-simh-extended/tests/ka820_eeprom/README.txt  v2, 2026-12-02 (v2: switch.ini, known issue 183)
# Known issues 178 (ATTACH -R KAn) and 179 (DTYPE from the EEPROM; ATTACH
# and DETACH act as a power-up of that processor).  The test images are
# EEPROM images saved by DEC's EEPROM utility EBUCA on Ulli's VAX 8200/8300
# utility floppies (DEC/customer data: not in the repository):
#
#   python3 -I ../../tools/rx50/f11dir.py BL-FG80D.rx50 x80d
#   python3 -I ../../tools/rx50/f11dir.py BL-FG80I.rx50 x80i
#   head -c 16384 'x80d/EEPROM.IMA;1' > eep_a.bin      (KA820, rev 4, patch 21)
#   head -c 16384 'x80i/EEPROM.IMA;1' > eep_b.bin      (KA825, rev 18, patch 29)
#   chmod 444 eep_a.bin
#   SDL_AUDIODRIVER=dummy <BIN>/vax8200 dtype.ini < /dev/null
#
# Expected (R0 after each run; wcs.log has the patch loads):
#   T1 defaults           R0 = 282B0105   (SIMH's KA820: CPU rev 5, patch 21)
#   T2 attach -r eep_a    R0 = 202B0105   (rev 4, patch 21); 233 patches
#   T3 reset              R0 = 202B0105
#   T4 detach             R0 = 282B0105
#   T5 attach eep_b       R0 = 903B0105   (rev 18, patch 29); 423 patches
# and eep_a.bin, eep_b.bin unchanged.  Before the fix: ATTACH -R refused,
# R0 = 282B0105 in every step, no patches loaded without RESET -P.
#
# switch.ini (known issue 183): the EEPROM update switch.
#   cp eep_a.bin eep_w.bin; chmod u+w eep_w.bin
#   SDL_AUDIODRIVER=dummy <BIN>/vax8200 switch.ini < /dev/null
#   cmp -l eep_a.bin eep_w.bin      expected: only byte 153 (octal 231 in
#                                   cmp's 1-based count = offset 98 hex): 0 -> 132 (5A)
