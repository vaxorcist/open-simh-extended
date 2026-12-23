open-simh-extended/tests/vax6000_kdm70/README.txt  v3 (v3: noxbi.ini, an XMI-only system, known issue 236; v2: tape.ini, tape90.ini, tqtb.ini: the tape side)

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
  vax6000 tape.ini        6210, full startup from KDM0, two TA81s on KDMT
                          (MUA0, MUA1, new tape files): INITIALIZE, BACKUP,
                          BACKUP/LIST, restore (/NEW_VERSION), DIFFERENCES,
                          BACKUP/VERIFY, SHUTDOWN
  vax6000 tape90.ini      the same with TA90s (MUA0, MUA1234), KDM70 at
                          node 3
  vax6000 tqtb.ini        KDMT (MUA0), TQ (MUB0) and the KLESI-B TB (MUC0)
                          in one VMS: INITIALIZE, BACKUP/VERIFY,
                          BACKUP/LIST on each, SHUTDOWN
  vax6000 noxbi.ini       boot.ini without any VAXBI: KDB and UBA disabled,
                          SET XBI DISABLED (no DWMBA in the XMI); VMS V5.5
                          boots, SHOW/ADAPTER without VAXBI adapters,
                          SHUTDOWN (2026-12-23: passed)
  The tape tests write their tapes to /tmp/kt (create it first).

Expected: "*** SHUTDOWN COMPLETE seen ***" (boot, data, save2, tape,
tape90, tqtb, noxbi) and
"*** SAVED ***" (save1); data.ini also shows "Number of difference
records found: 0" and IDEST 20002 for both KDM70s.
