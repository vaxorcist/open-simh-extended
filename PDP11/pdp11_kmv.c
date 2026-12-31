/* open-simh-extended/PDP11/pdp11_kmv.c  v1

   pdp11_kmv.c: KMV1A programmable communications controller simulator

   Copyright (c) 2026, Ulli and Claude (Anthropic)

   Permission is hereby granted, free of charge, to any person obtaining a
   copy of this software and associated documentation files (the "Software"),
   to deal in the Software without restriction, including without limitation
   the rights to use, copy, modify, merge, publish, distribute, sublicense,
   and/or sell copies of the Software, and to permit persons to whom the
   Software is furnished to do so, subject to the following conditions:

   The above copyright notice and this permission notice shall be included in
   all copies or substantial portions of the Software.

   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
   THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
   IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
   CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

   kmv          KMV1A (KMV11-A, M7500) programmable communications controller (Q-bus)

   31-Dec-26    Ulli    Initial implementation

   The KMV1A is a computer on a Q-bus module: a DCT11 (T-11) microprocessor
   with 32 KB of RAM and 8 KB of ROM, a uPD7201 serial controller for one
   line, an 8254 timer and an 8255 port chip.  The host loads firmware, which
   is PDP-11 code, into the RAM and starts it; that firmware does the line
   protocol.  This simulator therefore executes the PDP-11 code of the board.

   The ROM holds the root firmware: initialization, loading and starting,
   self-test, and tests for the host's diagnostics.  DEC's is not here; the
   one in pdp11_kmv_rom.mac is new code with the documented functions and
   the kernel routines that DEC's application firmware calls.

   Sources

     KMV1A User's Guide (EK-KMV1A-UG-002)
     KMV11 Programmable Communications Controller Technical Manual (EK-KMV11-TM-001)
     KMV1A-S Installation Guide (EK-KMV1A-IG-001)
     DCT11-AA User's Guide (EK-DCT11-UG), T-11 Engineering Specification Rev. E
     NEC uPD7201 Technical Manual (July 1983)
     listings of DEC's diagnostics CVKMA, CVKMB and CVKMC

   Q-bus registers of each KMV1A (20 bytes, octal): SEL0 to SEL16, a dual port
   RAM.  Bit 14 of SEL0 (master clear) halts the DCT11, which then restarts in
   the ROM.  All others belong to the firmware.  Vectors: V and V+4, BR4.

   Addresses of the DCT11 (octal)

     000000-077777   RAM
     100000-100036   SEL0-SEL16, DMA data and addresses, scratch words
     110000-110016   7201
     120000-120016   8254
     130000-130016   8255
     140000          Q-bus interrupts
     160000-177777   ROM; power-up 172000, restart 172004

   Time

   Everything on the board is counted in clocks of its 6912 kHz oscillator.
   The simulator runs as many as fit the time that passes for the host's CPU,
   or a number for each instruction of the CPU (SET KMV RATE).

   Drivers wait for the board with loops that read a register a number of
   times (DEC's UWDRIVER for VMS: 100 times).  On a simulated CPU, that is
   many times faster than the real one, these are over too early.  But on a
   real Q-bus each access takes its time, however fast the CPU, and the board
   goes on meanwhile.  So does this one: it runs KMV_QBCYC clocks for each
   access and gives them back afterwards, up to a limit: loading firmware takes
   hundreds of thousands of accesses.

   After the start of the firmware UWDRIVER sends its first request without
   asking whether the firmware is ready.  DEC's needs more than 20 ms to set up
   its buffers, and a request before it has enabled the interrupt is lost.  So
   the first write after the start also gives the firmware the time to do
   that, at most KMV_START.

   Programs also rely on the time between two of their own requests: DEC's
   installation test of UWDRIVER configures the line and sends data at once,
   which the firmware refuses while it is still configuring.  Therefore the
   board runs for KMV_BOOST instructions after each access at least as fast,
   compared to the CPU, as with a CPU of 1 MIPS.  It waits afterwards until
   the time has caught up.

   Lines

   Between simulators a line carries what those of the KMS11, DUP11 and DPV11
   do: with bit oriented protocols each frame is a packet (its bytes and the
   frame check sequence, without flags and inserted zeros); with byte oriented
   ones the bytes with some sync characters before each message; in
   asynchronous mode the characters.
*/

#if defined (VM_VAX)                                    /* VAX version */
#include "vax_defs.h"
extern int32 int_req[IPL_HLVL];
#define DEV_RDX         16
#else                                                   /* PDP-11 version */
#include "pdp11_defs.h"
extern int32 int_req[IPL_HLVL];
#endif

#include "sim_tmxr.h"
#include "pdp11_kmv_rom.h"

extern t_stat (*iodispR[IOPAGESIZE >> 1]) (int32 *dat, int32 ad, int32 md);
extern t_stat (*iodispW[IOPAGESIZE >> 1]) (int32 dat, int32 ad, int32 md);
extern int32 tmxr_poll;

#define KMV_MAX         4                               /* KMV1As */
#define KMV_UCTL        KMV_MAX                         /* units that run the DCT11s */
#define KMV_UPOLL       (KMV_UCTL + KMV_MAX)            /* network poll unit */
#define KMV_NUNIT       (KMV_UPOLL + 1)
#define IOLN_KMV        020
#define KMV_VSTEP       010
#define KMV_RAM         16384                           /* words */
#define KMV_FRAME       16384                           /* longest frame on the wire */
#define KMV_NSYNC       8                               /* sync characters sent before data */
#define KMV_CLK         6912000                         /* oscillator */
#define KMV_RTCDIV      128                             /* clock of the real time clock: 54 kHz */
#define KMV_DEFSPD      56000
#define KMV_RUNUS       10                              /* microseconds between runs at real speed */
#define KMV_CPUWAIT     20                              /* CPU instructions between runs */
#define KMV_QBCYC       14                              /* clocks for a register access of the host: 2 us */
#define KMV_START       (KMV_CLK / 1000 * 50)           /* longest start of firmware: 50 ms */
#define KMV_AHEAD       69120                           /* it gives back 10 ms at most */
#define KMV_HOST        7                               /* clocks for an instruction of a host at 1 MIPS */
#define KMV_BOOST       10000                           /* instructions after an access with that speed */
#define KMV_BAHEAD      (KMV_CLK / 5)                   /* that far ahead at most: 200 ms */
#define KMV_LAZY        20000                           /* runs without activity until it slows down */
#define KMV_NEVER       0x7FFFFFFFFFFFFFFFLL

/* BSEL1 */

#define B1_MCLR         0100
#define B1_RUN          0200

/* DCT11 addresses */

#define T_POWER         0172000                         /* start and restart */
#define T_RESTART       0172004
#define C_DIN           010                             /* words in the dual port RAM */
#define C_DOUT          011
#define C_AIN           012
#define C_AOUT          013
#define C_XIN           016
#define C_XOUT          017

/* 8255 */

#define PA_A            0002                            /* one line */
#define PA_DIP1         0004
#define PA_DIP2         0020
#define PA_112          0040                            /* 1 = on: the User's Guide has both */
#define PA_142          0100
#define PA_TMO          0200
#define PB_111          0001
#define PB_140          0002
#define PB_141          0004
#define PB_IOP          0010
#define PB_TIS          0020
#define PB_QDE          0040
#define PB_108          0200
#define PC_RTC          0001
#define PC_GRN          0002
#define PC_YEL          0004
#define PC_RED          0010
#define PC_SLM          0020
#define PC_SCM          0040
#define PC_EC0          0100
#define PC_EC2          0200
#define QB_XX0          0040                            /* Q-bus control */
#define QB_XX4          0100

/* 7201: control registers */

#define C1_EXT          0001                            /* interrupt enables */
#define C1_TX           0002
#define C1_SAV          0004                            /* status affects vector (B) */
#define C1_RXM(x)       (((x) >> 3) & 3)                /* 0 none, 1 first, 2 all, 3 all, parity no error */
#define C2_DMA          0003
#define C2_PRI          0004
#define C2_8086         0020
#define C3_RXE          0001
#define C3_SYNCI        0002
#define C3_ADR          0004
#define C3_CRC          0010
#define C3_HUNT         0020
#define C3_AUTO         0040
#define C4_PAR          0001
#define C4_EVEN         0002
#define C4_STOP(x)      (((x) >> 2) & 3)
#define C4_SYNC(x)      (((x) >> 4) & 3)
#define C5_CRC          0001
#define C5_RTS          0002
#define C5_CRC16        0004
#define C5_TXE          0010
#define C5_BRK          0020
#define C5_DTR          0200

/* status registers */

#define S0_RCA          0001
#define S0_IP           0002
#define S0_TBE          0004
#define S0_DCD          0010                            /* B: data set ready */
#define S0_HUNT         0020
#define S0_CTS          0040                            /* B: ring */
#define S0_LATCH        0100                            /* idle/CRC latch */
#define S0_ABORT        0200
#define S0_EXT          0370
#define S1_SENT         0001
#define S1_PE           0020
#define S1_OE           0040
#define S1_CRC          0100                            /* or framing error */
#define S1_EOF          0200

/* What the transmitter sends */

#define TS_MARK         0
#define TS_SYNC         1                               /* flag, sync characters */
#define TS_DATA         2
#define TS_CRC          3
#define TS_ABORT        4
#define TS_ASYNC        5

typedef struct {                                        /* one channel of the 7201 */
    uint8       cr[8];
    uint8       ptr;                                    /* register pointer */
    /* transmitter */
    uint8       tbuf, tfull;
    uint8       treq;                                   /* buffer becoming empty */
    uint8       tlatch;                                 /* idle/CRC latch: 1 idle */
    uint8       tstate;
    uint8       tstf;                                   /* this bit was an inserted zero */
    uint32      tsr, tleft, tones, tcrc;
    /* receiver */
    uint8       rfifo[3], rstat[3], rn;
    uint8       rlast;                                  /* status of the last character read */
    uint8       oe, pe;                                 /* latched errors */
    uint8       rarm, rfirst, rspec;                    /* interrupts: first character, special */
    uint8       hunt, brk;
    uint8       rin;                                    /* in a frame or character */
    uint8       radr;                                   /* address not seen yet */
    uint8       rheld, rhc;                             /* complete character waits */
    uint8       rprev, rpv;                             /* byte protocols: CRC is a character late */
    uint32      rones, rdl, rdln;                       /* the last 7 bits: maybe a flag */
    uint32      rsh, rcnt, rcrc, rhist;
    /* external/status */
    uint8       xlat, xval, xint;
    } CHAN;

typedef struct {                                        /* one counter of the 8254 */
    uint8       ctl;                                    /* control word */
    uint8       null;                                   /* no count loaded */
    uint8       wph, rph;                               /* second byte is next */
    uint8       lat, slat;                              /* count, status latched */
    uint8       sts;
    uint16      cr;                                     /* count */
    uint16      lval;
    t_int64     t0;                                     /* when it was loaded, in clocks */
    } CNTR;

typedef struct {
    /* DCT11 */
    uint16      r[8];
    uint16      psw;
    uint8       wait, halt;
    uint8       notrace;                                /* RTT */
    uint8       idirty;                                 /* requests changed */
    int32       ilvl, ivec;                             /* highest request */
    uint16      ram[KMV_RAM];
    uint16      csr[16];
    /* 8255, Q-bus control */
    uint8       pb, pc, tmo, qbc;
    uint8       ff0, ff2, ffr;                          /* CSR0, CSR2, clock interrupt */
    uint8       qirq;                                   /* 1: vector xx0, 2: xx4 */
    CNTR        ct[3];
    CHAN        ch[2];
    uint8       insrv;                                  /* interrupts in service */
    uint8       ip;
    /* time, in clocks */
    t_int64     clk;
    t_int64     rtcn;                                   /* next edge of the real time clock */
    double      bitn;                                   /* next bit */
    double      bitp;                                   /* its period, 0: no clock */
    t_int64     next;                                   /* the first of these */
    int32       busy;                                   /* runs until it slows down */
    /* wire, transmitter */
    uint32      wtsh;                                   /* bits of the current byte */
    int32       wtbit;
    int32       wtn;                                    /* bytes in the buffer */
    int32       wtsyn;                                  /* sync characters in sequence */
    int32       wrsyn;                                  /* received sync characters in sequence */
    int32       boost;                                  /* instructions left at the speed of a slow host */
    t_bool      start;                                  /* firmware started, interrupt not enabled yet */
    uint8       wtsnd;                                  /* the buffer waits for the network */
    /* wire, receiver */
    int32       wrst, wrp, wrn;                         /* state; frame: position, length */
    uint32      wrsh;
    int32       wrbit, wrones;
    uint32      wrtim;
    uint8       wrlast;                                 /* byte protocols: last character */
    uint8       wtb[KMV_FRAME];
    uint8       wrb[KMV_FRAME];
    } KMV;

static KMV kmv_ctl[KMV_MAX];
static int32 kmv_num = 1;                               /* number of KMV1As */
static int32 kmv_rate = 0;                              /* clocks per CPU instruction, 0: real speed */
static int32 kmv_dip = 1;                               /* self-test: index in kmv_tests */
static double kmv_part[KMV_MAX];                        /* clocks left; less than 0: ahead */
static t_bool kmv_running = FALSE;                      /* a DCT11 is executing */
static int32 kmv_speed[KMV_MAX];                        /* the modem's clock, bits/s */
static uint8 kmv_plug[KMV_MAX];                         /* loopback connector */
static uint32 kmv_polls = 0;
static TMLN kmv_ldsc[KMV_MAX];
static TMXR kmv_desc = { KMV_MAX, 0, 0, kmv_ldsc };

