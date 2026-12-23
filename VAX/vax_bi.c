/* vax_bi.c: VAXBI bus, shared by the VAX 8200 and the VAX 8800 family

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

   23-Dec-2026  Ulli    bi_host.bi_there: the model may say which VAXBIs are
                        there (VAX 6000: VAXBI 0's adapter only with a
                        VAXBI device on it, none after SET XBI DISABLED)
   22-Dec-2026  Ulli    Device type 210F (DWMBB/B) in SHOW BI NODES
   22-Dec-2026  Ulli    VAX 6000: bi_host.bi_text for the SHOW BI NODES
                        heading of each VAXBI (the DWMBA's XMI node); the
                        DWMBA/B's device type 2107 in SHOW BI NODES
   18-Dec-2026  Ulli    VAX 8820-8840: six VAXBIs; bi_host.bi_count (the
                        model's VAXBIs: SET dev BI=b limited, a device on
                        a VAXBI the model lacks breaks the rules);
                        BI_REQ_SET/CLR/TST for the interrupt requests
   18-Dec-2026  Ulli    Several VAXBIs (VAX 8800 family: four): a BI device's
                        DIB base address is its nexus, BI * 16 + node;
                        SET dev BI=b; the configuration rules per VAXBI;
                        SHOW BI NODES per VAXBI; line end after its last
                        line (known issue 210)
   17-Dec-2026  Ulli    Moved here from vax820_bi.c (docs/VAX8800_plan.md,
                        decision D-6): the VAXBI node dispatch (register
                        read/write, the device's own vector at IDENT), the
                        VAXBI configuration helpers (SET dev NODE=n, the
                        configuration rules, SHOW BI NODES) and the BIIC
                        byte/word write helper, so that the VAX 8800
                        family's NBIB can serve the same BI devices as
                        the KA820.

   The model supplies bi_host (vax_bi.h): its BI memory boards (the
   VAX 8200's MS820 boards, the units of MCTL; none on the VAX 8800) and
   its notes for SHOW BI NODES.  The node space of a VAXBI starts at
   REGBASE (2000 0000) on both machines; a device's DIB base address
   holds its node.
*/

#include "vax_defs.h"
#include "sim_sound.h"
#include "vax_bi.h"

static t_stat (*nexusR[NEXUS_NUM])(int32 *dat, int32 ad, int32 md);
static t_stat (*nexusW[NEXUS_NUM])(int32 dat, int32 ad, int32 md);
static int32 (*nexusA[NEXUS_NUM])(void);                /* BI node supplies its vector */
int32 bi_ident_node = 0;                                /* the IDENT being answered: */
int32 bi_ident_level = 0;                               /* node, level 4-7 */

/* Register access to a node: SCPE_NXM if no enabled device has the node
   or the device does not answer the address */

t_stat bi_nexus_rd (int32 nexus, int32 *val, int32 pa, int32 lnt)
{
if ((nexus < 0) || (nexus >= NEXUS_NUM) || (nexusR[nexus] == NULL))
    return SCPE_NXM;
return nexusR[nexus] (val, pa, lnt);
}

t_stat bi_nexus_wr (int32 nexus, int32 val, int32 pa, int32 lnt)
{
if ((nexus < 0) || (nexus >= NEXUS_NUM) || (nexusW[nexus] == NULL))
    return SCPE_NXM;
return nexusW[nexus] (val, pa, lnt);
}

/* IDENT: does the node supply its own vector?  bi_nexus_ack answers the
   IDENT at level (4-7) with the device's vector (0: passive release) */

t_bool bi_nexus_has_ack (int32 nexus)
{
return ((nexus >= 0) && (nexus < NEXUS_NUM) && (nexusA[nexus] != NULL));
}

int32 bi_nexus_ack (int32 nexus, int32 level)
{
if (!bi_nexus_has_ack (nexus))
    return 0;
bi_ident_node = nexus;
bi_ident_level = level;
return nexusA[nexus] ();
}

