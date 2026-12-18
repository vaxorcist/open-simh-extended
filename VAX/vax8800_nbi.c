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

   nbi          NBI 0: the NBIA on the NMI and the NBIB on VAXBI 0

   17-Dec-2026  Ulli    First version (docs/VAX8800_plan.md phase 4): one
                        NBI with one VAXBI

   The NBI connects the NMI to up to two VAXBIs: the NBIA module sits on
   the NMI, an NBIB module in slot 1 of each VAXBI is that bus's node 0
   ("address 0 is reserved for the NBI", Vol. 1 I-1).  VAX 8800 System
   Technical Description, Vol. 3 section X (NBI):

   NBIA registers (2x08 0000, x = 0 for NBI 0)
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

   Interrupts: a BI device's INTR at level 4-7 becomes an NMI request at
   BR4-7 (CPU IPL 14-17) when the NBIA's NIE is set and the CPU's NICTRL
   enables NMI device 0 (on an 8800: to the CPU that enables it; if both
   do, the one that runs at that moment takes it).  The CPU's microcode reads BRnVR: the IDENT's
   vector, with the NBIA's vector offset (CSR0<14:10>) and the BI number
   (<9>) ORed in when the device's vector has <13:9> = 0 (Vol. 3 X 1-15,
   Vol. 1 I-3-23).

   A VAXBI read or write that no node acknowledges sets the NBIB's BER<17>
   (nonexistent address) and completes; VMS finds the BI nodes this way.

   Not modelled: the NBIA's own (local, BR4) interrupts, the NBIB's BIIC
   error interrupts, the DMA window (SADR/EADR: devices reach all of
   memory), the second NBI and the second VAXBI (phase 7).
*/

#include "vax_defs.h"
#include "vax_bi.h"

#define NBIA_BASE       0x20080000                      /* NBI 0's NBIA */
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

uint32 nexus_req[NEXUS_HLVL];                           /* BI node int requests */
uint32 nbia_csr0 = CSR0_ADAPT;                          /* NBIA CSR0 */
uint32 nbia_csr1 = 0;                                   /* NBIA CSR1 */
int32 nbia_rev = 1;                                     /* NBIA module revision */
static BIIC nbib;                                       /* NBIB's BIIC */

t_stat nbi_reset (DEVICE *dptr);
extern int32 uba_get_ubvector (int32 lvl);
t_stat nbib_rd (int32 *val, int32 pa, int32 lnt);
t_stat nbib_wr (int32 val, int32 pa, int32 lnt);
const char *nbi_description (DEVICE *dptr);
t_stat nbi_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
static void nbi_node_text (int32 node, int32 dtype, char *buf, size_t lnt);

/* The VAX 8800's part of the shared VAXBI code (vax_bi.c): no BI memory */

const BI_HOST bi_host = {
    NULL, 0, NULL, NULL, &nbi_node_text
    };

DEBTAB nbi_deb[] = {
    { "REG",   NBIDEB_REG,  "NBIA and NBIB register accesses" },
    { "INT",   NBIDEB_INT,  "interrupt vectors read from BR4VR-BR7VR" },
    { NULL, 0 }
    };

DIB nbi_dib = { NBIB_NODE, 0, &nbib_rd, &nbib_wr, 0 };

UNIT nbi_unit = { UDATA (NULL, 0, 0) };

