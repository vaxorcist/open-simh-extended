# open-simh-extended/tools/vmsimage/varrec.py  v1, 2026-12-17
# Prints RSX/Files-11 variable-length record files (count word, data, pad to even).
import sys
for fn in sys.argv[1:]:
    b=open(fn,'rb').read(); i=0; print('=====',fn)
    while i+2<=len(b):
        n=b[i]|b[i+1]<<8; i+=2
        if n==0xffff: break
        print(b[i:i+n].decode('latin-1').rstrip('\r\n')); i+=n+(n&1)
