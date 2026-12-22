/* vax6000_ka.c: VAX 6000 KA62A CPU module, system registers

   Copyright (c) 2026, Ulli (open-simh-extended); written by Claude
   This module incorporates code from SimH, Copyright (c) 1998-2019,
   Robert M Supnik (vax_sysdev.c)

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

   ka           KA62A: private space, XMI node registers, SSC, IPRs
   nvr          KA62A SSC battery RAM
   eeprom       KA62A EEPROM

   22-Dec-2026  Ulli    Phase 8: VAX 6310-6340 (KA62B: XDEV revision 8002,
                        SYSTYPE <15:8> 2), registers MODEL and KA62B
   22-Dec-2026  Ulli    Phase 6: HELP CPU names the VAXBI and Unibus options
   22-Dec-2026  Ulli    VAX 6220-6240 (phase 5): up to four KA62As (VAX_MP,
                        one KA_CTX each, KA_CUR the running one), each with
                        its own interrupt requests, SSC timers and ICCS (CPUs
                        1-3: ticked by CPU 0's clock); IP IVINTR to every
                        CPU named; NHALT and NRST of a secondary; console
                        functions in TXDB; SHOW KA CPUS; MODEL=6210-6240
   22-Dec-2026  Ulli    Native console (phase 4): the console entry and BOOT
                        moved to vax6000_con.c; ka_halt_save, ka_cur_node;
                        SYSTYPE 0240 0101 (VMS: "VAX 6000-210", was
                        "Unknown VAX 6000-200 Series"); CSR1 also at
                        2000 0004 ff. (VMS writes it with a MOVQ)
   22-Dec-2026  Ulli    VAXBI through the DWMBA (phase 3): adapter space to
                        vax6000_xbi.c (a VAXBI read nobody answers is a
                        read error response: XBER RER and a machine check),
                        the XMI INTR levels and IDENTs of the DWMBAs, WE
                        IVINTR from an adapter; the CPU's own requests in
                        cpu_int_req (int_req is the DWBUA's); the local
                        ReadIO, show_vec, auto_config stubs removed
                        (vax820_uba.c, pdp11_io_lib.c)
   21-Dec-2026  Ulli    First version: one KA62A (docs/VAX6000_plan.md,
                        phase 2)

   The KA62A (DEC: EK-620AA-TM-001, chapter 3; page numbers are that
   manual's) is a CVAX with the SSC, a second-level cache and the XMI
   interface.  This file has what the CPU module answers itself:

   - private space (table 3-9): CSR1, the console ROM page (no DEC ROM
     image is used, decision D-2: the page returns SYSTYPE at 2004 0004
     and zeros), the EEPROM, the SSC registers and battery RAM, and the
     two IVINTR generation windows;
   - its XMI node registers (table 3-10): XDEV, XBER, XFADR (vax_xmi.c),
     XGPR and CSR2;
   - the IPRs the CVAX passes to the module (table 3-7), the interrupt
     evaluation (table 3-1) and the CVAX machine check frame (table 3-3);
   - the address decode of everything that is not memory: private
     space here, node space through vax_xmi.c, I/O adapter space through
     vax6000_xbi.c (DWMBA), and the XMI's answer to an
     address no node takes (command NO ACK: a machine check on a read, a
     hard error interrupt, MEMERR at IPL 1D, on a write; 3-108).

   The VAX 6210-6240 have one to four KA62As (contexts 0-3, XMI nodes
   1-4; context 0 is the boot processor).  The CPU core keeps the running
   CPU's architectural state (vax_cpu.c, VAX_MP); this file keeps the
   module's state per CPU in a KA_CTX.  CPUs 1-3 have no console line:
   their RXCS/RXDB read 0, TXCS reads ready, a character written to TXDB
   goes to the console terminal (as if CONSEL had given them the line).

   Decided by Claude, for review (the manual does not say):
   - the CPU is XMI node 1, the MS62A nodes follow from vax6000_mem.c;
   - XDEV revision 0; SYSTYPE 0240 0101 (KA62A, console revision 4.0,
     6000-200 series, license ID 1: "VAX 6000-2n0" in VMS; see the
     SYSTYPE definitions); DEPOSIT KA SYSTYPE can change it (REG);
   - CSR1 reads <31> console not secure (CTRL/P and BREAK halt), <29:26>
     ones (2-66), <7> STL 1 (self-test loop off; the bit is low true),
     <6> XMI AC LO deasserted, <5> EEPROM update enabled;
   - a memory-space NO ACK logs length hexword (a read: cache fill) or
     octaword (a write: the write buffer), an I/O-space one longword;
   - IORESET (IPR 37) does nothing yet: a real XMI system reset would
     restart every node's self-test, which needs the console (phase 4);
   - without a console (phase 4), a console halt (CTRL/P, BREAK, NHALT,
     a HALT with CONHALT set) stops the simulator with SAVPC/SAVPSL
     loaded; CONTINUE resumes.
*/

#include "vax_defs.h"
#include "vax_ssc.h"
#include "vax_xmi.h"
#include "sim_tmxr.h"

#define KADEB_ERR       0x0040                          /* debug: errors, machine checks */
#define KADEB_IPR       0x0080                          /* debug: model IPRs */
#define KADEB_IVINTR    0x0100                          /* debug: IVINTR generation */
#define KADEB_CON       0x0200                          /* debug: console (vax6000_con.c) */

/* CSR1 (2-66..3-71) */

#define CSR1_NSEC       0x80000000                      /* console not secure (RO) */
#define CSR1_LATHIT     0x40000000                      /* cache hit status (RO) */
#define CSR1_RES        0x3C000000                      /* reserved, read as ones */
#define CSR1_RW         0x03FFFF00                      /* <25:8>: R/W */
#define CSR1_V_EEWADR   8                               /* EEPROM write address <1:0> */
#define CSR1_STL        0x00000080                      /* self-test loop (low true) */
#define CSR1_XACLO      0x00000040                      /* XMI AC LO deasserted */
#define CSR1_FPEEUE     0x00000020                      /* EEPROM update enable */
#define CSR1_FPBD       0x00000010                      /* boot disable */
#define CSR1_NODE       0x0000000F                      /* node ID */

/* CSR2 (3-113..3-120): the error bits <31:26> and UWP, CNAKR are W1C;
   R/W are lockout <22:21> (powers up as 01), BP <18> (the boot
   processor), BPD <17>, CCID, CRDID <15:14>, TOS, ERUP, ESI, ARD, WBD
   <12:8>, force parity <6:4>; WS <16> and the gate array revision <3:0>
   are read only (revision 0: decided by Claude, for review) */

#define CSR2_W1C        0xFC180000                      /* <31:26>, UWP <20>, CNAKR <19> */
#define CSR2_LOCKOUT    0x00200000                      /* <22:21> = 01 */
#define CSR2_BP         0x00040000                      /* boot processor */
#define CSR2_WS         0x00010000                      /* warm start (RO) */
#define CSR2_RW         0x0066DF70                      /* the R/W bits */

/* CSR1 answers in the whole first 256 KB of private space, up to the ROM:
   VMS V5.5 (SYSLOA9CC, enabling the second-level cache) writes CSR1 with
   a quadword MOVQ, the second longword at 2000 0004 being the next CSR1
   value (a flush pulse).  Decided by Claude (the manual gives CSR1 at
   2000 0000 only), phase 4 */

#define CSR1SIZE        0x40000

/* SYSTYPE (3-72) */

#define SYSTYPE_KA62A   0x02000000                      /* <31:24> = 02 */
#define KA62B_XREV      0x8002                          /* KA62B XDEV revision, as in */
                                                        /* EK-620AC-OM-003 examples */
#define SYSTYPE_SERIES  0x0000FF00                      /* <15:8>: VMS's series */
#define SYSTYPE_6200    0x00000100                      /* 6000-200 (KA62A) */
#define SYSTYPE_6300    0x00000200                      /* 6000-300 (KA62B) */
#define SYSTYPE_DEF     (SYSTYPE_KA62A | 0x00400101)    /* console 4.0, 6200, */
                                                        /* license 1 */