/* Show nexus */

t_stat show_nexus (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
fprintf (st, "nexus=%d", val);
return SCPE_OK;
}

/* Init nexus tables */

void init_nexus_tab (void)
{
uint32 i;

for (i = 0; i < NEXUS_NUM; i++) {
    nexusR[i] = NULL;
    nexusW[i] = NULL;
    nexusA[i] = NULL;
    }
return;
}

/* Build nexus tables

   Inputs:
        dptr    =       pointer to device
        dibp    =       pointer to DIB
   Outputs:
        status
*/

t_stat build_nexus_tab (DEVICE *dptr, DIB *dibp)
{
uint32 idx;

if ((dptr == NULL) || (dibp == NULL))
    return SCPE_IERR;
idx = dibp->ba;
if (idx >= NEXUS_NUM)
    return SCPE_IERR;
if ((nexusR[idx] && dibp->rd &&                         /* conflict? */
    (nexusR[idx] != dibp->rd)) ||
    (nexusW[idx] && dibp->wr &&
    (nexusW[idx] != dibp->wr))) {
    sim_printf ("Nexus %s conflict at %d\n", sim_dname (dptr), dibp->ba);
    return SCPE_STOP;
    }
if (dibp->rd)                                           /* set rd dispatch */
    nexusR[idx] = dibp->rd;
if (dibp->wr)                                           /* set wr dispatch */
    nexusW[idx] = dibp->wr;
if (dibp->ack[0])                                       /* device vector */
    nexusA[idx] = dibp->ack[0];
return SCPE_OK;
}

/* VAXBI configuration

   Every BI device keeps its node in its DIB's base address (SET dev
   NODE=n); the memory boards are the units of the MCTL device, with their
   own nodes (vax820_mem.c; bi_host.mem_dev).  The helpers below are
   shared by all of them.

   bi_node_owner        the enabled device (or present memory board, unit
                        returned) on a node; skip/skip_unit: the one being
                        changed */

DEVICE *bi_node_owner (int32 node, DEVICE *skip, int32 skip_unit, int32 *unit)
{
int32 i, n, bn;
DEVICE *dptr;
DIB *dibp;

if (unit)
    *unit = -1;
for (i = 0; (dptr = sim_devices[i]) != NULL; i++) {
    if (dptr == bi_host.mem_dev) {                      /* memory boards */
        for (n = 0; n < bi_host.mem_boards; n++) {
            if ((dptr == skip) && (n == skip_unit))
                continue;
            if (bi_host.mem_board_node (n, &bn) && (bn == node)) {
                if (unit)
                    *unit = n;
                return dptr;
                }
            }
        continue;
        }
    dibp = (DIB *) dptr->ctxt;
    if ((dptr == skip) || !(dptr->flags & DEV_NEXUS) ||
        (dptr->flags & DEV_DIS) || (dibp == NULL))
        continue;
    if ((int32) (dibp->ba & BI_NEXUS_MASK) == node)
        return dptr;
    }
if ((bi_host.host_node != NULL) &&                      /* the model's own node */
    ((dptr = bi_host.host_node (node)) != NULL) && (dptr != skip))
    return dptr;                                        /* (NBIB of VAXBI 1-3) */
return NULL;
}

/* bi_present: a VAXBI is there if it is VAXBI 0 or an enabled device sits
   on it (VAX 8800 family: VAXBI 1-3 come with the devices put on them,
   SET dev BI=b); a model with bi_host.bi_there decides that itself (VAX
   6000: no VAXBI 0 either without a device on it) */

static int32 bi_count (void)                            /* VAXBIs of the model now */
{
return (bi_host.bi_count != NULL) ? bi_host.bi_count () : BI_NUM;
}

