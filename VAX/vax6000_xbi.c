/* vax6000_xbi.c: VAX 6000 DWMBA XMI-to-VAXBI adapter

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

   xbi          DWMBA XMI-to-VAXBI adapters (one per VAXBI)

   23-Dec-2026  Ulli    No DWMBA without VAXBI devices: VAXBI 0's adapter
                        (XMI node D) is there only while a VAXBI device is
                        enabled on it, as VAXBI 1-3's (bi_host.bi_there);
                        SET XBI DISABLED removes all DWMBAs, refused while
                        VAXBI devices are enabled (it names them)
   23-Dec-2026  Ulli    A plain SHOW XBI lists the adapters (as SHOW XBI
                        ADAPTERS; it showed nothing); HELP XBI names the 6600
   22-Dec-2026  Ulli    DWMBB on the XMI-2 models (VAX 6500, 6600): AUTLR,
                        ACSR, ARVR, XFAER, ABEAR, page map registers;
                        NEXREQ register over the right elements (228)
   22-Dec-2026  Ulli    xbi_xmi_node_of_bi for the console's BOOT; node 0's
                        BICSR gives the DWMBA/B's (VMS reads its node number
                        there) (phase 4)
   22-Dec-2026  Ulli    First version (docs/VAX6000_plan.md, phase 3)

   The DWMBA connects one VAXBI to the XMI (DEC: EK-620AA-TM-001, VAX 6200
   System Technical User's Guide, chapter 5).  It is two modules: the
   DWMBA/A in an XMI slot (an XMI node, XDEV 2001) and the DWMBA/B in the
   VAXBI card cage (a VAXBI node with its own BIIC, device type 2107).
   Its registers are all in the XMI node space of the DWMBA/A:

   +00  XDEV     device type 2001, revision <31:16>
   +04  XBER     XMI bus error (NRST resets both modules and the VAXBI)
   +08  XFADR    failing address (the DWMBA is an XMI commander for DMA)
   +0C  AREAR    responder error address
   +10  AESR     error summary: <31> XBI cable OK, <25:20> failing
                 commander, <19:16> failing command, <7:0> errors (W1C)
   +14  AIMR     error interrupt enables, <31> IVINTR enable
   +18  AIVINTR  IVINTR destinations, <15:0> (all 32 bits R/W)
   +1C  ADG1     diagnostics
   +40  BCSR     <31> enable XBI interrupts to the XMI, <5> LED, <4> BI BAD
   +44  BESR     <16:13> interrupt sent, <12> own interrupt pending,
                 <11:8> BI interrupt pending (IPL 17-14), <7:0> errors
   +48  BIDR     XMI destinations of the INTRs, <15:0> (all 32 bits R/W)
   +4C  BTIM     timeout address (RO)
   +50  BVOR     vector offset <15:9>, ORed into a BI vector with <13:9> = 0
   +54  BVR      the DWMBA's own vector <15:2>
   +58  BDCR1    diagnostics
   +5C  reserved (reads undefined, writes complete)

   The CPU reaches the VAXBI through the DWMBA's 32 MB of XMI I/O space,
   2000 0000 + XMI node * 0200 0000; the DWMBA clears address <28:25> and
   passes longword transactions to the VAXBI:

   - a read nobody on the VAXBI answers comes back as a read error
     response: the CPU's XBER RER and a machine check (the KA62A logs the
     error, 3-108); the DWMBA/B's BIIC gets BER NEX;
   - a write nobody answers sets AESR <6> (I/O write failure) and, with
     AIMR <31>, sends a write error IVINTR to the AIVINTR destinations.

   Interrupts: a VAXBI node's INTR at level 4-7 reaches the DWMBA, which
   (with BCSR <31>) sends an XMI INTR at IPL 14-17 to the nodes named in
   BIDR.  At the CPU's IDENT the DWMBA does a VAXBI IDENT; the node's
   vector gets BVOR ORed in when its <13:9> are 0.  Passive release sets
   BESR <1> (IDENT error).

   Decided by Claude (docs/VAX6000_plan.md section 12, for review):
   - VAXBI b (0-5) belongs to the DWMBA at XMI node D, E, C, B, 1, 2
     (DEC's order of DWMBAs, EK-620AA-MG-001 table 5-4); a DWMBA is there
     when its VAXBI is (VAXBI 0 always, others with a device on them);
     with one KA62A at XMI node 1 the model has VAXBIs 0-3.
   - The DWMBA/B is VAXBI node 1 (every SHOW CONFIGURATION example of the
     manuals shows it there).
   - What the console's self-test leaves is there after reset: XBER STF
     and AESR BCI AC LO cleared, DTYPE 2107 in the DWMBA/B's BIIC.
   - The DWMBA's own error interrupts (BVR, AIMR's error enables but for
     the IVINTR) are not generated; parity, sequence and timeout errors
     do not happen in the simulator.
   - The DMA window (the DWMBA/B BIIC's SADR/EADR) is kept, not enforced:
     the BI devices' DMA reaches all of memory, as with the VAX 8800's NBI.
   - An IDENT that ends in passive release sets BESR <1> only (no RER to
     the CPU).
   - A read of VAXBI node 0's BICSR (adapter offset 4), when no device is
     node 0, gives the DWMBA/B's BICSR: VMS V5.5 (SYSLOA9CC, the DWMBA's
     adapter initialization) reads VAXBI address 2000 0004 to learn the
     DWMBA/B's node number from <3:0>, and stops with an unexpected
     machine check when nobody answers (phase 4).  The other registers of
     node 0's space are not answered, so that the node probes of VMB and
     VMS see node 0 empty.
*/

#include "vax_defs.h"
#include "vax_xmi.h"

/* XMI node space registers of the DWMBA */

