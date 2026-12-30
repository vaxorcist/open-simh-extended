# notes/tests/small_memory/boot.py  v1
# Boots a VMS disk copy with a given memory size, logs in and runs SHOW MEMORY.
# usage: boot.py <sim> <size> <disk file> <unit>:<type> <BOOT command> <commands before, separated by ;> [par]
#   par: conversational boot with MINIMUM.PAR; REB=1 in the environment: OPCCRASH at the end
import pexpect,sys,time,shutil,os
sim,mem,disk,typ,boot,pre=sys.argv[1:7]; par=len(sys.argv)>7
d='d_%s_%s'%(sim,mem); os.makedirs(d,exist_ok=True); shutil.copy(disk,d+'/s.dsk'); os.chmod(d+'/s.dsk',0o644)
unit=typ.split(':')[0]; t=typ.split(':')[1]
L=pre.split(';')+['set cpu '+mem,'set '+unit+' '+t]+['att '+unit+' s.dsk','show cpu memory',boot]
open(d+'/i.ini','w').write('\n'.join(L)+'\n')
c=pexpect.spawn(os.path.abspath(os.path.join(os.environ.get('SIMHBIN','BIN'),sim)),['i.ini'],cwd=d,timeout=60,encoding='latin1'); c.logfile_read=open(d+'/log','w')
r='?'
if par:
    c.expect('SYSBOOT> '); c.send('USE MINIMUM.PAR\r'); c.expect('SYSBOOT> '); c.send('CONTINUE\r')
while 1:
    i=c.expect(['(?i)job terminated','sim> ',r'(?i)(date and time|enter date)[^\n]*:',pexpect.TIMEOUT,'(?i)bugcheck',pexpect.EOF],timeout=60)
    if i==2: c.send('30-DEC-1982 10:00\r'); continue
    break
print('=====',sys.argv[1:], ['BOOTED','sim>','','timeout','bugcheck','eof'][i])
if i==0:
    c.send('\r'); 
    try:
        c.expect('Username:',timeout=40); c.send('SYSTEM\r'); c.expect('Password:'); c.send(os.environ.get('VMSPW','')+'\r')
        c.expect(r'\$ ?',timeout=60); c.send('SHOW MEMORY\r'); c.expect(r'dynamic|Paging|PAGEFILE',timeout=40); print(c.before[-700:].replace('\r',''))
        if len(sys.argv)>7 and sys.argv[7]=='reb' or os.environ.get('REB'):
            time.sleep(2); c.send('RUN SYS$SYSTEM:OPCCRASH\r'); print('reboot:',c.expect(['Rebooting',pexpect.TIMEOUT,'sim> '],timeout=60),c.expect(['Version V3.7',pexpect.TIMEOUT,'sim> '],timeout=60))
    except Exception as e: print('login:',type(e).__name__)
c.close(force=True)
print(''.join(open(d+'/log').read().replace('\r','')[-250:]) if i else '')
