# open-simh-extended/tools/rx50/ka820eep.py  v2, 2026-12-02 (v2: device names shown in reading order: the EEPROM keeps ddnu as a longword, low byte first)
# Decodes a KA820 EEPROM image of 16384 (two chips) or 8192 bytes (one chip):
# byte n is the EEPROM location 2009 8000 + 2n, the layout of EBUCA's
# EEPROM.IMA / KAINITx.SYS files and of SIMH's ATTACH KAn file.
# Field positions: KA820 Technical Manual EK-KA820-TM-003, appendix H.
#   python3 -I ka820eep.py IMAGE [IMAGE ...]
import sys, struct

def b(e, addr):
    """EEPROM byte at VAX address addr (2009 8000 + 2n)."""
    n = (addr - 0x20098000) >> 1
    return e[n] if n < len(e) else None

def bytes_at(e, addr, cnt):
    return bytes(b(e, addr + 2 * i) or 0 for i in range(cnt))

def le(e, addr, cnt):
    return int.from_bytes(bytes_at(e, addr, cnt), "little")

BAUD = {0x30: 150, 0x31: 300, 0x32: 600, 0x33: 1200, 0x34: 2400,
        0x35: 4800, 0x36: 9600, 0x37: 19200}

def ddnu(x):
    s = x[::-1].decode("latin1")                      # longword, low byte first
    return repr(s) if any(c < " " or c > "~" for c in s) else s

def decode(path):
    e = open(path, "rb").read()
    print("=== %s (%d bytes)" % (path, len(e)))
    print("  test constants  8000/8002 %02X %02X  8154 %02X  81FC/81FE %02X %02X"
          % (b(e, 0x20098000), b(e, 0x20098002), b(e, 0x20098154),
             b(e, 0x200981FC), b(e, 0x200981FE)), end="")
    if len(e) >= 16384:
        print("  chip 2 end %s" % bytes_at(e, 0x2009FFF8, 4).hex())
    else:
        print()
    print("  serial number   %r" % bytes_at(e, 0x20098024, 10).decode("latin1"))
    print("  load server     %s" % "-".join("%02X" % c for c in bytes_at(e, 0x20098038, 6)))
    print("  user bytes 8130 %s" % bytes_at(e, 0x20098130, 8).hex())
    print("  BI selftest t/o %08X" % le(e, 0x20098158, 4))
    dt = le(e, 0x20098168, 2); rev = le(e, 0x2009816C, 2)
    print("  BI device type  %04X   revision %04X = CPU rev %d, patch rev %d, no secondary %d"
          % (dt, rev, rev >> 11, (rev >> 1) & 0x3FF, rev & 1))
    r = b(e, 0x20098176)
    print("  RCX50 byte      %02X (self-test %s)" % (r, "disabled" if r & 0x10 else "enabled"))
    print("  console node    %d   UART0 %02X = %s baud" % (b(e, 0x20098178) & 0xF, b(e, 0x2009817C),
          BAUD.get(b(e, 0x2009817C), "?")))
    f = b(e, 0x2009817E)
    print("  817E            %02X (F chip %s, cache %s)" % (f, "off" if f & 1 else "on", "off" if f & 4 else "on"))
    print("  CS checksum     %s" % bytes_at(e, 0x200981D0, 5)[::-1].hex())
    print("  boot code cksum %08X" % le(e, 0x20098200, 4))
    print("  patches cksum   %08X  CAM start %02X  count %d"
          % (le(e, 0x20098A00, 4), b(e, 0x20098A08), le(e, 0x20098A0A, 2)))
    if len(e) >= 16384:
        print("  default boot    %s   default T/M boot %s"
              % (ddnu(bytes_at(e, 0x2009C000, 4)), ddnu(bytes_at(e, 0x2009C008, 4))))
        for i in range(10):
            d = bytes_at(e, 0x2009C010 + 0x10 * i, 8)
            if any(d):
                print("  descriptor %s    %s  (%s)" % ("ABCDEFGHIJ"[i], d.hex(), ddnu(d[2:4])))

for p in sys.argv[1:]:
    decode(p)
