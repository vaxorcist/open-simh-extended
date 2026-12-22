/* vax6000_mem.c: VAX 6000 MS62A and MS65A memory modules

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

   mem          MS62A and MS65A memory modules

   22-Dec-2026  Ulli    MS65A modules on the XMI-2 models (VAX 6500)
   22-Dec-2026  Ulli    Memory also skips the FV64A vector processors' nodes
                        (mem_slots (ncpu, nvec), ka_proc_node)
   22-Dec-2026  Ulli    Memory skips the nodes of CPUs 5 and 6 (VAX 6350/6360,
                        6450/6460): mem_node
   21-Dec-2026  Ulli    Memory nodes in DEC's order A, 9, 8, ... (EK-620AA-MG-001)
   21-Dec-2026  Ulli    First version (docs/VAX6000_plan.md, phase 2)

   The MS62A (DEC: EK-620AA-TM-001, chapter 4; page numbers are that
   manual's) is a 32 MB memory module on the XMI.  Main memory itself is
   the CPU's memory array (SET CPU 32M..256M, one module per 32 MB); this
   file gives each module its XMI node and its registers (table 4-1):

        +00  XDEV    4001
        +04  XBER    the bits a memory implements: NRST, STF, the
                     responder errors (all zero: no errors are modelled)
        +10  SEADR   start address <15:8>, end address <29:21> (2 MB
                     units), interleave (4-24)
        +14  MCTL1   size <28:18> in 256 KB units (32 MB: 128), error and
                     diagnostic bits (4-14)
        +18  MECER   ECC error register (4-21)
        +1C  MECEA   ECC error address (4-20)
        +30  MCTL2   refresh error, arbitration controls (4-18)
        +34  TCY     tester register (4-26)
        +20..+10C    interlock flags 0-15 (4-12; at +20, 24, 28, 2C, 40,
                     44, 48, 4C, 80, 84, 88, 8C, 100, 104, 108, 10C)

   As the console does after a reset (4-5), every module gets its own
   contiguous range without interleave: module 0 from 0, module 1 from
   32 MB and so on.  The address decode itself stays the CPU's: a write of
   SEADR is kept and read back, but does not move memory.  Interlock
   reads are not modelled (no interlock flag is ever set).

   The modules sit at XMI nodes A, 9, 8, 7, 6, 5, B, C in this order, the
   order DEC prescribes (EK-620AA-MG-001, VAX 6200 Options and
   Maintenance, table 4-1).

   Decided by Claude, for review (the manuals leave it to the console):
   - MCTL1 RAM type <17:16> 0 (the MS62A uses 1 Mbit DRAMs; the code for
     them is not given), MEMVAL <14> set (memory has been written).

   The MS65A (EK-660EA-TM-001 chapter 3, the VAX 6000-500 and -600
   memory; XMI-2) is used by the XMI-2 models.  A module holds 64 MB
   (MS65A-CA; the last module of a size that is an odd multiple of 32 MB
   is a 32 MB MS65A-BA), up to eight (512 MB).  XDEV 0084 4001 (revision
   84 in every SHOW CONFIGURATION example; VMB takes a revision with
   <7> set as an MS65A and adds MCTL4 <22:18> to the size).  Registers
   (table 3-1):

        +00  XDEV    0084 4001
        +04  XBER    as the MS62A's
        +14  MCTL1   size <28:18> in 256 KB units, errors, diagnostics
        +18  MECER   ECC error register
        +1C  MECEA   ECC error address
        +30  MCTL2   refresh, arbitration
        +34  TCY     tester register
        +38  BECER   block state ECC error
        +3C  BECEA   block state ECC error address
        +50  STADR   starting address <15:6> (16 MB units)
        +54  ENADR   ending address <15:6> (16 MB units)
        +58  INTLV   segment and interleave
        +5C  MCTL3   EEPROM update, inconsistency errors, trigger
        +60  MCTL4   size extension <22:18>, block state
        +68  BSCTL   block state control
        +6C  BSADR   block state address
        +70  EECTL   EEPROM control
        +74  TMOER   timeout control and status

   No interlock flags (the XMI-2 memory locks by block state).  As for the
   MS62A, every module gets its own contiguous range at reset; STADR,
   ENADR and INTLV keep what is written without moving memory.  The
   modules take XMI nodes 9, 8, 7, ... 1 and then A, B, C, skipping the
   processors' nodes (D and E stay free for the adapters of VAXBI 0 and
   1, as with the MS62A) (EK-650EA-MG-001 5.2: "the first memory module in
   slot 9, ... left to right from slot 9 to slot 1, ... then from slot A
   to slot E").

   Decided by Claude, for review: the register bits are kept as written
   (no error is ever set; the error bits are write 1 to clear); EECTL's
   EEPROM operations (the module's own serial EEPROM) are not modelled
   and complete at once; MCTL1 RAM type 0.
*/