#define XBI_AREAR       0x0C
#define XBI_AESR        0x10
#define XBI_AIMR        0x14
#define XBI_AIVINTR     0x18
#define XBI_ADG1        0x1C
#define XBI_BCSR        0x40
#define XBI_BESR        0x44
#define XBI_BIDR        0x48
#define XBI_BTIM        0x4C
#define XBI_BVOR        0x50
#define XBI_BVR         0x54
#define XBI_BDCR1       0x58
#define XBI_RSVD        0x5C
#define XBI_AUTLR       0x20                            /* DWMBB/A only: */
#define XBI_ACSR        0x24                            /* utility, control, */
#define XBI_ARVR        0x28                            /* return vector, */
#define XBI_XFAER       0x2C                            /* failing address ext., */
#define XBI_ABEAR       0x30                            /* VAXBI error address */
#define XBI_PMR         0x200                           /* page map registers */
#define XBI_PMR_NUM     0x10000                         /* 64K of them */

#define XDEV_DWMBA_A    0x00012001                      /* XDEV: DWMBA/A, rev. A */
#define XBI_XBER_IMPL   (XBER_NRST | XBER_CC | XBER_PE | XBER_WSE | XBER_RIDNAK | \
                         XBER_WDNAK | XBER_CRD | XBER_NRR | XBER_RSE | XBER_RER | \
                         XBER_CNAK | XBER_TTO | XBER_STF)

#define AESR_CABLE      0x80000000                      /* XBI cable OK (RO) */
#define AESR_V_EID      20                              /* failing commander (RO) */
#define AESR_V_ECMD     16                              /* failing command (RO) */
#define AESR_INTERR     0x00000080                      /* internal error */
#define AESR_IOWF       0x00000040                      /* I/O write failure */
#define AESR_ACLO       0x00000020                      /* BCI AC LO */
#define AESR_W1C        0x000000FF
#define AIMR_IVINTR     0x80000000                      /* enable IVINTRs */
#define AIMR_RW         0x88FF800B
#define ADG1_RW         0x8000007C
#define BCSR_EIE        0x80000000                      /* enable XBI interrupts */
#define BCSR_RW         0x80000025
#define BESR_V_SNT      13                              /* interrupt sent, IPL 14-17 */
#define BESR_XPEND      0x00001000                      /* own interrupt pending */
#define BESR_V_PEND     8                               /* BI interrupt pending */
#define BESR_IDENT      0x00000002                      /* IDENT error */
#define BESR_NEXRD      0x00000004                      /* BI interlock read failed */
#define BESR_W1C        0x00000087
#define BVOR_RW         0x0000FE00
#define BVR_RW          0x0000FFFC
#define BDCR1_RW        0x0000005C
#define DWMBB_ACSR_CRST 0x40000000                      /* ACSR <30>: control reset */

#define XBI_DTYPE       0x00072107                      /* DWMBA/B: rev. 7, 2107 */
#define XDEV_DWMBB_A    0x00012002                      /* XDEV: DWMBB/A, rev. 1 */
#define XBI_DTYPE_BB    0x000A210F                      /* DWMBB/B: rev. A, 210F */
#define XBI_DWMBB       SYS_XMI2                        /* XMI-2 models: DWMBBs */

/* Debug flags */

#define XBIDEB_REG      0x0001                          /* register accesses */
#define XBIDEB_INT      0x0002                          /* interrupts */
#define XBIDEB_ERR      0x0004                          /* errors */

typedef struct {
    XMI_NODE    xn;                                     /* the DWMBA/A's XMI node */
    uint32      arear, aesr, aimr, aivintr, adg1;
    uint32      bcsr, besr, bidr, btim, bvor, bvr, bdcr1;
    uint32      autlr, acsr, arvr, xfaer, abear;        /* DWMBB/A only */
    uint32      *pmr;                                   /* DWMBB: page map RAM */
    BIIC        biic;                                   /* the DWMBA/B's BIIC */
    } XBI_CTX;

XBI_CTX xbi[BI_NUM];
uint32 nexus_req[NEXUS_HLVL][BI_REQ_WORDS];             /* BI nodes' requests */

extern int32 uba_get_ubvector (int32 lvl);

