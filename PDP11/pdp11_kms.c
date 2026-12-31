/* open-simh-extended/PDP11/pdp11_kms.c  v5

   pdp11_kms.c: KMS11 synchronous communications processor simulator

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

   kms          KMS11 synchronous communications processor (Unibus)

   31-Dec-26    Ulli    DMS11-DA: a status that arrives between the selection of the
                        receiver status register and its reading is not cleared by
                        this reading.  DEC's HDLC firmware (KMS11-HDLC V2.0) missed
                        the end of a frame now and then, and lost the next one
   31-Dec-26    Ulli    USYNR/T: when TEOM or TSOM goes off just before the end of
                        a flag, one more flag is sent instead of an underrun; DEC's
                        X.25 firmware (KMS11-X.25 V2.0) lost a frame now and then.
                        An attached line has a modem that is switched on: clock,
                        data set ready and clear to send also before the other side
                        is connected, only the carrier needs it
   30-Dec-26    Ulli    DMS11-DA by its option description YM-C061C-00: maintenance
                        select (register 14), sync/flag received, underrun in
                        register 16; USYNR/T by the COM 5025 data sheet: TBMT,
                        extended address and control fields
   30-Dec-26    Ulli    Works with DEC's KMS11-HDLC V2.0 for VMS: M8206 control memory
                        written without CRAM WRITE, TBMT off while a control bit
                        waits, closing flag also if TEOM is off by then, debug options POLL and BIT
   30-Dec-26    Ulli    Initial implementation

   The KMS11 is a microprocessor on the Unibus with a synchronous line unit.
   Its protocol is in the microcode, which the host loads into the control
   memory.  This simulator therefore executes the microcode; it contains none
   and knows nothing about protocols.

   Models (SET KMS MODEL=):

     KMS11-P    KMC11-B (M8206) + M8203 line unit, one line
     KMS11-B    KMC11-B (M8206) + DMS11-DA (M8711-YA, M8704) line unit, eight
                lines, + DM11-BA (M8640) modem control: KMS11-BD, KMS11-BE
     KMC11-A    KMC11-A (M8200) alone, 1K of control and of data memory
     KMC11-B    KMC11-B (M8206) alone, 4K of each

   Sources

     KMC11 Programmer's Manual (AA-5244B-TC): registers, microinstructions
     M8206 (KMC11-B) print set (MP01118): block diagram, register map, notes
     KMS11-P Technical Manual (EK-KMS1P-TM): M8206 and M8203 registers
     M8203 Line Unit Technical Manual (EK-M8203-TM-002)
     DPV11 Technical Manual (EK-DPV11-TM-002): the USYNR/T chip
     KMS11-BD/BE Installation Manual (EK-KBEVX-IN-001): addresses, vectors
     DMS11-D Synchronous Line Unit Option Description (YM-C061C-00), with the
        data sheet of the COM 5025, which is the USYNR/T chip
     DM11-BB Modem Control Option Manual (DEC-11-HDMBA-A-D)

   DEC's firmware for VMS (KMS11-HDLC V2.0, KMS11-X.25 V2.0) runs with the simulated KMS11-B.

   Unibus registers of each KMS11 (020 bytes)

     +00 to +06  SEL0-SEL6 of the KMC11; the high byte of SEL0 is the
                 maintenance register, all others belong to the microcode
     +10, +12    CSR and line status register of the DM11-BA (KMS11-B only)

   Vectors: KMC11 at V and V+4, DM11-BA at V+10 (octal).

   Time

   The microprocessor executes one instruction in 180 ns.  The simulator runs
   as many as fit the time that passes for the host's CPU, or a number for each
   instruction of the CPU (SET KMS UCODE).  The bit clock of the lines is
   derived from the microinstructions, so that the microcode sees the same
   relation between its own speed and the line speed as on the real board,
   however fast the simulator is.

   Lines

   Between simulators a line carries what the DUP11 and DPV11 simulators send:
   with bit oriented protocols each frame is a packet (its bytes and the frame
   check sequence, without flags and inserted zeros); with byte oriented ones
   the bytes with some sync characters before each message.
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

#define KMS_MAXC        4                               /* KMS11s */
#define KMS_NLN         8                               /* lines of each */
#define KMS_LINES       (KMS_MAXC * KMS_NLN)            /* line units */
#define KMS_UCTL        KMS_LINES                       /* units that run the microcode */
#define KMS_UPOLL       (KMS_UCTL + KMS_MAXC)           /* network poll unit */
#define KMS_NUNIT       (KMS_UPOLL + 1)
#define IOLN_KMS        020
#define KMS_NVEC        3                               /* vectors of each */
#define KMS_VSTEP       020                             /* the next one's begin on a multiple of 10 */

#define KMS_CRAM        4096
#define KMS_DMEM        4096
#define KMS_SILO        64
#define KMS_FRAME       16384                           /* longest frame on the wire */
#define KMS_NSYNC       8                               /* sync characters sent before data */

/* Models */

#define MOD_P           0
#define MOD_B           1
#define MOD_KA          2
#define MOD_KB          3
static const char *kms_models[] = { "KMS11-P", "KMS11-B", "KMC11-A", "KMC11-B" };

/* BSEL1: maintenance register */

#define M_RUN           0200
#define M_MCLR          0100
#define M_CWR           0040                            /* write control memory */
#define M_STEPLU        0020
#define M_LULOOP        0010
#define M_ROMO          0004
#define M_ROMI          0002
#define M_STEP          0001

/* NPR control register (IBUS*, OBUS* 10) */

#define NPR_RQ          0001
#define NPR_NLX         0002
#define NPR_IBA         0014
#define NPR_OUT         0020
#define NPR_MAR8        0040
#define NPR_MARO        0100                            /* memory overflow */
#define NPR_BYTE        0200
#define NPR_RW          (NPR_NLX | NPR_IBA | NPR_OUT | NPR_BYTE)

/* Miscellaneous register (IBUS*, OBUS* 11) */

#define MSC_NXM         0001
#define MSC_ACLO        0002
#define MSC_OBA         0014
#define MSC_PCLK        0020
#define MSC_LATCH       0040
#define MSC_XX4         0100
#define MSC_BRQ         0200
#define MSC_RW          (MSC_NXM | MSC_OBA | MSC_LATCH | MSC_XX4)

/* USYNR/T: transmitter status and control, receiver status, mode */

#define TX_TSOM         0001
#define TX_TEOM         0002
#define TX_TABT         0004
#define TX_TGA          0010
#define TX_CTL          0017
#define TX_TERR         0200
#define RX_RSOM         0001
#define RX_REOM         0002
#define RX_RABT         0004
#define RX_ROR          0010
#define RX_V_ABC        4                               /* bits in the last character */
#define RX_ERR          0200
#define MD_CRC          0007
#define MD_IDLE         0010
#define MD_SECA         0020
#define MD_STRIP        0040
#define MD_CCP          0100                            /* byte (character) oriented */
#define MD_APA          0200
#define LN_EXCON        0010                            /* register 7: 2 control characters */
#define LN_EXADD        0020                            /* address goes on until bit 0 is set */
#define CRC_CCITT1      0                               /* CRC-CCITT, preset to ones */
#define CRC_CCITT0      1                               /* same, preset to zeros */
#define CRC_16          3
#define CRC_NONE        7

/* M8203 registers */

#define R11_UNDR        0001
#define R11_ORDY        0020
#define R11_OACT        0100
#define R11_OCLR        0200
#define R12_BCC         0001
#define R12_EBLK        0002
#define R12_RABT        0004
#define R12_OVRR        0010
#define R12_IRDY        0020
#define R12_LULP        0040
#define R12_IACT        0100
#define R12_ICLR        0200
#define R13_CAR         0001
#define R13_STBY        0002
#define R13_CTS         0004
#define R13_MRDY        0010
#define R13_HDX         0020
#define R13_RTS         0040
#define R13_DTR         0100
#define R13_RING        0200
#define R14_AX          0003
#define R14_ENAX        0004
#define R14_WAX         0010
#define R14_RDAX        0020
#define R14_DISSI       0040
#define R14_TXENA       0100
#define R14_RDY         0200
#define R17_CCP         0001                            /* read and write */
#define R17_ECS         0002                            /* read */
#define R17_TEST        0004
#define R17_ICIR        0010
#define R17_OCOR        0020
#define R17_SI          0040
#define R17_IERR        0002                            /* write: puts ones in the loop */
#define R17_APA         0004
#define R17_STRIP       0010
#define R17_SECA        0020
#define R17_IDLE        0040
#define R17_V_CRC       6

/* DMS11-DA registers */

#define D12_RESET       0001
#define D12_WRITE       0020
#define D13_RDA         0001
#define D13_RSA         0002
#define D13_RAC         0004
#define D13_SF          0010
#define D13_TBMT        0020
#define D13_TAC         0100
#define D13_TSA         0200
#define D14_RENA        0001
#define D14_TENA        0020

/* Clocks of a line */

#define CLK_MODEM       0
#define CLK_INT         1
#define CLK_STEP        2
#define DA_RCRATE       56000                           /* its RC oscillator, 40 to 60 kHz */

/* DM11-BA */

#define DM_LINE         0000007
#define DM_BUSY         0000020
#define DM_SCAN         0000040
#define DM_IE           0000100
#define DM_DONE         0000200
#define DM_STEP         0000400
#define DM_MM           0001000
#define DM_CLRM         0002000
#define DM_CLRS         0004000
#define DM_DSR          0010000
#define DM_CTS          0020000
#define DM_CAR          0040000
#define DM_RING         0100000
#define DM_FLAGS        0170000
#define DM_RW           0001157
#define LS_LE           0001
#define LS_DTR          0002
#define LS_RTS          0004
#define LS_NS           0010
#define LS_DSR          0020
#define LS_CTS          0040
#define LS_CAR          0100
#define LS_RING         0200
#define LS_RW           (LS_LE | LS_DTR | LS_RTS | LS_NS)
#define LS_IN           (LS_DSR | LS_CTS | LS_CAR | LS_RING)

/* Sending states of the USYNR/T */

#define TS_IDLE         0                               /* not active: marks */
#define TS_SYNC         1                               /* flag, go ahead, sync character */
#define TS_DATA         2
#define TS_CRC          3
#define TS_SPACE        4                               /* 16 zeros */
#define TS_ABORT        5
#define TS_MARK         6                               /* active, marks */

typedef struct {                                        /* USYNR/T */
    uint8       tdb, tctl, sync, mode, len;             /* registers 2, 3, 4, 5, 7 */
    uint8       rdb, rsr;                               /* registers 0, 1 */
    uint8       rda, rsa, ract, tbmt, tact;             /* signals */
    uint8       rnew;                                   /* status came since the register was selected */
    uint8       sfr;                                    /* sync or flag received: clocks left */
    uint8       tena, rena;                             /* enables */
    uint8       tso;                                    /* serial output */
    /* transmitter */
    uint32      tstate;                                 /* what is on the line */
    uint32      tleft;                                  /* its bits left */
    uint32      tsr;                                    /* shift register */
    uint32      tones;                                  /* consecutive ones */
    uint32      tcrc;
    uint32      tparity;
    uint32      tchars;                                 /* characters since the flag */
    uint32      tused;                                  /* register 2 was sent */
    uint32      tlast;                                  /* TEOM came with this character */
    uint32      tended;                                 /* message over, CRC sent */
    uint32      tgap;                                   /* flag sent for TSOM or TEOM */
    uint32      tstf;                                   /* this bit was an inserted zero */
    /* receiver */
    uint32      ron;                                    /* synchronized */
    uint32      rsync;                                  /* last bits, for flag and abort */
    uint32      ras;                                    /* those of them that were inserted zeros */
    uint32      ra, racnt;                              /* the last bits: maybe a flag */
    uint32      rb, rbcnt;                              /* the last 16 bits: maybe the CRC */
    uint32      rc, rccnt;                              /* the character */
    uint32      rcrc;
    uint32      rl;                                     /* its length, fixed when it begins */
    uint32      rchars;                                 /* characters of this message */
    uint32      rhdr;                                   /* 0 address, 1 and 2 control, 3 data */
    uint32      rlast, rlcnt;                           /* byte protocols: two characters wait */
    } USYNRT;

typedef struct {                                        /* one line */
    USYNRT      u;
    int32       clock;                                  /* CLK_ */
    uint8       ms;                                     /* DMS11: maintenance select, reg. 14 bits 7-5 */
    uint8       ck;                                     /* DMS11: level of the single step clock */
    uint8       dtr, rts;                               /* modem signals */
    int32       acc;                                    /* bit clock */
    /* wire, transmitter */
    uint32      wtsh;                                   /* bits of the current byte */
    int32       wtbit;
    int32       wtn;                                    /* bytes in the buffer */
    int32       wtsyn;                                  /* sync characters in sequence */
    uint8       wtsnd;                                  /* the buffer waits for the network */
    /* wire, receiver */
    int32       wrst;                                   /* state */
    int32       wrp, wrn;                               /* frame: position, length */
    uint32      wrsh;                                   /* bits of the current byte */
    int32       wrbit;                                  /* bits left */
    int32       wrones;                                 /* consecutive ones */
    uint32      wrtim;                                  /* poll when the data stopped */
    uint8       wtb[KMS_FRAME];
    uint8       wrb[KMS_FRAME];
    } LINE;

