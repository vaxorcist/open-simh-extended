/* vax8800_stddev.c: VAX 8800 family console interface and clocks

   Copyright (c) 2026, Ulli (open-simh-extended); written by Claude
   This module incorporates code from SimH, Copyright (c) 1998-2012,
   Robert M Supnik (vax780_stddev.c)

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
   ROBERT M SUPNIK BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
   IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
   CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

   Except as contained in this notice, the name of Robert M Supnik shall not be
   used in advertising or otherwise to promote the sale, use or other dealings
   in this Software without prior written authorization from Robert M Supnik.

   tti          console terminal input (RXCS/RXDB)
   tto          console terminal output (TXCS/TXDB)
   cs           console block storage CSA1-CSA3 (the console's Logical
                Block Server)
   todr         time of year clock (kept by the console)
   tmr          interval timer

   24-Dec-2026  Ulli    SAVE/RESTORE of the secondaries' console registers
                        (hidden C_ registers of TMR1)
   23-Dec-2026  Ulli    MP=PROCESSES (vax_mp.c): the secondaries' console
                        interrupt flags through tti1_ip/tto1_ip (shared
                        between the CPU processes), their interval timers
                        (TMR1 units, registers) run in their processes
   19-Dec-2026  Ulli    HELP CS and SHOW CS: on the 8810-8840 VMS uses only
                        CSA3 (CS2), SYSGEN CONNECT CONSOLE connects only it
   19-Dec-2026  Ulli    START/CPU n (comm function 14+n) starts the CPU with
                        the number n (SET CPU PRIMARY: cpu_ctx_of)
   18-Dec-2026  Ulli    VAX 8820-8840: the secondaries' console registers
                        and interval timers per CPU (CPUs 1-3, TMR1 units
                        0-2); comm function 14 + n boots CPU n; the
                        configuration word <3:0> CPUs, <7:6> primary
   17-Dec-2026  Ulli    First version (docs/VAX8800_plan.md phases 2 and 5)

   The VAX 8800 family's CPUs talk to their console (a PRO-380 with P/OS)
   through the standard console registers with an ID field in RXDB/TXDB
   <11:8> (docs/VAX8800_console_design.md):

   TXDB<11:8> = 0       ->      console terminal output (OPA0)
   TXDB<11:8> = 1/4/2   ->      data for CSA1/CSA2/CSA3
   TXDB<11:8> = 3, 6    ->      local/remote console terminal channel
   TXDB<11:8> = 9       ->      console block storage command, LBN bytes
   TXDB<11:8> = D       ->      time of year bytes (after F09)
   TXDB<11:8> = F       ->      communication channel function code

   RXDB<11:8> = 0       ->      console terminal input
   RXDB<11:8> = 1/4/2   ->      data from CSA1/CSA2/CSA3
   RXDB<11:8> = 8       ->      console message (status, environment)
   RXDB<11:8> = 9       ->      configuration word (answer to F0D)
   RXDB<11:8> = D       ->      time of year bytes (answer to F08)

   Everything the console sends goes through one queue; the RXDB shows its
   head, the next word follows a moment after the program has read one.
*/

#include "vax_defs.h"
#include "sim_tmxr.h"

/* Terminal definitions */

#define RXCS_RD         (CSR_DONE + CSR_IE)             /* terminal input */
#define RXCS_WR         (CSR_IE)
#define RXDB_ERR        0x8000                          /* error */
#define RXDB_OVR        0x4000                          /* overrun */
#define RXDB_FRM        0x2000                          /* framing error */
#define TXCS_RD         (CSR_DONE + CSR_IE)             /* terminal output */
#define TXCS_WR         (CSR_IE)
#define DB_V_ID         8                               /* ID field */
#define DB_M_ID         0xF
#define DB_GETID(x)     (((x) >> DB_V_ID) & DB_M_ID)
#define  ID_TERM        0x0                             /* console terminal */
#define  ID_CSA1        0x1                             /* CSA1 data */
#define  ID_CSA3        0x2                             /* CSA3 data */
#define  ID_LOCAL       0x3                             /* local console */
#define  ID_CSA2        0x4                             /* CSA2 data */
#define  ID_REMOTE      0x6                             /* remote console */
#define  ID_MSG         0x8                             /* console message (in) */
#define  ID_CSCMD       0x9                             /* CS command (out) */
#define  ID_CONF        0x9                             /* configuration (in) */
#define  ID_TOY         0xD                             /* time of year bytes */
#define  ID_COMM        0xF                             /* comm channel (out) */
#define COMM_SWDN       0x1                             /* software done */
#define COMM_REBOOT     0x2                             /* reboot this CPU */
#define COMM_CLRWS      0x3                             /* clear warm start flag */
#define COMM_CLRCS      0x4                             /* clear cold start flag */
#define COMM_BOOT2ND    0x5                             /* boot the other CPU */
#define COMM_TOYRD      0x8                             /* read TOY */
#define COMM_TOYWR      0x9                             /* write TOY */
#define COMM_GETCONF    0xD                             /* get configuration */
#define COMM_BOOTCPU    0x14                            /* 8810-8840: boot CPU n, */
                                                        /* 14 + n (VMS V5.5
                                                           SYSLOA8PS's START/CPU) */
#define MSG_CSA1        0x10                            /* CSA1 status */
#define MSG_CSA2        0x20                            /* CSA2 status */
#define MSG_CSA3        0x50                            /* CSA3 status */
#define MSG_CS_ERR      0x01                            /* status: error */
#define CONQ_SIZE       1024                            /* console queue */

/* Console block storage (CSA1-CSA3): 512-byte logical blocks */

#define CS_NUMDR        3
#define CS_BLK          512
#define CS_SIZE_FLOPPY  (800 * CS_BLK)                  /* RX50: 800 blocks */
#define CS_IDLE         0                               /* protocol states */
#define CS_LBN          1                               /* LBN bytes coming */
#define CS_WDATA        2                               /* write data coming */
#define CS_START        3                               /* transfer scheduled */

#define CONDEB_TXDB     0x01                            /* debug: TXDB words */
#define CONDEB_RXDB     0x02                            /* debug: RXDB words */
#define CONDEB_COMM     0x04                            /* debug: comm channel */
#define CONDEB_CS       0x08                            /* debug: CSA transfers */

/* Clock definitions */

#define TMR_CSR_ERR     0x80000000                      /* error W1C */
#define TMR_CSR_DON     0x00000080                      /* done W1C */
#define TMR_CSR_IE      0x00000040                      /* int enb RW */
#define TMR_CSR_SGL     0x00000020                      /* single WO */
#define TMR_CSR_XFR     0x00000010                      /* xfer WO */
#define TMR_CSR_RUN     0x00000001                      /* run RW */
#define TMR_CSR_RD      (TMR_CSR_W1C | TMR_CSR_WR)
#define TMR_CSR_W1C     (TMR_CSR_ERR | TMR_CSR_DON)
#define TMR_CSR_WR      (TMR_CSR_IE | TMR_CSR_RUN)
#define TMR_INC         10000                           /* usec/interval */
#define CLK_DELAY       5000                            /* 100 Hz */
#define TMXR_MULT       1                               /* 100 Hz */

static BITFIELD tmr_iccs_bits [] = {
    BIT(RUN),                                   /* Run */
    BITNCF(3),                                  /* unused */
    BIT(XFR),                                   /* Transfer */
    BIT(SGL),                                   /* Single */
    BIT(IE),                                    /* Interrupt Enable */
    BIT(DON),                                   /* Done */
    BITNCF(23),                                 /* unused */
    BIT(ERR),                                   /* Error */
    ENDBITS
    };


/* Console data */

int32 tti_csr = 0;                                      /* control/status */
int32 tti_buf = 0;                                      /* buffer (RXDB) */
int32 tti_int = 0;                                      /* interrupt */
int32 tto_csr = 0;                                      /* control/status */
int32 tto_buf = 0;                                      /* buffer (TXDB) */
int32 tto_int = 0;                                      /* interrupt */
uint16 conq[CONQ_SIZE];                                 /* words to the CPU */
int32 conq_head = 0, conq_cnt = 0;
int32 conq_wait = 20;                                   /* delay between words */
int32 con_warm = 0;                                     /* warm start flag */
int32 con_cold = 0;                                     /* cold start flag */
int32 con_reboot = 0;                                   /* reboot requested (F02) */
int32 con_toy_cnt = -1;                                 /* TOY bytes expected */
uint32 con_toy_val = 0;                                 /* TOY being written */
int32 con_unk_comm = 0;                                 /* last unknown comm code */