t_stat xbi_reset (DEVICE *dptr);
t_stat xbi_show (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
t_stat xbib_rd (int32 *val, int32 pa, int32 lnt);
t_stat xbib_wr (int32 val, int32 pa, int32 lnt);
t_stat xbi_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
const char *xbi_description (DEVICE *dptr);
static t_bool xbi_xmi_rd (XMI_NODE *xn, uint32 ofs, uint32 *val);
static t_bool xbi_xmi_wr (XMI_NODE *xn, uint32 ofs, uint32 val, int32 lnt);
static void xbi_xmi_ctl (XMI_NODE *xn, uint32 bit);
static t_bool xbi_nses (XMI_NODE *xn);
static void xbi_node_text (int32 node, int32 dtype, char *buf, size_t lnt);
static DEVICE *xbi_host_node (int32 nexus);
static int32 xbi_bi_count (void);
static void xbi_bi_text (int32 bi, char *buf, size_t lnt);
static t_bool xbi_bi_there (int32 bi);
static int32 xbi_bi_devs (int32 bi, char *buf, size_t lnt);
static void xbi_ctx_init (int32 b);
static void xbi_init (int32 b);

/* The shared VAXBI code's view of the model (vax_bi.c) */

const BI_HOST bi_host = {
    NULL, 0, NULL, NULL,                                /* no BI memory */
    &xbi_node_text, &xbi_host_node, &xbi_bi_count, &xbi_bi_text,
    &xbi_bi_there                                       /* a DWMBA only with */
    };                                                  /* VAXBI devices */

/* XBI data structures

   xbi_dev      XBI device descriptor
   xbi_unit     XBI unit
   xbi_reg      XBI register list
*/

DIB xbi_dib = { XBI_BI_NODE, 0, &xbib_rd, &xbib_wr, 0, 0 }; /* VAXBI 0's DWMBA/B */
DIB xbib_dib[BI_NUM];                                   /* the others' (built) */

UNIT xbi_unit = { UDATA (NULL, 0, 0) };

#define XBI_REG(nm, fld, desc) \
    { STRDATAD (nm, xbi[0].fld, 16, 32, 0, BI_NUM, sizeof (XBI_CTX), 0, desc ", per VAXBI") }

REG xbi_reg[] = {
    XBI_REG (XDEV,    xn.xdev,    "DWMBA/A device register"),
    XBI_REG (XBER,    xn.xber,    "DWMBA/A bus error register"),
    XBI_REG (XFADR,   xn.xfadr,   "DWMBA/A failing address register"),
    XBI_REG (AREAR,   arear,      "responder error address register"),
    XBI_REG (AESR,    aesr,       "DWMBA/A error summary register"),
    XBI_REG (AIMR,    aimr,       "DWMBA/A interrupt mask register"),
    XBI_REG (AIVINTR, aivintr,    "IVINTR destination register"),
    XBI_REG (ADG1,    adg1,       "DWMBA/A diagnostic register 1"),
    XBI_REG (BCSR,    bcsr,       "DWMBA/B control and status register"),
    XBI_REG (BESR,    besr,       "DWMBA/B error summary register (W1C bits)"),
    XBI_REG (BIDR,    bidr,       "XMI interrupt destination register"),
    XBI_REG (BVOR,    bvor,       "vector offset register"),
    XBI_REG (BVR,     bvr,        "the DWMBA's own vector register"),
    XBI_REG (BDCR1,   bdcr1,      "DWMBA/B diagnostic control register 1"),
    XBI_REG (AUTLR,   autlr,      "DWMBB/A utility register"),
    XBI_REG (ACSR,    acsr,       "DWMBB/A control and status register"),
    XBI_REG (ARVR,    arvr,       "DWMBB/A return vector register"),
    XBI_REG (XFAER,   xfaer,      "DWMBB/A failing address extension register"),
    XBI_REG (ABEAR,   abear,      "DWMBB/A VAXBI error address register"),
    XBI_REG (DTYPE,   biic.dtype, "DWMBA/B BIIC device type"),
    XBI_REG (BICSR,   biic.csr,   "DWMBA/B BIIC VAXBI control/status"),
    XBI_REG (BER,     biic.ber,   "DWMBA/B BIIC bus error"),
    XBI_REG (EICR,    biic.eicr,  "DWMBA/B BIIC error interrupt control"),
    XBI_REG (IDEST,   biic.idest, "DWMBA/B BIIC interrupt destination"),
    XBI_REG (SADR,    biic.sa,    "DWMBA/B BIIC starting address (DMA window)"),
    XBI_REG (EADR,    biic.ea,    "DWMBA/B BIIC ending address (DMA window)"),
    XBI_REG (BCICSR,  biic.bcic,  "DWMBA/B BIIC BCI control/status"),
    XBI_REG (UINTR,   biic.uiic,  "DWMBA/B BIIC user interrupt control"),
    { BRDATAD (NEXREQ, nexus_req[0], 16, 32, NEXUS_HLVL * BI_REQ_WORDS,
               "VAXBI interrupt requests, per level (14-17) and nexus"), REG_RO },
    { NULL }
    };

MTAB xbi_mod[] = {
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "ADAPTERS", NULL, NULL, &xbi_show, NULL,
      "Display the DWMBAs: XMI node, VAXBI, interrupt setup" },
    { MTAB_XTD|MTAB_VDV, 1, "", NULL, NULL, &xbi_show, NULL, /* the same in a */
      NULL },                                           /* plain SHOW XBI */
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "NODES", NULL, NULL, &bi_show_nodes, NULL,
      "Display the VAXBI nodes of every VAXBI" },
    { 0 }
    };

DEBTAB xbi_deb[] = {
    { "REG",  XBIDEB_REG, "DWMBA register accesses" },
    { "INT",  XBIDEB_INT, "VAXBI interrupts through the DWMBA, IDENTs" },
    { "ERR",  XBIDEB_ERR, "VAXBI NO ACKs, read error responses, write failures" },
    { NULL, 0 }
    };

DEVICE xbi_dev = {
    "XBI", &xbi_unit, xbi_reg, xbi_mod,
    1, 16, 30, 1, 16, 8,
    NULL, NULL, &xbi_reset,
    NULL, NULL, NULL,
    &xbi_dib, DEV_NEXUS | DEV_DEBUG | DEV_DISABLE, 0, xbi_deb, NULL, NULL, &xbi_help, NULL, NULL,
    &xbi_description
    };

/* VAXBI <-> XMI node */

static int32 xbi_of_xmi_node (int32 node)               /* -1: no DWMBA's node */
{
int32 b;

for (b = 0; b < BI_NUM; b++) {
    if (XBI_XMI_NODE (b) == node)
        return b;
    }
return -1;
}

static t_bool xbi_there (int32 b)                       /* DWMBA b present */
{
return (b >= 0) && (b < xbi_bi_count ()) && bi_present (b) &&
       (xmi_tab[XBI_XMI_NODE (b)] == &xbi[b].xn);
}

static int32 xbi_of_pa (uint32 pa)                      /* DWMBA of an adapter */
{                                                       /* space address, -1 none */
int32 b;

if (!ADDR_IS_ADP (pa))
    return -1;
b = xbi_of_xmi_node (ADP_GETNODE (pa));
return xbi_there (b) ? b : -1;
}

/* The XMI node of VAXBI bi's DWMBA (the console's R1, vax6000_con.c) */

int32 xbi_xmi_node_of_bi (int32 bi)
{
return XBI_XMI_NODE (bi);
}

/* The VAXBIs the model can have: those whose DWMBA's XMI node is not a
   CPU's (VAXBI 4 and 5 would be at XMI nodes 1 and 2, the KA62A's slots;
   one CPU at node 1) */

