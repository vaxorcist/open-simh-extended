/* vax_bi.h: VAXBI Standard Definitions

   Copyright (c) 2019, Matt Burke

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
   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
   THE AUTHOR BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
   IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
   CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

   Except as contained in this notice, the name of the author shall not be
   used in advertising or otherwise to promote the sale, use or other dealings
   in this Software without prior written authorization from the author.

   This file covers the VAXBI registers that are contained in the BIIC chip
   on each VAXBI node.

   23-Dec-2026  Ulli    BI_HOST: bi_there (which VAXBIs are there; NULL:
                        VAXBI 0 always, the others with a device on them)
*/

#ifndef _VAXBI_DEFS_H_
#define _VAXBI_DEFS_H_        1

/* Register Offsets */

#define BI_DTYPE        0                               /* device type */
#define BI_CSR          1                               /* control/status */
#define BI_BER          2                               /* bus error */
#define BI_EICR         3                               /* error interrupt control */
#define BI_IDEST        4                               /* interrupt destination */
#define BI_IMSK         5                               /* IPINTR mask */
#define BI_FIDEST       6                               /* force IPINTR destination */
#define BI_ISRC         7                               /* IPINTR source */
#define BI_SA           8                               /* start address */
#define BI_EA           9                               /* end address */
#define BI_BCIC         10                              /* BCI control */
#define BI_WSTS         11                              /* write status */
#define BI_FICMD        12                              /* force IPINTR command */
#define BI_UIIC         16                              /* user interface interrupt control */
#define BI_GPR0         60                              /* general purpose register 0 */
#define BI_GPR1         61                              /* general purpose register 1 */
#define BI_GPR2         62                              /* general purpose register 2 */
#define BI_GPR3         63                              /* general purpose register 3 */
#define BI_SOSR         64                              /* slave only status register */
#define BI_RXCD         128                             /* receive console data register */

/* VAXBI device types */

#define DTYPE_MS820     0x0001                          /* MS820 MOS Memory */
#define DTYPE_DWBUA     0x0102                          /* DWBUA Unibus Adapter */
#define DTYPE_KA820     0x0105                          /* KA820 CPU */
#define DTYPE_CIBCA     0x0105                          /* CI Adapter */
#define DTYPE_KDB50     0x010E                          /* Disk Adapter */
#define DTYPE_DEBNA     0x410F                          /* Ethernet Adapter */

/* VAXBI control/status register */

#define BICSR_V_IR      24                              /* interface revision */
#define BICSR_M_IR      0xFF
#define BICSR_V_IF      16                              /* interface type */
#define BICSR_M_IF      0xFF
#define BICSR_HES       0x00008000                      /* hard error summary */
#define BICSR_SES       0x00004000                      /* soft error summary */
#define BICSR_INI       0x00002000                      /* initialise */
#define BICSR_BRK       0x00001000                      /* broke - NI */
#define BICSR_STS       0x00000800                      /* self test status */
#define BICSR_RST       0x00000400                      /* node reset */
#define BICSR_UWP       0x00000100                      /* unlock write pending */
#define BICSR_HIE       0x00000080                      /* hard error interrupt en */
#define BICSR_SIE       0x00000040                      /* soft error interrupt en */
#define BICSR_AC        0x00000030                      /* arbitration control */
#define BICSR_NODE      0x0000000F                      /* BI node ID */
#define BICSR_RW        (BICSR_HIE | BICSR_SIE | BICSR_AC)
#define BICSR_RD        0xFFFFFDFF

/* VAXBI bus error register */

#define BIBER_NMR       0x40000000                      /* no ACK to multi resp command */
#define BIBER_MTCE      0x20000000                      /* master transmit check error */
#define BIBER_CTE       0x10000000                      /* control transmit error */
#define BIBER_MPE       0x08000000                      /* master parity error */
#define BIBER_ISE       0x04000000                      /* interlock sequence error */
#define BIBER_TDF       0x02000000                      /* transmitter during fault */
#define BIBER_IVE       0x01000000                      /* ident vector error */
#define BIBER_CPE       0x00800000                      /* command parity error */
#define BIBER_SPE       0x00400000                      /* slave parity error */
#define BIBER_RDS       0x00200000                      /* read data substitute */
#define BIBER_RTO       0x00100000                      /* retry timeout */
#define BIBER_STO       0x00080000                      /* stall timeout */
#define BIBER_BTO       0x00040000                      /* bus timeout */
#define BIBER_NEX       0x00020000                      /* nonexistant address */
#define BIBER_ICE       0x00010000                      /* illegal confirmation error */
#define BIBER_UPE       0x00000008                      /* user parity enable */
#define BIBER_IPE       0x00000004                      /* ID parity error */
#define BIBER_CRD       0x00000002                      /* corrected read data */
#define BIBER_NPE       0x00000001                      /* null bus parity error */
#define BIBER_RD        0xFFFF000F
#define BIBER_W1C       0xFFFF0007