int32 tmr_iccs = 0;                                     /* interval timer csr */
uint32 tmr_icr = 0;                                     /* curr interval */
uint32 tmr_nicr = 0;                                    /* next interval */
uint32 tmr_inc = 0;                                     /* timer increment */
int32 tmr_int = 0;                                      /* interrupt */
int32 clk_tps = 100;                                    /* ticks/second */
int32 tmxr_poll = CLK_DELAY * TMXR_MULT;                /* term mux poll */
int32 tmr_poll = CLK_DELAY;                             /* pgm timer poll */
struct todr_battery_info {
    uint32 toy_gmtbase;                                 /* GMT base of set value */
    uint32 toy_gmtbasemsec;                             /* The milliseconds of the set value */
    uint32 toy_endian_plus2;                            /* 2 -> Big Endian, 3 -> Little Endian, invalid otherwise */
    };
typedef struct todr_battery_info TOY;

int32 cs_state = CS_IDLE;                               /* CSA protocol state */
int32 cs_drv = 0;                                       /* device 0-2 (CSA1-3) */
int32 cs_write = 0;                                     /* write command */
int32 cs_nlbn = 0;                                      /* LBN bytes received */
uint32 cs_lbn = 0;                                      /* logical block */
int32 cs_bptr = 0;                                      /* data buffer pointer */
int32 cs_lbnwait = 200;                                 /* wait for more LBN bytes */
int32 cs_xwait = 100;                                   /* transfer time */
uint8 cs_buf[CS_BLK];                                   /* block buffer */
static const int32 cs_data_id[CS_NUMDR] = { ID_CSA1, ID_CSA2, ID_CSA3 };
static const int32 cs_msg[CS_NUMDR] = { MSG_CSA1, MSG_CSA2, MSG_CSA3 };

