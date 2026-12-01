# open-simh-extended/tests/help_audit/audit_run.py - v1 (HELP/SHOW audit driver; paths: build tree /home/claude/kmcvec, work dir /tmp/audit)
#
# For one audit binary (built with audit_dump.c):
#   1. dump the static device/MTAB description (SIM_AUDIT_DUMP),
#   2. per device run the simulator with a script that prints
#      HELP dev, HELP dev SET, HELP dev SHOW, HELP dev ATTACH in the
#      default configuration, then enables the device and prints
#      SHOW dev and SHOW dev <item> for every SHOW-able MTAB entry,
#      each section introduced by an "ECHO @@@tag" marker,
#   3. compare the MTAB tables with the printed text and write the
#      findings as JSON lines to /tmp/audit/out/<sim>.json.
#
# Usage: python3 -I audit_run.py <sim>

import json, os, re, subprocess, sys

def defs():
    """MTAB_* values as in sim_defs.h (MTAB_XTD = 1u << UNIT_V_RSV)."""
    txt = open("/home/claude/kmcvec/sim_defs.h").read()
    rsv = int(re.search(r"#define\s+UNIT_V_RSV\s+(\d+)", txt).group(1))
    x = 1 << rsv
    v = {"MTAB_XTD": x}
    for name, low in (("MTAB_VDV", 0o1), ("MTAB_VUN", 0o2), ("MTAB_VALR", 0o4),
                      ("MTAB_VALO", 0o10), ("MTAB_NMO", 0o20), ("MTAB_SHP", 0o200)):
        v[name] = low | x
    return v

D = defs()

def has(mask, bit):
    """MODMASK semantics: all bits of 'bit' present in mask."""
    return (mask & bit) == bit

def name_of(s):
    return s.split("=")[0].strip() if s else s