typedef struct {                                        /* one KMS11 */
    /* microprocessor */
    uint16      cram[KMS_CRAM];
    uint8       dmem[KMS_DMEM];
    uint8       sp[16];
    uint8       csr[8];                                 /* multiport RAM */
    uint8       npd[8];
    uint8       hw1;                                    /* BSEL1 as the hardware has it */
    uint16      pc, mar;
    uint16      mpc, mmar;                              /* PC, C, Z and MAR held by ROM I */
    uint16      mad, mir;                               /* maintenance address and instruction */
    uint8       pcr, brg, c, z;
    uint8       npr, misc;
    int32       nprw;                                   /* instructions until NPR RQ goes */
    uint8       pclk;                                   /* timer is running */
    double      pclkt;                                  /* its start, CPU instructions */
    uint32      pclku;                                  /* its start, microinstructions */
    uint32      uins;                                   /* microinstruction times */
    uint8       dmirq;                                  /* DM11-BA interrupt request */
    /* M8203 */
    uint8       r11, r12, r13, r14, r17;                /* as written */
    uint8       r15w, r16w, r15r, r16r;                 /* extended registers' data */
    uint8       ax3;                                    /* AX3-15 */
    uint8       ardy;                                   /* extended register operation done */
    uint8       tdly;                                   /* serial output, next bit */
    uint8       rtsd;                                   /* RTS goes off after so many bits */
    uint8       undr, ovrr;
    uint8       oclr, iclr;                             /* clear in progress */
    int32       clrw;
    uint16      tsil[KMS_SILO], rsil[KMS_SILO];
    int32       tsp, tsn, rsp, rsn;
    /* DMS11-DA */
    uint8       dline, dsel;                            /* registers 11, 12 */
    /* DM11-BA */
    uint16      dmcsr;
    uint8       dmls[KMS_NLN];                          /* outputs and line enable */
    uint8       dmst[KMS_NLN];                          /* inputs at the last scan */
    /* scheduling */
    int32       busy;                                   /* runs until it slows down */
    LINE        ln[KMS_NLN];
    } KMS;

static KMS kms_ctl[KMS_MAXC];
static int32 kms_model = MOD_P;
static int32 kms_num = 1;                               /* number of KMS11s */
static int32 kms_ucode = 0;                             /* microinstructions per CPU instruction, */
                                                        /* 0: as many as fit the time */
static double kms_part[KMS_MAXC];                       /* part of an instruction left */
static int32 kms_timer = 0;                             /* program timer: 0 115 ms, 1 75 us */
static int32 kms_speed[KMS_LINES];                      /* bits/s */
static uint8 kms_plug[KMS_LINES];                       /* loopback connector */
static int32 kms_sw39 = 0, kms_sw121 = 0, kms_sw134 = 0; /* M8203 switch packs */
static uint32 kms_polls = 0;                            /* network polls */
static TMLN kms_ldsc[KMS_LINES];
static TMXR kms_desc = { KMS_LINES, 0, 0, kms_ldsc };

#define KMS_RUNUS       10                              /* microseconds between runs at real speed */
#define KMS_CPUWAIT     20                              /* CPU instructions between runs */
#define KMS_UIPS        5555556                         /* microinstructions per second (180 ns) */
#define KMS_BATCH       8                               /* microinstructions between looks at the lines */
#define KMS_LAZY        20000                           /* runs without activity until it slows down */
#define KMS_DEFSPD      56000

#define DBG_REG         0x0001
#define DBG_INT         0x0002
#define DBG_NPR         0x0004
#define DBG_UCO         0x0008
#define DBG_LU          0x0010
#define DBG_FRM         0x0020
#define DBG_MDM         0x0040
#define DBG_POLL        0x0080
#define DBG_BIT         0x0100