t_stat tti_svc (UNIT *uptr);
t_stat tto_svc (UNIT *uptr);
t_stat conq_svc (UNIT *uptr);
t_stat tmr_svc (UNIT *uptr);
t_stat clk_svc (UNIT *uptr);
t_stat cs_svc (UNIT *uptr);
t_stat tti_reset (DEVICE *dptr);
t_stat tto_reset (DEVICE *dptr);
t_stat clk_reset (DEVICE *dptr);
t_stat cs_reset (DEVICE *dptr);
t_stat cs_attach (UNIT *uptr, CONST char *cptr);
t_stat cs_detach (UNIT *uptr);
t_stat cs_show_size (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
const char *tti_description (DEVICE *dptr);
const char *tto_description (DEVICE *dptr);
const char *clk_description (DEVICE *dptr);
const char *tmr_description (DEVICE *dptr);
const char *cs_description (DEVICE *dptr);
t_stat tti_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
t_stat tto_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
t_stat clk_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
t_stat clk_attach_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
t_stat cs_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
t_stat cs_attach_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
t_stat clk_attach (UNIT *uptr, CONST char *cptr);
t_stat clk_detach (UNIT *uptr);
t_stat tmr_reset (DEVICE *dptr);
int32 icr_rd (void);
int32 todr_rd (void);
void todr_wr (int32 data);
void tmr_sched (uint32 incr);
t_stat todr_resync (void);
t_stat con_wr_txdb (int32 data);
int32 icr1_rd (void);
extern int32 tto1_csr[KA_NUM], tto1_int[KA_NUM];        /* secondaries' console registers */
void conq_put (int32 word);
void conq_next (void);
void con_answer (int32 word);
int32 con_req_cpu = 0;                                  /* CPU of the TXDB word */
int32 rx1_q[KA_NUM][16];                                /* secondaries' RXDB words */
int32 rx1_cnt[KA_NUM] = { 0 };                          /* (index: CPU number) */
int32 rx1_csr[KA_NUM] = { 0 };                          /* RXCS (IE) */
int32 tti1_int[KA_NUM] = { 0 };                         /* receive interrupt */
int32 *tti1_ip = tti1_int;                              /* tti1_int and tto1_int, */
int32 *tto1_ip = tto1_int;                              /* shared by the CPU processes */
                                                        /* (MP=PROCESSES, mp_share) */

extern int32 con_halt (int32 code, int32 cc);
extern int32 con_config_word (void);
extern void cpu_boot_other (void);
extern DEVICE tmr_dev, clk_dev;

DEBTAB con_deb[] = {
    { "TXDB",  CONDEB_TXDB,  "words written to TXDB with an ID (not terminal output)" },
    { "RXDB",  CONDEB_RXDB,  "words the console puts into RXDB (not terminal input)" },
    { "COMM",  CONDEB_COMM,  "communication channel functions" },
    { NULL, 0 }
    };

DEBTAB cs_deb[] = {
    { "CS",    CONDEB_CS,    "console block storage transfers" },
    { NULL, 0 }
    };

/* TTI data structures

   tti_dev      TTI device descriptor
   tti_unit     TTI units: 0 keyboard poll, 1 console queue
   tti_reg      TTI register list
*/

UNIT tti_unit[] = {
    { UDATA (&tti_svc, UNIT_IDLE|TT_MODE_8B, 0), TMLN_SPD_9600_BPS },
    { UDATA (&conq_svc, UNIT_DIS, 0) }
    };

REG tti_reg[] = {
    { HRDATAD (RXDB,       tti_buf,         16, "last data item processed") },
    { HRDATAD (RXCS,       tti_csr,         16, "control/status register") },
    { FLDATAD (INT,        tti_int,          0, "interrupt pending flag") },
    { FLDATAD (DONE,       tti_csr, CSR_V_DONE, "device done flag (CSR<7>)") },
    { FLDATAD (IE,         tti_csr,   CSR_V_IE, "interrupt enable flag (CSR<6>)") },
    { DRDATAD (POS,   tti_unit[0].pos, T_ADDR_W, "number of characters input"), PV_LEFT },
    { DRDATAD (TIME, tti_unit[0].wait,      24, "input polling interval"), PV_LEFT },
    { DRDATAD (QWAIT,     conq_wait,        24, "delay between two console words"), PV_LEFT },
    { DRDATAD (QCOUNT,     conq_cnt,        16, "words waiting for the CPU"), PV_LEFT + REG_RO },
    { BRDATAD (QUEUE,          conq, 16, 16, CONQ_SIZE, "console words queue (from QHEAD)"), REG_HRO },
    { DRDATA  (QHEAD,     conq_head,        16), REG_HRO },
    { FLDATAD (WARMFLAG,   con_warm,         0, "console warm start flag") },
    { FLDATAD (COLDFLAG,   con_cold,         0, "console cold start flag") },
    { FLDATAD (REBOOT,   con_reboot,         0, "reboot requested by the CPU (F02)") },
    { HRDATAD (UNKCOMM, con_unk_comm,        8, "last unknown comm channel code") },
    { NULL }
    };

MTAB tti_mod[] = {
    { TT_MODE,  TT_MODE_7B, "7b", "7B",     NULL, NULL,      NULL, "Set 7 bit mode" },
    { TT_MODE,  TT_MODE_8B, "8b", "8B",     NULL, NULL,      NULL, "Set 8 bit mode" },
    { 0 }
    };

DEVICE tti_dev = {
    "TTI", tti_unit, tti_reg, tti_mod,
    2, 10, 31, 1, 16, 8,
    NULL, NULL, &tti_reset,
    NULL, NULL, NULL,
    NULL, DEV_DEBUG, 0, con_deb, NULL, NULL, &tti_help, NULL, NULL,
    &tti_description
    };

/* TTO data structures */

UNIT tto_unit = { UDATA (&tto_svc, TT_MODE_8B, 0), SERIAL_OUT_WAIT };

REG tto_reg[] = {
    { HRDATAD (TXDB,       tto_buf,         16, "last data item processed") },
    { HRDATAD (TXCS,       tto_csr,         16, "control/status register") },
    { FLDATAD (INT,        tto_int,          0, "interrupt pending flag") },
    { FLDATAD (DONE,       tto_csr, CSR_V_DONE, "device done flag (CSR<7>)") },
    { FLDATAD (IE,         tto_csr,   CSR_V_IE, "interrupt enable flag (CSR<6>)") },
    { DRDATAD (POS,   tto_unit.pos,   T_ADDR_W, "number of characters output"), PV_LEFT },
    { DRDATAD (TIME, tto_unit.wait,         24, "time from I/O initiation to interrupt"), PV_LEFT + REG_NZ },
    { NULL }
    };

MTAB tto_mod[] = {
    { TT_MODE,  TT_MODE_7B, "7b", "7B",     NULL, NULL,      NULL, "Set 7 bit mode" },
    { TT_MODE,  TT_MODE_8B, "8b", "8B",     NULL, NULL,      NULL, "Set 8 bit mode" },
    { TT_MODE,  TT_MODE_7P, "7p", "7P",     NULL, NULL,      NULL, "Set 7 bit mode (suppress non printing output)" },
    { 0 }
    };

DEVICE tto_dev = {
    "TTO", &tto_unit, tto_reg, tto_mod,
    1, 10, 31, 1, 16, 8,
    NULL, NULL, &tto_reset,
    NULL, NULL, NULL,
    NULL, 0, 0, NULL, NULL, NULL, &tto_help, NULL, NULL,
    &tto_description
    };

/* Console block storage data structures */

/* No UNIT_FIX: SCP would show CSA3's capacity, 0 until a file is attached,
   as "0MB"; the size is shown by cs_show_size instead (all three units
   alike, so the SHOW lines look the same) */

UNIT cs_unit[] = {
    { UDATA (&cs_svc, UNIT_ATTABLE+UNIT_ROABLE, CS_SIZE_FLOPPY) },
    { UDATA (NULL, UNIT_ATTABLE+UNIT_ROABLE, CS_SIZE_FLOPPY) },
    { UDATA (NULL, UNIT_ATTABLE+UNIT_ROABLE, 0) }
    };

REG cs_reg[] = {
    { DRDATAD (STATE,     cs_state,  4, "protocol state"), REG_RO },
    { DRDATAD (DEVICE,      cs_drv,  2, "device of the transfer (0 = CSA1)"), REG_RO },
    { FLDATAD (WRITE,     cs_write,  0, "write transfer") },
    { HRDATAD (LBN,         cs_lbn, 32, "logical block") },
    { DRDATAD (LBNBYTES,   cs_nlbn,  3, "LBN bytes received") },
    { DRDATAD (BPTR,       cs_bptr, 10, "data buffer pointer") },
    { DRDATAD (LBNTIME, cs_lbnwait, 24, "wait for more LBN bytes (2 or 4)"), PV_LEFT },
    { DRDATAD (XTIME,     cs_xwait, 24, "transfer time"), PV_LEFT },
    { BRDATAD (BUF,         cs_buf, 16, 8, CS_BLK, "block buffer") },
    { NULL }
    };

MTAB cs_mod[] = {
    { MTAB_XTD|MTAB_VUN, 0, "SIZE", NULL,
        NULL, &cs_show_size, NULL, "Display the unit's size (CS2: that of the attached file)" },
    { MTAB_XTD|MTAB_VUN, 0, "write enabled", "WRITEENABLED",
        &set_writelock, &show_writelock,   NULL, "Write enable the unit" },
    { MTAB_XTD|MTAB_VUN, 1, NULL, "LOCKED",
        &set_writelock, NULL,   NULL, "Write lock the unit" },
    { 0 }
    };

DEVICE cs_dev = {
    "CS", cs_unit, cs_reg, cs_mod,
    CS_NUMDR, DEV_RDX, 31, 1, DEV_RDX, 8,
    NULL, NULL, &cs_reset,
    NULL, &cs_attach, &cs_detach,
    NULL, DEV_DEBUG, 0, cs_deb, NULL, NULL, &cs_help, &cs_attach_help, NULL,
    &cs_description
    };

/* Terminal MxPR routines

   rxcs_rd/wr   input control/status
   rxdb_rd      input buffer
   txcs_rd/wr   output control/status
   txdb_wr      output buffer
*/

int32 rxcs_rd (void)
{
return (tti_csr & RXCS_RD);
}

void rxcs_wr (int32 data)
{
if ((data & CSR_IE) == 0)
    tti_int = 0;
else {
    if ((tti_csr & (CSR_DONE + CSR_IE)) == CSR_DONE)
        tti_int = 1;
    }
tti_csr = (tti_csr & ~RXCS_WR) | (data & RXCS_WR);
}

int32 rxdb_rd (void)
{
int32 t = tti_buf;

if (tti_csr & CSR_DONE) {                               /* word pending? */
    tti_csr = tti_csr & ~CSR_DONE;                      /* clr done */
    tti_buf = tti_buf & 0xFFF;                          /* clr errors */
    tti_int = 0;
    if (conq_cnt)                                       /* more queued? */
        sim_activate_abs (&tti_unit[1], conq_wait);
    }
return t;
}

int32 txcs_rd (void)
{
return (tto_csr & TXCS_RD);
}

void txcs_wr (int32 data)
{
if ((data & CSR_IE) == 0)
    tto_int = 0;
else {
    if ((tto_csr & (CSR_DONE + CSR_IE)) == CSR_DONE)
        tto_int = 1;
    }
tto_csr = (tto_csr & ~TXCS_WR) | (data & TXCS_WR);
}

void txdb_wr (int32 data)
{
tto_buf = data & WMASK;                                 /* save data */
tto_csr = tto_csr & ~CSR_DONE;                          /* clear flag */
tto_int = 0;                                            /* clear int */
sim_activate (&tto_unit, tto_unit.wait);                /* done later */
}

/* Console queue: words from the console to the CPU */

void conq_put (int32 word)
{
if (DB_GETID (word) != ID_TERM)
    sim_debug (CONDEB_RXDB, &tti_dev, "RXDB <- %03X\n", word & 0xFFF);
if (conq_cnt >= CONQ_SIZE)                              /* full? lose it */
    return;
conq[(conq_head + conq_cnt) % CONQ_SIZE] = (uint16) word;
conq_cnt = conq_cnt + 1;
if (((tti_csr & CSR_DONE) == 0) && !sim_is_active (&tti_unit[1]))
    sim_activate (&tti_unit[1], conq_wait);
}

/* Next queued word into RXDB, if RXDB is free */

void conq_next (void)
{
if ((tti_csr & CSR_DONE) || (conq_cnt == 0))
    return;
tti_buf = conq[conq_head];
conq_head = (conq_head + 1) % CONQ_SIZE;
conq_cnt = conq_cnt - 1;
tti_csr = tti_csr | CSR_DONE;
if (tti_csr & CSR_IE)
    tti_int = 1;
}

t_stat conq_svc (UNIT *uptr)
{
conq_next ();
return SCPE_OK;
}

/* Terminal input service (poll for character) */

t_stat tti_svc (UNIT *uptr)
{
int32 c;

sim_clock_coschedule (uptr, tmxr_poll);                 /* continue poll */
if (conq_cnt >= (CONQ_SIZE / 2))                        /* console busy? */
    return SCPE_OK;
if ((c = sim_poll_kbd ()) < SCPE_KFLAG)                 /* no char or error? */
    return c;
uptr->pos = uptr->pos + 1;
if (c & SCPE_BREAK)                                     /* break? */
    conq_put (RXDB_ERR | RXDB_FRM);
else
    conq_put (sim_tt_inpcvt (c, TT_GET_MODE (uptr->flags)));
conq_next ();
return SCPE_OK;
}

/* Terminal input reset */

t_stat tti_reset (DEVICE *dptr)
{
tmxr_set_console_units (&tti_unit[0], &tto_unit);
tti_buf = 0;
tti_csr = 0;
tti_int = 0;
conq_head = conq_cnt = 0;
con_toy_cnt = -1;
sim_cancel (&tti_unit[1]);
sim_activate (&tti_unit[0], tmr_poll);
return SCPE_OK;
}

t_stat tti_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "Console Terminal Input (TTI)\n\n");
fprintf (st, "The terminal input (TTI) polls the console keyboard for input.  On the\n");
fprintf (st, "VAX 8800 family everything the console sends to the CPU comes through\n");
fprintf (st, "the RXDB register, with an ID in RXDB<11:8>: terminal input (ID 0), the\n");
fprintf (st, "answers of the console's services (time of year, configuration, console\n");
fprintf (st, "disks) and console messages.  These words wait in a queue; the next one\n");
fprintf (st, "appears QWAIT instructions after the program has read one.\n\n");
fprintf (st, "VMS asks the console for a reboot (communication function F02) and then\n");
fprintf (st, "halts; with SET CPU CONHALT the HALT boots again with the last BOOT command,\n");
fprintf (st, "with SET CPU SIMHALT (the default) the simulator stops.\n\n");
fprintf (st, "SET TTI DEBUG=TXDB;RXDB;COMM traces the words with an ID (not the terminal\n");
fprintf (st, "characters) in both directions and the communication channel functions.\n\n");
fprint_set_help (st, dptr);
fprint_show_help (st, dptr);
fprint_reg_help (st, dptr);
return SCPE_OK;
}

const char *tti_description (DEVICE *dptr)
{
return "console terminal input";
}

/* Terminal output service (output character) */

t_stat tto_svc (UNIT *uptr)
{
int32 c;
t_stat r = SCPE_OK;
int32 id = DB_GETID (tto_buf);

if ((id == ID_TERM) || (id == ID_LOCAL) || (id == ID_REMOTE)) { /* terminal channel? */
    c = sim_tt_outcvt (tto_buf & 0xFF, TT_GET_MODE (uptr->flags));
    if (c >= 0) {
        if ((r = sim_putchar_s (c)) != SCPE_OK) {       /* output; error? */
            sim_activate (uptr, uptr->wait);            /* retry */
            return ((r == SCPE_STALL)? SCPE_OK: r);     /* !stall? report */
            }
        }
    uptr->pos = uptr->pos + 1;
    }
else r = con_wr_txdb (tto_buf);                         /* console function */
tto_csr = tto_csr | CSR_DONE;
if (tto_csr & CSR_IE)
    tto_int = 1;
return r;
}

/* Terminal output reset */

