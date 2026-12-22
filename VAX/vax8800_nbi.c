/* vax8800_nbi.c: VAX 8800 family NMI to VAXBI adapter (NBIA/NBIB)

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

   nbi          NBI 0 and NBI 1: the NBIAs on the NMI and the NBIBs of
                VAXBI 0-3

   22-Dec-2026  Ulli    Register NREQ over the right elements (known issue
                        228: it read and restored past nexus_req)
   22-Dec-2026  Ulli    bi_host: the new bi_text entry (NULL, vax_bi.c's
                        NBI heading)
   18-Dec-2026  Ulli    VAX 8820-8840 (phase 8): a third NBI (PBIA 2,
                        VAXBI 4 and 5), NICTRL<2>; nexus_req one word
                        per NBI
   18-Dec-2026  Ulli    Second VAXBI and second NBI (phase 7): up to two
                        NBIs with two VAXBIs each; a VAXBI is there when a
                        device is put on it (SET dev BI=b)
   17-Dec-2026  Ulli    First version (docs/VAX8800_plan.md phase 4): one
                        NBI with one VAXBI

   The NBI connects the NMI to up to two VAXBIs: the NBIA module sits on
   the NMI, an NBIB module in slot 1 of each VAXBI is that bus's node 0
   ("address 0 is reserved for the NBI", Vol. 1 I-1).  VAX 8800 System
   Technical Description, Vol. 3 section X (NBI):

   NBIA registers (2x08 0000, x = 0 for NBI 0, 4 for NBI 1)
        +00     CSR0    <31:27> faults (RO), <26:24> timeout (W1C, any
                        written bit clears all), <21> NBI interrupt enable
                        (NIE: the NBIA may request CPU interrupts), <19:16>
                        diagnostic controls, <15> data parity error (W1C),
                        <14:9> vector offset (<9> must be 0), <7:0> adapter
                        code 10 (hex)
        +04     CSR1    <15:12> module revision, <10:9> diagnostic, <7:6>
                        BI1/BI0 power up (W1C), <5:3> parity errors, <2:1>
                        BI1/BI0 present, <0> adapter init (W, self-clearing)
        +10..1C BR4VR-BR7VR (RO): reading one makes the NBIB do an IDENT
                        at that level; the device's vector, or 0
   NBIB: a BIIC at node 0 of its VAXBI (Vol. 3 table 1-4); its DTYPE is
   all ones at power-up, software loads 0106 (VMS's SYSLOA8NN does).

   VAXBIs (nexus = VAXBI * 16 + node, vax_bi.h): VAXBI 0 and 1 belong to
   NBI 0 (node space 2000 0000, 2200 0000), VAXBI 2 and 3 to NBI 1 (2400
   0000, 2600 0000), on the VAX 8810-8840 VAXBI 4 and 5 to NBI 2 (the
   third PBIA, 2800 0000, 2A00 0000; HW User's Guide tables 3-7, 3-8).  VAXBI 0 is always there; another VAXBI is there when
   an enabled device is on it, NBI 1 when one of its VAXBIs is.  An NBI's
   CSR1 shows its VAXBIs as present.  An address of a VAXBI or NBI that is
   not there gets no response on the NMI (NMI timeout), as before.

   Interrupts: a BI device's INTR at level 4-7 becomes an NMI request at
   BR4-7 (CPU IPL 14-17) when its NBIA's NIE is set and the CPU's NICTRL
   enables that NMI device (<7> NBI 0, <6> NBI 1; on an 8800: to the CPU
   that enables it; if both do, the one that runs at that moment takes
   it).  With requests from both NBIs at one level, NBI 0 is served first
   (decided by Claude, for review).  The CPU's microcode reads BRnVR: the IDENT's
   vector, with the NBIA's vector offset (CSR0<14:10>) and the BI number
   (<9>) ORed in when the device's vector has <13:9> = 0 (Vol. 3 X 1-15,
   Vol. 1 I-3-23).

   A VAXBI read or write that no node acknowledges sets the NBIB's BER<17>
   (nonexistent address) and completes; VMS finds the BI nodes this way.

   Not modelled: the NBIA's own (local, BR4) interrupts, the NBIB's BIIC
   error interrupts, the DMA window (SADR/EADR: devices reach all of
   memory).
*/