t_bool bi_present (int32 bi)
{
int32 i;
DEVICE *dptr;
DIB *dibp;

if (bi >= bi_count ())                                  /* not on this model */
    return FALSE;
if (bi_host.bi_there != NULL)                           /* the model's rule */
    return bi_host.bi_there (bi);
if (bi == 0)
    return TRUE;
for (i = 0; (dptr = sim_devices[i]) != NULL; i++) {
    dibp = (DIB *) dptr->ctxt;
    if ((dptr == bi_host.mem_dev) || !(dptr->flags & DEV_NEXUS) ||
        (dptr->flags & DEV_DIS) || (dibp == NULL))
        continue;
    if (BI_NEXUS_BI ((int32) (dibp->ba & BI_NEXUS_MASK)) == bi)
        return TRUE;
    }
return FALSE;
}

/* bi_fprint_node: "node=n", or with several VAXBIs "BI=b, node=n" */

void bi_fprint_node (FILE *st, int32 nexus)
{
if (BI_NUM > 1)
    fprintf (st, "BI=%d, node=%d", BI_NEXUS_BI (nexus), BI_NEXUS_NODE (nexus));
else
    fprintf (st, "node=%d", nexus);
}

/* SET dev BI=b: the device's own NODE routine (its NODE entry in the MTAB)
   is called with its present node; bi_get_node then puts the node on VAXBI
   b (bi_target) */

static int32 bi_target = -1;                            /* SET dev BI=b running */

t_stat bi_set_bi (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
DEVICE *dptr = find_dev_from_unit (uptr);
DIB *dibp;
MTAB *mptr;
char nbuf[8];
int32 b;
t_stat r;

if ((dptr == NULL) || ((dibp = (DIB *) dptr->ctxt) == NULL))
    return SCPE_IERR;
if (!(dptr->flags & DEV_NEXUS))                         /* (an RQ sharing the */
    return sim_messagef (SCPE_NOFNC, "%s is not a VAXBI device\n", dptr->name);  /* KDB's table) */
if ((cptr == NULL) || (*cptr == 0))
    return sim_messagef (SCPE_ARG, "%s: BI=b expected (VAXBI 0-%d)\n", dptr->name, BI_NUM - 1);
b = (int32) get_uint (cptr, 10, bi_count () - 1, &r);
if (r != SCPE_OK)
    return sim_messagef (SCPE_ARG, "%s: the VAXBI number is 0 to %d on this model\n", dptr->name, bi_count () - 1);
for (mptr = dptr->modifiers; (mptr != NULL) && (mptr->mask != 0); mptr++) {
    if ((mptr->mstring != NULL) && (strncmp (mptr->mstring, "NODE", 4) == 0) &&
        (mptr->valid != NULL))
        break;
    }
if ((mptr == NULL) || (mptr->mask == 0))
    return SCPE_IERR;
snprintf (nbuf, sizeof (nbuf), "%d", BI_NEXUS_NODE ((int32) (dibp->ba & BI_NEXUS_MASK)));
bi_target = b;
r = mptr->valid (uptr, mptr->match, nbuf, mptr->desc);
bi_target = -1;
return r;
}

t_stat bi_show_bi (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
DEVICE *dptr = find_dev_from_unit (uptr);
DIB *dibp;

if ((dptr == NULL) || ((dibp = (DIB *) dptr->ctxt) == NULL))
    return SCPE_IERR;
if (!(dptr->flags & DEV_NEXUS))
    return sim_messagef (SCPE_NOFNC, "%s is not a VAXBI device\n", dptr->name);
fprintf (st, "BI=%d\n", BI_NEXUS_BI ((int32) (dibp->ba & BI_NEXUS_MASK))); /* (named only: NMO) */
return SCPE_OK;
}

/* bi_get_node: SET dev NODE=n (decimal 0-15, or a hex digit A-F as in
   DEC's documents); refused when an enabled device or a present memory
   board has the node.  The node stays on the device's VAXBI (SET dev BI=b:
   on VAXBI b); *node is the nexus, BI * 16 + node */

