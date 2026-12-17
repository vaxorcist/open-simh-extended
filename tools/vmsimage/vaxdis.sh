#!/bin/sh
# open-simh-extended/tools/vmsimage/vaxdis.sh  v1, 2026-12-17
# Disassembles a byte range of a file with SIMH's VAX disassembler:
#   vaxdis.sh FILE START END   (hex file offsets; addresses printed = offsets)
F="$1"; S="$2"; E="$3"
cp "$F" /tmp/vaxdis.bin
printf 'set cpu 64m\nload /tmp/vaxdis.bin 0\nex -m %s-%s\nexit\n' "$S" "$E" > /tmp/vaxdis.ini
SDL_AUDIODRIVER=dummy ${VAXSIM:-BIN/vax8200} /tmp/vaxdis.ini < /dev/null 2>/dev/null | grep -E '^[0-9A-F]+:'