t_stat tto_reset (DEVICE *dptr)
{
int32 i;

for (i = 0; i < KA_NUM; i++) {                          /* the secondaries' */
    rx1_cnt[i] = 0;                                     /* console registers */
    rx1_csr[i] = 0;
    tti1_ip[i] = 0;
    tto1_csr[i] = CSR_DONE;
    tto1_ip[i] = 0;
    }
tto_buf = 0;
tto_csr = CSR_DONE;
tto_int = 0;
sim_cancel (&tto_unit);                                 /* deactivate unit */
return SCPE_OK;
}

t_stat tto_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "Console Terminal Output (TTO)\n\n");
fprintf (st, "The terminal output (TTO) writes to the simulator console.  Words written\n");
fprintf (st, "to TXDB with ID 0 (console terminal), 3 (local console channel) and 6\n");
fprintf (st, "(remote console channel) are printed; the other IDs are console functions\n");
fprintf (st, "(see HELP TTI, HELP CS, HELP TODR).\n\n");
fprint_set_help (st, dptr);
fprint_show_help (st, dptr);
fprint_reg_help (st, dptr);
return SCPE_OK;
}

const char *tto_description (DEVICE *dptr)
{
return "console terminal output";
}

/* The console's side of TXDB words with an ID other than 0 */

t_stat con_wr_txdb (int32 data)
{
int32 id = DB_GETID (data);
int32 dat = data & 0xFF;
int32 i, t;

sim_debug (CONDEB_TXDB, &tti_dev, "TXDB -> %03X\n", data & 0xFFF);
switch (id) {

    case ID_COMM:                                       /* communication channel */
        sim_debug (CONDEB_COMM, &tti_dev, "comm function %02X\n", dat);
        switch (dat) {

        case COMM_SWDN:                                 /* software done: */
            return STOP_SWDN;                           /* stop (as on the 780) */

        case COMM_REBOOT:                               /* reboot request: VMS halts */
            con_reboot = 1;                             /* next; the HALT reboots */
            break;                                      /* with SET CPU CONHALT */

        case COMM_CLRWS:
            con_warm = 0;
            break;

        case COMM_CLRCS:
            con_cold = 0;
            break;

        case COMM_BOOT2ND:                              /* boot the other CPU */
            cpu_boot_other ();
            break;

        case COMM_BOOTCPU: case COMM_BOOTCPU + 1:       /* 8810-8840: boot CPU n */
        case COMM_BOOTCPU + 2: case COMM_BOOTCPU + 3:
            if (MOD_IS_8840 (sys_model)) {              /* n: the CPU number */
                if ((dat - COMM_BOOTCPU) < cpu_count ())
                    cpu_boot_cpu (cpu_ctx_of (dat - COMM_BOOTCPU));
                else sim_debug (CONDEB_COMM, &tti_dev, "boot of CPU %d: no such CPU\n", dat - COMM_BOOTCPU);
                break;
                }
            con_unk_comm = dat;
            sim_debug (CONDEB_COMM, &tti_dev, "comm function %02X not implemented\n", dat);
            break;

        case COMM_TOYRD:                                /* read time of year */
            t = todr_rd ();
            for (i = 0; i < 4; i++)
                con_answer ((ID_TOY << DB_V_ID) | ((t >> (i * 8)) & 0xFF));
            break;

        case COMM_TOYWR:                                /* write time of year */
            con_toy_cnt = 0;
            con_toy_val = 0;
            break;

        case COMM_GETCONF:                              /* configuration */
            con_answer ((ID_CONF << DB_V_ID) | (con_config_word () & 0xFF));
            break;

        default:                                        /* unknown: no action */
            con_unk_comm = dat;
            sim_debug (CONDEB_COMM, &tti_dev, "comm function %02X not implemented\n", dat);
            break;
            }
        break;

    case ID_TOY:                                        /* TOY byte */
        if ((con_toy_cnt >= 0) && (con_toy_cnt < 4)) {
            con_toy_val = con_toy_val | (((uint32) dat) << (con_toy_cnt * 8));
            con_toy_cnt = con_toy_cnt + 1;
            if (con_toy_cnt == 4) {
                todr_wr ((int32) con_toy_val);
                sim_debug (CONDEB_COMM, &tti_dev, "TOY written: %08X\n", con_toy_val);
                con_toy_cnt = -1;
                }
            }
        break;

    case ID_CSCMD:                                      /* console storage */
        if (cs_state == CS_LBN) {                       /* LBN byte? */
            if (cs_nlbn < 4) {
                cs_lbn = cs_lbn | (((uint32) dat) << (cs_nlbn * 8));
                cs_nlbn = cs_nlbn + 1;
                }
            if ((cs_nlbn == 2) && !cs_write)            /* read: 2 or 4 bytes */
                sim_activate_abs (&cs_unit[0], cs_lbnwait);
            else if ((cs_nlbn == 4) && !cs_write) {
                cs_state = CS_START;
                sim_activate_abs (&cs_unit[0], cs_xwait);
                }
            else if ((cs_nlbn == 4) && cs_write) {
                cs_state = CS_WDATA;
                cs_bptr = 0;
                }
            break;
            }
        cs_drv = (dat >> 4) & 0xF;                      /* new command */
        cs_write = dat & 1;
        cs_lbn = 0;
        cs_nlbn = 0;
        cs_bptr = 0;
        sim_cancel (&cs_unit[0]);
        if (cs_drv >= CS_NUMDR) {                       /* no such device */
            cs_state = CS_IDLE;
            conq_put ((ID_MSG << DB_V_ID) | MSG_CS_ERR);
            break;
            }
        cs_state = CS_LBN;
        break;

    case ID_CSA1: case ID_CSA2: case ID_CSA3:           /* write data */
        if ((cs_drv < CS_NUMDR) && (id == cs_data_id[cs_drv]) && cs_write &&
            ((cs_state == CS_LBN) || (cs_state == CS_WDATA))) {
            cs_state = CS_WDATA;                        /* (LBN of 2 bytes) */
            cs_buf[cs_bptr++] = (uint8) dat;
            if (cs_bptr >= CS_BLK) {
                cs_state = CS_START;
                sim_activate_abs (&cs_unit[0], cs_xwait);
                }
            }
        break;

    default:                                            /* others: ignored */
        break;
        }
return SCPE_OK;
}

/* Console block storage: start or finish a transfer */

t_stat cs_svc (UNIT *uptr)
{
UNIT *up;
int32 i, sts;
uint32 da;

if (cs_state == CS_LBN) {                               /* read with 2 LBN bytes */
    if (cs_nlbn != 2)
        return SCPE_OK;
    cs_state = CS_START;
    }
if (cs_state != CS_START)
    return SCPE_OK;
up = &cs_unit[cs_drv];
da = cs_lbn * CS_BLK;
sts = 0;
if (((up->flags & UNIT_ATT) == 0) ||                    /* no image */
    ((da + CS_BLK) > (uint32) up->capac) ||             /* beyond the end */
    (cs_write && (up->flags & UNIT_WPRT)))              /* write locked */
    sts = MSG_CS_ERR;
else if (sim_fseek (up->fileref, da, SEEK_SET) != 0)
    sts = MSG_CS_ERR;
else if (cs_write) {
    if (sim_fwrite (cs_buf, 1, CS_BLK, up->fileref) != CS_BLK)
        sts = MSG_CS_ERR;
    fflush (up->fileref);
    }
else {
    i = (int32) sim_fread (cs_buf, 1, CS_BLK, up->fileref);
    for (; i < CS_BLK; i++)                             /* fill past EOF */
        cs_buf[i] = 0;
    }
sim_debug (CONDEB_CS, &cs_dev, "CSA%d %s LBN %u (%d LBN bytes)%s\n", cs_drv + 1,
           cs_write ? "write" : "read", cs_lbn, cs_nlbn, sts ? " - error" : "");
conq_put ((ID_MSG << DB_V_ID) | cs_msg[cs_drv] | sts);  /* status message */
if ((sts == 0) && !cs_write) {                          /* read data */
    for (i = 0; i < CS_BLK; i++)
        conq_put ((cs_data_id[cs_drv] << DB_V_ID) | cs_buf[i]);
    }
cs_state = CS_IDLE;
return SCPE_OK;
}

t_stat cs_reset (DEVICE *dptr)
{
cs_state = CS_IDLE;
cs_nlbn = 0;
cs_bptr = 0;
sim_cancel (&cs_unit[0]);
return SCPE_OK;
}

/* Attach: a file of any size; CSA1/CSA2 default to RX50 size, CSA3 is the
   size of its file */

t_stat cs_attach (UNIT *uptr, CONST char *cptr)
{
t_stat r;
t_offset sz;

r = attach_unit (uptr, cptr);
if (r != SCPE_OK)
    return r;
sz = sim_fsize_ex (uptr->fileref);
if (uptr == &cs_unit[2])                                /* CSA3: file size */
    uptr->capac = (t_addr) sz;
else if (sz > (t_offset) uptr->capac)
    uptr->capac = (t_addr) sz;
return SCPE_OK;
}

