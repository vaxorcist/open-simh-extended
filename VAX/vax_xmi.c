/* vax_xmi.c: XMI bus, shared by the XMI systems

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

   xmi          XMI bus: node table, node space, commander errors

   23-Dec-2026  Ulli    A plain SHOW XMI lists the nodes too (as SHOW XMI
                        CONFIG; it showed nothing)
   22-Dec-2026  Ulli    xmi_wr_vmask (the bytes of a node register write),
                        xmi_cmdr_err (a commander's error other than CNAK,
                        such as a read error response from an adapter)
                        (docs/VAX6000_plan.md, phase 3)
   21-Dec-2026  Ulli    First version (docs/VAX6000_plan.md, phase 2)

   See vax_xmi.h for what this module does and what the systems do.
*/

#include "vax_defs.h"
#include "vax_xmi.h"

#define XMIDEB_REG      0x01                            /* debug: node registers */
#define XMIDEB_ERR      0x02                            /* debug: NO ACKs */

XMI_NODE *xmi_tab[XMI_NODES] = { NULL };                /* node ID -> node */
uint32 xmi_wr_vmask = 0xFFFFFFFF;                       /* bytes of the write being */
                                                        /* passed to a node's wr */

t_stat xmi_reset (DEVICE *dptr);
t_stat xmi_ex (t_value *vptr, t_addr exta, UNIT *uptr, int32 sw);
t_stat xmi_dep (t_value val, t_addr exta, UNIT *uptr, int32 sw);
t_stat xmi_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
const char *xmi_description (DEVICE *dptr);

/* XMI data structures

   xmi_dev      XMI device descriptor
   xmi_unit     XMI unit
   xmi_mod      XMI modifier list (SHOW XMI CONFIG)
*/

UNIT xmi_unit = { UDATA (NULL, 0, 0) };

REG xmi_reg[] = {
    { NULL }
    };

MTAB xmi_mod[] = {
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "CONFIG", NULL,
      NULL, &xmi_show_config, NULL, "Display the XMI nodes (node ID, module, device type, node space)" },
    { MTAB_XTD|MTAB_VDV, 1, "", NULL,                   /* the same in a plain */
      NULL, &xmi_show_config, NULL, NULL },             /* SHOW XMI (no name: */
                                                        /* not in HELP) */
    { 0 }
    };

DEBTAB xmi_deb[] = {
    { "REG",   XMIDEB_REG,  "accesses to the XMI registers every node has (XDEV, XBER, XFADR)" },
    { "ERR",   XMIDEB_ERR,  "command NO ACKs (no node answered)" },
    { NULL, 0 }
    };

DEVICE xmi_dev = {
    "XMI", &xmi_unit, xmi_reg, xmi_mod,
    1, 16, 30, 4, 16, 32,
    &xmi_ex, &xmi_dep, &xmi_reset,
    NULL, NULL, NULL,
    NULL, DEV_DEBUG, 0, xmi_deb, NULL, NULL, &xmi_help, NULL, NULL,
    &xmi_description
    };

/* Node table: the system's build_dib_tab calls xmi_init_tab, then
   xmi_add_node for every node of its enabled XMI devices */

void xmi_init_tab (void)
{
int32 i;

for (i = 0; i < XMI_NODES; i++)
    xmi_tab[i] = NULL;
}

t_stat xmi_add_node (XMI_NODE *xn, int32 node)
{
if ((xn == NULL) || (node < XMI_NODE_MIN) || (node > XMI_NODE_MAX))
    return sim_messagef (SCPE_IERR, "XMI: invalid node ID %X for %s\n",
                         node, ((xn != NULL) && (xn->name != NULL))? xn->name: "?");
if ((xmi_tab[node] != NULL) && (xmi_tab[node] != xn))
    return sim_messagef (SCPE_STOP, "XMI node %X: %s conflicts with %s\n",
                         node, xn->name, xmi_tab[node]->name);
xn->node = node;
xmi_tab[node] = xn;
return SCPE_OK;
}

/* XBER as read: the node's bits, with error summary (ES, <31>) and the
   node-specific error summary (NSES, <12>) computed */

uint32 xmi_xber_rd (XMI_NODE *xn)
{
uint32 val = xn->xber & ~(XBER_ES | XBER_NSES);

if ((xn->nses != NULL) && xn->nses (xn))
    val = val | XBER_NSES;
if (val & XBER_ERRS)
    val = val | XBER_ES;
return val;
}

/* XBER write: the control bits (NRST, NHALT, XBAD) the node implements
   are read/write, the error and test bits it implements are write one to
   clear, everything else is read only.  A byte or word write changes
   only its bytes (vmask) */