static int32 xbi_bi_count (void)
{
return 4;
}

/* The enabled VAXBI devices on VAXBI bi (-1: on any VAXBI), not counting
   the DWMBA/B itself (the XBI device's DIB, node 1 of VAXBI 0); their
   names into buf (if not NULL), separated by commas */

static int32 xbi_bi_devs (int32 bi, char *buf, size_t lnt)
{
int32 i, n = 0;
DEVICE *dptr;
DIB *dibp;

if (buf != NULL)
    buf[0] = 0;
for (i = 0; (dptr = sim_devices[i]) != NULL; i++) {
    dibp = (DIB *) dptr->ctxt;
    if ((dptr == &xbi_dev) || !(dptr->flags & DEV_NEXUS) ||
        (dptr->flags & DEV_DIS) || (dibp == NULL))
        continue;
    if ((bi >= 0) && (BI_NEXUS_BI ((int32) (dibp->ba & BI_NEXUS_MASK)) != bi))
        continue;
    n++;
    if ((buf != NULL) && ((strlen (buf) + strlen (dptr->name) + 3) < lnt)) {
        if (buf[0])
            strcat (buf, ", ");
        strcat (buf, dptr->name);
        }
    }
return n;
}

/* VAXBI bi there (vax_bi.c's bi_present): its DWMBA is there while a VAXBI
   device is enabled on it, VAXBI 0's too (an XMI node without a module
   otherwise); none after SET XBI DISABLED */

static t_bool xbi_bi_there (int32 bi)
{
if (xbi_dev.flags & DEV_DIS)
    return FALSE;
return xbi_bi_devs (bi, NULL, 0) > 0;
}

static void xbi_bi_text (int32 bi, char *buf, size_t lnt)
{
snprintf (buf, lnt, "%s at XMI node %X", XBI_DWMBB? "DWMBB": "DWMBA", XBI_XMI_NODE (bi));
}

static void xbi_node_text (int32 node, int32 dtype, char *buf, size_t lnt)
{
buf[0] = 0;
if (BI_NEXUS_NODE (node) == XBI_BI_NODE)
    snprintf (buf, lnt, "XMI node %X", XBI_XMI_NODE (BI_NEXUS_BI (node)));
}

static DEVICE *xbi_host_node (int32 nexus)              /* DWMBA/B of VAXBI 1-5 */
{
if ((BI_NEXUS_NODE (nexus) == XBI_BI_NODE) && (BI_NEXUS_BI (nexus) > 0) &&
    bi_present (BI_NEXUS_BI (nexus)))
    return &xbi_dev;
return NULL;
}

/* The DWMBAs into the XMI node table, the DWMBA/Bs of VAXBI 1-5 into the
   nexus table (build_dib_tab; VAXBI 0's DWMBA/B is the device's own DIB) */

t_stat xbi_build_tab (void)
{
int32 b;
t_stat r;
char names[128];

if (xbi[0].xn.rd == NULL) {                             /* before the first reset */
    for (b = 0; b < BI_NUM; b++) {                      /* (the CPU's reset builds */
        xbi_ctx_init (b);                               /* the tables first) */
        xbi_init (b);
        }
    }

if ((xbi_dev.flags & DEV_DIS) &&                        /* no DWMBAs, but */
    (xbi_bi_devs (-1, names, sizeof (names)) > 0))      /* VAXBI devices? */
    return sim_messagef (SCPE_NOFNC, "XBI is disabled (no DWMBA), but VAXBI "
                         "devices are enabled: %s\n", names);
for (b = 0; b < xbi_bi_count (); b++) {
    if (!bi_present (b))
        continue;
    if ((r = xmi_add_node (&xbi[b].xn, XBI_XMI_NODE (b))) != SCPE_OK)
        return sim_messagef (r, "XBI: the DWMBA of VAXBI %d needs XMI node %X\n",
                             b, XBI_XMI_NODE (b));
    if (b == 0)
        continue;
    xbib_dib[b] = xbi_dib;
    xbib_dib[b].ba = (uint32) (b * 16 + XBI_BI_NODE);
    if ((r = build_nexus_tab (&xbi_dev, &xbib_dib[b])) != SCPE_OK)
        return r;
    }
return SCPE_OK;
}

/* VAXBI interrupt requests on VAXBI b at relative level l (0-3) */

static t_bool xbi_bi_req (int32 b, int32 l)
{
int32 n;

for (n = b * 16; n < (b + 1) * 16; n++) {
    if (BI_REQ_TST (l, n))
        return TRUE;
    }
return FALSE;
}

/* The XMI INTR levels the DWMBAs request of the CPU at XMI node cpu
   (bit l = IPL 14 + l): the levels with a VAXBI request, from the DWMBAs
   whose BCSR <31> is set and whose BIDR names the CPU */

static t_bool xbi_takes (int32 b, int32 cpu)
{
return xbi_there (b) && (xbi[b].bcsr & BCSR_EIE) &&
       ((xbi[b].bidr >> cpu) & 1);
}

int32 xbi_int_levels (int32 cpu)
{
int32 b, l, m = 0;

for (b = 0; b < BI_NUM; b++) {
    if (!xbi_takes (b, cpu))
        continue;
    for (l = 0; l < NEXUS_HLVL; l++) {
        if (xbi_bi_req (b, l))
            m = m | (1 << l);
        }
    }
return m;
}

/* IDENT at IPL 14 + l from the CPU at XMI node cpu: the first DWMBA (in
   VAXBI order) that requests at that level; on its VAXBI the requesting
   node with the lowest number answers (decided by Claude, as with the
   NBI).  The vector gets BVOR when its <13:9> are 0; 0 = passive release
   (BESR IDENT error) */