/* Detach: back to the unit's default size (RX50 for CSA1/CSA2, none for
   CSA3); without it, a unit kept the size of the last file attached (CSA1/
   CSA2 only ever grew), and SHOW showed that size for a detached unit */

t_stat cs_detach (UNIT *uptr)
{
t_stat r;

r = detach_unit (uptr);
if (r != SCPE_OK)
    return r;
uptr->capac = (uptr == &cs_unit[2])? 0: CS_SIZE_FLOPPY;
return SCPE_OK;
}

/* SHOW CSn SIZE (and in SHOW CS): the size in bytes as SCP shows fixed-size
   units; CSA3 has no size of its own before a file is attached.  On the
   8810-8840 (Polarstar) CS0 and CS1 are marked as not used by VMS: VMS
   V5.5's SYSGEN CONNECT CONSOLE connects one console unit there, CSA3
   (the 8800 family: CSA1-CSA3), by the CPU type in its own table; the
   Polarstar console (a MicroVAX II) has no pair of floppies for VMS */

t_stat cs_show_size (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
if ((uptr == &cs_unit[2]) && !(uptr->flags & UNIT_ATT))
    fprintf (st, "size of the attached file");
else
    fprintf (st, "%s", sprint_capac (&cs_dev, uptr));
if (MOD_IS_8840 (sys_model) && (uptr != &cs_unit[2]))
    fprintf (st, ", not used by VMS on this model");
return SCPE_OK;
}

t_stat cs_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "Console Block Storage (CS)\n\n");
fprintf (st, "The VAX 8800 family's console (a PRO-380) serves its disks to the VAX\n");
fprintf (st, "through its Logical Block Server: CS0 is CSA1 (the first RX50 floppy),\n");
fprintf (st, "CS1 is CSA2 (the second floppy) and CS2 is CSA3 (the PRO's hard disk), in\n");
fprintf (st, "512-byte logical blocks.  CS0 and CS1 have the size of an RX50 (800\n");
fprintf (st, "blocks, 409,600 bytes), or of a larger attached file; CS2 has no size of\n");
fprintf (st, "its own: it takes the size of the file attached to it, and SHOW CS2 says\n");
fprintf (st, "\"size of the attached file\" until one is.  DETACH returns a unit to\n");
fprintf (st, "these sizes.\n\n");
fprintf (st, "The CPU sends a command with ID 9 (read 900/910/920, write 901/911/921\n");
fprintf (st, "for CSA1/CSA2/CSA3) and the logical block number (2 or 4 bytes, ID 9);\n");
fprintf (st, "the console answers with a status message (ID 8) and, for a read, the\n");
fprintf (st, "512 bytes with ID 1, 4 or 2 (CSA1, CSA2, CSA3).\n\n");
fprintf (st, "VAX 8810-8840 (Polarstar, a MicroVAX II console): VMS uses only CSA3,\n");
fprintf (st, "so attach the image VMS shall see to CS2; SHOW CS marks CS0 and CS1 as\n");
fprintf (st, "not used by VMS on these models (VMS V5.5's SYSGEN CONNECT CONSOLE\n");
fprintf (st, "connects CSA3 alone there, CSA1-CSA3 on the 8800 family).  The 8810-8840\n");
fprintf (st, "console floppy is an ODS-2 (VMS) volume:\n\n");
fprintf (st, "   sim> ATTACH CS2 <console floppy image>\n");
fprintf (st, "   $ MC SYSGEN CONNECT CONSOLE\n");
fprintf (st, "   $ MOUNT/OVERRIDE=IDENTIFICATION CSA3:\n\n");
fprintf (st, "Boot from it with BOOT CSn (VMB boot device type 40, R3 = n + 1), e.g. a\n");
fprintf (st, "standalone kit on a floppy image.  The console's VMB sends 2 LBN bytes, so\n");
fprintf (st, "it reaches the first 65536 blocks (32 MB) of a unit.\n\n");
fprint_set_help (st, dptr);
fprint_show_help (st, dptr);
fprint_reg_help (st, dptr);
return SCPE_OK;
}

t_stat cs_attach_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "ATTACH CSn <file>\n");
fprintf (st, "\n");
fprintf (st, "  Gives the console disk unit n (0: CSA1, 1: CSA2, 2: CSA3) the image\n");
fprintf (st, "  <file> in logical block order (an RX50 floppy is 409,600 bytes).  With\n");
fprintf (st, "  -R it is read only; with -E the file must exist.  CS0 and CS1 keep\n");
fprintf (st, "  at least the RX50 size; CS2 takes the size of <file> (the PRO's hard\n");
fprintf (st, "  disk, or any image); VMB reaches its first 65536 blocks (32 MB).\n");
fprintf (st, "  VAX 8810-8840: VMS uses only CS2 (CSA3); see HELP CS.\n");
return SCPE_OK;
}

const char *cs_description (DEVICE *dptr)
{
return "console block storage (CSA1-CSA3)";
}

/* TODR and TMR data structures */

UNIT clk_unit = { UDATA (&clk_svc, UNIT_FIX, sizeof(TOY))};

REG clk_reg[] = {
    { DRDATAD (TIME,                   clk_unit.wait,  24, "initial poll interval"), REG_NZ + PV_LEFT },
    { DRDATAD (POLL,                        tmr_poll,  24, "calibrated poll interval"), REG_NZ + PV_LEFT + REG_HRO },
#if defined (SIM_ASYNCH_IO)
    { DRDATAD (ASYNCH,            sim_asynch_enabled,   1, "asynch I/O enabled flag"), PV_LEFT },
    { DRDATAD (LATENCY,           sim_asynch_latency,  32, "desired asynch interrupt latency"), PV_LEFT },
    { DRDATAD (INST_LATENCY, sim_asynch_inst_latency,  32, "calibrated instruction latency"), PV_LEFT },
#endif
    { NULL }
    };

#define TMR_DB_TODR     0x10    /* TODR */

DEBTAB todr_deb[] = {
    { "TODR",  TMR_DB_TODR,     "TODR activities"},
    { NULL, 0 }
    };

DEVICE clk_dev = {
    "TODR", &clk_unit, clk_reg, NULL,
    1, 0, 8, 4, 0, 32,
    NULL, NULL, &clk_reset,
    NULL, &clk_attach, &clk_detach,
    NULL, DEV_DEBUG, 0, todr_deb, NULL, NULL, &clk_help, &clk_attach_help, NULL,
    &clk_description
    };

UNIT tmr_unit = { UDATA (&tmr_svc, 0, 0) };                     /* timer */

REG tmr_reg[] = {
    { HRDATADF (ICCS,         tmr_iccs, 32, "interval timer control and status", tmr_iccs_bits) },
    { HRDATAD  (ICR,           tmr_icr, 32, "interval count register") },
    { HRDATAD  (NICR,         tmr_nicr, 32, "next interval count register") },
    { FLDATAD  (INT,           tmr_int,  0, "interrupt request") },
    { DRDATAD  (TPS,           clk_tps,  8, "ticks per second"), REG_NZ + PV_LEFT },
    { HRDATA   (INCR,          tmr_inc, 32), REG_HIDDEN },
    { NULL }
    };

#define TMR_DB_REG      0x01    /* Register Access */
#define TMR_DB_TICK     0x02    /* Ticks */
#define TMR_DB_SCHED    0x04    /* Scheduling */
#define TMR_DB_INT      0x08    /* Interrupts */

DEBTAB tmr_deb[] = {
    { "REG",   TMR_DB_REG,      "Register Access"},
    { "TICK",  TMR_DB_TICK,     "Ticks"},
    { "SCHED", TMR_DB_SCHED,    "Scheduling"},
    { "INT",   TMR_DB_INT,      "Interrupts"},
    { NULL, 0 }
    };

DEVICE tmr_dev = {
    "TMR", &tmr_unit, tmr_reg, NULL,
    1, 0, 0, 0, 0, 0,
    NULL, NULL, &tmr_reset,
    NULL, NULL, NULL,
    NULL, DEV_DEBUG, 0,
    tmr_deb, NULL, NULL, NULL, NULL, NULL,
    &tmr_description
    };

/* Programmable timer

   The architected VAX timer, which increments at 1Mhz, cannot be
   accurately simulated due to the overhead that would be required
   for 1M clock events per second.  Instead 1Mhz intervals are 
   derived from the calibrated instruction execution rate.

   If the interval register is read, then its value between events
   is interpolated relative to the elapsed instruction count.
*/

int32 iccs_rd (void)
{
sim_debug_bits_hdr (TMR_DB_REG, &tmr_dev, "iccs_rd()", tmr_iccs_bits, tmr_iccs, tmr_iccs, TRUE);
return tmr_iccs & TMR_CSR_RD;
}

