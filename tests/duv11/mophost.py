# open-simh-extended/tests/duv11/mophost.py  v1
# A minimal MOP down-line load host in Python for the DU11/DUV11 boot tests:
# it answers Request Program messages the way VMS's NCP/MOM does (as far as
# our earlier VMS tests showed), so that DEC's secondary and tertiary
# loaders (SECDUV.SYS, TERDUV.SYS; DECnet-11M kit files, never in the
# repository) can be run without a VMS load host:
#
#   program type 0 (secondary): the task image's L$BLDZ x 64 bytes in ONE
#       Memory Load with Transfer Address, loaded at address 6 and started
#       at 6 (VMS does this whatever the task's base address; see
#       docs/DMV11_switches_boot_design.md section 6);
#   program type 1 (tertiary) and 2 (system): Memory Loads of CHUNK bytes
#       from the task's base address L$BSA, each answered by a Request
#       Memory Load with the next load number, then a Parameter Load with
#       Transfer Address (no parameters) to L$BXFR.
#
# The files are RSX-11 task images without header (TKB /-HD, as DEC's loaders
# and our obj2tsk.py write them): label block 0 with L$BSA (offset 010),
# L$BLDZ (016, 32-word blocks), L$BXFR (350), L$BHRB (356, first image block).
#
# It connects to the simulator's ATTACH port (DDCMP messages without sync
# characters, as SIMH's synchronous devices send them) and checks the device
# type of every Request Program.
#
# usage: python3 -I mophost.py PORT SECONDARY TERTIARY SYSTEM [--devtype 2]
#                              [--chunk 256] [--timeout 60]
# Exit code 0 when the system's Parameter Load with Transfer Address went out.
import socket, struct, sys, time, argparse

DLE, ENQ, SOH = 0x90, 0x05, 0x81

def crc16(data, crc=0):
    for b in data:
        crc ^= b
        for _ in range(8):
            crc = (crc >> 1) ^ 0xA001 if crc & 1 else crc >> 1
    return crc

def maint(data):
    n = len(data)
    h = bytes([DLE, n & 0xFF, ((n >> 8) & 0x3F) | 0xC0, 0, 0, 1])
    return h + struct.pack('<H', crc16(h)) + data + struct.pack('<H', crc16(data))

class Line:
    def __init__(self, port):
        for i in range(120):
            try:
                self.s = socket.create_connection(('127.0.0.1', port), timeout=2)
                break
            except OSError:
                time.sleep(0.5)
        else:
            raise SystemExit("FAIL: cannot connect to port %d" % port)
        self.buf = b''
    def send(self, data):
        self.s.sendall(maint(data))
    def recv(self, timeout):
        """Next MOP message (data of a DDCMP maintenance message) or None."""
        end = time.time() + timeout
        while True:
            while self.buf and self.buf[0] not in (DLE, ENQ, SOH):
                self.buf = self.buf[1:]
            if len(self.buf) >= 8:
                h = self.buf[:8]
                if crc16(h) != 0:
                    raise SystemExit("FAIL: bad header CRC %s" % h.hex())
                if h[0] == ENQ:
                    self.buf = self.buf[8:]
                    continue
                n = h[1] | ((h[2] & 0x3F) << 8)
                if len(self.buf) >= 10 + n:
                    data = self.buf[8:8 + n]
                    if crc16(self.buf[8:10 + n]) != 0:
                        raise SystemExit("FAIL: bad data CRC")
                    self.buf = self.buf[10 + n:]
                    if h[0] == DLE:
                        return data
                    continue
            left = end - time.time()
            if left <= 0:
                return None
            self.s.settimeout(left)
            try:
                d = self.s.recv(4096)
            except socket.timeout:
                return None
            if not d:
                raise SystemExit("FAIL: connection closed")
            self.buf += d

def task(path):
    d = open(path, 'rb').read()
    w = lambda off: struct.unpack_from('<H', d, off)[0]
    bsa, ldz, xfr, hrb = w(0o10), w(0o16), w(0o350), w(0o356)
    img = d[hrb * 512:hrb * 512 + ldz * 64]
    return bsa, img, xfr

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('port', type=int)
    ap.add_argument('files', nargs=3)
    ap.add_argument('--devtype', type=int, default=2)
    ap.add_argument('--chunk', type=int, default=256)
    ap.add_argument('--timeout', type=float, default=60.0)
    a = ap.parse_args()
    line = Line(a.port)
    print("connected")
    done = set()
    end = time.time() + a.timeout
    while time.time() < end:
        m = line.recv(end - time.time())
        if m is None:
            break
        if m[0] != 8:
            print("  ignored MOP code %d: %s" % (m[0], m.hex()))
            continue
        print("Request Program: %s" % m.hex())
        if len(m) < 4 or m[1] != a.devtype or m[2] != 1 or m[3] > 2:
            raise SystemExit("FAIL: unexpected Request Program %s" % m.hex())
        pt = m[3]
        bsa, img, xfr = task(a.files[pt])
        if pt == 0:                                     # secondary: one message, at 6
            line.send(bytes([0, 0]) + struct.pack('<I', 6) + img + struct.pack('<I', 6))
            print("secondary loader sent: %d bytes at 6" % len(img))
            done.add(0)
            continue
        num, off = 0, 0
        while off < len(img):                           # Memory Loads
            part = img[off:off + a.chunk]
            line.send(bytes([2, num]) + struct.pack('<I', bsa + off) + part)
            r = None
            t = time.time() + 10.0
            while time.time() < t:
                r = line.recv(t - time.time())
                if r is None or r[0] == 10:
                    break
                print("  ignored during the load: %s" % r.hex())
            if r is None or r[0] != 10:
                raise SystemExit("FAIL: no Request Memory Load after load %d (program type %d)" % (num, pt))
            if r[1] != ((num + 1) & 0xFF):
                raise SystemExit("FAIL: Request Memory Load %s after load %d" % (r.hex(), num))
            num = (num + 1) & 0xFF
            off += a.chunk
        line.send(bytes([20, num, 0]) + struct.pack('<I', xfr))   # no parameters
        print("program type %d: %d bytes at %06o in %d loads, transfer address %06o" % (pt, len(img), bsa, num, xfr))
        done.add(pt)
        if pt == 2:
            print("PASS: system loaded and started")
            time.sleep(1)
            line.s.close()
            return
    raise SystemExit("FAIL: load incomplete, program types done: %s" % sorted(done))

main()
