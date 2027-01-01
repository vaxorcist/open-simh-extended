# open-simh-extended/tools/make_three_blowers.py  v2 (2027-01-01; v2: switching delays as chosen by Ulli)
# VAX-11/780 system sounds: three slightly different blowers, made from the
# recordings of one VAX-11/750 blower (sound/default_cpu).
#   python3 make_three_blowers.py <dir of default_cpu> <output dir>
# The output directory must exist; preview.wav (power on, 22 s running, power
# off) is written beside it.  <dir of default_cpu> is sound/default_cpu of the
# branch integration, the result is sound/vax780 there.
# Each blower has its own speed (pitch), level, timbre, position in the loop
# and switching time, so the three beat against each other like real ones.
import sys, wave
import numpy as np
SRC, OUT = sys.argv[1], sys.argv[2]
FS = 44100
TURNS = 4                       # the new loop is 4 times as long as the old one (17 s)
#          speed  gain   tilt (dB/octave about 300 Hz)  phase (of the loop)  on (s)  off (s)
BLOWERS = [(1.000, 1.00,  0.0, 0.00, 0.000, 0.000),
           (0.979, 0.92, -0.7, 0.37, 0.015, 0.010),
           (1.017, 0.86,  0.6, 0.71, 0.025, 0.015)]
RMS_DB = -14.0                  # level of the running loop (one blower: about -16)

def rd(n):
    w = wave.open('%s/%s.wav' % (SRC, n)); assert w.getparams()[:3] == (1, 2, FS)
    return np.frombuffer(w.readframes(w.getnframes()), '<i2') / 32768.0
def wr(n, x):
    w = wave.open('%s/%s.wav' % (OUT, n), 'wb'); w.setparams((1, 2, FS, 0, 'NONE', ''))
    d = np.random.default_rng(1).triangular(-1, 0, 1, len(x))
    w.writeframes(np.clip(np.round(x * 32767 + d), -32768, 32767).astype('<i2').tobytes()); w.close()
def tilt(f, db):
    return 10 ** (db * np.clip(np.log2(np.maximum(f, 20) / 300.0), -4, 5) / 20)
def resample(x, r, db):         # one-shot: speed r, tilt
    n = int(len(x) / r); y = np.interp(np.arange(n) * r, np.arange(len(x)), x)
    pad = 4096; Y = np.fft.rfft(np.concatenate([y, np.zeros(pad)]))
    return np.fft.irfft(Y * tilt(np.fft.rfftfreq(n + pad, 1 / FS), db), n + pad)[:n]

run, start, stop = rd('running'), rd('starting'), rd('stopping')
N = len(run) * TURNS

def loop(r, db, ph):            # exactly periodic in N: every partial moves to the nearest bin of r times its frequency
    X = np.fft.rfft(run); k = np.arange(len(X)); q = np.round(k * TURNS * r).astype(int)
    ok = (q > 0) & (q < N // 2); Y = np.zeros(N // 2 + 1, complex)
    np.add.at(Y, q[ok], X[ok] * TURNS)
    Y *= tilt(np.fft.rfftfreq(N, 1 / FS), db)
    return np.roll(np.fft.irfft(Y, N), int(ph * N))
loops = [g * loop(r, db, ph) for r, g, db, ph, on, off in BLOWERS]
mix = sum(loops); scale = 10 ** (RMS_DB / 20) / np.sqrt((mix ** 2).mean())

# The mixer starts the loop 50 ms before the starting sound ends, so the
# end of the starting sound is the beginning of the loop: no phase jump.
FADE = int(.20 * FS); LEAD = int(.05 * FS)
E = max(int(on * FS) + int(len(start) / r) for r, g, db, ph, on, off in BLOWERS) + LEAD
beg = np.zeros(E)
for (r, g, db, ph, on, off), lp in zip(BLOWERS, loops):
    s = g * resample(start, r, db); o = int(on * FS); e = o + len(s)
    c = np.linspace(0, np.pi / 2, FADE)
    s[-FADE:] *= np.cos(c); beg[o:e] += s
    t = np.arange(e - FADE, E); l = lp[(t - (E - LEAD)) % N]; l[:FADE] *= np.sin(c); beg[t] += l

# Power off: the blowers let go one after the other.
L = max(int(off * FS) + int(len(stop) / r) for r, g, db, ph, on, off in BLOWERS)
end = np.zeros(L)
for (r, g, db, ph, on, off), lp in zip(BLOWERS, loops):
    s = g * resample(stop, r, db); o = int(off * FS); end[o:o + len(s)] += s
    if o:
        c = np.linspace(0, 1, int(.01 * FS)); l = lp[:o].copy(); l[:len(c)] *= c; l[-len(c):] *= c[::-1]; end[:o] += l
end[-int(.05 * FS):] *= np.linspace(1, 0, int(.05 * FS))

def soft(x):                    # the relay clicks would go over full scale
    a = np.abs(x); k = .75
    return np.where(a > k, np.sign(x) * (k + (.97 - k) * np.tanh((a - k) / (.97 - k))), x)
wr('starting', soft(beg * scale)); wr('running', soft(mix * scale)); wr('stopping', soft(end * scale))

# Preview as the simulator plays it: power on, 17 s + 5 s running (over the seam), power off
a, m, b = soft(beg * scale), soft(mix * scale), soft(end * scale)
M = np.concatenate([m, m[:5 * FS]]); P = np.zeros(E - LEAD + len(M) + len(b)); P[:E] = a
f = np.linspace(0, 1, LEAD); P[E - LEAD:E] = a[-LEAD:] * (1 - f) + M[:LEAD] * f
q = E - LEAD + len(M) - int(.15 * FS); P[E:q] = M[LEAD:LEAD + q - E]
P[q:q + int(.15 * FS)] += M[q - E + LEAD:q - E + LEAD + int(.15 * FS)] * np.linspace(1, 0, int(.15 * FS)); P[q:q + len(b)] += b
wr('../preview', np.clip(P[:q + len(b)], -1, 1))
db = lambda x: 20 * np.log10(np.sqrt((x ** 2).mean()) + 1e-12)
print('loop %.2f s, step at the seam %.4f, 99.9%% of steps %.4f' % (N / FS, abs(m[0] - m[-1]), np.quantile(abs(np.diff(m)), .999)))
for n, x in (('starting', a), ('running', m), ('stopping', b)): print(n, '%.2f s  peak %.2f  rms %.1f dB, over .75: %.3f%%' % (len(x) / FS, abs(x).max(), db(x), 100 * (abs(x) > .75).mean()))
w = FS // 4; print('level per 0.25 s:', ' '.join('%.0f' % db(m[i:i + w]) for i in range(0, len(m) - w, w)))
w=FS//20; print('start', ' '.join('%.0f' % db(a[i:i + w]) for i in range(0, len(a) - w, w))); print('stop', ' '.join('%.0f' % db(b[i:i + w]) for i in range(0, len(b) - w, w)))
