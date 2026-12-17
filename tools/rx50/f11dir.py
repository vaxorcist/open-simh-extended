# open-simh-extended/tools/rx50/f11dir.py  v4, 2026-12-17 (v4: known issue number corrected to 206; v3: any image size (system disks too, raw; SIMH VHD files first through tools/vhd2raw.py), headers checked by checksum and file number (no garbage entries, no stop on BL-FH67K: known issue 206), header VBN from the home block (cluster size > 1), extension headers followed, optional name filter; v2: dead line removed)
# Lists every file of a Files-11 ODS-1 or ODS-2 volume image (logical block
# order, 512-byte blocks: RX50 floppies, raw disk images) by walking the index
# file headers, and optionally extracts them.  The image is only read.
# Names come from the file headers' ident areas (ODS-2: FI2 name; ODS-1:
# RAD50 name/type/version), so no directory walk is needed; the directory of
# each file is not shown.  Headers whose checksum or file number does not
# match are skipped (unused headers keep old data).  ODS-2 extension headers
# (of the index file and of every file) are followed; ODS-1 ones are not.
# A SIMH VHD disk (header "conectix") must first be converted:
#   python3 -I tools/vhd2raw.py VMS047_1.R81 v47.raw
# Usage:  python3 -I f11dir.py IMAGE [OUTDIR [PATTERN]]
#   OUTDIR   extract the listed files into it ("-" = list only)
#   PATTERN  case-insensitive part of the file name; only those files
import sys, os, struct