int32 xbi_vector (int32 cpu, int32 l)
{
int32 b, i, vec;

for (b = 0; b < BI_NUM; b++) {
    if (!xbi_takes (b, cpu) || !xbi_bi_req (b, l))
        continue;
    for (i = b * 16; i < (b + 1) * 16; i++) {
        if (!BI_REQ_TST (l, i))
            continue;
        BI_REQ_CLR (l, i);
        if (i == uba_node ())                           /* DWBUA: its Unibus */
            vec = uba_get_ubvector (l);                 /* or own vector */
        else if (bi_nexus_has_ack (i))
            vec = bi_nexus_ack (i, l + 4);
        else vec = 0;
        if (vec == 0)
            xbi[b].besr = xbi[b].besr | BESR_IDENT;     /* passive release */
        else if ((vec & 0x3E00) == 0)
            vec = vec | (int32) (xbi[b].bvor & BVOR_RW);
        sim_debug (XBIDEB_INT, &xbi_dev, "IPL %X IDENT from node %X: VAXBI %d node %d, vector %04X\n",
                   l + IPL_HMIN, cpu, b, BI_NEXUS_NODE (i), vec);
        return vec;
        }
    }
return 0;
}

/* XMI node space registers */

static t_bool xbi_xmi_rd (XMI_NODE *xn, uint32 ofs, uint32 *val)
{
XBI_CTX *x = (XBI_CTX *) xn->ctx;
int32 b = (int32) (x - xbi);
int32 l, pend = 0, snt = 0;

switch (ofs) {

    case XBI_AREAR:
        *val = x->arear;
        break;

    case XBI_AESR:
        *val = x->aesr | AESR_CABLE;
        break;

    case XBI_AIMR:
        *val = x->aimr;
        break;

    case XBI_AIVINTR:
        *val = x->aivintr;
        break;

    case XBI_ADG1:
        *val = x->adg1;
        break;

    case XBI_BCSR:
        *val = x->bcsr;
        break;

    case XBI_BESR:                                      /* pending and sent from */
        for (l = 0; l < NEXUS_HLVL; l++) {              /* the BI requests */
            if (xbi_bi_req (b, l)) {
                pend = pend | (1 << l);
                if (x->bcsr & BCSR_EIE)
                    snt = snt | (1 << l);
                }
            }
        *val = (x->besr & BESR_W1C) | ((uint32) pend << BESR_V_PEND) |
               ((uint32) snt << BESR_V_SNT);
        break;

    case XBI_BIDR:
        *val = x->bidr;
        break;

    case XBI_BTIM:
        *val = x->btim;
        break;

    case XBI_BVOR:
        *val = x->bvor;
        break;

    case XBI_BVR:
        *val = x->bvr;
        break;

    case XBI_BDCR1:
        *val = x->bdcr1;
        break;

    case XBI_RSVD:                                      /* undefined: 0 */
        *val = 0;
        break;

    default:
        if (!XBI_DWMBB)                                 /* DWMBA: no more */
            return FALSE;
        if ((ofs >= XBI_PMR) && (ofs < (XBI_PMR + 4 * XBI_PMR_NUM))) {
            *val = (x->pmr != NULL)? x->pmr[(ofs - XBI_PMR) >> 2]: 0;
            break;
            }
        switch (ofs) {
        case XBI_AUTLR:
            *val = x->autlr;
            break;
        case XBI_ACSR:
            *val = x->acsr;
            break;
        case XBI_ARVR:
            *val = x->arvr;
            break;
        case XBI_XFAER:
            *val = x->xfaer;
            break;
        case XBI_ABEAR:
            *val = x->abear;
            break;
        default:
            return FALSE;
            }
        break;
        }
return TRUE;
}

static t_bool xbi_xmi_wr (XMI_NODE *xn, uint32 ofs, uint32 val, int32 lnt)
{
XBI_CTX *x = (XBI_CTX *) xn->ctx;
uint32 m = xmi_wr_vmask;                                /* the bytes written */

#define XBI_MERGE(r,rw) r = (r & ~((rw) & m)) | (val & (rw) & m)

sim_debug (XBIDEB_REG, &xbi_dev, "XMI node %X +%02X <- %08X (mask %08X)\n",
           xn->node, ofs, val, m);
switch (ofs) {

    case XBI_AREAR:                                     /* read only */
    case XBI_BTIM:
    case XBI_RSVD:
        break;

    case XBI_AESR:
        x->aesr = x->aesr & ~(val & AESR_W1C & m);
        if ((x->aesr & AESR_W1C) == 0)                  /* all errors gone: */
            x->aesr = 0;                                /* status unlocked */
        break;

    case XBI_AIMR:
        XBI_MERGE (x->aimr, AIMR_RW);
        break;

    case XBI_AIVINTR:
        XBI_MERGE (x->aivintr, 0xFFFFFFFF);
        break;

    case XBI_ADG1:
        XBI_MERGE (x->adg1, ADG1_RW);
        break;

    case XBI_BCSR:
        XBI_MERGE (x->bcsr, BCSR_RW);
        break;

    case XBI_BESR:
        x->besr = x->besr & ~(val & BESR_W1C & m);
        break;

    case XBI_BIDR:
        XBI_MERGE (x->bidr, 0xFFFFFFFF);
        break;

    case XBI_BVOR:
        XBI_MERGE (x->bvor, BVOR_RW);
        break;

    case XBI_BVR:
        XBI_MERGE (x->bvr, BVR_RW);
        break;

    case XBI_BDCR1:
        XBI_MERGE (x->bdcr1, BDCR1_RW);
        break;

    default:
        if (!XBI_DWMBB)                                 /* DWMBA: no more */
            return FALSE;
        if ((ofs >= XBI_PMR) && (ofs < (XBI_PMR + 4 * XBI_PMR_NUM))) {
            if (x->pmr == NULL)
                x->pmr = (uint32 *) calloc (XBI_PMR_NUM, sizeof (uint32));
            if (x->pmr != NULL)                         /* kept (compatibility */
                x->pmr[(ofs - XBI_PMR) >> 2] = val;     /* mode: not used) */
            break;
            }
        switch (ofs) {                                  /* DWMBB registers ignore */
        case XBI_AUTLR:                                 /* the byte mask */
            x->autlr = val;
            break;
        case XBI_ACSR:                                  /* <30> control reset */
            x->acsr = val & ~DWMBB_ACSR_CRST;           /* is done at once */
            break;
        case XBI_ARVR:
            x->arvr = val;
            break;
        case XBI_XFAER:                                 /* read only */
        case XBI_ABEAR:
            break;
        default:
            return FALSE;
            }
        break;
        }
return TRUE;
}

