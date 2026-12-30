/* vax820_defs.h: VAX 8200 model-specific definitions file

   Copyright (c) 2019, Matt Burke
   This module incorporates code from SimH, Copyright (c) 2004-2008, Robert M Supnik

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
   THE AUTHOR(S) BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
   IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
   CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

   Except as contained in this notice, the name(s) of the author(s) shall not be
   used in advertising or otherwise to promote the sale, use or other dealings
   in this Software without prior written authorization from the author(s).

   This file covers the VAX 8200, the fifth VAX.

   System memory map

        0000 0000 - 1FFF FFFF           main memory
        2000 0000 - 2001 FFFF           bi node space
        2002 0000 - 2007 FFFF           reserved
        2008 0000 - 2008 00FC           ka820 biic internal registers
        2008 0200 - 2008 0203           rxcd register
        2008 0204 - 2008 FFFF           reserved
        2009 0000 - 2009 1FFF           boot RAM
        2009 2000 - 2009 7FFF           reserved
        2009 8000 - 2009 FFFF           eeprom
        200A 0000 - 200A FFFF           reserved
        200B 0000 - 200B 0017           rcx50
        200B 0020 - 200B 7FFF           reserved
        200B 8000 - 200B 807F           watch chip
        200B 8080 - 203F FFFF           reserved
        2040 0000 - 207F FFFF           bi window space
        2080 0000 - 3FFF FFFF           reserved
*/

#ifndef FULL_VAX
#define FULL_VAX        1
#endif

#ifndef _VAX_820_DEFS_H_
#define _VAX_820_DEFS_H_        1

/* Microcode constructs */

#define VAX820_SID      (5 << 24)                       /* system ID */
#define VAX820_TYP      (0 << 23)                       /* sys type: 8200 */
#define VAX825_TYP      (1 << 23)                       /* sys type: 8250 */
#define VAX820_REV      (5 << 19)                       /* CPU revision */
#define VAX820_PATCH    (21 << 9)                       /* patch revision */
#define VAX820_UCODE    (20)                            /* ucode revision */
#define CON_HLTPIN      0x0200                          /* external CPU halt */
#define CON_HLTINS      0x0600                          /* HALT instruction */
#define MCHK_BIERR      0x10                            /* BI bus error */
void bi_mchk (uint32 pa, int32 event);                  /* VAXBI read error */
int32 bi_merge_write (int32 old, int32 val, int32 pa, int32 lnt, uint32 w1c);
void ka_send_ipintr (int32 src, uint32 mask);           /* IPINTR to KA820s */

/* KA820 cache as software sees it (vax820_ka.c; hooks in vax_mmu.h) */

extern int32 ka_cache_ctl;                              /* nonzero: hooks active */
extern int32 mctl_ecc_diag;                             /* MS820 ECC diagnostic mode */
int32 mctl_ecc_read (uint32 pa);                        /* read in that mode */
void ka_cache_rd (uint32 pa, int32 lnt);                /* memory read */
void ka_cache_wr (uint32 pa, int32 lnt);                /* memory write */
void ka_cache_ifetch (uint32 pa);                       /* instruction fetch */
int32 cadr_rd (void);                                   /* MFPR CADR */
void cadr_wr (int32 val);                               /* MTPR CADR */
void cachex_wr (int32 val);                             /* MTPR CACHEX */
#define MCHK_CPAR       0x08                            /* cache data parity
                                                           (EBKAX test 47) */
void bi_mchk_cache (void);                              /* cache parity mcheck */
extern uint32 bi_last_mar;                              /* last bus address */
extern int32 bi_ident_node, bi_ident_level;             /* IDENT being answered */
#define VER_FPLA        0x0C                            /* FPLA version */
#define VER_WCSP        (VER_FPLA)                      /* WCS primary version */
#define VER_WCSS        0x12                            /* WCS secondary version */
#define VER_PCS         ((VER_WCSS >> 4) & 0x3)         /* PCS version */

/* Interrupts */