t_stat bi_get_node (CONST char *cptr, DEVICE *dptr, int32 unit, int32 *node)
{
char who[16];
int32 n, ou;
DEVICE *owner;
t_stat r;

if (unit >= 0)
    snprintf (who, sizeof (who), "%s%d", dptr->name, unit);
else
    snprintf (who, sizeof (who), "%s", dptr->name);
if ((cptr == NULL) || (*cptr == 0))
    return sim_messagef (SCPE_ARG, "%s: NODE=n expected (VAXBI node 0-15)\n", who);
if ((cptr[1] == 0) && isxdigit ((unsigned char) cptr[0]) && isalpha ((unsigned char) cptr[0]))
    n = 10 + (toupper ((unsigned char) cptr[0]) - 'A');
else {
    n = (int32) get_uint (cptr, 10, 15, &r);
    if (r != SCPE_OK)
        return sim_messagef (SCPE_ARG, "%s: the VAXBI node is 0 to 15 (or A to F)\n", who);
    }
if (bi_target >= 0)                                     /* SET dev BI=b */
    n = (bi_target << 4) | n;
else if ((unit < 0) && (dptr->ctxt != NULL))            /* stays on its VAXBI */
    n = (int32) (((DIB *) dptr->ctxt)->ba & BI_NEXUS_MASK & ~0xF) | n;
owner = bi_node_owner (n, dptr, unit, &ou);
if (owner != NULL) {
    if (BI_NUM > 1) {
        if (ou >= 0)
            return sim_messagef (SCPE_ARG, "%s: node %d of VAXBI %d is in use by %s%d\n",
                                 who, BI_NEXUS_NODE (n), BI_NEXUS_BI (n), owner->name, ou);
        return sim_messagef (SCPE_ARG, "%s: node %d of VAXBI %d is in use by %s\n",
                             who, BI_NEXUS_NODE (n), BI_NEXUS_BI (n), owner->name);
        }
    if (ou >= 0)
        return sim_messagef (SCPE_ARG, "%s: VAXBI node %d is in use by %s%d\n",
                             who, n, owner->name, ou);
    return sim_messagef (SCPE_ARG, "%s: VAXBI node %d is in use by %s\n", who, n, owner->name);
    }
*node = n;
return SCPE_OK;
}

/* A node's BI device type (DTYPE <15:0>), read from the device itself;
   -1 if it has no register access */

static int32 bi_dtype (DEVICE *dptr, int32 node)
{
DIB *dibp = (DIB *) dptr->ctxt;
int32 val = 0;

if ((bi_host.mem_dev != NULL) && (dptr == bi_host.mem_dev))
    return DTYPE_MS820;
if ((dibp == NULL) || (dibp->rd == NULL))
    return -1;
if (dibp->rd (&val, NEXUS_NODEADDR (node) + (BI_DTYPE << 2), L_LONG) != SCPE_OK)
    return -1;
return val & 0xFFFF;
}

#define BI_IS_KLESIB(t) ((t) == 0x0103)                 /* KLESI-B */
#define BI_IS_DEBNA(t)  (((t) & 0x3FFF) == 0x010F)      /* DEBNT 010F, DEBNA 410F */
#define BI_IS_STOR(t)   (((t) == 0x010E) || ((t) == 0x0108) || ((t) == 0x010B))
                                                        /* KDB50, CIBCA, CIBCI */
typedef struct {
    int32       n_klesi, n_debna, n_stor;
    int32       klesi_max, debna_min;                   /* nodes */
    DEVICE      *klesi_dev, *debna_dev;
    } BI_CENSUS;

/* The enabled BI devices of VAXBI bi by kind; chg (if not NULL) counts at
   chg_node (a nexus) */