#include "vax_defs.h"
#include "vax_bi.h"

#define NBI_NUM         3                               /* NBIs (8810-8840: 3) */
#define NBIA_BASE0      0x20080000                      /* NBI 0's NBIA */
#define NBIA_BASE(n)    (NBIA_BASE0 + ((uint32) (n) << 26)) /* NBI 1: 2408 0000 */
#define NBIA_SIZE       0x20
#define NBIA_CSR0       0x00
#define NBIA_CSR1       0x04
#define NBIA_BR4VR      0x10

#define CSR0_FAULTS     0xF8000000                      /* faults (RO) */
#define CSR0_TMO        0x07000000                      /* timeout (W1C) */
#define CSR0_NIE        0x00200000                      /* NBI interrupt enable */
#define CSR0_DIAG       0x000F0000                      /* diagnostic controls */
#define CSR0_DPE        0x00008000                      /* data parity (W1C) */
#define CSR0_VOFS       0x00007E00                      /* vector offset */
#define CSR0_V_VOFS     10                              /* <14:10> used */
#define CSR0_ADAPT      0x00000010                      /* adapter code */
#define CSR0_RW         (CSR0_NIE | CSR0_DIAG | CSR0_VOFS)

#define CSR1_V_REV      12                              /* module revision */
#define CSR1_PUP        0x000000C0                      /* power up (W1C) */
#define CSR1_BI1        0x00000004                      /* BI 1 present */
#define CSR1_BI0        0x00000002                      /* BI 0 present */
#define CSR1_INIT       0x00000001                      /* adapter init */
#define CSR1_RW         0x00000600                      /* diagnostic */

#define NBIB_NODE       0                               /* NBIB: BI node 0 */
#define NBIB_DTYPE_PUP  0xFFFF                          /* DTYPE after power-up */

#define NBIDEB_REG      0x01                            /* debug: registers */
#define NBIDEB_INT      0x02                            /* debug: interrupts */

uint32 nexus_req[NEXUS_HLVL][BI_REQ_WORDS];             /* BI node int requests: */
                                                        /* word n = NBI n's nexus */
                                                        /* bit = nexus (VAXBI * 16 + node) */
uint32 nbia_csr0[NBI_NUM] = { CSR0_ADAPT, CSR0_ADAPT, CSR0_ADAPT }; /* NBIA CSR0 */
uint32 nbia_csr1[NBI_NUM] = { 0, 0, 0 };                /* NBIA CSR1 */
int32 nbia_rev = 1;                                     /* NBIA module revision */
static BIIC nbib[BI_NUM];                               /* the NBIBs' BIICs */

t_stat nbi_reset (DEVICE *dptr);
extern int32 uba_get_ubvector (int32 lvl);
t_stat nbib_rd (int32 *val, int32 pa, int32 lnt);
t_stat nbib_wr (int32 val, int32 pa, int32 lnt);
const char *nbi_description (DEVICE *dptr);
t_stat nbi_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
static void nbi_node_text (int32 node, int32 dtype, char *buf, size_t lnt);
static DEVICE *nbi_host_node (int32 nexus);
static int32 nbi_bi_count (void);
static void nbi_init (int32 n);

/* The VAX 8800's part of the shared VAXBI code (vax_bi.c): no BI memory;
   the NBIBs of VAXBI 1-3 are node 0 of their VAXBI */

const BI_HOST bi_host = {
    NULL, 0, NULL, NULL, &nbi_node_text, &nbi_host_node, &nbi_bi_count,
    NULL                                                /* NBI heading: vax_bi.c's */
    };

DEBTAB nbi_deb[] = {
    { "REG",   NBIDEB_REG,  "NBIA and NBIB register accesses" },
    { "INT",   NBIDEB_INT,  "interrupt vectors read from BR4VR-BR7VR" },
    { NULL, 0 }
    };