#define IPL_HMAX        0x17                            /* highest hwre level */
#define IPL_HMIN        0x14                            /* lowest hwre level */
#define IPL_HLVL        (IPL_HMAX - IPL_HMIN + 1)       /* # hardware levels */
#define IPL_SMAX        0xF                             /* highest swre level */

/* Nexus constants */

#define NEXUS_NUM       16                              /* number of nexus */
#define KA_NUM          2                               /* number of CPU's */
#ifndef VAX_MP
#define VAX_MP          1                               /* CPU core keeps one context
                                                           per KA820 (VAX 8300) */
#endif
#define MCTL_NUM        12                              /* MS820 boards MCTL0-11 */
#define MBA_NUM         2                               /* number of MBA's */
/* Default VAXBI nodes (SET dev NODE=n changes them; the nodes are the DIBs'
   base addresses): the primary KA820 node 2, the attached processor node 1
   and the DWBUA node 0, as on a real 8200/8300 (the attached processors'
   EEPROMs name node 2 as their console, the DWBUA needs the highest
   arbitration priority) */
#define TR_UBA_DEF      0                               /* DWBUA */
#define TR_KA1_DEF      1                               /* attached KA820 */
#define TR_KA0_DEF      2                               /* primary KA820 */
#define NEXUS_HLVL      (IPL_HMAX - IPL_HMIN + 1)
#define SCB_NEXUS       0x100                           /* nexus intr base */
#define VEC_PASSREL     0x40000000                      /* get_vector: passive
                                                           release, SCB vector 0
                                                           (KA820 TM 5.1) */

/* Internal I/O interrupts - relative except for clock and console */

#define IPL_CLKINT      0x16                            /* clock IPL (KA820 TM table 5-2) */
#define IPL_IPRINT      0x14                            /* interprocessor IPL */
#define IPL_RXCDINT     0x14                            /* RXCD IPL */
#define IPL_TTINT       0x14                            /* console IPL */
#define IPL_FLINT       0x14                            /* console floppy IPL */
#define KA_PCSR_RXIE    0x00000080                      /* PCntl CSR: RCX50 interrupt enable */

#define SCB_RXCD        0x58
#define SCB_IPRINT      0x80
#define SCB_FLINT       0xF0

#define IPL_UBA         (0x15 - IPL_HMIN)

/* Machine specific IPRs */

#define MT_IPIR         22                              /* interprocessor interrupt */
#define MT_TBDR         36                              /* translation buffer disable */
#define MT_CADR         37                              /* cache disable */
#define MT_MCESR        38                              /* MCHK error summary */
#define MT_ACCS         40                              /* FPA control */
#define MT_WCSA         44                              /* WCS address */
#define MT_WCSD         45                              /* WCS data */
#define MT_WCSL         46                              /* WCS load */
#define MT_RXCS1        80                              /* Serial line 1 rx ctrl */
#define MT_RXDB1        81                              /* Serial line 1 rx data */
#define MT_TXCS1        82                              /* Serial line 1 tx ctrl */
#define MT_TXDB1        83                              /* Serial line 1 tx data */
#define MT_RXCS2        84                              /* Serial line 2 rx ctrl */
#define MT_RXDB2        85                              /* Serial line 2 rx data */
#define MT_TXCS2        86                              /* Serial line 2 tx ctrl */
#define MT_TXDB2        87                              /* Serial line 2 tx data */
#define MT_RXCS3        88                              /* Serial line 3 rx ctrl */
#define MT_RXDB3        89                              /* Serial line 3 rx data */
#define MT_TXCS3        90                              /* Serial line 3 tx ctrl */
#define MT_TXDB3        91                              /* Serial line 3 tx data */
#define MT_RXCD         92                              /* rx console data */
#define MT_CACHEX       93                              /* Cache invalidate */
#define MT_BINID        94                              /* BI node ident */
#define MT_BISTOP       95                              /* BI stop */
#define MT_MAX          95                              /* last valid IPR */

