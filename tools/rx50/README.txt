# open-simh-extended/tools/rx50/README.txt  v1, 2026-12-02
# Tools for the VAX 8200/8300 console and diagnostic RX50 floppy images
# (800 blocks of 512 bytes, logical block order; SIMH's CS0/CS1 images).
# They only read the images; run them with python3 -I on a copy.
#
#   rt11dir.py IMAGE [OUTDIR]   RT-11 volumes, also those written by VMS
#                               EXCHANGE (home block id DECVMSEXCHNG): the
#                               console floppies (BL-FG81x: BOOT58.EXE,
#                               VMB.EXE, CIBCA.BIN, *BOO.CMD, CONSOL.HLP)
#   f11dir.py IMAGE [OUTDIR]    Files-11 ODS-2 and ODS-1 volumes, listed
#                               from the index file headers: the diagnostic
#                               and utility floppies (BL-FG79x, FG80x, FG84x,
#                               FI09x; BL-FJ11x is ODS-1)
#   ka820eep.py IMAGE ...       decodes a KA820 EEPROM image (16384 bytes =
#                               two chips, 8192 = one; byte n is EEPROM
#                               location 2009 8000 + 2n): serial number, load
#                               server, VAXBI device type and revision, RCX50,
#                               console node and baud rate, F chip/cache,
#                               checksums, patch count, default boot devices
#                               and boot-code descriptors (KA820 TM
#                               EK-KA820-TM-003, appendix H)
#
# The KA820 EEPROM utility EBUCA (utility floppy BL-FG80x) saves its buffer
# as EEPROM.IMA and starts from the templates KAINIT.SYS (one EEPROM),
# KAINIT2.SYS (two) or KA825.SYS.  These files have exactly the layout of
# SIMH's EEPROM file (ATTACH KAn file), so a saved image can be attached:
#
#   python3 -I f11dir.py BL-FG80D.rx50 x80d          (extracts EEPROM.IMA;1)
#   head -c 16384 'x80d/EEPROM.IMA;1' > ka0_eeprom.bin
#   sim> ATTACH KA0 ka0_eeprom.bin                    (SET KA0 EEPROM=NOWRITE
#                                                      keeps it unchanged)
#
# Files extracted from the DEC floppies are DEC software: they stay out of
# the fork and the project.
