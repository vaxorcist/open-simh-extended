/* vax_demna.c: DEMNA (DEC LANcontroller 400) XMI Ethernet adapter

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

   ex           DEMNA (DEC LANcontroller 400), XMI Ethernet adapters
                (EX, EXB, EXC, EXD, EXE, EXF)

   23-Dec-2026  Ulli    ex_wrb: MP_MERGE (atomic while CPU processes run)
   23-Dec-2026  Ulli    Up to six DEMNAs (EX, EXB, EXC, EXD, EXE, EXF; EK-600EB-IN-002
                        table 3-3), XMI nodes 1-4 or B-E (EK-DEMNA-IN-001)
   23-Dec-2026  Ulli    First version (docs/VAX6000_DEMNA_design.md v1)

   The DEMNA is one XMI node (device type 0C03) with a ring-based port:
   the host keeps a Port Data Block (PDB), a command ring and a receive
   ring in its memory; the port registers at node space +100 to +118 start,
   poll and stop the port.  Facts used (in our own words; nothing copied):

   - EK-DEMNA-TM-001, DEMNA Technical Manual: the register map and the
     register fields (XDEV, XPD1/XPD2, XPST, XPUD, XPCI/XPCP/XPCS), the
     port states and their state qualifiers, the ring release function,
     the list of port commands, the PDB and ring entry outlines;
   - VMS V5.5 EXDRIVER: how the host uses them, where the manual has no
     detail (the manual points to a Programmer's Guide that is not
     available): the PDB fields VMS fills, the command ring entry (32
     bytes) and receive ring entry (16 bytes) layouts, the port command
     codes and buffers, the start-up sequence, the error codes.

   Port commands (first longword of the command buffer; the user index
   in byte 0 of the ring entry):

     1  SYSID       host information for MOP SYSID (8 bytes; stored)
     2  PARAM       parameters (40 bytes; +14 the address to use, +30
                    flags)
     3  RCCNTR      read and clear the counters (D4 bytes, counters as
                    quadwords from +0C; here: all zero)
     7  USTART      define a user (42 bytes: +4 protocol type or SAP,
                    +7 flags, +10 number of multicast addresses, +14 up
                    to 6 multicast addresses, +38 SNAP protocol ID)
     8  UCHANGE     redefine a user (same buffer)
     9  USTOP       undefine a user
   (other codes, e.g. the maintenance commands: error 1, "invalid")

   The names of codes 1 and 3 are inferred from their buffers and VMS's
   use of them (docs/VAX6000_DEMNA_design.md).

   Not modelled: the maintenance commands (READ$xxx, EE$xxx), MOP and 802
   TEST/XID handled by the port itself, the console monitor program, the
   40-bit physical address modes, error interrupts.
*/

#include "vax_defs.h"
#include "vax_xmi.h"
#include "sim_ether.h"

#if defined (VAX_6000)

/* Debug flags */

#define DBG_REG         0x0001                          /* register access */
#define DBG_PORT        0x0002                          /* port states, PDB */
#define DBG_CMD         0x0004                          /* port commands */
#define DBG_XMT         0x0008                          /* transmit */
#define DBG_RCV         0x0010                          /* receive */
#define DBG_INT         0x0020                          /* interrupts */
#define DBG_PCK         0x0040                          /* packet headers */
#define DBG_DAT         0x0080                          /* packet data */
#define DBG_ETH         0x0100                          /* Ethernet transport */

/* XMI node registers (offsets in node space) */

#define EXR_XCOMM       0x010                           /* communications */
#define EXR_XFAER       0x02C                           /* failing address extension */
#define EXR_XPD1        0x100                           /* port data 1 */
#define EXR_XPD2        0x104                           /* port data 2 */
#define EXR_XPST        0x108                           /* port status */
#define EXR_XPUD        0x10C                           /* power-up diagnostic */
#define EXR_XPCI        0x110                           /* port control: initialize */
#define EXR_XPCP        0x114                           /* port control: poll */
#define EXR_XPCS        0x118                           /* port control: shut down */

#define EX_XDEV_TYPE    0x0C03                          /* DEMNA */
#define EX_XDEV_REV     0x060A                          /* hardware F, firmware 10
                                                           (chosen; VMS V5.5 checks
                                                           for more than 0604) */
#define EX_XPUD         0xFFFF0000                      /* self-test complete, all
                                                           tests passed (chosen) */
#define EX_NUM          6                               /* up to six DEMNAs in a VAX
                                                           6000 (EK-600EB-IN-002 table 3-3) */
#define EX_XBER_IMPL    (XBER_NRST | XBER_NHALT | XBER_STF | XBER_ETF | XBER_CMDR_ERRS)

/* Port states (XPST <7:0>) and state qualifiers (<31:8>) */

#define PST_RESET       0
#define PST_UNINIT      1
#define PST_INIT        2
#define PSQ_OK          0x00
#define PSQ_BADPDB      0x03                            /* PDB address not valid */
#define PSQ_BADFLD      0x04                            /* PDB field not valid */
#define PSQ_NOTUNINIT   0x07                            /* initialize when not uninit. */
#define PSQ_BADCMD      0x08                            /* command ring entry */
#define PSQ_BADRCV      0x09                            /* receive ring entry */

/* PDB (as VMS V5.5 fills it) */

#define PDB_MODE        0x00                            /* byte: 1E = 30-bit virtual */
#define PDB_CRING       0x04                            /* command ring address */
#define PDB_CESIZE      0x0A                            /* word: command entry size */
#define PDB_RRING       0x0C                            /* receive ring address */
#define PDB_SPTLEN      0x14                            /* system page table length */
#define PDB_SPTADR      0x18                            /* system page table (physical) */
#define PDB_GPTADR      0x20                            /* global page table (virtual) */
#define PDB_HINT        0x24                            /* host interrupt data */
#define PDB_HERR        0x28                            /* host error interrupt data */
#define PDB_UBUA        0x2C                            /* driver's UBUA counter address */
#define PDB_UBUALEN     0x32                            /* word: its length */
#define PDB_PSBUA       0x34                            /* potential SBUA counter */
#define PDB_SBUA        0x3C                            /* SBUA counter */
#define PDB_DOR         0x44                            /* DOR counter */
#define PDB_SIZE        0x200

#define MODE_V30        30                              /* 30-bit virtual addresses */
#define MODE_V34        34                              /* 34-bit virtual addresses */

#define RING_SIZE       1024                            /* both rings */
#define RCV_ESIZE       16                              /* receive ring entry */

/* Ring entries: byte 3 flags */

#define RF_OWN          0x80                            /* set: the host owns it */
#define RF_ERR          0x40                            /* error (code in byte 2) */
#define RF_CMD          0x20                            /* command ring: a port command */
#define RF_PTE          0x10                            /* command ring: segment
                                                           addresses are PTE addresses */

/* Command ring entry (32 bytes): byte 0 user index, byte 1 number of
   buffer segments, byte 2 error code, byte 3 flags, +4 for the driver,
   then per segment: address, word byte offset (PTE mode), word length */