DIB nbi_dib = { NBIB_NODE, 0, &nbib_rd, &nbib_wr, 0 };  /* VAXBI 0's NBIB */
static DIB nbib_dib[BI_NUM] = {                         /* all six; [0] unused */
    { 0x00, 0, &nbib_rd, &nbib_wr, 0 }, { 0x10, 0, &nbib_rd, &nbib_wr, 0 },
    { 0x20, 0, &nbib_rd, &nbib_wr, 0 }, { 0x30, 0, &nbib_rd, &nbib_wr, 0 },
    { 0x40, 0, &nbib_rd, &nbib_wr, 0 }, { 0x50, 0, &nbib_rd, &nbib_wr, 0 }
    };

UNIT nbi_unit = { UDATA (NULL, 0, 0) };

REG nbi_reg[] = {
    { HRDATAD (CSR0,   nbia_csr0[0], 32, "NBI 0's NBIA control/status 0") },
    { HRDATAD (CSR1,   nbia_csr1[0], 32, "NBI 0's NBIA control/status 1") },
    { HRDATAD (CSR0_1, nbia_csr0[1], 32, "NBI 1's NBIA control/status 0") },
    { HRDATAD (CSR1_1, nbia_csr1[1], 32, "NBI 1's NBIA control/status 1") },
    { HRDATAD (CSR0_2, nbia_csr0[2], 32, "NBI 2's NBIA control/status 0 (8810-8840)") },
    { HRDATAD (CSR1_2, nbia_csr1[2], 32, "NBI 2's NBIA control/status 1 (8810-8840)") },
    { HRDATAD (DTYPE, nbib[0].dtype, 32, "VAXBI 0's NBIB device type") },
    { HRDATAD (BICSR,   nbib[0].csr, 32, "VAXBI 0's NBIB VAXBI control/status") },
    { HRDATAD (BER,     nbib[0].ber, 32, "VAXBI 0's NBIB bus error") },
    { HRDATAD (EICR,   nbib[0].eicr, 32, "VAXBI 0's NBIB error interrupt control") },
    { HRDATAD (IDEST, nbib[0].idest, 32, "VAXBI 0's NBIB interrupt destination") },
    { HRDATAD (SADR,     nbib[0].sa, 32, "VAXBI 0's NBIB starting address") },
    { HRDATAD (EADR,     nbib[0].ea, 32, "VAXBI 0's NBIB ending address") },
    { HRDATAD (BCICSR, nbib[0].bcic, 32, "VAXBI 0's NBIB BCI control/status") },
    { HRDATAD (UINTR,  nbib[0].uiic, 32, "VAXBI 0's NBIB user interrupt control") },
    { HRDATAD (DTYPE1, nbib[1].dtype, 32, "VAXBI 1's NBIB device type") },
    { HRDATAD (BER1,     nbib[1].ber, 32, "VAXBI 1's NBIB bus error") },
    { HRDATAD (IDEST1, nbib[1].idest, 32, "VAXBI 1's NBIB interrupt destination") },
    { HRDATAD (BCICSR1, nbib[1].bcic, 32, "VAXBI 1's NBIB BCI control/status") },
    { HRDATAD (DTYPE2, nbib[2].dtype, 32, "VAXBI 2's NBIB device type") },
    { HRDATAD (BER2,     nbib[2].ber, 32, "VAXBI 2's NBIB bus error") },
    { HRDATAD (IDEST2, nbib[2].idest, 32, "VAXBI 2's NBIB interrupt destination") },
    { HRDATAD (BCICSR2, nbib[2].bcic, 32, "VAXBI 2's NBIB BCI control/status") },
    { HRDATAD (DTYPE3, nbib[3].dtype, 32, "VAXBI 3's NBIB device type") },
    { HRDATAD (BER3,     nbib[3].ber, 32, "VAXBI 3's NBIB bus error") },
    { HRDATAD (IDEST3, nbib[3].idest, 32, "VAXBI 3's NBIB interrupt destination") },
    { HRDATAD (BCICSR3, nbib[3].bcic, 32, "VAXBI 3's NBIB BCI control/status") },
    { HRDATAD (DTYPE4, nbib[4].dtype, 32, "VAXBI 4's NBIB device type (8810-8840)") },
    { HRDATAD (BER4,     nbib[4].ber, 32, "VAXBI 4's NBIB bus error") },
    { HRDATAD (IDEST4, nbib[4].idest, 32, "VAXBI 4's NBIB interrupt destination") },
    { HRDATAD (BCICSR4, nbib[4].bcic, 32, "VAXBI 4's NBIB BCI control/status") },
    { HRDATAD (DTYPE5, nbib[5].dtype, 32, "VAXBI 5's NBIB device type (8810-8840)") },
    { HRDATAD (BER5,     nbib[5].ber, 32, "VAXBI 5's NBIB bus error") },
    { HRDATAD (IDEST5, nbib[5].idest, 32, "VAXBI 5's NBIB interrupt destination") },
    { HRDATAD (BCICSR5, nbib[5].bcic, 32, "VAXBI 5's NBIB BCI control/status") },
    { BRDATAD (NREQ, nexus_req[0], 16, 32, NEXUS_HLVL * BI_REQ_WORDS, "BI node interrupt requests: BR4 NBI 0-2, BR5 NBI 0-2, ... (bit: node + 16 * BI on the NBI)") },
    { NULL }
    };

