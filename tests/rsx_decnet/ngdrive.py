# open-simh-extended/tests/rsx_decnet/ngdrive.py  v6 (2026-11-29; v6: comment on the addresses names the fixed KMC and DMP vectors; v5: KDZ with 2 lines (Ulli: two lines per multiline device; 28 lines left RCP1 without space for its routing database); v4: KG-11 answered Yes (the saved answer; the repeated Section 4 offers D=N); v3: KMC and DMP vectors below 520 (RSX V$$CTR), NET Section 4 repeated with NETGEN's defaults as its warning recommends; v2: waits for the end of the startup procedure before typing NETGEN, and accepts the end only after NETGEN's own header; answers the startup's date prompt with RETURN; <EOS> may be followed by several spaces; section headers have two spaces before a one-digit number and are looked for in all output since the last answer; speeds kept within NETGEN's range (DU: 9600 at most); stops when a question comes four times in a row; 04.06 names no line: the last named line)
#
# Runs DECnet-RSX NETGEN (V4.05, [137,10]NETGEN.CMD) on Ulli's RSX-11M-PLUS
# V4.6 image in restore mode: every saved answer is kept, only NET Section 3
# (the system lines) is answered again, because its answers must always be
# given in full (Network Generation and Installation Guide AA-H225E-TC,
# 4.4.3, 5.3, question 06.04).
#
#   usage: python3 -I ngdrive.py SIMULATOR INI LOGFILE
#
# - Runs the simulator with INI in the current directory, boots RQ0 and waits
#   for the privileged MCR prompt of the startup.
# - Types @DU0:[137,10]NETGEN and answers each question:
#     * rules in ANSWERS (regular expressions on the question text, first match
#       wins); Section 3 answers come from LINES below;
#     * a question in Section 3 that no rule covers stops the run (exit 2),
#       so no line gets a guessed answer;
#     * outside Section 3, a question with a default ("D=") that no rule
#       covers gets the default (in restore mode the saved answer), and is
#       listed as such at the end; one without a default stops the run.
# - Ends when NETGEN returns to MCR (">" prompt after "@ <EOF>").
# Everything the console prints goes to LOGFILE.
import re, sys, time, pexpect

sim, ini, logfile = sys.argv[1], sys.argv[2], sys.argv[3]

# ---------------------------------------------------------------- the lines
# Addresses from SIMH's autoconfiguration of the new pdp11.ini (SHOW CPU
# IOSPACE): DU 160040/370 (2), DUP 160070/410 (4: DUP0/1 for the DUP driver,
# DUP2/3 for the KDP), DMC 160150/450 (4: DMC0/1 DMC11, DMC2/3 DMR11),
# DZ 160220/510 (2 boards = 16 lines, for the KDZ), KDP 160250 (KMC0 for
# the KDP, KMC1 160260 for the KDZ), DMP 160440 (2).  The KMC and DMP vectors
# are set in pdp11.ini (SET KDP VECTOR=160: 160/170; SET DMP VECTOR=210:
# 210/220), because this RSX knows no vector from 520 on (V$$CTR=520).
DDMS = ["DMC", "DMP", "DU", "DUP", "KDP", "KDZ"]
CTRL = {                                  # controllers: [(CSR, vector, priority)]
    "DMC": [(0o160150, 0o450, 5), (0o160160, 0o460, 5),
            (0o160170, 0o470, 5), (0o160200, 0o500, 5)],
    "DMP": [(0o160440, 0o210, 5), (0o160450, 0o220, 5)],   # fixed: SET DMP VECTOR=210
    "DU":  [(0o160040, 0o370, 4), (0o160050, 0o400, 4)],
    "DUP": [(0o160070, 0o410, 5), (0o160100, 0o420, 5)],
    "KDP": [(0o160250, 0o160, 5)],                          # KMC0, fixed: SET KDP VECTOR=160
    "KDZ": [(0o160260, 0o170, 5)],                          # KMC1
}
NLINES = {"KDP": 2, "KDZ": 2}             # lines on a multiplexer controller (Ulli: 2 each)
UNITCSR = {                               # unit CSRs of the secondary devices
    "KDP-0-0": 0o160110, "KDP-0-1": 0o160120,          # DUP2, DUP3
    "KDZ-0-0": 0o160220,                               # DZ board 0 (lines 0, 1)
}
SPEED = {"DMC": 56000, "DMP": 56000, "DU": 9600,    # NETGEN offers 9600 at most for the DU
         "DUP": 9600,
         "KDP": 9600, "KDZ": 9600}