sim = sys.argv[1]
binp = "/tmp/audit/bin/" + sim
outd = "/tmp/audit/out"
os.makedirs(outd, exist_ok=True)
dump = "/tmp/audit/out/%s.dump" % sim
env = dict(os.environ, SIM_AUDIT_DUMP=dump)
subprocess.run([binp], env=env, cwd="/tmp/audit", timeout=60,
               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
devs = [json.loads(l) for l in open(dump)]

def run(script, tag):
    p = "/tmp/audit/work_%s_%s.ini" % (sim, tag)
    open(p, "w").write(script)
    try:
        r = subprocess.run([binp, p], cwd="/tmp/audit", timeout=40,
                           stdin=subprocess.DEVNULL, capture_output=True)
        return r.stdout.decode("latin-1"), r.returncode
    except subprocess.TimeoutExpired as e:
        return (e.stdout or b"").decode("latin-1") + "\n@@@TIMEOUT\n", -1

def sections(out):
    """Split the output at the @@@ markers; remember whether a marker
    started a new line (False = the text before it had no line end)."""
    res = {}
    parts = re.split(r"@@@(\S+)\n", out)
    # parts: [pre, tag1, text1, tag2, text2, ...]
    for i in range(1, len(parts), 2):
        res[parts[i]] = parts[i + 1]
    # line-end check: text immediately before each marker
    nl = {}
    for m in re.finditer(r"@@@(\S+)\n", out):
        nl[m.group(1)] = (m.start() == 0) or out[m.start() - 1] == "\n"
    return res, nl

findings = []
def F(dev, kind, detail):
    findings.append({"sim": sim, "dev": dev, "kind": kind, "detail": detail})

for d in devs:
    dn = d["dev"]
    mt = d["mtab"]
    # SHOW-able entries: pstring and (disp or simple modifier)
    shows = []
    for i, m in enumerate(mt):
        if m["p"] and (m["disp"] or not has(m["mask"], D["MTAB_XTD"])):
            shows.append(i)
    # make the device usable first: PDP-11 bus type, then ENABLE
    sc = ["ECHO @@@PRE"]
    if sim == "pdp11":
        ub = bool(d["flags"] & (1 << 16)); qb = bool(d["flags"] & (1 << 17))
        if ub and not qb:
            sc += ["SET CPU 11/70"]
        elif qb and not ub:
            sc += ["SET CPU 11/93"]
    if d["dis"] and d["disable"]:
        sc += ["SET %s ENABLE" % dn]
    sc += ["ECHO @@@HELP", "HELP %s" % dn,
          "ECHO @@@HELPSET", "HELP %s SET" % dn,
          "ECHO @@@HELPSHOW", "HELP %s SHOW" % dn,
          "ECHO @@@HELPATT", "HELP %s ATTACH" % dn]
    sc += ["ECHO @@@SHOWDEV", "SHOW %s" % dn]
    for i in shows:
        m = mt[i]
        xtd = has(m["mask"], D["MTAB_XTD"])
        devlvl = xtd and has(m["mask"], D["MTAB_VDV"])
        target = dn if devlvl else (dn + "0")
        sc += ["ECHO @@@SHOWITEM%d" % i, "SHOW %s %s" % (target, m["p"])]
    sc += ["ECHO @@@END", "EXIT", ""]
    out, rc = run("\n".join(sc), dn)
    sec, nl = sections(out)
    os.makedirs("%s/%s" % (outd, sim), exist_ok=True)
    open("%s/%s/%s.txt" % (outd, sim, dn), "w").write(out)
    if "END" not in sec:
        F(dn, "crash", "run did not reach the end (rc %s); last output: %s" % (rc, out[-300:]))
    if re.search(r"^\S+\s+disabled\s*$", sec.get("SHOWDEV", ""), re.M):
        F(dn, "audit_note", "device could not be enabled; SHOW item checks skipped: %r" % sec.get("PRE", "")[-200:])
    hset = sec.get("HELPSET", "")
    hshow = sec.get("HELPSHOW", "")
    hfull = sec.get("HELP", "")
    hatt = sec.get("HELPATT", "")
    setlines = [l for l in hset.splitlines() if l.lower().startswith("set ")]
    showlines = [l for l in hshow.splitlines() if l.lower().startswith("show ")]

    def listed(lines, nm):
        pat = re.compile(r"^\S+\s+\S+\s+%s(?=$|[\s={])" % re.escape(nm), re.I)
        return any(pat.search(l) for l in lines)

    # device level help routines
    if not d["help"]:
        F(dn, "no_device_help", "no help routine; HELP %s shows only the generated lists" % dn)
    if not d["description"]:
        F(dn, "no_description", "no description routine (SHOW DEVICES/HELP lack a title)")
    if d["attach"] and "No ATTACH help" in hatt or (d["attach"] and "attach commands" not in hatt):
        F(dn, "no_attach_help", "device can be attached but HELP %s ATTACH has no text" % dn)
    if d["ndeb"] and d["ndebdesc"] < d["ndeb"]:
        F(dn, "debug_no_desc", "%d of %d debug flags have no description" % (d["ndeb"] - d["ndebdesc"], d["ndeb"]))
    if d["nreg"] and d["nregnodesc"]:
        F(dn, "reg_no_desc", "%d of %d registers have no description" % (d["nregnodesc"], d["nreg"]))

    snames = {}
    pnames = {}
    for i, m in enumerate(mt):
        if m["m"]:
            snames.setdefault(name_of(m["m"]).upper(), []).append(i)
        if m["p"]:
            pnames.setdefault(name_of(m["p"]).upper(), []).append(i)

    for i, m in enumerate(mt):
        xtd = has(m["mask"], D["MTAB_XTD"])
        nmo = xtd and has(m["mask"], D["MTAB_NMO"])
        lvl = ("dev+unit" if has(m["mask"], D["MTAB_VDV"]) and has(m["mask"], D["MTAB_VUN"])
               else "dev" if has(m["mask"], D["MTAB_VDV"])
               else "unit" if xtd else "unit(simple)")
        tag = "%s (%s)" % (m["m"] or m["p"], lvl)
        # SET entry missing from HELP dev SET
        if m["m"]:
            nm = name_of(m["m"])
            if not listed(setlines, nm):
                F(dn, "help_set_missing", tag)
            if not m["h"]:
                F(dn, "set_no_help_text", tag)
        # SHOW entry missing from HELP dev SHOW
        if i in shows and m["disp"] and " " not in m["p"]:
            if not listed(showlines, name_of(m["p"])):
                F(dn, "help_show_missing", "%s (%s)" % (m["p"], lvl))
        # SET name and SHOW name of one entry differ
        if xtd and m["m"] and m["p"] and m["valid"] and m["disp"] and " " not in m["p"]:
            if name_of(m["m"]).upper() != name_of(m["p"]).upper():
                F(dn, "set_show_name_differ", "SET %s / SHOW %s" % (m["m"], m["p"]))
        # settable value that no SHOW entry of the same name displays
        if m["m"] and xtd and (has(m["mask"], D["MTAB_VALR"]) or has(m["mask"], D["MTAB_VALO"])):
            nm = name_of(m["m"]).upper()
            if not m["disp"] and nm not in pnames:
                F(dn, "set_value_not_showable", tag)
        # settable value shown only by a named SHOW (NMO)
        if m["m"] and m["disp"] and nmo and m["valid"]:
            F(dn, "setting_hidden_from_show", "%s: SHOW %s does not list it (MTAB_NMO)" % (tag, dn))
        # output checks of the named SHOW
        if i in shows and m["disp"]:
            txt = sec.get("SHOWITEM%d" % i)
            nxt = "SHOWITEM%d" % shows[shows.index(i) + 1] if shows.index(i) + 1 < len(shows) else "END"
            if txt is None:
                continue
            ok_nl = nl.get(nxt, True)
            if txt.strip() and not ok_nl:
                F(dn, "show_no_line_end", "SHOW ... %s -> %r" % (m["p"], txt[-80:]))
            body = txt.rstrip("\n")
            if (not nmo) and ("\n" in body) and not re.search(r"(Non-existent|Invalid|not attached|Unit not|Command not|disabled)", body, re.I):
                F(dn, "multiline_in_plain_show", "%s: %r" % (m["p"], body[:120]))
    # plain SHOW dev line end
    if sec.get("SHOWDEV") is not None:
        first_item = "SHOWITEM%d" % shows[0] if shows else "END"
        if not nl.get(first_item, True):
            F(dn, "show_dev_no_line_end", repr(sec["SHOWDEV"][-80:]))

with open("%s/%s.json" % (outd, sim), "w") as f:
    for x in findings:
        f.write(json.dumps(x) + "\n")
print(sim, len(devs), "devices,", len(findings), "findings")