static t_bool xbi_nses (XMI_NODE *xn)                   /* node-specific errors */
{
XBI_CTX *x = (XBI_CTX *) xn->ctx;

return ((x->aesr & AESR_W1C) != 0);
}

/* The DWMBA/B's BIIC (VAXBI node 1): as the NBIB's */

static int32 xbib_num (int32 pa)                        /* VAXBI of a node space */
{                                                       /* address */
int32 b = xbi_of_xmi_node (ADP_GETNODE ((uint32) pa));

return (b < 0) ? 0 : b;
}

t_stat xbib_rd (int32 *val, int32 pa, int32 lnt)
{
int32 ofs = (pa & 0x1FFF) >> 2;
BIIC *p = &xbi[xbib_num (pa)].biic;

switch (ofs) {
    case BI_DTYPE:  *val = (int32) p->dtype; break;
    case BI_CSR:                                        /* summaries from BER */
        *val = (int32) ((p->csr & BICSR_RD) | XBI_BI_NODE |
               ((p->ber & 0x7FFF0000) ? BICSR_HES : 0) |
               ((p->ber & 0x00000007) ? BICSR_SES : 0));
        break;
    case BI_BER:    *val = (int32) (p->ber & BIBER_RD); break;
    case BI_EICR:   *val = (int32) (p->eicr & BIECR_RD); break;
    case BI_IDEST:  *val = (int32) (p->idest & BIID_RD); break;
    case BI_IMSK:   *val = (int32) p->imsk; break;
    case BI_FIDEST: *val = (int32) p->fidest; break;
    case BI_ISRC:   *val = (int32) p->isrc; break;
    case BI_SA:     *val = (int32) p->sa; break;
    case BI_EA:     *val = (int32) p->ea; break;
    case BI_BCIC:   *val = (int32) (p->bcic & BIBCI_RD); break;
    case BI_WSTS:   *val = (int32) p->wsts; break;
    case BI_FICMD:  *val = (int32) p->ficmd; break;
    case BI_UIIC:   *val = (int32) (p->uiic & BIICR_RD); break;
    case BI_GPR0:   *val = (int32) p->gpr0; break;
    case BI_GPR1:   *val = (int32) p->gpr1; break;
    case BI_GPR2:   *val = (int32) p->gpr2; break;
    case BI_GPR3:   *val = (int32) p->gpr3; break;
    default:
        return SCPE_NXM;
        }
sim_debug (XBIDEB_REG, &xbi_dev, "VAXBI %d DWMBA/B BIIC %03X -> %08X\n",
           xbib_num (pa), ofs << 2, *val);
return SCPE_OK;
}

t_stat xbib_wr (int32 val, int32 pa, int32 lnt)
{
int32 ofs = (pa & 0x1FFF) >> 2;
BIIC *p = &xbi[xbib_num (pa)].biic;
uint32 *rp;
uint32 w1c = 0;

switch (ofs) {
    case BI_DTYPE:  rp = &p->dtype; break;
    case BI_CSR:    rp = &p->csr; break;
    case BI_BER:    rp = &p->ber; w1c = BIBER_W1C; break;
    case BI_EICR:   rp = &p->eicr; w1c = BIECR_W1C; break;
    case BI_IDEST:  rp = &p->idest; break;
    case BI_IMSK:   rp = &p->imsk; break;
    case BI_FIDEST: rp = &p->fidest; break;
    case BI_ISRC:   rp = &p->isrc; break;
    case BI_SA:     rp = &p->sa; break;
    case BI_EA:     rp = &p->ea; break;
    case BI_BCIC:   rp = &p->bcic; break;
    case BI_WSTS:   rp = &p->wsts; break;
    case BI_FICMD:  rp = &p->ficmd; break;
    case BI_UIIC:   rp = &p->uiic; w1c = BIICR_W1C; break;
    case BI_GPR0:   rp = &p->gpr0; break;
    case BI_GPR1:   rp = &p->gpr1; break;
    case BI_GPR2:   rp = &p->gpr2; break;
    case BI_GPR3:   rp = &p->gpr3; break;
    default:
        return SCPE_NXM;
        }
sim_debug (XBIDEB_REG, &xbi_dev, "VAXBI %d DWMBA/B BIIC %03X <- %08X\n",
           xbib_num (pa), ofs << 2, val);
val = bi_merge_write ((int32) *rp, val, pa, lnt, w1c);
switch (ofs) {
    case BI_CSR:                                        /* node, STS, revision */
        p->csr = (p->csr & ~BICSR_RW) | ((uint32) val & BICSR_RW);
        break;
    case BI_BER:                                        /* W1C error bits */
        p->ber = p->ber & ~((uint32) val & BIBER_W1C);
        break;
    case BI_EICR:
        p->eicr = (p->eicr & ~(BIECR_RW | ((uint32) val & BIECR_W1C))) | ((uint32) val & BIECR_RW);
        break;
    case BI_UIIC:
        p->uiic = (p->uiic & ~(BIICR_RW | ((uint32) val & BIICR_W1C))) | ((uint32) val & BIICR_RW);
        break;
    case BI_BCIC:
        p->bcic = (uint32) val & BIBCI_RW;
        break;
    case BI_IDEST:
        p->idest = (uint32) val & BIID_RW;
        break;
    default:
        *rp = (uint32) val;
        break;
        }
return SCPE_OK;
}