MODEM = {"KDP": "Y", "KDZ": "Y"}          # 04.05/04.06 as in the old NETGEN;
                                          # the other devices: N

def o(v):
    return "%o" % v

def dev_of(q):
    """The DDM name a Section 3 question is about (DMC-1, KDP-0-1, DUP ...)."""
    m = re.search(r"\b(DMC|DMP|DUP|DU|KDP|KDZ)(-\d+(?:-\d+)?)?(?![A-Z0-9])", q)   # "DMCs" yes, "DUP11" no
    return (m.group(1), (m.group(1) + m.group(2)) if m and m.group(2) else None) if m else (None, None)

ddm_queue = list(DDMS)
cur = (None, None)                        # the last line a question named

def speed(ddm, q):
    """The line speed for ddm, kept within the range NETGEN offers (R:lo.-hi.)."""
    m = re.search(r"R:(\d+)\.-(\d+)\.", q)
    v = SPEED[ddm]
    if m:
        v = max(int(m.group(1)), min(int(m.group(2)), v))
    return str(v)

def section3(num, q):
    """Answer for a NET Section 3 question, or None."""
    global cur
    ddm, name = dev_of(q)
    if ddm is None and num in ("04.05", "04.06"):         # these name no line: the
        ddm, name = cur                                    # line asked about last
    elif ddm is not None and name is not None:
        cur = (ddm, name)
    if num == "01.00":                                   # Device Driver Process name
        return ddm_queue.pop(0) if ddm_queue else ""
    if ddm is None:
        return None
    if num == "02.00":                                   # how many controllers
        return str(len(CTRL[ddm]))
    if num == "02.01":                                   # all at the same priority
        return "Y" if len(set(c[2] for c in CTRL[ddm])) == 1 else "N"
    if num == "02.02":                                   # that priority
        return o(CTRL[ddm][0][2])
    if num == "02.03":                                   # all at the same speed
        return "Y"
    if num == "02.04":
        return speed(ddm, q)
    if num == "02.05":                                   # all full duplex
        return "Y"
    if num == "03.00":                                   # lines on a multiplexer
        return str(NLINES[ddm])
    if name is None:
        return None
    k = int(name.split("-")[1])                          # controller number
    if num == "03.01":
        return o(CTRL[ddm][k][0])
    if num == "03.02":
        return o(CTRL[ddm][k][1])
    if num == "03.03":
        return o(CTRL[ddm][k][2])
    if num == "04.00":
        return "FULL"
    if num == "04.01":
        return speed(ddm, q)
    if num == "04.03":                                   # unit CSR (KDP DUP, KDZ DZ)
        return o(UNITCSR[name]) if name in UNITCSR else None
    if num in ("04.05", "04.06"):
        return MODEM.get(ddm, "N")
    if num == "04.07":                                   # state ON at network load
        return "Y"
    if num == "05.00":                                   # multipoint
        return "N"
    return None

# ------------------------------------------------------- the other questions
ANSWERS = [
    (r"01\.00 Do you want to see the NETGEN notes", "N"),
    (r"02\.00 Target system device", "DU0:"),
    (r"03\.00 Listing/map device", ""),
    (r"04\.00 UIC Group Code for NETGEN output", "5"),
    (r"05\.00 Do you want to perform a component mode", "N"),
    (r"06\.0[01] Do you wish to use (these|the later set of) saved responses", "Y"),
    (r"06\.03 Do you want to display these saved responses", "Y"),
    (r"06\.04 Do you want to change these saved responses", "Y"),
    (r"06\.05 Have you performed a SYSGEN since", "N"),
    (r"07\.00 User ID", "ALL SYNC DEVICES 29-NOV-26"),
    (r"08\.00 Is this generation to be a dry run", "N"),
    (r"11\.00 Should old files be deleted", "N"),
    (r"03\.00 Does the target system have a KG-11", "Y"),   # saved answer (KG-11 used for CRC)
]