/* Serial-line units 1-3 of the KA820 (vax820_ka.c) */

extern int32 slu_int_h[KA_NUM];                         /* interrupt requests */

/* MP=PROCESSES (vax_mp.c, 2026-12-24, Ulli): the interrupt requests that
   one CPU process sets for the other are used through pointers; at sim>
   they point to the home variables (the registers show those), during a
   run to copies the CPU processes share (mp_share).  MP_BSET/MP_BCLR
   change bits atomically while CPU processes run. */

extern int32 *slu_int_p, *tmr_int_p, *tto_int_p, *ipir_p, *tmr1_iccs_p;
#define slu_int         slu_int_p                       /* [KA_NUM] */
#define tmr_int         (*tmr_int_p)                    /* bit per CPU: clock */
#define tto_int         (*tto_int_p)                    /* bit per CPU: console out */
#define ipir            (*ipir_p)                       /* bit per CPU: IPINTR */
#define tmr1_iccs       (*tmr1_iccs_p)                  /* KA1's ICCS */
extern uint32 *tmr1_nicr_p;
#define tmr1_nicr       (*tmr1_nicr_p)                  /* KA1's NICR */
#define MP_BSET(x,b)    do { if (mp_atomic) __sync_fetch_and_or (&(x), (b)); \
                             else (x) = (x) | (b); } while (0)
#define MP_BCLR(x,b)    do { if (mp_atomic) __sync_fetch_and_and (&(x), ~(b)); \
                             else (x) = (x) & ~(b); } while (0)
int32 slu_rd (int32 rg);                                /* MFPR RXCSn/RXDBn/TXCSn */
void slu_wr (int32 rg, int32 val);                      /* MTPR RXCSn/TXCSn/TXDBn */
int32 slu_vector (void);                                /* vector of a request */

/* Control store patches of the KA820 (vax820_ka.c) */

void wcsa_wr (int32 val);                               /* MTPR WCSA */
int32 wcsa_rd (void);                                   /* MFPR WCSA */
int32 wcsd_rd (void);                                   /* MFPR WCSD */
void wcs_load (int32 pa);                               /* MTPR WCSL */

/* Machine specific reserved operand tests (all NOPs) */

#define ML_PA_TEST(r)
#define ML_LR_TEST(r)
#define ML_SBR_TEST(r)
#define ML_PXBR_TEST(r)
#define LP_AST_TEST(r)
#define LP_MBZ84_TEST(r)
#define LP_MBZ92_TEST(r)
#define MT_AST_TEST(r)  r = (r) & 07; \
                        if ((r) > AST_MAX) RSVD_OPND_FAULT(MT_AST_TEST)

/* CPU */

#define CPU_VMB_OPTION                                  /* SET CPU VMB= (vax_defs.h) */
#define CPU_MODEL_MODIFIERS                                                                     \
                        { MTAB_XTD|MTAB_VDV, 0, "MODEL", "MODEL={8200|8250}",                   \
                              &cpu_set_model, &cpu_show_model, NULL, "Set/Display processor model" }, \
                        CPU_VMB_MODIFIER

/* Memory */

