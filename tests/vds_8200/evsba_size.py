# open-simh-extended/tests/vds_8200/evsba_size.py  v2 (2026-12-02; v2: optional
# settings .ini as third argument, as vds_run.py)
#
# The VAX Diagnostic Supervisor's autosizer EVSBA on the VAX 8200: boots
# the supervisor from a copy of Ulli's SYSMAINT-APR-86.RK07, runs EVSBA's
# manual section with SIZE (full sizing, no QUICK flag), ATTACH, EXIT, then
# SHOW DEVICE, and prints the console dialogue.
#
# Usage:  python3 -I evsba_size.py <vax8200 binary> <RK07 image copy> [pre.ini]
#
#   pre.ini   optional SIMH commands run before the ATTACH/BOOT, one per
#             line (lines starting with ';' are skipped), e.g. eeprom.ini
#             to attach a saved KA820 EEPROM image
#
# Expected (2026-12-02, patch 36): no machine check; SHOW DEVICE lists
# _KA0 KA820 "K-bytes of Main Memory=4096. BI Node Number (HEX)=00000002",
# _TCA0, _TCB0, _TCC0 SLU (the KA820's serial lines 1-3), _DW0 DWBUA, the
# Unibus devices and _DUB KDB50 at node 4 with DUB0-3.  Before patch 36
# SIZE ended in a machine check (known issue 159).  About 5 minutes.
# The script waits for "COMMAND? " and "End of run" instead of "DS> "
# because EVSBA's output contains "DS> " lines (the generated ATTACH
# commands).

import sys
import pexpect

binp, image = sys.argv[1], sys.argv[2]
c = pexpect.spawn(binp, encoding="latin-1", timeout=1500,
                  env={"SDL_AUDIODRIVER": "dummy", "PATH": "/usr/bin:/bin"})
c.logfile_read = sys.stdout
c.expect("sim> ")
c.sendline("set clock nocatchup")            # guest time as on the real CPU
c.expect("sim> ")
if len(sys.argv) > 3:                        # optional SIMH settings
    for l in open(sys.argv[3]):
        l = l.strip()
        if l and not l.startswith(";"):
            c.sendline(l)
            c.expect("sim> ")
c.sendline("ATT HK0 " + image)
c.expect("sim> ")
c.sendline("BOOT HK0 /R5:10")
c.expect("DS> ")
c.send("LOAD EVSBA.EXE\r")
c.expect("DS> ")
c.send("START /SECTION:MANUAL\r")
for cmd in ["SIZE", "ATTACH", "EXIT"]:
    c.expect(r"COMMAND\? ")
    c.send(cmd + "\r")
c.expect("End of run")
c.expect("DS> ")
c.send("SHOW DEVICE\r")
c.expect("DS> ")
c.sendcontrol("e")
c.expect("sim> ")
c.sendline("EXIT")
c.expect(pexpect.EOF)