REG nbi_reg[] = {
    { HRDATAD (CSR0,   nbia_csr0, 32, "NBIA control/status 0") },
    { HRDATAD (CSR1,   nbia_csr1, 32, "NBIA control/status 1") },
    { HRDATAD (DTYPE, nbib.dtype, 32, "NBIB device type") },
    { HRDATAD (BICSR,   nbib.csr, 32, "NBIB VAXBI control/status") },
    { HRDATAD (BER,     nbib.ber, 32, "NBIB bus error") },
    { HRDATAD (EICR,   nbib.eicr, 32, "NBIB error interrupt control") },
    { HRDATAD (IDEST, nbib.idest, 32, "NBIB interrupt destination") },
    { HRDATAD (SADR,     nbib.sa, 32, "NBIB starting address") },
    { HRDATAD (EADR,     nbib.ea, 32, "NBIB ending address") },
    { HRDATAD (BCICSR, nbib.bcic, 32, "NBIB BCI control/status") },
    { HRDATAD (UINTR,  nbib.uiic, 32, "NBIB user interrupt control") },
    { BRDATAD (NREQ, nexus_req, 16, 32, NEXUS_HLVL, "BI node interrupt requests, BR4-BR7") },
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

/* BI requests through the NBI: the levels the CPU sees (bit n = BRn+4),
   if the NBIA may interrupt and the CPU's NICTRL takes NMI device 0 */

int32 nbi_int_levels (void)
{
int32 l, m = 0;

if (!(nbia_csr0 & CSR0_NIE) || !(cpu_nictrl[cur_cpu] & NICTRL_NBI0))
    return 0;
for (l = 0; l < NEXUS_HLVL; l++) {
    if (nexus_req[l])
        m = m | (1 << l);
    }
return m;
}

/* The vector the NBIA gives for a BR level (0-3 for BR4-BR7): the IDENT
   goes to the requesting node with the lowest number (decided by Claude,
   as in vax820_bi.c); a device vector with <13:9> = 0 gets the NBIA's
   offset and the BI number; 0 = nothing pending or passive release */

int32 nbi_vector (int32 l)
{
int32 i, vec;

for (i = 0; i < NEXUS_NUM; i++) {
    if ((nexus_req[l] >> i) & 1) {
        nexus_req[l] = nexus_req[l] & ~(1u << i);
        if (i == uba_node ())                           /* DWBUA: its Unibus */
            vec = uba_get_ubvector (l);                 /* or own vector */
        else if (bi_nexus_has_ack (i))
            vec = bi_nexus_ack (i, l + 4);
        else vec = 0;                                   /* no vector: passive */
        if ((vec != 0) && ((vec & 0x3E00) == 0))
            vec = vec | (nbia_csr0 & (0x1F << CSR0_V_VOFS)); /* BI 0: <9> = 0 */
        sim_debug (NBIDEB_INT, &nbi_dev, "BR%d IDENT node %d: vector %04X\n", l + 4, i, vec);
        return vec;
        }
    }
return 0;
}

/* A VAXBI transaction of the NBIB that no node acknowledged (an address
   in node space where no node is): the BIIC sets "nonexistent address"
   (BER<17>) and the CPU's read completes (with 0), no machine check.
   VMS's SYSLOA8NN looks for BI nodes this way: it clears the NBIB's BER,
   reads the node's DTYPE and tests BER<17> (V4.7 and V5.5 the same) */

void nbi_bi_noack (uint32 pa, t_bool wr)
{
nbib.ber = nbib.ber | BIBER_NEX;
sim_debug (NBIDEB_REG, &nbi_dev, "VAXBI %s at %08X: no acknowledge (BER NEX)\n",
           wr ? "write" : "read", pa);
}

/* NBIA registers */

t_bool nbi_is_nbia (uint32 pa)
{
return ((pa - NBIA_BASE) < NBIA_SIZE);
}

int32 nbia_rd (uint32 pa)
{
int32 ofs = (int32) (pa - NBIA_BASE) & ~3;
int32 val;

switch (ofs) {

    case NBIA_CSR0:
        val = (int32) (nbia_csr0 | CSR0_ADAPT);
        break;

    case NBIA_CSR1:
        val = (int32) ((nbia_csr1 & ~CSR1_INIT) | CSR1_BI0 | ((nbia_rev & 0xF) << CSR1_V_REV));
        break;

    case NBIA_BR4VR: case NBIA_BR4VR + 4:               /* vector registers */
    case NBIA_BR4VR + 8: case NBIA_BR4VR + 12:
        val = nbi_vector ((ofs - NBIA_BR4VR) >> 2);
        break;

    default:                                            /* 08, 0C: reserved */
        val = 0;
        break;
        }
sim_debug (NBIDEB_REG, &nbi_dev, "NBIA %02X -> %08X\n", ofs, val);
return val;
}

void nbia_wr (uint32 pa, int32 val, int32 lnt)
{
int32 ofs = (int32) (pa - NBIA_BASE) & ~3;

sim_debug (NBIDEB_REG, &nbi_dev, "NBIA %02X <- %08X\n", ofs, val);
switch (ofs) {

    case NBIA_CSR0:
        if (val & CSR0_TMO)                             /* any bit clears all */
            nbia_csr0 = nbia_csr0 & ~CSR0_TMO;
        nbia_csr0 = (nbia_csr0 & ~(CSR0_RW | (val & CSR0_DPE))) | (val & CSR0_RW);
        break;

    case NBIA_CSR1:
        if (val & CSR1_INIT)                            /* adapter init */
            nbi_reset (&nbi_dev);
        nbia_csr1 = (nbia_csr1 & ~(CSR1_RW | (val & CSR1_PUP))) | (val & CSR1_RW);
        break;

    default:                                            /* RO, reserved */
        break;
        }
}

/* NBIB's BIIC (node 0 of its VAXBI) */

t_stat nbib_rd (int32 *val, int32 pa, int32 lnt)
{
int32 ofs = (pa & 0x1FFF) >> 2;

switch (ofs) {
    case BI_DTYPE:  *val = (int32) nbib.dtype; break;
    case BI_CSR:                                        /* summaries from BER */
        *val = (int32) ((nbib.csr & BICSR_RD) | NBIB_NODE |
               ((nbib.ber & 0x7FFF0000) ? BICSR_HES : 0) |
               ((nbib.ber & 0x00000007) ? BICSR_SES : 0));
        break;
    case BI_BER:    *val = (int32) (nbib.ber & BIBER_RD); break;
    case BI_EICR:   *val = (int32) (nbib.eicr & BIECR_RD); break;
    case BI_IDEST:  *val = (int32) (nbib.idest & BIID_RD); break;
    case BI_IMSK:   *val = (int32) nbib.imsk; break;
    case BI_FIDEST: *val = (int32) nbib.fidest; break;
    case BI_ISRC:   *val = (int32) nbib.isrc; break;
    case BI_SA:     *val = (int32) nbib.sa; break;
    case BI_EA:     *val = (int32) nbib.ea; break;
    case BI_BCIC:   *val = (int32) (nbib.bcic & BIBCI_RD); break;
    case BI_WSTS:   *val = (int32) nbib.wsts; break;
    case BI_FICMD:  *val = (int32) nbib.ficmd; break;
    case BI_UIIC:   *val = (int32) (nbib.uiic & BIICR_RD); break;
    case BI_GPR0:   *val = (int32) nbib.gpr0; break;
    case BI_GPR1:   *val = (int32) nbib.gpr1; break;
    case BI_GPR2:   *val = (int32) nbib.gpr2; break;
    case BI_GPR3:   *val = (int32) nbib.gpr3; break;
    default:
        return SCPE_NXM;
        }
sim_debug (NBIDEB_REG, &nbi_dev, "NBIB %03X -> %08X\n", ofs << 2, *val);
return SCPE_OK;
}

t_stat nbib_wr (int32 val, int32 pa, int32 lnt)
{
int32 ofs = (pa & 0x1FFF) >> 2;
uint32 *rp;
uint32 w1c = 0;

switch (ofs) {
    case BI_DTYPE:  rp = &nbib.dtype; break;
    case BI_CSR:    rp = &nbib.csr; break;
    case BI_BER:    rp = &nbib.ber; w1c = BIBER_W1C; break;
    case BI_EICR:   rp = &nbib.eicr; w1c = BIECR_W1C; break;
    case BI_IDEST:  rp = &nbib.idest; break;
    case BI_IMSK:   rp = &nbib.imsk; break;
    case BI_FIDEST: rp = &nbib.fidest; break;
    case BI_ISRC:   rp = &nbib.isrc; break;
    case BI_SA:     rp = &nbib.sa; break;
    case BI_EA:     rp = &nbib.ea; break;
    case BI_BCIC:   rp = &nbib.bcic; break;
    case BI_WSTS:   rp = &nbib.wsts; break;
    case BI_FICMD:  rp = &nbib.ficmd; break;
    case BI_UIIC:   rp = &nbib.uiic; w1c = BIICR_W1C; break;
    case BI_GPR0:   rp = &nbib.gpr0; break;
    case BI_GPR1:   rp = &nbib.gpr1; break;
    case BI_GPR2:   rp = &nbib.gpr2; break;
    case BI_GPR3:   rp = &nbib.gpr3; break;
    default:
        return SCPE_NXM;
        }
sim_debug (NBIDEB_REG, &nbi_dev, "NBIB %03X <- %08X\n", ofs << 2, val);
val = bi_merge_write ((int32) *rp, val, pa, lnt, w1c);
switch (ofs) {
    case BI_CSR:                                        /* node, STS, revision */
        nbib.csr = (nbib.csr & ~BICSR_RW) | ((uint32) val & BICSR_RW);
        break;
    case BI_BER:                                        /* W1C error bits */
        nbib.ber = nbib.ber & ~((uint32) val & BIBER_W1C);
        break;
    case BI_EICR:
        nbib.eicr = (nbib.eicr & ~(BIECR_RW | ((uint32) val & BIECR_W1C))) | ((uint32) val & BIECR_RW);
        break;
    case BI_UIIC:
        nbib.uiic = (nbib.uiic & ~(BIICR_RW | ((uint32) val & BIICR_W1C))) | ((uint32) val & BIICR_RW);
        break;
    case BI_BCIC:
        nbib.bcic = (uint32) val & BIBCI_RW;
        break;
    case BI_IDEST:
        nbib.idest = (uint32) val & BIID_RW;
        break;
    default:
        *rp = (uint32) val;
        break;
        }
return SCPE_OK;
}

/* Reset: NBIA and NBIB as after power-up */

t_stat nbi_reset (DEVICE *dptr)
{
int32 l;

nbia_csr0 = CSR0_ADAPT;
nbia_csr1 = 0;
memset (&nbib, 0, sizeof (nbib));
nbib.dtype = NBIB_DTYPE_PUP;
nbib.csr = (1u << BICSR_V_IF) | BICSR_STS | NBIB_NODE;
for (l = 0; l < NEXUS_HLVL; l++)
    nexus_req[l] = 0;
return SCPE_OK;
}

static void nbi_node_text (int32 node, int32 dtype, char *buf, size_t lnt)
{
if (node == NBIB_NODE)
    snprintf (buf, lnt, "NBI 0, VAXBI 0 (NBIA at %08X)", NBIA_BASE);
}

const char *nbi_description (DEVICE *dptr)
{
return "NMI to VAXBI adapter (NBIA/NBIB)";
}

t_stat nbi_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "NMI to VAXBI adapter (NBI)\n\n");
fprintf (st, "The NBI connects the NMI to the VAXBI: its NBIA module's registers are at\n");
fprintf (st, "physical address 20080000 (CSR0, CSR1, the vector registers BR4VR-BR7VR at\n");
fprintf (st, "20080010-1C), its NBIB module is node 0 of VAXBI 0, whose node space starts\n");
fprintf (st, "at 20000000 (node n at 20000000 + 2000 * n).  The BI devices (KDB50, ...)\n");
fprintf (st, "have SET dev NODE=n (1-15); SHOW NBI NODES lists the VAXBI nodes.\n\n");
fprintf (st, "A BI device's interrupt reaches the CPU when the NBIA's interrupt enable\n");
fprintf (st, "(CSR0<21>) and the CPU's NICTRL<7> are set; the vector comes from an IDENT\n");
fprintf (st, "and gets the NBIA's vector offset (CSR0<14:10>).  One NBI with one VAXBI\n");
fprintf (st, "is simulated so far.\n\n");
fprintf (st, "The VAXBI devices are those of the VAX 8200 simulator:\n\n");
fprintf (st, "   KDB    KDB50 disk controller (enabled, node 4)\n");
fprintf (st, "   UBA    DWBUA VAXBI to Unibus adapter (enabled, node 1) with the\n");
fprintf (st, "          Unibus devices (RQ, TQ, TS, RL, DZ, VH, LPT, XU, ...); its\n");
fprintf (st, "          Unibus window is the node window at 20400000 + 40000 * node\n");
fprintf (st, "   DMB    DMB32 multiplexer (disabled, node 5)\n");
fprintf (st, "   TB     KLESI-B tape adapter with a TU81 (disabled, node 6)\n");
fprintf (st, "   ET     DEBNA Ethernet adapter (disabled, node 7)\n\n");
fprintf (st, "Each BI device has SET dev NODE=n.  The BI devices request their\n");
fprintf (st, "interrupts from the NBIB (node 0), as VMS expects on the 8800 family.\n\n");
fprintf (st, "SET NBI DEBUG=REG traces the register accesses, DEBUG=INT the vectors.\n\n");
fprint_show_help (st, dptr);
fprint_reg_help (st, dptr);
return SCPE_OK;
}