static void xmi_xber_wr (XMI_NODE *xn, uint32 val, uint32 vmask)
{
uint32 old = xn->xber;
uint32 rw = XBER_CTL & xn->xber_impl & vmask;
uint32 w1c = (XBER_ERRS | XBER_ETF | XBER_STF) & xn->xber_impl & vmask;
uint32 set;

xn->xber = (old & ~rw) | (val & rw);                    /* control bits */
xn->xber = xn->xber & ~(val & w1c);                     /* W1C bits */
if ((xn->xber & XBER_CMDR_ERRS) == 0)                   /* all errors gone: */
    xn->xber = xn->xber &                               /* status unlocked */
        ~((XBER_M_FCID << XBER_V_FCID) | (XBER_M_FCMD << XBER_V_FCMD));
set = xn->xber & ~old & (XBER_NRST | XBER_NHALT);       /* 0 -> 1 */
if (xn->ctl != NULL) {
    if (set & XBER_NRST)
        xn->ctl (xn, XBER_NRST);
    if (set & XBER_NHALT)
        xn->ctl (xn, XBER_NHALT);
    }
}

/* Read a node-space longword: TRUE if a node answered */

t_bool xmi_rd (uint32 pa, uint32 *val)
{
XMI_NODE *xn;
uint32 ofs = XMI_GETOFS (pa) & ~3u;

if (!ADDR_IS_XMINODE (pa) || ((xn = xmi_tab[XMI_GETNODE (pa)]) == NULL))
    return FALSE;
switch (ofs) {

    case XMI_XDEV:
        *val = xn->xdev;
        break;

    case XMI_XBER:
        *val = xmi_xber_rd (xn);
        break;

    case XMI_XFADR:
        if (!xn->cmdr)
            return (xn->rd != NULL) && xn->rd (xn, ofs, val);
        *val = xn->xfadr;
        break;

    default:
        return (xn->rd != NULL) && xn->rd (xn, ofs, val);
        }
sim_debug (XMIDEB_REG, &xmi_dev, "node %X (%s) +%02X -> %08X\n",
           xn->node, xn->name, ofs, *val);
return TRUE;
}

/* Write a node-space register: TRUE if a node answered.  val is the
   data right justified, as the CPU delivers it; it is moved to its byte
   position here */

t_bool xmi_wr (uint32 pa, uint32 val, int32 lnt)
{
XMI_NODE *xn;
uint32 ofs = XMI_GETOFS (pa) & ~3u;
uint32 vmask = 0xFFFFFFFF;
int32 sc = (pa & 3) << 3;

if (!ADDR_IS_XMINODE (pa) || ((xn = xmi_tab[XMI_GETNODE (pa)]) == NULL))
    return FALSE;
if (lnt < L_LONG) {                                     /* byte or word: */
    vmask = ((lnt == L_WORD)? 0xFFFFu: 0xFFu) << sc;   /* its bytes */
    val = (val << sc) & vmask;
    }
switch (ofs) {

    case XMI_XDEV:                                      /* R/W (2-42) */
        xn->xdev = (xn->xdev & ~vmask) | (val & vmask);
        break;

    case XMI_XBER:
        xmi_xber_wr (xn, val, vmask);
        break;

    case XMI_XFADR:                                     /* read only */
        if (!xn->cmdr) {
            xmi_wr_vmask = vmask;
            return (xn->wr != NULL) && xn->wr (xn, ofs, val, lnt);
            }
        break;

    default:
        xmi_wr_vmask = vmask;                           /* the bytes written */
        return (xn->wr != NULL) && xn->wr (xn, ofs, val, lnt);
        }
sim_debug (XMIDEB_REG, &xmi_dev, "node %X (%s) +%02X <- %08X (mask %08X)\n",
           xn->node, xn->name, ofs, val, vmask);
return TRUE;
}

/* Commander ID of a node (XMI ID<5:0>): the node ID in <5:2> (decided by
   Claude, for review: EK-620AA-TM-001 names the field but does not give
   its layout) */

int32 xmi_fcid (XMI_NODE *cmdr)
{
return (cmdr->node & 0xF) << 2;
}

/* Command NO ACK: no node answered the commander's transaction.  After
   the retries the commander logs CNAK with the failing command and its
   own commander ID in XBER, and length and address in XFADR (2-48,
   2-51).  The status stays locked until software clears the error bits:
   while a commander error is logged, a new one only sets its bit.  What
   the commander's CPU does with the error (machine check, MEMERR
   interrupt) is the system's business */

void xmi_cnak (XMI_NODE *cmdr, int32 cmd, int32 len, uint32 pa)
{
sim_debug (XMIDEB_ERR, &xmi_dev, "command NO ACK: command %X, length %d, address %08X\n",
           cmd, len, pa);
xmi_cmdr_err (cmdr, XBER_CNAK, cmd, len, pa);
}

