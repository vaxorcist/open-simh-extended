/* vax_xmi.h: XMI bus, shared by the XMI systems

   Copyright (c) 2026, Ulli (open-simh-extended); written by Claude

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

   22-Dec-2026  Ulli    xmi_wr_vmask, xmi_cmdr_err (phase 3)
   21-Dec-2026  Ulli    First version (docs/VAX6000_plan.md, phase 2,
                        decision D-7: general enough for later XMI options)

   The XMI is the system bus of the VAX 6000 family (DEC: EK-620AA-TM-001,
   VAX 6200 System Technical User's Guide, chapter 2).  This module holds
   what every XMI system has in common:

   - the node table: up to 14 nodes, node IDs 1-E (the slot numbers); a
     system's devices register their nodes with xmi_add_node when the
     table is built (the system's build_dib_tab), so that later XMI
     options (DEMNA, KDM70, CIXMI) only need an XMI_NODE of their own;
   - node space: 512 KB per node at 2180 0000 + node * 8 0000; the
     registers every node has (XDEV at +0, XBER at +4, XFADR at +8 for
     commanders) are handled here, all others by the node's own rd/wr
     routines (a node's wr gets the written data in place; xmi_wr_vmask
     says which bytes were written);
   - the commander's error status: a transaction that no node answers
     (no node at that slot, or a register the node does not have) ends
     in a command NO ACK; the commander's XBER gets CNAK, the failing
     command and commander ID, its XFADR the failing length and address
     (xmi_cnak), and the system decides what the commander does with it
     (a machine check on a read, an error interrupt on a write);
   - SHOW XMI, and EXAMINE/DEPOSIT XMI <address> for node space (SCP's
     EXAMINE of the CPU only reaches memory).

   Not here: INTR/IDENT with destination masks and IVINTR are the
   system's (vax6000_ka.c, vax6000_xbi.c), I/O adapter space the
   adapters' (vax6000_xbi.c); NRST self-test timing is not modelled.

   All XMI facts are from EK-620AA-TM-001 (page numbers are the manual's);
   facts only, in our own words.
*/

#ifndef VAX_XMI_H_
#define VAX_XMI_H_      0

#include "sim_defs.h"

/* Node IDs and node space (2-12..2-15) */

#define XMI_NODES       16                              /* node ID field <3:0> */
#define XMI_NODE_MIN    1                               /* lowest slot/node ID */
#define XMI_NODE_MAX    0xE                             /* highest slot/node ID */
#define XMI_NODESPACE   0x21800000                      /* "node 0" base */
#define XMI_V_NODESIZE  19                              /* 512 KB per node */
#define XMI_NODESIZE    (1u << XMI_V_NODESIZE)
#define XMI_NODEADDR(n) (XMI_NODESPACE + ((uint32) (n) << XMI_V_NODESIZE))
#define ADDR_IS_XMINODE(x) ((((uint32) (x)) - XMI_NODESPACE) < \
                        (XMI_NODES << XMI_V_NODESIZE))  /* 2180 0000-21FF FFFF */
#define XMI_GETNODE(x)  ((int32) ((((uint32) (x)) - XMI_NODESPACE) >> XMI_V_NODESIZE))
#define XMI_GETOFS(x)   (((uint32) (x)) & (XMI_NODESIZE - 1))

/* Registers every node has (table 2-11) */

#define XMI_XDEV        0x00                            /* device register */
#define XMI_XBER        0x04                            /* bus error register */
#define XMI_XFADR       0x08                            /* failing address (commanders) */

/* XDEV (2-42): <31:16> device revision, <15:0> device type; <15:8> of the
   type is the class (CPU 80, memory 40, I/O 20) */

#define XDEV_V_REV      16
#define XDEV_M_REV      0xFFFF
#define XDEV_M_TYPE     0xFFFF
#define XDEV_KA62A      0x8001                          /* KA62A CPU module */
#define XDEV_MS62A      0x4001                          /* MS62A memory module */
#define XDEV_DWMBA      0x2001                          /* DWMBA/A XMI-to-VAXBI adapter */

/* XBER (2-44..2-50) */

#define XBER_ES         0x80000000                      /* error summary (RO) */
#define XBER_NRST       0x40000000                      /* node reset (R/W) */
#define XBER_NHALT      0x20000000                      /* node halt (R/W) */
#define XBER_XBAD       0x10000000                      /* XMI BAD (R/W, processors) */
#define XBER_CC         0x08000000                      /* corrected confirmation (W1C) */
#define XBER_XFAULT     0x04000000                      /* XMI FAULT (W1C) */
#define XBER_WEI        0x02000000                      /* write error IVINTR (W1C) */
#define XBER_IPE        0x01000000                      /* inconsistent parity (W1C) */
#define XBER_PE         0x00800000                      /* parity error (W1C) */
#define XBER_WSE        0x00400000                      /* write sequence error (W1C) */
#define XBER_RIDNAK     0x00200000                      /* read/IDENT data NO ACK (W1C) */
#define XBER_WDNAK      0x00100000                      /* write data NO ACK (W1C) */
#define XBER_CRD        0x00080000                      /* corrected read data (W1C) */
#define XBER_NRR        0x00040000                      /* no read response (W1C) */
#define XBER_RSE        0x00020000                      /* read sequence error (W1C) */
#define XBER_RER        0x00010000                      /* read error response (W1C) */
#define XBER_CNAK       0x00008000                      /* command NO ACK (W1C) */
#define XBER_TTO        0x00002000                      /* transaction timeout (W1C) */
#define XBER_NSES       0x00001000                      /* node-specific error summary (RO) */
#define XBER_ETF        0x00000800                      /* extended test fail (W1C) */
#define XBER_STF        0x00000400                      /* self-test fail (W1C) */
#define XBER_V_FCID     4                               /* failing commander ID (RO) */
#define XBER_M_FCID     0x3F
#define XBER_V_FCMD     0                               /* failing command (RO) */
#define XBER_M_FCMD     0xF
#define XBER_ERRS       (XBER_CC | XBER_XFAULT | XBER_WEI | XBER_IPE | \
                        XBER_PE | XBER_WSE | XBER_RIDNAK | XBER_WDNAK | \
                        XBER_CRD | XBER_NRR | XBER_RSE | XBER_RER | \
                        XBER_CNAK | XBER_TTO)           /* the bits ES sums up */