/* What VMS V5.5 takes from SYSTYPE (SYSLOA9CC, the CPU name for SHOW CPU
   and the licenses; traced in phase 4): with <23:16> (console revision)
   below 40 the model is "Unknown VAX 6000-200 Series" (except 31 with
   <15:8> = 0, taken as the 200 series); <15:8> 1 is the 6000-200 series,
   2 the 6000-300 series (0 and 3: "Unknown VAX 6000-300 Series"); <7:0>
   1 gives "VAX 6000-2n0", 2 "VAXserver 6000-2n0" (0, 3: unknown); n is
   the number of CPUs in VMS's CPU set. */

/* KA62A XBER: the bits a processor node implements (all of 2-44; NSES is
   computed by vax_xmi.c) */

#define KA_XBER_IMPL    (XBER_CTL | XBER_ERRS | XBER_ETF | XBER_STF)

/* Machine check codes put into the frame's code longword come from the
   common code (MCHK_READ/MCHK_WRITE + mchk_ref) */

/* One KA62A */

typedef struct {
    XMI_NODE    xn;                                     /* its XMI node */
    SSC_CTX     ssc;                                    /* its SSC */
    uint32      csr1;                                   /* CSR1 R/W bits */
    uint32      csr2;                                   /* CSR2 */
    uint32      xgpr;                                   /* XGPR */
    int32       cadr;                                   /* CVAX CADR */
    int32       mser;                                   /* CVAX MSER */
    int32       conpc;                                  /* SAVPC */
    int32       conpsl;                                 /* SAVPSL */
    int32       memerr;                                 /* MEMERR request (IPL 1D) */
    int32       iccs;                                   /* ICCS <6> IE (CPUs 1-3; */
                                                        /* CPU 0: vax_stddev.c) */
    int32       node;                                   /* XMI node ID */
    } KA_CTX;

KA_CTX ka62a[KA_NUM];
extern int32 cur_cpu;                                   /* vax_cpu.c (VAX_MP) */
extern t_bool cpu_mp_run[KA_NUM];
extern t_bool cpu_mp_stop (int32 cpu, int32 code);
extern void cpu_start (int32 cpu, uint32 addr);
#define KA_CUR          (&ka62a[cur_cpu])               /* the running CPU's */
#define CIR             cpu_int_req[cur_cpu]            /* its own requests */

int32 cpu_int_req[KA_NUM][IPL_HLVL] = { { 0 } };                    /* the CPU's own requests, */
                                                        /* IPL 14-17 (int_req: DWBUA) */
int32 sys_model = MOD_6210;
int32 sys_ka62b = 0;                                    /* 1: KA62Bs (VAX 6300) */
uint32 sys_systype = SYSTYPE_DEF;                       /* SYSTYPE (ROM + 4) */
uint8 *eep = NULL;                                      /* EEPROM data */
uint32 *nvr = NULL;                                     /* battery RAM */
static t_bool ka_powered = FALSE;                       /* first reset done */

extern int32 intexc (int32 vec, int32 cc, int32 ipl, int ei);
extern int32 iccs_rd (void);
extern int32 todr_rd (void);
extern int32 rxcs_rd (void);
extern int32 rxdb_rd (void);
extern int32 txcs_rd (void);
extern void iccs_wr (int32 dat);
extern void todr_wr (int32 dat);
extern void rxcs_wr (int32 dat);
extern void txcs_wr (int32 dat);
extern void txdb_wr (int32 dat);

t_stat ka_reset (DEVICE *dptr);
t_stat ka_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
const char *ka_description (DEVICE *dptr);
t_stat nvr_ex (t_value *vptr, t_addr exta, UNIT *uptr, int32 sw);
t_stat nvr_dep (t_value val, t_addr exta, UNIT *uptr, int32 sw);
t_stat nvr_reset (DEVICE *dptr);
t_stat nvr_attach (UNIT *uptr, CONST char *cptr);
t_stat nvr_detach (UNIT *uptr);
t_stat nvr_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
const char *nvr_description (DEVICE *dptr);
t_stat eep_ex (t_value *vptr, t_addr exta, UNIT *uptr, int32 sw);
t_stat eep_dep (t_value val, t_addr exta, UNIT *uptr, int32 sw);
t_stat eep_reset (DEVICE *dptr);
t_stat eep_attach (UNIT *uptr, CONST char *cptr);
t_stat eep_detach (UNIT *uptr);
t_stat eep_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
const char *eep_description (DEVICE *dptr);
static void ka_ssc_tmr_int (SSC_CTX *ssc, int32 tmr, t_bool set);
static int32 ka_ssc_ipr_rd (SSC_CTX *ssc, int32 rg);
static void ka_ssc_ipr_wr (SSC_CTX *ssc, int32 rg, int32 val);
static t_bool ka_xmi_rd (XMI_NODE *xn, uint32 ofs, uint32 *val);
static t_bool ka_xmi_wr (XMI_NODE *xn, uint32 ofs, uint32 val, int32 lnt);
static void ka_xmi_ctl (XMI_NODE *xn, uint32 bit);
static void ka_ctx_init (int32 c);
int32 tmr0_inta (void);
int32 tmr1_inta (void);
extern void uba_eval_int (void);                        /* vax820_uba.c */
extern CTAB vax6000_cmd[];                              /* vax6000_con.c */
t_stat con_help (FILE *st);
extern void con_sec_halt (int32 cpu, int32 code, int32 pc);
extern void con_txdb_func (int32 cpu, int32 fnc);

/* KA data structures

   ka_dev       KA device descriptor
   ka_unit      KA units: the SSC's two timers
   ka_reg       KA register list
*/

DIB ka_dib = {
    0, 0, NULL, NULL,
    2, IVCL (TMR0), 0, { &tmr0_inta, &tmr1_inta }
    };

UNIT ka_unit[2 * KA_NUM] = {                            /* SSC timers 0 and 1 */
    { UDATA (&ssc_tmr_svc, 0, 0) },                     /* of CPU 0 */
    { UDATA (&ssc_tmr_svc, 0, 0) },
    { UDATA (&ssc_tmr_svc, 0, 0) },                     /* CPU 1 */
    { UDATA (&ssc_tmr_svc, 0, 0) },
    { UDATA (&ssc_tmr_svc, 0, 0) },                     /* CPU 2 */
    { UDATA (&ssc_tmr_svc, 0, 0) },
    { UDATA (&ssc_tmr_svc, 0, 0) },                     /* CPU 3 */
    { UDATA (&ssc_tmr_svc, 0, 0) }
    };

