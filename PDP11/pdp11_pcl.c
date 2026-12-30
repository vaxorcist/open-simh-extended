/* pdp11_pcl.c: PCL11-B Parallel Communications Link simulator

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

   pcl          PCL11-B Parallel Communications Link (Unibus)

   29-Dec-26    Ulli    Added SET PCL SPEED
   28-Dec-26    Ulli    Initial implementation

   The PCL11-B connects up to 16 PDP-11s or VAXes by a time division
   multiplexed (TDM) parallel bus.  Each unit has a transmitter, a receiver
   and a master section; one unit's master section generates the bus timing.

   Sources: PCL11-B option description (YC-A20TC-00), PCL11 Communications
   Systems General Introduction (YC-A20TC-01), RSX-11M PCL Support Manual
   (YC-T012C-Z0), DEC/X11 module CXPLAB0 (AC-F084B-MC), and the register bit
   names in VMS V3's error log formatter (PCL11T, PCL11R).

   How the TDM bus is simulated

   On the real bus one 16 bit word is transferred in each timeslice; the
   transmitter sends its response A code with it and the receiver answers in
   the same timeslice with its response B code.  Here a transmitter sends a
   burst of timeslices in one UDP datagram; the receiver works through them
   one by one, stops at the first one it does not acknowledge, and returns the
   number of acknowledged timeslices and its last response B.  The
   transmitter keeps the words in its silo until they are acknowledged and
   has one datagram outstanding at a time.  A lost datagram is repeated; the
   sequence number lets the receiver recognize the repetition.

   The unit with TDM address n uses UDP port <base>+n.  Every attached unit
   sends a HELLO to all other addresses twice a second, which also carries
   the state of its master section (the bus line MASTER ACTIVE).

   Speed (SET PCL SPEED, option description, table 1.1)

   The clock of the master section sets the bandwidth of the whole bus, so the
   master's setting counts; its HELLO tells the others.  The timeslices go in
   turn to all addresses from the highest one down to 1, whether they are used
   or not; the switch for the highest address must be greater than 1.  A
   transmitter therefore has 1/highest address of the bandwidth, at most one
   half.  With the address silo it has its share of the silo's list.  Words,
   CRC characters and null cycles each use one timeslice.  The highest address
   is that of the units present (on the hardware it is a switch).

   Differences from the hardware:

   - without SET PCL SPEED the bandwidth is not limited (a transmitter that is
     not in the silo's list gets no timeslice, as on the real bus);
   - the receiver sets SUC TXF with the acknowledgement of the last CRC, not
     one timeslice later.
*/

#if defined (VM_VAX)                                    /* VAX version */
#include "vax_defs.h"

#else                                                   /* PDP-11 version */
#include "pdp11_defs.h"
#endif

#include "sim_sock.h"
#include "sim_timer.h"

#define PCL_MAXU        4                               /* max units (DEC's four fixed addresses) */
#define PCL_UTMRT       PCL_MAXU                        /* transmitter time out units */
#define PCL_UTMRR       (2 * PCL_MAXU)                  /* receiver time out units */
#define IOLN_PCL        040                             /* I/O space of a unit */
#define PCL_SILO        64                              /* silo depth, words */
#define PCL_BLOCK       0200                            /* words per CRC character */
#define PCL_NADR        32                              /* TDM bus addresses (0 not used) */

/* Registers (index of the word in the unit's I/O space) */

#define R_TCR           0
#define R_TSR           1
#define R_TSDB          2
#define R_TSBC          3
#define R_TSBA          4
#define R_TMMR          5
#define R_TSCRC         6
#define R_RCR           8
#define R_RSR           9
#define R_RDDB          10
#define R_RDBC          11
#define R_RDBA          12
#define R_RDCRC         14

static const char *pcl_regnam[16] = {
    "TCR", "TSR", "TSDB", "TSBC", "TSBA", "TMMR", "TSCRC", "unused",
    "RCR", "RSR", "RDDB", "RDBC", "RDBA", "unused", "RDCRC", "unused" };

/* TCR - transmitter command register */

#define TCR_STTXM       0000001                         /* start transmission */
#define TCR_INIT        0000002                         /* transmitter initialize (WO) */
#define TCR_INHADI      0000004                         /* inhibit address increment */
#define TCR_DTORDY      0000010                         /* data output ready (RO) */
#define TCR_V_EA        4                               /* extended address 16, 17 */
#define TCR_EA          0000060
#define TCR_IE          0000100                         /* interrupt enable */
#define TCR_RDSILO      0000200                         /* read silo */
#define TCR_V_DC        8                               /* destination code */
#define TCR_SNDWD       0020000                         /* send word */
#define TCR_NPR         0040000                         /* transmitter NPR */
#define TCR_RIB         0100000                         /* retry if busy */
#define TCR_WR          0177765
#define TCR_GETDC(x)    (((x) >> TCR_V_DC) & 037)

/* RCR - receiver command register */

#define RCR_RCVDAT      0000001                         /* receive data */
#define RCR_INIT        0000002                         /* receiver initialize (WO) */
#define RCR_INHADI      0000004                         /* inhibit address increment */
#define RCR_DTIRDY      0000010                         /* data input ready (RO) */
#define RCR_V_EA        4
#define RCR_EA          0000060
#define RCR_IE          0000100                         /* interrupt enable */
#define RCR_LDSILO      0000200                         /* load silo */
#define RCR_V_IB        8                               /* identification bits (RO) */
#define RCR_RCVWD       0020000                         /* receive word */
#define RCR_NPR         0040000                         /* receiver NPR */
#define RCR_REJ         0100000                         /* reject */
#define RCR_WR          0160365

/* TSR and RSR - status registers; bits 0-3, 6-8, 10, 12-15 are common */

#define SR_RSPA         0000003                         /* response A (RO) */
#define SR_V_RSPB       2
#define SR_RSPB         0000014                         /* response B (RO) */
#define TSR_TBSBSY      0000020                         /* TDM bus busy */
#define TSR_SORE        0000040                         /* software reject */
#define RSR_CHNOPN      0000020                         /* channel open (RO) */
#define RSR_REJCOM      0000040                         /* reject complete */
#define SR_BUSY         0000100                         /* busy (RO) */
#define SR_SUCTXF       0000200                         /* successful transfer */
#define TSR_DTIRDY      0000400                         /* data input ready (RO) */
#define RSR_DTORDY      0000400                         /* data output ready (RO) */
#define TSR_OVERRUN     0001000                         /* data overrun */
#define RSR_BCOFL       0001000                         /* byte count overflow */
#define SR_TIMOUT       0002000                         /* time out */
#define TSR_MSTDWN      0004000                         /* master down */
#define RSR_PAR         0004000                         /* parity error */
#define SR_TXMERR       0010000                         /* transmission error */
#define SR_MEMOFL       0020000                         /* memory overflow */
#define SR_NXL          0040000                         /* non-existent location (W0C) */
#define SR_ERR          0100000                         /* any of bits 9-14 (RO) */
#define SR_ERRS         0077000
#define TSR_WR          0037260                         /* R/W bits */
#define RSR_WR          0037240

/* TMMR - transmitter master/maintenance register */

#define TMMR_ADR        0000037                         /* address silo */
#define TMMR_MASTER     0000400                         /* master */
#define TMMR_SEC        0001000                         /* secondary master */
#define TMMR_NOWMST     0002000                         /* now master */
#define TMMR_CHNOPN     0004000                         /* channel open (RO) */
#define TMMR_AUTADR     0010000                         /* auto address */
#define TMMR_CLRADR     0020000                         /* clear address silo (WO) */
#define TMMR_AIPRDY     0040000                         /* address input ready (RO) */
#define TMMR_AOPRDY     0100000                         /* address output ready (RO) */

/* Response codes */

#define RSPA_OFF        0                               /* error or off line */
#define RSPA_NULL       1                               /* null cycle */
#define RSPA_DATA       2                               /* valid word or CRC */
#define RSPA_LAST       3                               /* last CRC */
#define RSPB_OFF        0                               /* error, busy or off line */
#define RSPB_NULL       1                               /* null cycle */
#define RSPB_CHECK      2                               /* check failure */
#define RSPB_ACK        3                               /* acknowledge */

/* A timeslice; the kinds 0-3 are the response A codes, a block's CRC
   character (response A = valid word or CRC) has its own kind */

#define SL_BLKCRC       4
#define SL_MAX          (PCL_SILO + 3)                  /* a silo, its CRCs */
#define SL_RSPA(k)      (((k) == SL_BLKCRC) ? RSPA_DATA : (k))

typedef struct {
    uint8               kind;
    uint16              data;
    } SLICE;

#define RF_REJECT       1                               /* bus line Reject */
#define RF_TRUNC        2                               /* bus line Truncate */

/* Datagrams, all fields big endian:
   0-3 "PCL1", 4 type, 5 from, 6 to, 7 flags, 8-11 sequence number,
   12-15 epoch of the master, 16-19 mask of the addresses that get
   timeslices, 20 count, 21 response B, 22 reject/truncate, 23 -, 24... slices.
   A HELLO has in 20 and 21 the receiver's share of the timeslices (20 of 21)
   and in 22-23 the speed of the bus, which count if the sender is master. */

#define PK_HELLO        1
#define PK_BYE          2
#define PK_REQ          3
#define PK_RSP          4
#define PK_HDR          24
#define PK_MAX          (PK_HDR + (3 * SL_MAX))
#define PF_MASTER       1                               /* the sender is TDM bus master */
#define PF_QUERY        2                               /* answer with a HELLO */

#define PCL_HELLO_MS    500                             /* HELLO interval */
#define PCL_STALE_MS    3000                            /* a silent unit is gone */
#define PCL_GRACE_MS    2000                            /* no takeover that soon after ATTACH */
#define PCL_HEAR_MS     1000                            /* nor MASTER DOWN */
#define PCL_RETRY_MS    50                              /* repeat a request */
#define PCL_NULL_MS     1                               /* interval of null cycles */
#define PCL_FAST_MS     20                              /* poll fast after traffic */
#define PCL_FAST_US     50                              /* fast poll interval */
#define PCL_SPEEDMAX    65535                           /* KB/s */
#define PCL_BURST_US    10000                           /* limited speed: timeslices per request */
#define PCL_RATE_MS     500                             /* measurement of the instruction rate */
#define PCL_CATCH_US    5000                            /* and how much delay is made up for */
#define PCL_TXTIM_US    2000000                         /* transmitter time out */
#define PCL_RXTIM_US    1500000                         /* receiver time out */

#define SW_NEUTRAL      0                               /* master switch */
#define SW_MASTER       1
#define SW_SEC          2

typedef struct {                                        /* another unit on the bus */
    struct sockaddr_in  addr;
    char                name[CBUFSIZE];                 /* SET PEER, or empty */
    t_bool              seen;                           /* on the bus */
    uint32              heard;                          /* time last heard */
    t_bool              master;
    uint32              epoch;
    uint32              mask;
    uint32              speed;                          /* as master: KB/s, 0 = not limited */
    uint32              snum;                           /* and our share of the timeslices, */
    uint32              sden;                           /* snum of sden */
    t_bool              lastv;                          /* last request valid */
    uint32              lastseq;
    uint8               lastrsp[3];                     /* and its response */
    } PEER;

typedef struct {
    SOCKET              sock;
    PEER                peer[PCL_NADR];
    uint32              attached;                       /* time of ATTACH */
    uint32              hello;                          /* time of the last HELLO */
    uint32              polled;                         /* time of the last poll */
    uint32              traffic;                        /* time of the last traffic */
    uint32              sent;                           /* time of the last request */
    uint32              nulls;                          /* time of the last null cycle */
    char                req[PK_MAX];                    /* outstanding request */
    int32               reqlen;
    SLICE               sl[SL_MAX];                     /* and its timeslices */
    int32               nsl;
    int32               res;                            /* limited speed: timeslices waited for */
    double              due;                            /* and the time when they are over */
    } LINK;

/* Device state; arrays, so that they are registers for SAVE and EXAMINE */