#define CE_SEG          0x08
#define CE_SEGSIZE      8
#define CE_MAXSEG       3                               /* (32-byte entries) */

/* Receive ring entry (16 bytes): word 0 receive length, byte 2 user
   index, byte 3 flags (and error), +4 buffer address, +8 segment
   length (not used by VMS), +C for the driver */

/* Port commands */

#define CMD_SYSID       1
#define CMD_PARAM       2
#define CMD_RCCNTR      3
#define CMD_USTART      7
#define CMD_UCHANGE     8
#define CMD_USTOP       9

#define ERR_INVCMD      1                               /* error codes (byte 2) */
#define ERR_BADUSER     5                               /* (VMS maps 1, 5, 6, 7, 8) */

#define PAR_APA         0x14                            /* PARAM: address to use */
#define PAR_FLAGS       0x30
#define PAR_SIZE        0x40

#define US_PTYPE        0x04                            /* USTART: type / SAP */
#define US_FLAGS        0x07
#define US_NMC          0x10                            /* number of multicasts */
#define US_MC           0x14                            /* the multicast addresses */
#define US_PID          0x38                            /* SNAP protocol ID */
#define US_SIZE         0x42
#define USF_802         0x10                            /* 802 user (SAP/SNAP) */
#define USF_SNAP        0x04
#define USF_ALLMC       0x80                            /* (taken as all multicasts) */
#define US_MAXMC        6
#define EX_MAXUSER      64

typedef struct {
    t_bool      used;
    uint8       flags;
    uint8       ptype[2];                               /* type (wire order) or SAP */
    uint8       pid[5];                                 /* SNAP protocol ID */
    int32       nmc;
    ETH_MAC     mc[US_MAXMC];
    } EX_USER;

#define EX_RQ_MAX       64                              /* frames waiting for a buffer */

typedef struct {
    uint32      len;                                    /* with the CRC */
    uint8       msg[ETH_FRAME_SIZE];
    } EX_FRAME;

/* State: one context per DEMNA; the code uses the current one (exc)
   through the ex_xxx names below */

typedef struct {
    XMI_NODE    xn;
    uint32      xpd1, xpd2, xpst, xcomm;
    uint32      pdb;                                    /* PDB physical address */
    uint32      mode;                                   /* address mode */
    uint32      cring, rring;                           /* ring addresses */
    uint32      cesize, ncmd;                           /* command entry size, count */
    uint32      sbr, slr, gpt;                          /* page tables */
    uint32      hint;                                   /* host interrupt data */
    uint32      ci, ri;                                 /* next ring entries */
    uint32      rrc;                                    /* port's ring release counter */
    t_bool      irq;                                    /* port interrupt pending */
    t_bool      poll_req;                               /* XPCP written */
    int32       node;
    ETH_MAC     mac;                                    /* default (ROM) address */
    ETH_MAC     apa;                                    /* address in use */
    EX_USER     user[EX_MAXUSER];
    uint8       sysid[8];
    EX_FRAME    rq[EX_RQ_MAX];                          /* receive queue */
    int32       rq_head, rq_cnt;
    ETH_DEV     *eth;
    ETH_PACK    rbuf, wbuf;
    uint32      cnt_xmt, cnt_rcv, cnt_drop;
    int32       poll;                                   /* receive polls per second */
    int32       ctime;                                  /* command delay (instr.) */
    t_bool      mac_set;
    DEVICE      *dev;
    UNIT        *unit;
    } EX_CTX;

/* Default nodes (decided by Claude): the I/O slots 1-4 and B-E from the
   top, skipping D (the DWMBA of VAXBI 0) */

static EX_CTX ex_ctx[EX_NUM] = {
    { .node = 0xE, .poll = 100, .ctime = 20 },
    { .node = 0xC, .poll = 100, .ctime = 20 },
    { .node = 0xB, .poll = 100, .ctime = 20 },
    { .node = 0x4, .poll = 100, .ctime = 20 },
    { .node = 0x3, .poll = 100, .ctime = 20 },
    { .node = 0x2, .poll = 100, .ctime = 20 }
    };
static EX_CTX *exc = &ex_ctx[0];                        /* the current DEMNA */

#define ex_xn           (exc->xn)
#define ex_xpd1         (exc->xpd1)
#define ex_xpd2         (exc->xpd2)
#define ex_xpst         (exc->xpst)
#define ex_xcomm        (exc->xcomm)
#define ex_pdb          (exc->pdb)
#define ex_mode         (exc->mode)
#define ex_cring        (exc->cring)
#define ex_rring        (exc->rring)
#define ex_cesize       (exc->cesize)
#define ex_ncmd         (exc->ncmd)
#define ex_sbr          (exc->sbr)
#define ex_slr          (exc->slr)
#define ex_gpt          (exc->gpt)
#define ex_hint         (exc->hint)
#define ex_ci           (exc->ci)
#define ex_ri           (exc->ri)
#define ex_rrc          (exc->rrc)
#define ex_irq          (exc->irq)
#define ex_poll_req     (exc->poll_req)
#define ex_node         (exc->node)
#define ex_mac          (exc->mac)
#define ex_apa          (exc->apa)
#define ex_user         (exc->user)
#define ex_sysid        (exc->sysid)
#define ex_rq           (exc->rq)
#define ex_rq_head      (exc->rq_head)
#define ex_rq_cnt       (exc->rq_cnt)
#define ex_eth          (exc->eth)
#define ex_rbuf         (exc->rbuf)
#define ex_wbuf         (exc->wbuf)
#define ex_cnt_xmt      (exc->cnt_xmt)
#define ex_cnt_rcv      (exc->cnt_rcv)
#define ex_cnt_drop     (exc->cnt_drop)
#define ex_poll         (exc->poll)
#define ex_ctime        (exc->ctime)
#define ex_dev          (*exc->dev)
#define ex_unit         (exc->unit)