#define MAXMEMWIDTH     22                              /* max mem, std MS820 */
#define MAXMEMSIZE      (1 << MAXMEMWIDTH)
#define MAXMEMWIDTH_X   29                              /* max mem, extended */
#define MAXMEMSIZE_X    (1 << MAXMEMWIDTH_X)
#define INITMEMSIZE     (1 << MAXMEMWIDTH)              /* initial memory size */
#define MEMSIZE         (cpu_unit.capac)
#define ADDR_IS_MEM(x)  (((uint32) (x)) < MEMSIZE)
#define MEM_MODIFIERS   { UNIT_MSIZE, (1u << 22), NULL,  "4M", &cpu_set_size, NULL, NULL, "Set Memory to 4M bytes" },                   \
                        { UNIT_MSIZE, (1u << 23), NULL,  "8M", &cpu_set_size, NULL, NULL, "Set Memory to 8M bytes" },                   \
                        { UNIT_MSIZE, (1u << 24), NULL, "16M", &cpu_set_size, NULL, NULL, "Set Memory to 16M bytes" },                  \
                        { UNIT_MSIZE, (1u << 25), NULL, "32M", &cpu_set_size, NULL, NULL, "Set Memory to 32M bytes" },                  \
                        { UNIT_MSIZE, (1u << 25) + (1u << 24), NULL, "48M", &cpu_set_size, NULL, NULL, "Set Memory to 48M bytes" },     \
                        { UNIT_MSIZE, (1u << 26), NULL, "64M", &cpu_set_size, NULL, NULL, "Set Memory to 64M bytes" },                  \
                        { UNIT_MSIZE, (1u << 27), NULL, "128M", &cpu_set_size, NULL, NULL, "Set Memory to 128M bytes" },                \
                        { UNIT_MSIZE, (1u << 28), NULL, "256M", &cpu_set_size, NULL, NULL, "Set Memory to 256M bytes" },                \
                        { UNIT_MSIZE, (1u << 29), NULL, "512M", &cpu_set_size, NULL, NULL, "Set Memory to 512M bytes" },                \
                        { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "MEMORY", NULL, NULL, &cpu_show_memory, NULL, "Display memory configuration" }
extern t_stat cpu_show_memory (FILE* st, UNIT* uptr, int32 val, CONST void* desc);

/* Memory boards (vax820_mem.c): SET CPU nM sets the board table
   (mctl_cpu_size); MCTL_RESIZE as cpu_set_size's desc marks the resizing
   by the boards themselves (SET MCTLn TYPE, ENABLED, DISABLED) */
#define MCTL_RESIZE     ((void *) &mctl_resize_tag)
extern int32 mctl_resize_tag;
extern t_stat mctl_cpu_size_check (uint32 size);
extern void mctl_cpu_size (uint32 size);
extern t_bool mctl_board_node (int32 i, int32 *node);  /* present board's node */
extern t_stat mctl_build_nexus (void);
extern void mctl_warn_count (const char *prefix);      /* more than 8 boards */

/* VAXBI configuration (vax820_bi.c) */

extern t_stat bi_get_node (CONST char *cptr, DEVICE *dptr, int32 unit, int32 *node);
extern DEVICE *bi_node_owner (int32 node, DEVICE *skip, int32 skip_unit, int32 *unit);
extern t_stat bi_realism_rules (DEVICE *chg, int32 chg_node, const char *prefix);
extern t_stat bi_set_node_rules (DEVICE *dptr, int32 node);
extern int32 ka_node (int32 cpu);                       /* vax820_ka.c */
extern int32 ka_cpu_of_node (int32 node);
extern int32 uba_node (void);                           /* vax820_uba.c */

/* Node window space */

#define WINAWIDTH       18                              /* VAXBI node window width */
#define WINSIZE         (1u << WINAWIDTH)               /* VAXBI node window length */
#define WINBASE         0x20400000                      /* VAXBI node window base */
#define WINADDR(n)      (WINBASE + (n << WINAWIDTH))    /* node -> window addr */

/* Unibus I/O registers */

#define UBADDRWIDTH     18                              /* Unibus addr width */
#define UBADDRSIZE      (1u << UBADDRWIDTH)             /* Unibus addr length */
#define UBADDRMASK      (UBADDRSIZE - 1)                /* Unibus addr mask */
#define IOPAGEAWIDTH    13                              /* IO addr width */
#define IOPAGESIZE      (1u << IOPAGEAWIDTH)            /* IO page length */
#define IOPAGEMASK      (IOPAGESIZE - 1)                /* IO addr mask */
/* The Unibus devices' addresses (DIBs, SHOW dev ADDRESS, the I/O page
   dispatch) are kept in a canonical window, that of node 0, the DWBUA's
   default node; they are constants of the device code.  The DWBUA's real
   window follows its node (uba_winbase, SET UBA NODE=n): ReadIO and
   WriteIO move an access in it to the canonical window. */