REG ka_reg[] = {
    { HRDATAD (CSR1,    ka62a[0].csr1,      32, "control and status register 1 (R/W bits)") },
    { HRDATAD (CSR2,    ka62a[0].csr2,      32, "control and status register 2") },
    { HRDATAD (XDEV,    ka62a[0].xn.xdev,   32, "XMI device register") },
    { HRDATAD (XBER,    ka62a[0].xn.xber,   32, "XMI bus error register") },
    { HRDATAD (XFADR,   ka62a[0].xn.xfadr,  32, "XMI failing address register") },
    { HRDATAD (XGPR,    ka62a[0].xgpr,      32, "XMI general purpose register") },
    { HRDATAD (SYSTYPE, sys_systype,        32, "system type (ROM + 4): <31:24> 02 KA62A/B, <23:16> console revision, <15:8> series (1 6200, 2 6300), <7:0> license ID") },
    { DRDATAD (MODEL,   sys_model,           2, "number of CPUs - 1 (SET CPU MODEL)"), REG_HRO },
    { FLDATAD (KA62B,   sys_ka62b,  0,          "KA62B CPUs, VAX 6300 (SET CPU MODEL)"), REG_HRO },
    { HRDATAD (CADR,    ka62a[0].cadr,       8, "cache disable register") },
    { HRDATAD (MSER,    ka62a[0].mser,       8, "memory system error register") },
    { HRDATAD (SAVPC,   ka62a[0].conpc,     32, "PC at console halt") },
    { HRDATAD (SAVPSL,  ka62a[0].conpsl,    32, "PSL at console halt") },
    { FLDATAD (MEMERRINT, ka62a[0].memerr,   0, "hard error (MEMERR) interrupt request, IPL 1D") },
    { HRDATAD (NODE,    ka62a[0].node,       4, "XMI node ID"), REG_RO },
    { HRDATAD (IPL17,   cpu_int_req[0][3],  32, "IPL 17 interrupt flags of CPU 0's own devices"), REG_RO },
    { HRDATAD (IPL16,   cpu_int_req[0][2],  32, "IPL 16 interrupt flags of CPU 0's own devices"), REG_RO },
    { HRDATAD (IPL15,   cpu_int_req[0][1],  32, "IPL 15 interrupt flags of CPU 0's own devices"), REG_RO },
    { HRDATAD (IPL14,   cpu_int_req[0][0],  32, "IPL 14 interrupt flags of CPU 0's own devices"), REG_RO },
    { HRDATAD (BASE,    ka62a[0].ssc.base,  29, "SSC base address register") },
    { HRDATADF (CNF,    ka62a[0].ssc.cnf,   32, "SSC configuration register", ssc_cnf_bits) },
    { HRDATAD (BTO,     ka62a[0].ssc.bto,   32, "SSC bus timeout register") },
    { HRDATAD (CONSEL,  ka62a[0].ssc.otp,    4, "SSC output port (console select)") },
    { HRDATADF (TCSR0,  ka62a[0].ssc.tmr_csr[0], 32, "SSC timer 0 control/status register", tmr_csr_bits) },
    { HRDATAD (TIR0,    ka62a[0].ssc.tmr_tir[0], 32, "SSC timer 0 interval register") },
    { HRDATAD (TNIR0,   ka62a[0].ssc.tmr_tnir[0], 32, "SSC timer 0 next interval register") },
    { HRDATAD (TIVEC0,  ka62a[0].ssc.tmr_tivr[0], 9, "SSC timer 0 interrupt vector register") },
    { FLDATAD (TINST0,  ka62a[0].ssc.tmr_inst[0], 0, "SSC timer 0 last wait instructions") },
    { HRDATADF (TCSR1,  ka62a[0].ssc.tmr_csr[1], 32, "SSC timer 1 control/status register", tmr_csr_bits) },
    { HRDATAD (TIR1,    ka62a[0].ssc.tmr_tir[1], 32, "SSC timer 1 interval register") },
    { HRDATAD (TNIR1,   ka62a[0].ssc.tmr_tnir[1], 32, "SSC timer 1 next interval register") },
    { HRDATAD (TIVEC1,  ka62a[0].ssc.tmr_tivr[1], 9, "SSC timer 1 interrupt vector register") },
    { FLDATAD (TINST1,  ka62a[0].ssc.tmr_inst[1], 0, "SSC timer 1 last wait instructions") },
    { HRDATAD (ADSM0,   ka62a[0].ssc.adsm[0], 32, "SSC address strobe 0 match (CSR1 base)") },
    { HRDATAD (ADSK0,   ka62a[0].ssc.adsk[0], 32, "SSC address strobe 0 mask") },
    { HRDATAD (ADSM1,   ka62a[0].ssc.adsm[1], 32, "SSC address strobe 1 match (EEPROM base)") },
    { HRDATAD (ADSK1,   ka62a[0].ssc.adsk[1], 32, "SSC address strobe 1 mask") },
    { NULL }
    };

t_stat ka_show_cpus (FILE *st, UNIT *uptr, int32 val, CONST void *desc);

MTAB ka_mod[] = {
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "CPUS", NULL, NULL, &ka_show_cpus, NULL,
      "Display the KA62As: node, running or console mode, PC, PSL" },
    { 0 }
    };

DEBTAB ka_deb[] = {
    { "REGR",   SSC_DBG_REGR,  "SSC timer register reads" },
    { "REGW",   SSC_DBG_REGW,  "SSC timer register writes" },
    { "INT",    SSC_DBG_INT,   "SSC timer interrupts" },
    { "SCHD",   SSC_DBG_SCHD,  "SSC timer scheduling" },
    { "TODR",   SSC_DBG_TODR,  "TODR accesses" },
    { "CNF",    SSC_DBG_CNF,   "SSC configuration register accesses" },
    { "ERR",    KADEB_ERR,     "bus timeouts, NO ACKs, machine checks, MEMERR" },
    { "IPR",    KADEB_IPR,     "accesses to the model-specific IPRs" },
    { "IVINTR", KADEB_IVINTR,  "writes to the IVINTR generation windows" },
    { "CON",    KADEB_CON,     "console: BOOT, halts, restarts, the secondaries' CCA commands" },
    { NULL, 0 }
    };

DEVICE ka_dev = {
    "KA", ka_unit, ka_reg, ka_mod,
    2 * KA_NUM, 16, 16, 1, 16, 8,
    NULL, NULL, &ka_reset,
    NULL, NULL, NULL,
    &ka_dib, DEV_DEBUG, 0, ka_deb, NULL, NULL, &ka_help, NULL, NULL,
    &ka_description
    };

/* NVR (SSC battery RAM) data structures */

UNIT nvr_unit = { UDATA (NULL, UNIT_FIX+UNIT_BINK, NVRSIZE) };

REG nvr_reg[] = {
    { NULL }
    };

MTAB nvr_mod[] = {
    { MTAB_XTD|MTAB_VDV, 0, "ADDRESS", NULL, NULL, &show_mapped_addr, (void *) NVRBASE, "Display base address" },
    { 0 }
    };

DEVICE nvr_dev = {
    "NVR", &nvr_unit, nvr_reg, nvr_mod,
    1, 16, NVRAWIDTH, 4, 16, 32,
    &nvr_ex, &nvr_dep, &nvr_reset,
    NULL, &nvr_attach, &nvr_detach,
    NULL, 0, 0, NULL, NULL, NULL, &nvr_help, NULL, NULL,
    &nvr_description
    };

/* EEPROM data structures */

UNIT eep_unit = { UDATA (NULL, UNIT_FIX+UNIT_BINK, EEPSIZE) };

REG eep_reg[] = {
    { NULL }
    };

MTAB eep_mod[] = {
    { MTAB_XTD|MTAB_VDV, 0, "ADDRESS", NULL, NULL, &show_mapped_addr, (void *) EEPBASE, "Display base address" },
    { 0 }
    };

DEVICE eep_dev = {
    "EEPROM", &eep_unit, eep_reg, eep_mod,
    1, 16, EEPAWIDTH, 1, 16, 8,
    &eep_ex, &eep_dep, &eep_reset,
    NULL, &eep_attach, &eep_detach,
    NULL, 0, 0, NULL, NULL, NULL, &eep_help, NULL, NULL,
    &eep_description
    };

/* Interrupts (table 3-1)

   halt         CTRL/P or BREAK (console not secure), node halt (NHALT)
   IPL 1D       hard errors: a write NO ACK and other MEMERR conditions
   IPL 17-14    cpu_int_req: interval timer and IP IVINTR at 16, console
                and SSC timers at 15; the XMI INTRs of the DWMBAs whose
                BIDR names this CPU (vax6000_xbi.c), after the CPU's own
                sources of the same level
*/

int32 eval_int (void)
{
int32 ipl = PSL_GETIPL (PSL);
int32 i, t, xl;
KA_CTX *ka = KA_CUR;

static const int32 sw_int_mask[IPL_SMAX] = {
    0xFFFE, 0xFFFC, 0xFFF8, 0xFFF0,                     /* 0 - 3 */
    0xFFE0, 0xFFC0, 0xFF80, 0xFF00,                     /* 4 - 7 */
    0xFE00, 0xFC00, 0xF800, 0xF000,                     /* 8 - B */
    0xE000, 0xC000, 0x8000                              /* C - E */
    };

if (hlt_pin)                                            /* hlt pin int */
    return IPL_HLTPIN;
if ((ipl < IPL_MEMERR) && ka->memerr)                   /* hard error */
    return IPL_MEMERR;
uba_eval_int ();                                        /* DWBUA requests */
xl = xbi_int_levels (ka->node);                         /* XMI INTRs of the DWMBAs */
for (i = IPL_HMAX; i >= IPL_HMIN; i--) {                /* chk hwre int */
    if (i <= ipl)                                       /* at ipl? no int */
        return 0;
    if (CIR[i - IPL_HMIN] ||                    /* req != 0? int */
        (xl & (1 << (i - IPL_HMIN))))
        return i;
    }
if (ipl >= IPL_SMAX)                                    /* ipl >= sw max? */
    return 0;
if ((t = SISR & sw_int_mask[ipl]) == 0)
    return 0;                                           /* eligible req */
for (i = IPL_SMAX; i > ipl; i--) {                      /* check swre int */
    if ((t >> i) & 1)                                   /* req != 0? int */
        return i;
    }
return 0;
}

