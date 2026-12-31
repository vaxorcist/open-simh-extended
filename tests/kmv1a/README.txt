open-simh-extended/tests/kmv1a/README.txt  v1, 2026-12-31

kmvrom.py       makes PDP11/pdp11_kmv_rom.h from the assembled ROM source
xxdp_kmv.py     DEC's diagnostics VKMAC0, VKMBC0, VKMCA1 (needs a disk with XXDP V2.5)
kmv_line.py     two boards exchange messages: HDLC, asynchronous, monosync
                (kmvhost.mac: loader for the host, kmvline.mac: test firmware)
kmv_vax.py      MicroVAX I, II, 3900: DMA, timeout, interrupts, without an operating system

Environment: PDP11 (simulator), MACRO11 (macro11 assembler), XXDP (disk image)