#define UBADDRBASE      WINADDR(0)                      /* Unibus addr base (canonical) */
#define IOPAGEBASE      (UBADDRBASE + 0x3E000)          /* IO page base */
/* I/O space: the DWBUA's Unibus window (not while SET UBA DISABLE, the
   VAXBI-only mode) and the KLESI-B's internal Unibus window (kb_winbase:
   its node's window, 0 while the KLESI-B (TB) is disabled) */
extern uint32 uba_win_ena;                              /* DWBUA window enabled */
extern uint32 uba_winbase;                              /* DWBUA window (its node's) */
extern uint32 kb_winbase;                               /* KLESI-B window, 0 = none */
#define ADDR_IS_KB(x)   ((kb_winbase != 0) && \
                        ((((uint32) (x)) - kb_winbase) < UBADDRSIZE))
#define ADDR_IS_IO(x)   (((uba_win_ena != 0) && \
                        ((((uint32) (x)) - uba_winbase) < UBADDRSIZE)) || \
                        ADDR_IS_KB (x))
#define ADDR_IS_IOP(x)  (((uint32) (x)) >= IOPAGEBASE)

/* Nexus register space */

#define REGAWIDTH       17                              /* REG addr width */
#define REG_V_NEXUS     13                              /* nexus number */
#define REG_M_NEXUS     0xF
#define REG_V_OFS       2                               /* register number */
#define REG_M_OFS       0x7FF   
#define REGSIZE         (1u << REGAWIDTH)               /* REG length */
#define REGBASE         0x20000000                      /* REG addr base */
#define ADDR_IS_REG(x)  ((((uint32) (x)) >= REGBASE) && \
                        (((uint32) (x)) < (REGBASE + REGSIZE)))
#define NEXUS_GETNEX(x) (((x) >> REG_V_NEXUS) & REG_M_NEXUS)
#define NEXUS_GETOFS(x) (((x) >> REG_V_OFS) & REG_M_OFS)

/* Watch Chip */

#define WATCHWIDTH      7                               /* WATCH addr width */
#define WATCHSIZE       (1u << WATCHWIDTH)              /* WATCH length: 200B 8000 -
                                                           200B 807F (before:
                                                           REGAWIDTH, 128 KB) */
#define WATCHBASE       0x200B8000                      /* WATCH addr base */

/* Other address spaces */

#define ADDR_IS_ROM(x)  (0)
#define ADDR_IS_CDG(x)  (0)
#define ADDR_IS_NVR(x)  (0)

/* Unibus I/O modes */

#define READ            0                               /* PDP-11 compatibility */
#define WRITE           (L_WORD)
#define WRITEB          (L_BYTE)

/* Common CSI flags */

#define CSR_V_GO        0                               /* go */
#define CSR_V_IE        6                               /* interrupt enable */
#define CSR_V_DONE      7                               /* done */
#define CSR_V_BUSY      11                              /* busy */
#define CSR_V_ERR       15                              /* error */
#define CSR_GO          (1u << CSR_V_GO)
#define CSR_IE          (1u << CSR_V_IE)
#define CSR_DONE        (1u << CSR_V_DONE)
#define CSR_BUSY        (1u << CSR_V_BUSY)
#define CSR_ERR         (1u << CSR_V_ERR)

/* Timers */

#define TMR_CLK         0                               /* 100Hz clock */

/* I/O system definitions */

#define DZ_MUXES        4                               /* max # of DZV muxes */
#define VH_MUXES        4                               /* max # of DHU muxes */
#define DLX_LINES       16                              /* max # of KL11/DL11's */
#define DCX_LINES       16                              /* max # of DC11's */
#define DUP_LINES       8                               /* max # of DUP11's */
#define MT_MAXFR        (1 << 16)                       /* magtape max rec */