/* Return vector for highest priority hardware interrupt at IPL lvl; a
   request is cleared when the CPU takes it */

int32 get_vector (int32 lvl)
{
KA_CTX *ka = KA_CUR;
int32 l = lvl - IPL_HMIN;

if (lvl == IPL_MEMERR) {                                /* hard error */
    ka->memerr = 0;
    return SCB_MEMERR;
    }
if ((lvl > IPL_HMAX) || (lvl < IPL_HMIN))               /* error req lvl? */
    ABORT (STOP_UIPL);                                  /* unknown intr */
if ((l == IPL_IPINT) && (CIR[l] & INT_IPINT)) {     /* IP IVINTR */
    CIR[l] = CIR[l] & ~INT_IPINT;
    return SCB_IPINT;
    }
if ((l == IPL_CLK) && (CIR[l] & INT_CLK)) {         /* interval timer */
    CIR[l] = CIR[l] & ~INT_CLK;
    return SCB_INTTIM;
    }
if ((l == IPL_TTI) && (CIR[l] & INT_TTI)) {         /* console input */
    CIR[l] = CIR[l] & ~INT_TTI;
    return SCB_TTI;
    }
if ((l == IPL_TTO) && (CIR[l] & INT_TTO)) {         /* console output */
    CIR[l] = CIR[l] & ~INT_TTO;
    return SCB_TTO;
    }
if ((l == IPL_TMR0) && (CIR[l] & INT_TMR0)) {       /* SSC timer 0 */
    CIR[l] = CIR[l] & ~INT_TMR0;
    return tmr0_inta ();
    }
if ((l == IPL_TMR1) && (CIR[l] & INT_TMR1)) {       /* SSC timer 1 */
    CIR[l] = CIR[l] & ~INT_TMR1;
    return tmr1_inta ();
    }
if (xbi_int_levels (ka->node) & (1 << l))               /* a DWMBA's XMI INTR */
    return xbi_vector (ka->node, l);
return 0;                                               /* passive release */
}

/* Read KA62A-specific IPRs (table 3-7): class 3 registers (not
   implemented) and class 5 ones (console storage: unpredictable) read 0 */

int32 ReadIPR (int32 rg)
{
KA_CTX *ka = KA_CUR;
int32 val;

if ((cur_cpu != 0) &&                                   /* CPUs 1-3: their own */
    ((rg == MT_ICCS) || (rg == MT_RXCS) ||              /* interval timer; no */
     (rg == MT_RXDB) || (rg == MT_TXCS))) {             /* console line (it is */
    val = (rg == MT_ICCS) ? ka->iccs :                  /* CPU 0's, CONSEL; */
        ((rg == MT_TXCS) ? CSR_DONE : 0);               /* transmitter ready) */
    sim_debug (KADEB_IPR, &ka_dev, "CPU %d: MFPR %02X -> %08X, PC %08X\n", cur_cpu, rg, val, fault_PC);
    return val;
    }
switch (rg) {

    case MT_ICCS:                                       /* ICCS */
        val = iccs_rd ();
        break;

    case MT_RXCS:                                       /* RXCS */
        val = rxcs_rd ();
        break;

    case MT_RXDB:                                       /* RXDB */
        val = rxdb_rd ();
        break;

    case MT_TXCS:                                       /* TXCS */
        val = txcs_rd ();
        break;

    case MT_TODR:                                       /* TODR */
        val = todr_rd ();
        sim_debug (SSC_DBG_TODR, &ka_dev, "ReadIPR() = 0x%X\n", val);
        break;

    case MT_CADR:                                       /* CADR */
        val = ka->cadr & 0xFF;
        break;

    case MT_MSER:                                       /* MSER */
        val = ka->mser & 0xFF;
        break;

    case MT_CONPC:                                      /* SAVPC */
        val = ka->conpc;
        break;

    case MT_CONPSL:                                     /* SAVPSL */
        val = ka->conpsl;
        break;

    case MT_SID:                                        /* SID */
        val = CVAX_SID | CVAX_UREV;
        break;

    default:                                            /* class 3 or 5 */
        val = 0;
        break;
        }
sim_debug (KADEB_IPR, &ka_dev, "MFPR %02X -> %08X, PC %08X\n", rg, val, fault_PC);
return val;
}

/* Write KA62A-specific IPRs */

void WriteIPR (int32 rg, int32 val)
{
KA_CTX *ka = KA_CUR;

sim_debug (KADEB_IPR, &ka_dev, "MTPR %02X <- %08X, PC %08X\n", rg, val, fault_PC);
if (cur_cpu != 0) {                                     /* CPUs 1-3 */
    if (rg == MT_ICCS) {                                /* interval timer: IE */
        if ((val & CSR_IE) == 0)
            CIR[IPL_CLK] = CIR[IPL_CLK] & ~INT_CLK;
        ka->iccs = val & CSR_IE;
        return;
        }
    if ((rg == MT_TXDB) && ((val & 0xF00) == 0xF00)) {  /* console function */
        con_txdb_func (cur_cpu, val & 0xFF);
        return;
        }
    if (rg == MT_TXDB) {                                /* a character: to the */
        sim_putchar (val & 0xFF);                       /* console terminal (as */
        return;                                         /* if CONSEL gave it */
        }                                               /* the line) */
    if ((rg == MT_RXCS) || (rg == MT_TXCS))
        return;                                         /* no console line */
    }
switch (rg) {

    case MT_ICCS:                                       /* ICCS */
        iccs_wr (val);
        break;

    case MT_TODR:                                       /* TODR */
        sim_debug (SSC_DBG_TODR, &ka_dev, "WriteIPR(val=0x%X)\n", val);
        todr_wr (val);
        break;

    case MT_RXCS:                                       /* RXCS */
        rxcs_wr (val);
        break;

    case MT_TXCS:                                       /* TXCS */
        txcs_wr (val);
        break;

    case MT_TXDB:                                       /* TXDB */
        if ((val & 0xF00) == 0xF00)                     /* console function */
            con_txdb_func (cur_cpu, val & 0xFF);        /* (vax6000_con.c) */
        else txdb_wr (val);
        break;

    case MT_CADR:                                       /* CADR */
        ka->cadr = (val & CADR_RW) | CADR_MBO;
        break;

    case MT_MSER:                                       /* MSER */
        ka->mser = ka->mser & MSER_HM;
        break;

    case MT_SID:                                        /* read only */
    case MT_CONPC:
    case MT_CONPSL:
        RSVD_OPND_FAULT (WriteIPR);

    case MT_IORESET:                                    /* XMI reset: see above */
    default:                                            /* class 3 or 5: NOP */
        break;
        }
}

/* The SSC's console IPR mirrors (SSC register numbers 1B-23): TODR and
   the console terminal of vax_stddev.c; the console storage registers
   are not implemented on the KA62A (class 5) */

static int32 ka_ssc_ipr_rd (SSC_CTX *ssc, int32 rg)
{
switch (rg) {

    case 0x1B:                                          /* TODR */
        return todr_rd ();

    case 0x20:                                          /* RXCS */
        return rxcs_rd ();

    case 0x21:                                          /* RXDB */
        return rxdb_rd ();

    case 0x22:                                          /* TXCS */
        return txcs_rd ();
        }
return 0;
}

static void ka_ssc_ipr_wr (SSC_CTX *ssc, int32 rg, int32 val)
{
switch (rg) {

    case 0x1B:                                          /* TODR */
        todr_wr (val);
        break;

    case 0x20:                                          /* RXCS */
        rxcs_wr (val);
        break;

    case 0x22:                                          /* TXCS */
        txcs_wr (val);
        break;

    case 0x23:                                          /* TXDB */
        txdb_wr (val);
        break;
        }
}

/* SSC timer interrupt requests (IPL 15, table 3-1) */