/* A commander's error (an XBER commander error bit, such as XBER_RER for
   a read error response): the failing command and commander ID in XBER
   and the length and address in XFADR, unless an earlier commander error
   has locked them; then the error bit */

void xmi_cmdr_err (XMI_NODE *cmdr, uint32 bit, int32 cmd, int32 len, uint32 pa)
{
if (cmdr == NULL)
    return;
if ((cmdr->xber & XBER_CMDR_ERRS) == 0) {               /* status not locked: */
    cmdr->xber = (cmdr->xber &
        ~((XBER_M_FCID << XBER_V_FCID) | (XBER_M_FCMD << XBER_V_FCMD))) |
        ((xmi_fcid (cmdr) & XBER_M_FCID) << XBER_V_FCID) |
        ((cmd & XBER_M_FCMD) << XBER_V_FCMD);
    cmdr->xfadr = (((uint32) len & 3) << XFADR_V_FLN) | (pa & XFADR_ADDR);
    }
cmdr->xber = cmdr->xber | bit;
}

/* EXAMINE/DEPOSIT XMI <address>: node-space registers, longwords */

t_stat xmi_ex (t_value *vptr, t_addr exta, UNIT *uptr, int32 sw)
{
uint32 val;

if ((vptr == NULL) || (exta & 3))
    return SCPE_ARG;
if (!xmi_rd ((uint32) exta, &val))
    return SCPE_NXM;
*vptr = val;
return SCPE_OK;
}

t_stat xmi_dep (t_value val, t_addr exta, UNIT *uptr, int32 sw)
{
if (exta & 3)
    return SCPE_ARG;
if (!xmi_wr ((uint32) exta, (uint32) val, L_LONG))
    return SCPE_NXM;
return SCPE_OK;
}

/* Reset: nothing of its own; the nodes belong to their devices */

t_stat xmi_reset (DEVICE *dptr)
{
return SCPE_OK;
}

/* SHOW XMI CONFIG (val 0), and a plain SHOW XMI (val 1): there the list
   follows the device name after a heading, and SCP ends the last line */

t_stat xmi_show_config (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 i, n = 0;

build_dib_tab ();                                       /* the table as configured */
                                                        /* now (SET dev BI=b) */
if (val) {
    for (i = XMI_NODE_MIN; i <= XMI_NODE_MAX; i++)
        n = n + (xmi_tab[i] != NULL);
    if (n == 0) {
        fprintf (st, "no XMI nodes");
        return SCPE_OK;
        }
    fprintf (st, "%d node%s:", n, (n == 1)? "": "s");
    }
n = 0;
for (i = XMI_NODE_MIN; i <= XMI_NODE_MAX; i++) {
    XMI_NODE *xn = xmi_tab[i];

    if (xn == NULL)
        continue;
    if (val)                                            /* plain SHOW: line end */
        fprintf (st, "\n");                             /* before each line */
    fprintf (st, "node %X  %-8s XDEV %08X  node space %08X%s",
             i, xn->name, xn->xdev, XMI_NODEADDR (i), val? "": "\n");
    n++;
    }
if (n == 0)
    fprintf (st, "no XMI nodes\n");
return SCPE_OK;
}

t_stat xmi_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "XMI bus (XMI)\n\n");
fprintf (st, "The XMI device is the system bus of the VAX 6000.  It has 14 slots, node\n");
fprintf (st, "IDs 1-E; each node has 512 KB of node space at 2180 0000 + node ID * 8 0000\n");
fprintf (st, "with its XMI registers XDEV (+0), XBER (+4) and, on commanders, XFADR (+8).\n");
fprintf (st, "An access to a node ID without a module, or to a register the node does\n");
fprintf (st, "not have, ends in a command NO ACK: the CPU logs CNAK in its XBER and the\n");
fprintf (st, "failing address in its XFADR.\n\n");
fprintf (st, "SHOW XMI (or SHOW XMI CONFIG) lists the nodes.  EXAMINE XMI and DEPOSIT\n");
fprintf (st, "XMI reach node space by physical address (the CPU's EXAMINE only reaches\n");
fprintf (st, "memory):\n\n");
fprintf (st, "   sim> SHOW XMI\n");
fprintf (st, "   sim> EXAMINE XMI 21880000-21880010\n\n");
fprintf (st, "SET XMI DEBUG=REG traces the XDEV, XBER and XFADR accesses, DEBUG=ERR the\n");
fprintf (st, "command NO ACKs.\n");
return SCPE_OK;
}

const char *xmi_description (DEVICE *dptr)
{
return "XMI bus";
}