static int32 pcl_tcr[PCL_MAXU];                         /* transmitter */
static int32 pcl_tsr[PCL_MAXU];
static int32 pcl_tsbc[PCL_MAXU];
static int32 pcl_tsba[PCL_MAXU];
static int32 pcl_tcrc[PCL_MAXU];
static int32 pcl_tcnt[PCL_MAXU];                        /* words since the last CRC */
static int32 pcl_tchn[PCL_MAXU];                        /* channel open */
static int32 pcl_tbcb[PCL_MAXU];                        /* TSBC loaded, not overflowed */
static int32 pcl_thd[PCL_MAXU];                         /* silo output is in the CRC */
static int32 pcl_tcrd[PCL_MAXU];                        /* block CRC due */
static int32 pcl_ttrn[PCL_MAXU];                        /* truncated by the receiver */
static int32 pcl_tfrz[PCL_MAXU];                        /* close with response A = 0 */
static int32 pcl_twt[PCL_MAXU];                         /* waiting for a response */
static int32 pcl_tseq[PCL_MAXU];
static int32 pcl_traw[PCL_MAXU];                        /* interrupt request */
static int32 pcl_tlin[PCL_MAXU];                        /* request and enable */
static uint16 pcl_tsil[PCL_MAXU * PCL_SILO];
static int32 pcl_trp[PCL_MAXU];
static int32 pcl_tn[PCL_MAXU];
static int32 pcl_tmmr[PCL_MAXU];                        /* master section */
static uint8 pcl_asil[PCL_MAXU * PCL_SILO];
static int32 pcl_arp[PCL_MAXU];
static int32 pcl_an[PCL_MAXU];
static int32 pcl_acir[PCL_MAXU];                        /* address silo circulating */
static int32 pcl_epoch[PCL_MAXU];
static int32 pcl_rcr[PCL_MAXU];                         /* receiver */
static int32 pcl_rsr[PCL_MAXU];
static int32 pcl_rdbc[PCL_MAXU];
static int32 pcl_rdba[PCL_MAXU];
static int32 pcl_rcrc[PCL_MAXU];
static int32 pcl_rcnt[PCL_MAXU];
static int32 pcl_rbcb[PCL_MAXU];                        /* RDBC loaded, not overflowed */
static int32 pcl_rbco[PCL_MAXU];                        /* RDBC overflowed, BC OFL not yet set */
static int32 pcl_rdat[PCL_MAXU];                        /* RCV DAT was set in this message */
static int32 pcl_rtrn[PCL_MAXU];                        /* truncating */
static int32 pcl_rfrz[PCL_MAXU];                        /* close with response B = 0 */
static int32 pcl_rraw[PCL_MAXU];
static int32 pcl_rlin[PCL_MAXU];
static uint16 pcl_rsil[PCL_MAXU * PCL_SILO];
static int32 pcl_rrp[PCL_MAXU];
static int32 pcl_rn[PCL_MAXU];
static int32 pcl_adr[PCL_MAXU] = { 1, 2, 3, 4 };        /* TDM bus address switches */
static int32 pcl_sw[PCL_MAXU];                          /* master switch */
static int32 pcl_spd = 0;                               /* speed of the bus as master, KB/s */
static int32 pcl_ireq = 0;                              /* 2 bits per unit: tx, rx */
static LINK pcl_link[PCL_MAXU];

#define PCL_NLINES      (pcl_dib.lnt / IOLN_PCL)

