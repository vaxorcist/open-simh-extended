#!/usr/bin/env python3
# notes/tests/set_all_disabled/check.py  v2 (v2: SHOW ENABLED lists the enabled units)
# Checks SET ALL DISABLED and SHOW ENABLED on every simulator of a BIN directory.
# usage: check.py <BIN directory> [simulator ...]
# Per simulator it prints the devices that stay enabled, the messages, and
#   - whether SHOW ENABLED lists the same devices as SHOW -E DEVICES,
#   - whether, with only unit 0 of a disk or tape device enabled, SHOW ENABLED names that unit and no other,
#   - whether a console device that was enabled before is still enabled (also with -F),
#   - whether each device that was switched off can be enabled again.
import os, re, subprocess, sys, tempfile
CONSOLE = {'TTI', 'TTO', 'TTY', 'TT', 'CTY', 'CON', 'CONS', 'CSI', 'CSO', 'CS', 'TD', 'SLU', 'SIO',
           'INQ', 'KBD', 'KEY', 'PKB', 'FE', 'LK', 'VC', 'VA', 'VE', 'DZ'}

def run(sim, cmds):
    """Runs the commands from a file and returns the output."""
    with tempfile.TemporaryDirectory() as d:
        ini = os.path.join(d, 't.ini')
        open(ini, 'w').write('set env dummy=1\n' + '\n'.join(cmds) + '\nq\n')
        p = subprocess.run([sim, ini], cwd=d, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, timeout=60)
        return p.returncode, p.stdout.decode('latin1').replace('\r', '')

def between(out, a, b=None):
    out = out.split(a + '\n', 1)[1] if a + '\n' in out else ''
    return out.split(b + '\n', 1)[0] if b else out

def devs(txt):
    """Device names of a SHOW ENABLED listing: the lines that begin in column 1."""
    return [m[1] for m in re.finditer(r'^([A-Z][A-Z0-9-]*)(?=[ \t\n])', txt, re.M)]

path = sys.argv[1]
for s in sys.argv[2:] or sorted(os.listdir(path)):
    sim = os.path.abspath(os.path.join(path, s))
    if not os.path.isfile(sim): continue
    try:
        rc, o = run(sim, ['echo @0', 'show enabled', 'echo @1', 'set all disabled', 'echo @2', 'show enabled',
                          'echo @3', 'show -e devices', 'echo @4', 'set -f all disabled', 'echo @5', 'show enabled', 'echo @6'])
    except subprocess.TimeoutExpired:
        print(s, 'TIMEOUT'); continue
    before, after = devs(between(o, '@0', '@1')), devs(between(o, '@2', '@3'))
    force = devs(between(o, '@5', '@6'))
    msgs = [l for l in between(o, '@1', '@2').split('\n') if l.strip()]
    bad, one = [], []
    if after != devs(between(o, '@3', '@4')): bad.append('SHOW ENABLED lists other devices than SHOW -E DEVICES')
    lost = [d for d in before if d not in force or d not in after]
    con = [d for d in lost if d in CONSOLE]
    if con: bad.append('console-like names off: ' + ' '.join(con))
    # each device again, on its own
    fail = []
    cm = ['set all disabled']
    if 'XBI' in before: cm += ['set xbi enabled']
    if 'UBA' in lost: cm += ['set uba enabled']
    for d in lost: cm += ['set %s enabled' % d]
    rc, o = run(sim, cm + ['echo @7', 'show enabled', 'echo @8'])
    again = devs(between(o, '@7', '@8'))
    fail = [d for d in lost if d not in again]
    if fail: bad.append('not enabled again: ' + ' '.join(fail))
    # one unit of a device with several units: SHOW ENABLED must name it, and only it
    for d in [x for x in ('RQ', 'RP', 'RL', 'RK', 'TU', 'TQ', 'HK') if x in lost]:
        rc, o = run(sim, cm[:3 if 'XBI' in before else 2 if 'UBA' in lost else 1] +
                    ['set %s enabled' % d, 'set %s0 enabled' % d, 'echo @9', 'show enabled', 'echo @10'])
        t = between(o, '@9', '@10')
        units = re.findall(r'^ +(%s\d+) ' % d, t, re.M)
        if units != [d + '0'] or not re.search(r'^%s .*1 of \d+ units enabled' % d, t, re.M):
            bad.append('%s: units shown: %s' % (d, ' '.join(units) or 'none'))
        else: one.append(d)
    print('%-18s left: %s' % (s, ' '.join(after)))
    if force != after: print('   with -F left: ' + ' '.join(force))
    print('   single unit named: ' + ' '.join(one))
    for m in msgs: print('   msg: ' + m[:150])
    for b in bad: print('   ** ' + b)