#define XBER_CMDR_ERRS  (XBER_CRD | XBER_NRR | XBER_RSE | XBER_RER | \
                        XBER_CNAK | XBER_TTO)           /* a commander's errors */
#define XBER_CTL        (XBER_NRST | XBER_NHALT | XBER_XBAD) /* R/W control bits */

/* XFADR (2-51): <31:30> failing length, <29:0> failing address */

#define XFADR_V_FLN     30
#define XFADR_ADDR      0x3FFFFFFF

/* Command codes (table 2-8) and length codes (table 2-9) */

#define XMI_CMD_READ    0x1                             /* read */
#define XMI_CMD_IREAD   0x2                             /* interlock read */
#define XMI_CMD_UWMASK  0x6                             /* unlock write mask */
#define XMI_CMD_WMASK   0x7                             /* write mask */
#define XMI_CMD_INTR    0x8                             /* interrupt */
#define XMI_CMD_IDENT   0x9                             /* identify */
#define XMI_CMD_IVINTR  0xF                             /* implied vector interrupt */

#define XMI_LEN_HEX     0                               /* hexword */
#define XMI_LEN_LONG    1                               /* longword (I/O space) */
#define XMI_LEN_QUAD    2                               /* quadword */
#define XMI_LEN_OCTA    3                               /* octaword */

/* One XMI node

   A device fills in the fields above "set by xmi_add_node" and registers
   the node; xdev and xber are the node's own XDEV and XBER, which this
   module reads and writes for it.  xber_impl names the XBER bits the
   node implements (all others read as zero; XBER_ES, XBER_NSES and the
   failing command and commander fields are always handled here).

   rd/wr give the node's other registers (offset in node space, longword
   offsets only: XMI I/O transactions are longword transactions); they
   return FALSE for an offset the node does not answer, which is then a
   command NO ACK.  rd must have no side effects (EXAMINE XMI uses it).

   ctl is called after a write to XBER that set NRST or NHALT (bit = the
   bit that went from 0 to 1), so that the node can reset or halt itself;
   it may be NULL.  nses returns the node's node-specific error summary
   (XBER <12>); it may be NULL. */

typedef struct xmi_node XMI_NODE;
struct xmi_node {
    const char  *name;                                  /* module name (SHOW XMI) */
    DEVICE      *dev;                                   /* owning device */
    uint32      xdev;                                   /* XDEV */
    uint32      xber;                                   /* XBER (ES, NSES computed) */
    uint32      xfadr;                                  /* XFADR (commanders) */
    uint32      xber_impl;                              /* XBER bits implemented */
    t_bool      cmdr;                                   /* commander: has XFADR */
    t_bool      (*rd)(XMI_NODE *xn, uint32 ofs, uint32 *val);
    t_bool      (*wr)(XMI_NODE *xn, uint32 ofs, uint32 val, int32 lnt);
    void        (*ctl)(XMI_NODE *xn, uint32 bit);       /* NRST/NHALT written */
    t_bool      (*nses)(XMI_NODE *xn);                  /* node-specific errors? */
    void        *ctx;                                   /* the device's own data */
    /* set by xmi_add_node: */
    int32       node;                                   /* node ID (slot) */
    };

extern XMI_NODE *xmi_tab[XMI_NODES];                    /* node ID -> node */
extern DEVICE xmi_dev;

void xmi_init_tab (void);
t_stat xmi_add_node (XMI_NODE *xn, int32 node);
uint32 xmi_xber_rd (XMI_NODE *xn);
t_bool xmi_rd (uint32 pa, uint32 *val);
t_bool xmi_wr (uint32 pa, uint32 val, int32 lnt);
void xmi_cnak (XMI_NODE *cmdr, int32 cmd, int32 len, uint32 pa);
void xmi_cmdr_err (XMI_NODE *cmdr, uint32 bit, int32 cmd, int32 len, uint32 pa);
extern uint32 xmi_wr_vmask;                             /* bytes of a node write */
int32 xmi_fcid (XMI_NODE *cmdr);
t_stat xmi_show_config (FILE *st, UNIT *uptr, int32 val, CONST void *desc);

#endif