static void bi_census (int32 bi, DEVICE *chg, int32 chg_node, BI_CENSUS *c)
{
int32 i, t, node;
DEVICE *dptr;
DIB *dibp;

memset (c, 0, sizeof (*c));
c->klesi_max = -1;
c->debna_min = NEXUS_NUM;
for (i = 0; (dptr = sim_devices[i]) != NULL; i++) {
    dibp = (DIB *) dptr->ctxt;
    if ((dptr == bi_host.mem_dev) || !(dptr->flags & DEV_NEXUS) ||
        ((dptr->flags & DEV_DIS) && (dptr != chg)) ||   /* (the one being */
        (dibp == NULL))                                 /* changed counts) */
        continue;
    t = bi_dtype (dptr, (int32) (dibp->ba & BI_NEXUS_MASK));
    node = (dptr == chg) ? chg_node : (int32) (dibp->ba & BI_NEXUS_MASK);
    if (BI_NEXUS_BI (node) != bi)                       /* another VAXBI */
        continue;
    node = BI_NEXUS_NODE (node);
    if (BI_IS_KLESIB (t)) {
        c->n_klesi++;
        if (node > c->klesi_max) {
            c->klesi_max = node;
            c->klesi_dev = dptr;
            }
        }
    if (BI_IS_DEBNA (t)) {
        c->n_debna++;
        if (node < c->debna_min) {
            c->debna_min = node;
            c->debna_dev = dptr;
            }
        }
    if (BI_IS_STOR (t))
        c->n_stor++;
    }
}

/* Limits of the 24-slot VAXBI configuration (DEC field service rules):
   at most 3 KLESI-B, 2 DEBNT/DEBNA, 4 storage options; 16 nodes */

static const char *bi_name (int32 bi)                  /* "the VAXBI" / "VAXBI b" */
{
static char buf[16];

if (BI_NUM == 1)
    return "the VAXBI";
snprintf (buf, sizeof (buf), "VAXBI %d", bi);
return buf;
}

t_stat bi_count_rules (const char *prefix)
{
BI_CENSUS c;
int32 bi, i;
DEVICE *dptr;
DIB *dibp;

for (i = 0; (dptr = sim_devices[i]) != NULL; i++) {     /* on a VAXBI the model */
    dibp = (DIB *) dptr->ctxt;                          /* has (SET CPU MODEL= */
    if ((dptr == bi_host.mem_dev) || !(dptr->flags & DEV_NEXUS) || /* after SET dev BI=) */
        (dptr->flags & DEV_DIS) || (dibp == NULL))
        continue;
    if (BI_NEXUS_BI ((int32) (dibp->ba & BI_NEXUS_MASK)) >= bi_count ())
        return sim_messagef (SCPE_ARG, "%s%s is on VAXBI %d, which this model does not have (0-%d)\n",
                             prefix, dptr->name, BI_NEXUS_BI ((int32) (dibp->ba & BI_NEXUS_MASK)),
                             bi_count () - 1);
    }
for (bi = 0; bi < BI_NUM; bi++) {                       /* each VAXBI */
    bi_census (bi, NULL, 0, &c);
    if (c.n_klesi > 3)
        return sim_messagef (SCPE_ARG, "%sat most 3 KLESI-B on %s (%d enabled)\n",
                             prefix, bi_name (bi), c.n_klesi);
    if (c.n_debna > 2)
        return sim_messagef (SCPE_ARG, "%sat most 2 DEBNT/DEBNA on %s (%d enabled)\n",
                             prefix, bi_name (bi), c.n_debna);
    if (c.n_stor > 4)
        return sim_messagef (SCPE_ARG, "%sat most 4 storage options (KDB50, CIBCA, CIBCI) on %s (%d enabled)\n",
                             prefix, bi_name (bi), c.n_stor);
    }
return SCPE_OK;
}

/* Realism mode: every DEBNT/DEBNA on a higher node than any KLESI-B */