#include "vax_defs.h"
#include "vax_xmi.h"

#define MEMDEB_REG      0x01                            /* debug: register accesses */

#define MS62A_SEADR     0x10
#define MS62A_MCTL1     0x14
#define MS62A_MECER     0x18
#define MS62A_MECEA     0x1C
#define MS62A_MCTL2     0x30
#define MS62A_TCY       0x34

#define SEADR_V_END     21                              /* end address <29:21> */
#define SEADR_V_START   8                               /* start address <15:8>, */
#define SEADR_RW        0x3FE0FFE3                      /* 2 MB units; interleave */
#define MCTL1_V_SIZE    18                              /* size, 256 KB units */
#define MCTL1_MEMVAL    0x00004000                      /* memory valid */
#define MCTL1_RW        0x6000A0FF                      /* <30:29>, <15>, <13>, <7:0> */
#define MCTL1_W1C       0x00001C00                      /* <12:10> */
#define MCTL1_ERRS      0x00001C00
#define MECER_W1C       0xE0000000                      /* RERER, HIERR, CRDER (W1C) */
#define MCTL2_W1C       0x00010000                      /* refresh error */
#define MCTL2_RW        0x0000003F                      /* <5:0> */
#define MS62A_XBER_IMPL (XBER_NRST | XBER_STF | XBER_PE | XBER_WSE | \
                        XBER_RIDNAK | XBER_CC)          /* responder bits */

#define MS65A_XREV      0x0084                          /* MS65A XDEV revision */
#define MS65A_BECER     0x38                            /* MS65A registers */
#define MS65A_BECEA     0x3C
#define MS65A_STADR     0x50
#define MS65A_ENADR     0x54
#define MS65A_INTLV     0x58
#define MS65A_MCTL3     0x5C
#define MS65A_MCTL4     0x60
#define MS65A_BSCTL     0x68
#define MS65A_BSADR     0x6C
#define MS65A_EECTL     0x70
#define MS65A_TMOER     0x74
#define MS65A_V_ADR     6                               /* STADR/ENADR <15:6>: */
#define MS65A_ADR_M     0x0000FFC0                      /* address <33:24> */

typedef struct {
    XMI_NODE    xn;                                     /* its XMI node */
    uint32      seadr;
    uint32      mctl1;
    uint32      mecer;
    uint32      mecea;
    uint32      mctl2;
    uint32      tcy;
    uint32      size;                                   /* bytes */
    uint32      x65[16];                                /* MS65A: +38..+74 */
    } MS62A_CTX;

#define X65(m,o)        ((m)->x65[((o) - MS65A_BECER) >> 2])

static const int32 mem_node_tab[MEM_NUM] = {            /* table 4-1 */
    0xA, 0x9, 0x8, 0x7, 0x6, 0x5, 0xB, 0xC
    };

static const int32 mem_node_tab65[] = {                 /* MS65A (XMI-2); D */
    0x9, 0x8, 0x7, 0x6, 0x5, 0x4, 0x3, 0x2, 0x1,        /* and E stay for */
    0xA, 0xB, 0xC, -1                                   /* VAXBI 0 and 1 */
    };