/* VAXBI error interrupt control register */

#define BIECR_ABO       0x01000000                      /* interrupt abort */
#define BIECR_COM       0x00800000                      /* interrupt complete */
#define BIECR_SNT       0x00200000                      /* interrupt sent */
#define BIECR_FRC       0x00100000                      /* force */
#define BIECR_LVL       0x000F0000                      /* interrupt level */
#define BIECR_V_LVL     16
#define BIECR_M_LVL     0xF
#define BIECR_VEC       0x00003FFC                      /* vector */
#define BIECR_RW        0x001F3FFC
#define BIECR_W1C       0x01A00000
#define BIECR_RD        (BIECR_RW | BIECR_W1C)

/* VAXBI interrupt destination register */

#define BIID_RW         0x0000FFFF
#define BIID_RD         BIID_RW

/* VAXBI BCI control and status register */

#define BIBCI_BE        0x00020000                      /* burst enable */
#define BIBCI_IPI       0x00010000                      /* IPINTR/STOP */
#define BIBCI_MCS       0x00008000                      /* multicast enable */
#define BIBCI_BDC       0x00004000                      /* BDCST enable */
#define BIBCI_STP       0x00002000                      /* STOP enable */
#define BIBCI_RSE       0x00001000                      /* RESERVED enable */
#define BIBCI_IDE       0x00000800                      /* IDENT enable */
#define BIBCI_IVE       0x00000400                      /* INVAL enable */
#define BIBCI_WRI       0x00000200                      /* WRITE invalidate enable */
#define BIBCI_UCE       0x00000100                      /* user CSR space enable */
#define BIBCI_BIE       0x00000080                      /* BIIC CSR space enable */
#define BIBCI_INE       0x00000040                      /* INTR enable */
#define BIBCI_IPE       0x00000020                      /* IPINTR enable */
#define BIBCI_PEN       0x00000010                      /* pipeline next enable */
#define BIBCI_RTO       0x00000008                      /* RTO EV enable */
#define BIBCI_RW        0x0003FFF8
#define BIBCI_RD        (BIBCI_RW)

/* VAXBI user interface interrupt control register */

#define BIICR_ABO       0xF0000000                      /* interrupt abort */
#define BIICR_ITC       0x0F000000                      /* interrupt complete */
#define BIICR_SNT       0x00F00000                      /* interrupt sent */
#define BIICR_FRC       0x000F0000                      /* force */
#define BIICR_EXV       0x00008000                      /* external vector */
#define BIICR_VEC       0x00003FFC                      /* vector */
#define BIICR_RW        0x000FBFFC
#define BIICR_W1C       0xFFF00000
#define BIICR_RD        (BIICR_RW | BIICR_W1C)

typedef struct {
    uint32 dtype;
    uint32 csr;
    uint32 ber;
    uint32 eicr;
    uint32 idest;
    uint32 imsk;
    uint32 fidest;
    uint32 isrc;
    uint32 sa;
    uint32 ea;
    uint32 bcic;
    uint32 wsts;
    uint32 ficmd;
    uint32 uiic;
    uint32 gpr0;
    uint32 gpr1;
    uint32 gpr2;
    uint32 gpr3;
    uint32 sosr;
    uint32 rxcd;
} BIIC;

/* Shared VAXBI code (vax_bi.c): the node dispatch and the configuration
   helpers, for the VAX 8200 (KA820 node) and the VAX 8800 family (NBIB).
   Each model defines bi_host: its BI memory boards (the units of one
   device, NULL if none) and its notes for SHOW BI NODES. */

typedef struct {
    DEVICE      *mem_dev;                               /* memory boards' device */
    int32       mem_boards;                             /* its number of units */
    t_bool      (*mem_board_node)(int32 board, int32 *node);
    void        (*mem_board_text)(int32 board, char *buf, size_t lnt);
    void        (*node_text)(int32 node, int32 dtype, char *buf, size_t lnt);
    DEVICE      *(*host_node)(int32 nexus);             /* the model's own node */
                                                        /* (NBIB) there, or NULL */
    int32       (*bi_count)(void);                      /* VAXBIs of the model now */
                                                        /* (NULL: BI_NUM) */
    void        (*bi_text)(int32 bi, char *buf, size_t lnt); /* SHOW BI NODES heading */
                                                        /* of VAXBI bi (NULL: VAX
                                                           8800 NBI text) */
    t_bool      (*bi_there)(int32 bi);                  /* VAXBI bi there? (NULL: */
                                                        /* VAXBI 0 always, the
                                                           others with a device on
                                                           them; the VAX 8200 and
                                                           8800 leave it out) */
    } BI_HOST;

