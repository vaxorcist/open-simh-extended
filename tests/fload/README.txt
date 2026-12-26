tests/fload/README.txt v1, 2026-12-26 - FLOAD of the vax780 (patches 49 and 50)

mkrt11rx.py    makes an RX01 console floppy image in RT-11 format from files:
               mkrt11rx.py OUT.rx1 VOLUME DD-MMM-YY NAME.EXT=file [...]
lastsector.py  known issue 255: a file up to the last sector of the floppy is
               loaded unchanged and reported ("LOAD DONE, ..."), a file whose
               directory entry goes past the end is refused:
               lastsector.py <vax780>
