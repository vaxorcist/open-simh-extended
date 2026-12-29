/* pdp11_duv.c: DU11 (Unibus) / DUV11 (Qbus) single line synchronous interface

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

   Except as contained in this notice, the names of the authors shall not be
   used in advertising or otherwise to promote the sale, use or other dealings
   in this Software without prior written authorization from the authors.

   du           DU11 Unibus single line programmable synchronous interface
   duv          DUV11 Qbus single line synchronous interface

   The DU11 and the DUV11 are the same interface for the program: five
   registers in four words (RXCSR, RXDBUF / PARCSR, TXCSR, TXDBUF), a
   character oriented synchronous (internal or external character sync) or
   isochronous receiver and transmitter, 5 to 8 data bits plus optional
   parity, no CRC hardware and no message framing: the program sends and
   receives every character of a protocol, sync characters and CRCs
   included.  (DEC's DECnet-11M software uses one driver for both; its
   DU11 and DUV11 down-line loaders are byte for byte the same.)  The two
   devices share one set of units, as the DUP and DPV of pdp11_dup.c do:
   DU is usable on a Unibus system, DUV on a Qbus system.

   Sources: DUV11 Line Interface Technical Manual EK-DUV11-TM-001, DU11
   User's Manual EK-DU11-OP-001 and Maintenance Manual EK-DU11-MM-001.
   Design and facts: docs/DUV11_design.md.

   The line: whole DDCMP messages without sync characters over TCP (tmxr
   packets, pdp11_ddcmp.h), the framing of SIMH's DMC11/DMR11/DMP11/DMV11
   and DUP11/DPV11, so a DU11/DUV11 can talk to any of them.  Transmit:
   the characters leaving the transmitter's shift register go through a
   DDCMP framer, which sends a message when it is complete according to
   its header (sync and fill characters between messages, and anything
   after a message, are not sent).  Receive: a message from the line is
   delivered character by character, at the character rate, with the
   board's sync search, strip sync, overrun and parity rules.

   Maintenance modes (TXCSR 12-11) are modelled bit by bit as the manuals
   describe them: internal and external loop clocked by the single step
   clock bit, system test by the board's 5 kHz test clock; nothing goes to
   the line in these modes.

   29-Dec-26    Ulli    DEC's diagnostics CZDUA-F (DU11) and CZDUQ-V (DUV11) pass
                        (known issues 257-259): maintenance modes: the empty
                        receive shift register no longer counts as line bits,
                        external sync and an idle transmitter start with one
                        clock pulse, external sync without search sync shows
                        the shift register in RXDBUF, the sync character is in
                        RXDBUF, the external loop has the clock edges of the
                        internal loop; the DU11 interrupts at BR5; each of the
                        two conditions of a vector interrupts by itself; TXDBUF
                        reads all ones on the DU11
   01-Dec-26    Ulli    ATTACH DUn/DUVn LOOPBACK (loopback test connector) stays
                        through a master reset and the maintenance modes
                        (sim_tmxr; known issue 147); the modem leads of a looped
                        line as DEC's test connector wires them: the DU11's H315
                        (DTR to carrier and CTS, RTS to ring, SEC XMIT to DSR
                        and SEC RCV), the DUV11's H325 (DTR to DSR and ring,
                        RTS to CTS and carrier, SEC XMIT to SEC RCV), chosen
                        with SET DUn/DUVn CONNECTOR=; the external loop mode
                        has the H315A; HELP Attach, Configuration Connector
   29-Nov-26    Ulli    Received messages are preceded by sync characters in
                        internal sync mode and the receiver hunts in them: a
                        program that resynchronizes between two messages (RSX
                        DECnet's DU driver) no longer loses the second one;
                        SPEED=0 character time 1000 instructions (was 400:
                        RSX's DU driver had receive overruns) (known issue 145)
   29-Nov-26    Ulli    Initial implementation (DU11 and DUV11, BOOT)
*/

#if defined (VM_VAX)                                    /* VAX version */
#include "vax_defs.h"
#else                                                   /* PDP-11 version */
#include "pdp11_defs.h"
#endif

#include "sim_tmxr.h"
#include "pdp11_ddcmp.h"
#if defined (VM_PDP11)
#include "pdp11_duv_boot.h"                             /* BOOT DUVn: the MOP bootstrap */
#endif

#if !defined (READC)                                    /* VAX: no console read access code */
#define READC           (-1)
#endif

#if !defined (DUV_LINES)
#define DUV_LINES       8
#endif
#define INITIAL_DUV_LINES 1
#define IOLN_DUV        010                             /* bytes of I/O space per line */

#define DUV_WAIT        1000    /* character time at SPEED=0 (instructions): about
                                   9600 bit/s on a 1-MIPS PDP-11; 400 gave RSX DECnet's
                                   DU driver receive overruns (known issue 145) */
#define DUV_WAIT_MIN    20      /* shortest character time (instructions) */
#define DUV_CONNECT_POLL 2      /* seconds between connection polls (no connection) */
#define DUV_TSTCLK      5000    /* system test clock (Hz) */
#define DUV_TRAILSYN    2       /* fill characters delivered after a received message */
#define DUV_LEADSYN     8       /* sync characters before a received message (internal
                                   sync): a DDCMP sender sends them before every message,
                                   and a receiver that a program resynchronizes between
                                   two messages hunts for sync in them */
#define DUV_MAXMSG      (DDCMP_HEADER_SIZE + 0x3FFF + DDCMP_CRC_SIZE)

extern int32 IREQ (HLVL);
extern int32 tmxr_poll;                                 /* calibrated delay */
extern int32 clk_tps;                                   /* clock ticks per second */
extern int32 tmr_poll;                                  /* instructions per tick */

/* RXCSR - 16XXX0 - receiver status register */

#define RXCSR_M_DTR     0000002                         /* data terminal ready (r/w) */
#define RXCSR_M_RTS     0000004                         /* request to send (r/w) */
#define RXCSR_M_SECXMT  0000010                         /* secondary transmit data (r/w) */
#define RXCSR_M_SCHSYN  0000020                         /* search sync (r/w) */
#define RXCSR_M_DSIE    0000040                         /* data set interrupt enable (r/w) */
#define RXCSR_M_RXIE    0000100                         /* receiver interrupt enable (r/w) */
#define RXCSR_M_RXDONE  0000200                         /* receiver done (r/o) */
#define RXCSR_M_STRSYN  0000400                         /* strip sync (r/w) */
#define RXCSR_M_DSR     0001000                         /* data set ready (r/o) */
#define RXCSR_M_SECRX   0002000                         /* secondary receive data (r/o) */
#define RXCSR_M_RXACT   0004000                         /* receiver active (r/o) */
#define RXCSR_M_DCD     0010000                         /* carrier (r/o) */
#define RXCSR_M_CTS     0020000                         /* clear to send (r/o) */
#define RXCSR_M_RING    0040000                         /* ring (r/o) */
#define RXCSR_M_DSCHNG  0100000                         /* data set change (r/o) */
#define RXCSR_WRITEABLE (RXCSR_M_STRSYN|RXCSR_M_RXIE|RXCSR_M_DSIE|RXCSR_M_SCHSYN|\
                         RXCSR_M_SECXMT|RXCSR_M_RTS|RXCSR_M_DTR)
#define RXCSR_OPTCLR    (RXCSR_M_SECXMT|RXCSR_M_RTS|RXCSR_M_DTR) /* cleared only with SW1/W4 */
#define RXCSR_MODEM     (RXCSR_M_RING|RXCSR_M_CTS|RXCSR_M_DCD|RXCSR_M_DSR|RXCSR_M_SECRX)

static BITFIELD duv_rxcsr_bits[] = {
    BITNCF(1),                                  /* not used */
    BIT(DTR),                                   /* data terminal ready */
    BIT(RTS),                                   /* request to send */
    BIT(SECXMT),                                /* secondary transmit data */
    BIT(SCHSYN),                                /* search sync */
    BIT(DSIE),                                  /* data set interrupt enable */
    BIT(RXIE),                                  /* receiver interrupt enable */
    BIT(RXDONE),                                /* receiver done */
    BIT(STRSYN),                                /* strip sync */
    BIT(DSR),                                   /* data set ready */
    BIT(SECRX),                                 /* secondary receive data */
    BIT(RXACT),                                 /* receiver active */
    BIT(DCD),                                   /* carrier */
    BIT(CTS),                                   /* clear to send */
    BIT(RING),                                  /* ring */
    BIT(DSCHNG),                                /* data set change */
    ENDBITS
};

/* RXDBUF - 16XXX2 - receiver data buffer (read) */

#define RXDBUF_M_DATA   0000377                         /* character (with parity for < 8 bits) */
#define RXDBUF_M_PARERR 0010000                         /* parity error */
#define RXDBUF_M_FRMERR 0020000                         /* framing error (isochronous) */
#define RXDBUF_M_OVRN   0040000                         /* overrun */
#define RXDBUF_M_RXERR  0100000                         /* error (OR of 14-12) */

static BITFIELD duv_rxdbuf_bits[] = {
    BITF(DATA,8),                               /* received character */
    BITNCF(4),                                  /* not used */
    BIT(PARERR),                                /* parity error */
    BIT(FRMERR),                                /* framing error */
    BIT(OVRN),                                  /* overrun */
    BIT(RXERR),                                 /* receiver error */
    ENDBITS
};

/* PARCSR - 16XXX2 - parameter status register (write) */

#define PARCSR_M_SYNC   0000377                         /* sync register (also the fill character) */
#define PARCSR_M_PAREVN 0000400                         /* even parity */
#define PARCSR_M_PARENB 0001000                         /* parity enable */
#define PARCSR_V_WLEN   10                              /* word length - 5 */
#define PARCSR_M_WLEN   03
#define PARCSR_V_MODE   12                              /* mode */
#define PARCSR_M_MODE   03
#define MODE_ISO        0                               /* isochronous */
#define MODE_ILLEGAL    1                               /* not used */
#define MODE_EXTSYN     2                               /* external synchronous */
#define MODE_INTSYN     3                               /* internal synchronous */
#define PARCSR_WRITEABLE 0037777

static const char *duv_modes[] = {"ISO", "ILL", "EXT", "INT"};

static BITFIELD duv_parcsr_bits[] = {
    BITF(SYNC,8),                               /* sync register */
    BIT(PAREVN),                                /* even parity */
    BIT(PARENB),                                /* parity enable */
    BITF(WLEN,2),                               /* word length - 5 */
    BITFNAM(MODE,2,duv_modes),                  /* mode */
    BITNCF(2),                                  /* not used */
    ENDBITS
};

/* TXCSR - 16XXX4 - transmitter status register */

#define TXCSR_M_BREAK   0000001                         /* break (r/w) */
#define TXCSR_M_HALFDUP 0000010                         /* half duplex (r/w) */
#define TXCSR_M_SEND    0000020                         /* send (r/w) */
#define TXCSR_M_DNAIE   0000040                         /* DNA interrupt enable (r/w) */
#define TXCSR_M_TXIE    0000100                         /* TX interrupt enable (r/w) */
#define TXCSR_M_TXDONE  0000200                         /* TX done (r/o) */
#define TXCSR_M_MSTRST  0000400                         /* master reset (w, reads 0) */
#define TXCSR_M_RXINP   0002000                         /* receiver input (r/o) */
#define TXCSR_V_MAINT   11                              /* maintenance mode */
#define TXCSR_M_MAINT   03
#define MAINT_NORMAL    0
#define MAINT_INTLOOP   1                               /* internal loop */
#define MAINT_EXTLOOP   2                               /* external loop */
#define MAINT_SYSTEST   3                               /* system test */
#define TXCSR_M_SSCLK   0020000                         /* single step clock (r/w) */
#define TXCSR_M_MDATA   0040000                         /* maintenance data (r/w) */
#define TXCSR_M_DNA     0100000                         /* data not available (r/o) */
#define TXCSR_WRITEABLE (TXCSR_M_MDATA|TXCSR_M_SSCLK|(TXCSR_M_MAINT << TXCSR_V_MAINT)|\
                         TXCSR_M_TXIE|TXCSR_M_DNAIE|TXCSR_M_SEND|TXCSR_M_HALFDUP|TXCSR_M_BREAK)