# ---------------------------------------------------------------- the dialog
log = open(logfile, "w")
p = pexpect.spawn(sim, [ini], encoding="latin-1", timeout=10,
                  env={"SDL_AUDIODRIVER": "dummy", "PATH": "/usr/bin:/bin", "TERM": "dumb"})
p.logfile_read = log
buf = ""

def read_quiet(secs, limit):
    """Collect output until it has been quiet for secs (at most limit s)."""
    global buf
    end = time.time() + limit
    while time.time() < end:
        try:
            p.expect(r".+", timeout=secs)
            buf += p.after
        except pexpect.TIMEOUT:
            return
        except pexpect.EOF:
            raise SystemExit("simulator ended")

p.expect(">>>", timeout=60)
p.send("BOOT RQ0\r")
# the startup procedure (network start, queues) ends with "@ <EOF>" and a prompt
end = time.time() + 900
while time.time() < end:
    read_quiet(5, 30)
    if re.search(r"Please enter time and date.*\[S\]:\s*$", buf[-200:]):
        p.send("\r")                     # take the default date and time
        buf += "\n"
        continue
    if re.search(r"QUE BAP0:/AS:BATCH\s*>@ <EOF>\s*>?\s*$", buf[-300:]):
        break
else:
    raise SystemExit("startup did not end")
read_quiet(5, 30)
buf = ""
p.send("\r")
read_quiet(4, 30)
buf = ""
p.send("@DU0:[137,10]NETGEN\r")
started = False

section = ""
repeated3 = False
repeated4 = False
defaults_taken = []
last_key, repeats = None, 0
PROMPT = re.compile(r"(?s)>\*?\s*(\d\d\.\d\d)?\s*([^>]*?)\[[^\[\]]*\]\s*(\[[^\[\]]*\])?\s*:\s*$")
start = time.time()
while True:
    read_quiet(3, 3600)
    tail = buf[-1500:]
    for h in re.findall(r"(NET|DEC|PSI) - Section\s+(\d+)", buf):   # all output since the last answer
        section = "%s %s" % h
    if "CEX System Generation Procedure" in tail or "NET - Section" in tail:
        started = True
    if started and re.search(r"@ <EOF>\s*>\s*$", tail):
        print("NETGEN ended after %d s" % (time.time() - start))
        break
    # end-of-section / break questions
    if re.search(r"<(EOS|BRK)>\s+Do you want to:.*\[S\]:\s*$", tail, re.S):
        if section == "NET 3" and not repeated3 and "R-Repeat" in tail:
            ans, repeated3 = "R", True
        elif section == "NET 4" and not repeated4 and "R-Repeat" in tail:
            ans, repeated4 = "R", True         # NETGEN's warning after Section 3
        else:
            ans = ""
        print("[%s] EOS -> %r" % (section, ans)); sys.stdout.flush()
        buf = ""
        p.send(ans + "\r")
        continue
    m = PROMPT.search(tail)
    if not m:
        continue                         # long silence without a prompt: work going on
    num = m.group(1) or ""
    lines = [l for l in tail.split("\n") if l.strip()]
    q = " ".join(lines[-3:])
    ans = None
    if section == "NET 3" and repeated3:
        ans = section3(num, q)
        if ans is None:
            print("STOP: no rule for Section 3 question:\n" + "\n".join(lines[-4:]))
            sys.exit(2)
    if ans is None:
        for rx, a in ANSWERS:
            if re.search(rx, q):
                ans = a
                break
    if ans is None:
        if "D=" in q or "D:" in q:
            ans = ""
            defaults_taken.append((section, lines[-1].strip()))
        else:
            print("STOP: no rule and no default:\n" + "\n".join(lines[-4:]))
            sys.exit(2)
    print("[%s] %s -> %r" % (section, lines[-1].strip()[:110], ans)); sys.stdout.flush()
    key = (section, lines[-1].strip())
    repeats = repeats + 1 if key == last_key else 1   # the same question in a row
    last_key = key
    if repeats > 3:                      # NETGEN keeps refusing the answer
        print("STOP: the same question a fourth time")
        sys.exit(3)
    buf = ""
    p.send(ans + "\r")

print("Defaults taken outside the rules:")
for s, l in defaults_taken:
    print("  [%s] %s" % (s, l))
p.sendcontrol("e")
p.expect(">>>", timeout=10)
p.send("exit\r")
p.expect(pexpect.EOF, timeout=20)
log.close()