void iccs_wr (int32 val)
{
sim_debug_bits_hdr (TMR_DB_REG, &tmr_dev, "iccs_wr()", tmr_iccs_bits, tmr_iccs, val, TRUE);
if ((val & TMR_CSR_RUN) == 0) {                         /* clearing run? */
    if (tmr_iccs & TMR_CSR_RUN) {                       /* run 1 -> 0? */
        tmr_icr = icr_rd ();                            /* update icr */
        sim_debug (TMR_DB_REG, &tmr_dev, "iccs_wr() - stopped clock with remaining ICR=0x%08X\n", tmr_icr);
        }
    sim_cancel (&tmr_unit);                             /* cancel timer */
    }
if ((tmr_iccs & CSR_DONE) && (val & CSR_DONE) &&        /* Interrupt Acked? */
    (10000 == (tmr_nicr ? (~tmr_nicr + 1) : 0xFFFFFFFF)))/* of 10ms tick */
    sim_rtcn_tick_ack (20, TMR_CLK);                    /* Let timers know */
tmr_iccs = tmr_iccs & ~(val & TMR_CSR_W1C);             /* W1C csr */
tmr_iccs = (tmr_iccs & ~TMR_CSR_WR) |                   /* new r/w */
    (val & TMR_CSR_WR);
if (val & TMR_CSR_XFR)                                  /* xfr set? */
    tmr_icr = tmr_nicr;
if (val & TMR_CSR_RUN)  {                               /* run? */
    if (val & TMR_CSR_XFR)                              /* new tir? */
        sim_cancel (&tmr_unit);                         /* stop prev */
    if (!sim_is_active (&tmr_unit))                     /* not running? */
        tmr_sched (tmr_icr);                            /* activate */
    }
else {
    if (val & TMR_CSR_XFR)                              /* xfr set? */
        tmr_icr = tmr_nicr;
    if (val & TMR_CSR_SGL) {                            /* single step? */
        tmr_icr = tmr_icr + 1;                          /* incr tmr */
        if (tmr_icr == 0) {                             /* if ovflo, */
            if (tmr_iccs & TMR_CSR_DON)                 /* done? set err */
                tmr_iccs = tmr_iccs | TMR_CSR_ERR;
            else
                tmr_iccs = tmr_iccs | TMR_CSR_DON;      /* set done */
            if (tmr_iccs & TMR_CSR_IE) {                /* ie? */
                tmr_int = 1;                            /* set int req */
                sim_debug (TMR_DB_INT, &tmr_dev, "tmr_incr() - INT=1\n");
                }
            tmr_icr = tmr_nicr;                         /* reload tir */
            }
        }
    }
if ((tmr_iccs & (TMR_CSR_DON | TMR_CSR_IE)) !=          /* update int */
    (TMR_CSR_DON | TMR_CSR_IE)) {
    if (tmr_int) {
        tmr_int = 0;
        sim_debug (TMR_DB_INT, &tmr_dev, "iccs_wr() - INT=0\n");
        }
    }
}

int32 icr_rd (void)
{
int32 result;

if (tmr_iccs & TMR_CSR_RUN) {                           /* running? */
    uint32 usecs_remaining = (uint32)sim_activate_time_usecs (&tmr_unit);

    result = (int32)(~usecs_remaining + 1);
    }
else
    result = (int32)tmr_icr;
sim_debug (TMR_DB_REG, &tmr_dev, "icr_rd() = 0x%08X%s\n", result, (tmr_iccs & TMR_CSR_RUN) ? " - interpolated" : "");
return result;
}

int32 nicr_rd (void)
{
sim_debug (TMR_DB_REG, &tmr_dev, "nicr_rd() = 0x%08X\n", tmr_nicr);
return tmr_nicr;
}

void nicr_wr (int32 val)
{
sim_debug (TMR_DB_REG, &tmr_dev, "nicr_wr(0x%08X)\n", val);
tmr_nicr = val;
}

/* The secondary CPUs' interval timers (CPU 1 of a VAX 8800, CPUs 1-3 of
   a VAX 8810-8840): the same registers, one unit per CPU in the device
   TMR1 (unit n-1 for CPU n); their ticks follow the host clock (no
   calibration of their own: the primary's TMR calibrates).  The state is
   kept per CPU number (index 0 unused).  "CPU n" here is the simulator's
   CPU context n (vax8800_defs.h): with SET CPU PRIMARY the secondaries
   are the CPUs other than the primary, in increasing order of their
   numbers */

#define TMR2_UNITS      (KA_NUM - 1)                    /* CPUs 1 to KA_NUM - 1 */

int32 tmr1_iccs[KA_NUM] = { 0 };                        /* ICCS */
uint32 tmr1_icr[KA_NUM] = { 0 };                        /* ICR */
uint32 tmr1_nicr[KA_NUM] = { 0 };                       /* NICR */
int32 tmr1_int[KA_NUM] = { 0 };                         /* interrupt request */
t_stat tmr1_svc (UNIT *uptr);
t_stat tmr1_reset (DEVICE *dptr);
const char *tmr1_description (DEVICE *dptr);

UNIT tmr1_unit[] = {
    { UDATA (&tmr1_svc, 0, 0) },                        /* CPU 1 */
    { UDATA (&tmr1_svc, 0, 0) },                        /* CPU 2 */
    { UDATA (&tmr1_svc, 0, 0) }                         /* CPU 3 */
    };

REG tmr1_reg[] = {
    { BRDATAD (ICCS, tmr1_iccs, 16, 32, KA_NUM, "interval timer control and status, per CPU (index = CPU)") },
    { BRDATAD (ICR,   tmr1_icr, 16, 32, KA_NUM, "interval count register, per CPU") },
    { BRDATAD (NICR, tmr1_nicr, 16, 32, KA_NUM, "next interval count register, per CPU") },
    { BRDATAD (INT,   tmr1_int, 16,  1, KA_NUM, "interrupt request, per CPU") },
    /* SAVE/RESTORE of the secondaries' console registers (2026-12-24;
       before: lost, a restored SMP VMS lost its secondaries): hidden */
    { BRDATA (C_RX1Q, (int32 *) rx1_q, 16, 32, KA_NUM * 16), REG_HRO },
    { BRDATA (C_RX1CNT, rx1_cnt, 16, 32, KA_NUM), REG_HRO },
    { BRDATA (C_RX1CSR, rx1_csr, 16, 32, KA_NUM), REG_HRO },
    { BRDATA (C_TTI1INT, tti1_int, 16, 32, KA_NUM), REG_HRO },
    { BRDATA (C_TTO1CSR, tto1_csr, 16, 32, KA_NUM), REG_HRO },
    { BRDATA (C_TTO1INT, tto1_int, 16, 32, KA_NUM), REG_HRO },
    { NULL }
    };

DEVICE tmr1_dev = {
    "TMR1", tmr1_unit, tmr1_reg, NULL,
    TMR2_UNITS, 0, 0, 0, 0, 0,
    NULL, NULL, &tmr1_reset,
    NULL, NULL, NULL,
    NULL, DEV_DEBUG, 0,
    tmr_deb, NULL, NULL, NULL, NULL, NULL,
    &tmr1_description
    };

static void tmr1_sched (int32 c)
{
double usecs = tmr1_nicr[c] ? (double) (~tmr1_nicr[c] + 1) : (double) 0x100000000LL;

sim_activate_after_d (&tmr1_unit[c - 1], usecs);
}

int32 iccs1_rd (void)                                   /* cur_cpu: a secondary */
{
return tmr1_iccs[cur_cpu] & TMR_CSR_RD;
}

void iccs1_wr (int32 val)
{
int32 c = cur_cpu;

if ((val & TMR_CSR_RUN) == 0) {                         /* clearing run? */
    if (tmr1_iccs[c] & TMR_CSR_RUN)
        tmr1_icr[c] = (uint32) icr1_rd ();
    sim_cancel (&tmr1_unit[c - 1]);
    }
tmr1_iccs[c] = tmr1_iccs[c] & ~(val & TMR_CSR_W1C);     /* W1C csr */
tmr1_iccs[c] = (tmr1_iccs[c] & ~TMR_CSR_WR) | (val & TMR_CSR_WR);
if (val & TMR_CSR_XFR)                                  /* xfr set? */
    tmr1_icr[c] = tmr1_nicr[c];
if (val & TMR_CSR_RUN) {                                /* run? */
    if (val & TMR_CSR_XFR)
        sim_cancel (&tmr1_unit[c - 1]);
    if (!sim_is_active (&tmr1_unit[c - 1]))
        tmr1_sched (c);
    }
else if (val & TMR_CSR_SGL) {                           /* single step? */
    tmr1_icr[c] = tmr1_icr[c] + 1;
    if (tmr1_icr[c] == 0) {                             /* overflow */
        tmr1_iccs[c] = tmr1_iccs[c] | ((tmr1_iccs[c] & TMR_CSR_DON)? TMR_CSR_ERR: TMR_CSR_DON);
        if (tmr1_iccs[c] & TMR_CSR_IE)
            tmr1_int[c] = 1;
        tmr1_icr[c] = tmr1_nicr[c];
        }
    }
if ((tmr1_iccs[c] & (TMR_CSR_DON | TMR_CSR_IE)) != (TMR_CSR_DON | TMR_CSR_IE))
    tmr1_int[c] = 0;
}

