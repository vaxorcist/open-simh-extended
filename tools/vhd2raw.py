# open-simh-extended/tools/vhd2raw.py  v1, 2026-12-17
# Converts a dynamic VHD (as SIMH writes them: footer "conectix" at offset 0
# and at the end, dynamic header "cxsparse" at 512) into a raw image of
# 512-byte logical blocks, written as a sparse file (unallocated VHD blocks
# stay holes).  The input is only read.
# Used for Ulli's VMS system disks (VMS047_1.R81, VMS055.R82) before
# reading them with tools/rx50/f11dir.py.  DEC software in such images stays
# out of the fork and the project.
# Usage:  python3 -I vhd2raw.py IN.vhd OUT.raw
import sys, struct

def main():
    src, dst = sys.argv[1], sys.argv[2]
    f = open(src, "rb")
    foot = f.read(512)
    if foot[:8] != b"conectix":
        sys.exit("no VHD footer at offset 0")
    cur_size = struct.unpack_from(">Q", foot, 0x30)[0]        # virtual disk size
    dtype = struct.unpack_from(">I", foot, 0x3c)[0]           # 3 = dynamic
    if dtype != 3:
        sys.exit("disk type %d, only dynamic (3) handled" % dtype)
    dynoff = struct.unpack_from(">Q", foot, 0x10)[0]
    f.seek(dynoff)
    dyn = f.read(1024)
    if dyn[:8] != b"cxsparse":
        sys.exit("no dynamic header")
    batoff = struct.unpack_from(">Q", dyn, 0x10)[0]
    nbat = struct.unpack_from(">I", dyn, 0x1c)[0]
    bsize = struct.unpack_from(">I", dyn, 0x20)[0]
    bmapbytes = ((bsize // 512 + 7) // 8 + 511) // 512 * 512  # sector bitmap, padded to sectors
    f.seek(batoff)
    bat = struct.unpack(">%dI" % nbat, f.read(4 * nbat))
    out = open(dst, "wb")
    used = 0
    for i, ent in enumerate(bat):
        if ent == 0xffffffff:
            continue
        f.seek(ent * 512 + bmapbytes)
        data = f.read(bsize)
        if data.count(0) == len(data):
            continue
        out.seek(i * bsize)
        out.write(data)
        used += 1
    out.truncate(cur_size)
    out.close()
    print("%s: %d bytes virtual, %d of %d blocks of %d bytes allocated" % (dst, cur_size, used, nbat, bsize))

if __name__ == "__main__":
    main()