static void ka_ssc_tmr_int (SSC_CTX *ssc, int32 tmr, t_bool set)
{
int32 c = (int32) (((char *) ssc - (char *) &ka62a[0].ssc) / sizeof (KA_CTX));
int32 bit = tmr ? INT_TMR1 : INT_TMR0;                  /* the SSC's CPU */

if (set)
    cpu_int_req[c][IPL_TMR0] = cpu_int_req[c][IPL_TMR0] | bit;
else cpu_int_req[c][IPL_TMR0] = cpu_int_req[c][IPL_TMR0] & ~bit;
}

int32 tmr0_inta (void)
{
return ssc_tmr_inta (&KA_CUR->ssc, 0);                  /* the CPU's own SSC */
}

int32 tmr1_inta (void)
{
return ssc_tmr_inta (&KA_CUR->ssc, 1);
}

/* Console halt enable for vax_stddev.c (BREAK): CTRL/P and BREAK halt the
   CPU while the console is not secure (CSR1 <31>, the front panel key) */

int32 sysd_hlt_enb (void)
{
return 1;                                               /* CSR1<31> reads 1 */
}

/* CSR1 as read (3-66..3-71) */

static uint32 ka_csr1_rd (KA_CTX *ka)
{
return CSR1_NSEC | CSR1_RES | (ka->csr1 & CSR1_RW) | CSR1_STL |
       CSR1_XACLO | CSR1_FPEEUE | (ka->node & CSR1_NODE);
}

/* The KA62A's node registers beyond XDEV/XBER/XFADR (table 3-10) */

static t_bool ka_xmi_rd (XMI_NODE *xn, uint32 ofs, uint32 *val)
{
KA_CTX *ka = (KA_CTX *) xn->ctx;

switch (ofs) {

    case 0x0C:                                          /* XGPR */
        *val = ka->xgpr;
        return TRUE;

    case 0x10:                                          /* CSR2 */
        *val = ka->csr2;
        return TRUE;
        }
return FALSE;                                           /* no such register */
}

/* Writes: the KA62A ignores the byte mask on its CSRs (3-49, item 1):
   a byte or word write is a longword write of the data as positioned by
   vax_xmi.c */

static t_bool ka_xmi_wr (XMI_NODE *xn, uint32 ofs, uint32 val, int32 lnt)
{
KA_CTX *ka = (KA_CTX *) xn->ctx;

switch (ofs) {

    case 0x0C:                                          /* XGPR */
        ka->xgpr = val;
        return TRUE;

    case 0x10:                                          /* CSR2 */
        ka->csr2 = ((ka->csr2 & ~(val & CSR2_W1C)) &    /* W1C bits, */
            ~CSR2_RW) | (val & CSR2_RW);                /* R/W bits */
        return TRUE;
        }
return FALSE;
}

/* NRST or NHALT written to the KA62A's XBER (2-45).  NHALT halts the CPU
   into console mode.  NRST, a node reset, halts a secondary (CPU 1-3)
   and gives it a self-test that passes at once: XBER NRST, XBAD, STF and
   ETF read clear, its interrupt requests are gone, and it waits in
   console mode for the CCA commands of VMS (3.7.2, 3.8; VMS's secondary
   start, docs/VAX6000_console_design.md section 4).  NRST of the boot
   processor is only logged (it would need the whole system reset). */


static void ka_xmi_ctl (XMI_NODE *xn, uint32 bit)
{
KA_CTX *ka = (KA_CTX *) xn->ctx;
int32 c = (int32) (ka - ka62a);

if (bit == XBER_NHALT) {
    sim_debug (KADEB_ERR, &ka_dev, "node %X: NHALT set, PC %08X\n", ka->node, fault_PC);
    if (c == 0) {                                       /* boot processor */
        if (cur_cpu == 0)
            hlt_pin = 1;
        else cpu_ctx[0].hlt_pin = 1;
        }
    else cpu_mp_stop (c, CON_HLTPIN);                   /* secondary: console mode */
    return;
    }
if (c == 0) {
    sim_debug (KADEB_ERR, &ka_dev, "node %X: NRST set (boot processor: not modelled)\n", ka->node);
    return;
    }
sim_debug (KADEB_ERR, &ka_dev, "node %X: NRST, node reset, PC %08X\n", ka->node, fault_PC);
if (!cpu_mp_stop (c, CON_PWRUP))                        /* halt it (if running) */
    con_sec_halt (c, CON_PWRUP, 0);                     /* (console mode anyway) */
ka->xn.xber = ka->xn.xber & ~(XBER_NRST | XBER_XBAD | XBER_STF | XBER_ETF);
ka->memerr = 0;
ka->iccs = 0;
memset (cpu_int_req[c], 0, sizeof (cpu_int_req[c]));
ka->csr2 = CSR2_LOCKOUT;
}

/* A clock tick (vax_stddev.c, CPU 0's interval timer): the interval
   timers of the running CPUs 1-3, then the consoles of the halted
   secondaries look into their CCA buffers (vax6000_con.c) */

extern void con_poll (void);

void ka_clk_tick (void)
{
int32 c;

for (c = 1; c < KA_NCPU; c++) {
    if (cpu_mp_run[c] && (ka62a[c].iccs & CSR_IE))
        cpu_int_req[c][IPL_CLK] = cpu_int_req[c][IPL_CLK] | INT_CLK;
    }
con_poll ();
}

/* IVINTR generation (table 3-9): a write into the window sends an
   implied vector interrupt to the nodes whose bits are set in address
   <15:0>.  IP (2101 xxxx): the interprocessor interrupt of each CPU named
   (IPL 16, SCB 80); WE (2102 xxxx): the write error interrupt, which sets
   XBER WEI in the CPU and requests MEMERR (3-104) */

static void ka_ivintr (uint32 mask, t_bool we)
{
int32 c;

mask = mask & 0xFFFF;
sim_debug (KADEB_IVINTR, &ka_dev, "%s IVINTR to node mask %04X, PC %08X\n",
           we? "WE": "IP", mask, fault_PC);
for (c = 0; c < KA_NUM; c++) {
    KA_CTX *ka = &ka62a[c];

    if ((ka->node == 0) || (xmi_tab[ka->node] != &ka->xn) ||
        ((mask & (1u << ka->node)) == 0))
        continue;
    if (we) {
        ka->xn.xber = ka->xn.xber | XBER_WEI;
        ka->memerr = 1;
        }
    else cpu_int_req[c][IPL_IPINT] =                    /* IPL 16 on that CPU */
        cpu_int_req[c][IPL_IPINT] | INT_IPINT;
    }
}

/* A write error IVINTR from an I/O adapter (a DWMBA's VAXBI write that
   nobody took, vax6000_xbi.c) to the nodes in mask */

void ka_we_ivintr (uint32 mask)
{
ka_ivintr (mask, TRUE);
SET_IRQL;
}

/* The running CPU's XMI node (the commander of the adapters' errors) */

XMI_NODE *ka_cur_xn (void)
{
return &KA_CUR->xn;
}

/* A read error response (a DWMBA's VAXBI read that nobody answered): RER
   with the failing command and address logged, and a machine check
   (3-108; the code is that of a read NO ACK) */

static void ka_rer (uint32 pa)
{
KA_CTX *ka = KA_CUR;

xmi_cmdr_err (&ka->xn, XBER_RER, XMI_CMD_READ, XMI_LEN_LONG, pa);
sim_debug (KADEB_ERR, &ka_dev, "read error response on read of %08X, PC %08X\n",
           pa, fault_PC);
MACH_CHECK (MCHK_READ);
}

/* The commander's view of a NO ACK: CNAK logged by vax_xmi.c; a read
   machine checks (code 80/81, 3-108), a write requests MEMERR (IPL 1D) */

static void ka_noack (uint32 pa, int32 lnt, t_bool wr)
{
KA_CTX *ka = KA_CUR;
int32 len;

if (pa < 0x20000000)                                    /* memory space */
    len = wr? XMI_LEN_OCTA: XMI_LEN_HEX;
else len = XMI_LEN_LONG;
xmi_cnak (&ka->xn, wr? XMI_CMD_WMASK: XMI_CMD_READ, len, pa);
sim_debug (KADEB_ERR, &ka_dev, "NO ACK on %s of %08X, PC %08X\n",
           wr? "write": "read", pa, fault_PC);
if (wr) {
    ka->memerr = 1;
    SET_IRQL;
    }
else MACH_CHECK (MCHK_READ);
}

