# open-simh-extended/tests/vds_8200/slu_echo_test.py  v1 (2026-12-02)
# Starts the vax8200 simulator with slu_echo.ini, connects to the SLU telnet
# port 2501 (line 0 = KA0's SLU1), sends a text and checks that the VAX
# program echoes it.  Usage (in this directory): python3 -I slu_echo_test.py <vax8200 binary>
import socket, subprocess, sys, time
sim = subprocess.Popen([sys.argv[1], "slu_echo.ini"], stdin=subprocess.DEVNULL,
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       env={"SDL_AUDIODRIVER": "dummy", "PATH": "/usr/bin:/bin"})
time.sleep(2)
s = socket.create_connection(("127.0.0.1", 2501), timeout=10)
time.sleep(1)
banner = s.recv(4096)                                   # telnet options, banner
msg = b"Hello KA820 SLU1!"
s.sendall(msg)
got = b""
end = time.time() + 10
while msg not in got and time.time() < end:
    try:
        got += s.recv(4096)
    except socket.timeout:
        break
s.close()
sim.terminate()
out = sim.communicate()[0].decode("latin-1")
print("banner:", banner[-60:])
print("echo  :", got)
print("PASS" if msg in got else "FAIL")
print(out[-400:])