static t_stat pcl_rd (int32 *data, int32 PA, int32 access);
static t_stat pcl_wr (int32 data, int32 PA, int32 access);
static int32 pcl_inta (void);
static t_stat pcl_svc (UNIT *uptr);
static t_stat pcl_ttmr_svc (UNIT *uptr);
static t_stat pcl_rtmr_svc (UNIT *uptr);
static t_stat pcl_reset (DEVICE *dptr);
static t_stat pcl_attach (UNIT *uptr, CONST char *cptr);
static t_stat pcl_detach (UNIT *uptr);
static t_stat pcl_set_lines (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat pcl_show_lines (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat pcl_show_vec (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat pcl_set_addr (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat pcl_show_addr (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat pcl_set_master (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat pcl_show_master (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat pcl_set_speed (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat pcl_show_speed (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat pcl_set_peer (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat pcl_set_nopeer (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat pcl_show_peer (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat pcl_show_bus (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat pcl_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
static t_stat pcl_help_attach (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
static const char *pcl_description (DEVICE *dptr);
static void pcl_irq (int32 u);
static void pcl_rx_npr (int32 u);
static void pcl_hello (int32 u, int32 flags);
static int32 pcl_rx (int32 u, int32 from, const SLICE *sl, int32 n, int32 *nack, int32 *flags);
static void pcl_tx_rsp (int32 u, int32 nack, int32 rspb, int32 flags);
static void pcl_mkhdr (int32 u, char *b, int32 type, int32 to, int32 flags, uint32 seq);
static void pcl_send (int32 u, int32 to, const char *b, int32 len);

extern int32 tmxr_poll;

/* The PDP-11 simulator has no BR5 bit left: the PCL11-B shares one with the
   KMS11, whose interrupt acknowledge routine calls this one first.  The bit
   goes off when neither has a request. */

#if defined (VM_VAX)
#define PCL_IACK        &pcl_inta
#define PCL_CLR_INT     CLR_INT (PCL)
#else
extern t_bool kms_ipend;
extern int32 kms_pcl_inta (void);
#define PCL_IACK        &kms_pcl_inta
#define PCL_CLR_INT     if (!kms_ipend) CLR_INT (PCL)

int32 pcl_shared_inta (void)
{
return pcl_ireq ? pcl_inta () : 0;
}

t_bool pcl_ipend (void)
{
return pcl_ireq != 0;
}
#endif

static DIB pcl_dib = {
    IOBA_AUTO, IOLN_PCL, &pcl_rd, &pcl_wr,
    1, IVCL (PCL), VEC_AUTO, { PCL_IACK }, IOLN_PCL
    };

static UNIT pcl_unit[3 * PCL_MAXU] = {
    { UDATA (&pcl_svc, UNIT_ATTABLE|UNIT_IDLE, 0) },
    { UDATA (&pcl_svc, UNIT_ATTABLE|UNIT_IDLE|UNIT_DIS, 0) },
    { UDATA (&pcl_svc, UNIT_ATTABLE|UNIT_IDLE|UNIT_DIS, 0) },
    { UDATA (&pcl_svc, UNIT_ATTABLE|UNIT_IDLE|UNIT_DIS, 0) },
    { UDATA (&pcl_ttmr_svc, UNIT_IDLE|UNIT_DIS, 0) },
    { UDATA (&pcl_ttmr_svc, UNIT_IDLE|UNIT_DIS, 0) },
    { UDATA (&pcl_ttmr_svc, UNIT_IDLE|UNIT_DIS, 0) },
    { UDATA (&pcl_ttmr_svc, UNIT_IDLE|UNIT_DIS, 0) },
    { UDATA (&pcl_rtmr_svc, UNIT_IDLE|UNIT_DIS, 0) },
    { UDATA (&pcl_rtmr_svc, UNIT_IDLE|UNIT_DIS, 0) },
    { UDATA (&pcl_rtmr_svc, UNIT_IDLE|UNIT_DIS, 0) },
    { UDATA (&pcl_rtmr_svc, UNIT_IDLE|UNIT_DIS, 0) }
    };

static REG pcl_reg[] = {
    { BRDATAD (TCR,     pcl_tcr,  DEV_RDX, 16, PCL_MAXU, "transmitter command register") },
    { BRDATAD (TSR,     pcl_tsr,  DEV_RDX, 16, PCL_MAXU, "transmitter status register") },
    { BRDATAD (TSBC,    pcl_tsbc, DEV_RDX, 16, PCL_MAXU, "transmitter source byte count") },
    { BRDATAD (TSBA,    pcl_tsba, DEV_RDX, 16, PCL_MAXU, "transmitter source bus address") },
    { BRDATAD (TMMR,    pcl_tmmr, DEV_RDX, 16, PCL_MAXU, "transmitter master/maintenance register") },
    { BRDATAD (TSCRC,   pcl_tcrc, DEV_RDX, 16, PCL_MAXU, "transmitter source CRC") },
    { BRDATAD (RCR,     pcl_rcr,  DEV_RDX, 16, PCL_MAXU, "receiver command register") },
    { BRDATAD (RSR,     pcl_rsr,  DEV_RDX, 16, PCL_MAXU, "receiver status register") },
    { BRDATAD (RDBC,    pcl_rdbc, DEV_RDX, 16, PCL_MAXU, "receiver destination byte count") },
    { BRDATAD (RDBA,    pcl_rdba, DEV_RDX, 16, PCL_MAXU, "receiver destination bus address") },
    { BRDATAD (RDCRC,   pcl_rcrc, DEV_RDX, 16, PCL_MAXU, "receiver destination CRC") },
    { BRDATAD (TSILO,   pcl_tsil, DEV_RDX, 16, PCL_MAXU * PCL_SILO, "transmitter data silo") },
    { BRDATAD (TSILOP,  pcl_trp,  10, 7, PCL_MAXU, "transmitter data silo output position") },
    { BRDATAD (TSILON,  pcl_tn,   10, 7, PCL_MAXU, "words in the transmitter data silo") },
    { BRDATAD (RSILO,   pcl_rsil, DEV_RDX, 16, PCL_MAXU * PCL_SILO, "receiver data silo") },
    { BRDATAD (RSILOP,  pcl_rrp,  10, 7, PCL_MAXU, "receiver data silo output position") },
    { BRDATAD (RSILON,  pcl_rn,   10, 7, PCL_MAXU, "words in the receiver data silo") },
    { BRDATAD (ASILO,   pcl_asil, DEV_RDX, 5, PCL_MAXU * PCL_SILO, "address silo") },
    { BRDATAD (ASILOP,  pcl_arp,  10, 7, PCL_MAXU, "address silo output position") },
    { BRDATAD (ASILON,  pcl_an,   10, 7, PCL_MAXU, "addresses in the address silo") },
    { BRDATAD (ACIRC,   pcl_acir, 2, 1, PCL_MAXU, "address silo: output ready at the last read") },
    { BRDATAD (TCNT,    pcl_tcnt, 10, 8, PCL_MAXU, "words sent since the last CRC character") },
    { BRDATAD (TCHN,    pcl_tchn, 2, 1, PCL_MAXU, "transmitter channel open") },
    { BRDATAD (TBCB,    pcl_tbcb, 2, 1, PCL_MAXU, "TSBC loaded and not overflowed") },
    { BRDATAD (THEAD,   pcl_thd,  2, 1, PCL_MAXU, "word at the silo output included in the CRC") },
    { BRDATAD (TCRCD,   pcl_tcrd, 2, 1, PCL_MAXU, "block CRC character due") },
    { BRDATAD (TTRUNC,  pcl_ttrn, 2, 1, PCL_MAXU, "message truncated by the receiver") },
    { BRDATAD (TFRZ,    pcl_tfrz, 2, 1, PCL_MAXU, "error: send response A = 0 and close") },
    { BRDATAD (TREQ,    pcl_traw, 2, 1, PCL_MAXU, "transmitter interrupt request") },
    { BRDATAD (TLINE,   pcl_tlin, 2, 1, PCL_MAXU, "transmitter interrupt request and enable") },
    { BRDATAD (EPOCH,   pcl_epoch, 10, 31, PCL_MAXU, "number of the bus mastership") },
    { BRDATAD (RCNT,    pcl_rcnt, 10, 8, PCL_MAXU, "words received since the last CRC character") },
    { BRDATAD (RBCB,    pcl_rbcb, 2, 1, PCL_MAXU, "RDBC loaded and not overflowed") },
    { BRDATAD (RBCO,    pcl_rbco, 2, 1, PCL_MAXU, "RDBC overflowed, BC OFL not yet set") },
    { BRDATAD (RDAT,    pcl_rdat, 2, 1, PCL_MAXU, "RCV DAT was set during this message") },
    { BRDATAD (RTRUNC,  pcl_rtrn, 2, 1, PCL_MAXU, "receiver truncating the message") },
    { BRDATAD (RFRZ,    pcl_rfrz, 2, 1, PCL_MAXU, "error: send response B = 0 and close") },
    { BRDATAD (RREQ,    pcl_rraw, 2, 1, PCL_MAXU, "receiver interrupt request") },
    { BRDATAD (RLINE,   pcl_rlin, 2, 1, PCL_MAXU, "receiver interrupt request and enable") },
    { ORDATAD (IREQ,    pcl_ireq, 2 * PCL_MAXU, "interrupts, transmitter and receiver of each unit") },
    { FLDATAD (INT,     IREQ (PCL), INT_V_PCL, "interrupt pending") },
    { BRDATAD (ADDRESS, pcl_adr,  10, 5, PCL_MAXU, "TDM bus address switches"), REG_HRO },
    { BRDATAD (MASTERSW, pcl_sw,  10, 2, PCL_MAXU, "master switch"), REG_HRO },
    { DRDATAD (SPEED,   pcl_spd,  16, "TDM bus speed as master, KB/s"), REG_HRO },
    { GRDATA (DEVADDR,  pcl_dib.ba, DEV_RDX, 32, 0), REG_HRO },
    { GRDATA (DEVVEC,   pcl_dib.vec, DEV_RDX, 16, 0), REG_HRO },
    { GRDATA (DEVLNT,   pcl_dib.lnt, DEV_RDX, 16, 0), REG_HRO },
    { NULL }
    };

static MTAB pcl_mod[] = {
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "LINES", "LINES=n",
        &pcl_set_lines, &pcl_show_lines, NULL, "Number of PCL11-B units (1-4)" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "SPEED", "SPEED=n",
        &pcl_set_speed, &pcl_show_speed, NULL, "TDM bus speed as master, KB/s (0=not limited)" },
    { MTAB_XTD|MTAB_VUN|MTAB_VALR, 0, "ADDRESS", "ADDRESS=n",
        &pcl_set_addr, &pcl_show_addr, NULL, "TDM bus address of the unit, 1-31 (decimal)" },
    { MTAB_XTD|MTAB_VUN, SW_MASTER, "MASTER", "MASTER",
        &pcl_set_master, &pcl_show_master, NULL, "Master switch: TDM bus master" },
    { MTAB_XTD|MTAB_VUN, SW_SEC, NULL, "SECONDARY",
        &pcl_set_master, NULL, NULL, "Master switch: secondary (backup) master" },
    { MTAB_XTD|MTAB_VUN, SW_NEUTRAL, NULL, "NEUTRAL",
        &pcl_set_master, NULL, NULL, "Master switch: neutral, set by software only" },
    { MTAB_XTD|MTAB_VUN|MTAB_VALR, 0, "PEER", "PEER=n;host{:port}",
        &pcl_set_peer, &pcl_show_peer, NULL, "Unit with TDM bus address n is on another host" },
    { MTAB_XTD|MTAB_VUN|MTAB_VALO, 0, NULL, "NOPEER{=n}",
        &pcl_set_nopeer, NULL, NULL, "Remove the peer n, or all peers" },
    { MTAB_XTD|MTAB_VUN|MTAB_NMO, 0, "BUS", NULL,
        NULL, &pcl_show_bus, NULL, "Display the units seen on the TDM bus" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, IOLN_PCL, "CSR", "CSR",
        &set_addr, &show_addr, NULL, "Unibus address" },
    { MTAB_XTD|MTAB_VDV, 1, NULL, "AUTOCONFIGURE",
        &set_addr_flt, NULL, NULL, "Enable autoconfiguration of address & vector" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "VECTOR", "VECTOR",
        &set_vec, &pcl_show_vec, NULL, "Interrupt vector" },
    { 0 }
    };

#define DBG_REG         0x0001
#define DBG_INT         0x0002
#define DBG_NPR         0x0004
#define DBG_TDM         0x0008
#define DBG_NET         0x0010
#define DBG_MST         0x0020

static DEBTAB pcl_deb[] = {
    { "REG",    DBG_REG, "Register access" },
    { "INT",    DBG_INT, "Interrupts" },
    { "NPR",    DBG_NPR, "Transfers from and to memory" },
    { "TDM",    DBG_TDM, "Timeslices and channels on the TDM bus" },
    { "NET",    DBG_NET, "Datagrams" },
    { "MASTER", DBG_MST, "Master section" },
    { NULL }
    };

DEVICE pcl_dev = {
    "PCL", pcl_unit, pcl_reg, pcl_mod,
    3 * PCL_MAXU, 10, 31, 1, DEV_RDX, 8,
    NULL, NULL, &pcl_reset,
    NULL, &pcl_attach, &pcl_detach,
    &pcl_dib, DEV_DISABLE | DEV_DIS | DEV_UBUS | DEV_DEBUG, 0,
    pcl_deb, NULL, NULL, &pcl_help, &pcl_help_attach, NULL,
    &pcl_description
    };

/* CRC character: the old one goes through 16 steps of the division, most
   significant bit first, then the word is added.  Polynomial and order are
   derived from the table of 64 words and CRCs in DEC's stand-alone diagnostic
   (CZPLBC0, errors 121 and 262), which agrees with nothing else. */

static int32 pcl_crc (int32 crc, int32 data)
{
int32 i;

for (i = 0; i < 16; i++)
    crc = ((crc << 1) & 0177777) ^ ((crc & 0100000) ? 01006 : 0);
return crc ^ (data & 0177777);
}

/* Run the unit soon: DEC's diagnostic wants an NPR within three instructions */

static void pcl_kick (int32 u)
{
sim_activate_abs (&pcl_unit[u], 2);
}

/* Time outs: restarted by every word transferred, off when not busy.  The
   partner is another program, so the host's time must have passed as well: a
   simulator that has just started does not yet know its own speed. */

static t_bool pcl_timer_early (UNIT *uptr, int32 usec)
{
int32 left = (usec / 1000) - (int32) (sim_os_msec () - (uint32) uptr->u4);

if (left <= 0)
    return FALSE;
sim_activate_after (uptr, left * 1000);
return TRUE;
}

static void pcl_timer (int32 u, int32 base, t_bool on)
{
UNIT *uptr = &pcl_unit[base + u];

sim_cancel (uptr);
uptr->u4 = (int32) sim_os_msec ();
if (on)
    sim_activate_after (uptr, (base == PCL_UTMRT) ? PCL_TXTIM_US : PCL_RXTIM_US);
}

/* The bus line MASTER ACTIVE, and the addresses that get timeslices */

static uint32 pcl_own_mask (int32 u)
{
uint32 mask = 0;
int32 i;

if (pcl_tmmr[u] & TMMR_AUTADR)                          /* counter: all of them */
    return 0xFFFFFFFE;
for (i = 0; i < pcl_an[u]; i++)
    mask |= 1u << pcl_asil[(u * PCL_SILO) + ((pcl_arp[u] + i) % PCL_SILO)];
return mask;
}

static t_bool pcl_other_master (int32 u, uint32 *mask)
{
int32 i;

for (i = 1; i < PCL_NADR; i++) {
    if ((i != pcl_adr[u]) && pcl_link[u].peer[i].seen && pcl_link[u].peer[i].master) {
        if (mask)
            *mask = pcl_link[u].peer[i].mask;
        return TRUE;
        }
    }
return FALSE;
}

static t_bool pcl_master_active (int32 u, uint32 *mask)
{
if (pcl_tmmr[u] & TMMR_MASTER) {
    if (mask)
        *mask = pcl_own_mask (u);
    return TRUE;
    }
return pcl_other_master (u, mask);
}

/* Limited speed.  pcl_share: the timeslices that address <a> gets from this
   unit's master section, *num of *den.  pcl_slice_us: the time between two
   timeslices of this unit's transmitter in microseconds, 0 if not limited. */

static void pcl_share (int32 u, int32 a, uint32 *num, uint32 *den)
{
int32 i;

*num = 0;
if (pcl_tmmr[u] & TMMR_AUTADR) {                        /* counter: highest address to 1 */
    *den = 2;
    for (i = 1; i < PCL_NADR; i++) {
        if (((i == pcl_adr[u]) || pcl_link[u].peer[i].seen) && (i > (int32) *den))
            *den = (uint32) i;
        }
    if (a <= (int32) *den)
        *num = 1;
    return;
    }
*den = (uint32) pcl_an[u];
for (i = 0; i < pcl_an[u]; i++) {
    if (pcl_asil[(u * PCL_SILO) + ((pcl_arp[u] + i) % PCL_SILO)] == a)
        *num = *num + 1;
    }
}

static double pcl_slice_us (int32 u, uint32 *speed)
{
uint32 num = 0, den = 0;
int32 i;

*speed = 0;
if (pcl_tmmr[u] & TMMR_MASTER) {
    *speed = (uint32) pcl_spd;
    pcl_share (u, pcl_adr[u], &num, &den);
    }
else {
    for (i = 1; i < PCL_NADR; i++) {
        PEER *pp = &pcl_link[u].peer[i];

        if ((i != pcl_adr[u]) && pp->seen && pp->master) {
            *speed = pp->speed;
            num = pp->snum;
            den = pp->sden;
            break;
            }
        }
    }
if ((*speed == 0) || (num == 0) || (den == 0))
    return 0.0;
return (2000.0 * den) / ((double) *speed * num);        /* 2 bytes */
}

/* Instructions per microsecond.  SIMH's own estimate is too high while the
   simulator's clock runs behind and catches up, so it is measured here against
   the host's clock, twice a second while there is limited traffic. */

static double pcl_ips (void)
{
static uint32 ms0 = 0;                                  /* start of the measurement */
static double gt0 = 0.0;
static double ips = 0.0;                                /* measured, 0 = not yet */
double est = sim_timer_inst_per_sec () / 1000000.0;
uint32 ms = sim_os_msec () - ms0;

if (ms >= PCL_RATE_MS) {
    ips = (sim_gtime () - gt0) / (1000.0 * ms);
    if ((ms > (2 * PCL_RATE_MS)) ||                     /* no traffic or stopped meanwhile */
        (ips < (0.1 * est)) || (ips > (10.0 * est)))
        ips = 0.0;
    ms0 = sim_os_msec ();
    gt0 = sim_gtime ();
    }
return (ips > 0.0) ? ips : est;
}

/* Limited speed: wait until n timeslices are over, then return how many of
   them may be used now; 0 = not yet.  Before a channel is open it is one, which
   shows whether the receiver is there.  Within a message time lost by the
   datagrams' way to the other simulator and back is made up for. */

static int32 pcl_pace (int32 u, int32 n)
{
LINK *lk = &pcl_link[u];
uint32 speed;
double us = pcl_slice_us (u, &speed);
double ips = pcl_ips ();
double now = sim_gtime ();
int32 max;

if (us <= 0.0) {
    lk->res = 0;
    return n;
    }
if (lk->res && (lk->due > (now + (1000000.0 * ips))))   /* (time was set back) */
    lk->res = 0;
if (lk->res == 0) {
    max = pcl_tchn[u] ? (int32) (PCL_BURST_US / us) : 1;
    if (max < 1)
        max = 1;
    lk->res = (n < max) ? n : max;
    if (!pcl_tchn[u] || (lk->due > now))                /* a new message starts now, */
        lk->due = now;                                  /* the others are in sequence */
    else if (lk->due < (now - (PCL_CATCH_US * ips)))
        lk->due = now - (PCL_CATCH_US * ips);
    lk->due += lk->res * us * ips;
    }
if (now < lk->due)
    return 0;
if (n > lk->res)
    n = lk->res;
lk->res = 0;
return n;
}

static void pcl_become_master (int32 u, t_bool takeover)
{
int32 i;

for (i = 1; i < PCL_NADR; i++) {                        /* a later mastership wins */
    if ((int32) pcl_link[u].peer[i].epoch > pcl_epoch[u])
        pcl_epoch[u] = (int32) pcl_link[u].peer[i].epoch;
    }
if (takeover)
    pcl_epoch[u] = pcl_epoch[u] + 1;
pcl_tmmr[u] = (pcl_tmmr[u] | TMMR_MASTER) & ~TMMR_SEC;
if (takeover)
    pcl_tmmr[u] |= TMMR_NOWMST;
sim_debug (DBG_MST, &pcl_dev, "PCL%d: TDM bus master%s\n", u, takeover ? " (was secondary)" : "");
}

/* Master switch and secondary: called whenever the bus line may have changed */

static void pcl_check_master (int32 u)
{
int32 old = pcl_tmmr[u];

if (!(pcl_tmmr[u] & TMMR_MASTER) && !pcl_other_master (u, NULL)) {
    if (pcl_sw[u] == SW_MASTER)
        pcl_become_master (u, FALSE);
    else if ((pcl_tmmr[u] & TMMR_SEC) &&
             (!(pcl_unit[u].flags & UNIT_ATT) ||        /* let a master announce itself */
              ((sim_os_msec () - pcl_link[u].attached) > PCL_GRACE_MS)))
        pcl_become_master (u, TRUE);
    }
if ((pcl_sw[u] == SW_SEC) && !(pcl_tmmr[u] & TMMR_MASTER))
    pcl_tmmr[u] |= TMMR_SEC;
if ((pcl_tmmr[u] ^ old) & TMMR_MASTER)
    pcl_hello (u, 0);
}

/* Interrupts.  A bus request is made when the request (any of the conditions)
   and the enable bit come together; it is withdrawn when one of them goes. */

static void pcl_set_ireq (int32 bit, t_bool on)
{
if (on)
    pcl_ireq |= (1 << bit);
else
    pcl_ireq &= ~(1 << bit);
if (pcl_ireq)
    SET_INT (PCL);
else
    PCL_CLR_INT;
}

static void pcl_irq (int32 u)
{
int32 raw, line;

if (pcl_tsr[u] & SR_ERRS)
    pcl_tsr[u] |= SR_ERR;
else
    pcl_tsr[u] &= ~SR_ERR;
if (pcl_rsr[u] & SR_ERRS)
    pcl_rsr[u] |= SR_ERR;
else
    pcl_rsr[u] &= ~SR_ERR;

raw = ((pcl_tsr[u] & SR_ERR) && !pcl_tfrz[u]) ||        /* transmitter */
      (pcl_tsr[u] & (SR_SUCTXF | TSR_SORE)) ||
      ((pcl_tsr[u] & TSR_TBSBSY) && !(pcl_tcr[u] & TCR_RIB));
if (raw && !pcl_traw[u]) {                              /* the request clears the */
    pcl_tcr[u] &= ~(TCR_STTXM | TCR_SNDWD);             /* command bits */
    if (!pcl_tchn[u])
        pcl_timer (u, PCL_UTMRT, FALSE);
    }
pcl_traw[u] = raw;
line = (raw || (pcl_tmmr[u] & TMMR_NOWMST)) && (pcl_tcr[u] & TCR_IE);
if (line != pcl_tlin[u]) {
    sim_debug (DBG_INT, &pcl_dev, "PCL%d: transmitter interrupt %s, TSR=%06o\n",
               u, line ? "request" : "off", pcl_tsr[u]);
    pcl_tlin[u] = line;
    pcl_set_ireq (2 * u, line);
    }

raw = ((pcl_rsr[u] & SR_ERR) && !pcl_rfrz[u]) ||        /* receiver */
      (pcl_rsr[u] & (SR_SUCTXF | RSR_REJCOM));
if (raw && !pcl_rraw[u])
    pcl_rcr[u] &= ~(RCR_RCVDAT | RCR_RCVWD);
pcl_rraw[u] = raw;
line = (raw || (pcl_rn[u] && !(pcl_rcr[u] & RCR_NPR))) && (pcl_rcr[u] & RCR_IE);
if (line != pcl_rlin[u]) {
    sim_debug (DBG_INT, &pcl_dev, "PCL%d: receiver interrupt %s, RSR=%06o\n",
               u, line ? "request" : "off", pcl_rsr[u]);
    pcl_rlin[u] = line;
    pcl_set_ireq ((2 * u) + 1, line);
    }
}

static int32 pcl_inta (void)                            /* the transmitter is nearer */
{                                                       /* to the processor */
int32 i;

for (i = 0; i < (2 * PCL_MAXU); i++) {
    if (pcl_ireq & (1 << i)) {
        pcl_set_ireq (i, FALSE);
        sim_debug (DBG_INT, &pcl_dev, "PCL%d: %s interrupt\n", i / 2, (i & 1) ? "receiver" : "transmitter");
        return pcl_dib.vec + (4 * i);
        }
    }
return 0;
}

/* Transmitter data silo.  A word is run through the CRC logic when it gets
   to the output; after 200 (octal) words the CRC character comes next. */

static void pcl_tx_head (int32 u)
{
if (pcl_tn[u] && !pcl_thd[u] && !pcl_tcrd[u]) {
    pcl_tcrc[u] = pcl_crc (pcl_tcrc[u], pcl_tsil[(u * PCL_SILO) + pcl_trp[u]]);
    pcl_tcnt[u]++;
    pcl_thd[u] = 1;
    }
}

static void pcl_tx_pop (int32 u)
{
if (pcl_tn[u] == 0)
    return;
pcl_trp[u] = (pcl_trp[u] + 1) % PCL_SILO;
pcl_tn[u]--;
pcl_thd[u] = 0;
if (pcl_tcnt[u] >= PCL_BLOCK)
    pcl_tcrd[u] = 1;
pcl_tx_head (u);
}

static void pcl_tx_push (int32 u, int32 data)
{
pcl_tsil[(u * PCL_SILO) + ((pcl_trp[u] + pcl_tn[u]) % PCL_SILO)] = (uint16) data;
pcl_tn[u]++;
pcl_tx_head (u);
pcl_tsbc[u] = (pcl_tsbc[u] + 2) & 0177777;
if ((pcl_tsbc[u] & ~1) == 0) {                          /* overflow: message loaded */
    pcl_tbcb[u] = 0;
    pcl_tcr[u] &= ~TCR_NPR;
    }
}

static void pcl_tx_clear (int32 u)
{
pcl_tn[u] = pcl_trp[u] = pcl_thd[u] = 0;
}

/* Transmitter NPR: memory to silo */

static void pcl_tx_npr (int32 u)
{
uint32 ba;
uint16 w;

while ((pcl_tcr[u] & TCR_NPR) && pcl_tbcb[u] && (pcl_tn[u] < PCL_SILO) &&
       !(pcl_tsr[u] & SR_ERRS)) {
    ba = (((pcl_tcr[u] & TCR_EA) >> TCR_V_EA) << 16) | (pcl_tsba[u] & ~1);
    if (Map_ReadW (ba, 2, &w)) {
        sim_debug (DBG_NPR, &pcl_dev, "PCL%d: no memory at %06o\n", u, ba);
        pcl_tsr[u] |= SR_NXL;
        pcl_tfrz[u] = pcl_tchn[u];
        break;
        }
    if (!(pcl_tcr[u] & TCR_INHADI)) {
        ba = ba + 2;
        if (ba > 0777777)
            pcl_tsr[u] |= SR_MEMOFL;
        pcl_tsba[u] = ba & 0177777;
        pcl_tcr[u] = (pcl_tcr[u] & ~TCR_EA) | (((ba >> 16) & 3) << TCR_V_EA);
        }
    pcl_tx_push (u, w);
    }
}

/* Receiver data silo and NPR: silo to memory.  After 200 (octal) words the
   receiver expects a CRC character: the input is not ready for a word. */

#define PCL_RXRDY(u)    ((pcl_rn[u] < PCL_SILO) && (pcl_rcnt[u] < PCL_BLOCK))

static void pcl_rx_push (int32 u, int32 data)
{
pcl_rsil[(u * PCL_SILO) + ((pcl_rrp[u] + pcl_rn[u]) % PCL_SILO)] = (uint16) data;
pcl_rn[u]++;
pcl_rcrc[u] = pcl_crc (pcl_rcrc[u], data);
pcl_rcnt[u]++;
}

static void pcl_rx_pop (int32 u)
{
if (pcl_rn[u] == 0)
    return;
pcl_rrp[u] = (pcl_rrp[u] + 1) % PCL_SILO;
pcl_rn[u]--;
}

static void pcl_rx_npr (int32 u)
{
uint32 ba;
uint16 w;

while ((pcl_rcr[u] & RCR_NPR) && pcl_rn[u] && !(pcl_rsr[u] & SR_ERRS)) {
    if (!pcl_rbcb[u]) {                                 /* no count left */
        if (pcl_rbco[u])
            pcl_rsr[u] |= RSR_BCOFL;                    /* once: the program clears it */
        pcl_rbco[u] = 0;                                /* before it sets REJ */
        break;
        }
    ba = (((pcl_rcr[u] & RCR_EA) >> RCR_V_EA) << 16) | (pcl_rdba[u] & ~1);
    w = pcl_rsil[(u * PCL_SILO) + pcl_rrp[u]];
    if (Map_WriteW (ba, 2, &w)) {
        sim_debug (DBG_NPR, &pcl_dev, "PCL%d: no memory at %06o\n", u, ba);
        pcl_rsr[u] |= SR_NXL;
        pcl_rfrz[u] = (pcl_rsr[u] & RSR_CHNOPN) != 0;
        break;
        }
    pcl_rx_pop (u);
    if (!(pcl_rcr[u] & RCR_INHADI)) {
        ba = ba + 2;
        if (ba > 0777777)
            pcl_rsr[u] |= SR_MEMOFL;
        pcl_rdba[u] = ba & 0177777;
        pcl_rcr[u] = (pcl_rcr[u] & ~RCR_EA) | (((ba >> 16) & 3) << RCR_V_EA);
        }
    pcl_rdbc[u] = (pcl_rdbc[u] + 2) & 0177777;
    if ((pcl_rdbc[u] & ~1) == 0) {
        pcl_rbcb[u] = 0;
        pcl_rbco[u] = 1;
        }
    }
}

/* The transmitter goes off line within a message: its response A is 0 from now
   on, which closes the receiver's channel.  Sent once; if it gets lost, the
   receiver times out. */

static void pcl_tx_offline (int32 u)
{
LINK *lk = &pcl_link[u];
int32 nack, flags, dc = TCR_GETDC (pcl_tcr[u]);
SLICE off;
char b[PK_HDR + 3];

if (!pcl_tchn[u] && !pcl_twt[u])
    return;
pcl_tchn[u] = pcl_twt[u] = 0;
off.kind = RSPA_OFF;
off.data = 0;
if (dc == pcl_adr[u]) {
    pcl_rx (u, dc, &off, 1, &nack, &flags);
    return;
    }
pcl_tseq[u] = (pcl_tseq[u] + 1) & 0x7FFFFFFF;
pcl_mkhdr (u, b, PK_REQ, dc, 0, (uint32) pcl_tseq[u]);
b[20] = 1;
b[PK_HDR] = RSPA_OFF;
b[PK_HDR + 1] = b[PK_HDR + 2] = 0;
pcl_send (u, dc, b, sizeof (b));
lk->traffic = sim_os_msec ();
}

/* Close a channel */

static void pcl_tx_close (int32 u, int32 bits)
{
pcl_tchn[u] = pcl_ttrn[u] = pcl_tfrz[u] = pcl_twt[u] = pcl_link[u].res = 0;
pcl_tsr[u] |= bits;
if (bits & SR_SUCTXF)
    pcl_tsr[u] &= ~(SR_RSPA | SR_RSPB);
pcl_tcr[u] &= ~(TCR_STTXM | TCR_SNDWD);
if (bits & SR_SUCTXF)                                   /* (after an error it can be read) */
    pcl_tcrc[u] = pcl_tcnt[u] = pcl_thd[u] = pcl_tcrd[u] = 0;
pcl_timer (u, PCL_UTMRT, FALSE);
sim_debug (DBG_TDM, &pcl_dev, "PCL%d: transmitter channel closed, TSR=%06o\n", u, pcl_tsr[u]);
pcl_irq (u);
}

static void pcl_rx_close (int32 u, int32 bits)
{
pcl_rsr[u] = (pcl_rsr[u] & ~RSR_CHNOPN) | bits;
if (bits & SR_SUCTXF)
    pcl_rsr[u] &= ~(SR_RSPA | SR_RSPB);
pcl_rcr[u] &= ~(RCR_RCVDAT | RCR_RCVWD);
if (bits & RSR_REJCOM)
    pcl_rcr[u] &= ~RCR_REJ;
pcl_rtrn[u] = pcl_rfrz[u] = pcl_rdat[u] = 0;
pcl_rcrc[u] = pcl_rcnt[u] = 0;
pcl_timer (u, PCL_UTMRR, FALSE);
sim_debug (DBG_TDM, &pcl_dev, "PCL%d: receiver channel closed, RSR=%06o\n", u, pcl_rsr[u]);
pcl_irq (u);
}

/* The receiver: work through the timeslices sl[0..n-1] of transmitter <from>.
   Returns the last response B, the number of timeslices acknowledged and the
   state of the bus lines Reject and Truncate. */

static int32 pcl_rx (int32 u, int32 from, const SLICE *sl, int32 n, int32 *nack, int32 *flags)
{
int32 i, rspb = RSPB_NULL;

*nack = *flags = 0;
for (i = 0; i < n; i++) {
    int32 kind = sl[i].kind;

    if (!(pcl_rsr[u] & RSR_CHNOPN)) {                   /* no channel */
        if (kind != RSPA_DATA)                          /* only a word opens it */
            return RSPB_OFF;
        if (!(pcl_rcr[u] & RCR_RCVWD) || (pcl_rsr[u] & SR_ERRS))
            return RSPB_OFF;                            /* not set up to open one */
        pcl_rcr[u] = (pcl_rcr[u] & ~(037 << RCR_V_IB)) | (from << RCR_V_IB);
        pcl_rcrc[u] = pcl_rcnt[u] = 0;
        if (!PCL_RXRDY (u))                             /* no room: null cycle, the */
            return RSPB_NULL;                           /* transmitter takes it as error */
        pcl_rsr[u] |= RSR_CHNOPN;
        pcl_rdat[u] = pcl_rtrn[u] = pcl_rfrz[u] = 0;
        sim_debug (DBG_TDM, &pcl_dev, "PCL%d: receiver channel open with %d\n", u, from);
        }
    else if (((pcl_rcr[u] >> RCR_V_IB) & 037) != from)  /* open with another one */
        return RSPB_OFF;
    if (pcl_rfrz[u]) {                                  /* error */
        pcl_rx_close (u, 0);
        return RSPB_OFF;
        }
    if (pcl_rcr[u] & RCR_RCVDAT)
        pcl_rdat[u] = 1;
    if ((pcl_rcr[u] & RCR_REJ) && !pcl_rtrn[u]) {
        pcl_rsr[u] = (pcl_rsr[u] & ~(SR_RSPA | SR_RSPB)) |
            SL_RSPA (kind) | (RSPB_NULL << SR_V_RSPB);
        if (!pcl_rdat[u]) {                             /* reject */
            *flags = RF_REJECT;
            pcl_rx_close (u, RSR_REJCOM);
            return RSPB_NULL;
            }
        *flags = RF_TRUNC;                              /* truncate */
        pcl_rtrn[u] = 1;
        pcl_rn[u] = pcl_rrp[u] = pcl_rcrc[u] = pcl_rcnt[u] = 0;
        pcl_timer (u, PCL_UTMRR, TRUE);
        sim_debug (DBG_TDM, &pcl_dev, "PCL%d: receiver truncates\n", u);
        pcl_irq (u);
        return RSPB_NULL;
        }
    switch (kind) {

    case RSPA_OFF:                                      /* transmitter has an error */
        pcl_rsr[u] = (pcl_rsr[u] & ~(SR_RSPA | SR_RSPB)) | (RSPB_NULL << SR_V_RSPB);
        pcl_rx_close (u, SR_TXMERR);
        return RSPB_NULL;

    case RSPA_DATA:
        if (pcl_rn[u] >= PCL_SILO)
            pcl_rx_npr (u);
        if ((pcl_rn[u] >= PCL_SILO) || !(pcl_rcr[u] & (RCR_RCVDAT | RCR_RCVWD)))
            rspb = RSPB_NULL;
        else {
            pcl_rx_push (u, sl[i].data);
            pcl_rcr[u] &= ~RCR_RCVWD;
            pcl_timer (u, PCL_UTMRR, TRUE);
            rspb = RSPB_ACK;
            }
        break;

    case RSPA_LAST:                                     /* wait until the silo is empty */
        pcl_rx_npr (u);
        if (pcl_rn[u] && (pcl_rcrc[u] == sl[i].data)) {
            rspb = RSPB_NULL;                           /* (a bad CRC does not wait) */
            break;
            }
                                                        /* fall through */
    case SL_BLKCRC:
        if (pcl_rcrc[u] != sl[i].data) {
            pcl_rsr[u] = (pcl_rsr[u] & ~(SR_RSPA | SR_RSPB)) |
                SL_RSPA (kind) | (RSPB_CHECK << SR_V_RSPB);
            pcl_rx_close (u, SR_TXMERR);
            return RSPB_CHECK;
            }
        pcl_rcrc[u] = pcl_rcnt[u] = 0;
        rspb = RSPB_ACK;
        if (kind == RSPA_LAST) {
            *nack = i + 1;
            pcl_rx_close (u, SR_SUCTXF | (pcl_rtrn[u] ? RSR_REJCOM : 0));
            return RSPB_ACK;
            }
        break;

    default:                                            /* null cycle */
        rspb = RSPB_NULL;
        break;
        }
    pcl_rsr[u] = (pcl_rsr[u] & ~(SR_RSPA | SR_RSPB)) | SL_RSPA (kind) | (rspb << SR_V_RSPB);
    if (rspb != RSPB_ACK)
        break;
    *nack = i + 1;
    }
pcl_rx_npr (u);
pcl_irq (u);
return rspb;
}

/* Datagrams */

static void pcl_put32 (char *p, uint32 v)
{
p[0] = (char) (v >> 24); p[1] = (char) (v >> 16); p[2] = (char) (v >> 8); p[3] = (char) v;
}

static uint32 pcl_get32 (const char *p)
{
const uint8 *q = (const uint8 *) p;

return (((uint32) q[0]) << 24) | (((uint32) q[1]) << 16) | (((uint32) q[2]) << 8) | q[3];
}

static void pcl_mkhdr (int32 u, char *b, int32 type, int32 to, int32 flags, uint32 seq)
{
memset (b, 0, PK_HDR);
memcpy (b, "PCL1", 4);
b[4] = (char) type;
b[5] = (char) pcl_adr[u];
b[6] = (char) to;
b[7] = (char) (flags | ((pcl_tmmr[u] & TMMR_MASTER) ? PF_MASTER : 0));
pcl_put32 (b + 8, seq);
pcl_put32 (b + 12, (uint32) pcl_epoch[u]);
pcl_put32 (b + 16, pcl_own_mask (u));
if (type == PK_HELLO) {
    uint32 num, den;

    pcl_share (u, to, &num, &den);
    b[20] = (char) num;
    b[21] = (char) den;
    b[22] = (char) (pcl_spd >> 8);
    b[23] = (char) pcl_spd;
    }
}

static void pcl_send (int32 u, int32 to, const char *b, int32 len)
{
if (pcl_unit[u].flags & UNIT_ATT)
    sim_udp_send (pcl_link[u].sock, b, len, &pcl_link[u].peer[to].addr);
}

static void pcl_hello_all (int32 u, int32 type, int32 flags)
{
char b[PK_HDR];
int32 i;

if (!(pcl_unit[u].flags & UNIT_ATT))
    return;
for (i = 1; i < PCL_NADR; i++) {
    if (i == pcl_adr[u])
        continue;
    pcl_mkhdr (u, b, type, i, flags, 0);
    pcl_send (u, i, b, PK_HDR);
    }
pcl_link[u].hello = sim_os_msec ();
}

static void pcl_hello (int32 u, int32 flags)
{
pcl_hello_all (u, PK_HELLO, flags);
}

static void pcl_receive (int32 u, const char *b, int32 len, const struct sockaddr_in *sa)
{
LINK *lk = &pcl_link[u];
PEER *pp;
int32 type, from, i, n;
uint32 now = sim_os_msec ();

if ((len < PK_HDR) || memcmp (b, "PCL1", 4))
    return;
type = b[4];
from = b[5];
if ((from < 1) || (from >= PCL_NADR) || (from == pcl_adr[u]) || (b[6] != pcl_adr[u]))
    return;
pp = &lk->peer[from];
if ((sa->sin_addr.s_addr != pp->addr.sin_addr.s_addr) || (sa->sin_port != pp->addr.sin_port)) {
    sim_debug (DBG_NET, &pcl_dev, "PCL%d: datagram for %d from an unknown sender ignored\n", u, from);
    return;
    }
if (type == PK_BYE) {
    sim_debug (DBG_NET, &pcl_dev, "PCL%d: unit %d has left the bus\n", u, from);
    pp->seen = pp->master = pp->lastv = FALSE;
    return;
    }
if (!pp->seen) {
    sim_debug (DBG_NET, &pcl_dev, "PCL%d: unit %d is on the bus\n", u, from);
    pp->lastv = FALSE;
    }
pp->seen = TRUE;
pp->heard = now;
pp->master = (b[7] & PF_MASTER) != 0;
pp->epoch = pcl_get32 (b + 12);
pp->mask = pcl_get32 (b + 16);
if (pp->master && (pcl_tmmr[u] & TMMR_MASTER)) {        /* two masters */
    if (((int32) pp->epoch > pcl_epoch[u]) ||           /* the later one, or the */
        (((int32) pp->epoch == pcl_epoch[u]) && (from < pcl_adr[u]))) { /* lower address stays */
        pcl_tmmr[u] &= ~TMMR_MASTER;
        sim_debug (DBG_MST, &pcl_dev, "PCL%d: unit %d is the TDM bus master\n", u, from);
        pcl_hello (u, 0);
        }
    }
if (type == PK_HELLO) {
    pp->snum = (uint8) b[20];
    pp->sden = (uint8) b[21];
    pp->speed = (((uint32) (uint8) b[22]) << 8) | (uint8) b[23];
    if (b[7] & PF_QUERY) {
        char h[PK_HDR];

        pcl_mkhdr (u, h, PK_HELLO, from, 0, 0);
        pcl_send (u, from, h, PK_HDR);
        }
    return;
    }
lk->traffic = now;
if (type == PK_REQ) {
    SLICE sl[SL_MAX];
    char r[PK_HDR];
    uint32 seq = pcl_get32 (b + 8);
    int32 nack = 0, flags = 0, rspb;

    n = (uint8) b[20];
    if ((n > SL_MAX) || (len != (PK_HDR + (3 * n))))
        return;
    if (pp->lastv && (seq != pp->lastseq) && ((pp->lastseq - seq) < 64))
        return;                                         /* an old one, overtaken */
    if (!pp->lastv || (seq != pp->lastseq)) {
        for (i = 0; i < n; i++) {
            const uint8 *q = (const uint8 *) b + PK_HDR + (3 * i);

            sl[i].kind = q[0];
            sl[i].data = (uint16) ((q[1] << 8) | q[2]);
            }
        rspb = pcl_rx (u, from, sl, n, &nack, &flags);
        sim_debug (DBG_TDM, &pcl_dev, "PCL%d: %d timeslices from %d (first %d), %d acknowledged, response B=%d%s%s\n",
                   u, n, from, n ? sl[0].kind : -1, nack, rspb,
                   (flags & RF_REJECT) ? ", reject" : "", (flags & RF_TRUNC) ? ", truncate" : "");
        pp->lastv = TRUE;
        pp->lastseq = seq;
        pp->lastrsp[0] = (uint8) nack;
        pp->lastrsp[1] = (uint8) rspb;
        pp->lastrsp[2] = (uint8) flags;
        }
    pcl_mkhdr (u, r, PK_RSP, from, 0, seq);
    memcpy (r + 20, pp->lastrsp, 3);
    pcl_send (u, from, r, PK_HDR);
    return;
    }
if ((type == PK_RSP) && pcl_twt[u] && (from == TCR_GETDC (pcl_tcr[u])) &&
    (pcl_get32 (b + 8) == (uint32) pcl_tseq[u])) {
    pcl_twt[u] = 0;
    pcl_tx_rsp (u, (uint8) b[20], b[21], b[22]);
    }
}

static void pcl_poll (int32 u)
{
LINK *lk = &pcl_link[u];
char b[PK_MAX];
struct sockaddr_in sa;
uint32 now = sim_os_msec ();
uint32 gap = now - lk->polled;
int32 i, len;

if (!(pcl_unit[u].flags & UNIT_ATT))
    return;
if (gap > (PCL_STALE_MS / 3)) {                         /* the simulator was stopped: */
    for (i = 1; i < PCL_NADR; i++)                      /* do not blame the others */
        lk->peer[i].heard += gap;
    pcl_hello (u, PF_QUERY);
    }
lk->polled = now;
for (i = 0; (i < 200) && ((len = sim_udp_recv (lk->sock, b, sizeof (b), &sa)) > 0); i++)
    pcl_receive (u, b, len, &sa);
if ((now - lk->hello) >= PCL_HELLO_MS)
    pcl_hello (u, 0);
now = sim_os_msec ();
for (i = 1; i < PCL_NADR; i++) {
    if (lk->peer[i].seen && ((int32) (now - lk->peer[i].heard) > PCL_STALE_MS)) {
        sim_debug (DBG_NET, &pcl_dev, "PCL%d: unit %d is silent\n", u, i);
        lk->peer[i].seen = lk->peer[i].master = lk->peer[i].lastv = FALSE;
        }
    }
}

/* Transmitter: put the next timeslices together.  Works on copies of the
   silo and CRC state; pcl_tx_rsp removes what was acknowledged. */

static int32 pcl_tx_build (int32 u, SLICE *sl)
{
int32 n = 0, w = 0, crc = pcl_tcrc[u], cnt = pcl_tcnt[u], due = pcl_tcrd[u];
int32 all = pcl_ttrn[u] || (pcl_tcr[u] & TCR_STTXM);

while (n < (SL_MAX - 1)) {
    if (due) {                                          /* block CRC character */
        if (!all && !(pcl_tcr[u] & TCR_SNDWD))
            break;
        sl[n].kind = SL_BLKCRC;
        sl[n++].data = (uint16) crc;
        crc = cnt = due = 0;
        if (w < pcl_tn[u]) {                            /* next word to the output */
            crc = pcl_crc (0, pcl_tsil[(u * PCL_SILO) + ((pcl_trp[u] + w) % PCL_SILO)]);
            cnt = 1;
            }
        continue;
        }
    if (w < pcl_tn[u]) {                                /* a word */
        if (!all && (!(pcl_tcr[u] & TCR_SNDWD) || w))
            break;
        sl[n].kind = RSPA_DATA;
        sl[n++].data = pcl_tsil[(u * PCL_SILO) + ((pcl_trp[u] + w) % PCL_SILO)];
        w++;
        if (cnt >= PCL_BLOCK)
            due = 1;
        else if (w < pcl_tn[u]) {
            crc = pcl_crc (crc, pcl_tsil[(u * PCL_SILO) + ((pcl_trp[u] + w) % PCL_SILO)]);
            cnt++;
            }
        continue;
        }
    if (all && !pcl_tbcb[u] && (pcl_tchn[u] || w)) {    /* end of message */
        sl[n].kind = RSPA_LAST;
        sl[n++].data = (uint16) crc;
        }
    break;
    }
return n;
}

/* Transmitter: hand the timeslices to the receiver */

static void pcl_tx_send (int32 u, int32 n)
{
LINK *lk = &pcl_link[u];
int32 dc = TCR_GETDC (pcl_tcr[u]);
int32 i, nack = 0, flags = 0, rspb = RSPB_OFF;

lk->nsl = n;
if (dc == pcl_adr[u]) {                                 /* own receiver */
    rspb = pcl_rx (u, dc, lk->sl, n, &nack, &flags);
    pcl_tx_rsp (u, nack, rspb, flags);
    return;
    }
if (!(pcl_unit[u].flags & UNIT_ATT) || !lk->peer[dc].seen) {
    pcl_tx_rsp (u, 0, RSPB_OFF, 0);                     /* nobody there */
    return;
    }
pcl_tseq[u] = (pcl_tseq[u] + 1) & 0x7FFFFFFF;
pcl_mkhdr (u, lk->req, PK_REQ, dc, 0, (uint32) pcl_tseq[u]);
lk->req[20] = (char) n;
for (i = 0; i < n; i++) {
    lk->req[PK_HDR + (3 * i)] = (char) lk->sl[i].kind;
    lk->req[PK_HDR + (3 * i) + 1] = (char) (lk->sl[i].data >> 8);
    lk->req[PK_HDR + (3 * i) + 2] = (char) lk->sl[i].data;
    }
lk->reqlen = PK_HDR + (3 * n);
pcl_send (u, dc, lk->req, lk->reqlen);
lk->sent = lk->traffic = sim_os_msec ();
pcl_twt[u] = 1;
}

/* Transmitter: the receiver's answer */

static void pcl_tx_rsp (int32 u, int32 nack, int32 rspb, int32 flags)
{
LINK *lk = &pcl_link[u];
int32 i, kind, words = 0, last = 0;

if (nack > lk->nsl)
    nack = lk->nsl;
for (i = 0; i < nack; i++) {
    kind = lk->sl[i].kind;
    if (kind == RSPA_DATA) {
        pcl_tx_pop (u);
        words++;
        }
    else if (kind == SL_BLKCRC) {
        pcl_tcrc[u] = pcl_tcnt[u] = pcl_tcrd[u] = 0;
        pcl_tx_head (u);
        }
    else if (kind == RSPA_LAST)
        last = 1;
    }
if (words) {
    if (!pcl_tchn[u])
        sim_debug (DBG_TDM, &pcl_dev, "PCL%d: transmitter channel open with %d\n", u, TCR_GETDC (pcl_tcr[u]));
    pcl_tchn[u] = 1;
    pcl_tsr[u] &= ~TSR_TBSBSY;
    pcl_timer (u, PCL_UTMRT, TRUE);
    }
if (lk->nsl == 0)
    return;
kind = lk->sl[(nack < lk->nsl) ? nack : (nack - 1)].kind;
pcl_tsr[u] = (pcl_tsr[u] & ~(SR_RSPA | SR_RSPB)) | SL_RSPA (kind) | (rspb << SR_V_RSPB);
if (flags & RF_REJECT) {
    pcl_tx_close (u, TSR_SORE);
    return;
    }
if (flags & RF_TRUNC) {
    pcl_tx_clear (u);
    pcl_tsbc[u] = pcl_tbcb[u] = 0;
    pcl_tcr[u] &= ~TCR_NPR;
    pcl_tcrc[u] = pcl_tcnt[u] = pcl_tcrd[u] = 0;
    pcl_ttrn[u] = 1;
    pcl_timer (u, PCL_UTMRT, TRUE);
    return;
    }
switch (rspb) {

case RSPB_ACK:
    if (last)
        pcl_tx_close (u, SR_SUCTXF | (pcl_ttrn[u] ? TSR_SORE : 0));
    else if (words && !(pcl_tcr[u] & TCR_STTXM)) {      /* single word sent */
        pcl_tcr[u] &= ~TCR_SNDWD;
        pcl_tsr[u] = (pcl_tsr[u] & ~(SR_RSPA | SR_RSPB)) | SR_SUCTXF;
        }
    else if (kind == RSPA_NULL)                         /* accepted a null cycle */
        pcl_tx_close (u, SR_TXMERR);
    break;

case RSPB_NULL:
    if (!pcl_tchn[u])                                   /* first word not accepted */
        pcl_tx_close (u, SR_TXMERR);
    break;

case RSPB_CHECK:
    pcl_tx_close (u, SR_TXMERR);
    break;

default:                                                /* off line or busy */
    if (pcl_tchn[u])
        pcl_tx_close (u, SR_TXMERR);
    else
        pcl_tsr[u] |= TSR_TBSBSY;
    break;
    }
pcl_irq (u);
}

/* Transmitter: use the timeslices.  Returns TRUE when there is more to do. */

static t_bool pcl_tx (int32 u)
{
LINK *lk = &pcl_link[u];
uint32 mask, now = sim_os_msec ();
int32 n;

if (pcl_twt[u]) {                                       /* waiting for the answer */
    if (!lk->peer[TCR_GETDC (pcl_tcr[u])].seen) {       /* gone meanwhile: off line */
        pcl_twt[u] = 0;
        pcl_tx_rsp (u, 0, RSPB_OFF, 0);
        return FALSE;
        }
    if ((now - lk->sent) >= PCL_RETRY_MS) {
        sim_debug (DBG_NET, &pcl_dev, "PCL%d: request %d repeated\n", u, pcl_tseq[u]);
        pcl_send (u, TCR_GETDC (pcl_tcr[u]), lk->req, lk->reqlen);
        lk->sent = now;
        }
    return FALSE;
    }
if (pcl_tfrz[u]) {                                      /* error: tell the receiver */
    n = pcl_tsr[u] & (SR_RSPA | SR_RSPB);               /* these stay frozen */
    pcl_tx_offline (u);
    pcl_tx_close (u, 0);
    pcl_tsr[u] = (pcl_tsr[u] & ~(SR_RSPA | SR_RSPB)) | n;
    return FALSE;
    }
if (!pcl_tchn[u] &&                                     /* nothing to do */
    (!(pcl_tcr[u] & TCR_SNDWD) || (pcl_tsr[u] & SR_ERRS)))
    return FALSE;
n = pcl_tx_build (u, lk->sl);
if ((n == 0) && !pcl_tchn[u])                           /* no word ready */
    return FALSE;
if (!pcl_master_active (u, &mask)) {
    if ((pcl_unit[u].flags & UNIT_ATT) && ((now - lk->attached) < PCL_HEAR_MS))
        return FALSE;                                   /* not heard of any unit yet */
    pcl_tx_offline (u);
    pcl_tx_close (u, TSR_MSTDWN);
    return FALSE;
    }
if (!(mask & (1u << pcl_adr[u])))                       /* never gets a timeslice */
    return FALSE;
if (n == 0) {                                           /* null cycle */
    if ((TCR_GETDC (pcl_tcr[u]) != pcl_adr[u]) &&       /* not too many datagrams */
        ((now - lk->nulls) < PCL_NULL_MS))
        return FALSE;
    lk->nulls = now;
    lk->sl[0].kind = RSPA_NULL;
    lk->sl[0].data = 0;
    n = 1;
    }
if ((n = pcl_pace (u, n)) == 0)                         /* limited speed: not yet */
    return FALSE;
pcl_tx_send (u, n);
return !pcl_twt[u] && (pcl_tsr[u] & SR_RSPB) == (RSPB_ACK << SR_V_RSPB);
}

/* Unit service: NPRs, timeslices, datagrams */

static t_stat pcl_svc (UNIT *uptr)
{
int32 u = (int32) (uptr - pcl_unit);
LINK *lk = &pcl_link[u];
int32 i;
t_bool more = TRUE;

pcl_poll (u);
pcl_check_master (u);
for (i = 0; more && (i < 4); i++) {
    pcl_rx_npr (u);
    pcl_tx_npr (u);
    pcl_irq (u);
    more = pcl_tx (u);
    }
pcl_rx_npr (u);
pcl_tx_npr (u);
pcl_irq (u);
if (more)
    sim_activate_after (uptr, 2 * PCL_SILO);            /* a silo at 2 us per word */
else if (pcl_twt[u] || pcl_tchn[u] || (pcl_rsr[u] & RSR_CHNOPN) || (pcl_tcr[u] & TCR_SNDWD) ||
         ((uptr->flags & UNIT_ATT) && ((sim_os_msec () - lk->traffic) < PCL_FAST_MS)))
    sim_activate_after (uptr, PCL_FAST_US);
else if ((uptr->flags & UNIT_ATT) || (pcl_tmmr[u] & TMMR_SEC))
    sim_clock_coschedule (uptr, tmxr_poll);
return SCPE_OK;
}

static t_stat pcl_ttmr_svc (UNIT *uptr)
{
int32 u = (int32) (uptr - pcl_unit) - PCL_UTMRT;

if (pcl_timer_early (uptr, PCL_TXTIM_US))
    return SCPE_OK;
if (pcl_tchn[u] || (pcl_tcr[u] & TCR_SNDWD)) {
    pcl_tx_offline (u);
    pcl_tx_close (u, SR_TIMOUT);
    }
return SCPE_OK;
}

static t_stat pcl_rtmr_svc (UNIT *uptr)
{
int32 u = (int32) (uptr - pcl_unit) - PCL_UTMRR;

if (pcl_timer_early (uptr, PCL_RXTIM_US))
    return SCPE_OK;
if (pcl_rsr[u] & RSR_CHNOPN)
    pcl_rx_close (u, SR_TIMOUT);
return SCPE_OK;
}

/* TX INIT and RC INIT */

static void pcl_tx_init (int32 u)
{
pcl_tx_offline (u);
pcl_tcr[u] = pcl_tsr[u] = pcl_tsbc[u] = pcl_tsba[u] = 0;
pcl_tcrc[u] = pcl_tcnt[u] = pcl_tcrd[u] = 0;
pcl_tchn[u] = pcl_tbcb[u] = pcl_ttrn[u] = pcl_tfrz[u] = pcl_twt[u] = pcl_link[u].res = 0;
pcl_tx_clear (u);
pcl_timer (u, PCL_UTMRT, FALSE);
pcl_irq (u);
}

static void pcl_rx_init (int32 u)
{
pcl_rcr[u] = pcl_rsr[u] = pcl_rdbc[u] = pcl_rdba[u] = 0;
pcl_rcrc[u] = pcl_rcnt[u] = 0;
pcl_rbcb[u] = pcl_rbco[u] = pcl_rdat[u] = pcl_rtrn[u] = pcl_rfrz[u] = 0;
pcl_rn[u] = pcl_rrp[u] = 0;
pcl_timer (u, PCL_UTMRR, FALSE);
pcl_irq (u);
}

/* I/O dispatch */

static t_stat pcl_rd (int32 *data, int32 PA, int32 access)
{
int32 u = ((PA - pcl_dib.ba) & IOPAGEMASK) / IOLN_PCL;
int32 r = (PA >> 1) & 017;

*data = 0;
if (u >= (int32) PCL_NLINES)
    return SCPE_NXM;
switch (r) {

case R_TCR:
    *data = pcl_tcr[u] | ((pcl_tn[u] && !pcl_tcrd[u]) ? TCR_DTORDY : 0);
    break;

case R_TSR:
    *data = pcl_tsr[u] | ((pcl_tn[u] < PCL_SILO) ? TSR_DTIRDY : 0) |
            ((pcl_tchn[u] || (pcl_tcr[u] & TCR_SNDWD)) ? SR_BUSY : 0);
    break;

case R_TSDB:
    if (pcl_tn[u])
        *data = pcl_tsil[(u * PCL_SILO) + pcl_trp[u]];
    if ((access == READ) && (pcl_tcr[u] & TCR_RDSILO) && !pcl_twt[u] &&
        pcl_tn[u] && !pcl_tcrd[u]) {
        pcl_tx_pop (u);
        if (!pcl_tchn[u]) {                             /* a word leaving the silo opens */
            pcl_tchn[u] = 1;                            /* the channel, whatever the cause */
            pcl_timer (u, PCL_UTMRT, TRUE);
            }
        pcl_kick (u);
        }
    break;

case R_TSBC:
    *data = pcl_tsbc[u];
    break;

case R_TSBA:
    *data = pcl_tsba[u];
    break;

case R_TMMR:
    *data = (pcl_tmmr[u] & (TMMR_MASTER | TMMR_SEC | TMMR_NOWMST | TMMR_AUTADR)) |
            (pcl_tchn[u] ? TMMR_CHNOPN : 0) |
            ((pcl_an[u] < PCL_SILO) ? TMMR_AIPRDY : 0) |
            (pcl_an[u] ? (TMMR_AOPRDY | pcl_asil[(u * PCL_SILO) + pcl_arp[u]]) : 0);
    if ((access == READ) && pcl_an[u] &&
        ((pcl_tmmr[u] & (TMMR_AUTADR | TMMR_MASTER)) == TMMR_MASTER)) {
        int32 a = u * PCL_SILO;                         /* the silo circulates: between two */
                                                        /* addresses the output is not ready */
        if ((pcl_acir[u] = !pcl_acir[u]) == 0)
            *data &= ~TMMR_AOPRDY;
        else {
            pcl_asil[a + ((pcl_arp[u] + pcl_an[u]) % PCL_SILO)] = pcl_asil[a + pcl_arp[u]];
            pcl_arp[u] = (pcl_arp[u] + 1) % PCL_SILO;
            }
        }
    if ((access == READ) && !(PA & 1) && pcl_an[u] &&
        (pcl_tcr[u] & TCR_RDSILO) && (pcl_tmmr[u] & TMMR_AUTADR)) {
        pcl_arp[u] = (pcl_arp[u] + 1) % PCL_SILO;
        pcl_an[u]--;
        }
    break;

case R_TSCRC:
    *data = pcl_tcrc[u];
    break;

case R_RCR:
    *data = pcl_rcr[u] | (PCL_RXRDY (u) ? RCR_DTIRDY : 0);
    break;

case R_RSR:
    *data = pcl_rsr[u] | (pcl_rn[u] ? RSR_DTORDY : 0) |
            (((pcl_rsr[u] & RSR_CHNOPN) || (pcl_rcr[u] & RCR_RCVWD)) ? SR_BUSY : 0);
    break;

case R_RDDB:
    if (pcl_rn[u])
        *data = pcl_rsil[(u * PCL_SILO) + pcl_rrp[u]];
    if ((access == READ) && pcl_rn[u] && !(pcl_rcr[u] & (RCR_NPR | RCR_LDSILO))) {
        int32 n = pcl_rn[u];

        pcl_rx_pop (u);
        pcl_rn[u] = 0;                                  /* DTORDY drops until the next */
        pcl_irq (u);                                    /* word is at the output */
        pcl_rn[u] = n - 1;
        pcl_irq (u);
        if (pcl_rsr[u] & RSR_CHNOPN)
            pcl_kick (u);
        }
    break;

case R_RDBC:
    *data = pcl_rdbc[u];
    break;

case R_RDBA:
    *data = pcl_rdba[u];
    break;

case R_RDCRC:
    *data = pcl_rcrc[u];
    break;
    }
sim_debug (DBG_REG, &pcl_dev, "PCL%d: read %s = %06o\n", u, pcl_regnam[r], *data);
return SCPE_OK;
}

static t_stat pcl_wr (int32 data, int32 PA, int32 access)
{
int32 u = ((PA - pcl_dib.ba) & IOPAGEMASK) / IOLN_PCL;
int32 r = (PA >> 1) & 017;
int32 mask = 0177777, old;

if (u >= (int32) PCL_NLINES)
    return SCPE_NXM;
if (access == WRITEB) {                                 /* byte: which one, its value */
    data = (PA & 1) ? ((data & 0377) << 8) : (data & 0377);
    mask = (PA & 1) ? 0177400 : 0000377;
    }
data = data & 0177777;
sim_debug (DBG_REG, &pcl_dev, "PCL%d: write %s, data %06o mask %06o\n", u, pcl_regnam[r], data, mask);
switch (r) {

case R_TCR:
    if (data & TCR_INIT) {                              /* clears all bits */
        pcl_tx_init (u);
        break;
        }
    old = pcl_tcr[u];
    mask = mask & TCR_WR;
    pcl_tcr[u] = (old & ~mask) | (data & mask);
    if ((pcl_tcr[u] & ~old) & TCR_SNDWD) {              /* start of a word */
        if (!(pcl_tcr[u] & TCR_RIB))
            pcl_tsr[u] &= ~TSR_TBSBSY;                  /* (a new attempt) */
        if (!pcl_tchn[u] && !pcl_twt[u]) {              /* a new message: new CRC */
            pcl_tcrc[u] = pcl_tcnt[u] = pcl_thd[u] = pcl_tcrd[u] = 0;
            pcl_tx_head (u);
            }
        pcl_timer (u, PCL_UTMRT, TRUE);
        }
    else if (!pcl_tchn[u] && !(pcl_tcr[u] & TCR_SNDWD))
        pcl_timer (u, PCL_UTMRT, FALSE);
    pcl_irq (u);
    pcl_kick (u);
    break;

case R_TSR:
    old = pcl_tsr[u];
    pcl_tsr[u] = (old & ~(mask & TSR_WR)) | (data & mask & TSR_WR);
    if ((mask & SR_NXL) && !(data & SR_NXL))
        pcl_tsr[u] &= ~SR_NXL;
    if ((pcl_tsr[u] & ~old & SR_ERRS) && pcl_tchn[u])   /* error set by program */
        pcl_tfrz[u] = 1;
    if (!(pcl_tsr[u] & SR_ERRS))
        pcl_tfrz[u] = 0;
    pcl_irq (u);
    pcl_kick (u);
    break;

case R_TSDB:                                            /* load the silo */
    if (pcl_tcr[u] & (TCR_NPR | TCR_RDSILO))
        break;
    if (pcl_tn[u] >= PCL_SILO) {
        pcl_tsr[u] |= TSR_OVERRUN;
        pcl_tfrz[u] = pcl_tchn[u];
        pcl_irq (u);
        }
    else
        pcl_tx_push (u, data);
    pcl_kick (u);
    break;

case R_TSBC:
    pcl_tsbc[u] = (pcl_tsbc[u] & ~mask) | (data & mask);
    pcl_tbcb[u] = 1;
    pcl_kick (u);
    break;

case R_TSBA:
    pcl_tsba[u] = (pcl_tsba[u] & ~mask) | (data & mask);
    break;

case R_TMMR:
    old = pcl_tmmr[u];
    if (mask & 0177400) {
        int32 wr = TMMR_SEC | TMMR_NOWMST | TMMR_AUTADR;

        if (data & TMMR_CLRADR)
            pcl_an[u] = pcl_arp[u] = 0;
        pcl_tmmr[u] = (old & ~wr) | (data & wr);
        if (!(data & TMMR_MASTER))
            pcl_tmmr[u] &= ~TMMR_MASTER;
        else if (!(old & TMMR_MASTER) && !pcl_other_master (u, NULL))
            pcl_become_master (u, FALSE);               /* only when there is no other */
        if (pcl_tmmr[u] & TMMR_MASTER)
            pcl_tmmr[u] &= ~TMMR_SEC;
        }
    if (pcl_an[u] == 0)                                 /* empty silo sets AUT ADR */
        pcl_tmmr[u] |= TMMR_AUTADR;
    if ((mask & 0000377) && (pcl_tmmr[u] & TMMR_AUTADR) &&
        !(pcl_tcr[u] & TCR_RDSILO) && (pcl_an[u] < PCL_SILO)) {
        pcl_asil[(u * PCL_SILO) + ((pcl_arp[u] + pcl_an[u]) % PCL_SILO)] = data & TMMR_ADR;
        pcl_an[u]++;
        }
    if ((pcl_tmmr[u] ^ old) & (TMMR_MASTER | TMMR_AUTADR))
        pcl_hello (u, 0);
    pcl_check_master (u);
    pcl_irq (u);
    pcl_kick (u);
    break;

case R_RCR:
    if (data & RCR_INIT) {
        pcl_rx_init (u);
        break;
        }
    mask = mask & RCR_WR;
    pcl_rcr[u] = (pcl_rcr[u] & ~mask) | (data & mask);
    if ((pcl_rsr[u] & RSR_CHNOPN) && (pcl_rcr[u] & RCR_RCVDAT))
        pcl_rdat[u] = 1;
    if ((pcl_rsr[u] & RSR_CHNOPN) && (pcl_rcr[u] & RCR_REJ) && pcl_rdat[u])
        pcl_rn[u] = pcl_rrp[u] = 0;                     /* truncate: the next timeslice empties */
                                                        /* the silo; here it may take 1 ms, and */
                                                        /* DTO RDY must not interrupt meanwhile */
    pcl_irq (u);
    pcl_kick (u);
    break;

case R_RSR:
    old = pcl_rsr[u];
    pcl_rsr[u] = (old & ~(mask & RSR_WR)) | (data & mask & RSR_WR);
    if ((mask & SR_NXL) && !(data & SR_NXL))
        pcl_rsr[u] &= ~SR_NXL;
    if ((pcl_rsr[u] & ~old & SR_ERRS) && (old & RSR_CHNOPN))
        pcl_rfrz[u] = 1;
    if (!(pcl_rsr[u] & SR_ERRS))
        pcl_rfrz[u] = 0;
    pcl_irq (u);
    pcl_kick (u);
    break;

case R_RDDB:                                            /* maintenance: load the silo */
    if ((pcl_rcr[u] & RCR_LDSILO) && PCL_RXRDY (u)) {
        pcl_rx_push (u, data);
        pcl_irq (u);
        pcl_kick (u);
        }
    break;

case R_RDBC:
    pcl_rdbc[u] = (pcl_rdbc[u] & ~mask) | (data & mask);
    pcl_rbcb[u] = 1;
    pcl_rbco[u] = 0;
    pcl_kick (u);
    break;

case R_RDBA:
    pcl_rdba[u] = (pcl_rdba[u] & ~mask) | (data & mask);
    break;

default:                                                /* read only or not used */
    break;
    }
return SCPE_OK;
}

/* Device reset (BUS INIT) */

static t_stat pcl_reset (DEVICE *dptr)
{
int32 u, old;

pcl_ireq = 0;
PCL_CLR_INT;
for (u = 0; u < PCL_MAXU; u++) {
    pcl_tlin[u] = pcl_rlin[u] = 0;
    pcl_tx_init (u);
    pcl_rx_init (u);
    old = pcl_tmmr[u];
    pcl_an[u] = pcl_arp[u] = 0;
    pcl_tmmr[u] = TMMR_AUTADR;
    if ((pcl_sw[u] == SW_MASTER) && (old & TMMR_MASTER))
        pcl_tmmr[u] |= TMMR_MASTER;                     /* held by the switch */
    sim_cancel (&pcl_unit[u]);
    if ((dptr->flags & DEV_DIS) || (pcl_unit[u].flags & UNIT_DIS))
        continue;
    if ((pcl_tmmr[u] ^ old) & TMMR_MASTER)
        pcl_hello (u, 0);
    pcl_check_master (u);
    if (pcl_unit[u].flags & UNIT_ATT)
        sim_activate_abs (&pcl_unit[u], 0);
    }
return auto_config (dptr->name, (dptr->flags & DEV_DIS) ? 0 : PCL_NLINES);
}

/* ATTACH PCLn baseport: this unit uses UDP port baseport + TDM address */

static t_stat pcl_peer_addr (int32 u, int32 n)          /* resolve the address of unit n */
{
PEER *pp = &pcl_link[u].peer[n];
char port[16];

sprintf (port, "%d", (int) pcl_unit[u].u3 + n);
if (sim_udp_resolve (pp->name[0] ? pp->name : "localhost", port, &pp->addr))
    return sim_messagef (SCPE_ARG, "PCL%d: can't resolve the address of peer %d: %s\n", (int) u, (int) n, pp->name);
return SCPE_OK;
}

static t_stat pcl_attach (UNIT *uptr, CONST char *cptr)
{
int32 u = (int32) (uptr - pcl_unit);
LINK *lk = &pcl_link[u];
char bindto[CBUFSIZE];
int32 i, base;
t_bool remote = FALSE;
t_stat r;

if ((uptr->flags & UNIT_DIS) || (u >= PCL_MAXU))
    return SCPE_NOATT;
base = (int32) get_uint (cptr, 10, 65535 - PCL_NADR, &r);
if ((r != SCPE_OK) || (base == 0))
    return sim_messagef (SCPE_ARG, "The base port number of the TDM bus is needed: ATTACH PCL%d 5000\n", (int) u);
if (uptr->flags & UNIT_ATT)
    pcl_detach (uptr);
uptr->u3 = base;
for (i = 1; i < PCL_NADR; i++) {
    if ((r = pcl_peer_addr (u, i)) != SCPE_OK)
        return r;
    if (lk->peer[i].name[0])
        remote = TRUE;
    lk->peer[i].seen = lk->peer[i].master = lk->peer[i].lastv = FALSE;
    lk->peer[i].epoch = 0;
    }
sprintf (bindto, "%s:%d", remote ? "0.0.0.0" : "127.0.0.1", (int) base + pcl_adr[u]);
lk->sock = sim_udp_open (bindto);
if (lk->sock == INVALID_SOCKET)
    return sim_messagef (SCPE_OPENERR, "PCL%d: UDP port %d can't be opened (TDM address %d in use?)\n",
                         (int) u, (int) base + pcl_adr[u], (int) pcl_adr[u]);
uptr->filename = (char *) calloc (CBUFSIZE, 1);
if (uptr->filename == NULL) {
    sim_close_sock (lk->sock);
    return SCPE_MEM;
    }
sprintf (uptr->filename, "%d", (int) base);
uptr->flags |= UNIT_ATT;
lk->attached = lk->polled = lk->traffic = sim_os_msec ();
pcl_tseq[u] = (int32) ((sim_os_msec () << 8) & 0x7FFFFFFF);     /* different in every run */
pcl_hello (u, PF_QUERY);
sim_activate_abs (uptr, 0);
return SCPE_OK;
}

static t_stat pcl_detach (UNIT *uptr)
{
int32 i, u = (int32) (uptr - pcl_unit);
LINK *lk = &pcl_link[u];

if ((u >= PCL_MAXU) || !(uptr->flags & UNIT_ATT))
    return SCPE_OK;
pcl_hello_all (u, PK_BYE, 0);
sim_close_sock (lk->sock);
lk->sock = INVALID_SOCKET;
for (i = 1; i < PCL_NADR; i++)
    lk->peer[i].seen = lk->peer[i].master = lk->peer[i].lastv = FALSE;
uptr->flags &= ~UNIT_ATT;
free (uptr->filename);
uptr->filename = NULL;
if (pcl_twt[u]) {                                       /* the answer will not come: */
    pcl_twt[u] = 0;                                     /* off line */
    pcl_tx_rsp (u, 0, RSPB_OFF, 0);
    }
pcl_kick (u);
return SCPE_OK;
}

/* SET and SHOW */

static t_stat pcl_set_lines (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 u, n;
t_stat r;

if (cptr == NULL)
    return SCPE_ARG;
n = (int32) get_uint (cptr, 10, PCL_MAXU, &r);
if ((r != SCPE_OK) || (n == 0))
    return SCPE_ARG;
for (u = n; u < PCL_MAXU; u++) {
    if (pcl_unit[u].flags & UNIT_ATT)
        return sim_messagef (SCPE_ALATT, "PCL%d is attached\n", (int) u);
    }
for (u = 0; u < PCL_MAXU; u++) {
    if (u < n)
        pcl_unit[u].flags &= ~UNIT_DIS;
    else
        pcl_unit[u].flags |= UNIT_DIS;
    }
pcl_dib.lnt = n * IOLN_PCL;
return pcl_reset (&pcl_dev);
}

static t_stat pcl_show_lines (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
fprintf (st, "lines=%d", (int) PCL_NLINES);
return SCPE_OK;
}

static t_stat pcl_show_vec (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
return show_vec (st, uptr, 2 * PCL_NLINES, desc);     /* two for each unit */
}

static t_stat pcl_set_addr (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 n;
t_stat r;

if (cptr == NULL)
    return SCPE_ARG;
if (uptr->flags & UNIT_ATT)
    return SCPE_ALATT;
n = (int32) get_uint (cptr, 10, PCL_NADR - 1, &r);
if ((r != SCPE_OK) || (n == 0))
    return sim_messagef (SCPE_ARG, "TDM bus address: 1 to 31 (decimal)\n");
pcl_adr[uptr - pcl_unit] = n;
return SCPE_OK;
}

static t_stat pcl_show_addr (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 a = pcl_adr[uptr - pcl_unit];

fprintf (st, "TDM address=%d", (int) a);
if (a > 7)
    fprintf (st, " (%o octal)", (int) a);
return SCPE_OK;
}

static t_stat pcl_set_master (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 u = (int32) (uptr - pcl_unit);
int32 old = pcl_tmmr[u];

if (cptr)
    return SCPE_ARG;
pcl_sw[u] = val;
if (val != SW_MASTER)                                   /* the switch clears the bits */
    pcl_tmmr[u] &= ~TMMR_MASTER;
if (val != SW_SEC)
    pcl_tmmr[u] &= ~TMMR_SEC;
if ((pcl_tmmr[u] ^ old) & TMMR_MASTER)
    pcl_hello (u, 0);
if (!(pcl_dev.flags & DEV_DIS)) {
    if ((val == SW_SEC) && !(pcl_unit[u].flags & UNIT_ATT))
        pcl_tmmr[u] |= TMMR_SEC;                        /* others not yet known */
    else if (sim_is_running || (pcl_unit[u].flags & UNIT_ATT) || (val == SW_MASTER))
        pcl_check_master (u);
    }
return SCPE_OK;
}

static t_stat pcl_show_master (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 u = (int32) (uptr - pcl_unit);
static const char *sw[] = { "neutral", "master", "secondary" };

fprintf (st, "master switch=%s", sw[pcl_sw[u]]);
if (pcl_tmmr[u] & TMMR_MASTER)
    fprintf (st, ", is TDM bus master");
else if (pcl_tmmr[u] & TMMR_SEC)
    fprintf (st, ", is secondary master");
return SCPE_OK;
}

static t_stat pcl_set_speed (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 n, u;
t_stat r;

if (cptr == NULL)
    return SCPE_ARG;
n = (int32) get_uint (cptr, 10, PCL_SPEEDMAX, &r);
if (r != SCPE_OK)
    return sim_messagef (SCPE_ARG, "TDM bus speed: 1 to %d KB/s (DEC: 1000, 800, 500 or 400), 0=not limited\n", PCL_SPEEDMAX);
pcl_spd = n;
for (u = 0; u < PCL_MAXU; u++) {
    pcl_link[u].res = 0;
    if (pcl_tmmr[u] & TMMR_MASTER)
        pcl_hello (u, 0);                               /* tell the others */
    }
return SCPE_OK;
}

static t_stat pcl_show_speed (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
if (pcl_spd)
    fprintf (st, "speed=%d KB/s", (int) pcl_spd);
else
    fprintf (st, "speed not limited");
return SCPE_OK;
}

static t_stat pcl_set_peer (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
char gbuf[CBUFSIZE];
int32 n, u = (int32) (uptr - pcl_unit);
struct sockaddr_in sa;
t_stat r;

if (cptr == NULL)
    return SCPE_ARG;
if (uptr->flags & UNIT_ATT)
    return SCPE_ALATT;
cptr = get_glyph (cptr, gbuf, ';');
n = (int32) get_uint (gbuf, 10, PCL_NADR - 1, &r);
if ((r != SCPE_OK) || (n == 0) || (*cptr == 0) || (strlen (cptr) >= CBUFSIZE))
    return sim_messagef (SCPE_ARG, "PEER=<TDM address 1-31>;<host>{:<port>}\n");
if (sim_udp_resolve (cptr, "5000", &sa))
    return sim_messagef (SCPE_ARG, "Can't resolve %s\n", cptr);
strcpy (pcl_link[u].peer[n].name, cptr);
return SCPE_OK;
}

static t_stat pcl_set_nopeer (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 i, n = 0, u = (int32) (uptr - pcl_unit);
t_stat r;

if (uptr->flags & UNIT_ATT)
    return SCPE_ALATT;
if (cptr && *cptr) {
    n = (int32) get_uint (cptr, 10, PCL_NADR - 1, &r);
    if ((r != SCPE_OK) || (n == 0))
        return SCPE_ARG;
    }
for (i = 1; i < PCL_NADR; i++) {
    if ((n == 0) || (n == i))
        pcl_link[u].peer[i].name[0] = '\0';
    }
return SCPE_OK;
}

static t_stat pcl_show_peer (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 i, k = 0, u = (int32) (uptr - pcl_unit);

for (i = 1; i < PCL_NADR; i++) {
    if (pcl_link[u].peer[i].name[0])
        fprintf (st, "%speer %d=%s", k++ ? ", " : "", (int) i, pcl_link[u].peer[i].name);
    }
if (k == 0)
    fprintf (st, "all peers on this host");
return SCPE_OK;
}

static t_stat pcl_show_bus (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 i, k = 0, u = (int32) (uptr - pcl_unit);
uint32 speed;
double us = pcl_slice_us (u, &speed);

fprintf (st, "PCL%d, TDM address %d%s\n", (int) u, (int) pcl_adr[u],
         (pcl_tmmr[u] & TMMR_MASTER) ? ", master" : (pcl_tmmr[u] & TMMR_SEC) ? ", secondary" : "");
for (i = 1; i < PCL_NADR; i++) {
    if (pcl_link[u].peer[i].seen) {
        fprintf (st, "  unit %d%s%s%s\n", (int) i, pcl_link[u].peer[i].name[0] ? " on " : "",
                 pcl_link[u].peer[i].name, pcl_link[u].peer[i].master ? ", master" : "");
        k++;
        }
    }
if (k == 0)
    fprintf (st, "  no other unit on the bus\n");
if (speed) {                                            /* (the master's setting) */
    fprintf (st, "  speed of the bus %d KB/s", (int) speed);
    if (us > 0.0)
        fprintf (st, ", this transmitter at most %d KB/s", (int) ((2000.0 / us) + 0.5));
    fprintf (st, "\n");
    }
return SCPE_OK;
}

static const char *pcl_description (DEVICE *dptr)
{
return "PCL11-B Parallel Communications Link";
}

static t_stat pcl_help_attach (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "The units of a TDM bus find each other by one common base port number.\n");
fprintf (st, "The unit with TDM address n uses UDP port base+n.  All units on one\n");
fprintf (st, "computer only need different TDM addresses and the same base port:\n\n");
fprintf (st, "   first simulator:           second simulator:\n");
fprintf (st, "   SET PCL ENABLE             SET PCL ENABLE\n");
fprintf (st, "   SET PCL0 ADDRESS=1         SET PCL0 ADDRESS=2\n");
fprintf (st, "   SET PCL0 MASTER            SET PCL0 SECONDARY\n");
fprintf (st, "   ATTACH PCL0 5000           ATTACH PCL0 5000\n\n");
fprintf (st, "The first unit uses port 5001 and the second 5002.  Ports are opened for\n");
fprintf (st, "this computer only, unless a peer is defined.\n\n");
fprintf (st, "For a unit on another computer, before ATTACH, on both sides:\n\n");
fprintf (st, "   SET PCL0 PEER=2;hostb      (TDM address 2 is on hostb, port base+2)\n");
fprintf (st, "   SET PCL0 PEER=2;hostb:6002 (the same with another port)\n\n");
fprintf (st, "The ports are then open to the network.  Datagrams are only accepted from\n");
fprintf (st, "the address and port of the peers, but are neither encrypted nor signed:\n");
fprintf (st, "use this in a trusted network only.\n\n");
fprintf (st, "To send to its own receiver a unit need not be attached.\n");
return SCPE_OK;
}

static t_stat pcl_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "PCL11-B Parallel Communications Link (PCL)\n\n");
fprintf (st, "The PCL11-B connects up to 16 PDP-11 or VAX computers in a local network\n");
fprintf (st, "by a parallel time division multiplexed bus, the TDM bus.  Each unit has a\n");
fprintf (st, "transmitter and a receiver, which work at the same time, both with NPR\n");
fprintf (st, "transfers and 64 word silos.  One unit on the bus must be the TDM bus\n");
fprintf (st, "master, which generates the bus timing; a second one can be the secondary,\n");
fprintf (st, "which takes over when the master disappears.\n\n");
fprintf (st, "A simulator can have up to 4 units:\n\n");
fprintf (st, "   SET PCL LINES=n            number of units, 1 to 4\n\n");
fprintf (st, "The addresses are DEC's, 764200, 764240, 764300 and 764340.  The vectors\n");
fprintf (st, "are floating, two for each unit (transmitter, receiver).  Software that\n");
fprintf (st, "expects the vectors of the option description, 170 and 174, needs\n\n");
#if defined (VM_PDP11)
fprintf (st, "   SET PCL VECTOR=170\n\n");
#else
fprintf (st, "   SET PCL VECTOR=78          (hexadecimal; 170 octal)\n\n");
#endif
fprintf (st, "Settings of a unit:\n\n");
fprintf (st, "   SET PCLn ADDRESS=a         TDM bus address, 1 to 31 (decimal; 1 to 37\n");
fprintf (st, "                              octal in DEC's manuals), for transmitter\n");
fprintf (st, "                              and receiver\n");
fprintf (st, "   SET PCLn MASTER            the unit's switch: TDM bus master, unless\n");
fprintf (st, "                              there is another one\n");
fprintf (st, "   SET PCLn SECONDARY         switch: secondary master\n");
fprintf (st, "   SET PCLn NEUTRAL           switch neutral (default): software sets\n");
fprintf (st, "                              the master, or another unit is it\n");
fprintf (st, "   SHOW PCLn BUS              units seen on the bus, the master and speed\n\n");
fprintf (st, "Without a master every transmission ends with the error MASTER DOWN.\n\n");
fprintf (st, "The speed is not limited, unless it is set:\n\n");
fprintf (st, "   SET PCL SPEED=n            KB/s (1000 bytes) of the whole bus, 1 to 65535;\n");
fprintf (st, "                              0 = not limited (default)\n\n");
fprintf (st, "The bus runs at the speed set in the master's simulator, so set the same in\n");
fprintf (st, "the secondary's.  DEC's values depend on the length of the bus:\n\n");
fprintf (st, "   up to 50 feet  1000        up to 240 feet  500\n");
fprintf (st, "   up to 100 feet  800        up to 300 feet  400\n\n");
fprintf (st, "All addresses from the highest one in use down to 1 get the same share, also\n");
fprintf (st, "unused ones, and a transmitter gets at most half of the bus: at 1000 KB/s\n");
fprintf (st, "500 KB/s with 2 units, 125 KB/s with 8.  So use the addresses 1, 2, 3 ...\n");
fprintf (st, "without gaps.  Software can give other shares with the address silo.\n\n");
pcl_help_attach (st, dptr, uptr, flag, cptr);
fprint_set_help (st, dptr);
fprint_show_help (st, dptr);
fprint_reg_help (st, dptr);
return SCPE_OK;
}