/* Private space nobody answers: the SSC's CDAL bus timeout */

static void ka_bto (uint32 pa, t_bool wr)
{
KA_CTX *ka = KA_CUR;

ka->ssc.bto = ka->ssc.bto | SSCBTO_BTO | SSCBTO_RWT;
sim_debug (KADEB_ERR, &ka_dev, "bus timeout on %s of %08X, PC %08X\n",
           wr? "write": "read", pa, fault_PC);
MACH_CHECK (wr? MCHK_WRITE: MCHK_READ);
}

/* ReadReg - read register space (everything that is not memory)

   Inputs:
        pa      =       physical address
        lnt     =       length (BWLQ)
   Output:
        longword of data
*/

int32 ReadReg (uint32 pa, int32 lnt)
{
KA_CTX *ka = KA_CUR;
uint32 val;
int32 ival;

if (pa >= 0x20000000 && pa < PRIVEND) {                 /* private space */
    if ((pa - CSR1BASE) < CSR1SIZE)                     /* CSR1 (and its aliases) */
        return (int32) ka_csr1_rd (ka);
    if (((pa - ROMBASE) < ROMSIZE) || ((pa - ROMBASE2) < ROMSIZE))
        return (((pa & (ROMSIZE - 1)) & ~3u) == SYSTYPE_OFS)? (int32) sys_systype: 0;
    if (((pa - EEPBASE) < EEPSIZE) || ((pa - EEPBASE2) < EEPSIZE)) {
        uint32 a = pa & (EEPSIZE - 1) & ~3u;
        return eep[a] | (eep[a + 1] << 8) | (eep[a + 2] << 16) | (eep[a + 3] << 24);
        }
    if ((pa - SSCBASE) < SSCSIZE)
        return ssc_reg_rd (&ka->ssc, (pa - SSCBASE) >> 2);
    if ((pa - NVRBASE) < NVRSIZE)
        return nvr[(pa - NVRBASE) >> 2];
    ka_bto (pa, FALSE);                                 /* nobody: timeout */
    return 0;
    }
if (xmi_rd (pa, &val))                                  /* XMI node space */
    return (int32) val;
switch (xbi_rd (pa, lnt, &ival)) {                      /* I/O adapter space */
    case XBI_OK:
        return ival;
    case XBI_RER:                                       /* nobody on the VAXBI */
        ka_rer (pa);
        return 0;
    default:                                            /* no adapter there */
        break;
        }
ka_noack (pa, lnt, FALSE);                              /* no XMI node answered */
return 0;
}

/* ReadRegU - read register space, unaligned: the longword (vax_sysdev.c) */

int32 ReadRegU (uint32 pa, int32 lnt)
{
return ReadReg (pa & ~03, L_LONG);
}

/* WriteReg - write register space

   Inputs:
        pa      =       physical address
        val     =       data to write, right justified in 32b longword
        lnt     =       length (BWLQ)
*/

void WriteReg (uint32 pa, int32 val, int32 lnt)
{
KA_CTX *ka = KA_CUR;

if (pa >= 0x20000000 && pa < PRIVEND) {                 /* private space */
    if ((pa - CSR1BASE) < CSR1SIZE) {                   /* CSR1: full longword */
        ka->csr1 = val & CSR1_RW;                       /* (3-49, item 1) */
        return;
        }
    if (((pa - ROMBASE) < ROMSIZE) || ((pa - ROMBASE2) < ROMSIZE)) {
        ka_bto (pa, TRUE);                              /* ROM: machine check (3-19) */
        return;
        }
    if (((pa - EEPBASE) < EEPSIZE) || ((pa - EEPBASE2) < EEPSIZE)) {
        uint32 a = (pa & (EEPSIZE - 1) & ~3u) |         /* a byte; the low address */
            ((ka->csr1 >> CSR1_V_EEWADR) & 3);          /* bits from CSR1 <9:8> */
        eep[a] = (uint8) (val & 0xFF);                  /* (3-19, data on DAL<7:0>) */
        return;
        }
    if ((pa - SSCBASE) < SSCSIZE) {
        ssc_reg_wr (&ka->ssc, (pa - SSCBASE) >> 2, val, lnt, (int32) pa);
        return;
        }
    if ((pa - NVRBASE) < NVRSIZE) {
        int32 rg = (pa - NVRBASE) >> 2;
        if (lnt < L_LONG) {                             /* byte or word: merge */
            int32 sc = (pa & 3) << 3;
            int32 mask = (lnt == L_WORD)? 0xFFFF: 0xFF;
            nvr[rg] = ((val & mask) << sc) | (nvr[rg] & ~(mask << sc));
            }
        else nvr[rg] = val;
        return;
        }
    if ((pa - IPIVBASE) < IVSIZE) {                     /* IP IVINTR */
        ka_ivintr (pa, FALSE);                          /* mask: address <15:0> */
        SET_IRQL;
        return;
        }
    if ((pa - WEIVBASE) < IVSIZE) {                     /* WE IVINTR */
        ka_ivintr (pa, TRUE);
        SET_IRQL;
        return;
        }
    ka_bto (pa, TRUE);                                  /* nobody: timeout */
    return;
    }
if (xmi_wr (pa, (uint32) val, lnt)) {                   /* XMI node space */
    SET_IRQL;
    return;
    }
if (xbi_wr (pa, val, lnt)) {                            /* I/O adapter space */
    SET_IRQL;
    return;
    }
ka_noack (pa, lnt, TRUE);                               /* no XMI node answered */
}

/* WriteRegU - write register space, unaligned (vax_sysdev.c) */

void WriteRegU (uint32 pa, int32 val, int32 lnt)
{
int32 sc = (pa & 03) << 3;
int32 dat = ReadReg (pa & ~03, L_LONG);

dat = (dat & ~(insert[lnt] << sc)) | ((val & insert[lnt]) << sc);
WriteReg (pa & ~03, dat, L_LONG);
}

/* Machine check: the CVAX frame (table 3-3), as on the KA655 */

int32 machine_check (int32 p1, int32 opc, int32 cc, int32 delta)
{
KA_CTX *ka = KA_CUR;
int32 i, st1, st2, p2, hsir, acc;

if (in_ie)                                              /* in exc? panic */
    ABORT (STOP_INIE);
if (p1 & 0x80)                                          /* mref? set v/p */
    p1 = p1 + mchk_ref;
p2 = mchk_va + 4;                                       /* save vap */
for (i = hsir = 0; i < 16; i++) {                       /* find hsir */
    if ((SISR >> i) & 1)
        hsir = i;
    }
st1 = ((((uint32) opc) & 0xFF) << 24) |
    (hsir << 16) |
    ((ka->cadr & 0xFF) << 8) |
    (ka->mser & 0xFF);
st2 = 0x00C07000 + (delta & 0xFF);
sim_debug (KADEB_ERR, &ka_dev, "machine check %02X, VA %08X, PC %08X\n", p1, p2, fault_PC);
cc = intexc (SCB_MCHK, cc, 0, IE_SVE);                  /* take exception */
acc = ACC_MASK (KERN);                                  /* in kernel mode */
in_ie = 1;
SP = SP - 20;                                           /* push 5 words */
Write (SP, 16, L_LONG, WA);                             /* # bytes */
Write (SP + 4, p1, L_LONG, WA);                         /* mcheck type */
Write (SP + 8, p2, L_LONG, WA);                         /* address */
Write (SP + 12, st1, L_LONG, WA);                       /* state 1 */
Write (SP + 16, st2, L_LONG, WA);                       /* state 2 */
in_ie = 0;
return cc;
}

/* Console entry: the KA62A saves PC and PSL in SAVPC and SAVPSL (3.3.8),
   the console program does the rest (vax6000_con.c) */

