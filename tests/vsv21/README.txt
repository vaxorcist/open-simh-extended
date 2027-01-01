open-simh-extended/tests/vsv21/README.txt  v1, 2027-01-01

actest.c          39 checks of the HD63484 model (hd63484.c): examples of Hitachi's manual,
                  and drawing commands compared with each other
xxdp_vsv.py       DEC's diagnostic CZVSWB0 (XXDP name ZVSWB0), automatic tests
xxdp_vsv_op.py    its operator tests: NVRAM, test pictures, keyboard, pointing device
mkfont.py         makes PDP11/pdp11_vsv_font.h from the X Window System's public domain
                  font 6x10 (looks for the package's files in the directory x/)

Needed: Python with pexpect, tests/xxdp, a disk with XXDP V2.5, an X display (Xvfb
is enough), xdotool for the operator tests.

Environment: PDP11 (simulator), XXDP (disk image), DISPLAY

    PDP11=~/open-simh-extended/BIN/pdp11 XXDP=~/xxdp.dsk DISPLAY=:0 python3 xxdp_vsv.py