/* MS62A slots that ncpu CPUs and nvec FV64A vector processors leave free
   (ka_proc_node: CPU c is node c + 1, an FV64A the node after its CPU) */

int32 mem_slots (int32 ncpu, int32 nvec)
{
int32 t, k = 0;

if (SYS_XMI2) {                                         /* MS65A: up to eight */
    for (t = 0; mem_node_tab65[t] >= 0; t++) {          /* in the 13 slots no */
        if (!ka_proc_node (mem_node_tab65[t], ncpu, nvec)) /* processor has */
            k++;
        }
    return (k > MEM_NUM)? MEM_NUM: k;
    }
for (t = 0; t < MEM_NUM; t++) {
    if (!ka_proc_node (mem_node_tab[t], ncpu, nvec))
        k++;
    }
return k;
}

/* XMI node of memory module i: the i-th node of mem_node_tab that no CPU
   or FV64A holds (CPU c is node c + 1).  With five or six CPUs (VAX 6350/6360,
   6450/6460) nodes 5 and 6 are processor slots (EK-624EA-MG-001 3.2, 5.3:
   processors from slot 1 to 6, memory from A down, then B and C), so the
   modules move on to B and C.  -1: no free memory slot. */

static int32 mem_node (int32 i)
{
int32 t, k = 0;

if (SYS_XMI2) {                                         /* MS65A order */
    for (t = 0; mem_node_tab65[t] >= 0; t++) {
        if (ka_proc_node (mem_node_tab65[t], KA_NCPU, sys_nvec))
            continue;
        if (k++ == i)
            return mem_node_tab65[t];
        }
    return -1;
    }
for (t = 0; t < MEM_NUM; t++) {
    if (ka_proc_node (mem_node_tab[t], KA_NCPU, sys_nvec)) /* a CPU's or */
        continue;                                       /* an FV64A's node */
    if (k++ == i)
        return mem_node_tab[t];
    }
return -1;
}

MS62A_CTX ms62a[MEM_NUM];

t_stat mem_reset (DEVICE *dptr);
t_stat mem_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
const char *mem_description (DEVICE *dptr);
static t_bool mem_xmi_rd (XMI_NODE *xn, uint32 ofs, uint32 *val);
static t_bool mem_xmi_wr (XMI_NODE *xn, uint32 ofs, uint32 val, int32 lnt);
static void mem_ctx_init (void);

/* MEM data structures

   mem_dev      MEM device descriptor
   mem_unit     MEM unit
   mem_reg      MEM register list
*/

UNIT mem_unit = { UDATA (NULL, 0, 0) };

REG mem_reg[] = {
    { STRDATAD (XDEV,  ms62a[0].xn.xdev, 16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "device register, per module") },
    { STRDATAD (XBER,  ms62a[0].xn.xber, 16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "bus error register, per module") },
    { STRDATAD (SEADR, ms62a[0].seadr,   16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "starting and ending address, per module") },
    { STRDATAD (MCTL1, ms62a[0].mctl1,   16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "memory control register 1, per module") },
    { STRDATAD (MECER, ms62a[0].mecer,   16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "ECC error register, per module") },
    { STRDATAD (MECEA, ms62a[0].mecea,   16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "ECC error address, per module") },
    { STRDATAD (MCTL2, ms62a[0].mctl2,   16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "memory control register 2, per module") },
    { STRDATAD (TCY,   ms62a[0].tcy,     16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "TCY tester register, per module") },
    { STRDATAD (BECER, ms62a[0].x65[0],  16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "MS65A block state ECC error, per module") },
    { STRDATAD (BECEA, ms62a[0].x65[1],  16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "MS65A block state ECC address, per module") },
    { STRDATAD (STADR, ms62a[0].x65[6],  16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "MS65A starting address, per module") },
    { STRDATAD (ENADR, ms62a[0].x65[7],  16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "MS65A ending address, per module") },
    { STRDATAD (INTLV, ms62a[0].x65[8],  16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "MS65A segment/interleave, per module") },
    { STRDATAD (MCTL3, ms62a[0].x65[9],  16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "MS65A memory control 3, per module") },
    { STRDATAD (MCTL4, ms62a[0].x65[10], 16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "MS65A memory control 4, per module") },
    { STRDATAD (BSCTL, ms62a[0].x65[12], 16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "MS65A block state control, per module") },
    { STRDATAD (BSADR, ms62a[0].x65[13], 16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "MS65A block state address, per module") },
    { STRDATAD (EECTL, ms62a[0].x65[14], 16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "MS65A EEPROM control, per module") },
    { STRDATAD (TMOER, ms62a[0].x65[15], 16, 32, 0, MEM_NUM, sizeof (MS62A_CTX), 0, "MS65A timeout control/status, per module") },
    { NULL }
    };