int32 icr1_rd (void)
{
int32 c = cur_cpu;

if (tmr1_iccs[c] & TMR_CSR_RUN)
    return (int32) (~((uint32) sim_activate_time_usecs (&tmr1_unit[c - 1])) + 1);
return (int32) tmr1_icr[c];
}

void nicr1_wr (int32 val)
{
tmr1_nicr[cur_cpu] = val;
}

t_stat tmr1_svc (UNIT *uptr)
{
int32 c = (int32) (uptr - tmr1_unit) + 1;               /* the unit's CPU */

tmr1_iccs[c] = tmr1_iccs[c] | ((tmr1_iccs[c] & TMR_CSR_DON)? TMR_CSR_ERR: TMR_CSR_DON);
if (tmr1_iccs[c] & TMR_CSR_RUN)
    tmr1_sched (c);
tmr1_int[c] = (tmr1_iccs[c] & TMR_CSR_IE)? 1: 0;
return SCPE_OK;
}

t_stat tmr1_reset (DEVICE *dptr)
{
int32 c;

for (c = 1; c < KA_NUM; c++)                            /* MP=PROCESSES: each runs */
    mp_register_unit (&tmr1_unit[c - 1], c);            /* in its CPU's process, */
mp_register_state (tmr1_iccs, sizeof (tmr1_iccs[0]));   /* which hands the timer */
mp_register_state (tmr1_icr, sizeof (tmr1_icr[0]));     /* back at the end of a */
mp_register_state (tmr1_nicr, sizeof (tmr1_nicr[0]));   /* run */
mp_register_state (tmr1_int, sizeof (tmr1_int[0]));
mp_share ((void **) &tti1_ip, tti1_int, sizeof (tti1_int));
mp_share ((void **) &tto1_ip, tto1_int, sizeof (tto1_int));

for (c = 0; c < KA_NUM; c++) {
    tmr1_iccs[c] = 0;
    tmr1_icr[c] = tmr1_nicr[c] = 0;
    tmr1_int[c] = 0;
    if (c > 0)
        sim_cancel (&tmr1_unit[c - 1]);
    }
return SCPE_OK;
}

const char *tmr1_description (DEVICE *dptr)
{
return "interval timers of the secondary CPUs (unit n-1: CPU n)";
}

/* The secondary CPUs' console registers: the console answers a
   secondary's requests (configuration F0D, TOY F08) in that CPU's own
   RXDB (VMS V5.5's secondary start-up asks for the configuration and
   polls RXCS); what a secondary writes to TXDB goes the same way as the
   primary's (terminal channels printed, console functions done), at once:
   TXCS is always ready.  Kept per CPU number (index 0 unused) */

void con_answer (int32 word)
{
int32 c = con_req_cpu;

if (c == 0) {                                           /* the primary's request */
    conq_put (word);
    return;
    }
sim_debug (CONDEB_RXDB, &tti_dev, "CPU %d RXDB <- %03X\n", c, word & 0xFFF);
if (rx1_cnt[c] < 16)
    rx1_q[c][rx1_cnt[c]++] = word;
if (rx1_csr[c] & CSR_IE)
    tti1_ip[c] = 1;
}

int32 rxcs1_rd (void)
{
return (rx1_csr[cur_cpu] & CSR_IE) | (rx1_cnt[cur_cpu]? CSR_DONE: 0);
}

void rxcs1_wr (int32 data)
{
int32 c = cur_cpu;

rx1_csr[c] = data & CSR_IE;
tti1_ip[c] = (rx1_csr[c] && rx1_cnt[c])? 1: 0;
}

int32 rxdb1_rd (void)
{
int32 i, t, c = cur_cpu;

if (rx1_cnt[c] == 0)
    return 0;
t = rx1_q[c][0];
for (i = 1; i < rx1_cnt[c]; i++)
    rx1_q[c][i - 1] = rx1_q[c][i];
rx1_cnt[c] = rx1_cnt[c] - 1;
tti1_ip[c] = ((rx1_csr[c] & CSR_IE) && rx1_cnt[c])? 1: 0;
return t;
}

int32 tto1_csr[KA_NUM] = { CSR_DONE, CSR_DONE, CSR_DONE, CSR_DONE }; /* TXCS */
int32 tto1_int[KA_NUM] = { 0 };                         /* interrupt request */

int32 txcs1_rd (void)
{
return tto1_csr[cur_cpu] & TXCS_RD;
}

void txcs1_wr (int32 data)
{
int32 c = cur_cpu;

tto1_csr[c] = (tto1_csr[c] & ~TXCS_WR) | (data & TXCS_WR) | CSR_DONE;
tto1_ip[c] = (tto1_csr[c] & CSR_IE)? 1: 0;
}

void txdb1_wr (int32 data)
{
int32 id = DB_GETID (data);
int32 c = cur_cpu;

sim_debug (CONDEB_TXDB, &tti_dev, "CPU %d TXDB -> %03X\n", c, data & 0xFFF);
if ((id == ID_TERM) || (id == ID_LOCAL) || (id == ID_REMOTE)) {
    int32 ch = sim_tt_outcvt (data & 0xFF, TT_GET_MODE (tto_unit.flags));

    if (ch >= 0)
        sim_putchar_s (ch);
    }
else {
    con_req_cpu = c;                                    /* answers to this CPU */
    con_wr_txdb (data & WMASK);
    con_req_cpu = 0;
    }
tto1_ip[c] = (tto1_csr[c] & CSR_IE)? 1: 0;
}

/* Interval timer unit service */

t_stat tmr_svc (UNIT *uptr)
{
sim_debug (TMR_DB_TICK, &tmr_dev, "tmr_svc()\n");
tmxr_poll = tmr_poll * TMXR_MULT;                   /* set mux poll */
if (tmr_iccs & TMR_CSR_DON)                         /* done? set err */
    tmr_iccs = tmr_iccs | TMR_CSR_ERR;
else
    tmr_iccs = tmr_iccs | TMR_CSR_DON;              /* set done */
if (tmr_iccs & TMR_CSR_RUN)                         /* run? */
    tmr_sched (tmr_nicr);                           /* reactivate */
if (tmr_iccs & TMR_CSR_IE) {                        /* ie? set int req */
    tmr_int = 1;
    sim_debug (TMR_DB_INT, &tmr_dev, "tmr_svc() - INT=1\n");
    }
else
    tmr_int = 0;
AIO_SET_INTERRUPT_LATENCY(tmr_poll*clk_tps);        /* set interrrupt latency */
return SCPE_OK;
}

/* Timer scheduling */

void tmr_sched (uint32 nicr)
{
double usecs = (nicr) ? (double)(~nicr + 1) : (double)0x100000000LL;

sim_debug (TMR_DB_SCHED, &tmr_dev, "tmr_sched(nicr=0x%08X-usecs=%.0f) - tps=%d\n", nicr, usecs, clk_tps);
if (usecs == 10000.0)
    sim_clock_coschedule_tmr (&tmr_unit, TMR_CLK, 1);
else
    sim_activate_after_d (&tmr_unit, usecs);
}

/* 100Hz TODR reset */

t_stat clk_reset (DEVICE *dptr)
{
if (clk_unit.filebuf == NULL) {                         /* make sure the TODR is initialized */
    clk_unit.filebuf = calloc(sizeof(TOY), 1);
    if (clk_unit.filebuf == NULL)
        return SCPE_MEM;
    }
todr_resync ();
sim_activate_after (&clk_unit, 10000);
tmr_poll = sim_rtcn_init_unit (&clk_unit, CLK_DELAY, TMR_CLK);  /* init timer */
return SCPE_OK;
}

t_stat clk_svc (UNIT *uptr)
{
int32 t;
t = sim_rtcn_calb (clk_tps, TMR_CLK);                   /* calibrate clock */
sim_activate_after (uptr, 1000000/clk_tps);             /* reactivate unit */
tmr_poll = t;                                           /* set tmr poll */
tmxr_poll = t * TMXR_MULT;                              /* set mux poll */
return SCPE_OK;
}

