# open-simh-extended/tools/rx50/rt11dir.py  v2, 2026-12-02 (v2: also volumes written by VMS EXCHANGE, id DECVMSEXCHNG)
# Lists the RT-11 directory of an RX50 image (800 blocks of 512 bytes in
# logical block order) and optionally extracts files.
#   python3 -I rt11dir.py IMAGE [OUTDIR]
# The image is read only.  Detection: RT-11 home block (block 1, "DECRT11A"
# at offset 0760), directory segments from block 6 (or the home block's
# first-segment word).  Also tries an interleaved layout if the plain one has
# no valid directory, and reports which one was used.
import sys, os, struct

def rad50(w):
    """Decode one RAD50 word into 3 characters."""
    chars = " ABCDEFGHIJKLMNOPQRSTUVWXYZ$.%0123456789"
    s = ""
    for d in (1600, 40, 1):
        c = (w // d) % 40
        s += chars[c] if c < len(chars) else "?"
    return s

def deinterleave(data):
    """RX50 physical order (track 0 first, 2:1 interleave, 6-sector track skew)
    to logical block order, as the RQDX maps it: logical track t lives on
    physical track (t+1)%80, sector = interleave(sector)+skew."""
    out = bytearray(len(data))
    for lbn in range(800):
        lt, ls = divmod(lbn, 10)
        isec = (ls * 2 + (1 if ls >= 5 else 0)) % 10   # 2:1 interleave
        psec = (isec + lt * 2) % 10                      # track-to-track skew
        pt = (lt + 1) % 80
        off = (pt * 10 + psec) * 512
        out[lbn*512:(lbn+1)*512] = data[off:off+512]
    return bytes(out)

def listdir(img):
    """Return (entries, firstseg) or None.  entries: (name, start, length, status)."""
    home = img[512:1024]
    first = struct.unpack_from("<H", home, 0o724)[0] or 6
    if first > 790:
        return None
    entries = []
    seg = 1
    seen = set()
    while seg and seg not in seen and len(seen) < 32:
        seen.add(seg)
        blk = first + (seg - 1) * 2
        d = img[blk*512:(blk+2)*512]
        if len(d) < 1024:
            return None
        nseg, nxt, high, extra, start = struct.unpack_from("<5H", d, 0)
        if nseg == 0 or nseg > 31 or extra > 64:
            return None
        esz = 14 + extra
        off = 10
        blkno = start
        while off + esz <= 1024:
            st = struct.unpack_from("<H", d, off)[0]
            if st & 0o4000:      # end of segment
                break
            n = struct.unpack_from("<3H", d, off + 2)
            ln = struct.unpack_from("<H", d, off + 8)[0]
            name = (rad50(n[0]) + rad50(n[1])).rstrip() + "." + rad50(n[2]).rstrip()
            entries.append((name, blkno, ln, st))
            blkno += ln
            off += esz
        seg = nxt
    return entries

def main():
    path = sys.argv[1]
    outdir = sys.argv[2] if len(sys.argv) > 2 else None
    raw = open(path, "rb").read()
    raw = raw[:409600]
    vid = raw[512+0o760:512+0o760+8]
    layout = "logical"
    img = raw
    ent = listdir(img) if vid in (b"DECRT11A", b"DECVMSEX") else None
    if ent is None:
        img = deinterleave(raw)
        if img[512+0o760:512+0o760+8] in (b"DECRT11A", b"DECVMSEX"):
            ent = listdir(img)
            layout = "physical"
    if ent is None:
        print("no RT-11 directory found (home block id %r)" % vid)
        return
    vol = img[512+0o730:512+0o730+12].decode("ascii", "replace")
    own = img[512+0o744:512+0o744+12].decode("ascii", "replace")
    print("layout %s  volume id %r  owner %r" % (layout, vol, own))
    for name, start, ln, st in ent:
        kind = "PERM" if st & 0o2000 else ("EMPTY" if st & 0o1000 else "TENT" if st & 0o400 else "?%o" % st)
        if kind == "EMPTY":
            print("  <empty>       start %4d  len %4d" % (start, ln))
            continue
        print("  %-12s  start %4d  len %4d  %s" % (name, start, ln, kind))
        if outdir and kind == "PERM":
            os.makedirs(outdir, exist_ok=True)
            open(os.path.join(outdir, name), "wb").write(img[start*512:(start+ln)*512])

if __name__ == "__main__":
    main()