/* CPU access to a DWMBA's XMI I/O space (ReadReg/WriteReg; the DWBUA and
   KLESI-B windows go to ReadIO/WriteIO first).  The VAXBI node space is
   the first 16 * 8 KB; everything else of the 32 MB has no responder on
   the simulated VAXBI.

   xbi_rd:  XBI_NONE (no DWMBA there: the XMI command is not acknowledged),
            XBI_OK (*val), or XBI_RER (nobody on the VAXBI: read error
            response to the CPU)
   xbi_wr:  FALSE when there is no DWMBA; a write nobody on the VAXBI takes
            completes on the XMI and is reported by the DWMBA (AESR <6>,
            WE IVINTR) */

static void xbi_bi_noack (int32 b, uint32 pa, t_bool wr)
{
xbi[b].biic.ber = xbi[b].biic.ber | BIBER_NEX;
sim_debug (XBIDEB_ERR, &xbi_dev, "VAXBI %d %s at %08X: no acknowledge, PC %08X\n",
           b, wr ? "write" : "read", pa, fault_PC);
}

int32 xbi_rd (uint32 pa, int32 lnt, int32 *val)
{
int32 b = xbi_of_pa (pa);
uint32 ofs;

if (b < 0)
    return XBI_NONE;
ofs = pa & ADP_OFS;
*val = 0;
if ((ofs < BI_NODESPACE) &&
    (bi_nexus_rd (b * 16 + (int32) (ofs >> REG_V_NEXUS), val, (int32) pa, lnt) == SCPE_OK))
    return XBI_OK;
if (((ofs & ~3u) == (BI_CSR << 2)) &&                   /* node 0's BICSR, nobody */
    (xbib_rd (val, (int32) pa, lnt) == SCPE_OK))        /* there: the DWMBA/B's */
    return XBI_OK;                                      /* (VMS: its node number) */
xbi_bi_noack (b, pa, FALSE);
return XBI_RER;
}

t_bool xbi_wr (uint32 pa, int32 val, int32 lnt)
{
int32 b = xbi_of_pa (pa);
uint32 ofs;

if (b < 0)
    return FALSE;
ofs = pa & ADP_OFS;
if ((ofs < BI_NODESPACE) &&
    (bi_nexus_wr (b * 16 + (int32) (ofs >> REG_V_NEXUS), val, (int32) pa, lnt) == SCPE_OK))
    return TRUE;
xbi_bi_noack (b, pa, TRUE);
if ((xbi[b].aesr & AESR_W1C) == 0) {                    /* status not locked: */
    xbi[b].arear = ((uint32) XMI_LEN_LONG << XFADR_V_FLN) | /* failing length, */
        (pa & XFADR_ADDR);                              /* address (as in XFADR), */
    xbi[b].aesr = ((uint32) xmi_fcid (ka_cur_xn ()) << AESR_V_EID) | /* commander */
                  ((uint32) XMI_CMD_WMASK << AESR_V_ECMD);
    }
xbi[b].aesr = xbi[b].aesr | AESR_IOWF;
if (xbi[b].aimr & AIMR_IVINTR) {                        /* IVINTR enabled */
    sim_debug (XBIDEB_ERR, &xbi_dev, "VAXBI %d: WE IVINTR to %04X\n",
               b, xbi[b].aivintr & 0xFFFF);
    ka_we_ivintr (xbi[b].aivintr & 0xFFFF);
    }
return TRUE;
}

/* Reset: a DWMBA as after the console's power-up self-test */

static void xbi_init (int32 b)
{
XBI_CTX *x = &xbi[b];

x->xn.xber = 0;                                         /* STF cleared by */
x->xn.xfadr = 0;                                        /* the self-test */
x->arear = x->aesr = x->aimr = x->aivintr = x->adg1 = 0;
x->bcsr = x->besr = x->bidr = x->btim = x->bvor = x->bvr = x->bdcr1 = 0;
x->autlr = x->acsr = x->arvr = x->xfaer = x->abear = 0; /* DWMBB: compatibility */
if (x->pmr != NULL)                                     /* mode after a reset */
    memset (x->pmr, 0, XBI_PMR_NUM * sizeof (uint32));
memset (&x->biic, 0, sizeof (x->biic));
x->biic.dtype = XBI_DWMBB? XBI_DTYPE_BB: XBI_DTYPE;     /* written by the console */
x->biic.csr = (1u << BICSR_V_IF) | BICSR_STS | XBI_BI_NODE;
}

static void xbi_ctx_init (int32 b)
{
XBI_CTX *x = &xbi[b];

x->xn.name = XBI_DWMBB? "DWMBB/A": "DWMBA/A";
x->xn.dev = &xbi_dev;
x->xn.xdev = XBI_DWMBB? XDEV_DWMBB_A: XDEV_DWMBA_A;
x->xn.xber_impl = XBI_XBER_IMPL;
x->xn.cmdr = TRUE;
x->xn.rd = &xbi_xmi_rd;
x->xn.wr = &xbi_xmi_wr;
x->xn.ctl = &xbi_xmi_ctl;
x->xn.nses = &xbi_nses;
x->xn.ctx = x;
}

/* XBER NRST: both modules and the VAXBI (its nodes' resets); NRST reads
   back 0 */