#define DEV_V_UBUS      (DEV_V_UF + 0)                  /* Unibus */
#define DEV_V_MBUS      (DEV_V_UF + 1)                  /* Massbus */
#define DEV_V_NEXUS     (DEV_V_UF + 2)                  /* Nexus */
#define DEV_V_FFUF      (DEV_V_UF + 3)                  /* first free flag */
#define DEV_UBUS        (1u << DEV_V_UBUS)
#define DEV_MBUS        (1u << DEV_V_MBUS)
#define DEV_NEXUS       (1u << DEV_V_NEXUS)
#define DEV_QBUS        (0)
#define DEV_Q18         (0)

#define UNIBUS          TRUE                            /* Unibus only */

#define DEV_RDX         16                              /* default device radix */

/* Device information block 

   For Massbus devices,
        ba      =       Massbus number
        lnt     =       Massbus ctrl type
        ack[0]  =       abort routine

   For Nexus devices,
        ba      =       Nexus number
        lnt     =       number of consecutive nexi */

#define VEC_DEVMAX      8                               /* max device vec (DMF32 has 8) */

typedef struct {
    uint32              ba;                             /* base addr */
    uint32              lnt;                            /* length */
    t_stat              (*rd)(int32 *dat, int32 ad, int32 md);
    t_stat              (*wr)(int32 dat, int32 ad, int32 md);
    int32               vnum;                           /* vectors: number */
    int32               vloc;                           /* locator */
    int32               vec;                            /* value */
    int32               (*ack[VEC_DEVMAX])(void);       /* ack routine */
    uint32              ulnt;                           /* IO length per-device */
                                                        /* Only need to be populated */
                                                        /* when numunits != num devices */
    int32               numc;                           /* Number of controllers */
                                                        /* this field handles devices */
                                                        /* where multiple instances are */
                                                        /* simulated through a single */
                                                        /* DEVICE structure (e.g., DZ, VH, DL, DC). */
                                                        /* Populated by auto-configure */
    DEVICE              *dptr;                          /* back pointer to related device */
                                                        /* Populated by auto-configure */
    } DIB;

/* Unibus I/O page layout - XUB,RQB,RQC,RQD float based on number of DZ's
   Massbus devices (RP, TU) do not appear in the Unibus IO page */

#define IOBA_AUTO       (0)                             /* Assigned by Auto Configure */

/* Interrupt assignments; within each level, priority is right to left */

#define INT_V_DTA       0                               /* BR6 */
#define INT_V_CR        1

#define INT_V_DZRX      0                               /* BR5 */
#define INT_V_DZTX      1
#define INT_V_HK        2
#define INT_V_RL        3
#define INT_V_RQ        4
#define INT_V_TQ        5
#define INT_V_TS        6
#define INT_V_RY        7
#define INT_V_XU        8
#define INT_V_DMCRX     9
#define INT_V_DMCTX     10
#define INT_V_DUPRX     11
#define INT_V_DUPTX     12
#define INT_V_RK        13
#define INT_V_CH        14
#define INT_V_UW        15
#define INT_V_PCL       16
#define INT_V_KMS       17

#define INT_V_LPT       0                               /* BR4 */
#define INT_V_PTR       1
#define INT_V_PTP       2
//#define XXXXXXXX        3                             /* Former CR */
#define INT_V_VHRX      4
#define INT_V_VHTX      5
#define INT_V_TDRX      6
#define INT_V_TDTX      7