def rad50(w):
    chars = " ABCDEFGHIJKLMNOPQRSTUVWXYZ$.%0123456789"
    return "".join(chars[(w // d) % 40] for d in (1600, 40, 1))

class Vol:
    def __init__(self, path):
        self.f = open(path, "rb")
        self.home = self.blk(1)
        self.ods2 = self.home[0x0d] == 2
        if self.ods2:
            self.ibmaplbn = struct.unpack_from("<I", self.home, 0x18)[0]
            self.ibmapsize = struct.unpack_from("<H", self.home, 0x20)[0]
            self.ibmapvbn = struct.unpack_from("<H", self.home, 0x16)[0]   # H2$W_IBMAPVBN
        else:
            self.ibmapsize = struct.unpack_from("<H", self.home, 0)[0]
            self.ibmaplbn = (struct.unpack_from("<H", self.home, 4)[0]
                             | struct.unpack_from("<H", self.home, 2)[0] << 16)
            self.ibmapvbn = 3                                             # ODS-1: fixed

    def blk(self, lbn, n=1):
        self.f.seek(lbn * 512)
        return self.f.read(512 * n)

    @staticmethod
    def valid(hdr):
        """Header checksum (sum of words 0..254 == word 255) and sane offsets."""
        if len(hdr) < 512 or hdr[0] == 0 or hdr[0] > hdr[1]:
            return False
        s = sum(struct.unpack_from("<255H", hdr, 0)) & 0xffff
        return s == struct.unpack_from("<H", hdr, 510)[0]

    def runs(self, hdr):
        mpoff = hdr[1] * 2
        out = []
        if self.ods2:
            use = hdr[0x3a]
            p, end = mpoff, mpoff + use * 2
            while p < end:
                w0 = struct.unpack_from("<H", hdr, p)[0]
                fmt = w0 >> 14
                if fmt == 0:
                    p += 2; continue
                if fmt == 1:
                    cnt = (w0 & 0xff) + 1
                    lbn = ((w0 >> 8) & 0x3f) << 16 | struct.unpack_from("<H", hdr, p+2)[0]; p += 4
                elif fmt == 2:
                    cnt = (w0 & 0x3fff) + 1
                    lbn = struct.unpack_from("<I", hdr, p+2)[0]; p += 6
                else:
                    cnt = ((w0 & 0x3fff) << 16 | struct.unpack_from("<H", hdr, p+2)[0]) + 1
                    lbn = struct.unpack_from("<I", hdr, p+4)[0]; p += 8
                out.append((lbn, cnt))
        else:
            ctsz, lbsz, use = hdr[mpoff+6], hdr[mpoff+7], hdr[mpoff+8]
            p = mpoff + 10
            for _ in range(use // ((ctsz + lbsz) // 2)):
                hi, cnt = hdr[p], hdr[p+1]
                out.append((hi << 16 | struct.unpack_from("<H", hdr, p+2)[0], cnt + 1)); p += 4
        return out

    def ext_fnum(self, hdr):
        """ODS-2 extension header file number (0 = none)."""
        if not self.ods2:
            return 0
        return struct.unpack_from("<H", hdr, 0x0e)[0] | hdr[0x13] << 16

    def fnum(self, hdr):
        if self.ods2:
            return struct.unpack_from("<H", hdr, 8)[0] | hdr[0x0d] << 16
        return struct.unpack_from("<H", hdr, 2)[0]

def main():
    if len(sys.argv) < 2:
        sys.exit("usage: python3 -I f11dir.py IMAGE [OUTDIR|- [PATTERN]]")
    v = Vol(sys.argv[1])
    if v.blk(0, 1)[:8] == b"conectix":
        sys.exit("SIMH VHD file: convert it first with tools/vhd2raw.py")
    outdir = sys.argv[2] if len(sys.argv) > 2 and sys.argv[2] != "-" else None
    pat = sys.argv[3].lower() if len(sys.argv) > 3 else ""
    # index file: header 1 right after the index bitmap; collect all its runs
    hlbn = v.ibmaplbn + v.ibmapsize
    ih = v.blk(hlbn)
    idx = v.runs(ih)
    # follow index file extension headers (they are in the index file itself:
    # header of file n is at VBN ibmapvbn + ibmapsize + n - 1, resolved through idx)
    def vbn2lbn(vbn):
        for l, c in idx:
            if vbn <= c:
                return l + vbn - 1
            vbn -= c
        return None
    def header(n):
        lbn = vbn2lbn(v.ibmapvbn + v.ibmapsize + n - 1)
        return v.blk(lbn) if lbn is not None else b""
    e = v.ext_fnum(ih)
    while e:
        h = header(e); idx += v.runs(h); e = v.ext_fnum(h)
    nhdr = sum(c for _, c in idx) - v.ibmapsize - v.ibmapvbn + 1
    print("ODS-%d  index bitmap at %d size %d  headers %d" % (2 if v.ods2 else 1, v.ibmaplbn, v.ibmapsize, nhdr))
    for n in range(1, nhdr + 1):
        hdr = header(n)
        if not v.valid(hdr) or v.fnum(hdr) != n:
            continue
        if v.ods2 and struct.unpack_from("<H", hdr, 4)[0] != 0:      # FH2$W_SEG_NUM: extension header
            continue
        idoff = hdr[0] * 2
        if v.ods2:
            name = hdr[idoff:idoff+20].decode("latin1").rstrip()
            if idoff + 0x78 + 66 <= hdr[1] * 2:
                name += hdr[idoff+0x78:idoff+0x78+66].decode("latin1").rstrip()
            name = name.strip()
            hi, lo = struct.unpack_from("<HH", hdr, 0x14 + 8)
            eof = hi << 16 | lo
        else:
            w = struct.unpack_from("<5H", hdr, idoff)
            name = (rad50(w[0]) + rad50(w[1]) + rad50(w[2])).rstrip() + "." + rad50(w[3]).rstrip() + ";%d" % w[4]
            hi, lo = struct.unpack_from("<HH", hdr, 0x0e + 8)
            eof = hi << 16 | lo
        if pat and pat not in name.lower():
            continue
        r = v.runs(hdr)
        e = v.ext_fnum(hdr)
        while e:
            h = header(e)
            if not v.valid(h):
                break
            r += v.runs(h); e = v.ext_fnum(h)
        print("  %6d  %-44s alloc %6d  eofblk %6d" % (n, name, sum(c for _, c in r), eof))
        if outdir and r:
            os.makedirs(outdir, exist_ok=True)
            data = b"".join(v.blk(l, c) for l, c in r)
            open(os.path.join(outdir, name.replace("/", "_")), "wb").write(data)

if __name__ == "__main__":
    main()
