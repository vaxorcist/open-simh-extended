# open-simh-extended/tests/vds_8200/vds_run.py  v2
#
# Drives the VAX 8200 simulator through a VAX Diagnostic Supervisor (VDS)
# session booted from Ulli's SYSMAINT-APR-86.RK07 and prints the whole
# console dialogue (stdout).
#
# Usage:
#   python3 -I vds_run.py <vax8200 binary> <RK07 image copy> <script> [pre.ini]
#
#   <script>  a text file with one VDS command per line; empty lines and
#             lines starting with '#' are skipped.  Every command is sent
#             after the prompt "DS> " (or "COMMAND? " inside the autosizer's
#             manual section) has been seen.  Do not use it for commands
#             whose output contains "DS> " itself (EVSBA's LIST prints the
#             ATTACH lines it generates with "DS> " in front): use
#             evsba_size.py for the autosizer.
#   pre.ini   optional SIMH commands run before the ATTACH/BOOT, one per
#             line (e.g. nocatchup.ini, throttle.ini, debug settings);
#             lines starting with ';' are skipped.
#
# The run ends after the last command has been answered by a prompt (or
# after a 25 minute timeout per command); the simulator is then stopped
# with Ctrl-E and EXIT.  An environment variable TMPBI=1 is passed on to
# the simulator (it was used for temporary traces while the work was done).
#
# v2 (2026-12-02): moved into the notes branch; 25 minute timeout per
#                  command (EBKAX, EVSBA SIZE); TMPBI passed on.
# v1 (2026-12-01): first version (Claude's workspace).

import os
import sys
import pexpect

def main():
    binp, image, script = sys.argv[1], sys.argv[2], sys.argv[3]
    pre = sys.argv[4] if len(sys.argv) > 4 else None
    cmds = [l.rstrip("\n") for l in open(script)
            if l.strip() and not l.lstrip().startswith("#")]
    env = {"SDL_AUDIODRIVER": "dummy", "PATH": "/usr/bin:/bin"}   # no sound device
    if os.environ.get("TMPBI"):
        env["TMPBI"] = "1"
    child = pexpect.spawn(binp, encoding="latin-1", timeout=120, env=env)
    child.logfile_read = sys.stdout
    child.expect("sim> ")
    if pre:                                  # optional SIMH settings
        for l in open(pre):
            l = l.strip()
            if l and not l.startswith(";"):
                child.sendline(l)
                child.expect("sim> ")
    child.sendline("ATT HK0 " + image)
    child.expect("sim> ")
    child.sendline("BOOT HK0 /R5:10")        # R5 bit 4: diagnostic boot
    prompts = ["DS> ", r"COMMAND\? ", "sim> "]
    child.expect(prompts, timeout=300)       # first DS> after the boot
    for c in cmds:
        child.send(c + "\r")
        i = child.expect(prompts, timeout=1500)
        if i == 2:                           # simulator stopped
            break
    child.sendcontrol("e")                   # back to sim>
    try:
        child.expect("sim> ", timeout=10)
        child.sendline("EXIT")
        child.expect(pexpect.EOF, timeout=10)
    except pexpect.TIMEOUT:
        child.terminate(force=True)

if __name__ == "__main__":
    main()
