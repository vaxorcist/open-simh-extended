# open-simh-extended/tools/rx50/f11dir.py  v2, 2026-12-02 (v2: dead line removed; ODS-1 headers past the last file show as garbage entries, ignore them)
# Lists every file of a Files-11 ODS-1 or ODS-2 volume image (logical block
# order, 512-byte blocks) by walking the index file headers, and optionally
# extracts them.   python3 -I f11dir.py IMAGE [OUTDIR]
# The image is only read.  Names come from the file headers' ident areas
# (ODS-2: FI2 name; ODS-1: RAD50 name/type/version), so no directory walk is
# needed; the directory path of each file is not shown.
import sys, os, struct

def rad50(w):
    chars = " ABCDEFGHIJKLMNOPQRSTUVWXYZ$.%0123456789"
    return "".join(chars[(w // d) % 40] for d in (1600, 40, 1))

def blk(img, lbn):
    return img[lbn*512:(lbn+1)*512]

def map_runs(hdr, ods2):
    """Return a list of (lbn, count) from the header's map area."""
    mpoff = hdr[1] * 2
    runs = []
    if ods2:
        use = hdr[0x3a]                      # map words in use (FH2$B_MAP_INUSE)
        p, end = mpoff, mpoff + use * 2
        while p < end:
            w0 = struct.unpack_from("<H", hdr, p)[0]
            fmt = w0 >> 14
            if fmt == 0:
                p += 2; continue
            if fmt == 1:
                cnt = (w0 & 0xff) + 1
                lbn = ((w0 >> 8) & 0x3f) << 16 | struct.unpack_from("<H", hdr, p+2)[0]
                p += 4
            elif fmt == 2:
                cnt = (w0 & 0x3fff) + 1
                lbn = struct.unpack_from("<I", hdr, p+2)[0]
                p += 6
            else:
                cnt = ((w0 & 0x3fff) << 16 | struct.unpack_from("<H", hdr, p+2)[0]) + 1
                lbn = struct.unpack_from("<I", hdr, p+4)[0]
                p += 8
            runs.append((lbn, cnt))
    else:
        # ODS-1 map area: ext seg, ext rvn, ext fid(2w), CTSZ, LBSZ, USE, MAX, then pointers
        ctsz, lbsz, use = hdr[mpoff+6], hdr[mpoff+7], hdr[mpoff+8]
        p = mpoff + 10
        for _ in range(use // ((ctsz + lbsz) // 2)):
            hi, cnt = hdr[p], hdr[p+1]
            lbn = hi << 16 | struct.unpack_from("<H", hdr, p+2)[0]
            runs.append((lbn, cnt + 1))
            p += 4
    return runs

def main():
    img = open(sys.argv[1], "rb").read()[:409600]
    outdir = sys.argv[2] if len(sys.argv) > 2 else None
    home = blk(img, 1)
    ods2 = home[0x0d] == 2
    if ods2:
        ibmaplbn = struct.unpack_from("<I", home, 0x18)[0]
        ibmapsize = struct.unpack_from("<H", home, 0x20)[0]
        maxfiles = struct.unpack_from("<I", home, 0x1c)[0]
    else:
        ibmapsize = struct.unpack_from("<H", home, 0)[0]
        ibmaplbn = struct.unpack_from("<H", home, 4)[0] | struct.unpack_from("<H", home, 2)[0] << 16
        maxfiles = struct.unpack_from("<H", home, 6)[0]
    # Index file header (file 1) follows the index bitmap; its map gives
    # the other headers.
    h1 = blk(img, ibmaplbn + ibmapsize)
    idxruns = map_runs(h1, ods2)
    hlbns = []
    for lbn, cnt in idxruns:
        hlbns += range(lbn, lbn + cnt)
    # VBNs 1..(2+ibmapsize) of INDEXF are bootblock, home, bitmap; headers follow
    first = 2 + ibmapsize if ods2 else 2 + ibmapsize
    print("ODS-%d  index bitmap at %d size %d  maxfiles %d" % (2 if ods2 else 1, ibmaplbn, ibmapsize, maxfiles))
    for i, lbn in enumerate(hlbns[first:]):
        hdr = blk(img, lbn)
        if len(hdr) < 512 or hdr[0] == 0:
            continue
        fnum = struct.unpack_from("<H", hdr, 8 if ods2 else 2)[0]
        if fnum == 0:
            continue
        idoff = hdr[0] * 2
        if ods2:
            name = hdr[idoff:idoff+20].decode("latin1").rstrip()
            ext = hdr[idoff+0x78:idoff+0x78+66].decode("latin1").rstrip() if hdr[0] * 2 + 0x78 + 66 <= hdr[1]*2 else ""
            name = (name + ext).strip()
            efblk = struct.unpack_from("<HH", hdr, 0x14 + 8)
            eof = (efblk[0] << 16 | efblk[1])
            ffb = struct.unpack_from("<H", hdr, 0x14 + 12)[0]
            seg = struct.unpack_from("<H", hdr, 0x0a + 0)[0]
            extfid = struct.unpack_from("<H", hdr, 0x0e)[0]
            if struct.unpack_from("<H", hdr, 0x0c)[0] != 0:   # extension header (seg num != 0)
                pass
        else:
            n = struct.unpack_from("<5H", hdr, idoff)
            name = (rad50(n[0]) + rad50(n[1]) + rad50(n[2])).rstrip() + "." + rad50(n[3]).rstrip() + ";%d" % n[4]
            efblk = struct.unpack_from("<HH", hdr, 0x0e + 8)
            eof = (efblk[0] << 16 | efblk[1])
            ffb = struct.unpack_from("<H", hdr, 0x0e + 12)[0]
        runs = map_runs(hdr, ods2)
        size = sum(c for _, c in runs)
        print("  %5d  %-40s  alloc %4d  eofblk %4d ffb %3d  runs %s" % (fnum, name, size, eof, ffb, runs[:4]))
        if outdir and runs:
            os.makedirs(outdir, exist_ok=True)
            data = b"".join(img[l*512:(l+c)*512] for l, c in runs)
            safe = name.replace("/", "_")
            open(os.path.join(outdir, safe), "wb").write(data)

if __name__ == "__main__":
    main()