static t_stat kms_rd (int32 *data, int32 PA, int32 access);
static t_stat kms_wr (int32 data, int32 PA, int32 access);
static int32 kms_inta (void);
static t_stat kms_svc (UNIT *uptr);
static t_stat kms_poll_svc (UNIT *uptr);
static t_stat kms_reset (DEVICE *dptr);
static t_stat kms_attach (UNIT *uptr, CONST char *cptr);
static t_stat kms_detach (UNIT *uptr);
static t_stat kms_set_num (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat kms_show_num (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat kms_set_model (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat kms_show_model (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat kms_set_ucode (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat kms_show_ucode (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat kms_set_timer (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat kms_show_timer (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat kms_set_speed (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat kms_show_speed (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat kms_set_plug (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat kms_show_plug (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat kms_show_vec (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat kms_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
static t_stat kms_help_attach (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
static const char *kms_description (DEVICE *dptr);

extern int32 tmxr_poll;

/* The PDP-11 simulator has no BR5 bit left: the KMS11 shares one with the
   PCL11-B, both with the acknowledge routine kms_pcl_inta. */

t_bool kms_ipend = FALSE;                               /* interrupt pending */
#if defined (VM_VAX)
#define KMS_IACK        &kms_inta
#define KMS_CLR_INT     CLR_INT (KMS)
#else
extern t_bool pcl_ipend (void);
extern int32 pcl_shared_inta (void);
int32 kms_pcl_inta (void);
#define KMS_IACK        &kms_pcl_inta
#define KMS_CLR_INT     if (!pcl_ipend ()) CLR_INT (KMS)
#endif

static DIB kms_dib = {
    IOBA_AUTO, IOLN_KMS, &kms_rd, &kms_wr,
    1, IVCL (KMS), VEC_AUTO, { KMS_IACK }, IOLN_KMS
    };

static UNIT kms_unit[KMS_NUNIT];                        /* set up by the first reset */

static REG kms_reg[] = {
    { STRDATAD (PC,   kms_ctl[0].pc,   8, 12, 0, KMS_MAXC, sizeof (KMS), 0, "microprogram counter") },
    { STRDATAD (PCR,  kms_ctl[0].pcr,  8,  4, 0, KMS_MAXC, sizeof (KMS), 0, "program counter register (field and page)") },
    { STRDATAD (MAR,  kms_ctl[0].mar,  8, 13, 0, KMS_MAXC, sizeof (KMS), 0, "memory address register") },
    { STRDATAD (BRG,  kms_ctl[0].brg,  8,  8, 0, KMS_MAXC, sizeof (KMS), 0, "branch register") },
    { STRDATAD (C,    kms_ctl[0].c,    2,  1, 0, KMS_MAXC, sizeof (KMS), 0, "carry") },
    { STRDATAD (Z,    kms_ctl[0].z,    2,  1, 0, KMS_MAXC, sizeof (KMS), 0, "result was all ones") },
    { STRDATAD (MAINT, kms_ctl[0].hw1, 8,  8, 0, KMS_MAXC, sizeof (KMS), 0, "maintenance register (hardware)") },
    { STRDATAD (NPR,  kms_ctl[0].npr,  8,  8, 0, KMS_MAXC, sizeof (KMS), 0, "NPR control register") },
    { STRDATAD (MISC, kms_ctl[0].misc, 8,  8, 0, KMS_MAXC, sizeof (KMS), 0, "miscellaneous register") },
    { STRDATAD (DMIRQ, kms_ctl[0].dmirq, 2, 1, 0, KMS_MAXC, sizeof (KMS), 0, "DM11-BA interrupt request") },
    { BRDATAD  (SEL,  kms_ctl[0].csr,  8,  8, 8, "BSEL0-BSEL7 of the first KMS11") },
    { BRDATAD  (NPD,  kms_ctl[0].npd,  8,  8, 8, "NPR data and address of the first KMS11") },
    { BRDATAD  (SP,   kms_ctl[0].sp,   8,  8, 16, "scratch pad of the first KMS11") },
    { BRDATAD  (DMEM, kms_ctl[0].dmem, 8,  8, KMS_DMEM, "data memory of the first KMS11") },
    { BRDATAD  (CRAM, kms_ctl[0].cram, 8, 16, KMS_CRAM, "control memory of the first KMS11") },
    { FLDATAD  (INT,  kms_ipend, 0, "interrupt pending") },
    { SAVEDATA (STATE, kms_ctl) },
    { DRDATA   (MODEL, kms_model, 8), REG_HRO },
    { DRDATA   (NUM,  kms_num, 8), REG_HRO },
    { DRDATA   (UCODE, kms_ucode, 8), REG_HRO },
    { DRDATA   (TIMER, kms_timer, 8), REG_HRO },
    { BRDATA   (SPEED, kms_speed, 10, 32, KMS_LINES), REG_HRO },
    { BRDATA   (PLUG, kms_plug, 10, 8, KMS_LINES), REG_HRO },
    { ORDATA   (SW39, kms_sw39, 8), REG_HIDDEN },
    { ORDATA   (SW121, kms_sw121, 8), REG_HIDDEN },
    { ORDATA   (SW134, kms_sw134, 8), REG_HIDDEN },
    { GRDATA   (DEVADDR, kms_dib.ba, DEV_RDX, 32, 0), REG_HRO },
    { GRDATA   (DEVVEC, kms_dib.vec, DEV_RDX, 16, 0), REG_HRO },
    { GRDATA   (DEVLNT, kms_dib.lnt, DEV_RDX, 16, 0), REG_HRO },
    { NULL }
    };

static MTAB kms_mod[] = {
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "MODEL", "MODEL={KMS11-P|KMS11-B|KMC11-A|KMC11-B}",
        &kms_set_model, &kms_show_model, NULL, "Model" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "DEVICES", "DEVICES=n",
        &kms_set_num, &kms_show_num, NULL, "Number of KMS11s (1-4)" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "UCODE", "UCODE={REAL|n}",
        &kms_set_ucode, &kms_show_ucode, NULL, "Real speed, or microinstructions per CPU instruction (1-20)" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "TIMER", "TIMER={115MS|75US}",
        &kms_set_timer, &kms_show_timer, NULL, "Program timer (switch E82-8)" },
    { MTAB_XTD|MTAB_VUN|MTAB_VALR|MTAB_NC, 0, "SPEED", "SPEED=n",
        &kms_set_speed, &kms_show_speed, NULL, "Line speed, bits per second" },
    { MTAB_XTD|MTAB_VUN, 1, "CONNECTOR", "LOOPBACK",
        &kms_set_plug, &kms_show_plug, NULL, "Loopback test connector on the line" },
    { MTAB_XTD|MTAB_VUN, 0, NULL, "NOLOOPBACK",
        &kms_set_plug, NULL, NULL, "No test connector" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, IOLN_KMS, "CSR", "CSR",
        &set_addr, &show_addr, NULL, "Unibus address" },
    { MTAB_XTD|MTAB_VDV, 1, NULL, "AUTOCONFIGURE",
        &set_addr_flt, NULL, NULL, "Enable autoconfiguration of address & vector" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "VECTOR", "VECTOR",
        &set_vec, &kms_show_vec, NULL, "Interrupt vector" },
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 1, "CONNECTIONS", NULL,
        NULL, &tmxr_show_cstat, (void *) &kms_desc, "Display current connections" },
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "STATISTICS", NULL,
        NULL, &tmxr_show_cstat, (void *) &kms_desc, "Display line statistics" },
    { 0 }
    };

static DEBTAB kms_deb[] = {
    { "REG",    DBG_REG, "Unibus register access" },
    { "INT",    DBG_INT, "Interrupts" },
    { "NPR",    DBG_NPR, "Transfers from and to memory" },
    { "UCODE",  DBG_UCO, "Microinstructions" },
    { "LU",     DBG_LU,  "Line unit registers" },
    { "POLL",   DBG_POLL, "Line unit: selections and status (very many)" },
    { "BIT",    DBG_BIT, "Every bit received" },
    { "FRAME",  DBG_FRM, "Frames and messages on the lines" },
    { "DM11",   DBG_MDM, "Modem control" },
    { NULL }
    };

DEVICE kms_dev = {
    "KMS", kms_unit, kms_reg, kms_mod,
    KMS_NUNIT, 10, 31, 1, DEV_RDX, 8,
    NULL, NULL, &kms_reset,
    NULL, &kms_attach, &kms_detach,
    &kms_dib, DEV_DISABLE | DEV_DIS | DEV_UBUS | DEV_DEBUG | DEV_MUX, 0,
    kms_deb, NULL, NULL, &kms_help, &kms_help_attach, (void *) &kms_desc,
    &kms_description
    };

#define KNUM(k)         ((int32) ((k) - kms_ctl))
#define NLINES          ((kms_model == MOD_B) ? KMS_NLN : ((kms_model == MOD_P) ? 1 : 0))
#define LNUM(k,l)       ((kms_model == MOD_P) ? KNUM (k) : ((KNUM (k) * KMS_NLN) + (l)))
#define CMASK           ((kms_model == MOD_KA) ? 01777 : 07777)

static void kms_wake (KMS *k);
static void kms_irq (void);

/* USYNR/T

   The universal synchronous receiver/transmitter that both line units use,
   bit by bit: bit oriented protocols (flags, aborts, go-aheads, inserted
   zeros, station addresses, characters of 1 to 8 bits) and byte oriented ones
   (sync characters, CRC or parity). */

#define BOP(u)          (((u)->mode & MD_CCP) == 0)
#define ERRSEL(u)       ((u)->mode & MD_CRC)
#define ISCRC(s)        ((s) < 4)
#define ISVRC(s)        (((s) == 4) || ((s) == 5))      /* odd, even */
#define VRCBIT(u,n)     ((ISVRC (ERRSEL (u)) && ((n) < 8)) ? 1u : 0u)   /* parity makes 8 bits at most */
#define TLEN(u)         (((u)->len >> 5) ? (uint32) ((u)->len >> 5) : 8u)
#define RLEN(u)         (((u)->len & 7) ? (uint32) ((u)->len & 7) : 8u)
#define RXDELAY(u)      (ISCRC (ERRSEL (u)) ? 10u : 11u)    /* bits from the line to the character */
#define SFR_CLKS        9                               /* sync/flag received stays on */
#define SDLC_OK         016417                          /* CRC after a good frame */

static uint32 u_crc (uint32 crc, uint32 bit, uint32 sel)
{
uint32 fb = ((crc >> 15) ^ bit) & 1;

crc = (crc << 1) & 0177777;
return fb ? crc ^ ((sel == CRC_16) ? 0x8005 : 0x1021) : crc;
}

static uint32 u_crcinit (USYNRT *u)
{
return (ERRSEL (u) == CRC_CCITT1) ? 0177777 : 0;
}

static void u_empty (USYNRT *u)                         /* register 2 is free */
{
if (u->tbmt)
    return;
u->tused = 1;
if (!u->tena && (u->tstate != TS_IDLE))
    return;                                             /* disabled: when all is sent */
u->tbmt = 1;
}

static void u_txsync (USYNRT *u)                        /* flag, go-ahead or sync */
{
u->tstate = TS_SYNC;
u->tchars = u->tparity = 0;
u->tcrc = u_crcinit (u);
if (BOP (u)) {
    u->tsr = (u->tctl & TX_TGA) ? 0376 : 0176;
    u->tleft = 8;
    }
else {
    u->tsr = (u->mode & MD_IDLE) ? u->tdb : u->sync;
    u->tleft = TLEN (u) + VRCBIT (u, TLEN (u));
    }
}

static void u_txnext (USYNRT *u)                        /* next character to send */
{
t_bool bop = BOP (u);
uint32 sel = ERRSEL (u);
t_bool fresh = !u->tbmt && !u->tused;
uint32 was = u->tstate;

if (was == TS_IDLE) {
    if (!u->tena || !(u->tctl & (TX_TSOM | (bop ? TX_TABT : 0))))
        return;
    u->tact = 1;
    u->tended = 0;
    if ((u->tctl & TX_TSOM) && (u->tctl & TX_TEOM)) {
        u->tstate = TS_SPACE;
        u->tleft = 16;
        u_empty (u);
        return;
        }
    }
if (u->tlast) {                                         /* TEOM came with the character */
    u->tlast = 0;                                       /* just sent */
    u->tended = 1;
    if (ISCRC (sel)) {
        u->tstate = TS_CRC;
        u->tleft = 16;
        return;
        }
    }
if (u->tctl & TX_TSOM) {
    u->tctl &= ~TX_TERR;
    if (u->tena || fresh) {
        u->tended = 0;
        u_txsync (u);
        u->tgap = 1;
        u_empty (u);
        return;
        }
    }
else if (bop && (u->tctl & TX_TABT) && (u->tena || fresh)) {
    if (u->mode & MD_IDLE)
        u_txsync (u);
    else {
        u->tstate = TS_ABORT;
        u->tleft = 8;
        }
    u->tended = 1;
    u_empty (u);
    return;
    }
else if ((u->tctl & TX_TEOM) && !(fresh && !u->tended)) {
    if (!u->tended) {
        u->tended = 1;
        if (ISCRC (sel)) {
            u->tstate = TS_CRC;
            u->tleft = 16;
            u_empty (u);
            return;
            }
        }
    if (u->tena || (bop && ((was == TS_CRC) || (was == TS_DATA)))) {
        if (bop || !(u->mode & MD_IDLE)) {              /* flags or syncs, or marks */
            u_txsync (u);
            u->tgap = 1;
            }
        else {
            u->tstate = TS_MARK;
            u->tleft = TLEN (u);
            }
        u_empty (u);
        return;
        }
    }
else if (bop && (was == TS_CRC)) {                      /* closing flag, also if TEOM is off by now */
    u_txsync (u);
    if (!fresh)
        u_empty (u);
    return;
    }
else if (fresh) {                                       /* data; with TEOM the last ones */
    if (u->tended) {
        u->tended = 0;
        u->tchars = 0;
        u->tcrc = u_crcinit (u);
        }
    u->tgap = 0;
    u->tstate = TS_DATA;
    u->tlast = (u->tctl & TX_TEOM) != 0;
    u->tsr = u->tdb;
    u->tparity = 0;
    u->tleft = (bop && (u->tchars < 2)) ? 8 : TLEN (u) + (bop ? 0 : VRCBIT (u, TLEN (u)));
    u->tchars++;
    u_empty (u);
    return;
    }
else if (bop && u->tena && u->tgap) {                   /* TSOM or TEOM just went off: there */
    u->tgap = 0;                                        /* is one character time for the data */
    u_txsync (u);
    u_empty (u);
    return;
    }
else if (u->tena) {                                     /* nothing to send: underrun */
    if (was == TS_DATA)
        u->tctl |= TX_TERR;
    u->tended = 1;
    if (bop ? (u->mode & MD_IDLE) : !(u->mode & MD_IDLE))
        u_txsync (u);
    else {
        u->tstate = bop ? TS_ABORT : TS_MARK;
        u->tleft = bop ? 8 : TLEN (u);
        }
    u_empty (u);
    return;
    }
u->tstate = TS_IDLE;
u->tended = u->tlast = u->tgap = 0;
u->tact = 0;
u_empty (u);
}

static uint32 u_txbit (USYNRT *u)                       /* transmit clock */
{
t_bool bop = BOP (u);
uint32 sel = ERRSEL (u);
uint32 bit;

u->tstf = 0;
if (bop && (u->tones == 5) && ((u->tstate == TS_DATA) || (u->tstate == TS_CRC))) {
    u->tones = 0;                                       /* inserted zero */
    u->tstf = 1;
    return 0;
    }
if (u->tleft == 0)
    u_txnext (u);
switch (u->tstate) {
    default:
    case TS_IDLE:
        u->tones = 0;
        return 1;
    case TS_MARK:
    case TS_ABORT:
        u->tleft--;
        u->tones = 0;
        return 1;
    case TS_SPACE:
        u->tleft--;
        u->tones = 0;
        return 0;
    case TS_SYNC:
    case TS_DATA:
        if (!bop && VRCBIT (u, TLEN (u)) && (u->tleft == 1))
            bit = (u->tparity ^ ((sel == 4) ? 1 : 0)) & 1;
        else {
            bit = u->tsr & 1;
            u->tsr >>= 1;
            u->tparity ^= bit;
            if ((u->tstate == TS_DATA) && ISCRC (sel))
                u->tcrc = u_crc (u->tcrc, bit, sel);
            }
        break;
    case TS_CRC:
        bit = ((u->tcrc >> 15) ^ ((sel == CRC_CCITT1) ? 1 : 0)) & 1;
        u->tcrc = (u->tcrc << 1) & 0177777;
        break;
    }
u->tleft--;
u->tones = (bit && (u->tstate != TS_SYNC)) ? u->tones + 1 : 0;
return bit;
}

static void u_store (USYNRT *u, uint32 data, uint32 status)
{
if (u->rda)
    status |= RX_ROR;
u->rdb = (uint8) data;
u->rsr = (uint8) status;
u->rnew = 1;
u->rda = u->ract = 1;
if ((status & (RX_REOM | RX_RABT | RX_ROR)) ||
    (!BOP (u) && ISVRC (ERRSEL (u)) && (status & RX_ERR)))
    u->rsa = 1;
}

static uint32 u_rxlen (USYNRT *u)                       /* address and control: 8 bits */
{
return (BOP (u) && (u->rhdr < 3)) ? 8 : RLEN (u);
}

static void u_rxhunt (USYNRT *u)
{
u->ron = u->racnt = u->rbcnt = u->rccnt = u->rchars = u->rhdr = u->rlcnt = u->rlast = 0;
u->ra = u->ras = u->rb = u->rc = 0;
u->rl = u_rxlen (u);
}

static void u_rxclear (USYNRT *u)                       /* receiver disabled */
{
u_rxhunt (u);
u->rsync = BOP (u) ? 0177777 : 0;
u->rda = u->rsa = u->ract = u->rsr = u->sfr = 0;
}

static void u_txclear (USYNRT *u)                       /* transmitter reset */
{
u->tstate = TS_IDLE;
u->tleft = u->tones = u->tused = u->tlast = u->tended = u->tgap = 0;
u->tctl = u->tdb = u->tact = 0;
u->tbmt = 1;
u->tso = 1;
}

static void u_reset (USYNRT *u)
{
u->sync = u->mode = u->len = u->rdb = 0;
u_txclear (u);
u_rxclear (u);
}

static t_bool u_rxchar (USYNRT *u, uint32 status)       /* FALSE: not for this station */
{
uint32 data = u->rc;

u->rc = u->rccnt = 0;
if (u->rchars++ == 0) {
    if ((u->mode & (MD_APA | MD_SECA)) &&
        !((u->mode & MD_APA) && (data == 0377)) &&
        !((u->mode & MD_SECA) && (data == u->sync))) {
        u_rxhunt (u);
        return FALSE;
        }
    status |= RX_RSOM;
    }
if (u->rhdr == 0) {                                     /* address: is there more of it? */
    if (!(u->len & LN_EXADD) || (data & 1))
        u->rhdr = (u->len & LN_EXCON) ? 1 : 2;
    }
else if (u->rhdr < 3)                                   /* control */
    u->rhdr++;
u->rl = u_rxlen (u);
u_store (u, data, status);
return TRUE;
}

static void u_rxcbit (USYNRT *u, uint32 bit)            /* after the CRC delay */
{
if (u->rccnt >= 8)                                      /* the length has been changed */
    return;
u->rc |= bit << u->rccnt;
u->rccnt++;
if ((u->rccnt >= u->rl) && !u->rlast)             /* the last one waits for its status */
    u_rxchar (u, 0);
}

static void u_rxbbit (USYNRT *u, uint32 bit)            /* after the flag delay */
{
uint32 sel = ERRSEL (u);

if (!ISCRC (sel)) {
    u_rxcbit (u, bit);
    return;
    }
u->rcrc = u_crc (u->rcrc, bit, sel);
if (u->rbcnt == 16) {
    uint32 old = u->rb & 1;

    u->rb = (u->rb >> 1) | (bit << 15);
    u_rxcbit (u, old);
    }
else
    u->rb |= bit << u->rbcnt++;
}

static void u_rxbop (USYNRT *u, uint32 bit)
{
t_bool flag, goahead, abrt;
uint32 ins;

u->rsync = ((u->rsync << 1) | bit) & 0177777;
flag = ((u->rsync & 0377) == 0176);
goahead = (u->mode & MD_STRIP) && ((u->rsync & 0377) == 0177);
abrt = !goahead && ((u->rsync & 0177) == 0177);
if (flag)
    u->sfr = SFR_CLKS;
if (flag || goahead) {
    if (u->ron) {
        uint32 sel = ERRSEL (u);

        while (u->racnt > 7) {                          /* all but the bits of the flag */
            uint32 old = u->ra & 1;

            u->ra >>= 1;
            u->racnt--;
            u->rlast = (u->racnt == 7) || ((u->racnt == 8) && (u->ras & 2));
            if (!(u->ras & 1))
                u_rxbbit (u, old);
            u->ras >>= 1;
            }
        u->rlast = 0;
        if (u->ron && u->rccnt && (u->rchars || (u->rccnt == 8))) {
            uint32 status = RX_REOM;

            if (u->rccnt != u->rl)
                status |= u->rccnt << RX_V_ABC;
            if (ISCRC (sel) && (u->rcrc != ((sel == CRC_CCITT1) ? SDLC_OK : 0u)))
                status |= RX_ERR;
            if (goahead)
                status |= RX_RABT;
            u_rxchar (u, status);
            }
        u->ract = 0;
        }
    u_rxhunt (u);                                       /* next frame */
    u->ron = 1;
    u->rcrc = u_crcinit (u);
    return;
    }
if (abrt) {
    if (u->ron && u->ract) {
        u_store (u, u->rdb, RX_RABT | RX_REOM);
        u->ract = 0;
        }
    u_rxhunt (u);
    return;
    }
if (!u->ron)
    return;
ins = (u->racnt >= 5) && ((u->rsync & 077) == 076);     /* inserted zero */
if (u->racnt >= RXDELAY (u)) {
    uint32 old = u->ra & 1, oldi = u->ras & 1;

    u->ra = (u->ra >> 1) | (bit << (u->racnt - 1));
    u->ras = (u->ras >> 1) | (ins << (u->racnt - 1));
    if (!oldi)
        u_rxbbit (u, old);
    }
else {
    u->ra |= bit << u->racnt;
    u->ras |= ins << u->racnt++;
    }
}

static void u_rxcop (USYNRT *u, uint32 bit)
{
uint32 sel = ERRSEL (u);
uint32 len = (u->ron ? u->rl : RLEN (u)), mask = (1u << len) - 1, sync = u->sync & mask;
uint32 tot = len + VRCBIT (u, len);
uint32 data, status = 0, i, p;

if (u->ron == 0) {                                      /* the first sync, bit by bit */
    u->rc = (u->rc >> 1) | (bit << 15);
    if (u->rccnt < tot)
        u->rccnt++;
    if ((u->rccnt >= tot) && (((u->rc >> (16 - tot)) & mask) == sync)) {
        u->sfr = SFR_CLKS;
        u->ron = 1;
        u->rc = u->rccnt = 0;
        u->rl = RLEN (u);
        }
    return;
    }
if ((u->ron == 3) && ISCRC (sel))
    u->rcrc = u_crc (u->rcrc, bit, sel);
u->rc |= bit << u->rccnt;
if (++u->rccnt < tot)
    return;
data = u->rc & mask;
if (data == sync)
    u->sfr = SFR_CLKS;
if (tot > len) {
    for (p = 0, i = u->rc; i; i >>= 1)
        p ^= i & 1;
    if (p != ((sel == 4) ? 1u : 0u))
        status = RX_ERR;
    }
u->rc = u->rccnt = 0;
u->rl = RLEN (u);
if (u->ron == 1) {                                      /* the second one */
    if (data != sync) {
        u_rxhunt (u);
        return;
        }
    u->ron = 2;
    u->rlcnt = 0;
    u->rcrc = u_crcinit (u);
    return;
    }
if (u->ron == 2) {
    if ((data == sync) && (u->mode & MD_STRIP))
        return;
    u->ron = 3;
    if (ISCRC (sel))                                    /* this character's bits */
        for (i = 0; i < len; i++)
            u->rcrc = u_crc (u->rcrc, (data >> i) & 1, sel);
    }
if (ISCRC (sel)) {                                      /* the CRC is 2 characters ahead */
    if (u->rlcnt < 2) {
        if (u->rlcnt++ == 0)
            u->rlast = data;
        else
            u->rlast |= data << 8;
        return;
        }
    status = (u->rcrc == 0) ? RX_ERR : 0;
    u_store (u, u->rlast & 0377, status);
    u->rlast = (u->rlast >> 8) | (data << 8);
    }
else
    u_store (u, data, status);
}

static void u_rxbit (USYNRT *u, uint32 bit)             /* receive clock */
{
if (!u->rena)
    return;
if (u->sfr)
    u->sfr--;
if (BOP (u))
    u_rxbop (u, bit);
else
    u_rxcop (u, bit);
}

static uint32 u_read (USYNRT *u, uint32 reg)
{
uint32 d = 0;

switch (reg) {
    case 0:
        d = u->rdb;
        u->rda = 0;
        break;
    case 1:
        d = u->rsr;
        u->rsr &= RX_RSOM;                              /* until the next character */
        u->rsa = 0;
        break;
    case 2:
        d = u->tdb;
        break;
    case 3:
        d = u->tctl;
        break;
    case 4:
        d = u->sync;
        break;
    case 5:
        d = u->mode;
        break;
    case 7:
        d = u->len;
        break;
        }
return d;
}

static void u_write (USYNRT *u, uint32 reg, uint32 d)
{
switch (reg) {
    case 2:
        u->tdb = (uint8) d;
        u->tused = 0;
        u->tbmt = 0;
        break;
    case 3:
        u->tctl = (uint8) (((d & TX_TSOM) ? 0 : (u->tctl & TX_TERR)) | (d & TX_CTL));
        if (u->tbmt && (u->tact || (d & (TX_TSOM | TX_TEOM | TX_TABT)))) {
            u->tbmt = 0;                                /* until the next character */
            u->tused = 1;                               /* no data with it */
            }
        break;
    case 4:
        u->sync = (uint8) d;
        break;
    case 5:
        u->mode = (uint8) d;
        break;
    case 7:
        u->len = (uint8) d;
        break;
        }
}

/* The wire: between the bits of the USYNR/T and the network

   Bit protocols: a frame goes as a packet with its CRC, without flags and
   inserted zeros.  Byte protocols: the bytes; of sync characters sent to fill
   the time only the first few go to the network, and the receiver finds some
   before data that comes after a pause. */

static void wire_txbyte (LINE *l, uint32 d)
{
if (l->wtn < KMS_FRAME)
    l->wtb[l->wtn++] = (uint8) d;
}

static void wire_show (int32 ln, const char *what, const uint8 *b, int32 n)
{
char s[80];
int32 i;

if (!sim_deb || !(kms_dev.dctrl & DBG_FRM))
    return;
for (i = 0, s[0] = 0; (i < n) && (i < 20); i++)
    sprintf (s + strlen (s), " %02X", b[i]);
sim_debug (DBG_FRM, &kms_dev, "line %d: %d bytes %s:%s%s\n", ln, n, what, s, (n > 20) ? " ..." : "");
}

/* Data for the network; FALSE if it can't take them yet */

static t_bool wire_txsend (KMS *k, LINE *l)
{
int32 ln = LNUM (k, (int32) (l - k->ln));
TMLN *lp = &kms_ldsc[ln];
int32 i;

if (BOP (&l->u)) {
    if (lp->conn && tmxr_tpbusyln (lp)) {
        tmxr_poll_tx (&kms_desc);
        return FALSE;
        }
    if (lp->conn) {
        wire_show (ln, "sent", l->wtb, l->wtn);
        tmxr_put_packet_ln (lp, l->wtb, l->wtn);
        }
    }
else {
    for (i = 0; lp->conn && (i < l->wtn); i++) {
        if (tmxr_putc_ln (lp, l->wtb[i]) == SCPE_STALL) {
            tmxr_poll_tx (&kms_desc);
            break;
            }
        }
    if (lp->conn && (i < l->wtn)) {                     /* the rest later */
        memmove (l->wtb, l->wtb + i, l->wtn - i);
        l->wtn -= i;
        return FALSE;
        }
    }
l->wtn = 0;
return TRUE;
}

static void wire_tx (KMS *k, LINE *l, uint32 bit)       /* bit just sent */
{
USYNRT *u = &l->u;

if (BOP (u)) {
    if ((u->tstate == TS_DATA) || (u->tstate == TS_CRC)) {
        if (u->tstf)
            return;
        k->busy = KMS_LAZY;
        l->wtsh |= bit << l->wtbit;
        if (++l->wtbit == 8) {
            wire_txbyte (l, l->wtsh);
            l->wtsh = l->wtbit = 0;
            }
        return;
        }
    if (l->wtn && (u->tstate == TS_SYNC)) {             /* frame complete */
        if (l->wtbit == 0)
            l->wtsnd = !wire_txsend (k, l);
        else
            sim_debug (DBG_FRM, &kms_dev, "line %d: frame of %d bytes and %d bits not sent\n",
                LNUM (k, (int32) (l - k->ln)), l->wtn, l->wtbit);
        }
    if (!l->wtsnd)
        l->wtn = 0;                                     /* or aborted */
    l->wtsh = l->wtbit = 0;
    return;
    }
if ((u->tstate == TS_IDLE) || (u->tstate == TS_MARK)) {
    l->wtsh = l->wtbit = l->wtsyn = 0;
    return;
    }
l->wtsh |= bit << l->wtbit;
l->wtbit++;
if ((l->wtbit < 8) && u->tleft)
    return;
if (u->tstate == TS_SYNC)
    l->wtsyn++;
else {
    l->wtsyn = 0;
    k->busy = KMS_LAZY;
    }
if (l->wtsyn <= KMS_NSYNC) {
    wire_txbyte (l, l->wtsh);
    l->wtsnd = !wire_txsend (k, l);
    }
l->wtsh = l->wtbit = 0;
}

/* Next bit for the receiver; -1: no clock */

static int32 wire_rx (KMS *k, LINE *l)
{
int32 ln = LNUM (k, (int32) (l - k->ln));
TMLN *lp = &kms_ldsc[ln];
int32 bit, c;

if (BOP (&l->u)) {                                      /* wrst: 0 flags, 2 data */
    if ((l->wrones == 5) && (l->wrst == 2)) {
        l->wrones = 0;
        return 0;
        }
    if (l->wrbit == 0) {
        l->wrbit = 8;
        if ((l->wrst != 2) && (l->wrn == 0) && lp->conn && l->u.rena) {
            const uint8 *buf;
            size_t size;

            if ((tmxr_get_packet_ln (lp, &buf, &size) == SCPE_OK) && buf && size && (size <= KMS_FRAME)) {
                memcpy (l->wrb, buf, size);
                l->wrn = (int32) size;
                l->wrp = 0;
                wire_show (ln, "received", l->wrb, l->wrn);
                }
            }
        if (l->wrp < l->wrn) {
            l->wrsh = l->wrb[l->wrp++];
            if (l->wrp == l->wrn)
                l->wrp = l->wrn = 0;
            l->wrst = 2;
            k->busy = KMS_LAZY;
            }
        else {
            l->wrsh = (lp->conn || (l->wrst == 2)) ? 0176 : 0377;   /* flags; no carrier: ones */
            l->wrst = l->wrones = 0;
            }
        }
    bit = l->wrsh & 1;
    l->wrsh >>= 1;
    l->wrbit--;
    l->wrones = bit ? l->wrones + 1 : 0;
    return bit;
    }
if (l->wrbit == 0) {                                    /* wrst: 0 idle, 1 syncs, 2 data, */
    c = (lp->conn && l->u.rena && (l->wrst != 1)) ? tmxr_getc_ln (lp) : 0;  /* 3 pause, 4 marks */
    if (c)
        k->busy = KMS_LAZY;
    c = (c & TMXR_VALID) ? (c & 0377) : -1;
    switch (l->wrst) {
        default:
        case 0:
        case 4:
            if (c >= 0) {
                l->wrb[0] = (uint8) c;                  /* syncs before it */
                l->wrn = KMS_NSYNC;
                l->wrst = 1;
                l->wrsh = l->u.sync;
                break;
                }
            l->wrsh = 0377;
            if (l->wrst && (--l->wrn <= 0))
                l->wrst = 0;
            break;
        case 1:
            if (l->wrn-- > 0)
                l->wrsh = l->u.sync;
            else {
                l->wrsh = l->wrb[0];
                l->wrst = 2;
                }
            break;
        case 2:
            l->wrtim = kms_polls;
        case 3:
            if (c >= 0) {
                l->wrsh = c;
                l->wrst = 2;
                break;
                }
            l->wrst = 3;
            if ((kms_polls - l->wrtim) < 20)
                return -1;
            l->wrsh = 0377;
            l->wrst = 4;
            l->wrn = 4;
            break;
            }
    l->wrbit = 8;
    }
bit = l->wrsh & 1;
l->wrsh >>= 1;
l->wrbit--;
return bit;
}

static void wire_reset (LINE *l)
{
l->wtsh = l->wtbit = l->wtn = l->wtsyn = l->wtsnd = 0;
l->wrst = l->wrp = l->wrn = l->wrsh = l->wrbit = l->wrones = 0;
}

static void kms_wmode (LINE *l, uint32 mode)            /* load the mode register */
{
if ((l->u.mode ^ mode) & MD_CCP) {
    wire_reset (l);
    l->u.mode = (uint8) mode;
    u_rxclear (&l->u);
    }
l->u.mode = (uint8) mode;
}

/* Modem signals of a line, in the positions of the DM11-BA's line status */

static int32 kms_modem (KMS *k, int32 l)
{
int32 ln = LNUM (k, l);
LINE *lp = &k->ln[l];

if ((kms_model == MOD_P) && (k->hw1 & M_LULOOP))
    return LS_DSR | LS_RING | (lp->rts ? LS_CTS | LS_CAR : 0);
if (kms_plug[ln])
    return (lp->dtr ? LS_DSR | LS_RING : 0) | (lp->rts ? LS_CTS | LS_CAR : 0);
if (kms_ldsc[ln].conn)
    return LS_DSR | LS_CAR | (lp->rts ? LS_CTS : 0);
if (kms_unit[ln].flags & UNIT_ATT)                      /* the modem is on, no carrier */
    return LS_DSR | (lp->rts ? LS_CTS : 0);
return 0;
}

/* M8203 line unit */

#define M8_RTSHOLD      9                               /* bits from the end to RTS off */
#define P_LOOP(k)       (((k)->hw1 & M_LULOOP) || ((k)->r12 & R12_LULP))

static void m8_modem (KMS *k)                           /* RTS interlock */
{
LINE *l = &k->ln[0];
int32 m = kms_modem (k, 0);

l->dtr = ((k->r13 & R13_DTR) != 0) || ((k->ax3 & 011) == 1);    /* integral modem: always */
if (l->u.tact || k->tsn || (l->u.tena && (l->u.tctl & TX_TSOM))) {
    if ((m & LS_DSR) || P_LOOP (k))
        l->rts = 1;
    k->rtsd = M8_RTSHOLD;
    }
else if (!(k->r14 & R14_TXENA) && (k->rtsd == 0))       /* TXENA holds it */
    l->rts = 0;
}

static void m8_mode (KMS *k)                            /* register 17 to the USYRT */
{
static const uint8 bopcrc[4] = { CRC_CCITT1, CRC_CCITT0, CRC_NONE, CRC_NONE };
static const uint8 copcrc[4] = { CRC_16, 4, 5, CRC_NONE };
int32 r = k->r17, m = 0;

if (r & R17_CCP)
    m = MD_CCP | copcrc[r >> R17_V_CRC] | ((r & R17_STRIP) ? MD_STRIP : 0);
else
    m = bopcrc[r >> R17_V_CRC] | ((r & R17_APA) ? MD_APA : 0) |
        ((r & R17_STRIP) ? MD_STRIP : 0) | ((r & R17_SECA) ? MD_SECA : 0);
if (r & R17_IDLE)
    m |= MD_IDLE;
kms_wmode (&k->ln[0], m);
}

static void m8_txclr (KMS *k)
{
k->tsp = k->tsn = 0;
k->undr = 0;
k->tdly = 1;
k->r11 = 0;
k->ln[0].u.tena = 0;
u_txclear (&k->ln[0].u);
}

static void m8_rxclr (KMS *k)
{
k->rsp = k->rsn = 0;
k->ovrr = 0;
u_rxclear (&k->ln[0].u);
}

static void m8_reset (KMS *k)
{
uint8 r13 = k->r13;

u_reset (&k->ln[0].u);
m8_txclr (k);
m8_rxclr (k);
k->r12 = k->r14 = k->r15w = k->r16w = k->r15r = k->r16r = k->ax3 = 0;
k->r13 = r13;                                           /* not cleared */
k->ardy = 1;
k->oclr = k->iclr = 0;
k->clrw = 0;
k->rtsd = k->ln[0].rts = 0;
k->r17 = R17_CCP;
m8_mode (k);
wire_reset (&k->ln[0]);
}

static void m8_ax (KMS *k)                              /* extended register operation */
{
USYNRT *u = &k->ln[0].u;
int32 ax = k->r14 & R14_AX;

k->ardy = 1;
if (k->r14 & R14_WAX) {
    if (ax == 1) {
        u_write (u, 3, k->r16w);
        u_write (u, 2, k->r15w);
        if (k->r16w & TX_TEOM)
            u->tused = 1;                               /* the character isn't sent */
        }
    else if (ax == 2) {
        u_write (u, 4, k->r15w);
        m8_mode (k);                                    /* not register 16 */
        }
    else if (ax == 3)
        u_write (u, 7, k->r16w);
    }
if (k->r14 & R14_RDAX) {
    if (ax == 3) {                                      /* modem interface selected */
        int32 w = ~k->ax3 & 0377;

        k->r15r = (uint8) ((k->ax3 & 1) ? 1 | (w & 0332) | ((w & 2) << 2) | ((w & 0200) >> 1) : 0100);
        }
    else
        k->r15r = (uint8) u_read (u, ax * 2);
    k->r16r = (uint8) u_read (u, (ax * 2) + 1);
    }
}

static void m8_feed (KMS *k)                            /* before a transmit clock */
{
USYNRT *u = &k->ln[0].u;

if (k->r14 & R14_DISSI)
    u->tena = (k->r14 & R14_TXENA) != 0;
else {
    if (k->tsn && !u->tact)
        u->tena = 1;
    else if (!k->tsn && u->tended && u->tbmt && ((u->tstate != TS_CRC) || BOP (u)))
        u->tena = 0;                                    /* message over */
    if (k->tsn && u->tbmt && !(BOP (u) && (u->tstate == TS_CRC))) {              /* next one */
        uint32 e = k->tsil[k->tsp];

        k->tsp = (k->tsp + 1) % KMS_SILO;
        k->tsn--;
        u->tena = 1;
        u_write (u, 3, e >> 8);
        u_write (u, 2, e & 0377);
        if ((e >> 8) & TX_TEOM)
            u->tused = 1;                               /* CRC only, the character isn't sent */
        }
    }
}

static void m8_rcv (KMS *k)                             /* after a receive clock */
{
USYNRT *u = &k->ln[0].u;
int32 d, s, e;

if (!u->rda || (k->r14 & R14_DISSI) || (k->rsn >= KMS_SILO))
    return;
s = u_read (u, 1);
d = u_read (u, 0);
e = d | ((s & RX_ERR) ? (R12_BCC << 8) : 0) | ((s & RX_REOM) ? (R12_EBLK << 8) : 0) |
    ((s & RX_RABT) ? (R12_RABT << 8) : 0);
if (s & RX_ROR)                                         /* until the receiver is cleared */
    k->ovrr = 1;
if (k->ovrr)
    e |= R12_OVRR << 8;
k->rsil[(k->rsp + k->rsn) % KMS_SILO] = (uint16) e;
k->rsn++;
}

static int32 m8_rd (KMS *k, int32 reg)
{
USYNRT *u = &k->ln[0].u;
int32 d = 0, m, clk;
t_bool nosilo = (k->r14 & R14_DISSI) != 0;

switch (reg) {
    case 010:
        if (k->rsn) {
            d = k->rsil[k->rsp] & 0377;
            k->rsp = (k->rsp + 1) % KMS_SILO;
            k->rsn--;
            m8_rcv (k);
            }
        break;
    case 011:
        d = (kms_sw39 & 056) | ((u->tctl & TX_TERR) ? R11_UNDR : 0) |
            ((nosilo ? u->tbmt : (k->tsn < KMS_SILO)) ? R11_ORDY : 0) |
            (u->tact ? R11_OACT : 0) | (k->oclr ? R11_OCLR : 0);
        break;
    case 012:
        d = (k->rsn ? (k->rsil[k->rsp] >> 8) : 0) |
            ((nosilo ? u->rda : (k->rsn != 0)) ? R12_IRDY : 0) |
            (k->r12 & R12_LULP) | (u->ract ? R12_IACT : 0) | (k->iclr ? R12_ICLR : 0);
        break;
    case 013:
        m8_modem (k);
        m = kms_modem (k, 0);
        d = ((m & LS_CAR) ? R13_CAR : 0) | (k->r13 & R13_STBY) | ((m & LS_CTS) ? R13_CTS : 0) |
            ((m & LS_DSR) ? R13_MRDY : 0) | (k->r13 & R13_HDX) | (k->ln[0].rts ? R13_RTS : 0) |
            (k->r13 & R13_DTR) | ((m & LS_RING) ? R13_RING : 0);
        break;
    case 014:
        d = (k->r14 & 0177) | (k->ardy ? R14_RDY : 0);
        break;
    case 015:
        d = (k->r14 & R14_ENAX) ? k->r15r : kms_sw134;
        break;
    case 016:
        d = (k->r14 & R14_ENAX) ? k->r16r : kms_sw121;
        break;
    case 017:
        clk = (k->hw1 & M_RUN) ? ((k->uins / 58) & 1) : ((k->hw1 & M_STEPLU) != 0);
        d = (k->r17 & R17_CCP) | (clk ? R17_ECS : 0) | ((!nosilo && (k->rsn < KMS_SILO)) ? R17_ICIR : 0) |
            (k->tsn ? R17_OCOR : 0) | (u->tso ? R17_SI : 0);
        if (kms_plug[LNUM (k, 0)])                      /* the connector returns the other signals */
            d |= ((k->r13 & 0200) >> 1) | ((k->r13 & 0040) << 2) | ((k->r13 & 0010) >> 1);
        break;
        }
sim_debug (DBG_LU, &kms_dev, "KMS%d: IBUS %o read %03o\n", KNUM (k), reg, d);
return d;
}

static void m8_wr (KMS *k, int32 reg, int32 d)
{
sim_debug (DBG_LU, &kms_dev, "KMS%d: OBUS %o written %03o\n", KNUM (k), reg, d);
k->busy = KMS_LAZY;
switch (reg) {
    case 010:
        if (k->tsn < KMS_SILO) {
            k->tsil[(k->tsp + k->tsn) % KMS_SILO] = (uint16) (d | ((k->r11 & TX_CTL) << 8));
            k->tsn++;
            }
        k->r11 = 0;
        break;
    case 011:
        k->r11 = (uint8) (d & TX_CTL);
        if (d & R11_OCLR) {
            m8_txclr (k);
            k->ln[0].rts = 0;
            k->rtsd = 0;
            k->oclr = 1;
            k->clrw = 10;
            }
        break;
    case 012:
        k->r12 = (uint8) (d & R12_LULP);
        if (d & R12_ICLR) {
            m8_rxclr (k);
            k->iclr = 1;
            k->clrw = 10;
            }
        break;
    case 013:
        k->r13 = (uint8) d;
        m8_modem (k);
        break;
    case 014:
        k->r14 = (uint8) (d & 0177);
        k->ardy = 1;
        if ((d & R14_ENAX) && (d & (R14_WAX | R14_RDAX))) {
            k->ardy = 0;                                /* takes some time */
            k->clrw = 5;
            }
        break;
    case 015:
        k->r15w = (uint8) d;
        if ((k->r14 & R14_AX) == 3)
            k->ax3 = (uint8) d;
        break;
    case 016:
        k->r16w = (uint8) d;
        break;
    case 017:
        k->r17 = (uint8) d;
        m8_mode (k);
        break;
        }
}

/* DMS11-DA line unit */

static int32 da_rd (KMS *k, int32 reg)
{
USYNRT *u = &k->ln[k->dline >> 4].u;
int32 i, d = 0;

switch (reg) {
    case 010:                                           /* register of the selected chip */
        if (!(k->dsel & D12_WRITE)) {
            uint8 sts = u->rsr, rsa = u->rsa;

            d = u_read (u, k->dsel >> 5);
            if (((k->dsel >> 5) == 1) && u->rnew) {     /* arrived during the read pulse, which */
                u->rsr = sts;                           /* begins with the selection: it stays */
                u->rsa = rsa;
                }
            u->rnew = 0;
            }
        break;
    case 011:
        d = k->dline;
        break;
    case 012:
        d = k->dsel;
        break;
    case 013:                                           /* its signals */
        d = (u->rda ? D13_RDA : 0) | (u->rsa ? D13_RSA : 0) | (u->ract ? D13_RAC : 0) |
            (u->sfr ? D13_SF : 0) | (u->tbmt ? D13_TBMT : 0) | (u->tact ? D13_TAC : 0) |
            ((u->tctl & TX_TERR) ? D13_TSA : 0);
        break;
    case 014:
        d = (u->rena ? D14_RENA : 0) | (u->tena ? D14_TENA : 0) | (k->ln[k->dline >> 4].ms << 5);
        break;
    case 016:                                           /* transmitters ready, line 0 is bit 7 */
        for (i = 0; i < KMS_NLN; i++)
            if (k->ln[i].u.tbmt || (k->ln[i].u.tctl & TX_TERR))
                d |= 0200 >> i;
        return d;
    case 017:                                           /* receivers ready */
        for (i = 0; i < KMS_NLN; i++)
            if (k->ln[i].u.rda || k->ln[i].u.rsa)
                d |= 0200 >> i;
        return d;
        }
if (reg == 010)
    sim_debug (DBG_LU, &kms_dev, "KMS%d line %d: chip register %d read %03o\n", KNUM (k), k->dline >> 4, k->dsel >> 5, d);
else
    sim_debug (DBG_POLL, &kms_dev, "KMS%d: IBUS %o read %03o, line %d\n", KNUM (k), reg, d, k->dline >> 4);
return d;
}

/* Maintenance select bits C, B, A of register 14

   0, 1   clock of the modem
   2, 3   single step, A is the level of the clock; for the test connector
   4, 5   the board's oscillator, output looped to the input inside the USYNR/T
   6, 7   single step, looped inside the USYNR/T

   The rising edge sends a bit.  With the test connector the same edge takes the
   bit that was on the line; the loop of the USYNR/T inverts the receive clock. */

static void da_clock (LINE *l, uint32 ms, t_bool plug)
{
USYNRT *u = &l->u;
uint8 lev = (ms & 2) ? (uint8) (ms & 1) : 0;

l->ms = (uint8) ms;
l->clock = (ms & 2) ? CLK_STEP : ((ms & 4) ? CLK_INT : CLK_MODEM);
if (lev && !l->ck) {
    if (!(ms & 4))
        u_rxbit (u, plug ? u->tso : 1);
    u->tso = (uint8) u_txbit (u);
    }
else if (!lev && l->ck && (ms & 2) && (ms & 4))
    u_rxbit (u, u->tso);
l->ck = lev;
}

static void da_wr (KMS *k, int32 reg, int32 d)
{
LINE *l = &k->ln[k->dline >> 4];
USYNRT *u = &l->u;

if (reg == 010)
    sim_debug (DBG_LU, &kms_dev, "KMS%d line %d: chip register %d written %03o\n", KNUM (k), k->dline >> 4, k->dsel >> 5, d);
else
    sim_debug (((reg > 012) || ((reg == 012) && (d & D12_RESET))) ? DBG_LU : DBG_POLL, &kms_dev,
        "KMS%d: OBUS %o written %03o, line %d\n", KNUM (k), reg, d, k->dline >> 4);
switch (reg) {
    case 010:
        if ((k->dsel >> 5) == 5)
            kms_wmode (l, d);
        else
            u_write (u, k->dsel >> 5, d);
        break;
    case 011:
        k->dline = (uint8) (d & 0160);
        break;
    case 012:
        k->dsel = (uint8) (d & 0360);
        if (!(d & D12_WRITE))                           /* DPENA goes on until register 10 is read */
            u->rnew = 0;
        if (d & D12_RESET) {
            u_reset (u);
            u->tena = u->rena = 0;
            l->clock = CLK_MODEM;
            l->ms = l->ck = 0;
            wire_reset (l);
            }
        break;
    case 014:
        u->tena = (d & D14_TENA) != 0;
        if (u->tena && !u->tact)
            u->tbmt = 1;
        if (u->rena && !(d & D14_RENA))
            u_rxclear (u);
        u->rena = (d & D14_RENA) != 0;
        da_clock (l, (d >> 5) & 7, kms_plug[LNUM (k, k->dline >> 4)]);
        break;
        }
}

/* One bit time of a line; phase: 1 transmit, 2 receive clock */

static void kms_clock (KMS *k, int32 n, int32 phase)
{
LINE *l = &k->ln[n];
USYNRT *u = &l->u;
int32 ln = LNUM (k, n), bit = 1, m;
t_bool loop, p = (kms_model == MOD_P), ext = FALSE;

if (l->wtsnd) {                                         /* the network is slow */
    l->wtsnd = !wire_txsend (k, l);
    if (l->wtsnd)
        return;
    }
if (p) {
    loop = P_LOOP (k);
    m8_modem (k);
    if (!loop) {
        m = kms_modem (k, 0);
        if (!(m & LS_CTS))
            phase &= ~1;
        if (!u->rena && (m & LS_CAR)) {                 /* carrier: search */
            u_rxhunt (u);
            u->ract = 0;
            }
        u->rena = (m & LS_CAR) != 0;
        }
    else
        u->rena = 1;
    if ((k->r13 & R13_HDX) && l->rts)
        u->rena = 0;                                    /* half duplex: not while sending */
    }
else
    loop = (l->clock != CLK_MODEM);
if (!loop && !kms_plug[ln])
    ext = TRUE;
if (phase & 1) {
    if (p)
        m8_feed (k);
    m = u_txbit (u);
    if (ext)
        wire_tx (k, l, m);
    else if (u->tstate == TS_DATA)
        k->busy = KMS_LAZY;
    if (p) {                                            /* the M8203 has a flip-flop there */
        if (k->rtsd && !u->tact)
            k->rtsd--;
        u->tso = k->tdly;
        k->tdly = (uint8) m;
        }
    else
        u->tso = (uint8) m;
    }
if (phase & 2) {
    if (ext)
        bit = wire_rx (k, l);
    else if (loop || kms_plug[ln])
        bit = u->tso | (p && (k->r17 & R17_IERR) && !(k->r12 & R12_LULP));
    if (bit >= 0)
        u_rxbit (u, bit);
    sim_debug (DBG_BIT, &kms_dev, "line %d: bit %d received, sync %d, %d bits, active %d; sender state %d\n",
        ln, bit, u->ron, u->rccnt, u->ract, u->tstate);
    if (p)
        m8_rcv (k);
    }
}

/* Clocks after n microinstruction times */

static void kms_clocks (KMS *k, int32 n)
{
int32 i, ln, rate, nl = NLINES;

if (kms_model == MOD_P)
    m8_feed (k);
for (i = 0; i < nl; i++) {
    LINE *l = &k->ln[i];

    ln = LNUM (k, i);
    rate = kms_speed[ln];
    if (kms_model == MOD_P) {
        if (P_LOOP (k)) {
            if (!(k->hw1 & M_RUN))
                continue;                               /* stepped */
            rate = 48000;
            }
        else if (!kms_plug[ln] && !(kms_unit[ln].flags & UNIT_ATT))
            continue;
        }
    else {
        if ((l->clock == CLK_STEP) || !(l->u.tena || l->u.rena || l->u.tact))
            continue;
        if (l->clock == CLK_INT)
            rate = DA_RCRATE;
        else if (!kms_plug[ln] && !(kms_unit[ln].flags & UNIT_ATT))
            continue;                                   /* no modem, no clock */
        }
    for (l->acc += n * rate; l->acc >= KMS_UIPS; l->acc -= KMS_UIPS)
        kms_clock (k, i, 3);
    }
}

/* Microprocessor: transfers from and to memory */

static t_bool kms_self (uint32 ba, uint32 *pa)         /* a KMS11's own registers? */
{
uint32 off = ((ba & 017777) - (kms_dib.ba & 017777)) & 017777;

*pa = kms_dib.ba + off;
return (ba >= 0760000) && (off < (uint32) (kms_num * IOLN_KMS));
}

static void kms_npr (KMS *k)
{
uint32 ba, pa;
int32 v;
uint8 b;
uint16 w;
t_bool nxm;

if (k->npr & NPR_OUT) {
    ba = k->npd[6] | (k->npd[7] << 8) | ((k->misc & MSC_OBA) << 14);
    if (k->npr & NPR_BYTE) {
        b = ((kms_model == MOD_KA) && (ba & 1)) ? k->npd[3] : k->npd[2];
        nxm = kms_self (ba, &pa) ? (kms_wr (b, pa, WRITEB) != SCPE_OK) : (Map_WriteB (ba, 1, &b) != 0);
        }
    else {
        w = k->npd[2] | (k->npd[3] << 8);
        ba &= ~1;
        nxm = kms_self (ba, &pa) ? (kms_wr (w, pa, WRITE) != SCPE_OK) : (Map_WriteW (ba, 2, &w) != 0);
        }
    }
else {
    ba = k->npd[4] | (k->npd[5] << 8) | ((k->npr & NPR_IBA) << 14);
    ba &= ~1;
    if (kms_self (ba, &pa)) {
        nxm = kms_rd (&v, pa, READ) != SCPE_OK;
        w = (uint16) v;
        }
    else
        nxm = Map_ReadW (ba, 2, &w) != 0;
    if (!nxm) {
        k->npd[0] = w & 0377;
        k->npd[1] = w >> 8;
        }
    }
if (nxm)
    k->misc |= MSC_NXM;
sim_debug (DBG_NPR, &kms_dev, "KMS%d: %s %06o%s\n", KNUM (k),
    (k->npr & NPR_OUT) ? ((k->npr & NPR_BYTE) ? "DATOB" : "DATO") : "DATI", ba, nxm ? ", no memory" : "");
k->npr &= ~NPR_RQ;
k->busy = KMS_LAZY;
}

static t_bool kms_tmrdone (KMS *k)                      /* program timer */
{
if (k->pclk) {
    if ((kms_timer == 0) && (kms_model != MOD_KA))
        k->pclk = (sim_gtime () - k->pclkt) < (0.115 * sim_timer_inst_per_sec ());
    else
        k->pclk = (k->uins - k->pclku) < ((kms_model == MOD_KA) ? 278u : 417u);
    }
return !k->pclk;
}

/* Input buses */

static uint32 kms_ibus (KMS *k, uint32 reg)             /* IBUS */
{
if (reg < 010)
    return k->npd[reg];
if (kms_model == MOD_P)
    return m8_rd (k, reg);
if (kms_model == MOD_B)
    return da_rd (k, reg);
return 0;
}

static uint32 kms_ibuss (KMS *k, uint32 reg)            /* IBUS* */
{
uint32 pc = k->pc | (k->c ? 040000 : 0) | (k->z ? 0100000 : 0), mar = k->mar, d = 0;
uint32 ovf = CMASK + 1;

if (reg < 010)
    return k->csr[reg];
if (k->hw1 & M_ROMI) {                                  /* held */
    pc = k->mpc;
    mar = k->mmar;
    }
switch (reg) {
    case 010:
        d = (k->npr & (NPR_RW | NPR_RQ)) | ((k->mar & 0400) ? NPR_MAR8 : 0) |
            ((k->mar & ovf) ? NPR_MARO : 0);
        break;
    case 011:
        d = (k->misc & (MSC_RW | MSC_BRQ)) | (kms_tmrdone (k) ? MSC_PCLK : 0);
        break;
    case 012:
        d = pc & 0377;
        break;
    case 013:
        d = pc >> 8;
        break;
    case 014:
        d = mar & 0377;
        break;
    case 015:
        d = (mar >> 8) & 037;
        break;
        }
return d;
}

/* Output buses */

static void kms_obus (KMS *k, uint32 reg, uint32 d)     /* OBUS */
{
if (reg < 010)
    k->npd[reg] = (uint8) d;
else if (kms_model == MOD_P)
    m8_wr (k, reg, d);
else if (kms_model == MOD_B)
    da_wr (k, reg, d);
}

static void kms_obuss (KMS *k, uint32 reg, uint32 d)    /* OBUS* */
{
if (reg < 010) {
    k->csr[reg] = (uint8) d;
    return;
    }
switch (reg) {
    case 010:
        k->npr = (uint8) (d & (NPR_RW | NPR_RQ));
        if (d & NPR_RQ)
            k->nprw = 3;
        break;
    case 011:
        k->misc = (uint8) (d & (MSC_RW | MSC_BRQ));
        if (d & MSC_PCLK) {
            k->pclk = 1;
            k->pclkt = sim_gtime ();
            k->pclku = k->uins;
            }
        if (d & MSC_BRQ) {
            sim_debug (DBG_INT, &kms_dev, "KMS%d: interrupt %s requested\n", KNUM (k), (d & MSC_XX4) ? "XX4" : "XX0");
            k->busy = KMS_LAZY;
            }
        kms_irq ();
        break;
    case 013:
        k->pcr = d & 017;
        break;
        }
}

/* Execute one microinstruction */

static void kms_exec (KMS *k, uint32 ir)
{
uint32 src = (ir >> 13) & 7, dst = (ir >> 8) & 7, fn = (ir >> 4) & 017, rn = ir & 017;
uint32 a, b, r, s, cc = k->c;
t_bool move = (src < 4) || (src == 5), alu = FALSE;

if (k->hw1 & M_ROMI) {                                  /* registers held for the host */
    k->mpc = k->pc | (k->c ? 040000 : 0) | (k->z ? 0100000 : 0);
    k->mmar = k->mar;
    }
k->pc = (k->pc + 1) & CMASK;
switch (src) {
    default:                                            /* I */
        r = ir & 0377;
        break;
    case 1:                                             /* IBUS */
        r = kms_ibus (k, fn);
        break;
    case 5:                                             /* IBUS* */
        r = kms_ibuss (k, fn);
        break;
    case 2: case 3: case 6: case 7:                     /* MEM, BRG */
        alu = TRUE;
        b = (src & 1) ? k->brg : k->dmem[k->mar & CMASK];
        a = k->sp[(move && ((dst == 2) || (dst == 4))) ? 0 : rn];
        switch (fn) {
            case 000: s = a + b; break;                 /* ADD */
            case 001: s = a + b + k->c; break;          /* ADDC */
            case 002: s = a + (b ^ 0377) + k->c; break; /* SUBC */
            case 003: s = a + 1; break;                 /* INCA */
            case 004: s = a + k->c; break;              /* APLUSC */
            case 005: s = a + a; break;                 /* TWOA */
            case 006: s = a + a + k->c; break;          /* TWOAC */
            case 007: s = a + 0377; break;              /* DECA */
            case 010: s = a; break;                     /* SELA */
            case 011: s = b; break;                     /* SELB */
            case 012: s = a | (b ^ 0377); break;        /* AORNB */
            case 013: s = a & b; break;                 /* AANDB */
            case 014: s = a | b; break;                 /* AORB */
            case 015: s = a ^ b; break;                 /* AXORB */
            case 016: s = a + (b ^ 0377) + 1; break;    /* SUB */
            default:  s = a + (b ^ 0377); break;        /* SUBOC */
            }
        if ((fn < 010) || (fn > 015))
            cc = (s >> 8) & 1;
        r = s & 0377;
        break;
        }
if (sim_deb && (kms_dev.dctrl & DBG_UCO))
    sim_debug (DBG_UCO, &kms_dev, "KMS%d: %04o/ %06o  %03o MAR %05o BRG %03o\n",
        KNUM (k), (k->pc - 1) & CMASK, ir, r, k->mar, k->brg);
if (!move) {                                            /* branch */
    t_bool t;

    switch (dst) {
        case 0:                                         /* to another field */
            if (kms_model != MOD_KA)
                k->pc = (uint16) ((k->pcr << 8) | r);
            return;
        case 1: t = TRUE; break;
        case 2: t = k->c; break;
        case 3: t = k->z; break;
        case 4: t = k->brg & 1; break;
        case 5: t = (k->brg >> 1) & 1; break;
        case 6: t = (k->brg >> 4) & 1; break;
        default: t = (k->brg >> 7) & 1; break;
        }
    if (t)
        k->pc = (uint16) ((k->pc & 06000) | ((ir >> 3) & 01400) | r);
    return;
    }
if (alu)
    k->c = (uint8) cc;
k->z = (r == 0377);
switch (dst) {
    case 0:                                             /* nowhere */
        break;
    case 1:
        k->brg = (uint8) r;
        break;
    case 2:
        kms_obuss (k, rn, r);
        break;
    case 3:                                             /* BRG, shifted right */
        k->brg = (uint8) ((k->brg >> 1) | ((r & 1) << 7));
        break;
    case 4:
        kms_obus (k, rn, r);
        break;
    case 5:
        k->dmem[k->mar & CMASK] = (uint8) r;
        break;
    case 7:
        k->brg = (uint8) r;
    case 6:
        k->sp[rn] = (uint8) r;
        break;
        }
switch ((ir >> 11) & 3) {
    case 1:                                             /* MAR high */
        k->mar = (uint16) ((k->mar & 0377) | ((r << 8) & CMASK));
        break;
    case 2:                                             /* MAR low */
        k->mar = (uint16) ((k->mar & ~0377) | r);
        break;
    case 3:
        k->mar = (uint16) ((k->mar & (CMASK + 1)) | ((k->mar & CMASK) + 1));
        k->mar &= (CMASK << 1) | 1;
        break;
        }
}

static void kms_tick (KMS *k)                           /* time of one instruction */
{
k->uins++;
if (k->nprw && (--k->nprw == 0) && (k->npr & NPR_RQ))
    kms_npr (k);
if (k->clrw && (--k->clrw == 0)) {
    if (!k->ardy)
        m8_ax (k);
    k->oclr = k->iclr = 0;
    }
}

/* Service: a number of microinstructions.  While nothing happens the board
   works at its real speed, a millisecond at a time. */

static t_stat kms_svc (UNIT *uptr)
{
int32 u = (int32) (uptr - kms_unit) - KMS_UCTL, i, n;
KMS *k = &kms_ctl[u];
int32 wait = KMS_CPUWAIT;
t_bool lazy = (k->busy <= 0);

if (!(k->hw1 & M_RUN) && lazy)
    return SCPE_OK;
if (lazy)
    n = KMS_UIPS / 1000;
else if (kms_ucode)
    n = kms_ucode * KMS_CPUWAIT;
else {                                                  /* real speed */
    double ips = sim_timer_inst_per_sec ();

    wait = (int32) (ips * (KMS_RUNUS / 1000000.0));
    if (wait < KMS_CPUWAIT)
        wait = KMS_CPUWAIT;
    kms_part[u] += ((double) wait * KMS_UIPS) / ips;
    if (kms_part[u] > KMS_UIPS / 1000)
        kms_part[u] = KMS_UIPS / 1000;
    n = (int32) kms_part[u];
    n = n - (n % KMS_BATCH);
    kms_part[u] -= n;
    }
for (; n > 0; n = n - KMS_BATCH) {
    if (k->hw1 & M_RUN) {
        for (i = 0; i < KMS_BATCH; i++) {
            kms_exec (k, (k->hw1 & M_ROMI) ? k->mir : k->cram[k->pc]);
            kms_tick (k);
            }
        }
    else {
        for (i = 0; i < KMS_BATCH; i++)
            kms_tick (k);
        }
    if (NLINES)
        kms_clocks (k, KMS_BATCH);
    }
if (k->busy > 0)
    k->busy--;
if (k->busy > 0)
    sim_activate (uptr, wait);
else
    sim_activate_after (uptr, 1000);
return SCPE_OK;
}

static void kms_wake (KMS *k)                           /* full speed */
{
UNIT *uptr = &kms_unit[KMS_UCTL + KNUM (k)];

k->busy = KMS_LAZY;
if (!sim_is_active (uptr) || (sim_activate_time (uptr) > KMS_CPUWAIT))
    sim_activate_abs (uptr, KMS_CPUWAIT);
}

/* Master clear: microprocessor and line unit */

static void kms_mclr (KMS *k)
{
int32 i;

k->pc = k->mar = k->mpc = k->mmar = k->mad = k->mir = 0;
k->pcr = k->brg = k->c = k->z = 0;
k->npr = k->misc = 0;
k->nprw = 0;
k->pclk = 0;
if (kms_model == MOD_P)
    m8_reset (k);
else {
    k->dline = k->dsel = 0;
    for (i = 0; i < KMS_NLN; i++) {
        LINE *l = &k->ln[i];

        u_reset (&l->u);
        l->u.tena = l->u.rena = 0;
        l->clock = CLK_MODEM;
        l->ms = l->ck = 0;
        wire_reset (l);
        }
    }
kms_irq ();
}

/* Maintenance register, written by the host */

static void kms_maint (KMS *k, int32 d)
{
int32 old = k->hw1, rise = d & ~old;

k->hw1 = (uint8) d;
if (d & M_MCLR) {
    k->hw1 = k->csr[1] = M_MCLR;                        /* clears the other bits, too */
    kms_mclr (k);
    return;
    }
if (d & M_ROMI) {
    if (rise & M_ROMI) {
        k->mpc = k->pc | (k->c ? 040000 : 0) | (k->z ? 0100000 : 0);
        k->mmar = k->mar;
        }
    }
if (rise & M_CWR)
    k->cram[k->mad & CMASK] = k->mir;
if ((d & M_STEP) && !(d & M_RUN)) {                     /* every time it is written */
    int32 i;

    kms_exec (k, (d & M_ROMI) ? k->mir : k->cram[k->pc]);
    for (i = 0; i < 12; i++)                            /* what it started goes on */
        kms_tick (k);
    if (kms_model == MOD_P)
        m8_feed (k);
    }
if (((old ^ d) & M_STEPLU) && !(d & M_RUN) && (kms_model == MOD_P) && P_LOOP (k))
    kms_clock (k, 0, (d & M_STEPLU) ? 1 : 2);
}

/* DM11-BA modem control */

static void dm_scan (KMS *k)                            /* look at all lines */
{
int32 i, n, in, chg;

if (kms_model != MOD_B)
    return;
for (i = 0; i < KMS_NLN; i++) {
    k->ln[i].dtr = (k->dmls[i] & LS_DTR) != 0;
    k->ln[i].rts = (k->dmls[i] & LS_RTS) != 0;
    }
if (!(k->dmcsr & (DM_SCAN | DM_STEP)) || (k->dmcsr & DM_DONE))
    return;
for (i = 0; i < ((k->dmcsr & DM_STEP) ? 1 : KMS_NLN); i++) {
    n = ((k->dmcsr & DM_LINE) + 1) & DM_LINE;
    k->dmcsr = (uint16) ((k->dmcsr & ~DM_LINE) | n);
    in = (k->dmcsr & DM_MM) ? LS_IN : kms_modem (k, n);
    if (!(k->dmls[n] & LS_LE))
        in = 0;
    chg = in ^ k->dmst[n];
    k->dmst[n] = (uint8) in;
    if (chg & LS_IN) {
        k->dmcsr = (uint16) ((k->dmcsr & ~DM_FLAGS) | DM_DONE |
            ((chg & LS_DSR) ? DM_DSR : 0) | ((chg & LS_CTS) ? DM_CTS : 0) |
            ((chg & LS_CAR) ? DM_CAR : 0) | ((chg & LS_RING) ? DM_RING : 0));
        sim_debug (DBG_MDM, &kms_dev, "KMS%d: modem change, line %d, CSR %06o, status %03o\n", KNUM (k), n, k->dmcsr, in);
        if (k->dmcsr & DM_IE)
            k->dmirq = 1;
        break;
        }
    }
k->dmcsr &= ~DM_STEP;
kms_irq ();
}

static int32 dm_rd (KMS *k, int32 reg)
{
int32 n = k->dmcsr & DM_LINE;

if (reg == 0)
    return k->dmcsr | (((k->dmcsr & (DM_SCAN | DM_DONE)) == DM_SCAN) ? DM_BUSY : 0);
return k->dmls[n] | ((k->dmls[n] & LS_LE) ? ((k->dmcsr & DM_MM) ? LS_IN : kms_modem (k, n)) : 0);
}

static void dm_wr (KMS *k, int32 reg, int32 d)
{
int32 old = k->dmcsr;

if (reg) {
    k->dmls[old & DM_LINE] = (uint8) (d & LS_RW);
    sim_debug (DBG_MDM, &kms_dev, "KMS%d: line %d, line status written %03o\n", KNUM (k), old & DM_LINE, d);
    }
else {
    if (d & DM_CLRM)
        memset (k->dmls, 0, sizeof (k->dmls));
    if (d & DM_CLRS) {
        memset (k->dmst, 0, sizeof (k->dmst));
        k->dmcsr = 0;
        k->dmirq = 0;
        dm_scan (k);
        kms_irq ();
        return;
        }
    k->dmcsr = (uint16) ((d & (DM_RW | DM_STEP)) | (old & DM_FLAGS & ((d & DM_DONE) ? ~0 : 0)) | (d & old & DM_DONE));
    if (!(k->dmcsr & DM_IE) || !(k->dmcsr & DM_DONE))
        k->dmirq = 0;
    else if (!(old & DM_IE))
        k->dmirq = 1;
    }
dm_scan (k);
kms_irq ();
}

/* Unibus registers */

static t_stat kms_rd (int32 *data, int32 PA, int32 access)
{
int32 u = ((PA - kms_dib.ba) & IOPAGEMASK) / IOLN_KMS, reg = PA & (IOLN_KMS - 2);
KMS *k;

if ((u < 0) || (u >= kms_num))
    return SCPE_NXM;
k = &kms_ctl[u];
if (reg >= 010) {
    if ((kms_model != MOD_B) || (reg >= 014))
        return SCPE_NXM;
    *data = dm_rd (k, reg - 010);
    }
else {
    *data = k->csr[reg] | (k->csr[reg + 1] << 8);
    if ((reg >= 4) && (k->hw1 & M_ROMO) && !(k->hw1 & M_RUN))
        *data = (k->hw1 & M_ROMI) ? k->mir : k->cram[k->mad & CMASK];
    }
sim_debug (DBG_REG, &kms_dev, "KMS%d: +%02o read %06o\n", u, reg, *data);
return SCPE_OK;
}

static t_stat kms_wr (int32 data, int32 PA, int32 access)
{
int32 u = ((PA - kms_dib.ba) & IOPAGEMASK) / IOLN_KMS, reg = PA & (IOLN_KMS - 1);
KMS *k;

if ((u < 0) || (u >= kms_num))
    return SCPE_NXM;
k = &kms_ctl[u];
sim_debug (DBG_REG, &kms_dev, "KMS%d: +%02o written %06o%s\n", u, reg, data, (access == WRITEB) ? " (byte)" : "");
if (reg >= 010) {
    if ((kms_model != MOD_B) || (reg >= 014))
        return SCPE_NXM;
    if (access == WRITEB) {
        int32 old = (reg & 2) ? k->dmls[k->dmcsr & DM_LINE] : k->dmcsr;

        data = (reg & 1) ? ((data & 0377) << 8) | (old & 0377) : (old & 0177400) | (data & 0377);
        }
    dm_wr (k, (reg - 010) & 2, data & 0177777);
    return SCPE_OK;
    }
if (access == WRITEB)
    k->csr[reg] = (uint8) data;
else {
    reg &= 06;
    k->csr[reg] = data & 0377;
    k->csr[reg + 1] = (data >> 8) & 0377;
    }
if ((reg & 06) == 4)
    k->mad = k->csr[4] | (k->csr[5] << 8);
else if ((reg & 06) == 6) {
    k->mir = k->csr[6] | (k->csr[7] << 8);
    if ((kms_model != MOD_KA) && ((k->hw1 & (M_RUN | M_ROMO | M_ROMI)) == M_ROMO))
        k->cram[k->mad & CMASK] = k->mir;               /* the M8206 needs no CRAM WRITE */
    }
else if ((reg == 1) || ((reg == 0) && (access != WRITEB)))
    kms_maint (k, k->csr[1]);
kms_wake (k);
return SCPE_OK;
}

/* Interrupts: the KMC11 comes before its DM11-BA */

static void kms_irq (void)
{
int32 i;

kms_ipend = FALSE;
for (i = 0; i < kms_num; i++) {
    if ((kms_ctl[i].misc & MSC_BRQ) || kms_ctl[i].dmirq) {
        kms_ipend = TRUE;
        SET_INT (KMS);
        return;
        }
    }
KMS_CLR_INT;
}

static int32 kms_inta (void)
{
int32 i, vec = 0;

for (i = 0; (i < kms_num) && (vec == 0); i++) {
    KMS *k = &kms_ctl[i];

    if (k->misc & MSC_BRQ) {
        k->misc &= ~MSC_BRQ;
        vec = kms_dib.vec + (i * KMS_VSTEP) + ((k->misc & MSC_XX4) ? 4 : 0);
        }
    else if (k->dmirq) {
        k->dmirq = 0;
        vec = kms_dib.vec + (i * KMS_VSTEP) + 010;
        }
    }
if (vec)
    sim_debug (DBG_INT, &kms_dev, "KMS%d: interrupt, vector %03o\n", i - 1, vec);
kms_irq ();
return vec;
}

#if !defined (VM_VAX)
int32 kms_pcl_inta (void)                               /* shared with the PCL11-B */
{
int32 vec = pcl_shared_inta ();

if (vec == 0)
    return kms_inta ();
if (kms_ipend)                                          /* ours still waits */
    SET_INT (KMS);
return vec;
}
#endif

/* Network */

static t_stat kms_poll_svc (UNIT *uptr)
{
int32 i, l, conn = 0;

kms_polls++;
l = tmxr_poll_conn (&kms_desc);
if (l >= 0) {
    kms_ldsc[l].rcve = 1;
    sim_debug (DBG_FRM, &kms_dev, "line %d: connected\n", l);
    }
tmxr_poll_rx (&kms_desc);
tmxr_poll_tx (&kms_desc);
for (i = 0; i < KMS_LINES; i++) {
    if (!kms_ldsc[i].conn)
        continue;
    conn++;
    kms_ldsc[i].rcve = 1;
    if (tmxr_rqln (&kms_ldsc[i])) {                     /* something came */
        KMS *k = &kms_ctl[(kms_model == MOD_P) ? i & (KMS_MAXC - 1) : i / KMS_NLN];

        if (k->hw1 & M_RUN)
            kms_wake (k);
        }
    }
for (i = 0; i < kms_num; i++)
    dm_scan (&kms_ctl[i]);
if (conn)
    sim_activate_after (uptr, 2000);
else
    sim_clock_coschedule (uptr, tmxr_poll);
return SCPE_OK;
}

static t_stat kms_attach (UNIT *uptr, CONST char *cptr)
{
int32 ln = (int32) (uptr - kms_unit);
char s[CBUFSIZE];
t_stat r;

if (!cptr || !*cptr)
    return SCPE_ARG;
if ((ln >= KMS_LINES) || (uptr->flags & UNIT_DIS))
    return SCPE_NOATT;
sprintf (s, "Line=%d,%.*s", ln, (int) sizeof (s) - 20, cptr);
r = tmxr_open_master (&kms_desc, s);
free (uptr->filename);
uptr->filename = tmxr_line_attach_string (&kms_ldsc[ln]);
if (r != SCPE_OK)
    return r;
uptr->flags |= UNIT_ATT;
sim_activate_after (&kms_unit[KMS_UPOLL], 100000);
return SCPE_OK;
}

static t_stat kms_detach (UNIT *uptr)
{
int32 ln = (int32) (uptr - kms_unit), i, n = 0;
t_stat r;

if (!(uptr->flags & UNIT_ATT))
    return SCPE_OK;
uptr->flags &= ~UNIT_ATT;
r = tmxr_detach_ln (&kms_ldsc[ln]);
free (uptr->filename);
uptr->filename = NULL;
for (i = 0; i < KMS_LINES; i++)
    n += (kms_unit[i].flags & UNIT_ATT) != 0;
if (n == 0)
    sim_cancel (&kms_unit[KMS_UPOLL]);
return r;
}

/* Reset: Unibus INIT */

static void kms_units (void)                            /* which units exist */
{
int32 i, n = kms_num * ((kms_model == MOD_P) ? 1 : ((kms_model == MOD_B) ? KMS_NLN : 0));

for (i = 0; i < KMS_LINES; i++) {
    if (i < n)
        kms_unit[i].flags &= ~UNIT_DIS;
    else
        kms_unit[i].flags |= UNIT_DIS;
    }
}

static t_stat kms_reset (DEVICE *dptr)
{
static t_bool first = TRUE;
static const UNIT line = { UDATA (NULL, UNIT_ATTABLE, 0) };
static const UNIT ctl = { UDATA (&kms_svc, UNIT_IDLE | UNIT_DIS, 0) };
static const UNIT poll = { UDATA (&kms_poll_svc, UNIT_IDLE | UNIT_DIS, 0) };
int32 i, att = 0;

if (first) {
    first = FALSE;
    for (i = 0; i < KMS_LINES; i++) {
        kms_unit[i] = line;
        kms_speed[i] = KMS_DEFSPD;
        }
    for (i = 0; i < KMS_MAXC; i++)
        kms_unit[KMS_UCTL + i] = ctl;
    kms_unit[KMS_UPOLL] = poll;
    kms_units ();
    kms_desc.packet = TRUE;
    kms_desc.buffered = 16384;
    }
kms_desc.notelnet = TRUE;
kms_desc.dptr = &kms_dev;
kms_desc.uptr = &kms_unit[KMS_UPOLL];
for (i = 0; i < KMS_MAXC; i++) {
    KMS *k = &kms_ctl[i];

    k->hw1 = k->csr[1] = 0;
    k->busy = 0;
    kms_mclr (k);
    k->dmcsr = 0;
    k->dmirq = 0;
    memset (k->dmls, 0, sizeof (k->dmls));
    memset (k->dmst, 0, sizeof (k->dmst));
    dm_scan (k);
    sim_cancel (&kms_unit[KMS_UCTL + i]);
    }
kms_irq ();
for (i = 0; i < KMS_LINES; i++)
    att += (kms_unit[i].flags & UNIT_ATT) != 0;
sim_cancel (&kms_unit[KMS_UPOLL]);
if (att)
    sim_activate_after (&kms_unit[KMS_UPOLL], 100000);
return auto_config (dptr->name, (dptr->flags & DEV_DIS) ? 0 : kms_num);
}

/* SET and SHOW */

static t_bool kms_inuse (void)                          /* a line attached? */
{
int32 i;

for (i = 0; i < KMS_LINES; i++)
    if (kms_unit[i].flags & UNIT_ATT)
        return TRUE;
return FALSE;
}

static t_stat kms_set_num (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 n;
t_stat r;

if (cptr == NULL)
    return SCPE_ARG;
n = (int32) get_uint (cptr, 10, KMS_MAXC, &r);
if ((r != SCPE_OK) || (n < 1))
    return SCPE_ARG;
if (kms_inuse ())
    return sim_messagef (SCPE_ALATT, "Detach the lines first\n");
kms_num = n;
kms_dib.lnt = n * IOLN_KMS;
kms_units ();
return kms_reset (&kms_dev);
}

static t_stat kms_show_num (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
fprintf (st, "devices=%d", kms_num);
return SCPE_OK;
}

static t_stat kms_set_model (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 i;

if (cptr == NULL)
    return SCPE_ARG;
for (i = 0; i < (int32) (sizeof (kms_models) / sizeof (kms_models[0])); i++) {
    if (sim_strcasecmp (cptr, kms_models[i]) == 0) {
        if (kms_inuse ())
            return sim_messagef (SCPE_ALATT, "Detach the lines first\n");
        kms_model = i;
        kms_units ();
        return kms_reset (&kms_dev);
        }
    }
return sim_messagef (SCPE_ARG, "The models are KMS11-P, KMS11-B, KMC11-A and KMC11-B\n");
}

static t_stat kms_show_model (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
fprintf (st, "model=%s", kms_models[kms_model]);
return SCPE_OK;
}

static t_stat kms_set_ucode (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 n;
t_stat r;

if (cptr == NULL)
    return SCPE_ARG;
if (sim_strcasecmp (cptr, "REAL") == 0) {
    kms_ucode = 0;
    return SCPE_OK;
    }
n = (int32) get_uint (cptr, 10, 20, &r);
if ((r != SCPE_OK) || (n < 1))
    return SCPE_ARG;
kms_ucode = n;
return SCPE_OK;
}

static t_stat kms_show_ucode (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
if (kms_ucode)
    fprintf (st, "ucode=%d", kms_ucode);
else
    fprintf (st, "ucode=real");
return SCPE_OK;
}

static t_stat kms_set_timer (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
if (cptr == NULL)
    return SCPE_ARG;
if (sim_strcasecmp (cptr, "115MS") == 0)
    kms_timer = 0;
else if (sim_strcasecmp (cptr, "75US") == 0)
    kms_timer = 1;
else return SCPE_ARG;
return SCPE_OK;
}

static t_stat kms_show_timer (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
fprintf (st, "timer=%s", kms_timer ? "75us" : "115ms");
return SCPE_OK;
}

static t_stat kms_set_speed (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 n, ln = (int32) (uptr - kms_unit);
t_stat r;

if ((cptr == NULL) || (ln < 0) || (ln >= KMS_LINES))
    return SCPE_ARG;
n = (int32) get_uint (cptr, 10, 1000000, &r);
if ((r != SCPE_OK) || (n < 300))
    return sim_messagef (SCPE_ARG, "The speed is 300 to 1000000 bits per second\n");
kms_speed[ln] = n;
return SCPE_OK;
}

static t_stat kms_show_speed (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 ln = (int32) (uptr - kms_unit);

if (ln < KMS_LINES)
    fprintf (st, "speed=%d", kms_speed[ln]);
return SCPE_OK;
}

static t_stat kms_set_plug (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 ln = (int32) (uptr - kms_unit);

if (cptr || (ln < 0) || (ln >= KMS_LINES))
    return SCPE_ARG;
if (val && (uptr->flags & UNIT_ATT))
    return sim_messagef (SCPE_ALATT, "Detach the line first\n");
kms_plug[ln] = (uint8) val;
return SCPE_OK;
}

static t_stat kms_show_plug (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 ln = (int32) (uptr - kms_unit);

if (ln < KMS_LINES)
    fprintf (st, "%s", kms_plug[ln] ? "loopback connector" : "no loopback connector");
return SCPE_OK;
}

static t_stat kms_show_vec (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
return show_vec (st, uptr, ((kms_num - 1) * (KMS_VSTEP / 4)) + KMS_NVEC, desc);
}

static const char *kms_description (DEVICE *dptr)
{
return "KMS11 synchronous communications processor";
}

static t_stat kms_help_attach (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "A line is connected to a line of another simulator, point to point:\n\n");
fprintf (st, "   ATTACH KMSn port,Connect=host:port     listens and connects\n");
fprintf (st, "   ATTACH KMSn port,UDP,Connect=host:port the same with UDP\n");
fprintf (st, "   ATTACH KMSn Connect=host:port          connects\n");
fprintf (st, "   ATTACH KMSn port                       listens\n");
fprintf (st, "   DETACH KMSn\n\n");
fprintf (st, "The other end can be a KMS11, or a DUP11 or DPV11 that uses the same\n");
fprintf (st, "protocol.  An attached line has a modem that is switched on: clock and data\n");
fprintf (st, "set ready are there at once, the carrier while the line is connected.  UDP is\n");
fprintf (st, "for bit oriented protocols only.\n\n");
return SCPE_OK;
}

static t_stat kms_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "KMS11 Synchronous Communications Processor (KMS)\n\n");
fprintf (st, "The KMS11 is a KMC11 microprocessor with a synchronous line unit.  Software\n");
fprintf (st, "loads its microcode, which does the line protocol (HDLC, LAPB, BISYNC,\n");
fprintf (st, "DDCMP ...).  The simulator executes that microcode; it has none of its own,\n");
fprintf (st, "so the device does nothing until a driver or program has loaded some.\n\n");
fprintf (st, "   SET KMS MODEL=KMS11-P      one line: KMC11-B (M8206), M8203 (default)\n");
fprintf (st, "   SET KMS MODEL=KMS11-B      KMS11-BD, -BE, eight lines: KMC11-B (M8206),\n");
fprintf (st, "                              DMS11-DA line unit, DM11-BA modem control\n");
fprintf (st, "   SET KMS MODEL=KMC11-A      microprocessor M8200 alone, 1K memories\n");
fprintf (st, "   SET KMS MODEL=KMC11-B      microprocessor M8206 alone, 4K memories\n");
fprintf (st, "   SET KMS DEVICES=n          number of KMS11s, 1 to 4\n\n");
fprintf (st, "The model is the same for all.  Units are lines: with the KMS11-P KMSn is\n");
fprintf (st, "the line of the KMS11 number n; with the KMS11-B KMS0 to KMS7 are the lines\n");
fprintf (st, "of the first one, KMS8 to KMS15 those of the second one, and so on.\n\n");
fprintf (st, "Each KMS11 has 20 (octal) bytes of Unibus addresses and three vectors: two\n");
fprintf (st, "of the KMC11 and that of the DM11-BA.  Address and vectors are floating.\n\n");
fprintf (st, "Settings of a line:\n\n");
fprintf (st, "   SET KMSn SPEED=n           bits per second, 300 to 1000000 (default\n");
fprintf (st, "                              56000), in relation to the microprocessor\n");
fprintf (st, "   SET KMSn LOOPBACK          test connector instead of a modem\n");
fprintf (st, "   SET KMSn NOLOOPBACK        no test connector (default)\n\n");
fprintf (st, "The microprocessor works at the speed of the real one, 5.5 million\n");
fprintf (st, "instructions per second, and so do its timers and the lines.  A number of\n");
fprintf (st, "instructions for each instruction of the CPU can be set instead; the bit\n");
fprintf (st, "clock of the lines follows it, so a higher number makes the lines faster:\n\n");
fprintf (st, "   SET KMS UCODE=REAL         real speed (default)\n");
fprintf (st, "   SET KMS UCODE=n            1 to 20\n\n");
fprintf (st, "The program timer of the M8206 has a switch (E82-8):\n\n");
fprintf (st, "   SET KMS TIMER=115MS        115 milliseconds (default)\n");
fprintf (st, "   SET KMS TIMER=75US         75 microseconds\n\n");
kms_help_attach (st, dptr, uptr, flag, cptr);
fprint_set_help (st, dptr);
fprint_show_help (st, dptr);
fprint_reg_help (st, dptr);
return SCPE_OK;
}
