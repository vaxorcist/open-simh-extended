open-simh-extended/tests/vax8800_primary/README.txt  v1

Tests of SET CPU PRIMARY (vax8800, 2026-12-19; docs/VAX8840_design.md
section 7).  Run from any directory: vax8800 <file>.ini

  scp.ini          SET/SHOW CPU PRIMARY for each model, wrong values
  v55_8840.ini     VMS V5.5, VAX 8840, PRIMARY=3 (copy of the V5.5 disk)
  v55_8800r.ini    VMS V5.5, VAX 8800, PRIMARY=RIGHT
  v47_8800r.ini    VMS V4.7 multiprocessing, VAX 8800, PRIMARY=RIGHT;
                   its steps are in st5/ (absolute paths /tmp/t88/st5:
                   adapt them); st5/s3.ini needs the SYSTEM password of
                   the disk copy in place of <password>

The disk paths (/tmp/t88/...) and the VMB file (/home/claude/vms/
vmb88.exe, the 8800 console's VMB.EXE: DEC software, not in the fork)
are those of the workspace; tests always run on copies of the disks.