/* Several VAXBIs (VAX 8800 family: up to 2 NBIs with 2 VAXBIs each): a BI
   device's DIB base address is its "nexus", BI number * 16 + node (the
   same value as a VMB boot's R1: <6:4> BI, <3:0> node).  A model with
   one VAXBI (VAX 8200) has nexus = node.  The interrupt requests
   (nexus_req, one bit per nexus and BR level) are kept by the model: one
   32-bit word per level when NEXUS_NUM <= 32 (VAX 8200), else
   BI_REQ_WORDS words per level, word w for nexus 32w to 32w+31 (VAX 8800
   family: one word per NBI).  The BI devices use BI_REQ_SET/CLR/TST.
   NEXUS_NODEADDR gives a nexus's node space address. */

#if !defined (BI_NUM)
#define BI_NUM          1                               /* VAXBIs */
#endif
#if (NEXUS_NUM <= 32)
extern uint32 nexus_req[NEXUS_HLVL];
#define BI_REQ_SET(l,n) (nexus_req[l] |= (1u << (n)))
#define BI_REQ_CLR(l,n) (nexus_req[l] &= ~(1u << (n)))
#define BI_REQ_TST(l,n) ((nexus_req[l] >> (n)) & 1)
#else
#define BI_REQ_WORDS    ((NEXUS_NUM + 31) / 32)
extern uint32 nexus_req[NEXUS_HLVL][BI_REQ_WORDS];
#define BI_REQ_SET(l,n) (nexus_req[l][(n) >> 5] |= (1u << ((n) & 0x1F)))
#define BI_REQ_CLR(l,n) (nexus_req[l][(n) >> 5] &= ~(1u << ((n) & 0x1F)))
#define BI_REQ_TST(l,n) ((nexus_req[l][(n) >> 5] >> ((n) & 0x1F)) & 1)
#endif
#define BI_NEXUS_MASK   0x7F                            /* DIB ba -> nexus (<6:4> */
                                                        /* BI, <3:0> node) */
#define BI_NEXUS_BI(x)  ((x) >> 4)                      /* nexus -> BI number */
#define BI_NEXUS_NODE(x) ((x) & 0xF)                    /* nexus -> node on its BI */
#if !defined (BI_WINADDR)                               /* a node window's VAXBI */
#define BI_WINADDR(x)   WINADDR (x)                     /* address (the BIIC's SADR) */
#endif                                                  /* = the CPU's (VAX 8200) */
#if !defined (NEXUS_NODEADDR)
#define NEXUS_NODEADDR(x) (REGBASE + ((x) << REG_V_NEXUS))
#endif

/* SET dev BI=b (models with more than one VAXBI): one MTAB entry for every
   BI device, next to its NODE entry; it moves the device to node n of BI
   b through the device's own SET NODE routine */

#if (BI_NUM > 1)
#if !defined (BI_HELP_BI)                               /* the model's text for */
#define BI_HELP_BI      "VAXBI number of the device (b / 2 = NBI, b % 2 = its BI; 0-3, 8810-8840 0-5)"
#endif                                                  /* SET dev BI=b */
#define BI_MTAB_BI      { MTAB_XTD|MTAB_VDV|MTAB_VALR|MTAB_NMO, 0, "BI", "BI=b", \
                          &bi_set_bi, &bi_show_bi, NULL, BI_HELP_BI },
#else
#define BI_MTAB_BI
#endif

extern const BI_HOST bi_host;
extern int32 bi_ident_node, bi_ident_level;             /* IDENT being answered */

t_stat bi_nexus_rd (int32 nexus, int32 *val, int32 pa, int32 lnt);
t_stat bi_nexus_wr (int32 nexus, int32 val, int32 pa, int32 lnt);
t_bool bi_nexus_has_ack (int32 nexus);
int32 bi_nexus_ack (int32 nexus, int32 level);
void init_nexus_tab (void);
t_stat build_nexus_tab (DEVICE *dptr, DIB *dibp);
DEVICE *bi_node_owner (int32 node, DEVICE *skip, int32 skip_unit, int32 *unit);
t_stat bi_get_node (CONST char *cptr, DEVICE *dptr, int32 unit, int32 *node);
t_stat bi_count_rules (const char *prefix);
t_stat bi_realism_rules (DEVICE *chg, int32 chg_node, const char *prefix);
t_stat bi_set_node_rules (DEVICE *dptr, int32 node);
t_stat bi_rlz_enable_check (t_bool apply);
t_stat bi_show_nodes (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
int32 bi_merge_write (int32 old, int32 val, int32 pa, int32 lnt, uint32 w1c);
t_bool bi_present (int32 bi);
void bi_fprint_node (FILE *st, int32 nexus);
t_stat bi_set_bi (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
t_stat bi_show_bi (FILE *st, UNIT *uptr, int32 val, CONST void *desc);

#endif