DEBTAB mem_deb[] = {
    { "REG",   MEMDEB_REG,  "accesses to the memory registers" },
    { NULL, 0 }
    };

DEVICE mem_dev = {
    "MEM", &mem_unit, mem_reg, NULL,
    1, 16, 16, 1, 16, 8,
    NULL, NULL, &mem_reset,
    NULL, NULL, NULL,
    NULL, DEV_DEBUG, 0, mem_deb, NULL, NULL, &mem_help, NULL, NULL,
    &mem_description
    };

/* Number of modules for the memory size (MS62A: 32 MB each; MS65A: 64 MB,
   the last one 32 MB for an odd multiple of 32 MB) */

static int32 mem_count (void)
{
int32 n = (int32) ((MEMSIZE + MEM_MOD_SIZE - 1) / MEM_MOD_SIZE);

return (n > MEM_NUM)? MEM_NUM: n;
}

static uint32 mem_mod_size (int32 i)                    /* module i's size */
{
uint32 start = (uint32) i * MEM_MOD_SIZE;

if (start >= MEMSIZE)
    return 0;
return ((MEMSIZE - start) < MEM_MOD_SIZE)? (uint32) (MEMSIZE - start): MEM_MOD_SIZE;
}

static const char *mem_mod_name (int32 i)
{
if (!SYS_XMI2)
    return "MS62A";
return (mem_mod_size (i) < MS65A_SIZE)? "MS65A-BA": "MS65A-CA";
}

/* Register the modules' XMI nodes (the system's build_dib_tab) */

t_stat mem_build_tab (void)
{
int32 i, n = mem_count ();
t_stat r;

if (mem_dev.flags & DEV_DIS)
    return SCPE_OK;
if (ms62a[0].xn.name == NULL)                           /* before the first reset */
    mem_ctx_init ();
for (i = 0; i < n; i++) {
    if (mem_node (i) < 0)                               /* CPUs in 5 and 6 */
        return sim_messagef (SCPE_IERR, "%dMB needs %d memory modules; with %d CPUs the XMI has slots for %d (%dMB)\n",
                             (int32) (MEMSIZE >> 20), n, KA_NCPU, i, i * (MEM_MOD_SIZE >> 20));
    if ((r = xmi_add_node (&ms62a[i].xn, mem_node (i))) != SCPE_OK)
        return r;
    }
return SCPE_OK;
}