t_stat bi_realism_rules (DEVICE *chg, int32 chg_node, const char *prefix)
{
BI_CENSUS c;
int32 bi;

for (bi = 0; bi < BI_NUM; bi++) {                       /* each VAXBI */
    bi_census (bi, chg, chg_node, &c);
    if ((c.n_klesi > 0) && (c.n_debna > 0) && (c.debna_min <= c.klesi_max))
        return sim_messagef (SCPE_ARG, "%sthe DEBNA %s (node %d) needs a higher VAXBI node than the "
                             "KLESI-B %s (node %d) on %s (realism mode)\n", prefix, c.debna_dev->name,
                             c.debna_min, c.klesi_dev->name, c.klesi_max, bi_name (bi));
    }
return SCPE_OK;
}

/* SET dev NODE=n of a BI device: the realism rule with the new node */

t_stat bi_set_node_rules (DEVICE *dptr, int32 node)
{
char prefix[32];

if (!sim_sound_enabled ())
    return SCPE_OK;
snprintf (prefix, sizeof (prefix), "%s: ", dptr->name);
return bi_realism_rules (dptr, node, prefix);
}

/* SET REALISM ENABLED: refused while the realism rule is broken (no
   changes, so the dry run and the real run are the same) */

t_stat bi_rlz_enable_check (t_bool apply)
{
return bi_realism_rules (NULL, 0, "SET REALISM ENABLED: ");
}

/* SHOW BI: the VAXBI nodes */

static const char *bi_type_name (int32 t, DEVICE *dptr)
{
switch (t) {
    case 0x0001: return "MS820 memory";
    case 0x0102: return "DWBUA Unibus adapter";
    case 0x0103: return "KLESI-B tape adapter";
    case 0x0105: return "KA820 processor";
    case 0x0106: return "NBIB (NMI-VAXBI adapter)";
    case 0x0108: return "CIBCA CI adapter";
    case 0x0109: return "DMB32 communications interface";
    case 0x010B: return "CIBCI CI adapter";
    case 0x010E: return "KDB50 disk controller";
    case 0x010F: return "DEBNT Ethernet adapter";
    case 0x2107: return "DWMBA/B (XMI-VAXBI adapter)";
    case 0x210F: return "DWMBB/B (XMI-VAXBI adapter)";
    case 0x410F: return "DEBNA Ethernet adapter";
    default:
        break;
    }
return (dptr->description != NULL) ? dptr->description (dptr) : "";
}