#define INT_DTA         (1u << INT_V_DTA)
#define INT_CR          (1u << INT_V_CR)
#define INT_DZRX        (1u << INT_V_DZRX)
#define INT_DZTX        (1u << INT_V_DZTX)
#define INT_HK          (1u << INT_V_HK)
#define INT_RL          (1u << INT_V_RL)
#define INT_RQ          (1u << INT_V_RQ)
#define INT_TQ          (1u << INT_V_TQ)
#define INT_TS          (1u << INT_V_TS)
#define INT_RY          (1u << INT_V_RY)
#define INT_XU          (1u << INT_V_XU)
#define INT_LPT         (1u << INT_V_LPT)
#define INT_VHRX        (1u << INT_V_VHRX)
#define INT_VHTX        (1u << INT_V_VHTX)
#define INT_PTR         (1u << INT_V_PTR)
#define INT_PTP         (1u << INT_V_PTP)
#define INT_DMCRX       (1u << INT_V_DMCRX)
#define INT_DMCTX       (1u << INT_V_DMCTX)
#define INT_DUPRX       (1u << INT_V_DUPRX)
#define INT_DUPTX       (1u << INT_V_DUPTX)
#define INT_RK          (1u << INT_V_RK)
#define INT_TDRX        (1u << INT_V_TDRX)
#define INT_TDTX        (1u << INT_V_TDTX)
#define INT_CH          (1u << INT_V_CH)
#define INT_UW          (1u << INT_V_UW)
#define INT_PCL         (1u << INT_V_PCL)
#define INT_KMS         (1u << INT_V_KMS)

#define IPL_DTA         (0x16 - IPL_HMIN)
#define IPL_CR          (0x16 - IPL_HMIN)
#define IPL_DZRX        (0x15 - IPL_HMIN)
#define IPL_DZTX        (0x15 - IPL_HMIN)
/* DMF32: eight vectors at BR5, bits 24-31 (sync rx/tx, parallel A/B,
   async rx/tx, line printer, unused) */
#define INT_V_DMFSRX    24
#define INT_V_DMFSTX    25
#define INT_V_DMFDRA    26
#define INT_V_DMFDRB    27
#define INT_V_DMFARX    28
#define INT_V_DMFATX    29
#define INT_V_DMFLP     30
#define INT_V_DMFUN     31
#define INT_DMFSRX      (1u << INT_V_DMFSRX)
#define INT_DMFSTX      (1u << INT_V_DMFSTX)
#define INT_DMFDRA      (1u << INT_V_DMFDRA)
#define INT_DMFDRB      (1u << INT_V_DMFDRB)
#define INT_DMFARX      (1u << INT_V_DMFARX)
#define INT_DMFATX      (1u << INT_V_DMFATX)
#define INT_DMFLP       (1u << INT_V_DMFLP)
#define INT_DMFUN       (1u << INT_V_DMFUN)
#define IPL_DMFSRX      (0x15 - IPL_HMIN)
#define IPL_DMFSTX      (0x15 - IPL_HMIN)
#define IPL_DMFDRA      (0x15 - IPL_HMIN)
#define IPL_DMFDRB      (0x15 - IPL_HMIN)
#define IPL_DMFARX      (0x15 - IPL_HMIN)
#define IPL_DMFATX      (0x15 - IPL_HMIN)
#define IPL_DMFLP       (0x15 - IPL_HMIN)
#define IPL_DMFUN       (0x15 - IPL_HMIN)
#define IPL_HK          (0x15 - IPL_HMIN)
#define IPL_RL          (0x15 - IPL_HMIN)
#define IPL_RQ          (0x15 - IPL_HMIN)
#define IPL_TQ          (0x15 - IPL_HMIN)
#define IPL_TS          (0x15 - IPL_HMIN)
#define IPL_RY          (0x15 - IPL_HMIN)
#define IPL_XU          (0x15 - IPL_HMIN)
#define IPL_CH          (0x15 - IPL_HMIN)
#define IPL_LPT         (0x14 - IPL_HMIN)
#define IPL_PTR         (0x14 - IPL_HMIN)
#define IPL_PTP         (0x14 - IPL_HMIN)
#define IPL_VHRX        (0x14 - IPL_HMIN)
#define IPL_VHTX        (0x14 - IPL_HMIN)
#define IPL_DMCRX       (0x15 - IPL_HMIN)
#define IPL_DMCTX       (0x15 - IPL_HMIN)
#define IPL_DUPRX       (0x15 - IPL_HMIN)
#define IPL_DUPTX       (0x15 - IPL_HMIN)
#define IPL_RK          (0x15 - IPL_HMIN)
#define IPL_TDRX        (0x14 - IPL_HMIN)
#define IPL_TDTX        (0x14 - IPL_HMIN)
#define IPL_UW          (0x15 - IPL_HMIN)
#define IPL_PCL         (0x15 - IPL_HMIN)
#define IPL_KMS         (0x15 - IPL_HMIN)