#define TXCSR_GETMAINT(x) (((x) >> TXCSR_V_MAINT) & TXCSR_M_MAINT)

static const char *duv_maints[] = {"NORMAL", "INTLOOP", "EXTLOOP", "SYSTEST"};

static BITFIELD duv_txcsr_bits[] = {
    BIT(BREAK),                                 /* break */
    BITNCF(2),                                  /* not used */
    BIT(HALFDUP),                               /* half duplex */
    BIT(SEND),                                  /* send */
    BIT(DNAIE),                                 /* DNA interrupt enable */
    BIT(TXIE),                                  /* TX interrupt enable */
    BIT(TXDONE),                                /* TX done */
    BIT(MSTRST),                                /* master reset */
    BITNCF(1),                                  /* not used */
    BIT(RXINP),                                 /* receiver input */
    BITFNAM(MAINT,2,duv_maints),                /* maintenance mode */
    BIT(SSCLK),                                 /* single step clock */
    BIT(MDATA),                                 /* maintenance data */
    BIT(DNA),                                   /* data not available */
    ENDBITS
};

/* TXDBUF - 16XXX6 - transmitter data buffer (write) */

#define TXDBUF_M_DATA   0000377

static BITFIELD duv_txdbuf_bits[] = {
    BITF(DATA,8),                               /* character */
    BITNCF(8),                                  /* not used */
    ENDBITS
};

/* Per line state */

typedef struct {
    /* registers as the program sees them */
    uint16      rxcsr;                          /* RXCSR (modem status bits kept current) */
    uint16      rxdbuf;                         /* RXDBUF */
    uint16      parcsr;                         /* PARCSR as written */
    uint16      txcsr;                          /* TXCSR (DNA, TX done, ...) */
    uint16      txdbuf;                         /* transmitter holding register */
    /* option switches (DUV11 E55, DU11 jumpers) */
    t_bool      clropt;                         /* SW1 / W4: INIT clears RXCSR 3-1 */
    t_bool      onesync;                        /* SW4 / W2: sync on one sync character */
    t_bool      sysclk;                         /* SW7: system test clock present */
    uint8       connector;                      /* loopback connector: 0 the board's own
                                                   (DU11 H315, DUV11 H325), 1 H315, 2 H325 */
    /* line timing */
    uint32      speed;                          /* bits per second (0: unrestricted) */
    int32       corruption;                     /* corruption troll appetite */
    /* transmitter (normal mode, character level) */
    t_bool      hold_full;                      /* holding register loaded, not yet shifted */
    t_bool      tx_busy;                        /* a character is in the shift register */
    t_bool      tx_fillpause;                   /* sending fill, DNA set: no event until DNA is read */
    uint8       *fbuf;                          /* DDCMP framer: the message being sent */
    uint32      flen;                           /* bytes in fbuf */
    t_bool      fpending;                       /* complete message waits for the line */
    uint32      txmsgs, txdrop;                 /* messages sent, messages dropped */
    /* receiver (normal mode, character level) */
    uint8       *rbuf;                          /* message being received (+ fill) */
    uint32      rlen, rpos;                     /* its length, next byte */
    uint32      rlead;                          /* leading sync characters in rbuf */
    uint32      rhunt;                          /* internal sync: sync characters seen
                                                   in a row while hunting */
    uint32      rxmsgs;                         /* messages received */
    /* interrupt request edges */
    uint8       rxcond, txcond;                 /* conditions that are true (bit 0 done, bit 1
                                                   data set change / data not available) */
    uint8       rxreq, txreq;                   /* conditions whose request waits for the CPU */
    /* bit-level engine (maintenance modes) */
    uint32      b_txseq;                        /* bits still to send of the current character */
    int32       b_txn;                          /* how many */
    int32       b_txout;                        /* transmitter output (1 mark, 0 space) */
    t_bool      b_txact;                        /* transmitter has started (fill when empty) */
    t_bool      b_txstart;                      /* idle transmitter: the starting clock pulse
                                                   has come, the first bit follows */
    uint32      b_rxsh;                         /* receiver shift register */
    int32       b_rxcnt;                        /* bits of the current character so far */
    int32       b_rxstate;                      /* 0 hunting, 1 one sync seen, 2 framing, 3 iso start,
                                                   4 external sync: takes effect with the next clock */
    int32       b_clkphase;                     /* system test clock: next edge (0 positive, 1 negative) */
    } DUVLINE;

static DUVLINE duv_line[DUV_LINES];
static uint32 duv_rxi = 0;                      /* receive interrupt requests (bit per line) */
static uint32 duv_txi = 0;                      /* transmit interrupt requests (bit per line) */
static uint8 duv_progtype[DUV_LINES];           /* BOOT: MOP program type (0 secondary) */

static TMLN *duv_ldsc = NULL;                                  /* line descriptors */
static TMXR duv_desc = { INITIAL_DUV_LINES, 0, 0, NULL };      /* mux descriptor */

/* Units: line units 0..DUV_LINES-1 (attachable, transmitter events),
   receiver event units DUV_LINES..2*DUV_LINES-1, the poll unit last. */

#define DUV_RXUNIT(l)   (duv_units + DUV_LINES + (l))
#define DUV_POLLUNIT    (duv_units + 2 * DUV_LINES)
static UNIT duv_units[2 * DUV_LINES + 1];