void ka_halt_save (int32 code, int32 cc)
{
KA_CTX *ka = KA_CUR;
int32 temp;

ka->conpc = PC;                                         /* save PC */
ka->conpsl = ((PSL | cc) & 0xFFFF00FF) | code;          /* PSL, param */
temp = (PSL >> PSL_V_CUR) & 0x7;                        /* get is'cur */
if (temp > 4)                                           /* invalid? */
    ka->conpsl = ka->conpsl | CON_BADPSL;
if (mapen)                                              /* mapping on? */
    ka->conpsl = ka->conpsl | CON_MAPON;
}

int32 ka_cur_node (void)                                /* the running CPU's node */
{
return KA_CUR->node;
}

int32 ka_cpu_node (int32 cpu)                           /* a CPU's XMI node */
{
return ka62a[cpu].node;
}

void ka_halt_save_cpu (int32 cpu, int32 code, int32 pc, int32 psl)  /* a */
{                                                       /* secondary's SAVPC, */
ka62a[cpu].conpc = pc;                                  /* SAVPSL */
ka62a[cpu].conpsl = (psl & 0xFFFF00FF) | code;
}

/* Build the device tables: the VAXBI nodes and the DWBUA's Unibus
   devices, then the XMI nodes (the KA62A, the MS62A modules, the DWMBAs);
   then the VAXBI configuration rules */

t_stat build_dib_tab (void)
{
t_stat r;
int32 c, i;
DEVICE *dptr;
DIB *dibp;

if (ka62a[0].node == 0) {                               /* before the first reset */
    for (c = 0; c < KA_NUM; c++)                        /* (the CPU's reset builds */
        ka_ctx_init (c);                                /* the table first) */
    }
init_nexus_tab ();                                      /* VAXBI nodes */
init_ubus_tab ();                                       /* Unibus (DWBUA) */
for (i = 0; (dptr = sim_devices[i]) != NULL; i++) {     /* loop thru dev */
    dibp = (DIB *) dptr->ctxt;                          /* get DIB */
    if ((dptr->flags & (DEV_NEXUS | DEV_UBUS)) &&       /* a VAXBI or Unibus */
        dibp && !(dptr->flags & DEV_DIS)) {             /* device, enabled? */
        if (dptr->flags & DEV_NEXUS)                    /* VAXBI node */
            r = build_nexus_tab (dptr, dibp);
        else r = build_ubus_tab (dptr, dibp);           /* Unibus device */
        if (r != SCPE_OK)
            return r;
        }
    }
xmi_init_tab ();                                        /* XMI nodes */
for (c = 0; c < KA_NCPU; c++) {                         /* the model's CPUs */
    ka62a[c].xn.name = sys_ka62b? "KA62B": "KA62A";     /* (also after RESTORE) */
    ka62a[c].xn.xdev = sys_ka62b?                       /* (the SAVE file has */
        ((KA62B_XREV << 16) | XDEV_KA62A): XDEV_KA62A;   /* only CPU 0's XDEV) */
    if ((r = xmi_add_node (&ka62a[c].xn, ka62a[c].node)) != SCPE_OK)
        return r;
    }
if ((r = mem_build_tab ()) != SCPE_OK)
    return r;
if ((r = xbi_build_tab ()) != SCPE_OK)                  /* DWMBAs */
    return r;
return bi_count_rules ("");
}

/* One KA62A context: its XMI node and its SSC */

static void ka_ctx_init (int32 c)
{
KA_CTX *ka = &ka62a[c];

ka->node = c + 1;                                       /* see above */
ka->xn.name = sys_ka62b? "KA62B": "KA62A";
ka->xn.dev = &ka_dev;
ka->xn.xber_impl = KA_XBER_IMPL;
ka->xn.cmdr = TRUE;
ka->xn.rd = &ka_xmi_rd;
ka->xn.wr = &ka_xmi_wr;
ka->xn.ctl = &ka_xmi_ctl;
ka->xn.nses = NULL;
ka->xn.ctx = ka;
ssc_ctx_init (&ka->ssc, &ka_dev, &ka_unit[2 * c],      /* each CPU's SSC has */
    SSCBASE, &ka_ssc_tmr_int, &ka_ssc_ipr_rd,           /* its own timer units */
    &ka_ssc_ipr_wr, NULL);                              /* (no ROM code runs) */
}

/* Power-up state of a KA62A after a successful self-test, as the
   console leaves it: XBER test bits clear, XBAD released, the boot
   processor marked in CSR2 */

static void ka_powerup (int32 c)
{
KA_CTX *ka = &ka62a[c];

ka->xn.xdev = sys_ka62b?                                 /* KA62A revision 0; */
    ((KA62B_XREV << 16) | XDEV_KA62A): XDEV_KA62A;       /* KA62B: type 8001 too */
ka->xn.xber = 0;
ka->xn.xfadr = 0;
ka->xgpr = 0;
ka->csr1 = 0;
ka->csr2 = CSR2_LOCKOUT | ((c == 0)? CSR2_BP: 0);
ka->cadr = CADR_MBO;
ka->mser = 0;
ka->memerr = 0;
ssc_ctx_powerup (&ka->ssc);
}

t_stat ka_reset (DEVICE *dptr)
{
int32 c;

for (c = 0; c < KA_NUM; c++)
    ka_ctx_init (c);
if (!ka_powered || (sim_switches & SWMASK ('P'))) {     /* powerup? */
    for (c = 0; c < KA_NUM; c++)
        ka_powerup (c);
    ka_powered = TRUE;
    }
for (c = 0; c < KA_NUM; c++) {                          /* SSC timers */
    ssc_ctx_reset (&ka62a[c].ssc);
    ka62a[c].memerr = 0;
    }
for (c = 0; c < KA_NUM; c++)                            /* IP IVINTRs */
    cpu_int_req[c][IPL_IPINT] = cpu_int_req[c][IPL_IPINT] & ~INT_IPINT;
sim_vm_cmd = vax6000_cmd;                               /* BOOT (vax6000_con.c) */
return SCPE_OK;
}

t_stat ka_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "KA62A / KA62B CPU module (KA)\n\n");
fprintf (st, "The KA device holds the registers of the KA62A CPU module (KA62B on the\n");
fprintf (st, "VAX 6300) that are not VAX architecture: CSR1, CSR2, the XMI registers of\n");
fprintf (st, "the CPU's node (XDEV, XBER, XFADR, XGPR), SYSTYPE, the CVAX's CADR, MSER,\n");
fprintf (st, "SAVPC and SAVPSL, and the SSC (configuration, bus timeout, console select,\n");
fprintf (st, "two timers) of CPU 0, the boot processor, XMI node 1.  The VAX 6220-6240\n");
fprintf (st, "and 6320-6340 (SET CPU MODEL=) have CPUs at XMI nodes 2-4 too; VMS starts\n");
fprintf (st, "them through the console communications area:\n\n");
fprintf (st, "   sim> SHOW KA CPUS                   each CPU: running or console mode\n\n");
fprintf (st, "SYSTYPE (2004 0004) gives the system type (<31:24> 02, the KA62A/B), the\n");
fprintf (st, "console revision (<23:16>), the series (<15:8>: 1 the 6000-200, 2 the\n");
fprintf (st, "6000-300; SET CPU MODEL sets it) and the license ID (<7:0>: 1 VAX,\n");
fprintf (st, "2 VAXserver); VMS names the CPU from it:\n\n");
fprintf (st, "   sim> DEPOSIT KA SYSTYPE 02400102    a VAXserver 6000-2n0\n\n");
fprintf (st, "A read of an address no XMI node answers is a machine check (code 80, or\n");
fprintf (st, "81 for a PTE, SCB or PCB reference) with CNAK in XBER and the address in\n");
fprintf (st, "XFADR; a write sets CNAK and requests a hard error interrupt (IPL 1D, SCB\n");
fprintf (st, "vector 60).  A private-space address nobody answers is an SSC bus timeout\n");
fprintf (st, "(machine check 80 or 82).\n\n");
fprintf (st, "Console halts, BOOT and restarts: HELP CPU.\n\n");
fprint_set_help (st, dptr);
fprint_show_help (st, dptr);
fprint_reg_help (st, dptr);
return SCPE_OK;
}

const char *ka_description (DEVICE *dptr)
{
return "KA62A CPU module (CSRs, XMI registers, SSC)";
}

/* NVR: the SSC's 1 KB battery RAM (as on the KA655) */