static const struct { const char *name; uint8 pa; } kmv_tests[] = {
    { "OFF", 0 }, { "ONCE", PA_DIP2 }, { "LOOP", PA_DIP1 | PA_DIP2 }, { "EXTENDED", PA_DIP1 }
    };

#define DBG_REG         0x0001
#define DBG_INT         0x0002
#define DBG_DMA         0x0004
#define DBG_CPU         0x0008
#define DBG_IO          0x0010
#define DBG_FRM         0x0020
#define DBG_SIO         0x0040

static t_stat kmv_rd (int32 *data, int32 PA, int32 access);
static t_stat kmv_wr (int32 data, int32 PA, int32 access);
static int32 kmv_inta (void);
static t_stat kmv_svc (UNIT *uptr);
static t_stat kmv_poll_svc (UNIT *uptr);
static t_stat kmv_reset (DEVICE *dptr);
static t_stat kmv_attach (UNIT *uptr, CONST char *cptr);
static t_stat kmv_detach (UNIT *uptr);
static t_stat kmv_set_num (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat kmv_show_num (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat kmv_set_rate (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat kmv_show_rate (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat kmv_set_test (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat kmv_show_test (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat kmv_set_speed (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat kmv_show_speed (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat kmv_set_plug (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat kmv_show_plug (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat kmv_show_leds (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat kmv_show_vec (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat kmv_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
static t_stat kmv_help_attach (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
static const char *kmv_description (DEVICE *dptr);

static DIB kmv_dib = {
    IOBA_AUTO, IOLN_KMV, &kmv_rd, &kmv_wr,
    1, IVCL (KMV), VEC_AUTO, { &kmv_inta }, IOLN_KMV
    };

static UNIT kmv_unit[KMV_NUNIT];                        /* set up by the first reset */

static REG kmv_reg[] = {
    { BRDATAD  (R,    kmv_ctl[0].r,    8, 16, 8, "DCT11 registers of the first KMV1A") },
    { ORDATAD  (PSW,  kmv_ctl[0].psw,  8, "DCT11 processor status of the first KMV1A") },
    { BRDATAD  (SEL,  kmv_ctl[0].csr,  8, 16, 16, "SEL0-SEL16 and DMA registers of the first KMV1A") },
    { BRDATAD  (RAM,  kmv_ctl[0].ram,  8, 16, KMV_RAM, "RAM of the first KMV1A") },
    { STRDATAD (PC,   kmv_ctl[0].r[7], 8, 16, 0, KMV_MAX, sizeof (KMV), 0, "DCT11 program counters") },
    { STRDATAD (PB,   kmv_ctl[0].pb,   8, 8, 0, KMV_MAX, sizeof (KMV), 0, "port B: modem signals, DMA enable") },
    { STRDATAD (PORTC, kmv_ctl[0].pc,  8, 8, 0, KMV_MAX, sizeof (KMV), 0, "port C: lights, loop, interrupt enables") },
    { STRDATAD (QIRQ, kmv_ctl[0].qirq, 8, 2, 0, KMV_MAX, sizeof (KMV), 0, "interrupt requests") },
    { SAVEDATA (STATE, kmv_ctl) },
    { DRDATA   (NUM,  kmv_num, 8), REG_HRO },
    { DRDATA   (RATE, kmv_rate, 16), REG_HRO },
    { DRDATA   (TEST, kmv_dip, 8), REG_HRO },
    { BRDATA   (SPEED, kmv_speed, 10, 32, KMV_MAX), REG_HRO },
    { BRDATA   (PLUG, kmv_plug, 10, 8, KMV_MAX), REG_HRO },
    { GRDATA   (DEVADDR, kmv_dib.ba, DEV_RDX, 32, 0), REG_HRO },
    { GRDATA   (DEVVEC, kmv_dib.vec, DEV_RDX, 16, 0), REG_HRO },
    { GRDATA   (DEVLNT, kmv_dib.lnt, DEV_RDX, 16, 0), REG_HRO },
    { NULL }
    };

static MTAB kmv_mod[] = {
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "DEVICES", "DEVICES=n",
        &kmv_set_num, &kmv_show_num, NULL, "Number of KMV1As (1-4)" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "SELFTEST", "SELFTEST={OFF|ONCE|LOOP|EXTENDED}",
        &kmv_set_test, &kmv_show_test, NULL, "Self-test at power-up (switches E13-8, E29-10)" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "RATE", "RATE={REAL|n}",
        &kmv_set_rate, &kmv_show_rate, NULL, "Real speed, or DCT11 clocks per CPU instruction (1-1000)" },
    { MTAB_XTD|MTAB_VUN|MTAB_VALR|MTAB_NC, 0, "SPEED", "SPEED=n",
        &kmv_set_speed, &kmv_show_speed, NULL, "Clock of the modem, bits per second" },
    { MTAB_XTD|MTAB_VUN, 1, "CONNECTOR", "LOOPBACK",
        &kmv_set_plug, &kmv_show_plug, NULL, "Loopback connector (H3255) on the module" },
    { MTAB_XTD|MTAB_VUN, 0, NULL, "NOLOOPBACK",
        &kmv_set_plug, NULL, NULL, "No loopback connector" },
    { MTAB_XTD|MTAB_VUN|MTAB_NMO, 0, "LEDS", NULL,
        NULL, &kmv_show_leds, NULL, "Lights of the module" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, IOLN_KMV, "CSR", "CSR",
        &set_addr, &show_addr, NULL, "Q-bus address" },
    { MTAB_XTD|MTAB_VDV, 1, NULL, "AUTOCONFIGURE",
        &set_addr_flt, NULL, NULL, "Enable autoconfiguration of address & vector" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "VECTOR", "VECTOR",
        &set_vec, &kmv_show_vec, NULL, "Interrupt vector" },
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 1, "CONNECTIONS", NULL,
        NULL, &tmxr_show_cstat, (void *) &kmv_desc, "Display current connections" },
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "STATISTICS", NULL,
        NULL, &tmxr_show_cstat, (void *) &kmv_desc, "Display line statistics" },
    { 0 }
    };

static DEBTAB kmv_deb[] = {
    { "REG",    DBG_REG, "Q-bus register access" },
    { "INT",    DBG_INT, "Interrupts of the host and of the DCT11" },
    { "DMA",    DBG_DMA, "Transfers from and to memory" },
    { "DCT11",  DBG_CPU, "Instructions of the DCT11 in the RAM (very many)" },
    { "IO",     DBG_IO,  "Timer and ports of the board" },
    { "SIO",    DBG_SIO, "Registers of the 7201" },
    { "FRAME",  DBG_FRM, "Frames and messages on the lines" },
    { NULL }
    };

DEVICE kmv_dev = {
    "KMV", kmv_unit, kmv_reg, kmv_mod,
    KMV_NUNIT, 10, 31, 1, DEV_RDX, 8,
    NULL, NULL, &kmv_reset,
    NULL, &kmv_attach, &kmv_detach,
    &kmv_dib, DEV_DISABLE | DEV_DIS | DEV_QBUS | DEV_DEBUG | DEV_MUX, 0,
    kmv_deb, NULL, NULL, &kmv_help, &kmv_help_attach, (void *) &kmv_desc,
    &kmv_description
    };

#define KNUM(k)         ((int32) ((k) - kmv_ctl))
#define CHA(k)          (&(k)->ch[0])
#define CHB(k)          (&(k)->ch[1])
#define ASYNC(c)        (C4_STOP ((c)->cr[4]) != 0)
#define SDLC(c)         (!ASYNC (c) && (C4_SYNC ((c)->cr[4]) == 2))
#define BISYNC(c)       (C4_SYNC ((c)->cr[4]) == 1)

static void kmv_wake (KMV *k);

/* Modem signals */

#define SG_CTS          001
#define SG_DCD          002
#define SG_DSR          004
#define SG_RI           010
#define SG_112          020
#define SG_142          040

static int32 kmv_modem (KMV *k)
{
int32 u = KNUM (k);
t_bool rts = (CHA (k)->cr[5] & C5_RTS) != 0;

if (kmv_plug[u])
    return (rts ? SG_CTS | SG_DCD : 0) | ((k->pb & PB_108) ? SG_DSR : 0) |
        ((k->pb & PB_111) ? SG_112 : 0) | ((k->pb & PB_141) ? SG_142 : 0) |
        ((k->pb & PB_TIS) ? SG_RI : 0);
if (kmv_ldsc[u].conn)
    return SG_DSR | SG_DCD | (rts ? SG_CTS : 0);
if (kmv_unit[u].flags & UNIT_ATT)                       /* the modem is on, no carrier */
    return SG_DSR | (rts ? SG_CTS : 0);
return 0;
}

/* 7201: external/status.  A change is latched until the reset command.  The
   module's receivers invert the modem signals: a bit is 0 when the signal is
   on (therefore the chip's auto enables work the wrong way round, too) */

static uint32 sio_live (KMV *k, CHAN *c)
{
int32 m = kmv_modem (k);
uint32 s = c->tlatch ? S0_LATCH : 0;

if (c == CHB (k))
    return s | ((m & SG_DSR) ? 0 : S0_DCD) | ((m & SG_RI) ? 0 : S0_CTS);
return s | ((m & SG_DCD) ? 0 : S0_DCD) | ((m & SG_CTS) ? 0 : S0_CTS) |
    ((c->hunt && !ASYNC (c)) ? S0_HUNT : 0) | (c->brk ? S0_ABORT : 0);
}

static void sio_ext (KMV *k, CHAN *c)
{
uint32 live, chg;

if (c->xlat)
    return;
live = sio_live (k, c);
chg = live ^ c->xval;
if (chg == 0)
    return;
c->xval = (uint8) live;
if (chg == S0_LATCH && !(live & S0_LATCH))              /* only its setting counts */
    return;
c->xlat = c->xint = 1;
k->idirty = 1;
sim_debug (DBG_SIO, &kmv_dev, "KMV%d: channel %c external/status %03o\n", KNUM (k), (c == CHA (k)) ? 'A' : 'B', live);
}

/* 7201: interrupt sources by priority */

#define SRC_RXA         0
#define SRC_TXA         1
#define SRC_RXB         2
#define SRC_TXB         3
#define SRC_EXA         4
#define SRC_EXB         5

#define DMAMODE(k)      (CHA (k)->cr[2] & C2_DMA)       /* 0 none, 1 A, 2 both */

static uint32 sio_pend (KMV *k)
{
static const uint8 ord[2][4] = { { SRC_RXA, SRC_TXA, SRC_RXB, SRC_TXB }, { SRC_RXA, SRC_RXB, SRC_TXA, SRC_TXB } };
CHAN *a = CHA (k), *b = CHB (k);
uint32 i, p, s = 0;

p = C1_RXM (a->cr[1]);
if (p && (a->rspec || ((p == 1) ? a->rfirst : (a->rn != 0))))
    s |= 1 << SRC_RXA;
if (!DMAMODE (k) && a->treq && (a->cr[1] & C1_TX))
    s |= 1 << SRC_TXA;
if ((DMAMODE (k) < 2) && b->treq && (b->cr[1] & C1_TX))
    s |= 1 << SRC_TXB;
if (a->xint && (a->cr[1] & C1_EXT))
    s |= 1 << SRC_EXA;
if (b->xint && (b->cr[1] & C1_EXT))
    s |= 1 << SRC_EXB;
for (i = p = 0; i < 4; i++)                             /* sources to priorities */
    p |= ((s >> ord[(a->cr[2] & C2_PRI) ? 1 : 0][i]) & 1) << i;
return p | (s & ((1 << SRC_EXA) | (1 << SRC_EXB)));
}

static int32 sio_int (KMV *k)                           /* the one that asks, or -1 */
{
uint32 p = sio_pend (k);
int32 i;

for (i = 0; i < 6; i++) {
    if (k->insrv & (1 << i))
        return -1;
    if (p & (1 << i))
        return i;
    }
return -1;
}

static uint32 sio_vector (KMV *k)                       /* status register 2B */
{
static const uint8 code[2][4] = { { 6, 4, 2, 0 }, { 6, 2, 4, 0 } };
CHAN *a = CHA (k), *b = CHB (k);
int32 i = sio_int (k);
uint32 v = b->cr[2], c = 7;

if (i >= 0) {
    k->insrv |= 1 << i;
    k->ip = 1;
    k->idirty = 1;
    if (i < 4) {
        c = code[(a->cr[2] & C2_PRI) ? 1 : 0][i];
        if ((c == 6) && a->rspec)
            c = 7;
        }
    else
        c = (i == SRC_EXA) ? 5 : 1;
    }
if (b->cr[1] & C1_SAV)
    v = (a->cr[2] & C2_8086) ? ((v & ~007) | c) : ((v & ~034) | (c << 2));
return v;
}

/* Requests to the DCT11: the first in the list wins.  The User's Guide says
   that the DMA requests are pending from a channel reset until register 2A is
   written.  DEC's own firmware resets the channels with interrupts enabled and
   would not get any further, so this is not simulated. */

static void kmv_requests (KMV *k)
{
CHAN *a = CHA (k), *b = CHB (k);
int32 lvl = 0, vec = 0;
int32 dma = DMAMODE (k);

k->idirty = 0;
if (dma && a->rn && C1_RXM (a->cr[1])) {
    lvl = 7;
    vec = 0140;
    }
else if ((dma == 2) && b->rn && C1_RXM (b->cr[1])) {
    lvl = 7;
    vec = 0150;
    }
else if (dma && a->treq && (a->cr[1] & C1_TX)) {
    lvl = 6;
    vec = 0100;
    }
else if ((dma == 2) && b->treq && (b->cr[1] & C1_TX)) {
    lvl = 6;
    vec = 0110;
    }
else if (sio_int (k) >= 0) {
    lvl = 5;
    vec = 0120;
    }
else if (k->ffr) {
    lvl = 5;
    vec = 0130;
    }
else if (k->ff0) {
    lvl = 4;
    vec = 0060;
    }
else if (k->ff2) {
    lvl = 4;
    vec = 0070;
    }
k->ilvl = lvl;
k->ivec = vec;
}

/* 7201: receiver FIFO */

#define RSPEC(c,s)      (((s) & (S1_EOF | S1_OE)) || (ASYNC (c) && ((s) & S1_CRC)) || \
                         (((s) & S1_PE) && (C1_RXM ((c)->cr[1]) != 3)))

static void sio_push (KMV *k, CHAN *c, uint32 d, uint32 st)
{
if (st & S1_PE)
    c->pe = S1_PE;
if (c->rn == 3) {                                       /* the last one is overwritten */
    c->oe = S1_OE;
    c->rn = 2;
    st |= S1_OE;
    sim_debug (DBG_FRM, &kmv_dev, "KMV%d: overrun\n", KNUM (k));
    }
c->rfifo[c->rn] = (uint8) d;
c->rstat[c->rn] = (uint8) st;
if (c->rn++ == 0) {
    if (RSPEC (c, st))
        c->rspec = 1;
    }
if (c->rarm) {
    c->rarm = 0;
    c->rfirst = 1;
    }
k->idirty = 1;
}

static uint32 sio_pop (KMV *k, CHAN *c)
{
uint32 d;

if (c->rn == 0)
    return c->rfifo[0];
d = c->rfifo[0];
c->rlast = c->rstat[0];
c->rfifo[0] = c->rfifo[1];
c->rstat[0] = c->rstat[1];
c->rfifo[1] = c->rfifo[2];
c->rstat[1] = c->rstat[2];
if (--c->rn == 0)
    c->rfifo[0] = (uint8) d;
else if (RSPEC (c, c->rstat[0]))
    c->rspec = 1;
c->rfirst = 0;
k->idirty = 1;
return d;
}

static const uint32 sio_blen[4] = { 5, 7, 6, 8 };       /* bits by bits 6-5 and 7-6 */

#define RXLEN(c)        sio_blen[(c)->cr[3] >> 6]
#define TXLEN(c)        sio_blen[((c)->cr[5] >> 5) & 3]
#define PAR(c)          ((c)->cr[4] & C4_PAR)

static uint32 sio_txlen (CHAN *c, uint32 d)             /* 5 bits or less: by the character */
{
uint32 n = TXLEN (c);

if (n != 5)
    return n;
if ((d & 0360) == 0360)
    return 1;
if ((d & 0340) == 0340)
    return 2;
if ((d & 0300) == 0300)
    return 3;
if (d & 0200)
    return 4;
return 5;
}

static uint32 sio_parity (CHAN *c, uint32 d)            /* the parity bit for d */
{
uint32 p = (c->cr[4] & C4_EVEN) ? 0 : 1;

for ( ; d; d >>= 1)
    p ^= d & 1;
return p;
}

static uint32 sio_crc (CHAN *c, uint32 crc, uint32 d, uint32 n)
{
uint32 poly = (c->cr[5] & C5_CRC16) ? 0xA001 : 0x8408;

for ( ; n > 0; n--, d >>= 1)
    crc = ((crc ^ d) & 1) ? (crc >> 1) ^ poly : crc >> 1;
return crc;
}

/* 7201: transmitter */

static void sio_treq (KMV *k, CHAN *c)                  /* buffer becoming empty */
{
c->treq = 1;
k->idirty = 1;
}

static void sio_txsync (KMV *k, CHAN *c)                /* flag or sync characters */
{
if (c->tstate != TS_SYNC) {
    if (!c->tfull)
        sio_treq (k, c);
    }
c->tstate = TS_SYNC;
c->tones = 0;
if (SDLC (c)) {
    c->tsr = 0176;
    c->tleft = 8;
    }
else {
    c->tsr = c->cr[6] | (c->cr[7] << 8);
    c->tleft = BISYNC (c) ? 16 : 8;
    }
}

static void sio_txnext (KMV *k, CHAN *c)                /* what comes next? */
{
uint32 st = c->tstate, d, n;
t_bool on = (c->cr[5] & C5_TXE) && (!(c->cr[3] & C3_AUTO) || !(kmv_modem (k) & SG_CTS));

if (ASYNC (c)) {
    c->tstate = TS_MARK;
    if (!on || !c->tfull)
        return;
    d = c->tbuf;
    n = sio_txlen (c, d);
    d &= (1 << n) - 1;
    c->tsr = d << 1;                                    /* start bit, data */
    c->tleft = n + 1;
    if (PAR (c))
        c->tsr |= sio_parity (c, d) << c->tleft++;
    c->tsr |= 3 << c->tleft;                            /* stop bits: 1 or 2 */
    c->tleft += (C4_STOP (c->cr[4]) == 1) ? 1 : 2;
    c->tstate = TS_ASYNC;
    c->tfull = 0;
    sio_treq (k, c);
    return;
    }
if ((st == TS_CRC) && SDLC (c)) {                       /* a flag closes the frame */
    sio_txsync (k, c);
    return;
    }
if (!on) {
    c->tstate = TS_MARK;
    return;
    }
if ((st == TS_MARK) || (st == TS_ABORT)) {
    sio_txsync (k, c);
    return;
    }
if (c->tfull) {
    d = c->tbuf;
    n = sio_txlen (c, d);
    d &= (1 << n) - 1;
    if (st == TS_SYNC)
        c->tones = 0;
    c->tstate = TS_DATA;
    if (c->cr[5] & C5_CRC)
        c->tcrc = sio_crc (c, c->tcrc, d, n);
    if (PAR (c))
        d |= sio_parity (c, d) << n++;
    c->tsr = d;
    c->tleft = n;
    c->tfull = 0;
    sio_treq (k, c);
    return;
    }
if ((st == TS_DATA) && !c->tlatch && (c->cr[5] & C5_CRC)) {
    c->tstate = TS_CRC;                                 /* no more data: the CRC */
    c->tsr = (SDLC (c) ? ~c->tcrc : c->tcrc) & 0xFFFF;
    c->tleft = 16;
    c->tlatch = 1;
    sio_ext (k, c);
    return;
    }
sio_txsync (k, c);
}

static uint32 sio_txbit (KMV *k, CHAN *c)               /* transmit clock */
{
uint32 bit;

c->tstf = 0;
if (SDLC (c) && (c->tones == 5) && ((c->tstate == TS_DATA) || (c->tstate == TS_CRC))) {
    c->tones = 0;
    c->tstf = 1;
    return 0;
    }
if (c->tleft == 0)
    sio_txnext (k, c);
if (c->tstate == TS_MARK)
    bit = 1;
else {
    bit = c->tsr & 1;
    c->tsr >>= 1;
    c->tleft--;
    c->tones = bit ? c->tones + 1 : 0;
    }
return (c->cr[5] & C5_BRK) ? 0 : bit;
}

/* 7201: receiver, HDLC.  Data goes through a delay of seven bits, because
   they may be those of a flag; a complete character waits until it is clear
   that it isn't the last one of the frame */

static void sio_hunt (KMV *k, CHAN *c)
{
c->hunt = 1;
c->rin = c->rheld = c->rpv = 0;
c->rdln = c->rcnt = c->rsh = c->rones = c->rhist = 0;
sio_ext (k, c);
}

static void sio_rxframe (CHAN *c)                       /* a frame may begin */
{
c->rin = 1;
c->radr = (c->cr[3] & C3_ADR) != 0;
c->rheld = 0;
c->rdln = c->rdl = c->rcnt = c->rsh = 0;
c->rcrc = 0xFFFF;
}

static void sio_rxdata (KMV *k, CHAN *c, uint32 bit)    /* a data bit */
{
uint32 n = RXLEN (c), hold = 11 - n;

if (c->cr[3] & C3_CRC)
    c->rcrc = sio_crc (c, c->rcrc, bit, 1);
c->rsh |= bit << c->rcnt++;
if (c->radr) {
    if (c->rcnt < 8)
        return;
    c->radr = 0;
    if ((c->rsh != c->cr[6]) && (c->rsh != 0377)) {     /* for another station */
        c->rin = 0;
        return;
        }
    n = 8;
    }
if (c->rheld && (c->rcnt >= ((hold < n) ? hold : n))) {
    sio_push (k, c, c->rhc, S1_CRC);
    c->rheld = 0;
    }
if (c->rcnt >= n) {
    c->rhc = (uint8) (c->rsh | (0377 << n));
    c->rheld = 1;
    c->rsh = c->rcnt = 0;
    }
}

static void sio_rxflag (KMV *k, CHAN *c)
{
static const uint8 code[4][8] = {                       /* residue by the bits after the last character */
    { 000, 010, 004, 014, 002 },                        /* 5 bits */
    { 002, 012, 006, 000, 010, 004, 014 },              /* 7 */
    { 004, 014, 002, 012, 000, 010 },                   /* 6 */
    { 006, 016, 000, 010, 004, 014, 002, 012 }          /* 8 */
    };
uint32 st;

if (c->rin && (c->rheld || c->rcnt)) {
    st = S1_EOF | code[c->cr[3] >> 6][c->rcnt & 7] | (((c->cr[3] & C3_CRC) && (c->rcrc != 0xF0B8)) ? S1_CRC : 0);
    if (c->rheld)
        sio_push (k, c, c->rhc, st);
    else
        sio_push (k, c, c->rsh | (0377 << c->rcnt), st);
    sim_debug (DBG_SIO, &kmv_dev, "KMV%d: end of frame, status %03o\n", KNUM (k), st);
    }
if (c->hunt) {
    c->hunt = 0;
    sio_ext (k, c);
    }
sio_rxframe (c);
}

static void sio_rxsdlc (KMV *k, CHAN *c, uint32 bit)
{
if (bit) {
    if (++c->rones >= 7) {                              /* abort, or marks */
        c->rones = 7;
        c->rin = 0;
        if (!c->brk) {
            c->brk = 1;
            sio_ext (k, c);
            }
        return;
        }
    }
else {
    uint32 n = c->rones;

    c->rones = 0;
    if (c->brk) {
        c->brk = 0;
        sio_ext (k, c);
        return;
        }
    if (n == 5)                                         /* inserted zero */
        return;
    if (n == 6) {
        sio_rxflag (k, c);
        return;
        }
    }
if (!c->rin)
    return;
if (c->rdln == 7) {
    sio_rxdata (k, c, c->rdl & 1);
    c->rdl = (c->rdl >> 1) | (bit << 6);
    }
else
    c->rdl |= bit << c->rdln++;
}

/* Byte oriented protocols.  The CRC includes a character when the next one is
   complete, so that the firmware can exclude it */

static void sio_rxsync (KMV *k, CHAN *c, uint32 bit)
{
uint32 n, d, st;

if (C4_SYNC (c->cr[4]) == 3)                            /* the SYNC pin isn't connected */
    return;
if (c->hunt) {
    c->rhist = ((c->rhist >> 1) | (bit << 15)) & 0xFFFF;
    if (BISYNC (c) ? (c->rhist != (uint32) (c->cr[6] | (c->cr[7] << 8))) : ((c->rhist >> 8) != c->cr[7]))
        return;
    c->hunt = 0;
    c->rcnt = c->rsh = 0;
    c->rpv = 0;
    sio_ext (k, c);
    return;
    }
n = RXLEN (c);
c->rsh |= bit << c->rcnt++;
if (c->rcnt < n + PAR (c))
    return;
if (c->rpv && (c->cr[3] & C3_CRC))
    c->rcrc = sio_crc (c, c->rcrc, c->rprev, n);
d = c->rsh & ((1 << n) - 1);
c->rprev = (uint8) d;
c->rpv = 1;
st = 0;
if (PAR (c) && ((c->rsh >> n) != sio_parity (c, d)))
    st = S1_PE;
if (!((c->cr[3] & C3_SYNCI) && (d == (BISYNC (c) ? c->cr[6] : c->cr[7]))))
    sio_push (k, c, c->rsh | (0377 << c->rcnt), st);
c->rcnt = c->rsh = 0;
}

static void sio_rxasync (KMV *k, CHAN *c, uint32 bit)
{
uint32 n = RXLEN (c), d, st = 0;

if (!c->rin) {
    if (c->brk) {
        if (!bit)
            return;
        c->brk = 0;
        sio_ext (k, c);
        }
    if (bit)
        return;
    c->rin = 1;                                         /* start bit */
    c->rcnt = c->rsh = 0;
    return;
    }
if (c->rcnt < n + PAR (c)) {
    c->rsh |= bit << c->rcnt++;
    return;
    }
c->rin = 0;                                             /* this is the stop bit */
d = c->rsh & ((1 << n) - 1);
if (PAR (c) && ((c->rsh >> n) != sio_parity (c, d)))
    st |= S1_PE;
if (!bit)
    st |= S1_CRC;
sio_push (k, c, c->rsh | (0377 << c->rcnt), st);
if (!bit && (c->rsh == 0)) {
    c->brk = 1;
    sio_ext (k, c);
    }
}

static void sio_rxbit (KMV *k, CHAN *c, uint32 bit)     /* receive clock */
{
if (!(c->cr[3] & C3_RXE) || ((c->cr[3] & C3_AUTO) && (kmv_modem (k) & SG_DCD)))
    return;
if (ASYNC (c))
    sio_rxasync (k, c, bit);
else if (SDLC (c))
    sio_rxsdlc (k, c, bit);
else
    sio_rxsync (k, c, bit);
}

/* 7201: registers */

static void sio_chreset (KMV *k, CHAN *c)
{
uint8 v = c->cr[2];

memset (c, 0, sizeof (*c));
c->cr[2] = (c == CHB (k)) ? v : 0;
c->tlatch = 1;
c->hunt = 1;
if (c == CHA (k)) {
    k->insrv = 0;
    k->ip = 0;
    }
c->xval = (uint8) sio_live (k, c);
k->idirty = 1;
}

static uint32 sio_status (KMV *k, CHAN *c)
{
uint32 r = c->ptr, d;

c->ptr = 0;
switch (r) {
    case 1:
        d = c->rn ? c->rstat[0] : c->rlast;
        d = d | c->oe | c->pe;
        if (!ASYNC (c) && !SDLC (c))                    /* the CRC up to now */
            d = (d & ~S1_CRC) | (c->rcrc ? S1_CRC : 0);
        if (!ASYNC (c) || (!c->tfull && (c->tstate == TS_MARK)))
            d |= S1_SENT;
        break;
    case 2:
        d = (c == CHB (k)) ? sio_vector (k) : 0;
        break;
    default:
        d = c->rn ? S0_RCA : 0;
        if (!c->tfull && (c->tstate != TS_CRC) && (c->tstate != TS_ABORT))
            d |= S0_TBE;
        if ((c == CHA (k)) && (k->ip || (sio_int (k) >= 0)))
            d |= S0_IP;
        d |= (c->xlat ? c->xval : sio_live (k, c)) & (S0_EXT & ~S0_LATCH);
        d |= c->tlatch ? S0_LATCH : 0;
        break;
        }
sim_debug (DBG_SIO, &kmv_dev, "KMV%d: %06o status register %d%c = %03o\n", KNUM (k), k->r[7], r, (c == CHA (k)) ? 'A' : 'B', d);
return d;
}

static void kmv_newrate (KMV *k);

static void sio_command (KMV *k, CHAN *c, uint32 d)
{
uint32 r = c->ptr, old;
int32 i;

c->ptr = 0;
sim_debug (DBG_SIO, &kmv_dev, "KMV%d: %06o control register %d%c = %03o\n", KNUM (k), k->r[7], r, (c == CHA (k)) ? 'A' : 'B', d);
k->idirty = 1;
if (r) {
    old = c->cr[r];
    c->cr[r] = (uint8) d;
    switch (r) {
        case 3:
            if (!(d & C3_RXE)) {
                if (old & C3_RXE)
                    sio_hunt (k, c);
                }
            else if (!(old & C3_RXE) || (d & C3_HUNT)) {
                if (!(old & C3_RXE))
                    c->rarm = 1;
                sio_hunt (k, c);
                }
            break;
        case 4:
            if ((old ^ d) & 0374) {
                k->wtn = k->wtbit = k->wtsyn = k->wtsnd = 0;
                k->wrst = k->wrp = k->wrn = k->wrbit = k->wrones = 0;
                kmv_newrate (k);
                }
            break;
        case 5:
            if ((old ^ d) & C5_RTS)
                sio_ext (k, c);
            break;
            }
    return;
    }
switch ((d >> 6) & 3) {                                 /* CRC control */
    case 1:
        c->rcrc = SDLC (c) ? 0xFFFF : 0;
        break;
    case 2:
        c->tcrc = SDLC (c) ? 0xFFFF : 0;
        break;
    case 3:
        c->tlatch = 0;
        c->xval &= ~S0_LATCH;
        break;
        }
switch ((d >> 3) & 7) {
    case 1:                                             /* send abort */
        if (SDLC (c) && (c->tstate != TS_MARK)) {
            c->tstate = TS_ABORT;
            c->tsr = 0377;
            c->tleft = 8;
            c->tfull = 0;
            c->tlatch = 1;
            c->xval |= S0_LATCH;
            c->tones = 0;
            }
        break;
    case 2:                                             /* reset external/status */
        c->xlat = c->xint = 0;
        sio_ext (k, c);
        break;
    case 3:
        sio_chreset (k, c);
        break;
    case 4:
        c->rarm = 1;
        break;
    case 5:
        c->treq = 0;
        break;
    case 6:                                             /* error reset */
        if (c->rn && c->rspec)
            c->rstat[0] &= ~(S1_EOF | S1_OE | S1_PE);
        c->rlast &= ~(S1_EOF | S1_OE | S1_PE);
        c->oe = c->pe = c->rspec = 0;
        break;
    case 7:                                             /* end of interrupt */
        if (c == CHA (k)) {
            for (i = 0; i < 6; i++) {
                if (k->insrv & (1 << i)) {
                    k->insrv &= ~(1 << i);
                    break;
                    }
                }
            k->ip = 0;
            }
        break;
        }
if (((d >> 3) & 7) != 3)
    c->ptr = d & 7;
}

static uint32 sio_rd (KMV *k, uint32 reg)
{
CHAN *c = &k->ch[(reg >> 3) & 1];

switch (reg & 6) {
    case 0:
        return sio_pop (k, c);
    case 4:
        return sio_status (k, c);
        }
return 0377;                                            /* write only */
}

static void sio_wr (KMV *k, uint32 reg, uint32 d)
{
CHAN *c = &k->ch[(reg >> 3) & 1];

switch (reg & 6) {
    case 2:
        c->tbuf = (uint8) d;
        c->tfull = 1;
        c->treq = 0;
        k->idirty = 1;
        break;
    case 6:
        sio_command (k, c, d);
        break;
        }
}

/* The wire: between the bits of the 7201 and the network

   Bit protocols: a frame goes as a packet with its CRC, without flags and
   inserted zeros.  Byte protocols: the bytes; of sync characters sent to fill
   the time only the first few go to the network; the receiver finds the others
   after those, and some before data that comes after a pause.  Asynchronous:
   the characters. */

static void wire_show (KMV *k, const char *what, const uint8 *b, int32 n)
{
char s[80];
int32 i;

if (!sim_deb || !(kmv_dev.dctrl & DBG_FRM))
    return;
for (i = 0, s[0] = 0; (i < n) && (i < 20); i++)
    sprintf (s + strlen (s), " %02X", b[i]);
sim_debug (DBG_FRM, &kmv_dev, "KMV%d: %d bytes %s:%s%s\n", KNUM (k), n, what, s, (n > 20) ? " ..." : "");
}

static t_bool wire_txsend (KMV *k)                      /* FALSE if the network can't take it yet */
{
TMLN *lp = &kmv_ldsc[KNUM (k)];
int32 i;

if (SDLC (CHA (k))) {
    if (lp->conn && tmxr_tpbusyln (lp)) {
        tmxr_poll_tx (&kmv_desc);
        return FALSE;
        }
    if (lp->conn) {
        wire_show (k, "sent", k->wtb, k->wtn);
        tmxr_put_packet_ln (lp, k->wtb, k->wtn);
        }
    }
else {
    for (i = 0; lp->conn && (i < k->wtn); i++) {
        if (tmxr_putc_ln (lp, k->wtb[i]) == SCPE_STALL) {
            tmxr_poll_tx (&kmv_desc);
            break;
            }
        }
    if (lp->conn && (i < k->wtn)) {                     /* the rest later */
        memmove (k->wtb, k->wtb + i, k->wtn - i);
        k->wtn -= i;
        return FALSE;
        }
    }
k->wtn = 0;
return TRUE;
}

static void wire_txbyte (KMV *k, uint32 d)
{
if (k->wtn < KMV_FRAME)
    k->wtb[k->wtn++] = (uint8) d;
}

static void wire_tx (KMV *k, uint32 bit)                /* bit just sent */
{
CHAN *c = CHA (k);

if (ASYNC (c)) {
    uint32 n;

    if (c->tstate != TS_ASYNC) {
        k->wtsh = k->wtbit = 0;
        return;
        }
    k->busy = KMV_LAZY;
    k->wtsh |= bit << k->wtbit++;
    if (c->tleft)
        return;
    n = k->wtbit - 1 - PAR (c) - ((C4_STOP (c->cr[4]) == 1) ? 1 : 2);
    wire_txbyte (k, (k->wtsh >> 1) & ((1 << n) - 1));
    k->wtsnd = !wire_txsend (k);
    k->wtsh = k->wtbit = 0;
    return;
    }
if (SDLC (c)) {
    if ((c->tstate == TS_DATA) || (c->tstate == TS_CRC)) {
        if (c->tstf)
            return;
        k->busy = KMV_LAZY;
        k->wtsh |= bit << k->wtbit;
        if (++k->wtbit == 8) {
            wire_txbyte (k, k->wtsh);
            k->wtsh = k->wtbit = 0;
            }
        return;
        }
    if (c->tstf)                                        /* a zero after the CRC */
        return;
    if (k->wtn && (c->tstate == TS_SYNC)) {             /* frame complete */
        if (k->wtbit == 0)
            k->wtsnd = !wire_txsend (k);
        else
            sim_debug (DBG_FRM, &kmv_dev, "KMV%d: frame of %d bytes and %d bits not sent\n", KNUM (k), k->wtn, k->wtbit);
        }
    if (!k->wtsnd)
        k->wtn = 0;                                     /* or aborted */
    k->wtsh = k->wtbit = 0;
    return;
    }
if (c->tstate == TS_MARK) {
    k->wtsh = k->wtbit = k->wtsyn = 0;
    return;
    }
k->wtsh |= bit << k->wtbit;
k->wtbit++;
if ((k->wtbit < 8) && c->tleft)
    return;
if (c->tstate == TS_SYNC)
    k->wtsyn++;
else {
    k->wtsyn = 0;
    k->busy = KMV_LAZY;
    }
if (k->wtsyn <= KMV_NSYNC) {
    wire_txbyte (k, k->wtsh);
    k->wtsnd = !wire_txsend (k);
    }
k->wtsh = k->wtbit = 0;
}

/* Next bit for the receiver; -1: no clock */

static int32 wire_rx (KMV *k)
{
CHAN *ch = CHA (k);
TMLN *lp = &kmv_ldsc[KNUM (k)];
t_bool on = (ch->cr[3] & C3_RXE) != 0;
int32 bit, c;

if (ASYNC (ch)) {
    if (k->wrbit == 0) {
        c = (lp->conn && on) ? tmxr_getc_ln (lp) : 0;
        if (!(c & TMXR_VALID))
            return 1;
        k->busy = KMV_LAZY;
        k->wrbit = RXLEN (ch);
        c = c & ((1 << k->wrbit) - 1);
        k->wrsh = c << 1;                               /* start, data, parity, stop */
        k->wrbit++;
        if (PAR (ch))
            k->wrsh |= sio_parity (ch, c) << k->wrbit++;
        k->wrsh |= 1 << k->wrbit++;
        }
    bit = k->wrsh & 1;
    k->wrsh >>= 1;
    k->wrbit--;
    return bit;
    }
if (SDLC (ch)) {                                        /* wrst: 0 flags, 2 data */
    if ((k->wrones == 5) && (k->wrst == 2)) {
        k->wrones = 0;
        return 0;
        }
    if (k->wrbit == 0) {
        k->wrbit = 8;
        if ((k->wrst != 2) && (k->wrn == 0) && lp->conn && on) {
            const uint8 *buf;
            size_t size;

            if ((tmxr_get_packet_ln (lp, &buf, &size) == SCPE_OK) && buf && size && (size <= KMV_FRAME)) {
                memcpy (k->wrb, buf, size);
                k->wrn = (int32) size;
                k->wrp = 0;
                wire_show (k, "received", k->wrb, k->wrn);
                }
            }
        if (k->wrp < k->wrn) {
            k->wrsh = k->wrb[k->wrp++];
            if (k->wrp == k->wrn)
                k->wrp = k->wrn = 0;
            k->wrst = 2;
            k->busy = KMV_LAZY;
            }
        else {
            k->wrsh = (lp->conn || (k->wrst == 2)) ? 0176 : 0377;   /* flags; no carrier: ones */
            k->wrst = k->wrones = 0;
            }
        }
    bit = k->wrsh & 1;
    k->wrsh >>= 1;
    k->wrbit--;
    k->wrones = bit ? k->wrones + 1 : 0;
    return bit;
    }
if (k->wrbit == 0) {                                    /* wrst: 0 idle, 1 syncs, 2 data, */
                                                        /* 3 pause, 4 marks, 5 idle with syncs */
    c = (lp->conn && on && (k->wrst != 1)) ? tmxr_getc_ln (lp) : 0;
    if (c)
        k->busy = KMV_LAZY;
    c = (c & TMXR_VALID) ? (c & 0377) : -1;
    switch (k->wrst) {
        default:
        case 0:
        case 4:
            if (c >= 0) {
                k->wrb[0] = (uint8) c;                  /* syncs before it */
                k->wrn = KMV_NSYNC;
                k->wrst = 1;
                k->wrsh = ch->cr[7];
                break;
                }
            k->wrsh = 0377;
            if (k->wrst && (--k->wrn <= 0))
                k->wrst = 0;
            break;
        case 1:
            if (k->wrn-- > 0)
                k->wrsh = ch->cr[7];
            else {
                k->wrsh = k->wrlast = k->wrb[0];
                k->wrst = 2;
                k->wrsyn = 0;
                }
            break;
        case 2:
            k->wrtim = kmv_polls;
        case 3:
        case 5:
            if (c >= 0) {
                k->wrlast = (uint8) c;
                k->wrsyn = (c == ch->cr[7]) ? k->wrsyn + 1 : 0;
                k->wrsh = c;
                k->wrst = 2;
                break;
                }
            if (k->wrst != 5) {
                k->wrst = 3;                            /* the network may be late: no clock. */
                if ((kmv_polls - k->wrtim) < 20)        /* also after a sync character, which */
                    return -1;                          /* can be data */
                }
            if (lp->conn && (k->wrsyn >= KMV_NSYNC)) {  /* the sender goes on with these */
                k->wrsh = k->wrlast;
                k->wrst = 5;
                break;
                }
            k->wrsh = 0377;
            k->wrst = 4;
            k->wrn = 4;
            break;
            }
    k->wrbit = 8;
    }
bit = k->wrsh & 1;
k->wrsh >>= 1;
k->wrbit--;
return bit;
}

/* A clock of the line */

static void kmv_bitclock (KMV *k)
{
CHAN *c = CHA (k);
t_bool loop = (k->pc & PC_SLM) != 0;
t_bool ext = !loop && !kmv_plug[KNUM (k)];
int32 bit;

if (k->wtsnd) {                                         /* the network is slow */
    k->wtsnd = !wire_txsend (k);
    if (k->wtsnd)
        return;
    }
bit = (int32) sio_txbit (k, c);
if (c->tstate == TS_DATA)
    k->busy = KMV_LAZY;
if (ext) {
    wire_tx (k, bit);
    bit = wire_rx (k);
    }
if (bit >= 0)
    sio_rxbit (k, c, bit);
}

/* 8254 */

static t_int64 tmr_count (CNTR *t)                      /* its count: 0 is the highest */
{
int32 n = t->cr;

if (t->ctl & 1) {
    n = ((n >> 12) & 017) * 1000 + ((n >> 8) & 017) * 100 + ((n >> 4) & 017) * 10 + (n & 017);
    return n ? n : 10000;
    }
return n ? n : 65536;
}

static uint32 tmr_value (KMV *k, int32 i, uint32 *out)  /* its value now, and its output */
{
CNTR *t = &k->ct[i];
int32 mode = (t->ctl >> 1) & 7;
t_int64 n = tmr_count (t), e, v;

if (t->null) {
    *out = (mode != 0);
    return t->cr;
    }
e = (k->clk - t->t0) / ((i == 2) ? KMV_RTCDIV : 1);
e = (e > 0) ? e - 1 : 0;                                /* the first clock loads it */
if ((mode & 3) >= 2) {
    e = e % n;
    if ((mode & 3) == 3) {
        t_int64 half = (n + 1) / 2;

        *out = e < half;
        v = n - 2 * ((e < half) ? e : e - half);
        }
    else {
        *out = e != (n - 1);
        v = n - e;
        }
    }
else {
    *out = e >= n;
    v = (n - e) % ((t->ctl & 1) ? 10000 : 65536);
    if (v < 0)
        v += (t->ctl & 1) ? 10000 : 65536;
    }
if (t->ctl & 1)
    v = (((v / 1000) % 10) << 12) | (((v / 100) % 10) << 8) | (((v / 10) % 10) << 4) | (v % 10);
return (uint32) (v & 0xFFFF);
}

static void kmv_next (KMV *k)
{
k->next = k->rtcn;
if ((k->bitp > 0.0) && ((t_int64) k->bitn < k->next))
    k->next = (t_int64) k->bitn;
}

static void tmr_rtcnext (KMV *k)                        /* next edge of the real time clock */
{
CNTR *t = &k->ct[2];
int32 mode = (t->ctl >> 1) & 7;
t_int64 n = tmr_count (t), at;

k->rtcn = KMV_NEVER;
if (!t->null) {
    at = t->t0 + (n + 1) * KMV_RTCDIV;
    if ((mode & 3) >= 2) {
        if (at <= k->clk)
            at += (((k->clk - at) / (n * KMV_RTCDIV)) + 1) * n * KMV_RTCDIV;
        k->rtcn = at;
        }
    else if (at > k->clk)
        k->rtcn = at;
    }
kmv_next (k);
}

static void kmv_newrate (KMV *k)                        /* the clock of the line changed */
{
static const int32 div[4] = { 1, 16, 32, 64 };
int32 u = KNUM (k);
double p = 0.0;

if ((k->pc & PC_SCM) || kmv_plug[u]) {                  /* our own */
    if (!k->ct[0].null && (((k->ct[0].ctl >> 1) & 3) >= 2)) {
        p = (double) tmr_count (&k->ct[0]);
        if (ASYNC (CHA (k)))
            p = p * div[CHA (k)->cr[4] >> 6];
        }
    }
else if (kmv_unit[u].flags & UNIT_ATT)
    p = (double) KMV_CLK / kmv_speed[u];
if ((k->bitp <= 0.0) || (k->bitn < (double) k->clk))
    k->bitn = (double) k->clk;
if (p != k->bitp)
    k->bitn += p;
k->bitp = p;
kmv_next (k);
}

static uint32 tmr_rd (KMV *k, uint32 reg)
{
int32 i = (reg >> 2) & 3;
CNTR *t = &k->ct[i];
uint32 v, out;

if ((reg & 2) || (i == 3))
    return 0377;
if (t->slat) {
    t->slat = 0;
    return t->sts;
    }
v = t->lat ? t->lval : tmr_value (k, i, &out);
switch ((t->ctl >> 4) & 3) {
    case 1:
        t->lat = 0;
        return v & 0377;
    case 2:
        t->lat = 0;
        return (v >> 8) & 0377;
        }
t->rph = !t->rph;
if (t->rph)
    return v & 0377;
t->lat = 0;
return (v >> 8) & 0377;
}

static void tmr_latch (KMV *k, int32 i)
{
CNTR *t = &k->ct[i];
uint32 out;

if (!t->lat) {
    t->lval = (uint16) tmr_value (k, i, &out);
    t->lat = 1;
    }
}

static void tmr_wr (KMV *k, uint32 reg, uint32 d)
{
int32 i = (reg >> 2) & 3;
CNTR *t = &k->ct[i];
uint32 out;

if (!(reg & 2))
    return;
if (i == 3) {                                           /* control word */
    i = d >> 6;
    if (i == 3) {                                       /* read back */
        for (i = 0; i < 3; i++) {
            if (!(d & (2 << i)))
                continue;
            t = &k->ct[i];
            if (!(d & 040))
                tmr_latch (k, i);
            if (!(d & 020) && !t->slat) {
                tmr_value (k, i, &out);
                t->sts = (uint8) ((out << 7) | (t->null << 6) | (t->ctl & 077));
                t->slat = 1;
                }
            }
        return;
        }
    if ((d & 060) == 0) {
        tmr_latch (k, i);
        return;
        }
    t = &k->ct[i];
    t->ctl = d & 077;
    t->null = 1;
    t->wph = t->rph = t->lat = t->slat = 0;
    }
else {
    switch ((t->ctl >> 4) & 3) {
        case 1:
            t->cr = (uint16) d;
            break;
        case 2:
            t->cr = (uint16) (d << 8);
            break;
        case 3:
            t->wph = !t->wph;
            if (t->wph) {
                t->cr = (uint16) ((t->cr & 0xFF00) | d);
                if (((t->ctl >> 1) & 7) == 0)
                    t->null = 1;                        /* mode 0 stops */
                break;
                }
            t->cr = (uint16) ((t->cr & 0377) | (d << 8));
            break;
        default:
            return;
            }
    if (!t->wph) {
        t->null = 0;
        t->t0 = k->clk;
        }
    }
if (i == 2)
    tmr_rtcnext (k);
else if (i == 0)
    kmv_newrate (k);
}

/* 8255 */

static uint32 port_a (KMV *k)
{
int32 m = kmv_modem (k);

return PA_A | kmv_tests[kmv_dip].pa | ((m & SG_112) ? PA_112 : 0) | ((m & SG_142) ? PA_142 : 0) | (k->tmo ? PA_TMO : 0);
}

static void port_c (KMV *k, uint32 d)
{
uint32 old = k->pc;

k->pc = (uint8) d;
if (!(d & PC_RTC))
    k->ffr = 0;
if (!(d & PC_EC0))
    k->ff0 = 0;
if (!(d & PC_EC2))
    k->ff2 = 0;
k->idirty = 1;
if ((old ^ d) & (PC_SCM | PC_SLM))
    kmv_newrate (k);
}

static void port_wr (KMV *k, uint32 reg, uint32 d)
{
switch (reg & 016) {
    case 006:
        port_c (k, d);
        break;
    case 012:
        k->pb = (uint8) d;
        break;
    case 016:
        if (d & 0200) {                                 /* mode: the outputs go off */
            k->pb = 0;
            port_c (k, 0);
            }
        else if (d & 1)
            port_c (k, k->pc | (1 << ((d >> 1) & 7)));
        else
            port_c (k, k->pc & ~(1 << ((d >> 1) & 7)));
        break;
    default:
        return;
        }
sio_ext (k, CHA (k));
sio_ext (k, CHB (k));
}

/* DMA: one word for each write to an extended address register */

static void kmv_dma (KMV *k, t_bool out)
{
uint32 ba = k->csr[out ? C_AOUT : C_AIN] | ((k->csr[out ? C_XOUT : C_XIN] & 077) << 16);
uint16 w = k->csr[C_DOUT];
t_bool nxm;

if (!(k->pb & PB_QDE))
    return;
ba &= ~1u;
if (k->pb & PB_IOP) {                                   /* another device's register */
    uint32 pa = IOPAGEBASE + (ba & IOPAGEMASK), idx = (ba & IOPAGEMASK) >> 1;
    int32 v = 0;

    if (out)
        nxm = (iodispW[idx] == NULL) || (iodispW[idx] (w, pa, WRITE) != SCPE_OK);
    else {
        nxm = (iodispR[idx] == NULL) || (iodispR[idx] (&v, pa, READ) != SCPE_OK);
        w = (uint16) v;
        }
    }
else if (out)
    nxm = Map_WriteW (ba, 2, &w) != 0;
else
    nxm = Map_ReadW (ba, 2, &w) != 0;
if (!out && !nxm)
    k->csr[C_DIN] = w;
k->tmo = (uint8) nxm;
k->busy = KMV_LAZY;
sim_debug (DBG_DMA, &kmv_dev, "KMV%d: %s %08o%s %06o%s\n", KNUM (k), out ? "DATO" : "DATI", ba,
    (k->pb & PB_IOP) ? " (I/O page)" : "", w, nxm ? ", no memory" : "");
}

/* Interrupts of the host */

static void kmv_irq (void)
{
int32 i;

for (i = 0; i < kmv_num; i++) {
    if (kmv_ctl[i].qirq) {
        SET_INT (KMV);
        return;
        }
    }
CLR_INT (KMV);
}

static void qb_wr (KMV *k, uint32 d)
{
uint32 rise = d & ~k->qbc;

k->qbc = (uint8) d;
if (rise & QB_XX0)
    k->qirq |= 1;
if (rise & QB_XX4)
    k->qirq |= 2;
if (rise & (QB_XX0 | QB_XX4)) {
    sim_debug (DBG_INT, &kmv_dev, "KMV%d: interrupt request %s\n", KNUM (k), (rise & QB_XX0) ? "xx0" : "xx4");
    kmv_irq ();
    }
}

static int32 kmv_inta (void)
{
int32 i, vec = 0;

for (i = 0; (i < kmv_num) && (vec == 0); i++) {
    KMV *k = &kmv_ctl[i];

    if (k->qirq & 1) {
        k->qirq &= ~1;
        vec = kmv_dib.vec + (i * KMV_VSTEP);
        }
    else if (k->qirq & 2) {
        k->qirq &= ~2;
        vec = kmv_dib.vec + (i * KMV_VSTEP) + 4;
        }
    }
if (vec)
    sim_debug (DBG_INT, &kmv_dev, "KMV%d: interrupt, vector %03o\n", i - 1, vec);
kmv_irq ();
return vec;
}

/* DCT11: memory and registers.  It has no odd address or timeout traps */

static uint32 io_rd (KMV *k, uint32 a)                  /* a word */
{
uint32 d;

switch ((a >> 12) & 7) {
    case 0:
        return k->csr[(a >> 1) & 017];
    case 1:
        return sio_rd (k, a & 016);
    case 2:
        d = tmr_rd (k, a & 016);
        break;
    case 3:
        d = ((a & 016) == 0) ? port_a (k) : 0377;
        break;
    default:
        return 0;
        }
sim_debug (DBG_IO, &kmv_dev, "KMV%d: %06o read %06o = %03o\n", KNUM (k), k->r[7], a, d);
return d;
}

static void io_wr (KMV *k, uint32 a, uint32 d, t_bool byte)
{
uint32 i;

if (((a >> 12) & 7) == 0) {
    i = (a >> 1) & 017;
    if (byte)
        d = (a & 1) ? ((k->csr[i] & 0377) | ((d & 0377) << 8)) : ((k->csr[i] & 0177400) | (d & 0377));
    k->csr[i] = (uint16) d;
    if ((i >= C_XIN) && !(byte && (a & 1)))
        kmv_dma (k, i == C_XOUT);
    return;
    }
if (byte && (a & 1))                                    /* only the low bytes are connected */
    return;
d &= 0377;
switch ((a >> 12) & 7) {
    case 1:
        sio_wr (k, a & 016, d);
        return;
    case 2:
        tmr_wr (k, a & 016, d);
        break;
    case 3:
        port_wr (k, a & 016, d);
        break;
    case 4:
        qb_wr (k, d);
        break;
    default:                                            /* ROM */
        return;
        }
sim_debug (DBG_IO, &kmv_dev, "KMV%d: %06o write %06o = %03o\n", KNUM (k), k->r[7], a, d);
}

static uint32 t_rdw (KMV *k, uint32 a)
{
if (!(a & 0100000))
    return k->ram[a >> 1];
if (a >= 0160000)
    return kmv_rom[(a - 0160000) >> 1];
return io_rd (k, a & ~1u);
}

static uint32 t_rdb (KMV *k, uint32 a)
{
uint32 w;

if (((a >> 12) >= 011) && ((a >> 12) < 016) && (a & 1))
    return 0;
w = t_rdw (k, a);
return (a & 1) ? (w >> 8) & 0377 : w & 0377;
}

static void t_wrw (KMV *k, uint32 a, uint32 d)
{
if (!(a & 0100000))
    k->ram[a >> 1] = (uint16) d;
else
    io_wr (k, a & ~1u, d & 0177777, FALSE);
}

static void t_wrb (KMV *k, uint32 a, uint32 d)
{
if (!(a & 0100000)) {
    uint16 *p = &k->ram[a >> 1];

    *p = (uint16) ((a & 1) ? ((*p & 0377) | ((d & 0377) << 8)) : ((*p & 0177400) | (d & 0377)));
    }
else
    io_wr (k, a, d & 0377, TRUE);
}

static void t_push (KMV *k, uint32 d)
{
k->r[6] = (uint16) (k->r[6] - 2);
t_wrw (k, k->r[6], d);
}

static uint32 t_pop (KMV *k)
{
uint32 d = t_rdw (k, k->r[6]);

k->r[6] = (uint16) (k->r[6] + 2);
return d;
}

static void t_trap (KMV *k, uint32 vec)
{
t_push (k, k->psw);
t_push (k, k->r[7]);
k->r[7] = (uint16) t_rdw (k, vec);
k->psw = (uint16) (t_rdw (k, vec + 2) & 0377);
}

static void t_restart (KMV *k)                          /* HALT */
{
t_push (k, k->psw);
t_push (k, k->r[7]);
k->r[7] = T_RESTART;
k->psw = 0340;
k->wait = 0;
}

/* Address of an operand (modes 1 to 7) */

static uint32 t_ea (KMV *k, uint32 spec, uint32 byte)
{
uint32 reg = spec & 7, a, d = ((reg >= 6) || !byte) ? 2 : 1;

switch ((spec >> 3) & 7) {
    default:
    case 1:
        return k->r[reg];
    case 2:
        a = k->r[reg];
        k->r[reg] = (uint16) (a + d);
        return a;
    case 3:
        a = k->r[reg];
        k->r[reg] = (uint16) (a + 2);
        return t_rdw (k, a);
    case 4:
        return k->r[reg] = (uint16) (k->r[reg] - d);
    case 5:
        k->r[reg] = (uint16) (k->r[reg] - 2);
        return t_rdw (k, k->r[reg]);
    case 6:
        a = t_rdw (k, k->r[7]);
        k->r[7] = (uint16) (k->r[7] + 2);
        return (a + k->r[reg]) & 0177777;
    case 7:
        a = t_rdw (k, k->r[7]);
        k->r[7] = (uint16) (k->r[7] + 2);
        return t_rdw (k, (a + k->r[reg]) & 0177777);
        }
}

#define F_N             010
#define F_Z             004
#define F_V             002
#define F_C             001
#define F_T             020
#define NZW(x)          ((((x) & 0100000) ? F_N : 0) | (((x) & 0177777) ? 0 : F_Z))
#define NZB(x)          ((((x) & 0200) ? F_N : 0) | (((x) & 0377) ? 0 : F_Z))
#define SETCC(m,x)      k->psw = (uint16) ((k->psw & ~(m)) | (x))

/* Clocks of the instructions by address mode, from the times at 7.5 MHz in
   the engineering specification (static memory) */

static const uint8 tm_sop[8] = { 12, 21, 21, 27, 24, 30, 30, 36 };
static const uint8 tm_tst[8] = { 12, 18, 18, 24, 21, 27, 27, 33 };
static const uint8 tm_mtp[8] = { 24, 30, 30, 36, 33, 39, 39, 45 };
static const uint8 tm_src[8] = {  9, 15, 15, 21, 18, 24, 24, 30 };
static const uint8 tm_dst[8] = {  3, 12, 12, 18, 15, 21, 21, 27 };
static const uint8 tm_cmp[8] = {  3,  9,  9, 15, 12, 18, 18, 24 };
static const uint8 tm_jmp[8] = { 12, 15, 18, 18, 18, 21, 21, 27 };
static const uint8 tm_jsr[8] = { 12, 27, 30, 30, 30, 33, 33, 39 };
#define TM_BR           12
#define TM_TRAP         48
#define TM_RTI          24
#define TM_RTT          33
#define TM_HALT         42
#define TM_WAIT         12
#define TM_RESET        110
#define TM_NOP          18
#define TM_MFPT         15
#define TM_RTS          21
#define TM_SOB          18
#define TM_INT          37

static void kmv_busreset (KMV *k)                       /* BCLR: 7201, 8255, Q-bus control */
{
k->pb = 0;
k->qbc = 0;
k->tmo = 0;
port_c (k, 0);
sio_chreset (k, CHA (k));
CHB (k)->cr[2] = 0;
sio_chreset (k, CHB (k));
k->wtsh = k->wtbit = k->wtn = k->wtsyn = k->wtsnd = 0;
k->wrst = k->wrp = k->wrn = k->wrsh = k->wrbit = k->wrones = 0;
kmv_newrate (k);
}

/* One instruction; its clocks */

static int32 t_exec (KMV *k)
{
uint32 pc0 = k->r[7], ir = t_rdw (k, pc0);
uint32 dm = (ir >> 3) & 7, sm = (ir >> 9) & 7, dr = ir & 7, sr = (ir >> 6) & 7;
uint32 b = ir >> 15, src, dst, res, a = 0, c;
int32 tm;

k->r[7] = (uint16) (pc0 + 2);
if (pc0 < 0160000)                                      /* not the root firmware */
    sim_debug (DBG_CPU, &kmv_dev, "KMV%d: %06o: %06o  R0 %06o %06o %06o %06o %06o %06o SP %06o PS %03o\n",
    KNUM (k), pc0, ir, k->r[0], k->r[1], k->r[2], k->r[3], k->r[4], k->r[5], k->r[6], k->psw);

#define RDDST           (dm ? (a = t_ea (k, ir & 077, b), b ? t_rdb (k, a) : t_rdw (k, a)) : \
                              (b ? (uint32) (k->r[dr] & 0377) : (uint32) k->r[dr]))
#define WRDST(x)        if (dm) { if (b) t_wrb (k, a, x); else t_wrw (k, a, x); } \
                        else k->r[dr] = (uint16) (b ? ((k->r[dr] & 0177400) | ((x) & 0377)) : (x))
#define NZ(x)           (b ? NZB (x) : NZW (x))
#define SIGN            (b ? 0200u : 0100000u)
#define MASK            (b ? 0377u : 0177777u)

switch ((ir >> 12) & 7) {                               /* two operands */
    case 1: case 2: case 3: case 4: case 5: case 6:
        if (((ir >> 12) & 7) == 6)                      /* ADD, SUB: words */
            b = 0;
        if (sm) {
            a = t_ea (k, (ir >> 6) & 077, b);
            src = b ? t_rdb (k, a) : t_rdw (k, a);
            }
        else
            src = b ? (uint32) (k->r[sr] & 0377) : (uint32) k->r[sr];
        switch ((ir >> 12) & 7) {
            case 1:                                     /* MOV */
                SETCC (F_N | F_Z | F_V, NZ (src));
                if (dm) {
                    a = t_ea (k, ir & 077, b);
                    if (b)
                        t_wrb (k, a, src);
                    else
                        t_wrw (k, a, src);
                    }
                else
                    k->r[dr] = (uint16) ((b && (src & 0200)) ? src | 0177400 : src);
                return tm_src[sm] + tm_dst[dm];
            case 2:                                     /* CMP */
                dst = RDDST;
                res = (src - dst) & MASK;
                SETCC (017, NZ (res) | ((((src ^ dst) & ~(dst ^ res)) & SIGN) ? F_V : 0) | ((src < dst) ? F_C : 0));
                return tm_src[sm] + tm_cmp[dm];
            case 3:                                     /* BIT */
                dst = RDDST;
                SETCC (F_N | F_Z | F_V, NZ (src & dst));
                return tm_src[sm] + tm_cmp[dm];
            case 4:                                     /* BIC */
                dst = RDDST;
                res = dst & ~src;
                SETCC (F_N | F_Z | F_V, NZ (res));
                WRDST (res);
                return tm_src[sm] + tm_dst[dm];
            case 5:                                     /* BIS */
                dst = RDDST;
                res = dst | src;
                SETCC (F_N | F_Z | F_V, NZ (res));
                WRDST (res);
                return tm_src[sm] + tm_dst[dm];
            default:                                    /* ADD, SUB */
                dst = RDDST;
                if (ir & 0100000) {
                    res = (dst - src) & 0177777;
                    SETCC (017, NZW (res) | ((((src ^ dst) & ~(src ^ res)) & 0100000) ? F_V : 0) | ((dst < src) ? F_C : 0));
                    }
                else {
                    res = (dst + src) & 0177777;
                    SETCC (017, NZW (res) | (((~(src ^ dst) & (src ^ res)) & 0100000) ? F_V : 0) | ((res < src) ? F_C : 0));
                    }
                WRDST (res);
                return tm_src[sm] + tm_dst[dm];
                }
    case 7:
        if (ir >= 0170000)
            break;
        if (sm == 4) {                                  /* XOR */
            src = k->r[sr];
            dst = RDDST;
            res = dst ^ src;
            SETCC (F_N | F_Z | F_V, NZW (res));
            WRDST (res);
            return tm_sop[dm];
            }
        if (sm == 7) {                                  /* SOB */
            if (--k->r[sr])
                k->r[7] = (uint16) (k->r[7] - 2 * (ir & 077));
            return TM_SOB;
            }
        break;
    case 0:
        if ((ir & 07000) == 04000) {
            if (b) {                                    /* EMT, TRAP */
                t_trap (k, (ir & 0400) ? 034 : 030);
                return TM_TRAP;
                }
            if (dm == 0) {                              /* JSR */
                t_trap (k, 4);
                return TM_TRAP;
                }
            a = t_ea (k, ir & 077, 0);
            t_push (k, k->r[sr]);
            k->r[sr] = k->r[7];
            k->r[7] = (uint16) a;
            return tm_jsr[dm];
            }
        if ((ir & 0177400) == 0) {
            if ((ir & 0300) == 0100) {                  /* JMP */
                if (dm == 0) {
                    t_trap (k, 4);
                    return TM_TRAP;
                    }
                k->r[7] = (uint16) t_ea (k, ir & 077, 0);
                return tm_jmp[dm];
                }
            if ((ir & 0300) == 0300) {                  /* SWAB */
                dst = RDDST;
                res = ((dst << 8) | (dst >> 8)) & 0177777;
                SETCC (017, NZB (res));
                WRDST (res);
                return tm_sop[dm];
                }
            if ((ir & 0370) == 0200) {                  /* RTS */
                k->r[7] = k->r[dr];
                k->r[dr] = (uint16) t_pop (k);
                return TM_RTS;
                }
            if (ir >= 0240) {                           /* condition codes */
                if (ir & 020)
                    k->psw |= ir & 017;
                else
                    k->psw &= ~(ir & 017);
                return TM_NOP;
                }
            switch (ir) {
                case 0:                                 /* HALT */
                    t_restart (k);
                    return TM_HALT;
                case 1:
                    k->wait = 1;
                    return TM_WAIT;
                case 6:                                 /* RTT */
                    k->notrace = 1;
                case 2:                                 /* RTI */
                    k->r[7] = (uint16) t_pop (k);
                    k->psw = (uint16) (t_pop (k) & 0377);
                    return (ir == 2) ? TM_RTI : TM_RTT;
                case 3:                                 /* BPT */
                    t_trap (k, 014);
                    return TM_TRAP;
                case 4:                                 /* IOT */
                    t_trap (k, 020);
                    return TM_TRAP;
                case 5:                                 /* RESET */
                    kmv_busreset (k);
                    return TM_RESET;
                case 7:                                 /* MFPT */
                    k->r[0] = 4;
                    return TM_MFPT;
                    }
            break;
            }
        if ((ir & 07400) <= 03400) {                    /* branches */
            uint32 n = (k->psw >> 3) & 1, z = (k->psw >> 2) & 1, v = (k->psw >> 1) & 1;

            c = k->psw & 1;
            switch ((ir >> 9) & 3) {
                case 0000: res = 1; break;              /* BR */
                case 0001: res = !z; break;             /* BNE, BEQ */
                case 0002: res = !(n ^ v); break;       /* BGE, BLT */
                case 0003: res = !(z | (n ^ v)); break; /* BGT, BLE */
                default: res = 0; break;
                }
            if (b) {
                switch ((ir >> 9) & 3) {
                    case 0: res = !n; break;            /* BPL, BMI */
                    case 1: res = !(c | z); break;      /* BHI, BLOS */
                    case 2: res = !v; break;            /* BVC, BVS */
                    case 3: res = !c; break;            /* BCC, BCS */
                    }
                res ^= (ir >> 8) & 1;
                }
            else if (ir >= 01000)
                res ^= (ir >> 8) & 1;
            if (res)
                k->r[7] = (uint16) (k->r[7] + 2 * (int32) ((int8) (ir & 0377)));
            return TM_BR;
            }
        tm = tm_sop[dm];
        c = k->psw & 1;
        switch ((ir >> 6) & 077) {                      /* one operand */
            case 050:                                   /* CLR */
                (void) RDDST;
                SETCC (017, F_Z);
                res = 0;
                break;
            case 051:                                   /* COM */
                res = ~RDDST & MASK;
                SETCC (017, NZ (res) | F_C);
                break;
            case 052:                                   /* INC */
                res = (RDDST + 1) & MASK;
                SETCC (F_N | F_Z | F_V, NZ (res) | ((res == SIGN) ? F_V : 0));
                break;
            case 053:                                   /* DEC */
                res = (RDDST - 1) & MASK;
                SETCC (F_N | F_Z | F_V, NZ (res) | ((res == (SIGN - 1)) ? F_V : 0));
                break;
            case 054:                                   /* NEG */
                res = (0 - RDDST) & MASK;
                SETCC (017, NZ (res) | ((res == SIGN) ? F_V : 0) | (res ? F_C : 0));
                break;
            case 055:                                   /* ADC */
                res = (RDDST + c) & MASK;
                SETCC (017, NZ (res) | ((c && (res == SIGN)) ? F_V : 0) | ((c && (res == 0)) ? F_C : 0));
                break;
            case 056:                                   /* SBC */
                dst = RDDST;
                res = (dst - c) & MASK;
                SETCC (017, NZ (res) | ((dst == SIGN) ? F_V : 0) | ((c && (dst == 0)) ? F_C : 0));
                break;
            case 057:                                   /* TST */
                dst = RDDST;
                SETCC (017, NZ (dst));
                return tm_tst[dm];
            case 060:                                   /* ROR */
                dst = RDDST;
                res = (dst >> 1) | (c ? SIGN : 0);
                goto shift;
            case 061:                                   /* ROL */
                dst = RDDST;
                res = ((dst << 1) | c) & MASK;
                dst = dst / SIGN;
                goto shift;
            case 062:                                   /* ASR */
                dst = RDDST;
                res = (dst >> 1) | (dst & SIGN);
                goto shift;
            case 063:                                   /* ASL */
                dst = RDDST;
                res = (dst << 1) & MASK;
                dst = dst / SIGN;
            shift:
                c = dst & 1;
                SETCC (017, NZ (res) | c | ((((res & SIGN) != 0) != (c != 0)) ? F_V : 0));
                break;
            case 064:
                if (!b)
                    goto reserved;                      /* MARK */
                src = RDDST;                            /* MTPS: not the T bit */
                k->psw = (uint16) ((k->psw & F_T) | (src & ~F_T & 0377));
                return tm_mtp[dm];
            case 067:
                if (b) {                                /* MFPS */
                    src = k->psw & 0377;
                    SETCC (F_N | F_Z | F_V, NZB (src));
                    if (dm) {
                        a = t_ea (k, ir & 077, 1);
                        t_wrb (k, a, src);
                        }
                    else
                        k->r[dr] = (uint16) ((src & 0200) ? src | 0177400 : src);
                    return tm;
                    }
                (void) RDDST;                           /* SXT */
                res = (k->psw & F_N) ? 0177777 : 0;
                SETCC (F_Z | F_V, res ? 0 : F_Z);
                break;
            default:
                goto reserved;
                }
        WRDST (res);
        return tm;
    }
reserved:
t_trap (k, 010);
return TM_TRAP;
}

/* Clocks and interrupts that are due */

static void kmv_events (KMV *k)
{
if (k->clk >= k->rtcn) {
    if (k->pc & PC_RTC) {
        k->ffr = 1;
        k->idirty = 1;
        }
    tmr_rtcnext (k);
    }
while ((k->bitp > 0.0) && ((double) k->clk >= k->bitn)) {
    kmv_bitclock (k);
    k->bitn += k->bitp;
    }
kmv_next (k);
}

static void kmv_run (KMV *k, t_int64 until)
{
kmv_running = TRUE;
while (k->clk < until) {
    if (k->clk >= k->next)
        kmv_events (k);
    if (k->halt) {                                      /* master clear or INIT */
        k->halt = 0;
        t_restart (k);
        k->clk += TM_HALT;
        }
    if (k->idirty)
        kmv_requests (k);
    if (k->ilvl > ((k->psw >> 5) & 7)) {
        sim_debug (DBG_INT, &kmv_dev, "KMV%d: DCT11 interrupt %03o at %06o\n", KNUM (k), k->ivec, k->r[7]);
        k->wait = 0;
        t_trap (k, k->ivec);
        k->clk += TM_INT;
        continue;
        }
    if (k->wait) {
        k->clk = (k->next < until) ? k->next : until;
        continue;
        }
    if (k->psw & F_T) {
        k->clk += t_exec (k);
        if (!k->notrace)
            t_trap (k, 014);
        k->notrace = 0;
        }
    else {
        k->clk += t_exec (k);
        k->notrace = 0;
        }
    }
kmv_running = FALSE;
}

/* Service: run the DCT11 for some time.  While nothing happens it is a
   millisecond at a time */

static t_stat kmv_svc (UNIT *uptr)
{
int32 u = (int32) (uptr - kmv_unit) - KMV_UCTL;
KMV *k = &kmv_ctl[u];
int32 wait = KMV_CPUWAIT;
double n;

if ((u >= kmv_num) || (kmv_dev.flags & DEV_DIS))
    return SCPE_OK;
if (k->busy <= 0)
    n = KMV_CLK / 1000;
else if (kmv_rate)
    n = kmv_rate * KMV_CPUWAIT;
else {                                                  /* real speed */
    double ips = sim_timer_inst_per_sec ();

    wait = (int32) (ips * (KMV_RUNUS / 1000000.0));
    if (wait < KMV_CPUWAIT)
        wait = KMV_CPUWAIT;
    n = ((double) wait * KMV_CLK) / ips;
    if (n > KMV_CLK / 1000)
        n = KMV_CLK / 1000;
    }
if ((k->boost > 0) && !kmv_rate && (k->busy > 0)) {
    double m = (double) wait * KMV_HOST;

    k->boost -= wait;
    if ((m > n) && (kmv_part[u] > -KMV_BAHEAD)) {
        t_int64 until = k->clk + (t_int64) m;

        kmv_run (k, until);
        kmv_part[u] += n - m - (double) (k->clk - until);
        n = 0.0;
        }
    }
else if (kmv_part[u] < -1000.0)                         /* catching up: wait a quarter of it */
    n *= 4;
n += kmv_part[u];                                       /* what the last instruction took too much */
if (n >= 1.0) {
    t_int64 until = k->clk + (t_int64) n;

    kmv_run (k, until);
    kmv_part[u] = n - (double) (t_int64) n - (double) (k->clk - until);
    }
else
    kmv_part[u] = n;
if (k->busy > 0)
    k->busy--;
if (k->busy > 0)
    sim_activate (uptr, wait);
else
    sim_activate_after (uptr, 1000);
return SCPE_OK;
}

static void kmv_wake (KMV *k)                           /* full speed */
{
UNIT *uptr = &kmv_unit[KMV_UCTL + KNUM (k)];

k->busy = KMV_LAZY;
if (!sim_is_active (uptr) || (sim_activate_time (uptr) > KMV_CPUWAIT))
    sim_activate_abs (uptr, KMV_CPUWAIT);
}

static void kmv_power (KMV *k)                          /* power on */
{
int32 i;

memset (k, 0, sizeof (*k));
for (i = 0; i < 3; i++)
    k->ct[i].null = 1;
k->rtcn = KMV_NEVER;
kmv_busreset (k);
k->r[7] = T_POWER;
k->psw = 0340;
kmv_part[KNUM (k)] = 0.0;
}

/* Q-bus registers */

static void kmv_access (KMV *k)                         /* the time of an access by the host */
{
double *part = &kmv_part[KNUM (k)];

if (kmv_rate || kmv_running)
    return;
k->boost = KMV_BOOST;
kmv_run (k, k->clk + KMV_QBCYC);
if (*part > -KMV_AHEAD)
    *part -= KMV_QBCYC;
}

static t_stat kmv_rd (int32 *data, int32 PA, int32 access)
{
int32 u = ((PA - kmv_dib.ba) & IOPAGEMASK) / IOLN_KMV, reg = (PA >> 1) & 7;

if ((u < 0) || (u >= kmv_num))
    return SCPE_NXM;
if (access == READ)
    kmv_access (&kmv_ctl[u]);
*data = kmv_ctl[u].csr[reg];
sim_debug (DBG_REG, &kmv_dev, "KMV%d: SEL%o read %06o\n", u, reg * 2, *data);
return SCPE_OK;
}

static t_stat kmv_wr (int32 data, int32 PA, int32 access)
{
int32 u = ((PA - kmv_dib.ba) & IOPAGEMASK) / IOLN_KMV, reg = (PA >> 1) & 7;
KMV *k;

if ((u < 0) || (u >= kmv_num))
    return SCPE_NXM;
k = &kmv_ctl[u];
kmv_access (k);
sim_debug (DBG_REG, &kmv_dev, "KMV%d: %s%o written %06o\n", u, (access == WRITEB) ? "BSEL" : "SEL",
    (access == WRITEB) ? PA & 017 : reg * 2, data);
if (access == WRITEB)
    k->csr[reg] = (uint16) ((PA & 1) ? ((k->csr[reg] & 0377) | ((data & 0377) << 8)) :
        ((k->csr[reg] & 0177400) | (data & 0377)));
else
    k->csr[reg] = (uint16) data;
if ((access != WRITEB) || !(PA & 1)) {                  /* the low byte */
    if ((reg == 0) && (k->pc & PC_EC0))
        k->ff0 = k->idirty = 1;
    if ((reg == 1) && (k->pc & PC_EC2))
        k->ff2 = k->idirty = 1;
    }
if (k->start && !kmv_rate && !kmv_running) {
    t_int64 begin = k->clk;

    k->start = 0;
    while (!(k->pc & PC_EC0) && ((k->clk - begin) < KMV_START))
        kmv_run (k, k->clk + KMV_CLK / 100000);
    }
if ((reg == 0) && ((access != WRITEB) || (PA & 1))) {
    if (k->csr[0] & (B1_MCLR << 8))
        k->halt = 1;
    k->start = ((k->csr[0] & ((B1_RUN | B1_MCLR) << 8)) == (B1_RUN << 8)) && !(k->pc & PC_EC0);
    }
kmv_wake (k);
return SCPE_OK;
}

/* Network */

static t_stat kmv_poll_svc (UNIT *uptr)
{
int32 i, l, conn = 0;

kmv_polls++;
l = tmxr_poll_conn (&kmv_desc);
if (l >= 0) {
    kmv_ldsc[l].rcve = 1;
    sim_debug (DBG_FRM, &kmv_dev, "KMV%d: connected\n", l);
    }
tmxr_poll_rx (&kmv_desc);
tmxr_poll_tx (&kmv_desc);
for (i = 0; i < kmv_num; i++) {
    KMV *k = &kmv_ctl[i];

    sio_ext (k, CHA (k));                               /* the modem's signals */
    sio_ext (k, CHB (k));
    if (!kmv_ldsc[i].conn)
        continue;
    conn++;
    kmv_ldsc[i].rcve = 1;
    if (tmxr_rqln (&kmv_ldsc[i]))                       /* something came */
        kmv_wake (k);
    }
if (conn)
    sim_activate_after (uptr, 2000);
else
    sim_clock_coschedule (uptr, tmxr_poll);
return SCPE_OK;
}

static t_stat kmv_attach (UNIT *uptr, CONST char *cptr)
{
int32 u = (int32) (uptr - kmv_unit);
char s[CBUFSIZE];
t_stat r;

if (!cptr || !*cptr)
    return SCPE_ARG;
if ((u >= KMV_MAX) || (uptr->flags & UNIT_DIS))
    return SCPE_NOATT;
if (kmv_plug[u])
    return sim_messagef (SCPE_ARG, "The line has the loopback connector: SET KMV%d NOLOOPBACK first\n", u);
sprintf (s, "Line=%d,%.*s", u, (int) sizeof (s) - 20, cptr);
r = tmxr_open_master (&kmv_desc, s);
free (uptr->filename);
uptr->filename = tmxr_line_attach_string (&kmv_ldsc[u]);
if (r != SCPE_OK)
    return r;
uptr->flags |= UNIT_ATT;
kmv_newrate (&kmv_ctl[u]);
sim_activate_after (&kmv_unit[KMV_UPOLL], 100000);
return SCPE_OK;
}

static t_stat kmv_detach (UNIT *uptr)
{
int32 u = (int32) (uptr - kmv_unit), i, n = 0;
t_stat r;

if (!(uptr->flags & UNIT_ATT))
    return SCPE_OK;
uptr->flags &= ~UNIT_ATT;
r = tmxr_detach_ln (&kmv_ldsc[u]);
free (uptr->filename);
uptr->filename = NULL;
kmv_newrate (&kmv_ctl[u]);
sio_ext (&kmv_ctl[u], CHA (&kmv_ctl[u]));
sio_ext (&kmv_ctl[u], CHB (&kmv_ctl[u]));
for (i = 0; i < KMV_MAX; i++)
    n += (kmv_unit[i].flags & UNIT_ATT) != 0;
if (n == 0)
    sim_cancel (&kmv_unit[KMV_UPOLL]);
return r;
}

/* Reset: power on, or INIT, which halts the DCT11 like a master clear */

static t_stat kmv_reset (DEVICE *dptr)
{
static t_bool first = TRUE;
static uint8 on[KMV_MAX];                               /* has power */
static const UNIT line = { UDATA (NULL, UNIT_ATTABLE, 0) };
static const UNIT ctl = { UDATA (&kmv_svc, UNIT_IDLE | UNIT_DIS, 0) };
static const UNIT poll = { UDATA (&kmv_poll_svc, UNIT_IDLE | UNIT_DIS, 0) };
t_bool dis = (dptr->flags & DEV_DIS) != 0;
int32 i, att = 0;

if (first) {
    first = FALSE;
    for (i = 0; i < KMV_MAX; i++) {
        kmv_unit[i] = line;
        kmv_unit[KMV_UCTL + i] = ctl;
        kmv_speed[i] = KMV_DEFSPD;
        }
    kmv_unit[KMV_UPOLL] = poll;
    kmv_desc.packet = TRUE;
    kmv_desc.buffered = 16384;
    }
kmv_desc.notelnet = TRUE;
kmv_desc.dptr = &kmv_dev;
kmv_desc.uptr = &kmv_unit[KMV_UPOLL];
for (i = 0; i < KMV_MAX; i++) {
    KMV *k = &kmv_ctl[i];

    if (i < kmv_num)
        kmv_unit[i].flags &= ~UNIT_DIS;
    else
        kmv_unit[i].flags |= UNIT_DIS;
    sim_cancel (&kmv_unit[KMV_UCTL + i]);
    if (dis || (i >= kmv_num)) {
        on[i] = 0;
        kmv_power (k);
        continue;
        }
    if (!on[i] || (sim_switches & SWMASK ('P'))) {
        kmv_power (k);
        on[i] = 1;
        }
    else {
        k->halt = 1;
        k->qirq = 0;
        }
    sim_activate_after (&kmv_unit[KMV_UCTL + i], 1000);
    }
kmv_irq ();
for (i = 0; i < KMV_MAX; i++)
    att += (kmv_unit[i].flags & UNIT_ATT) != 0;
sim_cancel (&kmv_unit[KMV_UPOLL]);
if (att)
    sim_activate_after (&kmv_unit[KMV_UPOLL], 100000);
return auto_config (dptr->name, dis ? 0 : kmv_num);
}

/* SET and SHOW */

static t_stat kmv_set_num (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 i, n;
t_stat r;

if (cptr == NULL)
    return SCPE_ARG;
n = (int32) get_uint (cptr, 10, KMV_MAX, &r);
if ((r != SCPE_OK) || (n < 1))
    return SCPE_ARG;
for (i = n; i < KMV_MAX; i++)
    if (kmv_unit[i].flags & UNIT_ATT)
        return sim_messagef (SCPE_ALATT, "Detach KMV%d first\n", i);
kmv_num = n;
kmv_dib.lnt = n * IOLN_KMV;
return kmv_reset (&kmv_dev);
}

static t_stat kmv_show_num (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
fprintf (st, "devices=%d", kmv_num);
return SCPE_OK;
}

static t_stat kmv_set_rate (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 n;
t_stat r;

if (cptr == NULL)
    return SCPE_ARG;
if (sim_strcasecmp (cptr, "REAL") == 0) {
    kmv_rate = 0;
    return SCPE_OK;
    }
n = (int32) get_uint (cptr, 10, 1000, &r);
if ((r != SCPE_OK) || (n < 1))
    return SCPE_ARG;
kmv_rate = n;
return SCPE_OK;
}

static t_stat kmv_show_rate (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
if (kmv_rate)
    fprintf (st, "rate=%d", kmv_rate);
else
    fprintf (st, "rate=real");
return SCPE_OK;
}

static t_stat kmv_set_test (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 i;

if (cptr == NULL)
    return SCPE_ARG;
for (i = 0; i < 4; i++) {
    if (sim_strcasecmp (cptr, kmv_tests[i].name) == 0) {
        kmv_dip = i;
        return SCPE_OK;
        }
    }
return SCPE_ARG;
}

static t_stat kmv_show_test (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
fprintf (st, "selftest=%s", kmv_tests[kmv_dip].name);
return SCPE_OK;
}

static t_stat kmv_set_speed (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 n, u = (int32) (uptr - kmv_unit);
t_stat r;

if ((cptr == NULL) || (u < 0) || (u >= KMV_MAX))
    return SCPE_ARG;
n = (int32) get_uint (cptr, 10, 1000000, &r);
if ((r != SCPE_OK) || (n < 300))
    return sim_messagef (SCPE_ARG, "The speed is 300 to 1000000 bits per second\n");
kmv_speed[u] = n;
kmv_newrate (&kmv_ctl[u]);
return SCPE_OK;
}

static t_stat kmv_show_speed (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 u = (int32) (uptr - kmv_unit);

if (u < KMV_MAX)
    fprintf (st, "speed=%d", kmv_speed[u]);
return SCPE_OK;
}

static t_stat kmv_set_plug (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 u = (int32) (uptr - kmv_unit);

if (cptr || (u < 0) || (u >= KMV_MAX))
    return SCPE_ARG;
if (val && (uptr->flags & UNIT_ATT))
    return sim_messagef (SCPE_ALATT, "Detach the line first\n");
kmv_plug[u] = (uint8) val;
kmv_newrate (&kmv_ctl[u]);
sio_ext (&kmv_ctl[u], CHA (&kmv_ctl[u]));
sio_ext (&kmv_ctl[u], CHB (&kmv_ctl[u]));
return SCPE_OK;
}

static t_stat kmv_show_plug (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 u = (int32) (uptr - kmv_unit);

if (u < KMV_MAX)
    fprintf (st, "%s", kmv_plug[u] ? "loopback connector" : "no loopback connector");
return SCPE_OK;
}

static t_stat kmv_show_leds (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 u = (int32) (uptr - kmv_unit), m;
KMV *k;

if (u >= KMV_MAX)
    return SCPE_OK;
k = &kmv_ctl[u];
m = kmv_modem (k);
fprintf (st, "red %s, yellow %s, green %s; modem: DSR %s, CTS %s, CD %s\n",
    (k->pc & PC_RED) ? "on" : "off", (k->pc & PC_YEL) ? "on" : "off", (k->pc & PC_GRN) ? "on" : "off",
    (m & SG_DSR) ? "on" : "off", (m & SG_CTS) ? "on" : "off", (m & SG_DCD) ? "on" : "off");
return SCPE_OK;
}

static t_stat kmv_show_vec (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
return show_vec (st, uptr, ((kmv_num - 1) * (KMV_VSTEP / 4)) + 2, desc);
}

static const char *kmv_description (DEVICE *dptr)
{
return "KMV1A programmable communications controller";
}

static t_stat kmv_help_attach (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "The line is connected to a line of another simulator, point to point:\n\n");
fprintf (st, "   ATTACH KMVn port,Connect=host:port     listens and connects\n");
fprintf (st, "   ATTACH KMVn port,UDP,Connect=host:port the same with UDP\n");
fprintf (st, "   ATTACH KMVn Connect=host:port          connects\n");
fprintf (st, "   ATTACH KMVn port                       listens\n");
fprintf (st, "   DETACH KMVn\n\n");
fprintf (st, "The other end can be a KMV1A, KMS11, DUP11 or DPV11 that uses the same\n");
fprintf (st, "protocol.  An attached line has a modem that is switched on: clock and data\n");
fprintf (st, "set ready are there at once, the carrier while the line is connected.  UDP is\n");
fprintf (st, "for bit oriented protocols only.  With asynchronous firmware the connection\n");
fprintf (st, "carries plain characters (no Telnet).\n\n");
return SCPE_OK;
}

static t_stat kmv_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "KMV1A Programmable Communications Controller (KMV)\n\n");
fprintf (st, "The KMV1A (KMV11-A, M7500) is a Q-bus module with a DCT11 microprocessor,\n");
fprintf (st, "32 KB of RAM and one serial line.  The host loads firmware, which is PDP-11\n");
fprintf (st, "code, and that does the line protocol: HDLC, SDLC, X.25, BISYNC, DDCMP or\n");
fprintf (st, "asynchronous.  The simulator executes that code; it has no protocol of its\n");
fprintf (st, "own, so the device does nothing until a driver or program has loaded some.\n\n");
fprintf (st, "The ROM is not DEC's: it is new code with the documented functions (master\n");
fprintf (st, "clear, loading, starting, self-test, tests for DEC's diagnostics), and the\n");
fprintf (st, "kernel that DEC's firmware uses.  DEC's KMV1A driver kit (UWDRV) and X.25 link\n");
fprintf (st, "level kit (UWX25) for VMS run with it.  UWDRIVER needs address 764400 (octal)\n");
fprintf (st, "and vector 410, its defaults; on a VAX, where SIMH takes them in hexadecimal:\n\n");
fprintf (st, "   SET KMV CSR=20000900\n");
fprintf (st, "   SET KMV VECTOR=108\n\n");
fprintf (st, "   SET KMV DEVICES=n          number of KMV1As, 1 to 4; unit n is the line\n");
fprintf (st, "                              of number n\n");
fprintf (st, "   SET KMV SELFTEST=OFF       no self-test (switches E13-8 on, E29-10 on)\n");
fprintf (st, "   SET KMV SELFTEST=ONCE      once, at power-up and when the host asks for\n");
fprintf (st, "                              it (E13-8 on, E29-10 off; default)\n");
fprintf (st, "   SET KMV SELFTEST=LOOP      without end from power-up (both off)\n");
fprintf (st, "   SET KMV SELFTEST=EXTENDED  the same with the tests that need the loopback\n");
fprintf (st, "                              connector, more than an hour for each pass\n");
fprintf (st, "                              (E13-8 off, E29-10 on)\n");
fprintf (st, "   SHOW KMVn LEDS             lights of the module\n\n");
fprintf (st, "The self-test takes some seconds.  A master clear ends it, INIT does, too.\n\n");
fprintf (st, "Each KMV1A has 20 (octal) bytes of Q-bus addresses and two vectors, both\n");
fprintf (st, "floating.  SYSGEN calls it KMV11.\n\n");
fprintf (st, "Settings of a line:\n\n");
fprintf (st, "   SET KMVn SPEED=n           clock of the modem, 300 to 1000000 bits per\n");
fprintf (st, "                              second (default 56000)\n");
fprintf (st, "   SET KMVn LOOPBACK          loopback connector (H3255) instead of a modem\n");
fprintf (st, "   SET KMVn NOLOOPBACK        no connector (default)\n\n");
fprintf (st, "The DCT11 has the speed of the real one (6.912 MHz), and so have the timers\n");
fprintf (st, "and the lines; shortly after an access by the CPU it can run ahead, because a\n");
fprintf (st, "real CPU would have been slower.  Programs that count instructions to wait for\n");
fprintf (st, "the board, like DEC's diagnostics, may need a fixed relation to the CPU:\n\n");
fprintf (st, "   SET KMV RATE=REAL          real speed (default)\n");
fprintf (st, "   SET KMV RATE=n             DCT11 clocks for each instruction of the CPU,\n");
fprintf (st, "                              1 to 1000; about 20 is like a PDP-11/23\n\n");
kmv_help_attach (st, dptr, uptr, flag, cptr);
fprint_set_help (st, dptr);
fprint_show_help (st, dptr);
fprint_reg_help (st, dptr);
return SCPE_OK;
}