t_stat clk_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "Real-Time Clock (%s)\n\n", dptr->name);
fprintf (st, "The real-time clock autocalibrates; the clock interval is adjusted up or down\n");
fprintf (st, "so that the clock tracks actual elapsed time.\n\n");
fprintf (st, "On the VAX 8800 family the console keeps the TODR (Time Of Day Register) and\n");
fprintf (st, "the CPU reads and writes it through the console registers.  It counts up once every\n");
fprintf (st, "10 milliseconds of wall clock time.  At the 10 millisecond rate, the 32 bit\n");
fprintf (st, "value will overflow after approximately 16 months.  The operating system\n");
fprintf (st, "running on the machine generally keeps track of when the system date/time has\n");
fprintf (st, "been set and thus can use the system's known base time plus the current TODR\n");
fprintf (st, "value to provide the correct current date/time.\n\n");
fprintf (st, "There are two modes of TODR operation:\n\n");
fprintf (st, "   Default VMS mode.  Without initializing the TODR it returns the current\n");
fprintf (st, "                      time of year offset which VMS would set the clock to\n");
fprintf (st, "                      if VMS knew the correct time (i.e. by manual input).\n");
fprintf (st, "                      This is correct almost all the time unless a VMS disk\n");
fprintf (st, "                      hadn't been booted from in the current year.  This mode\n");
fprintf (st, "                      produces strange time results for non VMS OSes on each\n");
fprintf (st, "                      system boot.\n");
fprintf (st, "   OS Agnostic mode.  This mode behaves precisely like the VAX780 TODR and\n");
fprintf (st, "                      works correctly for all OSes.  This mode is enabled by\n");
fprintf (st, "                      attaching the %s to a battery backup state file for the\n", dptr->name);
fprintf (st, "                      TOY clock (i.e. sim> attach %s TOY_CLOCK).  When\n", dptr->name);
fprintf (st, "                      operating in OS Agnostic mode, the TODR will initially\n");
fprintf (st, "                      start counting from 0 and be adjusted differently when\n");
fprintf (st, "                      an OS specifically writes to the TODR.  VMS determines\n");
fprintf (st, "                      if the TODR currently contains a valid time if the value\n");
fprintf (st, "                      it sees is less than about 1 month.  If the time isn't\n");
fprintf (st, "                      valid VMS will prompt to set the time during the system\n");
fprintf (st, "                      boot.  While prompting for the time it will wait for an\n");
fprintf (st, "                      answer to the prompt for up to the SYSGEN parameter\n");
fprintf (st, "                      TIMEPROMPTWAIT seconds.  A value of 0 for TIMEPROMPTWAIT\n");
fprintf (st, "                      will disable the clock setting prompt.\n");
fprint_reg_help (st, dptr);
return SCPE_OK;
}

/* ATTACH help of the time-of-year clock (battery backup file) */

t_stat clk_attach_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "ATTACH %s <file>\n", dptr->name);
fprintf (st, "\n");
fprintf (st, "  Keeps the time-of-year clock (TODR) in <file>, a battery backup state\n");
fprintf (st, "  file (e.g. sim> ATTACH %s TOY_CLOCK).  This selects the OS agnostic\n", dptr->name);
fprintf (st, "  mode of the TODR described in HELP %s: with a new file the clock starts\n", dptr->name);
fprintf (st, "  counting from 0, and it keeps its time across simulator runs.  A file\n");
fprintf (st, "  that does not exist is created (with -E it must exist).\n");
return SCPE_OK;
}

const char *clk_description (DEVICE *dptr)
{
return "time of year clock";
}

static uint32 sim_byteswap32 (uint32 data)
{
uint8 *bdata = (uint8 *)&data;
uint8 tmp;

tmp = bdata[0];
bdata[0] = bdata[3];
bdata[3] = tmp;
tmp = bdata[1];
bdata[1] = bdata[2];
bdata[2] = tmp;
return data;
}

/* CLK attach */

t_stat clk_attach (UNIT *uptr, CONST char *cptr)
{
t_stat r;

uptr->flags = uptr->flags | (UNIT_ATTABLE | UNIT_BUFABLE);
memset (uptr->filebuf, 0, (size_t)uptr->capac);
r = attach_unit (uptr, cptr);
if (r != SCPE_OK)
    uptr->flags = uptr->flags & ~(UNIT_ATTABLE | UNIT_BUFABLE);
else {
    TOY *toy = (TOY *)uptr->filebuf;

    uptr->hwmark = (uint32) uptr->capac;
    if ((toy->toy_endian_plus2 < 2) || (toy->toy_endian_plus2 > 3))
        memset (uptr->filebuf, 0, (size_t)uptr->capac);
    else {
        if (toy->toy_endian_plus2 != sim_end + 2) {     /* wrong endian? */
            toy->toy_gmtbase = sim_byteswap32 (toy->toy_gmtbase);
            toy->toy_gmtbasemsec = sim_byteswap32 (toy->toy_gmtbasemsec);
            }
        }
    toy->toy_endian_plus2 = sim_end + 2;
    todr_resync ();
    }
return r;
}

/* CLK detach */

t_stat clk_detach (UNIT *uptr)
{
t_stat r;

r = detach_unit (uptr);
if ((uptr->flags & UNIT_ATT) == 0)
    uptr->flags = uptr->flags & ~(UNIT_ATTABLE | UNIT_BUFABLE);
return r;
}


/* Interval timer reset */

t_stat tmr_reset (DEVICE *dptr)
{
tmr_iccs = 0;
tmr_nicr = 0;
tmr_int = 0;
sim_cancel (&tmr_unit);                                 /* cancel timer */
return SCPE_OK;
}

const char *tmr_description (DEVICE *dptr)
{
return "interval timer";
}

/* TODR routines */

static const char *todr_fmt_vms_todr (int32 val)
{
static char buf[32];
uint32 uval = (uint32)val;

if (val < 0x10000000)
    sprintf (buf, "Not VMS Time: 0x%08X", uval);
else {
    int yday, hr, min, sec, msecs;

    uval -= 0x10000000;
    msecs = (uval % 100) * 10;
    uval /= 100;
    sec = uval % 60;
    uval /= 60;
    min = uval % 60;
    uval /= 60;
    hr = uval % 24;
    uval /= 24;
    yday = uval;
    sprintf (buf, "yday:%d %02d:%02d:%02d.%03d", yday, hr, min, sec, msecs);
    }    
return buf;
}

int32 todr_rd (void)
{
TOY *toy = (TOY *)clk_unit.filebuf;
struct timespec base, now, val;

sim_rtcn_get_time(&now, TMR_CLK);                       /* get curr time */
base.tv_sec = (time_t)toy->toy_gmtbase;
base.tv_nsec = toy->toy_gmtbasemsec * 1000000;
sim_timespec_diff (&val, &now, &base);                  /* val = now - base */
sim_debug (TMR_DB_TODR, &clk_dev, "todr_rd() - TODR=0x%X - %s\n", (int32)(val.tv_sec*100 + val.tv_nsec/10000000), todr_fmt_vms_todr ((int32)(val.tv_sec*100 + val.tv_nsec/10000000)));
return (int32)(val.tv_sec*100 + (val.tv_nsec + 5000000)/10000000);  /* 100hz Clock rounded Ticks */
}

void todr_wr (int32 data)
{
TOY *toy = (TOY *)clk_unit.filebuf;
struct timespec now, val, base;
time_t tbase;

/* Save the GMT time when set value was 0 to record the base for 
   future read operations in "battery backed-up" state */

sim_rtcn_get_time(&now, TMR_CLK);                       /* get curr time */
val.tv_sec = (time_t)((uint32)data) / 100;
val.tv_nsec = (((uint32)data) % 100) * 10000000;
sim_timespec_diff (&base, &now, &val);                  /* base = now - data */
toy->toy_gmtbase = (uint32)base.tv_sec;
tbase = (time_t)base.tv_sec;
toy->toy_gmtbasemsec = (base.tv_nsec + 500000)/1000000;
if (clk_unit.flags & UNIT_ATT) {                        /* OS Agnostic mode? */
    rewind (clk_unit.fileref);
    fwrite (toy, sizeof (*toy), 1, clk_unit.fileref);   /* Save sync time info */
    fflush (clk_unit.fileref);
    }
sim_debug (TMR_DB_TODR, &clk_dev, "todr_wr(0x%X) - %s - GMTBASE=%8.8s.%03d\n", data, todr_fmt_vms_todr (data), 11+ctime(&tbase), (int)(base.tv_nsec/1000000));
}

t_stat todr_resync (void)
{
TOY *toy = (TOY *)clk_unit.filebuf;

if (clk_unit.flags & UNIT_ATT) {                        /* Attached means behave like real VAX TODR */
    if (!toy->toy_gmtbase)                              /* Never set? */
        todr_wr (0);                                    /* Start ticking from 0 */
    }
else {                                                  /* Not-Attached means */
    uint32 base;                                        /* behave like simh VMS default */
    time_t curr;
    struct tm *ctm;
    struct timespec now;

    sim_rtcn_get_time(&now, TMR_CLK);                   /* get curr time */
    curr = (time_t)now.tv_sec;
    if (curr == (time_t) -1)                            /* error? */
        return SCPE_NOFNC;
    ctm = localtime (&curr);                            /* decompose */
    if (ctm == NULL)                                    /* error? */
        return SCPE_NOFNC;
    base = (((((ctm->tm_yday * 24) +                    /* sec since 1-Jan */
            ctm->tm_hour) * 60) +
            ctm->tm_min) * 60) +
            ctm->tm_sec;
    todr_wr ((base * 100) + 0x10000000 +                /* use VMS form */
             (int32)((now.tv_nsec + 5000000)/ 10000000));
    }
return SCPE_OK;
}