t_stat bi_show_nodes (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 node, i, n, cnt, used = 0, t, bn, bi;
DEVICE *dptr, *owner;
DIB *dibp;
char buf[96], extra[96];
t_stat r;

for (node = 0; node < NEXUS_NUM; node++) {
    bi = BI_NEXUS_BI (node);
    if ((bi >= bi_count ()) || !bi_present (bi))       /* VAXBI not there */
        continue;
    if (BI_NEXUS_NODE (node) == 0) {                    /* a VAXBI's first node */
        if ((BI_NUM > 1) && (bi_host.bi_text != NULL)) {    /* the model's heading */
            bi_host.bi_text (bi, extra, sizeof (extra));
            fprintf (st, "VAXBI %d (%s) nodes:\n", bi, extra);
            }
        else if (BI_NUM > 1)
            fprintf (st, "VAXBI %d (NBI %d, BI %d) nodes:\n", bi, bi >> 1, bi & 1);
        else
            fprintf (st, "VAXBI nodes:\n");
        }
    owner = bi_node_owner (node, NULL, -1, &n);
    if (owner == NULL) {
        fprintf (st, "  %2d (%X)  -\n", BI_NEXUS_NODE (node), BI_NEXUS_NODE (node));
        continue;
        }
    used++;
    t = bi_dtype (owner, node);
    extra[0] = 0;
    if (owner == bi_host.mem_dev) {
        bi_host.mem_board_text (n, extra, sizeof (extra));
        snprintf (buf, sizeof (buf), "%s%d", owner->name, n);
        }
    else {
        snprintf (buf, sizeof (buf), "%s", owner->name);
        if (bi_host.node_text != NULL)                  /* the model's notes */
            bi_host.node_text (node, t, extra, sizeof (extra));
        }
    cnt = 0;                                            /* conflicts */
    for (i = 0; (dptr = sim_devices[i]) != NULL; i++) {
        dibp = (DIB *) dptr->ctxt;
        if (dptr == bi_host.mem_dev) {
            for (bn = 0; bn < bi_host.mem_boards; bn++) {
                int32 nn;
                if (bi_host.mem_board_node (bn, &nn) && (nn == node))
                    cnt++;
                }
            continue;
            }
        if ((dptr->flags & DEV_NEXUS) && !(dptr->flags & DEV_DIS) &&
            (dibp != NULL) && ((int32) (dibp->ba & BI_NEXUS_MASK) == node))
            cnt++;
        }
    fprintf (st, "  %2d (%X)  %-7s ", BI_NEXUS_NODE (node), BI_NEXUS_NODE (node), buf);
    if (t >= 0)
        fprintf (st, "%04X  ", t);
    else
        fprintf (st, "      ");
    fprintf (st, "%s%s%s%s\n", bi_type_name (t, owner), extra[0] ? ", " : "", extra,
             (cnt > 1) ? "  ** CONFLICT: more than one device on this node **" : "");
    }
for (bi = n = 0; bi < BI_NUM; bi++)                    /* VAXBIs there */
    n = n + (bi_present (bi) ? 1 : 0);
fprintf (st, "  %d of %d nodes in use\n", used, 16 * n);
buf[0] = 0;                                             /* disabled BI devices */
for (i = 0; (dptr = sim_devices[i]) != NULL; i++) {
    dibp = (DIB *) dptr->ctxt;
    if ((dptr == bi_host.mem_dev) || !(dptr->flags & DEV_NEXUS) ||
        !(dptr->flags & DEV_DIS) || (dibp == NULL))
        continue;
    if (BI_NUM > 1)
        snprintf (extra, sizeof (extra), "%s%s (BI %d, node %d)", buf[0] ? ", " : "", dptr->name,
                  BI_NEXUS_BI ((int32) (dibp->ba & BI_NEXUS_MASK)), BI_NEXUS_NODE ((int32) dibp->ba));
    else
        snprintf (extra, sizeof (extra), "%s%s (node %d)", buf[0] ? ", " : "",
                  dptr->name, (int32) (dibp->ba & 0xF));
    if ((strlen (buf) + strlen (extra)) < sizeof (buf))
        strcat (buf, extra);
    }
if (buf[0])
    fprintf (st, "  disabled: %s\n", buf);
r = bi_count_rules ("  rule broken: ");
if ((r == SCPE_OK) && sim_sound_enabled ())
    r = bi_realism_rules (NULL, 0, "  realism rule broken: ");
if (r == SCPE_OK)
    fprintf (st, "  configuration rules: met%s\n", sim_sound_enabled () ? " (realism mode)" : "");
return SCPE_OK;
}

/* Byte and word writes to a BIIC register (VAXBI nodespace): the longword
   to store, from the register's old contents, the written data (right
   justified) and its length; the register's write-1-to-clear bits outside
   the written bytes are not touched (written as 0) */

int32 bi_merge_write (int32 old, int32 val, int32 pa, int32 lnt, uint32 w1c)
{
uint32 mask;

if (lnt == L_BYTE) {
    mask = 0xFFu << ((pa & 3) << 3);
    val = (val & 0xFF) << ((pa & 3) << 3);
    }
else if (lnt == L_WORD) {
    mask = (pa & 2) ? 0xFFFF0000u: 0x0000FFFFu;
    val = (val & 0xFFFF) << ((pa & 2) ? 16: 0);
    }
else return val;
return (int32) ((((uint32) old & ~w1c) & ~mask) | ((uint32) val & mask));
}