MTAB nbi_mod[] = {
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "NODES", NULL,
      NULL, &bi_show_nodes, NULL, "Display the VAXBI nodes" },
    { 0 }
    };

DEVICE nbi_dev = {
    "NBI", &nbi_unit, nbi_reg, nbi_mod,
    1, 16, 30, 1, 16, 8,
    NULL, NULL, &nbi_reset,
    NULL, NULL, NULL,
    &nbi_dib, DEV_NEXUS | DEV_DEBUG, 0, nbi_deb, NULL, NULL, &nbi_help, NULL, NULL,
    &nbi_description
    };

/* Which NBIs and VAXBIs are there: VAXBI 0 always, the others when a
   device is on them (bi_present, vax_bi.c); NBI n when one of its VAXBIs is */

static int32 nbi_bi_count (void)                        /* VAXBIs of the model */
{
return MOD_IS_8840 (sys_model) ? 6 : 4;
}

static t_bool nbi_present (int32 n)
{
return bi_present (2 * n) || bi_present (2 * n + 1);
}

t_bool nbi_bi_there (uint32 pa)                         /* a node space address's */
{                                                       /* VAXBI is there */
return bi_present ((int32) ((pa >> BI_V_BI) & 7));
}

/* The NBIBs of VAXBI 1-3 into the nexus table (build_dib_tab; VAXBI 0's
   NBIB is the NBI device's own DIB) */

t_stat nbi_build_tab (void)
{
int32 b;
t_stat r;

if (nbi_dev.flags & DEV_DIS)
    return SCPE_OK;
for (b = 1; b < BI_NUM; b++) {
    if (bi_present (b) && ((r = build_nexus_tab (&nbi_dev, &nbib_dib[b])) != SCPE_OK))
        return r;
    }
return SCPE_OK;
}

static DEVICE *nbi_host_node (int32 nexus)
{
if ((BI_NEXUS_NODE (nexus) == NBIB_NODE) && (BI_NEXUS_BI (nexus) > 0) &&
    bi_present (BI_NEXUS_BI (nexus)))
    return &nbi_dev;
return NULL;
}

/* BI requests through the NBIs: the levels the CPU sees (bit n = BRn+4)
   from the NBIs whose NBIA may interrupt and whose NMI device the CPU's
   NICTRL takes (<7> NBI 0, <6> NBI 1) */

static t_bool nbi_takes (int32 n)                       /* the CPU takes NBI n's */
{                                                       /* requests */
static const int32 nictrl_bit[NBI_NUM] = { NICTRL_NBI0, NICTRL_NBI1, NICTRL_NBI2 };

return ((nbia_csr0[n] & CSR0_NIE) && (cpu_nictrl[cur_cpu] & nictrl_bit[n]));
}

int32 nbi_int_levels (void)
{
int32 l, n, m = 0;

for (n = 0; n < NBI_NUM; n++) {
    if (!nbi_takes (n))
        continue;
    for (l = 0; l < NEXUS_HLVL; l++) {
        if (nexus_req[l][n])
            m = m | (1 << l);
        }
    }
return m;
}