static t_bool mem_xmi_rd (XMI_NODE *xn, uint32 ofs, uint32 *val)
{
MS62A_CTX *m = (MS62A_CTX *) xn->ctx;

switch (ofs) {

    case MS62A_MCTL1:
        *val = m->mctl1 |                               /* ERRSUM <31>: the errors */
            (((m->mctl1 & MCTL1_ERRS) || (m->mctl2 & MCTL2_W1C) || /* of MCTL1, */
              (m->mecer & MECER_W1C))? 0x80000000: 0);  /* MCTL2, MECER (4-14) */
        break;

    case MS62A_MECER:
        *val = m->mecer;
        break;

    case MS62A_MECEA:
        *val = m->mecea;
        break;

    case MS62A_MCTL2:
        *val = m->mctl2;
        break;

    case MS62A_TCY:
        *val = m->tcy;
        break;

    default:
        if (SYS_XMI2) {                                 /* MS65A: +38..+74 */
            if ((ofs < MS65A_BECER) || (ofs > MS65A_TMOER) ||
                ((ofs > MS65A_BECEA) && (ofs < MS65A_STADR)) ||
                (ofs == 0x64))
                return FALSE;
            *val = X65 (m, ofs);
            break;
            }
        switch (ofs) {
        case MS62A_SEADR:
            *val = m->seadr;
            break;
        case 0x20: case 0x24: case 0x28: case 0x2C:     /* interlock flags */
        case 0x40: case 0x44: case 0x48: case 0x4C:
        case 0x80: case 0x84: case 0x88: case 0x8C:
        case 0x100: case 0x104: case 0x108: case 0x10C:
            *val = 0;                                   /* never set */
            break;
        default:
            return FALSE;
            }
        }
sim_debug (MEMDEB_REG, &mem_dev, "node %X +%02X -> %08X\n", xn->node, ofs, *val);
return TRUE;
}

/* The MS62A's CSRs take only full longword writes (4-6) */

static t_bool mem_xmi_wr (XMI_NODE *xn, uint32 ofs, uint32 val, int32 lnt)
{
MS62A_CTX *m = (MS62A_CTX *) xn->ctx;

sim_debug (MEMDEB_REG, &mem_dev, "node %X +%02X <- %08X\n", xn->node, ofs, val);
switch (ofs) {

    case MS62A_MCTL1:
        m->mctl1 = ((m->mctl1 & ~(val & MCTL1_W1C)) & ~MCTL1_RW) | (val & MCTL1_RW);
        break;

    case MS62A_MECER:
        m->mecer = m->mecer & ~(val & MECER_W1C);
        break;

    case MS62A_MECEA:                                   /* read only */
        break;

    case MS62A_MCTL2:
        m->mctl2 = ((m->mctl2 & ~(val & MCTL2_W1C)) & ~MCTL2_RW) | (val & MCTL2_RW);
        break;

    case MS62A_TCY:
        m->tcy = val;
        break;

    default:
        if (SYS_XMI2) {                                 /* MS65A: +38..+74 */
            if ((ofs < MS65A_BECER) || (ofs > MS65A_TMOER) ||
                ((ofs > MS65A_BECEA) && (ofs < MS65A_STADR)) ||
                (ofs == 0x64))
                return FALSE;
            switch (ofs) {
            case MS65A_BECER:                           /* error bits: W1C */
                X65 (m, ofs) = X65 (m, ofs) & ~val;
                break;
            case MS65A_BECEA:                           /* read only */
                break;
            case MS65A_EECTL:                           /* an EEPROM operation */
                X65 (m, ofs) = val & 0x7FFFFFFF;        /* is done at once */
                break;                                  /* (<31>: initiate) */
            default:                                    /* kept */
                X65 (m, ofs) = val;
                break;
                }
            break;
            }
        switch (ofs) {
        case MS62A_SEADR:                               /* kept, not decoded */
            m->seadr = val & SEADR_RW;
            break;
        case 0x20: case 0x24: case 0x28: case 0x2C:     /* interlock flags (W1C) */
        case 0x40: case 0x44: case 0x48: case 0x4C:
        case 0x80: case 0x84: case 0x88: case 0x8C:
        case 0x100: case 0x104: case 0x108: case 0x10C:
            break;
        default:
            return FALSE;
            }
        }
return TRUE;
}

/* Reset: the console's memory set-up after a reset (see above) */

static void mem_ctx_init (void)
{
int32 i;

for (i = 0; i < MEM_NUM; i++) {
    MS62A_CTX *m = &ms62a[i];

    m->xn.name = mem_mod_name (i);
    m->xn.dev = &mem_dev;
    m->xn.xber_impl = MS62A_XBER_IMPL;
    m->xn.cmdr = FALSE;
    m->xn.rd = &mem_xmi_rd;
    m->xn.wr = &mem_xmi_wr;
    m->xn.ctl = NULL;
    m->xn.nses = NULL;
    m->xn.ctx = m;
    }
}