static void xbi_xmi_ctl (XMI_NODE *xn, uint32 bit)
{
XBI_CTX *x = (XBI_CTX *) xn->ctx;
int32 b = (int32) (x - xbi);
int32 i;
DEVICE *dptr;
DIB *dibp;

if (bit != XBER_NRST)
    return;
sim_debug (XBIDEB_REG, &xbi_dev, "VAXBI %d: node reset (XBER NRST)\n", b);
xbi_init (b);
for (i = 0; (dptr = sim_devices[i]) != NULL; i++) {     /* the VAXBI's nodes */
    dibp = (DIB *) dptr->ctxt;
    if ((dptr == &xbi_dev) || !(dptr->flags & DEV_NEXUS) ||
        (dptr->flags & DEV_DIS) || (dibp == NULL) || (dptr->reset == NULL))
        continue;
    if (BI_NEXUS_BI ((int32) (dibp->ba & BI_NEXUS_MASK)) == b)
        dptr->reset (dptr);
    }
xn->xber = xn->xber & ~XBER_NRST;
}

t_stat xbi_reset (DEVICE *dptr)
{
int32 b, l, w;
char names[128];

if ((dptr->flags & DEV_DIS) &&                          /* SET XBI DISABLED with */
    (xbi_bi_devs (-1, names, sizeof (names)) > 0)) {    /* VAXBI devices: refused */
    dptr->flags = dptr->flags & ~DEV_DIS;
    return sim_messagef (SCPE_NOFNC, "XBI: these VAXBI devices need a DWMBA, "
                         "disable them first: %s\n", names);
    }

for (b = 0; b < BI_NUM; b++) {
    xbi_ctx_init (b);
    xbi_init (b);
    }
for (l = 0; l < NEXUS_HLVL; l++) {                      /* (the devices' resets */
    for (w = 0; w < BI_REQ_WORDS; w++)                  /* set them again) */
        nexus_req[l][w] = 0;
    }
return SCPE_OK;
}

/* SHOW XBI ADAPTERS (val 0), and a plain SHOW XBI (val 1): there the
   list follows the device name after a heading, and SCP ends the last
   line */

t_stat xbi_show (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 b, n = 0;

if (val) {
    for (b = 0; b < xbi_bi_count (); b++)
        n = n + (bi_present (b) != 0);
    if (n == 0) {
        fprintf (st, "no %s", XBI_DWMBB? "DWMBB": "DWMBA");
        return SCPE_OK;
        }
    fprintf (st, "%d %s%s:", n, XBI_DWMBB? "DWMBB": "DWMBA", (n == 1)? "": "s");
    }
n = 0;
for (b = 0; b < xbi_bi_count (); b++) {
    XBI_CTX *x = &xbi[b];

    if (!bi_present (b))
        continue;
    n++;
    fprintf (st, "%sVAXBI %d: %s at XMI node %X, %s/B at VAXBI node %d; "
                 "XBI interrupts %s, destinations %04X, vector offset %04X%s",
             val? "\n": "",                             /* plain SHOW: line end */
             b, XBI_DWMBB? "DWMBB": "DWMBA", XBI_XMI_NODE (b),   /* before */
             XBI_DWMBB? "DWMBB": "DWMBA", XBI_BI_NODE, (x->bcsr & BCSR_EIE) ? "enabled" : "disabled",
             x->bidr & 0xFFFF, x->bvor & BVOR_RW, val? "": "\n");
    }
if (n == 0)
    fprintf (st, "no %s\n", XBI_DWMBB? "DWMBB": "DWMBA");
return SCPE_OK;
}

t_stat xbi_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "DWMBA XMI-to-VAXBI adapters (XBI)\n\n");
fprintf (st, "The DWMBA connects a VAXBI to the XMI.  A VAXBI and its DWMBA are\n");
fprintf (st, "there while a VAXBI device is enabled on it: VAXBI 0 holds the KDB50\n");
fprintf (st, "and the other VAXBI options at first, VAXBI 1-3 the devices put on them\n");
fprintf (st, "(SET dev BI=b).  With all VAXBI devices disabled, no DWMBA is in the\n");
fprintf (st, "XMI.  SET XBI DISABLED removes all DWMBAs (until SET XBI ENABLED); it\n");
fprintf (st, "is refused while VAXBI devices are enabled (the message names them).\n");
fprintf (st, "The DWMBA of VAXBI 0-3 is XMI node D, E, C, B (DEC's order of the\n");
fprintf (st, "adapters).  The DWMBA/B is node 1 of its VAXBI (device type 2107).\n\n");
fprintf (st, "On the VAX 6500 and 6600 (XMI-2) the adapters are DWMBBs: DWMBB/A XDEV\n");
fprintf (st, "0001 2002, DWMBB/B device type 210F, and the DWMBB/A's further registers\n");
fprintf (st, "AUTLR, ACSR, ARVR, XFAER, ABEAR and its 64K page map registers (node\n");
fprintf (st, "space + 200 to + 401FC).  The DWMBB stays in DWMBA compatibility mode (its\n");
fprintf (st, "state after a reset, the mode VMS V5.5 uses): the page map registers\n");
fprintf (st, "keep what is written, VAXBI addresses are not translated.\n\n");
fprintf (st, "The CPU reaches VAXBI node n of VAXBI b at 2000 0000 + XMI node * 0200 0000\n");
fprintf (st, "+ n * 2000; a read nobody answers ends in a machine check, a write\n");
fprintf (st, "nobody answers sets AESR <6> and, with AIMR <31>, sends a write error\n");
fprintf (st, "IVINTR to the AIVINTR destinations.  VAXBI interrupts reach the CPUs\n");
fprintf (st, "named in BIDR when BCSR <31> is set.\n\n");
fprintf (st, "  SHOW XBI ADAPTERS     the DWMBAs and their interrupt setup (also SHOW XBI)\n");
fprintf (st, "  SHOW XBI NODES        the nodes of every VAXBI\n");
fprintf (st, "  EXAMINE XMI <address> a DWMBA's XMI registers (XMI node space)\n\n");
fprint_reg_help (st, dptr);
fprint_show_help (st, dptr);
fprint_set_help (st, dptr);
return SCPE_OK;
}

const char *xbi_description (DEVICE *dptr)
{
return "DWMBA XMI-to-VAXBI adapters";
}