static t_stat duv_rd (int32 *data, int32 PA, int32 access);
static t_stat duv_wr (int32 data, int32 PA, int32 access);
static t_stat duv_tx_svc (UNIT *uptr);
static t_stat duv_rx_svc (UNIT *uptr);
static t_stat duv_poll_svc (UNIT *uptr);
static t_stat duv_reset (DEVICE *dptr);
static t_stat duv_attach (UNIT *uptr, CONST char *ptr);
static t_stat duv_detach (UNIT *uptr);
static int32 duv_rxinta (void);
static int32 duv_txinta (void);
static t_stat duv_setnl (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat duv_setspeed (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat duv_showspeed (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat duv_setcorrupt (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat duv_showcorrupt (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat duv_setsw (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat duv_setconn (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static int32 duv_conn (int32 l);
static t_stat duv_showconn (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat duv_showsw (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat duv_showstats (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
#if defined (VM_PDP11)
static t_stat duv_boot (int32 unitno, DEVICE *dptr);
#define DUV_BOOT_RTN    &duv_boot
static t_stat duv_setprogram (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat duv_showprogram (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
#else
#define DUV_BOOT_RTN    NULL                            /* VAX: no BOOT */
#endif
static t_stat duv_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
static t_stat duv_help_attach (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
static const char *duv_description (DEVICE *dptr);
static void duv_clear (int32 l);
static void duv_get_modem (int32 l);
static void duv_set_modem (int32 l);
static void duv_update_ints (int32 l);
static void duv_set_req (void);
static void duv_rx_start (int32 l);
static void duv_tx_abort (int32 l, const char *why);
static void duv_bit_reset (int32 l);
static void duv_bit_txclock (int32 l);
static void duv_bit_rxclock (int32 l);
static int32 duv_bit_rxinput (int32 l);

/* DUV data structures */

DIB duv_dib = {
    IOBA_AUTO,
    IOLN_DUV * INITIAL_DUV_LINES,
    &duv_rd,                                    /* read */
    &duv_wr,                                    /* write */
    2,                                          /* # of vectors */
    IVCL (DUVRX),
    VEC_AUTO,
    { &duv_rxinta, &duv_txinta },               /* int. ack. routines */
    IOLN_DUV,                                   /* IO space per line */
    };

static UNIT duv_unit_template = {
    UDATA (&duv_tx_svc, UNIT_ATTABLE|UNIT_IDLE, 0),
    };
static UNIT duv_rxunit_template = {
    UDATA (&duv_rx_svc, UNIT_DIS|UNIT_IDLE, 0),
    };
static UNIT duv_poll_unit_template = {
    UDATA (&duv_poll_svc, UNIT_DIS|UNIT_IDLE, 0),
    };

static REG duv_reg[] = {
    { STRDATADF (RXCSR,  duv_line[0].rxcsr,  DEV_RDX, 16, 0, DUV_LINES, sizeof(DUVLINE), 0, "receiver status register", duv_rxcsr_bits) },
    { STRDATADF (RXDBUF, duv_line[0].rxdbuf, DEV_RDX, 16, 0, DUV_LINES, sizeof(DUVLINE), 0, "receiver data buffer", duv_rxdbuf_bits) },
    { STRDATADF (PARCSR, duv_line[0].parcsr, DEV_RDX, 16, 0, DUV_LINES, sizeof(DUVLINE), 0, "parameter status register", duv_parcsr_bits) },
    { STRDATADF (TXCSR,  duv_line[0].txcsr,  DEV_RDX, 16, 0, DUV_LINES, sizeof(DUVLINE), 0, "transmitter status register", duv_txcsr_bits) },
    { STRDATADF (TXDBUF, duv_line[0].txdbuf, DEV_RDX, 16, 0, DUV_LINES, sizeof(DUVLINE), 0, "transmitter holding register", duv_txdbuf_bits) },
    { GRDATAD   (RXINT,  duv_rxi, DEV_RDX, DUV_LINES, 0, "receive interrupt requests") },
    { GRDATAD   (TXINT,  duv_txi, DEV_RDX, DUV_LINES, 0, "transmit interrupt requests") },
    { STRDATAD  (SPEED,  duv_line[0].speed, 10, 32, 0, DUV_LINES, sizeof(DUVLINE), REG_HRO, "line bit rate (0: unrestricted)") },
    { NULL }
    };

static MTAB duv_mod[] = {
    { MTAB_XTD|MTAB_VUN,          0, "SPEED", "SPEED=bits/sec (0=unrestricted)",
        &duv_setspeed, &duv_showspeed, NULL, "Line bit rate" },
    { MTAB_XTD|MTAB_VUN,          0, "CORRUPTION", "CORRUPTION=factor (0=uncorrupted)",
        &duv_setcorrupt, &duv_showcorrupt, NULL, "Corruption factor (0.1% of messages)" },
    { MTAB_XTD|MTAB_VUN,          1, NULL, "CLEAR",
        &duv_setsw, NULL, NULL, "Optional clear on: INIT/master reset clear DTR, RTS, SEC XMIT" },
    { MTAB_XTD|MTAB_VUN,          0, NULL, "NOCLEAR",
        &duv_setsw, NULL, NULL, "Optional clear off: INIT/master reset keep DTR, RTS, SEC XMIT" },
    { MTAB_XTD|MTAB_VUN,          3, NULL, "ONESYNC",
        &duv_setsw, NULL, NULL, "Receiver synchronizes on one sync character" },
    { MTAB_XTD|MTAB_VUN,          2, NULL, "TWOSYNC",
        &duv_setsw, NULL, NULL, "Receiver synchronizes on two sync characters" },
    { MTAB_XTD|MTAB_VUN,          5, NULL, "SYSCLOCK",
        &duv_setsw, NULL, NULL, "System test clock present (DUV11 switch SW7 on)" },
    { MTAB_XTD|MTAB_VUN,          4, NULL, "NOSYSCLOCK",
        &duv_setsw, NULL, NULL, "System test clock absent" },
    { MTAB_XTD|MTAB_VUN,          0, "CONNECTOR", "CONNECTOR={DEFAULT|H315|H325}",
        &duv_setconn, &duv_showconn, NULL, "Loopback test connector of ATTACH ... LOOPBACK" },
    { MTAB_XTD|MTAB_VUN|MTAB_NMO, 0, "SWITCHES", NULL,
        NULL, &duv_showsw, NULL, "Display option switches" },
    { MTAB_XTD|MTAB_VUN|MTAB_NMO, 0, "STATISTICS", NULL,
        NULL, &duv_showstats, NULL, "Display message counts" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 010, "ADDRESS", "ADDRESS",
        &set_addr, &show_addr, NULL, "Bus address" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 1, "VECTOR", "VECTOR",
        &set_vec, &show_vec_mux, (void *) &duv_desc, "Interrupt vector" },
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 1, "CONNECTIONS", NULL,
        NULL, &tmxr_show_cstat, (void *) &duv_desc, "Display current connections" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "LINES", "LINES=n",
        &duv_setnl, &tmxr_show_lines, (void *) &duv_desc, "Display number of lines" },
#if defined (VM_PDP11)
    { MTAB_XTD|MTAB_VUN,          0, "PROGRAM", "PROGRAM={SECONDARY|TERTIARY|SYSTEM}",
        &duv_setprogram, &duv_showprogram, NULL, "Program BOOT asks the load host for" },
#endif
    { 0 }
    };

/* debugging bitmaps */
#define DBG_REG  0x0001                                 /* register reads and writes */
#define DBG_INT  0x0002                                 /* interrupts */
#define DBG_BIT  0x0004                                 /* bit-level maintenance engine */
#define DBG_CHR  0x0008                                 /* characters through the transmitter and receiver */
#define DBG_PKT  (TMXR_DBG_PXMT|TMXR_DBG_PRCV)          /* packets */
#define DBG_XMT  TMXR_DBG_XMT                           /* transmitted data */
#define DBG_RCV  TMXR_DBG_RCV                           /* received data */
#define DBG_MDM  TMXR_DBG_MDM                           /* modem signal transitions */
#define DBG_CON  TMXR_DBG_CON                           /* connection activities */
#define DBG_TRC  TMXR_DBG_TRC                           /* routine calls */
#define DBG_ASY  TMXR_DBG_ASY                           /* asynchronous activities */
#define DBG_DAT  DDCMP_DBG_PDAT                         /* packet data (with PKT) */

static DEBTAB duv_debug[] = {
  {"REG",    DBG_REG, "register reads and writes"},
  {"INT",    DBG_INT, "interrupts"},
  {"BIT",    DBG_BIT, "bit-level maintenance engine"},
  {"CHR",    DBG_CHR, "characters sent and received"},
  {"PKT",    DBG_PKT, "DDCMP messages"},
  {"XMT",    DBG_XMT, "transmitted data"},
  {"RCV",    DBG_RCV, "received data"},
  {"MDM",    DBG_MDM, "modem signals"},
  {"CON",    DBG_CON, "connections"},
  {"TRC",    DBG_TRC, "routine calls"},
  {"ASY",    DBG_ASY, "asynchronous activities"},
  {"DATA",   DBG_DAT, "message contents (with PKT)"},
  {0}
};

/* Two devices with the same units, as DUP/DPV in pdp11_dup.c: DU on the
   Unibus, DUV on the Qbus; duv_reset lets only the one of the system's bus
   be enabled.  DUVDPTR is the device in use. */

DEVICE du_dev = {
    "DU", duv_units, duv_reg, duv_mod,
    2 * DUV_LINES + 1, 10, 31, 1, DEV_RDX, 8,
    NULL, NULL, &duv_reset,
    DUV_BOOT_RTN, &duv_attach, &duv_detach,
    &duv_dib, DEV_DIS | DEV_DISABLE | DEV_UBUS | DEV_DEBUG | DEV_DONTAUTO, 0,
    duv_debug, NULL, NULL, &duv_help, &duv_help_attach, &duv_desc,
    &duv_description
    };

DEVICE duv_dev = {
    "DUV", duv_units, duv_reg, duv_mod,
    2 * DUV_LINES + 1, 10, 31, 1, DEV_RDX, 8,
    NULL, NULL, &duv_reset,
    DUV_BOOT_RTN, &duv_attach, &duv_detach,
    &duv_dib, DEV_DIS | DEV_DISABLE | DEV_QBUS | DEV_DEBUG | DEV_DONTAUTO, 0,
    duv_debug, NULL, NULL, &duv_help, &duv_help_attach, &duv_desc,
    &duv_description
    };

#define DUVDPTR ((UNIBUS) ? &du_dev : &duv_dev)

static const char *duv_rd_regs[] = {"RXCSR ", "RXDBUF", "TXCSR ", "TXDBUF"};
static const char *duv_wr_regs[] = {"RXCSR ", "PARCSR", "TXCSR ", "TXDBUF"};

/* Parameters from PARCSR */

static int32 duv_mode (int32 l)                 /* MODE_ISO, _EXTSYN, _INTSYN (_ILLEGAL) */
{
return (duv_line[l].parcsr >> PARCSR_V_MODE) & PARCSR_M_MODE;
}

static int32 duv_wlen (int32 l)                 /* data bits per character (5-8) */
{
return 5 + ((duv_line[l].parcsr >> PARCSR_V_WLEN) & PARCSR_M_WLEN);
}

static t_bool duv_parity (int32 l)              /* parity bit added to each character */
{
return (duv_line[l].parcsr & PARCSR_M_PARENB) != 0;
}

static int32 duv_parbit (int32 l, uint32 data)  /* the parity bit for data */
{
int32 ones = 0, i;

for (i = 0; i < duv_wlen (l); i++)
    ones += (data >> i) & 1;
if (duv_line[l].parcsr & PARCSR_M_PAREVN)
    return ones & 1;                            /* even: total number of ones even */
return (ones & 1) ^ 1;                          /* odd */
}

static t_bool duv_syncmode (int32 l)            /* internal or external synchronous */
{
return (duv_mode (l) & 2) != 0;
}

static int32 duv_maint (int32 l)
{
return TXCSR_GETMAINT (duv_line[l].txcsr);
}

/* Character time in instructions: SPEED gives the real time of a
   character (bits per character / bit rate), else DUV_WAIT. */

static int32 duv_ctime (int32 l)
{
int32 bits = duv_wlen (l) + (duv_parity (l) ? 1 : 0) + ((duv_mode (l) == MODE_ISO) ? 2 : 0);
double t;

if (duv_line[l].speed == 0)
    return DUV_WAIT;
t = ((double)tmr_poll * (double)clk_tps * (double)bits) / (double)duv_line[l].speed;
if (t < DUV_WAIT_MIN)
    t = DUV_WAIT_MIN;
if (t > 100000000.0)
    t = 100000000.0;
return (int32)t;
}

/* The receiver can take characters: search sync set, no half-duplex
   transmission (the receiver clock is inhibited then). */

static t_bool duv_rx_enabled (int32 l)
{
DUVLINE *dl = &duv_line[l];

if (!(dl->rxcsr & RXCSR_M_SCHSYN))
    return FALSE;
if ((dl->txcsr & TXCSR_M_HALFDUP) && (dl->txcsr & TXCSR_M_SEND))
    return FALSE;
return TRUE;
}

/* I/O page read */

static t_stat duv_rd (int32 *data, int32 PA, int32 access)
{
static BITFIELD *bitdefs[] = {duv_rxcsr_bits, duv_rxdbuf_bits, duv_txcsr_bits, duv_txdbuf_bits};
int32 l = ((PA - duv_dib.ba) >> 3);
int32 reg = (PA >> 1) & 03;
DUVLINE *dl;
uint16 orig;

if ((l < 0) || (l >= duv_desc.lines))
    return SCPE_IERR;
dl = &duv_line[l];
switch (reg) {

    case 00:                                    /* RXCSR */
        duv_get_modem (l);
        orig = dl->rxcsr;
        *data = dl->rxcsr;
        if (access != READC)                    /* (the console reads without strobes) */
            dl->rxcsr &= ~RXCSR_M_DSCHNG;       /* read strobe clears data set change */
        break;

    case 01:                                    /* RXDBUF */
        orig = dl->rxdbuf;
        *data = dl->rxdbuf;
        if (access != READC) {
            dl->rxcsr &= ~RXCSR_M_RXDONE;       /* read strobe clears RX done and the errors */
            dl->rxdbuf &= RXDBUF_M_DATA;
            }
        break;

    case 02:                                    /* TXCSR */
        orig = dl->txcsr;
        dl->txcsr &= ~TXCSR_M_RXINP;
        if (((duv_maint (l) == MAINT_INTLOOP) || (duv_maint (l) == MAINT_EXTLOOP)) &&
            duv_bit_rxinput (l))
            dl->txcsr |= TXCSR_M_RXINP;         /* the receiver's input, live */
        *data = dl->txcsr;
        if ((access != READC) && (dl->txcsr & TXCSR_M_DNA)) {  /* read strobe clears DNA */
            dl->txcsr &= ~TXCSR_M_DNA;
            if (dl->tx_fillpause) {             /* fill goes on: DNA again next character */
                dl->tx_fillpause = FALSE;
                sim_activate (duv_units + l, duv_ctime (l));
                }
            }
        break;

    default:                                    /* TXDBUF: write-only, the data */
        orig = 0;                               /*   lines are not driven: */
        *data = (UNIBUS) ? 0177777 : 0;         /*   DU11 all ones (CZDUA test 6), DUV11 0 (CZDUQ) */
        break;
    }
duv_update_ints (l);
sim_debug (DBG_REG, DUVDPTR, "duv_rd(line %d, PA=0x%08X [%s], data=0%06o) ", l, PA, duv_rd_regs[reg], *data);
sim_debug_bits (DBG_REG, DUVDPTR, bitdefs[reg], (uint32)orig, (uint32)*data, TRUE);
return SCPE_OK;
}

/* I/O page write */

static t_stat duv_wr (int32 data, int32 PA, int32 access)
{
static BITFIELD *bitdefs[] = {duv_rxcsr_bits, duv_parcsr_bits, duv_txcsr_bits, duv_txdbuf_bits};
int32 l = ((PA - duv_dib.ba) >> 3);
int32 reg = (PA >> 1) & 03;
DUVLINE *dl;
uint16 orig, cur;
int32 newmaint, oldmaint;

if ((l < 0) || (l >= duv_desc.lines))
    return SCPE_IERR;
dl = &duv_line[l];
switch (reg) {                                  /* current contents for byte merges */
    case 00: cur = dl->rxcsr;  break;
    case 01: cur = dl->parcsr; break;
    case 02: cur = dl->txcsr;  break;
    default: cur = dl->txdbuf; break;
    }
orig = cur;
if (access == WRITEB) {
    if (PA & 1) {
        if (reg == 03) {                        /* TXDBUF high byte: not used, no load */
            sim_debug (DBG_REG, DUVDPTR, "duv_wr(line %d, TXDBUF high byte 0%03o) ignored\n", l, data & 0377);
            return SCPE_OK;
            }
        data = ((data & 0377) << 8) | (cur & 0377);
        }
    else
        data = (cur & 0177400) | (data & 0377);
    }

switch (reg) {

    case 00:                                    /* RXCSR */
        dl->rxcsr = (dl->rxcsr & ~RXCSR_WRITEABLE) | (data & RXCSR_WRITEABLE);
        if ((orig ^ dl->rxcsr) & (RXCSR_M_DTR|RXCSR_M_RTS|RXCSR_M_SECXMT))
            duv_set_modem (l);
        if ((orig & RXCSR_M_SCHSYN) && !(dl->rxcsr & RXCSR_M_SCHSYN)) {   /* search sync off */
            dl->rxcsr &= ~RXCSR_M_RXACT;        /*   synchronization lost */
            dl->rhunt = 0;
            if (dl->rlen && (dl->rpos < dl->rlead)) {   /* still in the sync characters */
                sim_cancel (DUV_RXUNIT (l));    /*   before the message: it waits, */
                }                               /*   the receiver hunts again on */
            else if (dl->rlen) {
                sim_debug (DBG_PKT, DUVDPTR, "line %d: receiver off, rest of the message (%d bytes) lost\n",
                           l, dl->rlen - dl->rpos);
                dl->rlen = dl->rpos = 0;
                sim_cancel (DUV_RXUNIT (l));
                }
            duv_bit_reset (l);
            }
        if (!(orig & RXCSR_M_SCHSYN) && (dl->rxcsr & RXCSR_M_SCHSYN)) {   /* search sync on */
            if (duv_mode (l) != MODE_INTSYN)
                dl->rxcsr |= RXCSR_M_RXACT;     /*   external sync, isochronous: follows */
            dl->b_rxstate = (duv_mode (l) == MODE_EXTSYN) ? 4 : 0;
            dl->b_rxcnt = 0;
            if (duv_maint (l) == MAINT_NORMAL)
                duv_rx_start (l);
            }
        break;

    case 01:                                    /* PARCSR */
        dl->parcsr = data & PARCSR_WRITEABLE;
        break;

    case 02:                                    /* TXCSR */
        if (data & TXCSR_M_MSTRST) {            /* master reset: a clear pulse */
            sim_debug (DBG_REG, DUVDPTR, "duv_wr(line %d, TXCSR) master reset\n", l);
            duv_clear (l);
            return SCPE_OK;
            }
        oldmaint = duv_maint (l);
        dl->txcsr = (dl->txcsr & ~TXCSR_WRITEABLE) | (data & TXCSR_WRITEABLE);
        newmaint = duv_maint (l);
        if (newmaint != oldmaint) {             /* maintenance mode changed */
            sim_cancel (duv_units + l);
            sim_cancel (DUV_RXUNIT (l));
            dl->tx_busy = dl->tx_fillpause = FALSE;
            duv_tx_abort (l, "maintenance mode changed");
            dl->rlen = dl->rpos = 0;
            duv_bit_reset (l);
            dl->b_txact = dl->b_txstart = FALSE;
            dl->b_txn = 0;
            dl->b_txout = 1;
            tmxr_set_line_loopback (&duv_ldsc[l], newmaint == MAINT_EXTLOOP);  /* H315A loops the modem lines */
            duv_get_modem (l);                  /*   (the device's own loop: a connector stays) */
            if ((newmaint == MAINT_SYSTEST) && dl->sysclk)
                sim_activate (duv_units + l, 1);
            sim_debug (DBG_BIT, DUVDPTR, "line %d: maintenance mode %s\n", l, duv_maints[newmaint]);
            }
        if (((newmaint == MAINT_INTLOOP) || (newmaint == MAINT_EXTLOOP)) &&
            ((orig ^ dl->txcsr) & TXCSR_M_SSCLK)) { /* single step clock: TX shifts on the */
                                                /*   positive edge, RX samples on the negative */
            if (dl->txcsr & TXCSR_M_SSCLK)
                duv_bit_txclock (l);
            else
                duv_bit_rxclock (l);
            }
        if ((orig & TXCSR_M_SEND) && !(dl->txcsr & TXCSR_M_SEND)) {
            /* SEND off: the character in the shift register completes, the
               holding register keeps its character (TX done stays clear; it
               goes out when SEND is set again); an unfinished message is lost */
            if (dl->hold_full)
                sim_debug (DBG_CHR, DUVDPTR, "line %d: SEND off, character 0%03o stays in TXDBUF\n", l, dl->txdbuf & 0377);
            dl->tx_fillpause = FALSE;
            duv_tx_abort (l, "SEND cleared");
            }
        if (!(orig & TXCSR_M_SEND) && (dl->txcsr & TXCSR_M_SEND) &&   /* SEND on with a */
            dl->hold_full && !dl->tx_busy &&    /*   character waiting */
            (newmaint == MAINT_NORMAL))
            sim_activate (duv_units + l, 1);
        if ((orig ^ dl->txcsr) & (TXCSR_M_SEND|TXCSR_M_HALFDUP)) {
            if ((dl->txcsr & TXCSR_M_HALFDUP) && (dl->txcsr & TXCSR_M_SEND) && dl->rlen) {
                sim_debug (DBG_PKT, DUVDPTR, "line %d: half duplex transmission, receiver clock off, %d bytes lost\n",
                           l, dl->rlen - dl->rpos);
                dl->rlen = dl->rpos = 0;
                sim_cancel (DUV_RXUNIT (l));
                }
            if (duv_rx_enabled (l) && (newmaint == MAINT_NORMAL))
                duv_rx_start (l);
            }
        break;

    case 03:                                    /* TXDBUF */
        dl->txdbuf = data & TXDBUF_M_DATA;
        dl->txcsr &= ~TXCSR_M_TXDONE;           /* load strobe clears TX done */
        dl->hold_full = TRUE;
        if ((dl->txcsr & TXCSR_M_SEND) && (duv_maint (l) == MAINT_NORMAL)) {
            if (dl->tx_fillpause) {             /* line sends fill: next character boundary */
                dl->tx_fillpause = FALSE;
                sim_activate (duv_units + l, duv_ctime (l));
                }
            else
                if (!dl->tx_busy && !sim_is_active (duv_units + l))
                    sim_activate (duv_units + l, 1 + duv_ctime (l) / 8);   /* about one bit time */
            }
        break;
    }
duv_update_ints (l);
sim_debug (DBG_REG, DUVDPTR, "duv_wr(line %d, PA=0x%08X [%s], data=0%06o) ", l, PA, duv_wr_regs[reg], data);
sim_debug_bits (DBG_REG, DUVDPTR, bitdefs[reg], (uint32)orig,
                (uint32)((reg == 0) ? dl->rxcsr : (reg == 1) ? dl->parcsr : (reg == 2) ? dl->txcsr : dl->txdbuf), TRUE);
return SCPE_OK;
}

/* Modem control.  SIMH's line gives DSR with DTR and CTS with RTS (and
   carrier); the secondary channel is not connected.  A looped line has the
   leads of DEC's test connector: the external loop mode the H315A of the
   DUV11 manual, a loopback connector (ATTACH ... LOOPBACK) the one of SET
   CONNECTOR.  H315 and H315A: DTR to carrier and CTS, RTS to ring (and
   busy), SEC XMIT to DSR and SEC RCV.  H325: DTR to DSR and ring, RTS to
   CTS and carrier, SEC XMIT to SEC RCV. */

static void duv_set_modem (int32 l)
{
DUVLINE *dl = &duv_line[l];
int32 set = ((dl->rxcsr & RXCSR_M_DTR) ? TMXR_MDM_DTR : 0) | ((dl->rxcsr & RXCSR_M_RTS) ? TMXR_MDM_RTS : 0);

tmxr_set_get_modem_bits (duv_ldsc + l, set, (~set) & (TMXR_MDM_DTR|TMXR_MDM_RTS), NULL);
duv_ldsc[l].rcve = (dl->rxcsr & RXCSR_M_DTR) ? 1 : 0;  /* the line takes data while DTR is on */
duv_ldsc[l].xmte = 1;
duv_get_modem (l);
}

static void duv_get_modem (int32 l)
{
DUVLINE *dl = &duv_line[l];
int32 bits;
uint16 newm, oldm = dl->rxcsr & RXCSR_MODEM;

tmxr_set_get_modem_bits (duv_ldsc + l, 0, 0, &bits);
if ((duv_maint (l) == MAINT_EXTLOOP) ||         /* H315A, or an H315 connector */
    (tmxr_get_line_loopback_connector (duv_ldsc + l) && (duv_conn (l) == 1)))
    newm = ((dl->rxcsr & RXCSR_M_DTR) ? (RXCSR_M_DCD | RXCSR_M_CTS) : 0) |
           ((dl->rxcsr & RXCSR_M_RTS) ? RXCSR_M_RING : 0) |
           ((dl->rxcsr & RXCSR_M_SECXMT) ? (RXCSR_M_DSR | RXCSR_M_SECRX) : 0);
else if (tmxr_get_line_loopback_connector (duv_ldsc + l))  /* H325 connector */
    newm = ((dl->rxcsr & RXCSR_M_DTR) ? (RXCSR_M_DSR | RXCSR_M_RING) : 0) |
           ((dl->rxcsr & RXCSR_M_RTS) ? (RXCSR_M_CTS | RXCSR_M_DCD) : 0) |
           ((dl->rxcsr & RXCSR_M_SECXMT) ? RXCSR_M_SECRX : 0);
else
    newm = ((bits & TMXR_MDM_RNG) ? RXCSR_M_RING : 0) |
           ((bits & TMXR_MDM_CTS) ? RXCSR_M_CTS : 0) |
           ((bits & TMXR_MDM_DCD) ? RXCSR_M_DCD : 0) |
           ((bits & TMXR_MDM_DSR) ? RXCSR_M_DSR : 0);
if (newm != oldm) {
    dl->rxcsr = (dl->rxcsr & ~RXCSR_MODEM) | newm | RXCSR_M_DSCHNG;
    sim_debug (DBG_MDM, DUVDPTR, "line %d: modem change ", l);
    sim_debug_bits (DBG_MDM, DUVDPTR, duv_rxcsr_bits, (uint32)oldm, (uint32)newm, TRUE);
    duv_update_ints (l);
    }
}

/* Bus requests: the DU11 is on BR5 (its priority plug as DEC ships it, and
   what CZDUE checks), the DUV11 on the Qbus's level 4. */

static void duv_set_req (void)
{
#if defined (VM_PDP11)
if (UNIBUS) {
    if (duv_rxi) SET_INT (DURX); else CLR_INT (DURX);
    if (duv_txi) SET_INT (DUTX); else CLR_INT (DUTX);
    return;
    }
#endif
if (duv_rxi) SET_INT (DUVRX); else CLR_INT (DUVRX);
if (duv_txi) SET_INT (DUVTX); else CLR_INT (DUVTX);
}

/* Interrupts.  A request is made when its condition (flag and enable)
   becomes true, and withdrawn when the condition goes away; the
   acknowledge takes it (the flag stays).  The two conditions of a vector
   count separately: a data set change that comes while RX done is still
   set (or DNA while TX done is) interrupts by itself, also when the
   program has cleared the other flag meanwhile (DEC's CZDUV). */

static void duv_update_ints (int32 l)
{
DUVLINE *dl = &duv_line[l];
uint8 rx = (((dl->rxcsr & RXCSR_M_RXDONE) && (dl->rxcsr & RXCSR_M_RXIE)) ? 1 : 0) |
           (((dl->rxcsr & RXCSR_M_DSCHNG) && (dl->rxcsr & RXCSR_M_DSIE)) ? 2 : 0);
uint8 tx = (((dl->txcsr & TXCSR_M_TXDONE) && (dl->txcsr & TXCSR_M_TXIE)) ? 1 : 0) |
           (((dl->txcsr & TXCSR_M_DNA) && (dl->txcsr & TXCSR_M_DNAIE)) ? 2 : 0);

if (rx & ~dl->rxcond)
    sim_debug (DBG_INT, DUVDPTR, "line %d: receiver interrupt request\n", l);
if (tx & ~dl->txcond)
    sim_debug (DBG_INT, DUVDPTR, "line %d: transmitter interrupt request\n", l);
dl->rxreq = (dl->rxreq | (rx & ~dl->rxcond)) & rx;
dl->txreq = (dl->txreq | (tx & ~dl->txcond)) & tx;
dl->rxcond = rx;
dl->txcond = tx;
if (dl->rxreq) duv_rxi |= (1u << l); else duv_rxi &= ~(1u << l);
if (dl->txreq) duv_txi |= (1u << l); else duv_txi &= ~(1u << l);
duv_set_req ();
}

static int32 duv_rxinta (void)
{
int32 l;

for (l = 0; l < duv_desc.lines; l++)
    if (duv_rxi & (1u << l)) {
        duv_line[l].rxreq &= duv_line[l].rxreq - 1;     /* one condition per interrupt */
        if (duv_line[l].rxreq == 0)
            duv_rxi &= ~(1u << l);
        duv_set_req ();
        sim_debug (DBG_INT, DUVDPTR, "line %d: receiver interrupt, vector 0%o\n", l, duv_dib.vec + (l * 010));
        return duv_dib.vec + (l * 010);
        }
return 0;
}

static int32 duv_txinta (void)
{
int32 l;

for (l = 0; l < duv_desc.lines; l++)
    if (duv_txi & (1u << l)) {
        duv_line[l].txreq &= duv_line[l].txreq - 1;
        if (duv_line[l].txreq == 0)
            duv_txi &= ~(1u << l);
        duv_set_req ();
        sim_debug (DBG_INT, DUVDPTR, "line %d: transmitter interrupt, vector 0%o\n", l, duv_dib.vec + 4 + (l * 010));
        return duv_dib.vec + 4 + (l * 010);
        }
return 0;
}

/* A character arrives in the receiver (both engines): data (word length
   bits), its parity bit or -1, a framing error (isochronous stop bit).
   Strip sync, overrun and the error bits as the manual describes. */

static void duv_rx_char (int32 l, uint32 data, int32 par, t_bool frmerr)
{
DUVLINE *dl = &duv_line[l];
int32 wl = duv_wlen (l);
uint32 mask = (1u << wl) - 1;
uint16 errs = 0, chr;

data &= mask;
chr = (uint16)data;
if (duv_parity (l)) {
    if (par < 0)
        par = 0;
    if (par != duv_parbit (l, data))
        errs |= RXDBUF_M_PARERR;
    if (wl < 8)                                 /* parity bit in the next free bit */
        chr |= (uint16)(par << wl);
    }
if (frmerr)
    errs |= RXDBUF_M_FRMERR;
if ((dl->rxcsr & RXCSR_M_STRSYN) && (errs == 0) && (data == (dl->parcsr & PARCSR_M_SYNC & mask))) {
    if (dl->rxcsr & RXCSR_M_RXDONE)             /* the unread character is overwritten */
        dl->rxdbuf |= RXDBUF_M_OVRN | RXDBUF_M_RXERR;
    dl->rxdbuf = (dl->rxdbuf & ~RXDBUF_M_DATA) | chr;   /* held, but no RX done */
    sim_debug (DBG_CHR, DUVDPTR, "line %d: RX sync 0%03o stripped\n", l, chr);
    return;
    }
if (dl->rxcsr & RXCSR_M_RXDONE)
    errs |= RXDBUF_M_OVRN;
if (errs)
    errs |= RXDBUF_M_RXERR;
dl->rxdbuf = chr | errs;
dl->rxcsr |= RXCSR_M_RXDONE;
sim_debug (DBG_CHR, DUVDPTR, "line %d: RX 0%03o%s%s%s\n", l, chr,
           (errs & RXDBUF_M_OVRN) ? " overrun" : "", (errs & RXDBUF_M_PARERR) ? " parity error" : "",
           (errs & RXDBUF_M_FRMERR) ? " framing error" : "");
duv_update_ints (l);
}

/* Transmitter, normal mode: the DDCMP framer.  Characters that leave the
   shift register come here.  Outside a message, everything but SOH, ENQ
   and DLE (sync, fill, pad, the rest of a program's buffer) is not
   sent; a message ends after its header (ENQ) or its data and data CRC
   and is then sent as one packet.  A message whose header CRC is wrong
   is not sent: the peer would drop it, and a wrong count would break the
   framing of the TCP stream. */

static void duv_tx_abort (int32 l, const char *why)
{
DUVLINE *dl = &duv_line[l];

if ((dl->flen > 0) && !dl->fpending) {
    sim_debug (DBG_PKT, DUVDPTR, "line %d: unfinished message of %d bytes dropped (%s)\n", l, dl->flen, why);
    ++dl->txdrop;
    dl->flen = 0;
    }
}

static void duv_tx_send (int32 l)
{
DUVLINE *dl = &duv_line[l];
TMLN *lp = &duv_ldsc[l];
t_stat r;

if (!lp->conn) {
    sim_debug (DBG_PKT, DUVDPTR, "line %d: %d byte message, line not connected (dropped)\n", l, dl->flen);
    ++dl->txdrop;
    dl->flen = 0;
    dl->fpending = FALSE;
    return;
    }
r = ddcmp_tmxr_put_packet_ln (lp, dl->fbuf, dl->flen, dl->corruption);
if (r == SCPE_STALL) {                          /* previous packet still going: retry at the poll */
    dl->fpending = TRUE;
    return;
    }
++dl->txmsgs;
dl->flen = 0;
dl->fpending = FALSE;
}

static void duv_tx_char (int32 l, uint8 c)
{
DUVLINE *dl = &duv_line[l];
size_t size;

sim_debug (DBG_CHR, DUVDPTR, "line %d: TX 0%03o\n", l, c);
if (dl->fpending) {                             /* the line still has the last message */
    sim_debug (DBG_PKT, DUVDPTR, "line %d: character 0%03o lost, previous message not yet sent\n", l, c);
    return;
    }
if (dl->flen == 0) {                            /* between messages */
    if ((c != DDCMP_SOH) && (c != DDCMP_ENQ) && (c != DDCMP_DLE))
        return;
    }
if (dl->fbuf == NULL)
    dl->fbuf = (uint8 *)calloc (DUV_MAXMSG, 1);
dl->fbuf[dl->flen++] = c;
if ((dl->flen == DDCMP_HEADER_SIZE) && (ddcmp_crc16 (0, dl->fbuf, DDCMP_HEADER_SIZE) != 0)) {
    sim_debug (DBG_PKT, DUVDPTR, "line %d: message header with a bad CRC not sent\n", l);
    ++dl->txdrop;
    dl->flen = 0;
    return;
    }
size = ddcmp_msg_size (dl->fbuf, dl->flen);
if (size && (dl->flen >= size))
    duv_tx_send (l);
}

/* Transmitter, normal mode: character boundary event (line unit).  The
   holding register goes into the shift register (TX done); if it is
   empty in synchronous mode the sync register goes out as fill (DNA). */

static t_stat duv_tx_svc (UNIT *uptr)
{
int32 l = (int32)(uptr - duv_units);
DUVLINE *dl = &duv_line[l];

if (duv_maint (l) == MAINT_SYSTEST) {           /* system test clock: half a bit per event */
    if (dl->b_clkphase == 0)
        duv_bit_txclock (l);
    else
        duv_bit_rxclock (l);
    dl->b_clkphase ^= 1;
    if (dl->sysclk)
        sim_activate (uptr, (int32)(((double)tmr_poll * clk_tps) / (2.0 * DUV_TSTCLK)) + 1);
    return SCPE_OK;
    }
if (duv_maint (l) != MAINT_NORMAL)
    return SCPE_OK;
if (!(dl->txcsr & TXCSR_M_SEND)) {              /* transmitter idle */
    dl->tx_busy = FALSE;
    return SCPE_OK;
    }
if (dl->hold_full) {                            /* next character into the shift register */
    uint8 c = (uint8)(dl->txdbuf & ((1u << duv_wlen (l)) - 1));

    if (duv_parity (l) && (duv_wlen (l) < 8))
        c |= (uint8)(duv_parbit (l, c) << duv_wlen (l));
    dl->hold_full = FALSE;
    dl->tx_busy = TRUE;
    dl->txcsr |= TXCSR_M_TXDONE;
    duv_tx_char (l, c);
    sim_activate (uptr, duv_ctime (l));
    }
else
    if (dl->tx_busy && duv_syncmode (l)) {      /* empty: fill character, DNA */
        t_bool dna_was = (dl->txcsr & TXCSR_M_DNA) != 0;

        duv_tx_char (l, (uint8)(dl->parcsr & PARCSR_M_SYNC));
        dl->txcsr |= TXCSR_M_DNA;
        if (dna_was)                            /* nobody looked: no more events until */
            dl->tx_fillpause = TRUE;            /*   TXCSR is read or TXDBUF loaded */
        else
            sim_activate (uptr, duv_ctime (l));
        }
    else
        dl->tx_busy = FALSE;                    /* isochronous: the line pauses */
duv_update_ints (l);
return SCPE_OK;
}

/* Receiver, normal mode: take the next message from the line when the
   receiver is enabled and idle.  In internal sync mode the message is
   preceded by DUV_LEADSYN sync characters, as on a real line: the
   receiver hunts in them (two sync characters in a row, one with
   ONESYNC, give receiver active); a program that turns search sync off
   and on again before the message starts finds it.  The message is
   followed by DUV_TRAILSYN fill characters.  A message kept while the
   receiver was off continues when it is on again. */

static void duv_rx_start (int32 l)
{
DUVLINE *dl = &duv_line[l];
TMLN *lp = &duv_ldsc[l];
const uint8 *buf;
uint16 size;
int32 i;

if (dl->rlen) {                                 /* kept while the receiver was off */
    if (duv_rx_enabled (l) && (duv_maint (l) == MAINT_NORMAL) && !sim_is_active (DUV_RXUNIT (l)))
        sim_activate (DUV_RXUNIT (l), duv_ctime (l));
    return;
    }
if (!duv_rx_enabled (l) || (duv_maint (l) != MAINT_NORMAL) || !lp->conn)
    return;
if ((ddcmp_tmxr_get_packet_ln (lp, &buf, &size, dl->corruption) != SCPE_OK) || (buf == NULL))
    return;
if (dl->rbuf == NULL)
    dl->rbuf = (uint8 *)calloc (DUV_LEADSYN + DUV_MAXMSG + DUV_TRAILSYN, 1);
if (size > DUV_MAXMSG)
    size = DUV_MAXMSG;
dl->rlead = (duv_mode (l) == MODE_INTSYN) ? DUV_LEADSYN : 0;
for (i = 0; i < (int32)dl->rlead; i++)
    dl->rbuf[i] = DDCMP_SYN;
memcpy (dl->rbuf + dl->rlead, buf, size);
for (i = 0; i < DUV_TRAILSYN; i++)
    dl->rbuf[dl->rlead + size + i] = DDCMP_SYN;
dl->rlen = dl->rlead + size + DUV_TRAILSYN;
dl->rpos = 0;
++dl->rxmsgs;
sim_activate (DUV_RXUNIT (l), duv_ctime (l));
}

static t_stat duv_rx_svc (UNIT *uptr)
{
int32 l = (int32)(uptr - DUV_RXUNIT (0));
DUVLINE *dl = &duv_line[l];
uint8 c;

if ((dl->rlen == 0) || (duv_maint (l) != MAINT_NORMAL))
    return SCPE_OK;
if (!duv_rx_enabled (l)) {                      /* receiver turned off meanwhile */
    if (dl->rpos >= dl->rlead)                  /*   in the message: lost; in the */
        dl->rlen = dl->rpos = 0;                /*   leading syncs: waits */
    return SCPE_OK;
    }
c = dl->rbuf[dl->rpos++];
if ((duv_mode (l) == MODE_INTSYN) && !(dl->rxcsr & RXCSR_M_RXACT)) {   /* hunting for sync */
    uint32 mask = (1u << duv_wlen (l)) - 1;

    if ((c & mask) == (dl->parcsr & PARCSR_M_SYNC & mask)) {
        if (++dl->rhunt >= (dl->onesync ? 1u : 2u)) {
            dl->rxcsr |= RXCSR_M_RXACT;         /* synchronized: characters from now on */
            dl->rhunt = 0;
            }
        }
    else
        dl->rhunt = 0;                          /* not in sync: the character is lost */
    if (dl->rpos < dl->rlen)
        sim_activate (uptr, duv_ctime (l));
    else {
        dl->rlen = dl->rpos = 0;
        duv_rx_start (l);
        }
    return SCPE_OK;
    }
if (duv_parity (l) && (duv_wlen (l) < 8))
    duv_rx_char (l, c, (c >> duv_wlen (l)) & 1, FALSE);
else
    duv_rx_char (l, c, duv_parity (l) ? duv_parbit (l, c) : -1, FALSE);
if (dl->rpos < dl->rlen)
    sim_activate (uptr, duv_ctime (l));
else {                                          /* end of message: the line is idle, */
    dl->rlen = dl->rpos = 0;                    /*   an internal sync receiver hunts again */
    duv_rx_start (l);
    }
return SCPE_OK;
}

/* Bit-level engine for the maintenance modes.  Characters go out least
   significant bit first; synchronous: data bits and parity, back to back
   (fill and DNA when the holding register is empty); isochronous: start
   bit, data, parity, stop bit, mark when idle.  The receiver's input is
   the transmitter output (space while BREAK is set) ORed with MAINT DATA
   in the loop modes, the transmitter output in system test. */

static void duv_bit_reset (int32 l)
{
DUVLINE *dl = &duv_line[l];

dl->b_rxsh = 0xFFFF;                            /* all ones */
dl->b_rxcnt = 0;
dl->b_rxstate = ((duv_mode (l) == MODE_EXTSYN) && (dl->rxcsr & RXCSR_M_SCHSYN)) ? 4 : 0;
}

static int32 duv_bit_txoutput (int32 l)
{
DUVLINE *dl = &duv_line[l];

if (dl->txcsr & TXCSR_M_BREAK)
    return 0;
return dl->b_txout;
}

static int32 duv_bit_rxinput (int32 l)
{
DUVLINE *dl = &duv_line[l];
int32 in = duv_bit_txoutput (l);

if ((duv_maint (l) == MAINT_INTLOOP) || (duv_maint (l) == MAINT_EXTLOOP))
    in |= (dl->txcsr & TXCSR_M_MDATA) ? 1 : 0;
return in;
}

static void duv_bit_txclock (int32 l)           /* positive clock edge: next bit out */
{
DUVLINE *dl = &duv_line[l];
int32 wl = duv_wlen (l);
uint32 seq, c;
int32 n;

if (dl->b_txn == 0) {                           /* character done: load the next */
    if (!(dl->txcsr & TXCSR_M_SEND)) {
        dl->b_txact = FALSE;
        dl->b_txstart = FALSE;
        dl->b_txout = 1;                        /* mark hold */
        return;
        }
    if (dl->hold_full && !dl->b_txact && !dl->b_txstart) {
        dl->b_txstart = TRUE;                   /* idle transmitter: this clock pulse starts */
        return;                                 /*   it, the first bit comes with the next */
        }                                       /*   one (DEC's CZDUD) */
    dl->b_txstart = FALSE;
    if (dl->hold_full) {
        c = dl->txdbuf;
        dl->hold_full = FALSE;
        dl->txcsr |= TXCSR_M_TXDONE;
        }
    else
        if (dl->b_txact && duv_syncmode (l)) {
            c = dl->parcsr & PARCSR_M_SYNC;
            dl->txcsr |= TXCSR_M_DNA;
            }
        else {
            dl->b_txout = 1;
            return;
            }
    c &= (1u << wl) - 1;
    seq = c;
    n = wl;
    if (duv_parity (l)) {
        seq |= (uint32)duv_parbit (l, c) << n;
        n++;
        }
    if (!duv_syncmode (l)) {                    /* start bit, stop bit */
        seq = (seq << 1) | (1u << (n + 1));
        n += 2;
        }
    dl->b_txseq = seq;
    dl->b_txn = n;
    dl->b_txact = TRUE;
    sim_debug (DBG_BIT, DUVDPTR, "line %d: TX character 0%03o, %d bits\n", l, c, n);
    duv_update_ints (l);
    }
dl->b_txout = dl->b_txseq & 1;
dl->b_txseq >>= 1;
dl->b_txn--;
sim_debug (DBG_BIT, DUVDPTR, "line %d: TX bit %d\n", l, dl->b_txout);
}

static void duv_bit_rxclock (int32 l)           /* negative clock edge: sample the input */
{
DUVLINE *dl = &duv_line[l];
int32 wl = duv_wlen (l);
int32 n = wl + (duv_parity (l) ? 1 : 0);
uint32 sync = dl->parcsr & PARCSR_M_SYNC & ((1u << wl) - 1);
int32 bit = duv_bit_rxinput (l);

if ((duv_mode (l) == MODE_EXTSYN) && !(dl->rxcsr & RXCSR_M_SCHSYN) &&
    ((dl->txcsr & (TXCSR_M_HALFDUP|TXCSR_M_SEND)) != (TXCSR_M_HALFDUP|TXCSR_M_SEND))) {
    /* external sync, not yet searching: RXDBUF shows the shift register,
       the bits run through it (DEC's CZDUE test 2) */
    dl->b_rxsh = ((dl->b_rxsh & ((1u << n) - 1)) >> 1) | ((uint32)bit << (n - 1));
    dl->rxdbuf = (uint16)((dl->rxdbuf & ~RXDBUF_M_DATA) | (dl->b_rxsh & ((1u << wl) - 1)));
    return;
    }
if (!duv_rx_enabled (l))
    return;
sim_debug (DBG_BIT, DUVDPTR, "line %d: RX bit %d (state %d)\n", l, bit, dl->b_rxstate);
switch (duv_mode (l)) {

    case MODE_INTSYN:
    case MODE_EXTSYN:
        if (dl->b_rxstate == 4) {               /* external sync: this clock pulse takes */
            dl->b_rxstate = 2;                  /*   search sync over, the next bit is the */
            return;                             /*   first of a character (DEC's CZDUB, C) */
            }
        dl->b_rxsh = ((dl->b_rxsh & ((1u << n) - 1)) >> 1) | ((uint32)bit << (n - 1));
        if (dl->b_rxstate == 0) {               /* hunting: a sync character in the last n bits */
            if (dl->b_rxcnt < n)                /*   (bits from the line only, not what the */
                ++dl->b_rxcnt;                  /*   empty shift register held) */
            if ((dl->b_rxcnt >= n) && ((dl->b_rxsh & ((1u << wl) - 1)) == sync)) {
                if (dl->onesync) {
                    dl->b_rxstate = 2;
                    dl->rxcsr |= RXCSR_M_RXACT;
                    dl->rxdbuf = (uint16)((dl->rxdbuf & ~RXDBUF_M_DATA) | sync);    /* held, no RX done */
                    sim_debug (DBG_BIT, DUVDPTR, "line %d: synchronized (one sync character)\n", l);
                    }
                else
                    dl->b_rxstate = 1;
                dl->b_rxcnt = 0;
                }
            return;
            }
        if (dl->b_rxstate == 1) {               /* the second sync character must follow */
            if (++dl->b_rxcnt < n)
                return;
            dl->b_rxcnt = 0;
            if ((dl->b_rxsh & ((1u << wl) - 1)) == sync) {
                dl->b_rxstate = 2;
                dl->rxcsr |= RXCSR_M_RXACT;
                dl->rxdbuf = (uint16)((dl->rxdbuf & ~RXDBUF_M_DATA) | sync);    /* held, no RX done */
                sim_debug (DBG_BIT, DUVDPTR, "line %d: synchronized (two sync characters)\n", l);
                }
            else
                dl->b_rxstate = 0;              /* not contiguous: hunt again */
            return;
            }
        if (++dl->b_rxcnt < n)                  /* framing */
            return;
        dl->b_rxcnt = 0;
        duv_rx_char (l, dl->b_rxsh & ((1u << wl) - 1),
                     duv_parity (l) ? (int32)((dl->b_rxsh >> wl) & 1) : -1, FALSE);
        return;

    case MODE_ISO:
        if (dl->b_rxstate != 3) {               /* waiting for a start bit */
            if (bit == 0) {
                dl->b_rxstate = 3;
                dl->b_rxcnt = 0;
                dl->b_rxsh = 0;
                }
            return;
            }
        if (dl->b_rxcnt < n) {                  /* data and parity */
            dl->b_rxsh |= (uint32)bit << dl->b_rxcnt;
            dl->b_rxcnt++;
            return;
            }
        dl->b_rxstate = 0;                      /* stop bit */
        duv_rx_char (l, dl->b_rxsh & ((1u << wl) - 1),
                     duv_parity (l) ? (int32)((dl->b_rxsh >> wl) & 1) : -1, bit == 0);
        return;

    default:                                    /* illegal mode: nothing framed */
        return;
    }
}

/* Poll: connections, line input, a message for an idle receiver,
   a message waiting to be sent */

static t_stat duv_poll_svc (UNIT *uptr)
{
int32 l, active = 0, attached = 0;

(void)tmxr_poll_conn (&duv_desc);
tmxr_poll_rx (&duv_desc);
tmxr_poll_tx (&duv_desc);
for (l = 0; l < duv_desc.lines; l++) {
    TMLN *lp = &duv_ldsc[l];
    DUVLINE *dl = &duv_line[l];

    if (duv_units[l].flags & UNIT_ATT)
        ++attached;
    if (lp->conn)
        ++active;
    duv_get_modem (l);
    if (tmxr_tpbusyln (lp))
        tmxr_send_buffered_data (lp);
    if (dl->fpending)
        duv_tx_send (l);
    if (duv_maint (l) == MAINT_NORMAL)
        duv_rx_start (l);
    }
if (active)
    sim_clock_coschedule (uptr, tmxr_poll);
else
    if (attached)
        sim_activate_after (uptr, DUV_CONNECT_POLL * 1000000);
return SCPE_OK;
}

/* Clear: BUS INIT and master reset (the manual's CLR): registers and
   transmitter and receiver to their initial state; RXCSR 3-1 only with
   the optional clear switch (DUV11 SW1, DU11 W4). */

static void duv_clear (int32 l)
{
DUVLINE *dl = &duv_line[l];
uint16 keep = dl->clropt ? 0 : (dl->rxcsr & RXCSR_OPTCLR);
uint16 old = dl->rxcsr;

dl->rxcsr = (dl->rxcsr & RXCSR_MODEM) | keep;
dl->rxdbuf = 0377;                              /* all ones */
dl->parcsr = 0377;                              /* sync register all ones */
dl->txcsr = TXCSR_M_TXDONE;
dl->txdbuf = 0377;
dl->hold_full = dl->tx_busy = dl->tx_fillpause = FALSE;
duv_tx_abort (l, "clear");
dl->rlen = dl->rpos = 0;
dl->b_txn = 0;
dl->b_txout = 1;
dl->b_txact = dl->b_txstart = FALSE;
dl->b_clkphase = 0;
duv_bit_reset (l);
sim_cancel (duv_units + l);
sim_cancel (DUV_RXUNIT (l));
if (duv_ldsc) {
    tmxr_set_line_loopback (&duv_ldsc[l], FALSE);
    if ((old ^ dl->rxcsr) & (RXCSR_M_DTR|RXCSR_M_RTS|RXCSR_M_SECXMT))
        duv_set_modem (l);
    else
        duv_get_modem (l);                      /* the maintenance mode ended */
    }
dl->rxcond = dl->txcond = dl->rxreq = dl->txreq = 0;
duv_rxi &= ~(1u << l);
duv_txi &= ~(1u << l);
duv_update_ints (l);
}

static t_stat duv_reset (DEVICE *dptr)
{
int32 l, attached = 0;
t_stat r;
static t_bool first = TRUE;

sim_debug (DBG_TRC, dptr, "duv_reset()\n");
if (((UNIBUS) && (dptr == &duv_dev)) || ((!UNIBUS) && (dptr == &du_dev))) {
    if (!(dptr->flags & DEV_DIS)) {             /* the other bus's device */
        sim_printf ("Can't enable %s device on %s system\n", (dptr == &du_dev) ? "Unibus" : "Qbus",
                    (UNIBUS) ? "Unibus" : "Qbus");
        dptr->flags |= DEV_DIS;
        return SCPE_ARG;
        }
    return SCPE_OK;
    }
duv_desc.packet = TRUE;
duv_desc.buffered = 16384;
if (first) {                                    /* first time: units, lines, switches */
    first = FALSE;
    duv_desc.ldsc = duv_ldsc = (TMLN *)calloc (DUV_LINES, sizeof (*duv_ldsc));
    for (l = 0; l < DUV_LINES; l++) {
        duv_units[l] = duv_unit_template;
        if (l >= duv_desc.lines)
            duv_units[l].flags |= UNIT_DIS;
        *DUV_RXUNIT (l) = duv_rxunit_template;
        duv_line[l].clropt = TRUE;              /* Ulli: optional clear on (DU11 W4 installed) */
        duv_line[l].onesync = FALSE;            /* two sync characters */
        duv_line[l].sysclk = TRUE;
        }
    *DUV_POLLUNIT = duv_poll_unit_template;
    }
for (l = 0; l < duv_desc.lines; l++) {
    duv_clear (l);                              /* BUS INIT */
    if (duv_units[l].flags & UNIT_ATT)
        ++attached;
    }
duv_rxi = duv_txi = 0;
duv_set_req ();
#if defined (VM_PDP11)
duv_dib.vloc = (UNIBUS) ? IVCL (DURX) : IVCL (DUVRX);   /* BR5 or Qbus level 4 */
#endif
tmxr_set_modem_control_passthru (&duv_desc);    /* we drive the modem lines */
duv_desc.notelnet = TRUE;                       /* raw TCP */
duv_desc.dptr = DUVDPTR;
duv_desc.uptr = DUV_POLLUNIT;
sim_cancel (DUV_POLLUNIT);
r = auto_config (dptr->name, (dptr->flags & DEV_DIS) ? 0 : duv_desc.lines);
if ((r == SCPE_OK) && attached)
    sim_activate_after (DUV_POLLUNIT, DUV_CONNECT_POLL * 1000000);
return r;
}

/* ATTACH: port{,CONNECT=host:port} as the DUP */

static t_stat duv_attach (UNIT *uptr, CONST char *cptr)
{
int32 l = (int32)(uptr - duv_units);
char attach_string[512];
t_stat r;

if (!cptr || !*cptr)
    return SCPE_ARG;
if ((l < 0) || (l >= duv_desc.lines) || !(uptr->flags & UNIT_ATTABLE))
    return SCPE_NOATT;
snprintf (attach_string, sizeof (attach_string), "Line=%d,%s", l, cptr);
r = tmxr_open_master (&duv_desc, attach_string);
free (uptr->filename);
uptr->filename = tmxr_line_attach_string (&duv_ldsc[l]);
if (r != SCPE_OK)
    return r;
uptr->flags |= UNIT_ATT;
duv_set_modem (l);
sim_activate_after (DUV_POLLUNIT, DUV_CONNECT_POLL * 1000000);
return SCPE_OK;
}

static t_stat duv_detach (UNIT *uptr)
{
int32 l = (int32)(uptr - duv_units);
int32 i, attached = 0;
t_stat r;

if (!(uptr->flags & UNIT_ATT))
    return SCPE_OK;
uptr->flags &= ~UNIT_ATT;
for (i = 0; i < duv_desc.lines; i++)
    if (duv_units[i].flags & UNIT_ATT)
        ++attached;
if (!attached)
    sim_cancel (DUV_POLLUNIT);
r = tmxr_detach_ln (&duv_ldsc[l]);
free (uptr->filename);
uptr->filename = NULL;
duv_line[l].flen = 0;
duv_line[l].fpending = FALSE;
duv_line[l].rlen = duv_line[l].rpos = 0;
sim_cancel (DUV_RXUNIT (l));
return r;
}

/* SET LINES */

static t_stat duv_setnl (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
DEVICE *dptr = DUVDPTR;
int32 newln, l;
t_stat r;

if (cptr == NULL)
    return SCPE_ARG;
newln = (int32) get_uint (cptr, 10, DUV_LINES, &r);
if ((r != SCPE_OK) || (newln == duv_desc.lines))
    return r;
if (newln == 0)
    return SCPE_ARG;
for (l = newln; l < duv_desc.lines; l++)
    if (duv_units[l].flags & UNIT_ATT)
        return sim_messagef (SCPE_ALATT, "%s%d is attached; detach it first\n", dptr->name, l);
for (l = 0; l < DUV_LINES; l++)
    if (l < newln)
        duv_units[l].flags &= ~UNIT_DIS;
    else {
        duv_units[l].flags |= UNIT_DIS;
        sim_cancel (duv_units + l);
        sim_cancel (DUV_RXUNIT (l));
        }
duv_desc.lines = newln;
duv_dib.lnt = newln * IOLN_DUV;
return duv_reset (dptr);
}

/* SET/SHOW SPEED, CORRUPTION, switches, statistics */

static t_stat duv_setspeed (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 l = (int32)(uptr - duv_units);
t_stat r;
uint32 s;

if (cptr == NULL)
    return SCPE_ARG;
s = (uint32) get_uint (cptr, 10, 100000000, &r);
if (r != SCPE_OK)
    return r;
duv_line[l].speed = s;
return SCPE_OK;
}

static t_stat duv_showspeed (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 l = (int32)(uptr - duv_units);

if (duv_line[l].speed)
    fprintf (st, "speed=%d bits/sec", duv_line[l].speed);
else
    fprintf (st, "speed=0 (unrestricted)");
return SCPE_OK;
}

static t_stat duv_setcorrupt (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 l = (int32)(uptr - duv_units);
t_stat r;
int32 a;

if (cptr == NULL)
    return SCPE_ARG;
a = (int32) get_uint (cptr, 10, 999, &r);
if (r != SCPE_OK)
    return r;
duv_line[l].corruption = a;
return SCPE_OK;
}

static t_stat duv_showcorrupt (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 l = (int32)(uptr - duv_units);

if (duv_line[l].corruption)
    fprintf (st, "Corruption=%d milligulps (%.1f%% of messages processed)",
             duv_line[l].corruption, ((double)duv_line[l].corruption) / 10.0);
else
    fprintf (st, "No Corruption");
return SCPE_OK;
}

static t_stat duv_setsw (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 l = (int32)(uptr - duv_units);

if (cptr)
    return SCPE_ARG;
switch (val >> 1) {
    case 0: duv_line[l].clropt = val & 1;  break;
    case 1: duv_line[l].onesync = val & 1; break;
    case 2: duv_line[l].sysclk = val & 1;  break;
    }
return SCPE_OK;
}

/* SET/SHOW CONNECTOR: the loopback test connector of ATTACH ... LOOPBACK.
   DEC names the H315 for the DU11 (DECnet-RSX Network Management Concepts
   and Procedures, figure 4-12) and the H325 for the DUV11 (table 4-1);
   DEFAULT takes the board's. */

static const char *duv_conn_names[] = {"DEFAULT", "H315", "H325"};

static int32 duv_conn (int32 l)                 /* 1 = H315, 2 = H325 */
{
if (duv_line[l].connector)
    return duv_line[l].connector;
return UNIBUS ? 1 : 2;                          /* DU11: H315, DUV11: H325 */
}

static t_stat duv_setconn (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 l = (int32)(uptr - duv_units);
int32 i;

if (!cptr || !*cptr)
    return SCPE_ARG;
for (i = 0; i < 3; i++)
    if (0 == strcasecmp (cptr, duv_conn_names[i])) {
        duv_line[l].connector = (uint8)i;
        if (duv_ldsc)
            duv_get_modem (l);
        return SCPE_OK;
        }
return SCPE_ARG;
}

static t_stat duv_showconn (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 l = (int32)(uptr - duv_units);

fprintf (st, "connector=%s", duv_conn_names[duv_conn (l)]);
if (duv_line[l].connector == 0)
    fprintf (st, " (default)");
return SCPE_OK;
}

static t_stat duv_showsw (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 l = (int32)(uptr - duv_units);

fprintf (st, "%s, %s, %s\n", duv_line[l].clropt ? "CLEAR" : "NOCLEAR",
         duv_line[l].onesync ? "ONESYNC" : "TWOSYNC", duv_line[l].sysclk ? "SYSCLOCK" : "NOSYSCLOCK");
return SCPE_OK;
}

static t_stat duv_showstats (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 l = (int32)(uptr - duv_units);

fprintf (st, "messages sent=%u, dropped=%u, received=%u\n",
         duv_line[l].txmsgs, duv_line[l].txdrop, duv_line[l].rxmsgs);
return SCPE_OK;
}

#if defined (VM_PDP11)
/* SET/SHOW PROGRAM: the MOP program type BOOT asks for */

static const char *duv_progname[] = { "SECONDARY", "TERTIARY", "SYSTEM" };

static t_stat duv_setprogram (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 l = (int32)(uptr - duv_units);
uint8 i;

if ((cptr == NULL) || (*cptr == 0))
    return SCPE_ARG;
for (i = 0; i < 3; i++)
    if (MATCH_CMD (cptr, duv_progname[i]) == 0) {
        duv_progtype[l] = i;
        return SCPE_OK;
        }
return SCPE_ARG;
}

static t_stat duv_showprogram (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 l = (int32)(uptr - duv_units);

fprintf (st, "program=%s", duv_progname[duv_progtype[l] % 3]);
return SCPE_OK;
}

/* BOOT DUVn / BOOT DUn (PDP-11).  The board has no boot logic (no
   processor, no ROM); DEC's down-line load over it needs a primary
   loader in the host, which then gets DEC's SECDUV.SYS (or SECDU.SYS:
   the same) and TERDUV.SYS.  BOOT copies a MOP bootstrap written for SIMH
   (pdp11_duv_boot.mac, position independent) to the 8 KB below 160000
   (or below the end of memory) and starts it: master reset, PARCSR
   internal sync, 8 bits, sync 226, DTR and RTS; Request Program in a
   DDCMP maintenance message with device type 2 (the DU11's, which DEC's
   DUV11 loaders use too) and the program type of SET PROGRAM, framing
   and CRCs in software; it stores the Memory Loads below itself and
   starts the program with R1 = CSR, SP = 1000, the line set up as
   SECDUV expects it.  A request without an answer is sent again after
   about 5 s of simulated time. */

static t_stat duv_boot (int32 unitno, DEVICE *dptr)
{
uint32 top = (MEMSIZE < 0160000) ? MEMSIZE : 0160000;  /* no memory management */
uint32 base, csr, ticks;
double ips = sim_timer_inst_per_sec ();
size_t i;

if ((unitno < 0) || (unitno >= duv_desc.lines))
    return SCPE_ARG;
if (!(duv_units[unitno].flags & UNIT_ATT))
    return sim_messagef (SCPE_UNATT, "%s%d is not attached to its line\n", dptr->name, unitno);
if (top < 2 * DUVB_AREA)
    return sim_messagef (SCPE_ARG, "BOOT %s needs at least %d KB of memory\n", dptr->name, (2 * DUVB_AREA) >> 10);
base = top - DUVB_AREA;
csr = (duv_dib.ba + (IOLN_DUV * unitno)) & 0177777;
for (i = 0; i < sizeof (duv_boot_code) / sizeof (duv_boot_code[0]); i++)
    WrMemW (base + (2 * i), duv_boot_code[i]);
WrMemW (base + DUVB_CSR, csr);
WrMemW (base + DUVB_DEVT, 2 | (duv_progtype[unitno] << 8));     /* MOP device type 2: DU11 */
ticks = (ips > 0.0) ? (uint32)((ips * 5.0) / DUVB_LOOP) : 0;
if (ticks < 1)
    ticks = 1;
if (ticks > 0177777)
    ticks = 0177777;
WrMemW (base + DUVB_TICKS, ticks);
sim_debug (DBG_TRC, dptr, "%s%d: BOOT: MOP bootstrap at %06o, CSR %06o, device type 2, program type %d, wait loops %d\n",
           dptr->name, unitno, base, csr, duv_progtype[unitno], ticks);
cpu_set_boot (base);
return SCPE_OK;
}
#endif

/* HELP */

static t_stat duv_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
const char helpString[] =
 /* The '*'s in the next line represent the standard text width of a help line */
     /****************************************************************************/
    " The %1s is a single line synchronous interface of the %2s.  It is\n"
    " character oriented: synchronous with internal or external character\n"
    " synchronization, or isochronous (start and stop bit), 5 to 8 data bits\n"
    " with optional parity.  It has no CRC hardware and does no message\n"
    " framing: the program sends and receives every character of a protocol\n"
    " such as DDCMP, the sync characters and CRCs included.  The DU11\n"
    " (Unibus, device DU) and the DUV11 (Qbus, device DUV) are the same\n"
    " interface for the program; DEC's DECnet software drives both with one\n"
    " driver.\n"
    "1 Hardware Description\n"
    " Five registers in four words: RXCSR (receiver and modem status), RXDBUF\n"
    " (received character and errors; the same address written is PARCSR: mode,\n"
    " word length, parity, sync character), TXCSR (transmitter, maintenance\n"
    " modes, master reset) and TXDBUF (character to send).  Two interrupt\n"
    " vectors per line, receiver first.  The CSR and vectors float (DU11/DUV11\n"
    " rank of the floating address table).\n"
    "2 $Registers\n"
    "1 Configuration\n"
    " The device is disabled by default:\n"
    "\n"
    "+sim> SET %D ENABLE\n"
    "2 $Set commands\n"
    "3 Lines\n"
    " Up to %3s lines (boards), with consecutive CSRs and vectors:\n"
    "\n"
    "+sim> SET %D LINES=n\n"
    "3 Switches\n"
    " The option switches of the board (DUV11 switch pack E55, DU11 jumpers):\n"
    "\n"
    "+sim> SET %U CLEAR\n"
    "++INIT and master reset clear DTR, RTS and SEC XMIT (DUV11 SW1 on,\n"
    "++DU11 W4 installed; the default)\n"
    "+sim> SET %U NOCLEAR\n"
    "++INIT and master reset keep them\n"
    "+sim> SET %U TWOSYNC\n"
    "++the receiver synchronizes on two contiguous sync characters (the\n"
    "++default)\n"
    "+sim> SET %U ONESYNC\n"
    "++on one sync character (DUV11 SW4 on, DU11 W2 installed)\n"
    "+sim> SET %U SYSCLOCK\n"
    "++the system test clock is there (DUV11 SW7 on; the default)\n"
    "+sim> SET %U NOSYSCLOCK\n"
    "++no system test clock\n"
    "\n"
    " SHOW %U SWITCHES displays them.  The sync character setting matters in\n"
    " the maintenance modes only: on the line, messages arrive with their\n"
    " sync characters already recognized.\n"
    "3 Connector\n"
    " The loopback test connector of ATTACH %U LOOPBACK:\n"
    "\n"
    "+sim> SET %U CONNECTOR=H315\n"
    "++DTR loops to carrier and CTS, RTS to ring, SEC XMIT to DSR and SEC\n"
    "++RCV (DEC names it for the DU11)\n"
    "+sim> SET %U CONNECTOR=H325\n"
    "++DTR loops to DSR and ring, RTS to CTS and carrier, SEC XMIT to SEC\n"
    "++RCV (DEC names it for the DUV11)\n"
    "+sim> SET %U CONNECTOR=DEFAULT\n"
    "++the board's: H315 for the DU11, H325 for the DUV11 (the default)\n"
    "\n"
    " With the H315 a program sees DSR only while it sets SEC XMIT; RSX\n"
    " DECnet's DU driver waits for DSR and does not set SEC XMIT, so its\n"
    " LOOP CIRCUIT needs the H325.  SHOW %U CONNECTOR displays the setting.\n"
    " The external loop maintenance mode always has the H315A of the DUV11\n"
    " manual.\n"
    "3 Speed\n"
    "+sim> SET %U SPEED=n\n"
    "\n"
    " n is the line's bit rate; it sets the character time, so a program that\n"
    " is too slow sees overruns and fill characters (DNA) as on a real line.\n"
    " SPEED=0 (the default) uses a fixed character time of 1000 instructions,\n"
    " about 9600 bit/s on a 1-MIPS PDP-11, fast enough for the boot and slow\n"
    " enough for a driver that takes an interrupt per character (RSX DECnet).\n"
    "3 Corruption\n"
    "+sim> SET %U CORRUPTION=n\n"
    "\n"
    " Drops or corrupts a message with a probability of n times 0.1%%.\n"
    "3 Program\n"
    " The program BOOT asks the load host for (PDP-11 only):\n"
    "\n"
    "+sim> SET %U PROGRAM={SECONDARY|TERTIARY|SYSTEM}\n"
    "\n"
    " SECONDARY (the default) asks for the secondary loader (e.g. DEC's\n"
    " SECDUV.SYS), which loads the tertiary loader (TERDUV.SYS), which loads\n"
    " the system.  SYSTEM asks for the load file directly.\n"
#define DUV_HLP_ATTACH "Configuration Attach"
    "2 Attach\n"
    " The line is a TCP connection to another simulator's synchronous device:\n"
    "\n"
    "+sim> ATTACH %U port{,CONNECT=peerhost:port}\n"
    "\n"
    " It carries whole DDCMP messages, as SIMH's DMC11, DMR11, DMP11, DMV11,\n"
    " DUP11 and DPV11 do, so the other end can be any of them.  DTR and RTS\n"
    " go to the line; DSR, CTS and carrier come from it.  DETACH %U ends it.\n"
    "\n"
    " For tests with a loopback test connector (e.g. DECnet's LOOP CIRCUIT with\n"
    " a connector, or a diagnostic's external test) attach the line to a\n"
    " loopback connector, no port or peer:\n"
    "\n"
    "+sim> ATTACH %U LOOPBACK\n"
    "\n"
    " Everything the board sends comes back to it.  The modem leads are\n"
    " looped as the connector of SET %U CONNECTOR wires them (see\n"
    " Configuration Connector).  The connector stays until DETACH, also\n"
    " through a master reset and the maintenance modes.\n"
    "2 Examples\n"
    " A PDP-11/73 with a DUV11 and a MicroVAX II with a DMV11:\n"
    "\n"
    " PDP-11\n"
    "+sim> SET CPU 11/73\n"
    "+sim> SET DUV ENABLE\n"
    "+sim> ATTACH DUV0 21101,CONNECT=localhost:21102\n"
    " MicroVAX II\n"
    "+sim> SET DMV ENABLE\n"
    "+sim> ATTACH DMV0 21102,CONNECT=localhost:21101\n"
    "1 Operation\n"
    " The transmitter sends the characters the program loads; when the\n"
    " program is late in synchronous mode it sends the sync character as\n"
    " fill and sets DNA, as the board does.  On the line only complete DDCMP\n"
    " messages are sent: a message starts with SOH, ENQ or DLE and ends\n"
    " after its header CRC (ENQ) or its data CRC.  Sync and fill characters\n"
    " between messages are not sent; a message with a bad header CRC, or one\n"
    " unfinished when SEND is cleared, is dropped (SHOW %U STATISTICS).\n"
    "\n"
    " The receiver takes a message from the line when search sync is set\n"
    " (and no half-duplex transmission is going on) and delivers it a\n"
    " character per character time, followed by two sync characters as line\n"
    " fill.  In internal sync mode the message's sync characters set receiver\n"
    " active; strip sync, overrun and parity work as on the board.  Messages\n"
    " that arrive while the receiver is off wait on the line.\n"
    "1 Maintenance\n"
    " The maintenance modes of TXCSR bits 12-11 work bit by bit, as on the\n"
    " board; nothing goes to the line in them:\n"
    "\n"
    "+Internal loop (01)\n"
    "++Each pulse of the single step clock (TXCSR bit 13) clocks the\n"
    "++transmitter (bit set: a bit goes out) and the receiver (bit\n"
    "++cleared: it samples one).  The receiver input is the transmitter\n"
    "++output (space while BREAK is set) ORed with MAINT DATA (bit 14);\n"
    "++RX INP (bit 10) shows it.\n"
    "+External loop (10)\n"
    "++The same through the modem test connector (H315A, taken as\n"
    "++installed); the modem control lines are looped.\n"
    "+System test (11)\n"
    "++The board's 5 kHz test clock (SET %U SYSCLOCK) drives transmitter\n"
    "++and receiver; the transmitter output goes into the receiver.\n"
#if defined (VM_PDP11)
    "1 Booting\n"
    " The board has no boot logic: a down-line load needs a primary loader in\n"
    " the PDP-11.  BOOT provides one, a MOP bootstrap written for SIMH:\n"
    "\n"
    "+sim> SET %D ENABLE\n"
    "+sim> ATTACH %U port,CONNECT=loadhost:port\n"
    "+sim> BOOT %U\n"
    "\n"
    " It sets the line up (internal sync, 8 bits, sync character 226, DTR,\n"
    " RTS), sends MOP Request Program (device type 2, the DU11's, which DEC's\n"
    " DUV11 loaders use too) in a DDCMP maintenance message, stores the\n"
    " Memory Loads below itself (it uses the 8 KB below 160000 or below the\n"
    " end of memory) and starts the loaded program with R1 = CSR and SP =\n"
    " 1000.  Without an answer it asks again about every 5 seconds.  SET %U\n"
    " PROGRAM selects what it asks for.\n"
    "\n"
    " The load host is a DECnet node at the other end of the line, e.g. VMS\n"
    " on a MicroVAX II with a DMV11 whose circuit has SERVICE ENABLED:\n"
    "\n"
    "+DEFINE NODE 1.22 NAME PDPDUV SERVICE CIRCUIT DMP-0\n"
    "+DEFINE NODE PDPDUV SERVICE DEVICE DU CPU PDP11\n"
    "+DEFINE NODE PDPDUV SECONDARY LOADER SYS$SYSTEM:SECDUV.SYS\n"
    "+DEFINE NODE PDPDUV TERTIARY LOADER SYS$SYSTEM:TERDUV.SYS\n"
    "+DEFINE NODE PDPDUV LOAD FILE SYS$SYSTEM:PDPDUV.SYS\n"
    "\n"
    " SET %D DEBUG=TRC shows the start of the bootstrap.\n"
#endif
    "1 Monitoring\n"
    "2 $Show commands\n"
    "1 Debugging\n"
    "+sim> SET %D DEBUG={REG;INT;CHR;BIT;PKT;DATA;XMT;RCV;MDM;CON;TRC;ASY}\n"
    "\n"
    "++REG     register reads and writes\n"
    "++INT     interrupt requests and acknowledges\n"
    "++CHR     characters through transmitter and receiver\n"
    "++BIT     bits of the maintenance modes\n"
    "++PKT     DDCMP messages (DATA: with their contents)\n"
    "++MDM     modem signal changes\n"
    "++CON     connections\n"
    "1 Related Devices\n"
    " DMC11, DMR11, DMP11 (DMC device), DMV11, DUP11, DPV11, KDP11 and the\n"
    " VAX DMF32/DMB32 sync lines can be at the other end of the line.\n"
    ;
char devcount[16];

snprintf (devcount, sizeof (devcount), "%d", DUV_LINES);
return scp_help (st, dptr, uptr, flag, helpString, cptr,
                 /* name the board of the device asked about (DU or DUV), not of
                    the CPU's bus: HELP DU on a Qbus system describes the DU11 */
                 (dptr == &du_dev) ? "DU11" : "DUV11",
                 (dptr == &du_dev) ? "Unibus" : "Qbus", devcount);
}

static t_stat duv_help_attach (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
return duv_help (st, dptr, uptr, flag, DUV_HLP_ATTACH);
}

static const char *duv_description (DEVICE *dptr)
{
return (dptr == &du_dev) ? "DU11 single line synchronous interface" :
                           "DUV11 single line synchronous interface";
}
