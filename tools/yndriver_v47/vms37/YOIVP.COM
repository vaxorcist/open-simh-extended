$! YOIVP.COM  v1 (2026-12-31): installation test of the KMS11-X.25 software on VMS V3.7
$!   P1 = controller (default YOA).  The test is that of DEC's YO$IVP.COM (VMS V5): the
$!   same commands on all 8 lines, and a comparison with DEC's expected output.
$ IF P1 .EQS. "" THEN P1 = "YOA"
$ OLD = F$LOGICAL("SYS$DISK") + F$DIRECTORY()
$ SET DEFAULT SYS$SYSROOT:[SYSTEST]
$ CRLF[0,8] = 13
$ CRLF[8,8] = 10
$ BL = "                                                                "
$! Expected output: the ASSIGN lines with the name of the controller, then DEC's file
$ OPEN/WRITE F YOEXPECT.TMP
$ N = 0
$E1:
$ WRITE F CRLF,CRLF,"ASSIGN ",P1,N,":",BL
$ N = N + 1
$ IF N .LT. 8 THEN GOTO E1
$ OPEN/READ G YORESULT.DAT
$E2:
$ READ/END=E3 G REC
$ WRITE F REC
$ GOTO E2
$E3:
$ CLOSE G
$ CLOSE F
$! The commands of the test
$ OPEN/WRITE F YORUN.COM
$ WRITE F "$ RUN YOTEST.EXE"
$ N = 0
$R0:
$ WRITE F "ASSIGN ",P1,N,":"
$ N = N + 1
$ IF N .LT. 8 THEN GOTO R0
$ OPEN/READ G YOCMDS.DAT
$R1:
$ READ/END=R2 G REC
$ WRITE F REC
$ GOTO R1
$R2:
$ CLOSE G
$ CLOSE F
$ COPY SYS$SYSTEM:X25.TSK IVPFIRM.TSK
$ @YORUN
$ ON WARNING THEN GOTO BAD
$ DIFFERENCES/OUTPUT=YODIF.DIF YOTEST.DAT YOEXPECT.TMP
$ IF $SEVERITY .NE. 1 THEN GOTO BAD
$ DELETE YOTEST.DAT;*,YOEXPECT.TMP;*,YODIF.DIF;*,IVPFIRM.TSK;*,YORUN.COM;*
$ WRITE SYS$OUTPUT "The KMS11 X.25 Link Level Software has tested successfully."
$ GOTO DONE
$BAD:
$ WRITE SYS$OUTPUT "The KMS11 X.25 Link Level Software has NOT tested successfully."
$ WRITE SYS$OUTPUT "See SYS$SYSROOT:[SYSTEST]YODIF.DIF, YOTEST.DAT and YOEXPECT.TMP"
$DONE:
$ SET DEFAULT 'OLD'