/* The vector NBI n gives for a BR level (0-3 for BR4-BR7): the IDENT goes
   to the requesting node with the lowest number (VAXBI 0 before VAXBI 1;
   decided by Claude, as in vax820_bi.c); a device vector with <13:9> = 0
   gets the NBIA's offset and the VAXBI's number on the NBI (<9>); 0 =
   nothing pending or passive release */

static int32 nbi_vector_n (int32 n, int32 l)
{
int32 i, vec;

for (i = 32 * n; i < 32 * (n + 1); i++) {
    if (BI_REQ_TST (l, i)) {
        BI_REQ_CLR (l, i);
        if (i == uba_node ())                           /* DWBUA: its Unibus */
            vec = uba_get_ubvector (l);                 /* or own vector */
        else if (bi_nexus_has_ack (i))
            vec = bi_nexus_ack (i, l + 4);
        else vec = 0;                                   /* no vector: passive */
        if ((vec != 0) && ((vec & 0x3E00) == 0))
            vec = vec | (nbia_csr0[n] & (0x1F << CSR0_V_VOFS)) |
                  ((BI_NEXUS_BI (i) & 1) << 9);         /* offset, BI on the NBI */
        sim_debug (NBIDEB_INT, &nbi_dev, "NBI %d BR%d IDENT VAXBI %d node %d: vector %04X\n",
                   n, l + 4, BI_NEXUS_BI (i), BI_NEXUS_NODE (i), vec);
        return vec;
        }
    }
return 0;
}

/* The CPU's interrupt: from NBI 0 if it requests at that level (and the
   CPU takes it), else NBI 1 */

int32 nbi_vector (int32 l)
{
int32 n;

for (n = 0; n < NBI_NUM; n++) {
    if (nbi_takes (n) && nexus_req[l][n])
        return nbi_vector_n (n, l);
    }
return 0;
}

/* A VAXBI transaction of an NBIB that no node acknowledged (an address in
   the node space of a VAXBI that is there, where no node is): the BIIC
   sets "nonexistent address" (BER<17>) and the CPU's read completes (with
   0), no machine check.  VMS's SYSLOA8NN looks for BI nodes this way: it
   clears the NBIB's BER, reads the node's DTYPE and tests BER<17> (V4.7
   and V5.5 the same) */

void nbi_bi_noack (uint32 pa, t_bool wr)
{
int32 b = (int32) ((pa >> BI_V_BI) & 7);

nbib[b].ber = nbib[b].ber | BIBER_NEX;
sim_debug (NBIDEB_REG, &nbi_dev, "VAXBI %d %s at %08X: no acknowledge (BER NEX)\n",
           b, wr ? "write" : "read", pa);
}

/* NBIA registers: NBI 0 at 2008 0000, NBI 1 at 2408 0000 (when there) */

static int32 nbia_num (uint32 pa)                       /* NBI of an NBIA address */
{
int32 n;

for (n = 0; n < NBI_NUM; n++) {
    if (((pa - NBIA_BASE (n)) < NBIA_SIZE) && nbi_present (n))
        return n;
    }
return -1;
}

t_bool nbi_is_nbia (uint32 pa)
{
return (nbia_num (pa) >= 0);
}

int32 nbia_rd (uint32 pa)
{
int32 n = nbia_num (pa);
int32 ofs = (int32) (pa - NBIA_BASE (n)) & ~3;
int32 val;

switch (ofs) {

    case NBIA_CSR0:
        val = (int32) (nbia_csr0[n] | CSR0_ADAPT);
        break;

    case NBIA_CSR1:
        val = (int32) ((nbia_csr1[n] & ~CSR1_INIT) | ((nbia_rev & 0xF) << CSR1_V_REV) |
                       (bi_present (2 * n) ? CSR1_BI0 : 0) | (bi_present (2 * n + 1) ? CSR1_BI1 : 0));
        break;

    case NBIA_BR4VR: case NBIA_BR4VR + 4:               /* vector registers */
    case NBIA_BR4VR + 8: case NBIA_BR4VR + 12:
        val = nbi_vector_n (n, (ofs - NBIA_BR4VR) >> 2);
        break;

    default:                                            /* 08, 0C: reserved */
        val = 0;
        break;
        }
sim_debug (NBIDEB_REG, &nbi_dev, "NBIA %d %02X -> %08X\n", n, ofs, val);
return val;
}