t_stat mem_reset (DEVICE *dptr)
{
int32 i;

mem_ctx_init ();
for (i = 0; i < MEM_NUM; i++) {
    MS62A_CTX *m = &ms62a[i];
    uint32 start = (uint32) i * MEM_MOD_SIZE;
    uint32 size = mem_mod_size (i);
    uint32 end = start + size;
    int32 k;

    m->size = size;
    m->xn.xber = 0;
    m->mctl1 = ((size >> 18) << MCTL1_V_SIZE) | MCTL1_MEMVAL;
    m->mecer = 0;
    m->mecea = 0;
    m->mctl2 = 0;
    m->tcy = 0;
    for (k = 0; k < 16; k++)
        m->x65[k] = 0;
    if (SYS_XMI2) {                                     /* MS65A */
        m->xn.xdev = (MS65A_XREV << 16) | XDEV_MS62A;   /* 0084 4001 */
        m->seadr = 0;
        X65 (m, MS65A_STADR) = ((start >> 24) << MS65A_V_ADR) & MS65A_ADR_M;
        X65 (m, MS65A_ENADR) = ((end >> 24) << MS65A_V_ADR) & MS65A_ADR_M;
        }
    else {
        m->xn.xdev = XDEV_MS62A;
        m->seadr = ((end >> 21) << SEADR_V_END) | ((start >> 21) << SEADR_V_START);
        }
    }
return SCPE_OK;
}

/* SHOW CPU MEMORY */

t_stat cpu_show_memory (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 i, n = mem_count ();

for (i = 0; i < n; i++)
    fprintf (st, "%-8s at XMI node %X: %3dMB from %08X\n", mem_mod_name (i),
             mem_node (i), mem_mod_size (i) >> 20, i * MEM_MOD_SIZE);
fprintf (st, "Total memory: %dMB\n", (int32) (MEMSIZE >> 20));
return SCPE_OK;
}

t_stat mem_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "MS62A memory modules (MEM)\n\n");
fprintf (st, "Each 32MB of memory (SET CPU 32M to 256M) is one MS62A module with its\n");
fprintf (st, "own XMI node: the first at node A, then 9, 8, 7, 6, 5, B, C.  The modules\n");
fprintf (st, "answer their XMI registers (XDEV 4001, XBER, SEADR, MCTL1, MECER, MECEA,\n");
fprintf (st, "MCTL2, TCY, interlock flags); module n has memory from n * 32MB.  A node\n");
fprintf (st, "that a CPU holds (5 and 6 with five or six CPUs) is skipped, so a model\n");
fprintf (st, "with six CPUs holds up to six modules (192MB).\n\n");
fprintf (st, "The VAX 6500 has MS65A modules (XMI-2): 64MB each (MS65A-CA; a 32MB\n");
fprintf (st, "MS65A-BA for the last 32MB of an odd multiple of 32MB), up to eight\n");
fprintf (st, "(512MB), at XMI nodes 9, 8, ... 1, then A, B, C, skipping the processors'\n");
fprintf (st, "nodes (six CPUs: up to 384MB).  XDEV 0084 4001; registers MCTL1-4, MECER, MECEA,\n");
fprintf (st, "BECER, BECEA, STADR, ENADR, INTLV, BSCTL, BSADR, EECTL, TMOER.\n\n");
fprintf (st, "   sim> SET CPU 128M\n");
fprintf (st, "   sim> SHOW CPU MEMORY\n");
fprintf (st, "   sim> SHOW XMI CONFIG\n\n");
fprint_reg_help (st, dptr);
return SCPE_OK;
}

const char *mem_description (DEVICE *dptr)
{
return "MS62A and MS65A memory modules";
}
