open-simh-extended/tests/vax6000_kdm70/README.txt  v1

KDM70 XMI disk controller on the vax6000 (docs/VAX6000_KDM70_design.md).
All tests need VMS V5.5's VMB.EXE (SET CPU VMB=file) and a copy of a
VMS V5.5 system disk; the paths in the files are workspace copies
(/tmp/v6k/...): adapt them.  Run from any directory:

  vax6000 boot.ini        6210: conversational boot from KDM0 (node B),
                          SHOW DEVICE, SYSGEN SHOW/ADAPTER, SHUTDOWN
  vax6000 data.ini        6220 SMP: full startup from KDM (node B), data
                          disk on KDMB (node 7): INITIALIZE, MOUNT, COPY,
                          DIFFERENCES, ANALYZE/DISK, BACKUP/VERIFY, SHUTDOWN;
                          a new empty data disk is created (attach -n)
  vax6000 save1.ini       SAVE while VMS runs from a KDM70 at node 3,
  vax6000 save2.ini       then RESTORE, DIRECTORY, SHUTDOWN

Expected: "*** SHUTDOWN COMPLETE seen ***" (boot, data, save2) and
"*** SAVED ***" (save1); data.ini also shows "Number of difference
records found: 0" and IDEST 20002 for both KDM70s.