t_stat nvr_ex (t_value *vptr, t_addr exta, UNIT *uptr, int32 sw)
{
uint32 addr = (uint32) exta;

if ((vptr == NULL) || (addr & 03))
    return SCPE_ARG;
if (addr >= NVRSIZE)
    return SCPE_NXM;
*vptr = nvr[addr >> 2];
return SCPE_OK;
}

t_stat nvr_dep (t_value val, t_addr exta, UNIT *uptr, int32 sw)
{
uint32 addr = (uint32) exta;

if (addr & 03)
    return SCPE_ARG;
if (addr >= NVRSIZE)
    return SCPE_NXM;
nvr[addr >> 2] = (uint32) val;
return SCPE_OK;
}

t_stat nvr_reset (DEVICE *dptr)
{
if (nvr == NULL) {
    nvr = (uint32 *) calloc (NVRSIZE >> 2, sizeof (uint32));
    nvr_unit.filebuf = nvr;
    }
if (nvr == NULL)
    return SCPE_MEM;
return SCPE_OK;
}

t_stat nvr_attach (UNIT *uptr, CONST char *cptr)
{
t_stat r;

uptr->flags = uptr->flags | (UNIT_ATTABLE | UNIT_BUFABLE);
r = attach_unit (uptr, cptr);
if (r != SCPE_OK)
    uptr->flags = uptr->flags & ~(UNIT_ATTABLE | UNIT_BUFABLE);
else uptr->hwmark = (uint32) uptr->capac;
return r;
}

t_stat nvr_detach (UNIT *uptr)
{
t_stat r;

r = detach_unit (uptr);
if ((uptr->flags & UNIT_ATT) == 0)
    uptr->flags = uptr->flags & ~(UNIT_ATTABLE | UNIT_BUFABLE);
return r;
}

t_stat nvr_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "SSC battery RAM (NVR)\n\n");
fprintf (st, "The NVR is the 1 KB battery-backed RAM in the KA62A's SSC (2014 0400).  It\n");
fprintf (st, "is cleared when the simulator starts and saved and restored with the\n");
fprintf (st, "other memory; it can be attached to a file to keep it between runs:\n\n");
fprintf (st, "   sim> ATTACH NVR ka62a_nvr.bin\n");
return SCPE_OK;
}

const char *nvr_description (DEVICE *dptr)
{
return "SSC battery RAM";
}

/* EEPROM: 32 KB, byte wide (3-19): read with any length, written one byte
   at a time with the byte address's low bits from CSR1 <9:8> */

t_stat eep_ex (t_value *vptr, t_addr exta, UNIT *uptr, int32 sw)
{
if (vptr == NULL)
    return SCPE_ARG;
if ((uint32) exta >= EEPSIZE)
    return SCPE_NXM;
*vptr = eep[exta];
return SCPE_OK;
}

t_stat eep_dep (t_value val, t_addr exta, UNIT *uptr, int32 sw)
{
if ((uint32) exta >= EEPSIZE)
    return SCPE_NXM;
eep[exta] = (uint8) val;
return SCPE_OK;
}

t_stat eep_reset (DEVICE *dptr)
{
if (eep == NULL) {
    eep = (uint8 *) calloc (EEPSIZE, sizeof (uint8));
    eep_unit.filebuf = eep;
    }
if (eep == NULL)
    return SCPE_MEM;
return SCPE_OK;
}

t_stat eep_attach (UNIT *uptr, CONST char *cptr)
{
t_stat r;

uptr->flags = uptr->flags | (UNIT_ATTABLE | UNIT_BUFABLE);
r = attach_unit (uptr, cptr);
if (r != SCPE_OK)
    uptr->flags = uptr->flags & ~(UNIT_ATTABLE | UNIT_BUFABLE);
else uptr->hwmark = (uint32) uptr->capac;
return r;
}

t_stat eep_detach (UNIT *uptr)
{
t_stat r;

r = detach_unit (uptr);
if ((uptr->flags & UNIT_ATT) == 0)
    uptr->flags = uptr->flags & ~(UNIT_ATTABLE | UNIT_BUFABLE);
return r;
}

t_stat eep_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "KA62A EEPROM (EEPROM)\n\n");
fprintf (st, "The EEPROM holds 32 KB of console parameters and ROM patches (2008 0000).\n");
fprintf (st, "It is cleared when the simulator starts and saved and restored with the\n");
fprintf (st, "other memory; it can be attached to a file to keep it between runs:\n\n");
fprintf (st, "   sim> ATTACH EEPROM ka62a_eeprom.bin\n");
return SCPE_OK;
}

const char *eep_description (DEVICE *dptr)
{
return "KA62A EEPROM";
}

/* SHOW KA CPUS: each KA62A of the model (CPU 0 is the boot processor; its
   registers are the CPU device's) */

t_stat ka_show_cpus (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 c;

for (c = 0; c < KA_NCPU; c++) {
    int32 pc = (c == 0) ? PC : cpu_ctx[c].R[nPC];
    int32 psl = (c == 0) ? PSL : cpu_ctx[c].PSL;

    fprintf (st, "CPU %d  XMI node %X  %-12s PC %08X  PSL %08X  SAVPC %08X  SAVPSL %08X\n",
             c, ka62a[c].node, cpu_mp_run[c] ? "running" : "console mode",
             pc, psl, ka62a[c].conpc, ka62a[c].conpsl);
    }
return SCPE_OK;
}

/* CPU model */

t_stat cpu_set_model (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
static const char *names[] = { "6210", "6220", "6230", "6240",
                               "6310", "6320", "6330", "6340" };
int32 m, c;

if (cptr == NULL)
    return SCPE_ARG;
for (m = 0; m < 2 * KA_NUM; m++) {
    if (strcmp (cptr, names[m]) == 0)
        break;
    }
if (m >= 2 * KA_NUM)
    return sim_messagef (SCPE_ARG, "MODEL=6210-6240 (KA62As) or 6310-6340 (KA62Bs); the last digit is the number of CPUs\n");
sys_model = m % KA_NUM;
sys_ka62b = m / KA_NUM;
sys_systype = (sys_systype & ~SYSTYPE_SERIES) |          /* VMS: 6000-200 or -300 */
    (sys_ka62b? SYSTYPE_6300: SYSTYPE_6200);
for (c = 0; c < KA_NUM; c++) {                          /* module names and */
    ka62a[c].xn.name = sys_ka62b? "KA62B": "KA62A";     /* XDEV revisions (not */
    ka62a[c].xn.xdev = sys_ka62b?                       /* changed by a reset) */
        ((KA62B_XREV << 16) | XDEV_KA62A): XDEV_KA62A;
    }
reset_all (0);                                          /* the CPU nodes, halted */
return SCPE_OK;
}

t_stat cpu_print_model (FILE *st)
{
fprintf (st, "VAX 6%d%d0", sys_ka62b? 3: 2, KA_NCPU);
return SCPE_OK;
}

t_stat cpu_model_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "Initial memory size is 64MB (two MS62A modules of 32MB).\n\n");
fprintf (st, "Models: SET CPU MODEL=6210-6240 (KA62A) or 6310-6340 (KA62B: XDEV\n");
fprintf (st, "revision 8002, SYSTYPE series 2, VMS shows \"VAX 6000-3n0\"); the last\n");
fprintf (st, "digit is the number of CPUs (XMI nodes 1-4).  The CPUs take turns on the\n");
fprintf (st, "host, CPU register QUANTUM instructions at a time; SHOW KA CPUS shows\n");
fprintf (st, "them.\n\n");
fprintf (st, "I/O: up to four VAXBIs, each behind a DWMBA (HELP XBI).  VAXBI options:\n");
fprintf (st, "KDB50 (KDB), DMB32 (DMB), DEBNA (ET), KLESI-B (TB) and the DWBUA (UBA)\n");
fprintf (st, "with the Unibus devices behind it (RQ, RQB-RQD, TQ, TS, RL, HK, RK, RY,\n");
fprintf (st, "DZ, VH, DMF, LPT, CR, DT, TDC, XU, XUB, DMC, DMP, DUP, CH, UW); SET dev\n");
fprintf (st, "BI=b and NODE=n place a VAXBI device, SHOW XBI NODES lists them.\n\n");
return con_help (st);
}
