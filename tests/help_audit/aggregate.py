# open-simh-extended/tests/help_audit/aggregate.py - v1 (HELP/SHOW audit summary; reads /tmp/audit/out)
#
# Merges /tmp/audit/out/<sim>.json of all simulators: the same device
# (same name and same finding) found in several simulators is reported
# once, with the list of simulators.  Adds one check that needs the raw
# output: SET options that HELP <dev> (the full device help) does not
# mention at all.  Writes /tmp/audit/summary.txt.

import collections, glob, json, os, re

SIMS = ["pdp11", "vax", "microvax1", "rtvax1000", "microvax2", "microvax2000",
        "microvax3100", "microvax3100e", "microvax3100m80", "infoserver100",
        "infoserver150vxt", "infoserver1000", "vaxstation3100m30",
        "vaxstation3100m38", "vaxstation3100m76", "vaxstation4000m60",
        "vaxstation4000vlc", "vax730", "vax750", "vax780", "vax8200", "vax8600"]

agg = collections.OrderedDict()
for sim in SIMS:
    p = "/tmp/audit/out/%s.json" % sim
    if not os.path.exists(p):
        continue
    for l in open(p):
        x = json.loads(l)
        k = (x["kind"], x["dev"], x["detail"])
        agg.setdefault(k, []).append(sim)
    # option names never mentioned in the full HELP <dev> text
    for l in open("/tmp/audit/out/%s.dump" % sim):
        d = json.loads(l)
        raw = "/tmp/audit/out/%s/%s.txt" % (sim, d["dev"])
        if not os.path.exists(raw):
            continue
        out = open(raw, encoding="latin-1").read()
        m = re.search(r"@@@HELP\n(.*?)@@@HELPSET\n", out, re.S)
        full = m.group(1) if m else ""
        for e in d["mtab"]:
            if not e["m"]:
                continue
            nm = e["m"].split("=")[0].strip()
            if not re.search(r"(?<![A-Za-z0-9])%s(?![A-Za-z0-9])" % re.escape(nm), full, re.I):
                k = ("not_in_device_help", d["dev"], nm)
                agg.setdefault(k, []).append(sim)

def simlist(s):
    vaxes = [x for x in s if x != "pdp11"]
    allvax = [x for x in SIMS if x != "pdp11"]
    out = []
    if "pdp11" in s:
        out.append("pdp11")
    if vaxes:
        out.append("all VAX" if len(vaxes) == len(allvax) else ",".join(vaxes))
    return "; ".join(out)

with open("/tmp/audit/summary.txt", "w") as f:
    bykind = collections.OrderedDict()
    for (kind, dev, det), s in agg.items():
        bykind.setdefault(kind, []).append((dev, det, s))
    for kind, items in bykind.items():
        f.write("\n== %s (%d)\n" % (kind, len(items)))
        for dev, det, s in sorted(items):
            f.write("  %-8s %-70s [%s]\n" % (dev, det[:70], simlist(s)))
print(open("/tmp/audit/summary.txt").read()[:200])