t_stat ex_reset (DEVICE *dptr);
t_stat ex_svc (UNIT *uptr);
t_stat ex_rsvc (UNIT *uptr);
t_stat ex_attach (UNIT *uptr, CONST char *cptr);
t_stat ex_detach (UNIT *uptr);
static t_stat ex_set_node (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat ex_show_node (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat ex_set_mac (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat ex_show_mac (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat ex_show_port (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat ex_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
static const char *ex_description (DEVICE *dptr);
static t_bool ex_xmi_rd (XMI_NODE *xn, uint32 ofs, uint32 *val);
static t_bool ex_xmi_wr (XMI_NODE *xn, uint32 ofs, uint32 val, int32 lnt);
static void ex_xmi_ctl (XMI_NODE *xn, uint32 bit);
static void ex_port_reset (const char *why);
static void ex_set_filter (void);

/* Data structures */

#define EX_UNITS \
    { { UDATA (&ex_rsvc, UNIT_ATTABLE | UNIT_IDLE, 0) },   /* receive poll, Ethernet */ \
      { UDATA (&ex_svc, UNIT_DIS, 0) } }                    /* port work */

UNIT ex_units[EX_NUM][2] = {
    EX_UNITS, EX_UNITS, EX_UNITS, EX_UNITS, EX_UNITS, EX_UNITS
    };

#define EX_REGS(n) \
    { HRDATAD (XPD1,  ex_ctx[n].xpd1,  32, "port data register 1") }, \
    { HRDATAD (XPD2,  ex_ctx[n].xpd2,  32, "port data register 2") }, \
    { HRDATAD (XPST,  ex_ctx[n].xpst,  32, "port status register") }, \
    { HRDATAD (XCOMM, ex_ctx[n].xcomm, 32, "communications register") }, \
    { HRDATAD (XBER,  ex_ctx[n].xn.xber, 32, "XMI bus error register") }, \
    { HRDATAD (XFADR, ex_ctx[n].xn.xfadr, 32, "XMI failing address register") }, \
    { HRDATAD (PDB,   ex_ctx[n].pdb,   32, "port data block (physical)") }, \
    { DRDATAD (MODE,  ex_ctx[n].mode,   8, "address mode (30: 30-bit virtual)") }, \
    { HRDATAD (CRING, ex_ctx[n].cring, 32, "command ring") }, \
    { HRDATAD (RRING, ex_ctx[n].rring, 32, "receive ring") }, \
    { HRDATAD (CESIZE, ex_ctx[n].cesize, 8, "command ring entry size") }, \
    { HRDATAD (NCMD,  ex_ctx[n].ncmd,   8, "command ring entries") }, \
    { HRDATAD (SBR,   ex_ctx[n].sbr,   32, "system page table (physical)") }, \
    { HRDATAD (SLR,   ex_ctx[n].slr,   32, "system page table length") }, \
    { HRDATAD (GPT,   ex_ctx[n].gpt,   32, "global page table (virtual)") }, \
    { HRDATAD (HINT,  ex_ctx[n].hint,  32, "host interrupt data") }, \
    { DRDATAD (CI,    ex_ctx[n].ci,     8, "next command ring entry") }, \
    { DRDATAD (RI,    ex_ctx[n].ri,     8, "next receive ring entry") }, \
    { HRDATAD (RRC,   ex_ctx[n].rrc,   32, "port's ring release counter") }, \
    { FLDATAD (IRQ,   ex_ctx[n].irq, 0, "port interrupt pending") }, \
    { FLDATAD (POLL,  ex_ctx[n].poll_req, 0, "command ring poll pending") }, \
    { HRDATAD (NODE,  ex_ctx[n].node,   4, "XMI node"), REG_HRO }, \
    { BRDATAD (MAC,   ex_ctx[n].mac, 16, 8, 6, "default (ROM) address"), REG_HRO }, \
    { BRDATAD (APA,   ex_ctx[n].apa, 16, 8, 6, "address in use") }, \
    { BRDATAD (SYSID, ex_ctx[n].sysid, 16, 8, 8, "SYSID command data") }, \
    { DRDATAD (XMTCNT, ex_ctx[n].cnt_xmt, 32, "frames sent") }, \
    { DRDATAD (RCVCNT, ex_ctx[n].cnt_rcv, 32, "frames received") }, \
    { DRDATAD (DROPCNT, ex_ctx[n].cnt_drop, 32, "frames dropped (no buffer or user)") }, \
    { DRDATAD (POLLRATE, ex_ctx[n].poll, 16, "receive polls per second"), REG_NZ }, \
    { DRDATAD (CTIME, ex_ctx[n].ctime, 24, "port command delay (instructions)"), REG_NZ }, \
    { NULL }

REG ex_reg0[] = { EX_REGS (0) };
REG ex_reg1[] = { EX_REGS (1) };
REG ex_reg2[] = { EX_REGS (2) };
REG ex_reg3[] = { EX_REGS (3) };
REG ex_reg4[] = { EX_REGS (4) };
REG ex_reg5[] = { EX_REGS (5) };

MTAB ex_mod[] = {
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "NODE", "NODE=n",
      &ex_set_node, &ex_show_node, NULL, "XMI node (1-4 or B-E)" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "MAC", "MAC=xx:xx:xx:xx:xx:xx",
      &ex_set_mac, &ex_show_mac, NULL, "Ethernet hardware address" },
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "PORT", NULL,
      NULL, &ex_show_port, NULL, "Display the port state, rings and users" },
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "ETH", NULL,
      NULL, &eth_show, NULL, "Show the host's Ethernet interfaces" },
    { 0 }
    };

DEBTAB ex_debug[] = {
    { "REG",  DBG_REG,  "register access" },
    { "PORT", DBG_PORT, "port states, PDB" },
    { "CMD",  DBG_CMD,  "port commands" },
    { "XMT",  DBG_XMT,  "transmit" },
    { "RCV",  DBG_RCV,  "receive" },
    { "INT",  DBG_INT,  "interrupts" },
    { "PCK",  DBG_PCK,  "packet headers" },
    { "DATA", DBG_DAT,  "packet data" },
    { "ETH",  DBG_ETH,  "Ethernet transport" },
    { NULL }
    };

#define EX_DEV(nm, n) \
    { nm, ex_units[n], ex_reg##n, ex_mod, \
      2, 16, 32, 1, 16, 8, \
      NULL, NULL, &ex_reset, \
      NULL, &ex_attach, &ex_detach, \
      NULL, DEV_DISABLE | DEV_DIS | DEV_DEBUG | DEV_ETHER, \
      0, ex_debug, NULL, NULL, &ex_help, NULL, NULL, \
      &ex_description }

DEVICE ex_devs[EX_NUM] = {
    EX_DEV ("EX",  0),
    EX_DEV ("EXB", 1),
    EX_DEV ("EXC", 2),
    EX_DEV ("EXD", 3),
    EX_DEV ("EXE", 4),
    EX_DEV ("EXF", 5)
    };

/* The context of a unit (up7, set at the first reset) */

static EX_CTX *ex_uctx (UNIT *uptr)
{
int32 k;

if (uptr->up7 == NULL) {                                /* (before any reset) */
    for (k = 0; k < EX_NUM; k++) {
        if ((uptr >= &ex_units[k][0]) && (uptr < &ex_units[k][2]))
            return &ex_ctx[k];
        }
    }
return (EX_CTX *) uptr->up7;
}

/* Host memory: physical bytes */

static t_bool ex_rdb (uint32 pa, uint8 *b)
{
if (!ADDR_IS_MEM (pa))
    return FALSE;
*b = (uint8) (M[pa >> 2] >> ((pa & 3) << 3));
return TRUE;
}

static t_bool ex_wrb (uint32 pa, uint8 b)
{
int32 sc = (pa & 3) << 3;

if (!ADDR_IS_MEM (pa))
    return FALSE;
MP_MERGE (&M[pa >> 2], 0xFFu << sc, (uint32) b << sc);
return TRUE;
}

static t_bool ex_rdl_phys (uint32 pa, uint32 *v)
{
if (!ADDR_IS_MEM (pa) || (pa & 3))
    return FALSE;
*v = M[pa >> 2];
return TRUE;
}

/* Address translation in the virtual modes: a system space address
   through the system page table (physical, SBR/SLR from the PDB); a PTE
   with the valid bit gives the page frame.  Other addresses are taken as
   physical (the 40-bit physical modes, not used by VMS V5.5). */

static t_bool ex_map (uint32 va, uint32 *pa)
{
uint32 vpn, pte;

if ((ex_mode != MODE_V30) && (ex_mode != MODE_V34)) {
    *pa = va;
    return TRUE;
    }
if ((va & 0xC0000000) != 0x80000000) {                  /* system space only */
    sim_debug (DBG_PORT, &ex_dev, "address %08X not in system space\n", va);
    return FALSE;
    }
vpn = (va >> 9) & 0x1FFFFF;
if (vpn >= ex_slr)
    return FALSE;
if (!ex_rdl_phys (ex_sbr + (vpn << 2), &pte) || !(pte & 0x80000000))
    return FALSE;
*pa = ((pte & 0x001FFFFF) << 9) | (va & 0x1FF);
return TRUE;
}

/* Virtual (or physical) byte buffers */

static t_bool ex_vrd (uint32 va, uint32 len, uint8 *buf)
{
uint32 pa = 0, i;

for (i = 0; i < len; i++, va++) {
    if ((i == 0) || ((va & 0x1FF) == 0)) {
        if (!ex_map (va, &pa))
            return FALSE;
        }
    else pa++;
    if (!ex_rdb (pa, &buf[i]))
        return FALSE;
    }
return TRUE;
}

static t_bool ex_vwr (uint32 va, uint32 len, const uint8 *buf)
{
uint32 pa = 0, i;

for (i = 0; i < len; i++, va++) {
    if ((i == 0) || ((va & 0x1FF) == 0)) {
        if (!ex_map (va, &pa))
            return FALSE;
        }
    else pa++;
    if (!ex_wrb (pa, buf[i]))
        return FALSE;
    }
return TRUE;
}

static t_bool ex_vrdl (uint32 va, uint32 *v)
{
uint8 b[4];

if (!ex_vrd (va, 4, b))
    return FALSE;
*v = b[0] | (b[1] << 8) | (b[2] << 16) | ((uint32) b[3] << 24);
return TRUE;
}

/* A buffer given as the address of its first PTE (command ring, flag
   PTE): the PTEs are read through system space, one per page */

static t_bool ex_pte_rd (uint32 ptea, uint32 ofs, uint32 len, uint8 *buf)
{
uint32 i, pte, pa = 0;

for (i = 0; i < len; i++, ofs++) {
    if ((i == 0) || ((ofs & 0x1FF) == 0)) {
        if (!ex_vrdl (ptea + ((ofs >> 9) << 2), &pte) || !(pte & 0x80000000))
            return FALSE;
        pa = ((pte & 0x001FFFFF) << 9) | (ofs & 0x1FF);
        }
    else pa++;
    if (!ex_rdb (pa, &buf[i]))
        return FALSE;
    }
return TRUE;
}

/* Interrupts: the host interrupt data of the PDB: <31:16> the CPUs (XMI
   node mask), <15:2> the vector, <1:0> the level (IPL 14 + level) */

static void ex_set_int (const char *why)
{
if ((ex_hint >> 16) == 0)                               /* not enabled */
    return;
if (!ex_irq) {
    sim_debug (DBG_INT, &ex_dev, "port interrupt (%s)\n", why);
    ex_irq = TRUE;
    sim_activate_abs (&ex_unit[1], ex_ctime);           /* (an event: the CPUs */
    }                                                   /* look at it) */
}

static int32 ex_ctx_levels (EX_CTX *c, int32 cpu)
{
if (!c->irq || (c->dev == NULL) || (c->dev->flags & DEV_DIS) ||
    !((c->hint >> (16 + cpu)) & 1))
    return 0;
return 1 << (c->hint & 3);
}

int32 ex_int_levels (int32 cpu)                         /* all DEMNAs */
{
int32 k, l = 0;

for (k = 0; k < EX_NUM; k++)
    l |= ex_ctx_levels (&ex_ctx[k], cpu);
return l;
}

int32 ex_vector (int32 cpu, int32 l)                    /* the DEMNA at the lowest */
{                                                       /* node answers first */
int32 k, best = -1;

for (k = 0; k < EX_NUM; k++) {
    if ((ex_ctx_levels (&ex_ctx[k], cpu) & (1 << l)) &&
        ((best < 0) || (ex_ctx[k].node < ex_ctx[best].node)))
        best = k;
    }
if (best < 0)
    return 0;                                           /* passive release */
exc = &ex_ctx[best];
ex_irq = FALSE;
sim_debug (DBG_INT, &ex_dev, "interrupt acknowledge (CPU %X), vector %03X\n",
           cpu, ex_hint & 0xFFFC);
return (int32) (ex_hint & 0xFFFC);
}

/* Port states */

static void ex_set_state (uint32 st, uint32 q)
{
uint32 old = ex_xpst & 0xFF;

ex_xpst = (q << 8) | st;
sim_debug (DBG_PORT, &ex_dev, "port state %u -> %u, qualifier %X\n", old, st, q);
if ((st != old) && ((st == PST_INIT) || (old == PST_INIT)))
    ex_set_int ("state change");
}

static void ex_mac_to_xpd (void)
{
ex_xpd1 = ex_mac[0] | (ex_mac[1] << 8) | (ex_mac[2] << 16) | ((uint32) ex_mac[3] << 24);
ex_xpd2 = ex_mac[4] | (ex_mac[5] << 8);
}

/* Power-up, node reset, node halt/restart: the self-test passes at once;
   the port is uninitialized with the default address in XPD1/XPD2 */

static void ex_port_reset (const char *why)
{
sim_debug (DBG_PORT, &ex_dev, "port reset (%s)\n", why);
ex_irq = FALSE;
ex_poll_req = FALSE;
ex_hint = 0;
ex_mode = 0;
ex_pdb = ex_cring = ex_rring = 0;
ex_cesize = ex_ncmd = 0;
ex_ci = ex_ri = 0;
ex_rrc = 0xFFFFFFFF;
memset (ex_user, 0, sizeof (ex_user));
memcpy (ex_apa, ex_mac, sizeof (ETH_MAC));
ex_rq_head = ex_rq_cnt = 0;
ex_mac_to_xpd ();
ex_xpst = PST_UNINIT;
ex_set_filter ();
}

/* Port initialization (XPCI): read and check the PDB */

static void ex_port_init (void)
{
uint32 v;
uint8 b;

if ((ex_xpst & 0xFF) != PST_UNINIT) {
    if ((ex_xpst & 0xFF) == PST_INIT)                   /* initialized: shut down */
        ex_set_state (PST_UNINIT, PSQ_NOTUNINIT);
    return;
    }
ex_pdb = ex_xpd1;
if ((ex_xpd2 & 0xFF) || (ex_pdb & 0x1FF) || !ADDR_IS_MEM (ex_pdb)) {
    ex_set_state (PST_UNINIT, PSQ_BADPDB);
    return;
    }
ex_rdb (ex_pdb + PDB_MODE, &b);
ex_mode = b;
ex_rdl_phys (ex_pdb + PDB_SPTADR, &ex_sbr);
ex_rdl_phys (ex_pdb + PDB_SPTLEN, &ex_slr);
ex_rdl_phys (ex_pdb + PDB_GPTADR, &ex_gpt);
ex_rdl_phys (ex_pdb + PDB_CRING, &ex_cring);
ex_rdl_phys (ex_pdb + PDB_RRING, &ex_rring);
ex_rdl_phys (ex_pdb + 0x08, &v);
ex_cesize = (v >> 16) & 0xFFFF;
ex_rdl_phys (ex_pdb + PDB_HINT, &ex_hint);
sim_debug (DBG_PORT, &ex_dev, "PDB %08X: mode %u, command ring %08X (entries %u bytes), receive ring %08X, SPT %08X/%X, GPT %08X, interrupt %08X\n",
           ex_pdb, ex_mode, ex_cring, ex_cesize, ex_rring, ex_sbr, ex_slr, ex_gpt, ex_hint);
if ((ex_cesize < 16) || (ex_cesize > RING_SIZE) || (ex_cesize & 7)) {
    ex_xpd1 = ex_pdb + 0x08;                            /* the invalid field */
    ex_set_state (PST_UNINIT, PSQ_BADFLD);
    return;
    }
ex_ncmd = RING_SIZE / ex_cesize;
ex_ci = ex_ri = 0;
ex_rrc = 0xFFFFFFFF;
ex_xpd2 = 0xFFFFFFFF;
ex_set_state (PST_INIT, PSQ_OK);
}

/* Release a ring entry to the host */

static void ex_release (uint32 ea, uint8 flags, uint8 err)
{
uint32 pa;

if (ex_map (ea + 2, &pa)) {
    ex_wrb (pa, err);
    ex_wrb (pa + 1, flags | RF_OWN | (err ? RF_ERR : 0));
    }
ex_rrc = ex_rrc + 1;
}

/* Users and receive filters */

static void ex_set_filter (void)
{
ETH_MAC f[ETH_FILTER_MAX];
int32 n = 0;
static const ETH_MAC bc = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

if (ex_eth == NULL)
    return;
memcpy (f[n++], ex_apa, sizeof (ETH_MAC));
if (memcmp (ex_apa, ex_mac, sizeof (ETH_MAC)))
    memcpy (f[n++], ex_mac, sizeof (ETH_MAC));
memcpy (f[n++], bc, sizeof (ETH_MAC));
eth_filter (ex_eth, n, (const ETH_MAC *) f, TRUE, FALSE);  /* all multicasts: the users */
}                                                       /* are told apart here */

static t_bool ex_user_mc (EX_USER *u, const uint8 *da)
{
int32 i;

if (u->flags & USF_ALLMC)
    return TRUE;
for (i = 0; i < u->nmc; i++) {
    if (memcmp (u->mc[i], da, 6) == 0)
        return TRUE;
    }
return FALSE;
}

/* The user of a received frame: the protocol type (Ethernet) or DSAP
   (and SNAP protocol ID) must match, a multicast destination must be in
   the user's list; else the unknown user (a user defined with no type),
   else -1 */

static int32 ex_find_user (const uint8 *f, uint32 len)
{
int32 i, unk = -1;
t_bool mc = (f[0] & 1) && memcmp (f, "\377\377\377\377\377\377", 6);
uint32 tl = (f[12] << 8) | f[13];

for (i = 0; i < EX_MAXUSER; i++) {
    EX_USER *u = &ex_user[i];

    if (!u->used)
        continue;
    if (!(u->flags & USF_802) && (u->ptype[0] == 0) && (u->ptype[1] == 0)) {
        if (unk < 0)
            unk = i;                                    /* the unknown user */
        continue;
        }
    if (mc && !ex_user_mc (u, f))
        continue;
    if (u->flags & USF_802) {
        if ((tl >= 0x600) || (len < 17) || (f[14] != u->ptype[0]))
            continue;
        if ((u->ptype[0] == 0xAA) && ((len < 22) || memcmp (f + 17, u->pid, 5)))
            continue;
        return i;
        }
    if ((tl >= 0x600) && (f[12] == u->ptype[0]) && (f[13] == u->ptype[1]))
        return i;
    }
return unk;
}

/* Receive: frames go into the next receive ring entry the port owns;
   with none they wait (up to EX_RQ_MAX) */

static void ex_deliver (void)
{
while (ex_rq_cnt > 0) {
    EX_FRAME *fr = &ex_rq[ex_rq_head];
    uint32 ea = ex_rring + ex_ri * RCV_ESIZE;
    uint32 bufa, pa, l;
    uint8 fl;
    int32 u;

    if (((ex_xpst & 0xFF) != PST_INIT) || !ex_map (ea, &pa))
        return;
    ex_rdb (pa + 3, &fl);
    if (fl & RF_OWN)                                    /* no buffer yet */
        return;
    u = ex_find_user (fr->msg, fr->len);
    ex_rq_head = (ex_rq_head + 1) % EX_RQ_MAX;
    ex_rq_cnt--;
    if (u < 0) {                                        /* nobody wants it */
        ex_cnt_drop++;
        continue;
        }
    ex_vrdl (ea + 4, &bufa);
    l = fr->len;
    if (!ex_vwr (bufa, l, fr->msg)) {
        sim_debug (DBG_RCV, &ex_dev, "receive buffer %08X not accessible\n", bufa);
        ex_set_state (PST_UNINIT, PSQ_BADRCV);
        ex_xpd1 = ex_ri * RCV_ESIZE;
        return;
        }
    ex_wrb (pa, (uint8) l);
    ex_wrb (pa + 1, (uint8) (l >> 8));
    ex_wrb (pa + 2, (uint8) u);
    ex_wrb (pa + 3, RF_OWN);
    ex_rrc = ex_rrc + 1;
    ex_cnt_rcv++;
    sim_debug (DBG_RCV, &ex_dev, "receive entry %u: %u bytes for user %d, buffer %08X\n",
               ex_ri, l, u, bufa);
    ex_ri = (ex_ri + 1) % (RING_SIZE / RCV_ESIZE);
    ex_set_int ("receive");
    }
}

/* Transmit: the buffer segments of a command ring entry make one frame */

static uint8 ex_transmit (uint8 *e)
{
uint32 n = e[1], i, len = 0;

if ((n == 0) || (n > CE_MAXSEG))
    return ERR_INVCMD;
for (i = 0; i < n; i++) {
    uint8 *s = e + CE_SEG + i * CE_SEGSIZE;
    uint32 a = s[0] | (s[1] << 8) | (s[2] << 16) | ((uint32) s[3] << 24);
    uint32 ofs = s[4] | (s[5] << 8);
    uint32 sl = s[6] | (s[7] << 8);
    t_bool ok;

    if ((len + sl) > ETH_MAX_PACKET) {
        sim_debug (DBG_XMT, &ex_dev, "transmit too long (%u bytes)\n", len + sl);
        return ERR_INVCMD;
        }
    if (e[3] & RF_PTE)
        ok = ex_pte_rd (a, ofs, sl, ex_wbuf.msg + len);
    else ok = ex_vrd (a, sl, ex_wbuf.msg + len);
    if (!ok)
        return ERR_INVCMD;
    len = len + sl;
    }
if (len < 14)
    return ERR_INVCMD;
if (memcmp (ex_wbuf.msg + 6, "\0\0\0\0\0\0", 6) == 0)   /* (no source address: */
    memcpy (ex_wbuf.msg + 6, ex_apa, 6);                /* the port's) */
if (len < ETH_MIN_PACKET) {
    memset (ex_wbuf.msg + len, 0, ETH_MIN_PACKET - len);
    len = ETH_MIN_PACKET;
    }
ex_wbuf.len = len;
sim_debug (DBG_XMT, &ex_dev, "transmit %u bytes, type %02X%02X\n", len,
           ex_wbuf.msg[12], ex_wbuf.msg[13]);
if (sim_deb && (ex_dev.dctrl & DBG_PCK))
    eth_packet_trace_ex (ex_eth, ex_wbuf.msg, ex_wbuf.len, "ex-write", ex_dev.dctrl & DBG_DAT, DBG_PCK);
ex_cnt_xmt++;
if (ex_eth)
    eth_write (ex_eth, &ex_wbuf, NULL);
return 0;
}

/* Port commands */

static uint8 ex_command (uint8 *e)
{
uint32 a = e[8] | (e[9] << 8) | (e[10] << 16) | ((uint32) e[11] << 24);
uint32 len = e[14] | (e[15] << 8);
uint8 buf[0x100];
uint32 op, u = e[0], i;
EX_USER *up;

if ((len < 4) || (len > sizeof (buf)) || !ex_vrd (a, len, buf))
    return ERR_INVCMD;
op = buf[0] | (buf[1] << 8) | (buf[2] << 16) | ((uint32) buf[3] << 24);
switch (op) {

    case CMD_SYSID:
        memcpy (ex_sysid, buf, (len < sizeof (ex_sysid)) ? len : sizeof (ex_sysid));
        sim_debug (DBG_CMD, &ex_dev, "SYSID\n");
        break;

    case CMD_PARAM:
        if ((len >= (PAR_APA + 6)) && memcmp (buf + PAR_APA, "\0\0\0\0\0\0", 6) &&
            !(buf[PAR_APA] & 1)) {
            memcpy (ex_apa, buf + PAR_APA, 6);
            ex_set_filter ();
            }
        sim_debug (DBG_CMD, &ex_dev, "PARAM: address %02X-%02X-%02X-%02X-%02X-%02X, flags %02X\n",
                   ex_apa[0], ex_apa[1], ex_apa[2], ex_apa[3], ex_apa[4], ex_apa[5],
                   (len > PAR_FLAGS) ? buf[PAR_FLAGS] : 0);
        break;

    case CMD_RCCNTR:                                    /* counters: zero */
        for (i = 4; i < len; i++)
            buf[i] = 0;
        if (!ex_vwr (a, len, buf))
            return ERR_INVCMD;
        sim_debug (DBG_CMD, &ex_dev, "RCCNTR\n");
        break;

    case CMD_USTART:
    case CMD_UCHANGE:
        if ((u >= EX_MAXUSER) || (len < US_SIZE))
            return ERR_BADUSER;
        up = &ex_user[u];
        up->used = TRUE;
        up->flags = buf[US_FLAGS];
        up->ptype[0] = buf[US_PTYPE];
        up->ptype[1] = buf[US_PTYPE + 1];
        memcpy (up->pid, buf + US_PID, 5);
        up->nmc = (buf[US_NMC] > US_MAXMC) ? US_MAXMC : buf[US_NMC];
        for (i = 0; i < (uint32) up->nmc; i++)
            memcpy (up->mc[i], buf + US_MC + i * 6, 6);
        sim_debug (DBG_CMD, &ex_dev, "%s user %u: %s %02X%02X, flags %02X, %d multicasts\n",
                   (op == CMD_USTART) ? "USTART" : "UCHANGE", u,
                   (up->flags & USF_802) ? "SAP" : "type", up->ptype[0], up->ptype[1],
                   up->flags, up->nmc);
        break;

    case CMD_USTOP:
        if (u >= EX_MAXUSER)
            return ERR_BADUSER;
        ex_user[u].used = FALSE;
        sim_debug (DBG_CMD, &ex_dev, "USTOP user %u\n", u);
        break;

    default:
        sim_debug (DBG_CMD, &ex_dev, "command %u not implemented\n", op);
        return ERR_INVCMD;
        }
return 0;
}

/* Command ring: every entry the port owns */

static void ex_cmd_ring (void)
{
uint8 e[RING_SIZE];
uint32 ea;
uint8 err;
int32 n = 0;

while (((ex_xpst & 0xFF) == PST_INIT) && (n < (int32) ex_ncmd)) {
    ea = ex_cring + ex_ci * ex_cesize;
    if (!ex_vrd (ea, ex_cesize, e)) {
        ex_xpd1 = ex_ci * ex_cesize;
        ex_set_state (PST_UNINIT, PSQ_BADCMD);
        return;
        }
    if (e[3] & RF_OWN)                                  /* the host's: done */
        break;
    if (e[3] & RF_CMD)
        err = ex_command (e);
    else err = ex_transmit (e);
    ex_release (ea, e[3] & ~(RF_OWN | RF_ERR), err);
    ex_ci = (ex_ci + 1) % ex_ncmd;
    n++;
    }
if (n)
    ex_set_int ("command ring");
}

/* Port work (after a register write) */

t_stat ex_svc (UNIT *uptr)
{
exc = ex_uctx (uptr);
if (ex_poll_req) {
    ex_poll_req = FALSE;
    ex_cmd_ring ();
    }
ex_deliver ();
return SCPE_OK;
}

/* Receive poll */

t_stat ex_rsvc (UNIT *uptr)
{
exc = ex_uctx (uptr);
if (ex_eth) {
    while (eth_read (ex_eth, &ex_rbuf, NULL) > 0) {
        EX_FRAME *fr;

        if (((ex_xpst & 0xFF) != PST_INIT) || (ex_rbuf.len < 14))
            continue;
        if (sim_deb && (ex_dev.dctrl & DBG_PCK))
            eth_packet_trace_ex (ex_eth, ex_rbuf.msg, ex_rbuf.len, "ex-recv", ex_dev.dctrl & DBG_DAT, DBG_PCK);
        if (ex_rq_cnt >= EX_RQ_MAX) {                   /* oldest goes */
            ex_rq_head = (ex_rq_head + 1) % EX_RQ_MAX;
            ex_rq_cnt--;
            ex_cnt_drop++;
            }
        fr = &ex_rq[(ex_rq_head + ex_rq_cnt) % EX_RQ_MAX];
        fr->len = (uint32) ex_rbuf.len;                 /* with the CRC (VMS's */
        if (fr->len > ETH_MAX_PACKET)                   /* LAN code takes 4 bytes */
            fr->len = ETH_MAX_PACKET;                   /* off the length) */
        memcpy (fr->msg, ex_rbuf.msg, fr->len);
        if (ex_rbuf.crc_len >= (ex_rbuf.len + ETH_CRC_SIZE))
            memcpy (fr->msg + fr->len, ex_rbuf.msg + ex_rbuf.len, ETH_CRC_SIZE);
        else memset (fr->msg + fr->len, 0, ETH_CRC_SIZE);
        fr->len = fr->len + ETH_CRC_SIZE;
        ex_rq_cnt++;
        }
    }
ex_deliver ();
if (uptr->flags & UNIT_ATT)
    sim_activate_after (uptr, 1000000 / ex_poll);
return SCPE_OK;
}

/* XMI node registers (XDEV, XBER, XFADR: vax_xmi.c) */

static t_bool ex_xmi_rd (XMI_NODE *xn, uint32 ofs, uint32 *val)
{
exc = (EX_CTX *) xn->ctx;
switch (ofs) {
    case EXR_XCOMM:
        *val = ex_xcomm;
        break;
    case EXR_XFAER:
        *val = 0;
        break;
    case EXR_XPD1:
        *val = ex_xpd1;
        break;
    case EXR_XPD2:
        *val = ex_xpd2;
        break;
    case EXR_XPST:
        *val = ex_xpst;
        break;
    case EXR_XPUD:
        *val = EX_XPUD;
        break;
    default:
        return FALSE;                                   /* NO ACK (also XPCx) */
        }
sim_debug (DBG_REG, &ex_dev, "ex_rd (+%03X) = %08X\n", ofs, *val);
return TRUE;
}

static t_bool ex_xmi_wr (XMI_NODE *xn, uint32 ofs, uint32 val, int32 lnt)
{
uint32 vmask = xmi_wr_vmask;

exc = (EX_CTX *) xn->ctx;

sim_debug (DBG_REG, &ex_dev, "ex_wr (+%03X, mask %08X) = %08X\n", ofs, vmask, val);
switch (ofs) {
    case EXR_XCOMM:
        ex_xcomm = (ex_xcomm & ~vmask) | (val & vmask);
        break;
    case EXR_XFAER:
    case EXR_XPST:
    case EXR_XPUD:
        break;
    case EXR_XPD1:
        ex_xpd1 = (ex_xpd1 & ~vmask) | (val & vmask);
        break;
    case EXR_XPD2:
        ex_xpd2 = (ex_xpd2 & ~vmask) | (val & vmask);
        if (((ex_xpst & 0xFF) == PST_INIT) && (ex_xpd2 != ex_rrc))
            ex_set_int ("ring release count");
        sim_activate_abs (&ex_unit[1], ex_ctime);       /* (waiting frames) */
        break;
    case EXR_XPCI:
        if (sim_is_running)
            ex_port_init ();
        break;
    case EXR_XPCP:
        if ((ex_xpst & 0xFF) == PST_INIT) {
            ex_poll_req = TRUE;
            sim_activate_abs (&ex_unit[1], ex_ctime);
            }
        break;
    case EXR_XPCS:
        if ((ex_xpst & 0xFF) == PST_INIT)
            ex_set_state (PST_UNINIT, PSQ_OK);
        break;
    default:
        return FALSE;
        }
return TRUE;
}

/* XBER NRST (node reset) and NHALT (node halt/restart: VMS pulses it) */

static void ex_xmi_ctl (XMI_NODE *xn, uint32 bit)
{
exc = (EX_CTX *) xn->ctx;
if (bit == XBER_NRST) {
    ex_xn.xber = ex_xn.xber & XBER_NHALT;
    ex_xn.xfadr = 0;
    ex_port_reset ("XBER NRST");
    }
else if (bit == XBER_NHALT)                             /* (VMS clears it again */
    ex_port_reset ("node halt/restart");                /* at once) */
}

static void ex_xn_init (void)
{
ex_xn.name = "DEMNA";                                   /* (node names are DEC's) */
ex_xn.dev = &ex_dev;
ex_xn.xdev = ((uint32) EX_XDEV_REV << 16) | EX_XDEV_TYPE;
ex_xn.xber_impl = EX_XBER_IMPL;
ex_xn.cmdr = TRUE;
ex_xn.rd = &ex_xmi_rd;
ex_xn.wr = &ex_xmi_wr;
ex_xn.ctl = &ex_xmi_ctl;
ex_xn.nses = NULL;
ex_xn.ctx = exc;
}

/* Into the XMI node table (the system's build_dib_tab) */

t_stat ex_build_tab (void)
{
t_stat r;
int32 k, j;

for (k = 0; k < EX_NUM; k++) {                          /* two DEMNAs at one node */
    for (j = k + 1; j < EX_NUM; j++) {
        if ((ex_ctx[k].dev != NULL) && (ex_ctx[j].dev != NULL) &&
            !(ex_ctx[k].dev->flags & DEV_DIS) && !(ex_ctx[j].dev->flags & DEV_DIS) &&
            (ex_ctx[k].node == ex_ctx[j].node))
            return sim_messagef (SCPE_STOP, "%s and %s: both DEMNAs at XMI node %X\n",
                                 ex_ctx[k].dev->name, ex_ctx[j].dev->name, ex_ctx[k].node);
        }
    }
for (k = 0; k < EX_NUM; k++) {
    exc = &ex_ctx[k];
    if ((exc->dev == NULL) || (ex_dev.flags & DEV_DIS))
        continue;
    if (ex_xn.rd == NULL)
        ex_xn_init ();
    if ((r = xmi_add_node (&ex_xn, ex_node)) != SCPE_OK)
        return sim_messagef (r, "%s: the DEMNA needs XMI node %X (SET %s NODE=n)\n",
                             sim_dname (&ex_dev), ex_node, sim_dname (&ex_dev));
    }
return SCPE_OK;
}

/* Reset (power-up, RESET) */

t_stat ex_reset (DEVICE *dptr)
{
int32 k = (int32) (dptr - ex_devs);

exc = &ex_ctx[k];
if (exc->dev == NULL) {                                 /* first: tie the units */
    exc->dev = dptr;
    exc->unit = ex_units[k];
    exc->unit[0].up7 = exc;
    exc->unit[1].up7 = exc;
    }
if (!exc->mac_set) {                                    /* a DEC address */
    eth_mac_scan_ex (ex_mac, "08:00:2B:00:00:00/24", &ex_unit[0]);
    exc->mac_set = TRUE;
    }
ex_xn_init ();
ex_xn.xber = 0;
ex_xn.xfadr = 0;
ex_xcomm = 0;
ex_port_reset ("device reset");
sim_cancel (&ex_unit[1]);
if (ex_unit[0].flags & UNIT_ATT)
    sim_activate_after (&ex_unit[0], 1000000 / ex_poll);
return SCPE_OK;
}

/* Attach, detach (the Ethernet) */

t_stat ex_attach (UNIT *uptr, CONST char *cptr)
{
t_stat r;
char *tptr;

exc = ex_uctx (uptr);

if (uptr != &ex_unit[0])
    return SCPE_NOATT;
tptr = (char *) malloc (strlen (cptr) + 1);
if (tptr == NULL)
    return SCPE_MEM;
strcpy (tptr, cptr);
ex_eth = (ETH_DEV *) calloc (1, sizeof (ETH_DEV));
if (ex_eth == NULL) {
    free (tptr);
    return SCPE_MEM;
    }
r = eth_open (ex_eth, cptr, &ex_dev, DBG_ETH);
if (r == SCPE_OK)
    r = eth_check_address_conflict (ex_eth, ex_mac);
if (r != SCPE_OK) {
    eth_close (ex_eth);
    free (ex_eth);
    ex_eth = NULL;
    free (tptr);
    return r;
    }
eth_setcrc (ex_eth, 1);                                 /* frames with their CRC */
uptr->filename = tptr;
uptr->flags |= UNIT_ATT;
ex_set_filter ();
sim_activate_after (uptr, 1000000 / ex_poll);
return SCPE_OK;
}

t_stat ex_detach (UNIT *uptr)
{
exc = ex_uctx (uptr);
if (!(uptr->flags & UNIT_ATT))
    return SCPE_OK;
sim_cancel (uptr);
eth_close (ex_eth);
free (ex_eth);
ex_eth = NULL;
free (uptr->filename);
uptr->filename = NULL;
uptr->flags &= ~UNIT_ATT;
return SCPE_OK;
}

/* SET/SHOW */

static t_stat ex_set_node (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
t_stat r;
int32 n;

exc = ex_uctx (uptr);

if ((cptr == NULL) || (*cptr == 0))
    return sim_messagef (SCPE_ARG, "%s: NODE=n expected (XMI node 1-4 or B-E)\n", sim_dname (&ex_dev));
n = (int32) get_uint (cptr, 16, XMI_NODE_MAX, &r);
if ((r != SCPE_OK) || (n < XMI_NODE_MIN) || ((n > 4) && (n < 0xB)))  /* EK-DEMNA-IN-001: */
    return sim_messagef (SCPE_ARG, "%s: a DEMNA goes in XMI slot 1-4 or B-E\n",  /* slots 1-4, B-E */
                         sim_dname (&ex_dev));
ex_node = n;
return SCPE_OK;
}

static t_stat ex_show_node (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
exc = ex_uctx (uptr);
fprintf (st, "node=%X", ex_node);
return SCPE_OK;
}

static t_stat ex_set_mac (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
t_stat r;

exc = ex_uctx (uptr);

if (cptr == NULL)
    return SCPE_ARG;
if (ex_unit[0].flags & UNIT_ATT)
    return sim_messagef (SCPE_ALATT, "%s: detach first\n", sim_dname (&ex_dev));
r = eth_mac_scan_ex (ex_mac, cptr, uptr);
if (r == SCPE_OK) {
    memcpy (ex_apa, ex_mac, sizeof (ETH_MAC));
    if ((ex_xpst & 0xFF) == PST_UNINIT)
        ex_mac_to_xpd ();
    }
return r;
}

static t_stat ex_show_mac (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
char buf[32];

exc = ex_uctx (uptr);

eth_mac_fmt (ex_mac, buf);
fprintf (st, "MAC=%s", buf);
return SCPE_OK;
}

static t_stat ex_show_port (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
static const char *sn[] = { "resetting", "uninitialized", "initialized" };
uint32 s;
int32 i;

exc = ex_uctx (uptr);
s = ex_xpst & 0xFF;

fprintf (st, "port %s (XPST %08X)", (s < 3) ? sn[s] : "?", ex_xpst);
if (s == PST_INIT) {
    fprintf (st, ", PDB %08X, mode %u, command ring %08X (%u x %u), receive ring %08X\n",
             ex_pdb, ex_mode, ex_cring, ex_ncmd, ex_cesize, ex_rring);
    fprintf (st, "next entries: command %u, receive %u; ring release count %08X; interrupt data %08X\n",
             ex_ci, ex_ri, ex_rrc, ex_hint);
    for (i = 0; i < EX_MAXUSER; i++) {
        if (ex_user[i].used)
            fprintf (st, "user %2d: %s %02X%02X, flags %02X, %d multicasts\n", i,
                     (ex_user[i].flags & USF_802) ? "SAP " : "type", ex_user[i].ptype[0],
                     ex_user[i].ptype[1], ex_user[i].flags, ex_user[i].nmc);
        }
    }
else fprintf (st, "\n");
fprintf (st, "frames sent %u, received %u, dropped %u\n", ex_cnt_xmt, ex_cnt_rcv, ex_cnt_drop);
return SCPE_OK;
}

static t_stat ex_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "DEMNA (DEC LANcontroller 400) XMI Ethernet Adapters (EX, EXB-EXF)\n\n");
fprintf (st, "The DEMNA is an XMI node (device type 0C03) with a ring-based port.  A VAX\n");
fprintf (st, "6000 takes up to six (EX, EXB, EXC, EXD, EXE, EXF), each in an XMI I/O\n");
fprintf (st, "slot 1-4 or B-E.  They are disabled by default; their default nodes are E,\n");
fprintf (st, "C, B, 4, 3 and 2 (slots that CPUs, memory, KDM70s or DWMBAs may also\n");
fprintf (st, "need: SET dev NODE=n where two would meet):\n\n");
fprintf (st, "   sim> SET EX ENABLED\n");
fprintf (st, "   sim> ATTACH EX eth0       (or udp:port:host:port, nat:, ...)\n");
fprintf (st, "   sim> SET EXB ENABLED\n");
fprintf (st, "   sim> SET EXB NODE=C\n");
fprintf (st, "   sim> ATTACH EXB udp:47003:localhost:47004\n\n");
fprintf (st, "Each has its own MAC address (SET dev MAC=...).  VMS V5.5 names them EXA0,\n");
fprintf (st, "EXB0, ... in the order of their XMI nodes.  The port commands VMS uses are\n");
fprintf (st, "simulated (SYSID, PARAM, read and clear counters, USTART, UCHANGE, USTOP),\n");
fprintf (st, "with transmit and receive; the users are told apart by protocol type, SAP\n");
fprintf (st, "or SNAP protocol ID and their multicast addresses.  Not simulated: the\n");
fprintf (st, "maintenance commands, MOP and 802 TEST/XID answered by the port itself,\n");
fprintf (st, "the console monitor, error interrupts, BOOT.  SHOW dev PORT shows the\n");
fprintf (st, "port state, rings and users.\n\n");
fprint_set_help (st, dptr);
fprint_show_help (st, dptr);
fprint_reg_help (st, dptr);
eth_attach_help (st, dptr, uptr, flag, cptr);
return SCPE_OK;
}

static const char *ex_description (DEVICE *dptr)
{
return "DEMNA XMI Ethernet adapter";
}

#endif /* VAX_6000 */
