# open-simh-extended/tests/loopback/l5_vh.py  v4 (2026-12-01; v4: the simulator runs freely (GO, Ctrl-E) while the client sends; v3: the connection is taken before the first character; v2: reads 32 FIFO entries, the self-test codes come first)
# Test of the DHU11 (VH) maintenance modes automatic echo (01) and remote
# loopback (11): a TCP client on line 0 sends a character; with automatic
# echo it comes back to the client and reaches the program's FIFO, with
# remote loopback it comes back but does not reach the FIFO; with local
# loopback (10) the line's input is ignored.
#   python3 -I l5_vh.py BINDIR   (prints ALL PASS or SOME FAIL)
import socket, sys, time, pexpect

B = sys.argv[1]
PORT = 4170
LNCTRL = {"warmup": 0o004, "echo": 0o104, "remote": 0o304, "local": 0o204, "normal": 0o004}

def prog(mode):
    """Words of: select line 0, LPR 8 bits, LNCTRL mode, BR ."""
    w = [0o012737, 0, 0o160500, 0o012737, 0o30, 0o160504,
         0o012737, LNCTRL[mode], 0o160510, 0o777]
    return "".join("dep %o %o\r" % (0o1000 + 2*i, v) for i, v in enumerate(w))

# read RBUF 32 times into 3000-3076: the FIFO also holds the self-test codes
READ = "".join("dep %o %o\r" % (0o1100 + 2*i, v) for i, v in enumerate(
    [0o012700, 0o3000, 0o012701, 32, 0o013720, 0o160502, 0o077103, 0]))

sim = pexpect.spawn(B + "/pdp11", encoding="latin-1", timeout=20)
sim.expect("sim>")
for c in ["set cpu 11/70", "set vh enable", "reset",
          "attach vh line=0,%d;notelnet" % PORT]:
    sim.send(c + "\r"); sim.expect("sim>")
cl = socket.create_connection(("127.0.0.1", PORT)); cl.settimeout(2)
sim.send(prog("normal") + "go 1000\r"); time.sleep(1.5)
sim.sendcontrol("e"); sim.expect("Simulation stopped"); sim.expect("sim>")
sim.send(READ + "dep pc 1100\rgo\r"); sim.expect("HALT instruction"); sim.expect("sim>")  # drain the self-test codes
ok = True
for mode, ch, want_echo, want_fifo in [("echo", b"X", True, True),
                                       ("remote", b"Y", True, False),
                                       ("local", b"Z", False, False),
                                       ("normal", b"W", False, True)]:
    sim.send(prog(mode) + "go 1000\r")      # run freely, as in real use
    time.sleep(1.0)
    cl.sendall(ch)
    time.sleep(1.5)
    try:
        echo = cl.recv(10)
    except socket.timeout:
        echo = b""
    sim.sendcontrol("e"); sim.expect("Simulation stopped"); sim.expect("sim>")
    sim.send(READ + "dep pc 1100\rgo\r"); sim.expect("HALT instruction"); sim.expect("sim>")
    sim.send("ex 3000-3076\r"); sim.expect("sim>")
    words = [int(x, 8) for x in __import__("re").findall(r":\s+(\d+)", sim.before)]
    hits = [w for w in words if (w & 0o100000) and not (w & 0o070000) and (w & 0o377) == ch[0]]
    rbuf = hits[0] if hits else 0
    fifo = bool(hits)
    res = (echo == ch) == want_echo and fifo == want_fifo
    ok &= res or mode == "warmup"
    print("%-7s sent %s: echo %-5r FIFO %06o -> %s" % (mode, ch.decode(), echo, rbuf, "PASS" if res else "FAIL"))
sim.send("exit\r")
print("ALL PASS" if ok else "SOME FAIL")