/* Device vectors */

#define VEC_AUTO        (0)                             /* Assigned by Auto Configure */
#define VEC_FLOAT       (0)                             /* Assigned by Auto Configure */

#define VEC_QBUS        0
#define VEC_Q           0000

/* Interrupt macros */

#define IVCL(dv)        ((IPL_##dv * 32) + INT_V_##dv)
#define NVCL(dv)        ((IPL_##dv * 32) + TR_##dv)
#define IREQ(dv)        int_req[IPL_##dv]
#define SET_INT(dv)     int_req[IPL_##dv] = int_req[IPL_##dv] | (INT_##dv)
#define CLR_INT(dv)     int_req[IPL_##dv] = int_req[IPL_##dv] & ~(INT_##dv)
#define IORETURN(f,v)   ((f)? (v): SCPE_OK)             /* cond error return */

/* Boot definitions */

#define BOOT_MB         0                               /* device codes */
#define BOOT_HK         1                               /* for VMB */
#define BOOT_RL         2
#define BOOT_UDA        17
#define BOOT_BDA        33                              /* KDB50 (BTD$K_BDA) */
#define BOOT_CS         64

/* Function prototypes for I/O */

int32 Map_ReadB (uint32 ba, int32 bc, uint8 *buf);
int32 Map_ReadW (uint32 ba, int32 bc, uint16 *buf);
int32 Map_WriteB (uint32 ba, int32 bc, const uint8 *buf);
int32 Map_WriteW (uint32 ba, int32 bc, const uint16 *buf);

int32 mba_rdbufW (uint32 mbus, int32 bc, uint16 *buf);
int32 mba_wrbufW (uint32 mbus, int32 bc, const uint16 *buf);
int32 mba_chbufW (uint32 mbus, int32 bc, uint16 *buf);
int32 mba_get_bc (uint32 mbus);
void mba_upd_ata (uint32 mbus, uint32 val);
void mba_set_exc (uint32 mbus);
void mba_set_don (uint32 mbus);
void mba_set_enbdis (DEVICE *dptr);
t_stat mba_show_num (FILE *st, UNIT *uptr, int32 val, CONST void *desc);

t_stat show_nexus (FILE *st, UNIT *uptr, int32 val, CONST void *desc);

/* Function prototypes for system-specific unaligned support
   8200 treats unaligned like aligned? */

#define ReadIOU(p,l)        ReadIO (p,l)
#define ReadRegU(p,l)       ReadReg (p,l)
#define WriteIOU(p,v,l)     WriteIO (p, v, l)
#define WriteRegU(p,v,l)    WriteReg (p, v, l)

#if defined (VAX_MP)
/* The state of a processor that is not running (vax_cpu.c, cpu_mp_switch);
   the KA1 device shows the secondary's (vax820_ka.c) */

typedef struct {
    int32       R[16];                                  /* general registers */
    int32       STK[5];                                 /* stack pointers */
    int32       PSL;                                    /* PSL, with the cc's */
    int32       SCBB, PCBB;
    int32       P0BR, P0LR, P1BR, P1LR, SBR, SLR;
    int32       SISR, ASTLVL, mapen, pme;
    int32       trpirq, hlt_pin, mem_err, crd_err;
    int32       p1, p2, mxpr_cc_vc, badabo;
    int32       mchk_va, mchk_ref;
    } CPU_CTX;
#endif

#include "pdp11_io_lib.h"
#include "vax_bi.h"

/* Function prototypes for virtual and physical memory interface (inlined) */

#include "vax_mmu.h"

#endif