void nbia_wr (uint32 pa, int32 val, int32 lnt)
{
int32 n = nbia_num (pa);
int32 ofs = (int32) (pa - NBIA_BASE (n)) & ~3;

sim_debug (NBIDEB_REG, &nbi_dev, "NBIA %d %02X <- %08X\n", n, ofs, val);
switch (ofs) {

    case NBIA_CSR0:
        if (val & CSR0_TMO)                             /* any bit clears all */
            nbia_csr0[n] = nbia_csr0[n] & ~CSR0_TMO;
        nbia_csr0[n] = (nbia_csr0[n] & ~(CSR0_RW | (val & CSR0_DPE))) | (val & CSR0_RW);
        break;

    case NBIA_CSR1:
        if (val & CSR1_INIT)                            /* adapter init */
            nbi_init (n);
        nbia_csr1[n] = (nbia_csr1[n] & ~(CSR1_RW | (val & CSR1_PUP))) | (val & CSR1_RW);
        break;

    default:                                            /* RO, reserved */
        break;
        }
}

/* An NBIB's BIIC (node 0 of its VAXBI) */

t_stat nbib_rd (int32 *val, int32 pa, int32 lnt)
{
int32 ofs = (pa & 0x1FFF) >> 2;
int32 b = (int32) (((uint32) pa >> BI_V_BI) & 7);
BIIC *p = &nbib[b];

switch (ofs) {
    case BI_DTYPE:  *val = (int32) p->dtype; break;
    case BI_CSR:                                        /* summaries from BER */
        *val = (int32) ((p->csr & BICSR_RD) | NBIB_NODE |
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
sim_debug (NBIDEB_REG, &nbi_dev, "NBIB %d %03X -> %08X\n", b, ofs << 2, *val);
return SCPE_OK;
}

t_stat nbib_wr (int32 val, int32 pa, int32 lnt)
{
int32 ofs = (pa & 0x1FFF) >> 2;
int32 b = (int32) (((uint32) pa >> BI_V_BI) & 7);
BIIC *p = &nbib[b];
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
sim_debug (NBIDEB_REG, &nbi_dev, "NBIB %d %03X <- %08X\n", b, ofs << 2, val);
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

/* Reset: NBIAs and NBIBs as after power-up; nbi_init: one NBI (its CSR1
   adapter init); the BI devices' own requests stay (they are the devices') */

static void nbi_init (int32 n)
{
int32 b;

nbia_csr0[n] = CSR0_ADAPT;
nbia_csr1[n] = 0;
for (b = 2 * n; b < 2 * n + 2; b++) {
    memset (&nbib[b], 0, sizeof (nbib[b]));
    nbib[b].dtype = NBIB_DTYPE_PUP;
    nbib[b].csr = (1u << BICSR_V_IF) | BICSR_STS | NBIB_NODE;
    }
}

t_stat nbi_reset (DEVICE *dptr)
{
int32 l, n;

for (n = 0; n < NBI_NUM; n++)
    nbi_init (n);
for (l = 0; l < NEXUS_HLVL; l++) {
    for (n = 0; n < BI_REQ_WORDS; n++)
        nexus_req[l][n] = 0;
    }
return SCPE_OK;
}

static void nbi_node_text (int32 node, int32 dtype, char *buf, size_t lnt)
{
int32 b = BI_NEXUS_BI (node);

if (BI_NEXUS_NODE (node) == NBIB_NODE)
    snprintf (buf, lnt, "NBI %d, BI %d (NBIA at %08X)", b >> 1, b & 1, NBIA_BASE (b >> 1));
}

const char *nbi_description (DEVICE *dptr)
{
return "NMI to VAXBI adapter (NBIA/NBIB)";
}

t_stat nbi_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "NMI to VAXBI adapter (NBI)\n\n");
fprintf (st, "An NBI connects the NMI to two VAXBIs: its NBIA module's registers (CSR0,\n");
fprintf (st, "CSR1, the vector registers BR4VR-BR7VR at +10 to +1C) are at 20080000 (NBI\n");
fprintf (st, "0), 24080000 (NBI 1) or 28080000 (NBI 2, the 8810-8840's third PBIA), an\n");
fprintf (st, "NBIB module is node 0 of each of its VAXBIs.  There are up to four VAXBIs\n");
fprintf (st, "on the 8800 family, six on the 8810-8840, numbered as VMS and the boot\n");
fprintf (st, "(R1<6:4>) do:\n\n");
fprintf (st, "   VAXBI 0   NBI 0, BI 0   node space 20000000 (node n at + 2000 * n)\n");
fprintf (st, "   VAXBI 1   NBI 0, BI 1   node space 22000000\n");
fprintf (st, "   VAXBI 2   NBI 1, BI 0   node space 24000000\n");
fprintf (st, "   VAXBI 3   NBI 1, BI 1   node space 26000000\n");
fprintf (st, "   VAXBI 4   NBI 2, BI 0   node space 28000000   (8810-8840)\n");
fprintf (st, "   VAXBI 5   NBI 2, BI 1   node space 2A000000   (8810-8840)\n\n");
fprintf (st, "VAXBI 0 is always there; another VAXBI is there when a device is on it\n");
fprintf (st, "(an NBI when one of its VAXBIs is).  A BI device is moved with SET dev\n");
fprintf (st, "BI=b (VAXBI 0-3, 8810-8840 0-5; it keeps its node) and SET dev NODE=n\n");
fprintf (st, "(1-15, on its VAXBI); a device on a VAXBI the model does not have stops\n");
fprintf (st, "the run with a message.  SHOW NBI NODES lists the nodes of every VAXBI\n");
fprintf (st, "that is there.  VMS's SYSGEN SHOW/ADAPTER numbers them as nexus VAXBI *\n");
fprintf (st, "16 + node.  BOOT from a KDB50 on any VAXBI works (R1 = VAXBI * 16 +\n");
fprintf (st, "node).\n\n");
fprintf (st, "A BI device's interrupt reaches the CPU when its NBIA's interrupt enable\n");
fprintf (st, "(CSR0<21>) and the CPU's NICTRL bit for that NBI (<7> NBI 0, <6> NBI 1,\n");
fprintf (st, "<2> NBI 2) are set; the vector comes from an IDENT and gets the NBIA's\n");
fprintf (st, "vector offset (CSR0<14:10>) and the VAXBI's number on its NBI (<9>).\n\n");
fprintf (st, "The VAXBI devices are those of the VAX 8200 simulator:\n\n");
fprintf (st, "   KDB    KDB50 disk controller (enabled, node 4)\n");
fprintf (st, "   UBA    DWBUA VAXBI to Unibus adapter (enabled, node 1) with the\n");
fprintf (st, "          Unibus devices (RQ, TQ, TS, RL, DZ, VH, LPT, XU, ...); its\n");
fprintf (st, "          Unibus window is the node window at 20400000 + 40000 * node\n");
fprintf (st, "          (on VAXBI b: + 2000000 * b)\n");
fprintf (st, "   DMB    DMB32 multiplexer (disabled, node 5)\n");
fprintf (st, "   TB     KLESI-B tape adapter with a TU81 (disabled, node 6)\n");
fprintf (st, "   ET     DEBNA Ethernet adapter (disabled, node 7)\n\n");
fprintf (st, "Each BI device has SET dev BI=b and SET dev NODE=n.  The BI devices\n");
fprintf (st, "request their interrupts from the NBIB (node 0), as VMS expects on the\n");
fprintf (st, "8800 family.\n\n");
fprintf (st, "SET NBI DEBUG=REG traces the register accesses, DEBUG=INT the vectors.\n\n");
fprint_show_help (st, dptr);
fprint_reg_help (st, dptr);
return SCPE_OK;
}
