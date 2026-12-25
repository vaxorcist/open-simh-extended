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

   23-Dec-2026  Ulli    build_dib_tab: VAXBI 0's DWMBA/B node only while
                        VAXBI 0 is there (a VAXBI device on it, XBI)
   23-Dec-2026  Ulli    DEMNA: its XMI INTR in eval_int and get_vector, its
                        XMI node in build_dib_tab (vax_demna.c)
   23-Dec-2026  Ulli    A plain SHOW KA shows the model and which CPU's SSC
                        timer each unit is (it showed empty unit lines)
   22-Dec-2026  Ulli    KDM70s: their XMI INTRs in eval_int and get_vector
                        (kdm_int_levels, kdm_vector) and their XMI nodes in
                        build_dib_tab (kdm_build_tab; pdp11_rq.c)
   22-Dec-2026  Ulli    VAX 6510-6560 (KA65A) and 6610-6660 (KA66A, the NVAX
                        part in vax6000_ka66.c): XMI-2 node registers, KA65A
                        DAL registers and MAXMI RAM, E-space PCERR/XFAER0,
                        layout again after RESTORE (known issue 229), more
                        CPU 0 registers in SAVE files
   22-Dec-2026  Ulli    FV64A vector processors: SET CPU VECTOR=0|1|2, the
                        processors' XMI nodes (ka_lay_cpu, ka_lay_vec,
                        ka_proc_node), ACCS<0>, the vector IPRs 90-9F to
                        vax_vector.c, vec_ok (docs/VAX6000_vector_design.md)
   22-Dec-2026  Ulli    VAX 6350, 6360, 6450, 6460: five or six KA62Bs or
                        KA64As (EK-624EA-MG-001), model table, register
                        MODEL three bits wide; SET CPU MODEL and SET CPU nnM
                        check the memory slots left beside the CPUs
   22-Dec-2026  Ulli    Phase 8: VAX 6410-6440 (KA64A, Rigel): SID 0B, XDEV 0007
                        8082, CREGWE, RCSR, RSSC, Rigel IPRs, Rigel machine
                        check frame, EEPROM table header (VMS data area)
   22-Dec-2026  Ulli    Phase 8: VAX 6310-6340 (KA62B: XDEV revision 8002,
                        SYSTYPE <15:8> 2), registers MODEL and KA62B
   22-Dec-2026  Ulli    Phase 6: HELP CPU names the VAXBI and Unibus options
   24-Dec-2026  Ulli    SAVE/RESTORE of every CPU's KA state (hidden C_
                        registers): before, only CPU 0's was saved and a
                        restored SMP VMS bug-checked (CPUSANITY)
   23-Dec-2026  Ulli    MP=PROCESSES (vax_mp.c, docs/SIMH_MP_processes_
                        design.md): the CPUs' own interrupt requests
                        (cpu_int_rp), MEMERR and the secondaries' ICCS are
                        shared by the CPU processes; a CPU process does its
                        own private space (CSR1, ROM, SSC, the IP IVINTR
                        window, the KA65A's DAL registers) and leaves the
                        rest to the primary; the primary publishes the XMI
                        INTR levels of the DWMBAs, KDM70s and DEMNAs for
                        each CPU (ka_xl) and answers their IDENTs (MP_CALL);
                        the console IPRs, TODR and SAVPC/SAVPSL of a
                        secondary go to the primary; a secondary's SSC
                        timers, SSC, CSR1, CADR, MSER and KA64A/KA65A
                        registers stay with its process; the KA66A (6600)
                        too (24-Dec-2026, ka66_mp_local, ka66_mp_setup)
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
   1-4; context 0 is the boot processor); the VAX 6310-6360 and 6410-6460
   one to six KA62Bs or KA64As (contexts 0-5, XMI nodes 1-6).  The CPU core keeps the running
   CPU's architectural state (vax_cpu.c, VAX_MP); this file keeps the
   module's state per CPU in a KA_CTX.  CPUs 1-5 have no console line:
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

/* KA65A DAL registers and MAXMI RAM (E100 0000 = 2100 0000 in 30-bit mode) */

#define KA65_DALBASE    0x21000000                      /* DCSR */
#define KA65_MAXMI_OFS  0x8000                          /* MAXMI RAM */
#define KA65_MAXMI_SIZE 0x2000                          /* 8 KB */

/* SYSTYPE (3-72) */

#define SYSTYPE_KA62A   0x02000000                      /* <31:24> = 02 */
#define KA62B_XREV      0x8002                          /* KA62B XDEV revision, as in */
                                                        /* EK-620AC-OM-003 examples */
#define SYSTYPE_SERIES  0x0000FF00                      /* <15:8>: VMS's series */
#define SYSTYPE_6200    0x00000100                      /* 6000-200 (KA62A) */
#define SYSTYPE_6300    0x00000200                      /* 6000-300 (KA62B) */
#define SYSTYPE_6400    0x00000100                      /* 6000-400 (KA64A): VMS's */
                                                        /* SYSLOA9RR names the CPU */
                                                        /* from SID, not from <15:8> */
#define XDEV_KA64A      0x8082                          /* KA64A device type and */
#define KA64A_XREV      0x0007                          /* revision (EK-624EA-MG-001) */
#define RIGEL_SID       (11 << 24)                      /* SID <31:24>: Rigel */
#define RIGEL_UREV      1                               /* microcode revision */
#define XDEV_KA65A      0x8080                          /* KA65A device type */
#define KA65A_XREV      0x0006                          /* and revision (SHOW */
                                                        /* CONFIGURATION examples) */
#define MARIAH_SID      (0x12 << 24)                    /* SID <31:24>: KA65A (VMS */
                                                        /* V5.5 SYSBOOT: type 12 */
                                                        /* loads SYSLOA1202) */
#define XDEV_KA66A      0x8087                          /* KA66A device type and */
#define KA66A_XREV      0x0006                          /* revision (examples) */
#define MARIAH_UREV     3                               /* microcode revision (VMS: */
                                                        /* above 2 sets a flag) */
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
    int32       node;                                   /* XMI node ID */
    uint32      creg;                                   /* KA64A: CREGWE (2000 0000) */
    uint32      rcsr;                                   /* KA64A: RCSR (node + 10) */
    uint32      accs;                                   /* KA64A: ACCS (IPR 28) */
    uint32      cipr[16];                               /* KA64A: cache IPRs 70-7F */
    uint32      nscsr;                                  /* KA65A: NSCSR (node + 1C) */
    uint32      xcr0;                                   /* KA65A: XCR0 (+ 24) */
    uint32      xfaer;                                  /* KA65A: XFAER0 (+ 2C) */
    uint32      xbeer;                                  /* KA65A: XBEER0 (+ 34) */
    uint32      dcsr;                                   /* KA65A: DCSR (2100 0000) */
    uint32      maxmi[KA65_MAXMI_SIZE >> 2];            /* KA65A: MAXMI RAM */
    } KA_CTX;

KA_CTX ka62a[KA_NUM];
extern int32 cur_cpu;                                   /* vax_cpu.c (VAX_MP) */
extern DEVICE xbi_dev;                                  /* DWMBAs (vax6000_xbi.c) */
extern t_bool cpu_mp_run[KA_NUM];
extern t_bool cpu_mp_stop (int32 cpu, int32 code);
extern void cpu_start (int32 cpu, uint32 addr);
#define KA_CUR          (&ka62a[cur_cpu])               /* the running CPU's */
#define CIR             cpu_int_rp[cur_cpu]             /* its own requests */

int32 cpu_int_req[KA_NUM][IPL_HLVL] = { { 0 } };                    /* the CPU's own requests, */
int32 (*cpu_int_rp)[IPL_HLVL] = cpu_int_req;            /* (through this pointer: shared */
                                                        /* by the CPU processes) */
int32 ka_memerr[KA_NUM] = { 0 };                        /* MEMERR request (IPL 1D) */
int32 ka_iccs[KA_NUM] = { 0 };                          /* ICCS <6> IE (CPUs 1-5; */
                                                        /* CPU 0: vax_stddev.c) */
int32 ka_xl[KA_NUM] = { 0 };                            /* XMI INTR levels for each */
                                                        /* CPU (MP=PROCESSES: the */
                                                        /* primary publishes them) */
int32 *ka_memerr_p = ka_memerr;                         /* (shared, MP=PROCESSES) */
int32 *ka_iccs_p = ka_iccs;
int32 *ka_xl_p = ka_xl;
#define KA_MEMERR(c)    ka_memerr_p[c]
#define KA_ICCS(c)      ka_iccs_p[c]
                                                        /* IPL 14-17 (int_req: DWBUA) */
int32 sys_model = MOD_6210;
int32 sys_ka62b = 0;                                    /* 1: KA62Bs (VAX 6300) */
int32 sys_ka64a = 0;                                    /* 1: KA64As (VAX 6400) */
                                                        /* or KA65As (6500) */
int32 sys_ka65a = 0;                                    /* 1: KA65As (VAX 6500) */
int32 sys_ka66a = 0;                                    /* 1: KA66As (VAX 6600, */
                                                        /* vax6000_ka66.c) */
extern t_bool ka66_ipr_rd (int32 rg, int32 *val);
extern t_bool ka66_ipr_wr (int32 rg, int32 val);
extern t_bool ka66_priv_rd (uint32 pa, int32 lnt, int32 *val);
extern t_bool ka66_priv_wr (uint32 pa, int32 val, int32 lnt);
extern void ka66_bus_err (uint32 pa, t_bool wr);
extern int32 ka66_mchk (int32 p1, int32 p2, int32 opc, int32 cc, int32 delta);
extern void ka66_reset (int32 c);
extern int32 ka66_mp_local (uint32 pa, t_bool wr);
extern void ka66_mp_setup (void);
extern uint32 ka66_ipr[KA_NUM][256];                    /* vax6000_ka66.c */
extern t_bool con_vmb_old_sid (void);                   /* vax6000_con.c */
extern t_bool con_vmb_old_rcsr (void);
int32 sys_nvec = 0;                                     /* FV64A vector processors */
static const char *ka_mod_name (void);
static uint32 ka_mod_xdev (void);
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
static void ka_vm_post (t_bool from_scp);
static uint32 ka_config_sig (void);
static uint32 ka_layout_sig = 0;                        /* configuration laid out */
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
    { DRDATAD (MODEL,   sys_model,           3, "number of CPUs - 1 (SET CPU MODEL)"), REG_HRO },
    { FLDATAD (KA62B,   sys_ka62b,  0,          "KA62B CPUs, VAX 6300 (SET CPU MODEL)"), REG_HRO },
    { FLDATAD (KA64A,   sys_ka64a,  0,          "KA64A CPUs, VAX 6400 (SET CPU MODEL)"), REG_HRO },
    { FLDATAD (KA65A,   sys_ka65a,  0,          "KA65A CPUs, VAX 6500 (SET CPU MODEL)"), REG_HRO },
    { FLDATAD (KA66A,   sys_ka66a,  0,          "KA66A CPUs, VAX 6600 (SET CPU MODEL)"), REG_HRO },
    { DRDATAD (NVEC,    sys_nvec,            2, "FV64A vector processors (SET CPU VECTOR)"), REG_HRO },
    { HRDATAD (CADR,    ka62a[0].cadr,       8, "cache disable register") },
    { HRDATAD (MSER,    ka62a[0].mser,       8, "memory system error register") },
    { HRDATAD (SAVPC,   ka62a[0].conpc,     32, "PC at console halt") },
    { HRDATAD (SAVPSL,  ka62a[0].conpsl,    32, "PSL at console halt") },
    { FLDATAD (MEMERRINT, ka_memerr[0],   0, "hard error (MEMERR) interrupt request, IPL 1D") },
    { HRDATAD (NODE,    ka62a[0].node,       4, "XMI node ID"), REG_RO },
    { HRDATAD (ACCS,    ka62a[0].accs,      32, "KA64A/KA65A accelerator control/status (IPR 28)") },
    { BRDATAD (CIPR,    ka62a[0].cipr,  16, 32, 16, "KA64A/KA65A cache IPRs 70-7F") },
    { HRDATAD (NSCSR,   ka62a[0].nscsr,     32, "KA65A/KA66A NSCSR0 (node + 1C)") },
    { HRDATAD (XCR0,    ka62a[0].xcr0,      32, "KA65A/KA66A XCR0 (node + 24)") },
    { HRDATAD (XFAER0,  ka62a[0].xfaer,     32, "KA65A/KA66A XFAER0 (node + 2C)") },
    { HRDATAD (XBEER0,  ka62a[0].xbeer,     32, "KA65A/KA66A XBEER0 (node + 34)") },
    { HRDATAD (DCSR,    ka62a[0].dcsr,      32, "KA65A DAL diagnostic register (E100 0000)") },
    { BRDATAD (NIPR,    ka66_ipr[0],    16, 32, KA_NUM * 256, "KA66A NVAX IPRs 00-FF that the model keeps, per CPU"), REG_HRO },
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
    /* SAVE/RESTORE of every CPU (2026-12-24: before, only CPU 0's state was
       saved, and a restored SMP VMS bug-checked with CPUSANITY): hidden */
    { STRDATA (C_XDEV, ka62a[0].xn.xdev, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_XBER, ka62a[0].xn.xber, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_XFADR, ka62a[0].xn.xfadr, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_SBASE, ka62a[0].ssc.base, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_SCNF, ka62a[0].ssc.cnf, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_SBTO, ka62a[0].ssc.bto, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_SOTP, ka62a[0].ssc.otp, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_TCSR0, ka62a[0].ssc.tmr_csr[0], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_TIR0, ka62a[0].ssc.tmr_tir[0], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_TNIR0, ka62a[0].ssc.tmr_tnir[0], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_TIVR0, ka62a[0].ssc.tmr_tivr[0], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_TINST0, ka62a[0].ssc.tmr_inst[0], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_TTST0, ka62a[0].ssc.tmr_tstart[0], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_ADSM0, ka62a[0].ssc.adsm[0], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_ADSK0, ka62a[0].ssc.adsk[0], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_TCSR1, ka62a[0].ssc.tmr_csr[1], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_TIR1, ka62a[0].ssc.tmr_tir[1], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_TNIR1, ka62a[0].ssc.tmr_tnir[1], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_TIVR1, ka62a[0].ssc.tmr_tivr[1], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_TINST1, ka62a[0].ssc.tmr_inst[1], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_TTST1, ka62a[0].ssc.tmr_tstart[1], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_ADSM1, ka62a[0].ssc.adsm[1], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_ADSK1, ka62a[0].ssc.adsk[1], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CSR1, ka62a[0].csr1, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CSR2, ka62a[0].csr2, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_XGPR, ka62a[0].xgpr, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CADR, ka62a[0].cadr, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_MSER, ka62a[0].mser, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_SAVPC, ka62a[0].conpc, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_SAVPSL, ka62a[0].conpsl, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CREG, ka62a[0].creg, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_RCSR, ka62a[0].rcsr, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_ACCS, ka62a[0].accs, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_NSCSR, ka62a[0].nscsr, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_XCR0, ka62a[0].xcr0, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_XFAER, ka62a[0].xfaer, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_XBEER, ka62a[0].xbeer, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_DCSR, ka62a[0].dcsr, 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CIPR0, ka62a[0].cipr[0], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CIPR1, ka62a[0].cipr[1], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CIPR2, ka62a[0].cipr[2], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CIPR3, ka62a[0].cipr[3], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CIPR4, ka62a[0].cipr[4], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CIPR5, ka62a[0].cipr[5], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CIPR6, ka62a[0].cipr[6], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CIPR7, ka62a[0].cipr[7], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CIPR8, ka62a[0].cipr[8], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CIPR9, ka62a[0].cipr[9], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CIPRA, ka62a[0].cipr[10], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CIPRB, ka62a[0].cipr[11], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CIPRC, ka62a[0].cipr[12], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CIPRD, ka62a[0].cipr[13], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CIPRE, ka62a[0].cipr[14], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
    { STRDATA (C_CIPRF, ka62a[0].cipr[15], 16, 32, 0, KA_NUM, sizeof (KA_CTX), REG_HRO) },
#if (KA_NUM > 0)
    { BRDATA (C_TGST0, ka62a[0].ssc.tmr_gstart, 16, 64, SSC_NUM_TMR), REG_HRO },
    { BRDATA (C_MAXMI0, ka62a[0].maxmi, 16, 32, KA65_MAXMI_SIZE >> 2), REG_HRO },
#endif
#if (KA_NUM > 1)
    { BRDATA (C_TGST1, ka62a[1].ssc.tmr_gstart, 16, 64, SSC_NUM_TMR), REG_HRO },
    { BRDATA (C_MAXMI1, ka62a[1].maxmi, 16, 32, KA65_MAXMI_SIZE >> 2), REG_HRO },
#endif
#if (KA_NUM > 2)
    { BRDATA (C_TGST2, ka62a[2].ssc.tmr_gstart, 16, 64, SSC_NUM_TMR), REG_HRO },
    { BRDATA (C_MAXMI2, ka62a[2].maxmi, 16, 32, KA65_MAXMI_SIZE >> 2), REG_HRO },
#endif
#if (KA_NUM > 3)
    { BRDATA (C_TGST3, ka62a[3].ssc.tmr_gstart, 16, 64, SSC_NUM_TMR), REG_HRO },
    { BRDATA (C_MAXMI3, ka62a[3].maxmi, 16, 32, KA65_MAXMI_SIZE >> 2), REG_HRO },
#endif
#if (KA_NUM > 4)
    { BRDATA (C_TGST4, ka62a[4].ssc.tmr_gstart, 16, 64, SSC_NUM_TMR), REG_HRO },
    { BRDATA (C_MAXMI4, ka62a[4].maxmi, 16, 32, KA65_MAXMI_SIZE >> 2), REG_HRO },
#endif
#if (KA_NUM > 5)
    { BRDATA (C_TGST5, ka62a[5].ssc.tmr_gstart, 16, 64, SSC_NUM_TMR), REG_HRO },
    { BRDATA (C_MAXMI5, ka62a[5].maxmi, 16, 32, KA65_MAXMI_SIZE >> 2), REG_HRO },
#endif
    { BRDATA (C_ICCS, ka_iccs, 16, 32, KA_NUM), REG_HRO },
    { BRDATA (C_MEMERR, ka_memerr, 16, 32, KA_NUM), REG_HRO },
    { BRDATA (C_INTREQ, (int32 *) cpu_int_req, 16, 32, KA_NUM * IPL_HLVL), REG_HRO },
    { NULL }
    };

t_stat ka_show_cpus (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
t_stat ka_show_model (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
t_stat ka_show_timer (FILE *st, UNIT *uptr, int32 val, CONST void *desc);

MTAB ka_mod[] = {
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "CPUS", NULL, NULL, &ka_show_cpus, NULL,
      "Display the CPUs: node, running or console mode, PC, PSL" },
    { MTAB_XTD|MTAB_VDV, 0, "", NULL, NULL, &ka_show_model, NULL,
      NULL },                                           /* plain SHOW KA: model */
    { MTAB_XTD|MTAB_VUN, 0, "TIMER", NULL, NULL, &ka_show_timer, NULL,
      "Display which CPU's SSC timer the unit is" },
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
    { MTAB_XTD|MTAB_VDV, 0, "ADDRESS", NULL, NULL, &show_mapped_addr, (void *) EEPBASE_62A, "Display base address" },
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
                sources of the same level; then those of the KDM70s whose
                register +48 names this CPU (pdp11_rq.c)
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
if ((ipl < IPL_MEMERR) && KA_MEMERR (cur_cpu))          /* hard error */
    return IPL_MEMERR;
if (mp_self != 0)                                       /* a CPU process: the levels */
    xl = ka_xl_p[cur_cpu];                              /* the primary publishes */
else {
    uba_eval_int ();                                    /* DWBUA requests */
    xl = xbi_int_levels (ka->node) |                    /* XMI INTRs of the DWMBAs */
         kdm_int_levels (ka->node) |                    /* the KDM70s */
         ex_int_levels (ka->node);                      /* and the DEMNA */
    }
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
    KA_MEMERR (cur_cpu) = 0;
    return SCB_MEMERR;
    }
if ((lvl > IPL_HMAX) || (lvl < IPL_HMIN))               /* error req lvl? */
    ABORT (STOP_UIPL);                                  /* unknown intr */
if ((l == IPL_IPINT) && (CIR[l] & INT_IPINT)) {     /* IP IVINTR */
    KA_ICLR (cur_cpu, l, INT_IPINT);
    return SCB_IPINT;
    }
if ((l == IPL_CLK) && (CIR[l] & INT_CLK)) {         /* interval timer */
    KA_ICLR (cur_cpu, l, INT_CLK);
    return SCB_INTTIM;
    }
if ((l == IPL_TTI) && (CIR[l] & INT_TTI)) {         /* console input */
    KA_ICLR (cur_cpu, l, INT_TTI);
    return SCB_TTI;
    }
if ((l == IPL_TTO) && (CIR[l] & INT_TTO)) {         /* console output */
    KA_ICLR (cur_cpu, l, INT_TTO);
    return SCB_TTO;
    }
if ((l == IPL_TMR0) && (CIR[l] & INT_TMR0)) {       /* SSC timer 0 */
    KA_ICLR (cur_cpu, l, INT_TMR0);
    return tmr0_inta ();
    }
if ((l == IPL_TMR1) && (CIR[l] & INT_TMR1)) {       /* SSC timer 1 */
    KA_ICLR (cur_cpu, l, INT_TMR1);
    return tmr1_inta ();
    }
if (mp_self != 0)                                       /* a CPU process: the IDENT */
    return mp_io (MP_CALL, l, 0, L_LONG);               /* in the primary (ka_mp_call) */
if (xbi_int_levels (ka->node) & (1 << l))               /* a DWMBA's XMI INTR */
    return xbi_vector (ka->node, l);
if (kdm_int_levels (ka->node) & (1 << l))               /* a KDM70's XMI INTR */
    return kdm_vector (ka->node, l);
if (ex_int_levels (ka->node) & (1 << l))                /* the DEMNA's XMI INTR */
    return ex_vector (ka->node, l);
return 0;                                               /* passive release */
}

/* PCSTS (IPR 7F): VMS V5.5 writes 8, E and E8 to it and, for a read
   NO ACK or read error response, expects bit 11 set with the failing
   physical address in PCERR (IPR 7E), equal to XFADR <29:0> (SYSLOA9RR's
   machine check analysis).  So <12:5> are taken as error bits (write 1
   to clear), <0>, <3>, <4> as R/W, <2:1> as actions that read 0; there is
   no register-level KA64A manual to check this against. */

#define MT_PCERR        0x7E
#define MT_PCSTS        0x7F
#define PCSTS_W1C       0x00001FE0
#define PCSTS_RW        0x00000019
#define PCSTS_BUSERR    0x00000800                      /* bus error (DAL) */

/* KA64A internal processor registers (EK-624EA-MG-001 table 4-11) that
   differ from the KA62A's: SID (Rigel), ACCS, the backup and primary cache
   registers 70-7F (kept and returned; there is no cache model), MCESR,
   TBTAG and TBDATA (write only, no effect); the KA62A's CADR (25) and MSER
   (27) are reserved there.  The vector registers 90-9F belong to an FV64A,
   which the model does not have: they read 0 like a reserved register.
   TRUE when the register was handled here. */

static t_bool ka64_ipr_rd (KA_CTX *ka, int32 rg, int32 *val)
{
if ((rg >= MT_VPSR) && (rg <= MT_VIDHI) &&              /* vector IPRs of an */
    vec_ipr_rd (rg, val))                               /* attached FV64A */
    return TRUE;
if ((rg >= 0x70) && (rg <= 0x7F)) {                     /* cache registers */
    *val = (int32) ka->cipr[rg - 0x70];
    return TRUE;
    }
switch (rg) {

    case MT_SID:                                        /* Rigel, Mariah */
        *val = (sys_ka65a && !con_vmb_old_sid ())?      /* (the built-in VMB */
            (MARIAH_SID | MARIAH_UREV): (RIGEL_SID | RIGEL_UREV); /* sees Rigel) */
        return TRUE;

    case 0x28:                                          /* ACCS */
        *val = (int32) ka->accs;
        return TRUE;

    case 0x25:                                          /* reserved (CVAX CADR) */
    case 0x26:                                          /* MCESR: write only */
    case 0x27:                                          /* reserved (CVAX MSER) */
        *val = 0;
        return TRUE;
        }
return FALSE;
}

static t_bool ka64_ipr_wr (KA_CTX *ka, int32 rg, int32 val)
{
if ((rg >= MT_VPSR) && (rg <= MT_VIDHI) &&              /* vector IPRs of an */
    vec_ipr_wr (rg, val))                               /* attached FV64A */
    return TRUE;
if (rg == MT_PCSTS) {                                   /* PCSTS: error bits */
    ka->cipr[rg - 0x70] = (ka->cipr[rg - 0x70] &        /* <12:5> write 1 to */
        PCSTS_W1C & ~(uint32) val) | ((uint32) val & PCSTS_RW); /* clear */
    return TRUE;
    }
if ((rg >= 0x70) && (rg <= 0x7F)) {                     /* cache registers */
    ka->cipr[rg - 0x70] = (uint32) val;
    return TRUE;
    }
switch (rg) {

    case 0x28:                                          /* ACCS: <0> vector */
        ka->accs = (uint32) val;                        /* present only with */
        if (!vec_attached ((int32) (ka - ka62a)))       /* an FV64A */
            ka->accs = ka->accs & ~ACCS_VECTOR;
        return TRUE;

    case 0x25:                                          /* reserved */
    case 0x26:                                          /* MCESR */
    case 0x27:                                          /* reserved */
    case 0x2F:                                          /* TBTAG */
    case 0x3B:                                          /* TBDATA */
        return TRUE;
        }
return FALSE;
}

/* Read KA62A-specific IPRs (table 3-7): class 3 registers (not
   implemented) and class 5 ones (console storage: unpredictable) read 0 */

int32 ReadIPR (int32 rg)
{
KA_CTX *ka = KA_CUR;
int32 val;

if ((mp_self != 0) &&                                   /* a CPU process: the TODR */
    ((rg == MT_TODR) || (rg == MT_CONPC) || (rg == MT_CONPSL))) /* and the console's */
    return mp_io (MP_RIPR, rg, 0, L_LONG);              /* registers: the primary */
if ((cur_cpu != 0) &&                                   /* CPUs 1-3: their own */
    ((rg == MT_ICCS) || (rg == MT_RXCS) ||              /* interval timer; no */
     (rg == MT_RXDB) || (rg == MT_TXCS))) {             /* console line (it is */
    val = (rg == MT_ICCS) ? KA_ICCS (cur_cpu) :         /* CPU 0's, CONSEL; */
        ((rg == MT_TXCS) ? CSR_DONE : 0);               /* transmitter ready) */
    sim_debug (KADEB_IPR, &ka_dev, "CPU %d: MFPR %02X -> %08X, PC %08X\n", cur_cpu, rg, val, fault_PC);
    return val;
    }
if (sys_ka66a && ka66_ipr_rd (rg, &val)) {              /* KA66A: NVAX IPRs */
    sim_debug (KADEB_IPR, &ka_dev, "MFPR %02X -> %08X, PC %08X\n", rg, val, fault_PC);
    return val;
    }
if (sys_ka64a && ka64_ipr_rd (ka, rg, &val)) {          /* KA64A's own IPRs */
    sim_debug (KADEB_IPR, &ka_dev, "MFPR %02X -> %08X, PC %08X\n", rg, val, fault_PC);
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

if ((mp_self != 0) &&                                   /* a CPU process: the TODR, */
    ((rg == MT_TODR) || (rg == MT_TXDB))) {             /* the console: the primary */
    mp_io (MP_WIPR, rg, val, L_LONG);
    return;
    }
sim_debug (KADEB_IPR, &ka_dev, "MTPR %02X <- %08X, PC %08X\n", rg, val, fault_PC);
if (cur_cpu != 0) {                                     /* CPUs 1-3 */
    if (rg == MT_ICCS) {                                /* interval timer: IE */
        if ((val & CSR_IE) == 0)
            KA_ICLR (cur_cpu, IPL_CLK, INT_CLK);
        KA_ICCS (cur_cpu) = val & CSR_IE;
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
if (sys_ka66a && ka66_ipr_wr (rg, val)) {               /* KA66A: NVAX IPRs */
    sim_debug (KADEB_IPR, &ka_dev, "MTPR %02X <- %08X, PC %08X\n", rg, val, fault_PC);
    return;
    }
if (sys_ka64a && ka64_ipr_wr (ka, rg, val))              /* KA64A's own IPRs */
    return;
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
    KA_ISET (c, IPL_TMR0, bit);
else KA_ICLR (c, IPL_TMR0, bit);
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

/* The KA65A's XMI-2 node registers (EK-650EA-HR-001 table 4-4):
   NSCSR0 (+ 1C: MCAREV <3:0>, WS <4>, BP <5>, BPD <6>, DHOD <10:7>),
   XCR0 (+ 24), XFAER0 (+ 2C), XBEER0 (+ 34), WFADR0/1 (+ 40, + 44);
   no RCSR at + 10.  There is no cache and no writeback, so the error
   extension registers only keep what software writes (their error bits
   are write 1 to clear: they never get set) and WFADR0/1 read 0. */

#define NSCSR_MCAREV    0x00000001                      /* MCA revision (guessed) */
#define NSCSR_WS        0x00000010                      /* warm start */
#define NSCSR_BP        0x00000020                      /* boot processor */
#define NSCSR_RW        0x000007D0                      /* DHOD, BPD, WS */

static t_bool ka65_xmi_rd (KA_CTX *ka, uint32 ofs, uint32 *val)
{
switch (ofs) {

    case 0x1C:                                          /* NSCSR0 */
        *val = (ka->nscsr & NSCSR_RW) | NSCSR_MCAREV |
            ((ka == &ka62a[0])? NSCSR_BP: 0);
        return TRUE;

    case 0x24:                                          /* XCR0 */
        *val = ka->xcr0;
        return TRUE;

    case 0x2C:                                          /* XFAER0 */
        *val = ka->xfaer;
        return TRUE;

    case 0x34:                                          /* XBEER0 */
        *val = ka->xbeer;
        return TRUE;

    case 0x40:                                          /* WFADR0 */
    case 0x44:                                          /* WFADR1 */
        *val = 0;
        return TRUE;
        }
return FALSE;
}

static t_bool ka65_xmi_wr (KA_CTX *ka, uint32 ofs, uint32 val)
{
switch (ofs) {

    case 0x1C:                                          /* NSCSR0 */
        ka->nscsr = val & NSCSR_RW;
        return TRUE;

    case 0x24:                                          /* XCR0 */
        ka->xcr0 = val;
        return TRUE;

    case 0x2C:                                          /* XFAER0 */
        ka->xfaer = val;
        return TRUE;

    case 0x34:                                          /* XBEER0: error bits */
        ka->xbeer = ka->xbeer & ~val;                   /* write 1 to clear */
        return TRUE;

    case 0x40:                                          /* WFADR0/1: read only */
    case 0x44:
        return TRUE;
        }
return FALSE;
}

/* The KA62A's node registers beyond XDEV/XBER/XFADR (table 3-10) */

static t_bool ka_xmi_rd (XMI_NODE *xn, uint32 ofs, uint32 *val)
{
KA_CTX *ka = (KA_CTX *) xn->ctx;

if (SYS_XMI2) {                                         /* KA65A, KA66A: XMI-2 */
    if (ofs == 0x0C) {
        *val = ka->xgpr;
        return TRUE;
        }
    if ((ofs == 0x10) && con_vmb_old_rcsr ()) {         /* the built-in VMB: */
        *val = ka->rcsr;                                /* the KA64A's RCSR */
        return TRUE;
        }
    return ka65_xmi_rd (ka, ofs, val);
    }
switch (ofs) {

    case 0x0C:                                          /* XGPR */
        *val = ka->xgpr;
        return TRUE;

    case 0x10:                                          /* CSR2 (KA64A: RCSR) */
        *val = sys_ka64a? ka->rcsr: ka->csr2;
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

if (SYS_XMI2) {                                         /* KA65A, KA66A: XMI-2 */
    if (ofs == 0x0C) {
        ka->xgpr = val;
        return TRUE;
        }
    if ((ofs == 0x10) && con_vmb_old_rcsr ()) {         /* the built-in VMB: */
        ka->rcsr = val;                                 /* the KA64A's RCSR */
        return TRUE;
        }
    return ka65_xmi_wr (ka, ofs, val);
    }
switch (ofs) {

    case 0x0C:                                          /* XGPR */
        ka->xgpr = val;
        return TRUE;

    case 0x10:                                          /* CSR2 (KA64A: RCSR) */
        if (sys_ka64a) {
            ka->rcsr = val;
            return TRUE;
            }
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
KA_MEMERR (c) = 0;
KA_ICCS (c) = 0;
memset (cpu_int_rp[c], 0, sizeof (cpu_int_rp[c]));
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
    if (cpu_mp_run[c] && (KA_ICCS (c) & CSR_IE))
        KA_ISET (c, IPL_CLK, INT_CLK);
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
        KA_MEMERR (c) = 1;
        }
    else {
        KA_ISET (c, IPL_IPINT, INT_IPINT);              /* IPL 16 on that CPU */
        cpu_mp_ipi (c);                                 /* delivered at once */
        }                                               /* (known issue 243) */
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

/* KA65A: the XMI-2 address of a 30-bit physical address (EK-600EA-TM-001
   2.2: in 30-bit mode the I/O space 2000 0000-3FFF FFFF is E000 0000-
   FFFF FFFF on the XMI-2).  VMS's SYSLOA1202 compares PCERR with the
   address it rebuilds from XFADR0 <29:0> (bit 29: I/O space, E000 0000)
   when it decides whether a machine check was an expected NO ACK. */

static uint32 ka65_xmi2_addr (uint32 pa)
{
if (SYS_XMI2 && (pa & 0x20000000))
    return pa | 0xE0000000;
return pa;
}

/* KA65A: XFAER0 of a failed transaction: the XMI command in <31:28>
   (VMS checks for a read: 1-3), the address extension <18:16> (zero in
   30-bit mode) */

static void ka65_xfaer (KA_CTX *ka, uint32 cmd)
{
if (SYS_XMI2)
    ka->xfaer = (cmd & 0xF) << 28;
}

/* KA64A: a failed read is a bus error on the Rigel's side: PCSTS <11>
   and the address in PCERR (see PCSTS above) */

static void ka64_bus_err (KA_CTX *ka, uint32 pa)
{
ka->cipr[MT_PCSTS - 0x70] = ka->cipr[MT_PCSTS - 0x70] | PCSTS_BUSERR;
ka->cipr[MT_PCERR - 0x70] = ka65_xmi2_addr (pa);
}

/* A read error response (a DWMBA's VAXBI read that nobody answered): RER
   with the failing command and address logged, and a machine check
   (3-108; the code is that of a read NO ACK) */

static void ka_rer (uint32 pa)
{
KA_CTX *ka = KA_CUR;

xmi_cmdr_err (&ka->xn, XBER_RER, XMI_CMD_READ, XMI_LEN_LONG, pa);
ka65_xfaer (ka, XMI_CMD_READ);
if (sys_ka66a)
    ka66_bus_err (pa, FALSE);
if (sys_ka64a)                                          /* KA64A: Rigel's view */
    ka64_bus_err (ka, pa);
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
ka65_xfaer (ka, wr? XMI_CMD_WMASK: XMI_CMD_READ);
if (sys_ka64a || sys_ka66a) {                           /* KA64A: a NO ACK also */
    ka->xn.xber = ka->xn.xber | XBER_TTO;               /* times out (VMS checks */
    if (!wr && sys_ka64a)                               /* both bits) */
        ka64_bus_err (ka, pa);
    if (sys_ka66a)
        ka66_bus_err (pa, wr);
    }
sim_debug (KADEB_ERR, &ka_dev, "NO ACK on %s of %08X, PC %08X\n",
           wr? "write": "read", pa, fault_PC);
if (wr) {
    KA_MEMERR (cur_cpu) = 1;
    SET_IRQL;
    }
else MACH_CHECK (MCHK_READ);
}

/* Private space nobody answers: the SSC's CDAL bus timeout */

static void ka_bto (uint32 pa, t_bool wr)
{
KA_CTX *ka = KA_CUR;

ka->ssc.bto = ka->ssc.bto | SSCBTO_BTO | SSCBTO_RWT;
if (sys_ka66a)                                          /* KA66A: no SSC */
    ka66_bus_err (pa, wr);
sim_debug (KADEB_ERR, &ka_dev, "bus timeout on %s of %08X, PC %08X\n",
           wr? "write": "read", pa, fault_PC);
MACH_CHECK (wr? MCHK_WRITE: MCHK_READ);
}

/* The KA65A's DAL registers and MAXMI RAM (EK-650EA-HR-001 table 4-3;
   I/O space E100 0000, 2100 0000 in 30-bit mode): DCSR at + 0 keeps what
   is written; FDAL0-3 at + 20, 28, 30, 38 (failing DAL data, set only by
   DAL errors, which the model does not have) read 0; the MAXMI RAM at
   + 8000-9FFF keeps what is written (VMS writes it during its start).
   TRUE when the address is one of them. */

static t_bool ka65_dal_rd (KA_CTX *ka, uint32 pa, int32 *val)
{
uint32 ofs = pa - KA65_DALBASE;

if (ofs < 0x40) {                                       /* DCSR, FDAL0-3 */
    *val = (ofs < 4)? (int32) ka->dcsr: 0;
    return TRUE;
    }
if ((ofs - KA65_MAXMI_OFS) < KA65_MAXMI_SIZE) {         /* MAXMI RAM */
    *val = (int32) ka->maxmi[(ofs - KA65_MAXMI_OFS) >> 2];
    return TRUE;
    }
return FALSE;
}

static t_bool ka65_dal_wr (KA_CTX *ka, uint32 pa, int32 val, int32 lnt)
{
uint32 ofs = pa - KA65_DALBASE;

if (ofs < 0x40) {                                       /* DCSR; FDALs: */
    if (ofs < 4)                                        /* read only */
        ka->dcsr = (uint32) val;
    return TRUE;
    }
if ((ofs - KA65_MAXMI_OFS) < KA65_MAXMI_SIZE) {         /* MAXMI RAM */
    uint32 *m = &ka->maxmi[(ofs - KA65_MAXMI_OFS) >> 2];
    if (lnt < L_LONG) {                                 /* byte or word: merge */
        int32 sc = (pa & 3) << 3;
        uint32 mask = ((lnt == L_WORD)? 0xFFFFu: 0xFFu) << sc;
        *m = (((uint32) val << sc) & mask) | (*m & ~mask);
        }
    else *m = (uint32) val;
    return TRUE;
    }
return FALSE;
}

/* The KA64A's RSSC (EK-624EA-MG-001 table 4-13) has the CVAX SSC's
   registers except: an input port at + 40 (the module's XMI node ID in
   <3:0>, as VMS reads it), the two timers at + 160..17C (CVAX SSC: + 100..
   11C) and an interval counter at + 1F8 (read as 0: the interval timer is
   the CPU's ICCS, as on the KA62A).  Register numbers (offset / 4) of the
   timers are moved to the CVAX SSC's for vax_ssc.c; the CVAX timer
   offsets are not decoded on the KA64A. */

#define RSSC_IPORT      (0x040 >> 2)                    /* input port */
#define RSSC_ICR        (0x1F8 >> 2)                    /* interval counter */

static int32 ka64_rssc_rg (int32 rg)
{
if ((rg >= (0x160 >> 2)) && (rg <= (0x17C >> 2)))       /* timers 0, 1 */
    return rg - (0x60 >> 2);
if ((rg >= (0x100 >> 2)) && (rg <= (0x11C >> 2)))       /* no CVAX timers */
    return 0x7F;                                        /* (unused number) */
return rg;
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
    if (sys_ka66a && ka66_priv_rd (pa, lnt, &ival))     /* KA66A's own */
        return ival;
    if ((pa - CSR1BASE) < CSR1SIZE)                     /* CSR1 (and its aliases); */
        return sys_ka64a? (int32) ka->creg:             /* KA64A: CREGWE */
            (int32) ka_csr1_rd (ka);
    if (!sys_ka66a &&                                   /* (KA66A: its own map) */
        (((pa - ROMBASE) < ROMSIZE) || ((pa - ROMBASE2) < ROMSIZE)))
        return ((((pa - ROMBASE) < ROMSIZE)? (pa - ROMBASE): (pa - ROMBASE2)) & ~3u) ==
            SYSTYPE_OFS? (int32) sys_systype: 0;
    if (((pa - EEPBASE) < EEPSIZE) || ((pa - EEPBASE2) < EEPSIZE)) {
        uint32 a = pa & (EEPSIZE - 1) & ~3u;
        return eep[a] | (eep[a + 1] << 8) | (eep[a + 2] << 16) | (eep[a + 3] << 24);
        }
    if ((pa - SSCBASE) < SSCSIZE) {
        int32 rg = (pa - SSCBASE) >> 2;
        if (sys_ka64a) {                                /* KA64A: the RSSC */
            if (rg == RSSC_IPORT)                       /* input port: the */
                return ka->node & 0xF;                  /* node ID <3:0> */
            if (rg == RSSC_ICR)                         /* interval counter */
                return 0;
            rg = ka64_rssc_rg (rg);
            }
        return ssc_reg_rd (&ka->ssc, rg);
        }
    if ((pa - NVRBASE) < NVRSIZE)
        return nvr[(pa - NVRBASE) >> 2];
    if (sys_ka65a && ka65_dal_rd (ka, pa, &ival))       /* KA65A: DCSR, FDALs, */
        return ival;                                    /* MAXMI RAM */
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
    if (sys_ka66a && ka66_priv_wr (pa, val, lnt))       /* KA66A's own */
        return;
    if ((pa - CSR1BASE) < CSR1SIZE) {                   /* CSR1: full longword */
        if (sys_ka64a)                                  /* KA64A: CREGWE */
            ka->creg = (uint32) val;
        else ka->csr1 = val & CSR1_RW;                  /* (3-49, item 1) */
        return;
        }
    if (!sys_ka66a &&                                   /* (KA66A: its own map) */
        (((pa - ROMBASE) < ROMSIZE) || ((pa - ROMBASE2) < ROMSIZE))) {
        ka_bto (pa, TRUE);                              /* ROM: machine check (3-19) */
        return;
        }
    if (((pa - EEPBASE) < EEPSIZE) || ((pa - EEPBASE2) < EEPSIZE)) {
        uint32 a = (pa & (EEPSIZE - 1) & ~3u) |         /* a byte; the low address */
            ((ka->csr1 >> CSR1_V_EEWADR) & 3);          /* bits from CSR1 <9:8> */
        if (sys_ka64a || sys_ka66a)                     /* KA64A: from data <9:8> */
            a = (pa & (EEPSIZE - 1) & ~3u) | ((val >> 8) & 3);
        eep[a] = (uint8) (val & 0xFF);                  /* (3-19, data on DAL<7:0>) */
        return;
        }
    if ((pa - SSCBASE) < SSCSIZE) {
        int32 rg = (pa - SSCBASE) >> 2;
        if (sys_ka64a) {                                /* KA64A: the RSSC */
            if ((rg == RSSC_IPORT) || (rg == RSSC_ICR)) /* input port, interval */
                return;                                 /* counter: read only */
            rg = ka64_rssc_rg (rg);
            }
        ssc_reg_wr (&ka->ssc, rg, val, lnt, (int32) pa);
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
    if (sys_ka65a && ka65_dal_wr (ka, pa, val, lnt))    /* KA65A: DCSR, MAXMI */
        return;                                         /* RAM */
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

/* KA64A machine check: the Rigel frame (EK-624EA-MG-001 table 4-9),
   byte count 18: code, VA, VIBA, interrupt state (ICCS <6> in <22>, SISR
   <15:1>), internal state (PC difference <31:24>, opcode <15:8>),
   internal register.  The CVAX codes of the common code map to Rigel's:
   a read error (80, 81) is 11 (DAL bus or data parity read error), a write
   error (82, 83) is 12. */

static int32 ka64_mchk (int32 p1, int32 p2, int32 opc, int32 cc, int32 delta)
{
int32 code, istate, sstate, acc;

if ((p1 & 0xFE) == MCHK_READ)                           /* read error */
    code = 0x11;
else if ((p1 & 0xF0) == 0x80)                           /* write error */
    code = 0x12;
else code = p1;
istate = ((iccs_rd () & 0x40) << 16) | (SISR & 0xFFFE);
sstate = ((delta & 0xFF) << 24) | ((((uint32) opc) & 0xFF) << 8);
sim_debug (KADEB_ERR, &ka_dev, "machine check %02X (Rigel %02X), VA %08X, PC %08X\n",
           p1, code, p2, fault_PC);
cc = intexc (SCB_MCHK, cc, 0, IE_SVE);                  /* take exception */
acc = ACC_MASK (KERN);                                  /* in kernel mode */
in_ie = 1;
SP = SP - 28;                                           /* push 7 words */
Write (SP, 0x18, L_LONG, WA);                           /* # bytes */
Write (SP + 4, code, L_LONG, WA);                       /* code */
Write (SP + 8, p2, L_LONG, WA);                         /* VA */
Write (SP + 12, fault_PC, L_LONG, WA);                  /* VIBA */
Write (SP + 16, istate, L_LONG, WA);                    /* interrupt state */
Write (SP + 20, sstate, L_LONG, WA);                    /* internal state */
Write (SP + 24, 0, L_LONG, WA);                         /* internal register */
in_ie = 0;
return cc;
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
if (sys_ka64a)                                          /* KA64A: Rigel frame */
    return ka64_mchk (p1, p2, opc, cc, delta);
if (sys_ka66a)                                          /* KA66A: NVAX frame */
    return ka66_mchk (p1, p2, opc, cc, delta);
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

/* XMI nodes of the processors (EK-640EB-TM-002 4.1, EK-624EA-MG-001):
   without vector processors CPU c is node c + 1; an FV64A takes the slot
   right after its KA64A.  One scalar/vector pair (VECTOR=1, up to four
   CPUs): the CPUs at 1 to n, the last one's FV64A at n + 1; two pairs
   (VECTOR=2, two CPUs): CPU 0 at 1 with its FV64A at 2, CPU 1 at 4 with
   its FV64A at 5. */

static int32 ka_lay_cpu (int32 c, int32 ncpu, int32 nvec)
{
if ((nvec == 2) && (c == 1))
    return 4;
return c + 1;
}

static int32 ka_lay_vec (int32 c, int32 ncpu, int32 nvec)  /* 0: none */
{
if (c >= ncpu)
    return 0;
if (nvec == 1)
    return (c == (ncpu - 1))? ncpu + 1: 0;
if (nvec == 2)
    return (c == 0)? 2: ((c == 1)? 5: 0);
return 0;
}

t_bool ka_proc_node (int32 node, int32 ncpu, int32 nvec) /* a processor's */
{                                                       /* node (CPU, FV64A)? */
int32 c;

for (c = 0; c < ncpu; c++) {
    if ((ka_lay_cpu (c, ncpu, nvec) == node) || (ka_lay_vec (c, ncpu, nvec) == node))
        return TRUE;
    }
return FALSE;
}

static const char *ka_vec_rule (int32 ncpu, int32 nvec, t_bool ka64a)  /* NULL */
{                                                       /* if allowed */
if (nvec == 0)
    return NULL;
if (!ka64a)
    return "Vector processors (FV64A) need KA64A or KA65A CPUs: SET CPU MODEL=64n0 or 65n0 first";
if ((nvec == 1) && (ncpu > 4))
    return "One scalar/vector pair allows up to four CPUs (6410-6440)";
if ((nvec == 2) && (ncpu != 2))
    return "Two scalar/vector pairs need two CPUs (6420)";
return NULL;
}

t_bool vec_ok (void)                                    /* vax_cpu.c: may the */
{                                                       /* running CPU issue */
return vec_attached (cur_cpu) &&                        /* vector instructions? */
    ((KA_CUR->accs & ACCS_VECTOR) != 0);
}

void ka_halt_save_cpu (int32 cpu, int32 code, int32 pc, int32 psl)  /* a */
{                                                       /* secondary's SAVPC, */
ka62a[cpu].conpc = pc;                                  /* SAVPSL */
ka62a[cpu].conpsl = (psl & 0xFFFF00FF) | code;
}

/* Build the device tables: the VAXBI nodes and the DWBUA's Unibus
   devices, then the XMI nodes (the KA62A, the MS62A modules, the DWMBAs,
   the KDM70s);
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
        if ((dptr == &xbi_dev) && !bi_present (0))      /* VAXBI 0's DWMBA/B: */
            continue;                                   /* not without VAXBI 0 */
        if (dptr->flags & DEV_NEXUS)                    /* VAXBI node */
            r = build_nexus_tab (dptr, dibp);
        else r = build_ubus_tab (dptr, dibp);           /* Unibus device */
        if (r != SCPE_OK)
            return r;
        }
    }
xmi_init_tab ();                                        /* XMI nodes */
for (c = 0; c < KA_NCPU; c++) {                         /* the model's CPUs */
    ka62a[c].xn.name = ka_mod_name ();                  /* (also after RESTORE: */
    ka62a[c].xn.xdev = ka_mod_xdev ();                  /* the SAVE file has only */
                                                        /* CPU 0's XDEV) */
    if ((r = xmi_add_node (&ka62a[c].xn, ka62a[c].node)) != SCPE_OK)
        return r;
    }
if ((r = mem_build_tab ()) != SCPE_OK)
    return r;
if ((r = xbi_build_tab ()) != SCPE_OK)                  /* DWMBAs */
    return r;
if ((r = kdm_build_tab ()) != SCPE_OK)                  /* KDM70s */
    return r;
if ((r = ex_build_tab ()) != SCPE_OK)                   /* DEMNA */
    return r;
return bi_count_rules ("");
}

/* One KA62A context: its XMI node and its SSC */

/* The CPU module of the model: name and XDEV (type and revision) */

static const char *ka_mod_name (void)
{
if (sys_ka65a)
    return "KA65A";
if (sys_ka66a)
    return "KA66A";
return sys_ka64a? "KA64A": (sys_ka62b? "KA62B": "KA62A");
}

static uint32 ka_mod_xdev (void)
{
if (sys_ka65a)                                          /* KA65A: 8080 */
    return (KA65A_XREV << 16) | XDEV_KA65A;
if (sys_ka66a)                                          /* KA66A: 8087 */
    return (KA66A_XREV << 16) | XDEV_KA66A;
if (sys_ka64a)                                          /* KA64A: 0007 8082 */
    return (KA64A_XREV << 16) | XDEV_KA64A;
return sys_ka62b?                                       /* KA62A revision 0; */
    ((KA62B_XREV << 16) | XDEV_KA62A): XDEV_KA62A;       /* KA62B: type 8001 too */
}

static void ka_ctx_init (int32 c)
{
KA_CTX *ka = &ka62a[c];

ka->node = ka_lay_cpu (c, KA_NCPU, sys_nvec);           /* see above */
ka->xn.name = ka_mod_name ();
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

ka->xn.xdev = ka_mod_xdev ();
ka->xn.xber = 0;
ka->xn.xfadr = 0;
ka->xgpr = 0;
ka->csr1 = 0;
ka->csr2 = CSR2_LOCKOUT | ((c == 0)? CSR2_BP: 0);
ka->cadr = CADR_MBO;
ka->creg = 0;
ka->rcsr = 0;
ka->nscsr = 0;
ka->xcr0 = 0;
ka->xfaer = 0;
ka->xbeer = 0;
ka->dcsr = 0;
ka66_reset (c);
ka->accs = vec_attached (c)? ACCS_VECTOR: 0;            /* the console: FV64A */
                                                        /* passed its self-test */
memset (ka->cipr, 0, sizeof (ka->cipr));
ka->mser = 0;
KA_MEMERR (c) = 0;
ssc_ctx_powerup (&ka->ssc);
}

/* MP=PROCESSES (vax_mp.c): what a CPU process does itself, what the
   primary publishes for it and answers for it */

static int32 ka_mp_local (int32 op, uint32 pa)          /* its own private space */
{
t_bool wr = (op >= MP_WIO);

if ((pa < 0x20000000) || (pa >= PRIVEND))               /* XMI: the primary */
    return 0;
if (sys_ka66a) {                                        /* KA66A: its own map */
    int32 r = ka66_mp_local (pa, wr);

    if (r >= 0)
        return r;
    if (wr && ((pa - IPIVBASE) < IVSIZE))               /* IP IVINTR: the shared */
        return 1;                                       /* requests */
    return 0;                                           /* EEPROM, WE IVINTR, a */
    }                                                   /* timeout: the primary */
if ((pa - CSR1BASE) < CSR1SIZE)                         /* CSR1 */
    return 1;
if (((pa - ROMBASE) < ROMSIZE) || ((pa - ROMBASE2) < ROMSIZE))
    return 1;                                           /* ROM (SYSTYPE, timeout) */
if (((pa - EEPBASE) < EEPSIZE) || ((pa - EEPBASE2) < EEPSIZE) ||
    ((pa - NVRBASE) < NVRSIZE))                         /* EEPROM, battery RAM: */
    return 0;                                           /* one copy, the primary's */
if ((pa - SSCBASE) < SSCSIZE) {                         /* its SSC, but not the */
    int32 rg = (pa - SSCBASE) >> 2;                     /* console and TODR */
                                                        /* mirrors (1B-23) */
    if (sys_ka64a && (rg != RSSC_IPORT) && (rg != RSSC_ICR))
        rg = ka64_rssc_rg (rg);
    return !((rg >= 0x1B) && (rg <= 0x23));
    }
if (wr && ((pa - WEIVBASE) < IVSIZE))                   /* WE IVINTR: the targets' */
    return 0;                                           /* XBER (the primary's) */
return 1;                                               /* the rest: the KA65A's DAL */
}                                                       /* registers, IP IVINTR (the */
                                                        /* shared requests), a bus */
                                                        /* timeout (its own SSC BTO) */

static void ka_mp_publish (void)                        /* primary: the XMI INTR */
{                                                       /* levels of each CPU */
int32 c;

uba_eval_int ();
for (c = 1; c < KA_NCPU; c++)
    ka_xl_p[c] = xbi_int_levels (ka62a[c].node) |
                 kdm_int_levels (ka62a[c].node) |
                 ex_int_levels (ka62a[c].node);
}

static int32 ka_mp_call (int32 l, int32 unused)         /* primary: the IDENT of a */
{                                                       /* CPU process (cur_cpu) */
int32 node = ka62a[cur_cpu].node;

uba_eval_int ();
if (xbi_int_levels (node) & (1 << l))
    return xbi_vector (node, l);
if (kdm_int_levels (node) & (1 << l))
    return kdm_vector (node, l);
if (ex_int_levels (node) & (1 << l))
    return ex_vector (node, l);
return 0;                                               /* passive release */
}

static int32 ka_mp_ncpu (void)                          /* the model's CPUs */
{
return KA_NCPU;
}

static void ka_mp_setup (void)
{
int32 c;

mp_model_ok = 1;
mp_cpu_count = &ka_mp_ncpu;                             /* (CPU n is KA n) */
if (sys_ka66a)                                          /* KA66A: NVAX IPRs, NCSR */
    ka66_mp_setup ();
mp_io_local = &ka_mp_local;
mp_publish = &ka_mp_publish;
mp_call = &ka_mp_call;
mp_share ((void **) &cpu_int_rp, cpu_int_req, sizeof (cpu_int_req));
mp_share ((void **) &ka_memerr_p, ka_memerr, sizeof (ka_memerr));
mp_share ((void **) &ka_iccs_p, ka_iccs, sizeof (ka_iccs));
mp_share ((void **) &ka_xl_p, ka_xl, sizeof (ka_xl));
for (c = 1; c < KA_NUM; c++) {                          /* its SSC timers */
    mp_register_unit (&ka_unit[2 * c], c);
    mp_register_unit (&ka_unit[2 * c + 1], c);
    }
mp_register_state_part (&ka62a[0].ssc, sizeof (KA_CTX), sizeof (ka62a[0].ssc));
mp_register_state_part (&ka62a[0].csr1, sizeof (KA_CTX), sizeof (ka62a[0].csr1));
mp_register_state_part (&ka62a[0].cadr, sizeof (KA_CTX), sizeof (ka62a[0].cadr));
mp_register_state_part (&ka62a[0].mser, sizeof (KA_CTX), sizeof (ka62a[0].mser));
mp_register_state_part (&ka62a[0].creg, sizeof (KA_CTX), sizeof (ka62a[0].creg));
mp_register_state_part (&ka62a[0].accs, sizeof (KA_CTX), sizeof (ka62a[0].accs));
mp_register_state_part (&ka62a[0].cipr, sizeof (KA_CTX), sizeof (ka62a[0].cipr));
mp_register_state_part (&ka62a[0].dcsr, sizeof (KA_CTX), sizeof (ka62a[0].dcsr));
mp_register_state_part (&ka62a[0].maxmi, sizeof (KA_CTX), sizeof (ka62a[0].maxmi));
mp_register_abort_state_cpu (&ka62a[0].cipr, sizeof (KA_CTX), sizeof (ka62a[0].cipr));
}

t_stat ka_reset (DEVICE *dptr)
{
int32 c;

for (c = 0; c < KA_NUM; c++) {
    ka_ctx_init (c);
    vec_attach (c, ka_lay_vec (c, KA_NCPU, sys_nvec));  /* its FV64A, if any */
    }
if (!ka_powered || (sim_switches & SWMASK ('P'))) {     /* powerup? */
    for (c = 0; c < KA_NUM; c++)
        ka_powerup (c);
    ka_powered = TRUE;
    }
for (c = 0; c < KA_NUM; c++) {                          /* SSC timers */
    ssc_ctx_reset (&ka62a[c].ssc);
    KA_MEMERR (c) = 0;
    }
for (c = 0; c < KA_NUM; c++)                            /* IP IVINTRs */
    KA_ICLR (c, IPL_IPINT, INT_IPINT);
ka_mp_setup ();                                         /* MP=PROCESSES */
sim_vm_cmd = vax6000_cmd;                               /* BOOT (vax6000_con.c) */
sim_vm_post = &ka_vm_post;                              /* (after RESTORE) */
ka_layout_sig = ka_config_sig ();
return SCPE_OK;
}

/* After RESTORE: a SAVE file can hold another model, number of CPUs or
   vector processors than the simulator had when it was restored into.
   RESTORE runs no reset, so the processors' XMI nodes, the module names
   and XDEVs, the FV64As and the XMI node table are laid out again here
   for the restored configuration (SCP calls this after every command; it
   acts only when the configuration has changed since the last layout).
   Known issue 229. */

static uint32 ka_config_sig (void)
{
return (uint32) sys_model | ((uint32) sys_nvec << 4) | ((uint32) sys_ka62b << 8) |
    ((uint32) sys_ka64a << 9) | ((uint32) sys_ka65a << 10) |
    ((uint32) sys_ka66a << 11) | ((uint32) (MEMSIZE >> 20) << 12);
}

static void ka_vm_post (t_bool from_scp)
{
int32 c;

if (ka_config_sig () == ka_layout_sig)
    return;
for (c = 0; c < KA_NUM; c++) {
    ka62a[c].node = ka_lay_cpu (c, KA_NCPU, sys_nvec);
    ka62a[c].xn.name = ka_mod_name ();
    ka62a[c].xn.xdev = ka_mod_xdev ();
    vec_attach (c, ka_lay_vec (c, KA_NCPU, sys_nvec));
    if (vec_attached (c))                               /* ACCS<0>: as the */
        ka62a[c].accs = ka62a[c].accs | ACCS_VECTOR;    /* console sets it */
    else ka62a[c].accs = ka62a[c].accs & ~ACCS_VECTOR;
    }
if (build_dib_tab () != SCPE_OK)
    sim_printf ("The restored VAX 6000 configuration does not fit the XMI: check SHOW XMI CONFIG\n");
ka_layout_sig = ka_config_sig ();
}

t_stat ka_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "KA62A / KA62B / KA64A CPU module (KA)\n\n");
fprintf (st, "The KA device holds the registers of the KA62A CPU module (KA62B on the\n");
fprintf (st, "VAX 6300) that are not VAX architecture: CSR1, CSR2, the XMI registers of\n");
fprintf (st, "the CPU's node (XDEV, XBER, XFADR, XGPR), SYSTYPE, the CVAX's CADR, MSER,\n");
fprintf (st, "SAVPC and SAVPSL, and the SSC (configuration, bus timeout, console select,\n");
fprintf (st, "two timers) of CPU 0, the boot processor, XMI node 1.  The VAX 6220-6240\n");
fprintf (st, "(SET CPU MODEL=) have CPUs at XMI nodes 2-4 too, the 6320-6360 and\n");
fprintf (st, "6420-6460 at XMI nodes 2-6;\n");
fprintf (st, "VMS starts them through the console communications area:\n\n");
fprintf (st, "   sim> SHOW KA CPUS                   each CPU: running or console mode\n");
fprintf (st, "   sim> SHOW KA                        the model, and each unit's SSC timer\n\n");
fprintf (st, "With SET CPU MP=PROCESSES (HELP CPU) each secondary of the 6200-6600\n");
fprintf (st, "runs in a host process of its own, with its SSC timers, CADR, MSER, cache\n");
fprintf (st, "and FV64A; the console, TODR, EEPROM, battery RAM and the XMI stay with\n");
fprintf (st, "this process; the 6600's watch chip, UART and RAMs too.\n\n");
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
fprintf (st, "The KA64A (VAX 6400, a Rigel CPU) differs: SID 0B000001; CREGWE at\n");
fprintf (st, "2000 0000 in place of CSR1, RCSR in place of CSR2; the RSSC with its\n");
fprintf (st, "timers at 2014 0160 and its input port (the node ID) at 2014 0040; the\n");
fprintf (st, "Rigel's IPRs ACCS (28) and the cache registers 70-7F (kept, not acted\n");
fprintf (st, "on); EEPROM writes take the byte number from data <9:8>; a machine check\n");
fprintf (st, "has the Rigel frame (code 11 for a read error, 12 for a write error) and\n");
fprintf (st, "a failed read sets PCSTS <11> with the address in PCERR (IPR 7E).  VMS\n");
fprintf (st, "keeps data in the EEPROM (\"EEPROM VMS data area written\"); attach an\n");
fprintf (st, "EEPROM file to keep it between runs:\n\n");
fprintf (st, "   sim> ATTACH EEPROM eeprom6400.bin\n\n");
fprintf (st, "The KA65A (VAX 6500) is modelled as the KA64A with: SID 12000003, XDEV\n");
fprintf (st, "0006 8080; the XMI-2 node registers NSCSR0 (+ 1C, BP in <5> for the boot\n");
fprintf (st, "processor), XCR0 (+ 24), XFAER0 (+ 2C), XBEER0 (+ 34), WFADR0/1 (+ 40,\n");
fprintf (st, "+ 44) in place of RCSR; its MSSC at 2014 0000 (as the RSSC); its EEPROM\n");
fprintf (st, "at E00A 0000 (200A 0000) and its ROM up to E009 FFFF; the DAL registers\n");
fprintf (st, "DCSR and FDAL0-3 at E100 0000 and the MAXMI RAM at E100 8000-9FFF; a\n");
fprintf (st, "failed read leaves the command in XFAER0 and the 32-bit (E-space) address\n");
fprintf (st, "in PCERR.\n\n");
fprintf (st, "The KA66A (VAX 6600, an NVAX CPU) has its own registers (SID 13000006,\n");
fprintf (st, "CPUID, the NVAX IPRs A0-F8 and its cache tag IPRs, kept, not acted on;\n");
fprintf (st, "NCSR, the NEXMI and stack RAM, IPORT, OPORTs and the watch chip, device\n");
fprintf (st, "WTC, in its private space; the IPRs also at E100 0000 + 4 * n), the NVAX\n");
fprintf (st, "machine check frame (code 06 for a failed read) and the same XMI-2 node\n");
fprintf (st, "registers as the KA65A.  It has no SSC.\n\n");
fprintf (st, "Console halts, BOOT and restarts: HELP CPU.\n\n");
fprint_set_help (st, dptr);
fprint_show_help (st, dptr);
fprint_reg_help (st, dptr);
return SCPE_OK;
}

const char *ka_description (DEVICE *dptr)
{
return "KA62A/KA62B/KA64A CPU module (CSRs, XMI registers, SSC)";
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

/* The KA64A's EEPROM table header (as VMS V5.5's SYSLOA9RR reads it at
   EEPROM byte 0): longword 0 is the complement of an end-around sum of
   longwords 1 to n-1 (n = the header length in bytes, word + 6 <14:0>,
   / 4; each step adds a longword, adds 1 for each signed overflow and
   rotates right by one); words from + C are the offsets of the areas
   (0 ends the list, at most 28 hex); an area has its type in word + 4 and
   its data from + C.  VMS needs a VMS area (type 9, 800 bytes, which VMS
   writes itself) and a diagnostic area (type A, 200 bytes; VMS
   initializes it when its version word + 2 is 0).  The console ROM's
   own areas are not modelled.  Built when the EEPROM holds no valid header
   (a new or blank EEPROM file); kept otherwise. */

#define EEH_LEN         0x40                            /* header length */
#define EEH_VMS         0x40                            /* VMS area entry */
#define EEH_VMS_LEN     0x800                           /* its data */
#define EEH_DIAG        (EEH_VMS + 0xC + EEH_VMS_LEN)   /* diagnostic area */
#define EEH_DIAG_LEN    0x200

static uint32 eep_lw (uint32 a)
{
return eep[a] | (eep[a + 1] << 8) | (eep[a + 2] << 16) | ((uint32) eep[a + 3] << 24);
}

static void eep_put (uint32 a, uint32 v, int32 n)
{
int32 i;

for (i = 0; i < n; i++)
    eep[a + i] = (uint8) ((v >> (8 * i)) & 0xFF);
}

static uint32 ka64_eep_sum (void)
{
uint32 n = ((eep[6] | (eep[7] << 8)) & 0x7FFF) >> 2;
uint32 k, sum = 0;

for (k = 1; k < n; k++) {
    uint32 a = eep_lw (4 * k);
    uint32 r = sum + a;
    if ((~(sum ^ a) & (sum ^ r)) & 0x80000000u) {       /* signed overflow */
        r = r + 1;
        if (r == 0x80000000u)                           /* overflow again */
            r = r + 1;
        }
    sum = (r >> 1) | (r << 31);                         /* rotate right 1 */
    }
return ~sum;
}

void ka64_eep_init (void)
{
uint32 len;

if (eep == NULL)
    return;
len = (eep[6] | (eep[7] << 8)) & 0x7FFF;
if ((len >= 0x10) && (len <= 0x400) && (eep_lw (0) == ka64_eep_sum ()))
    return;                                             /* valid: keep */
memset (eep, 0, EEH_DIAG + 0xC + EEH_DIAG_LEN);
eep_put (6, EEH_LEN, 2);                                /* header length */
eep_put (0xC, EEH_VMS, 2);                              /* area offsets */
eep_put (0xE, EEH_DIAG, 2);
eep_put (EEH_VMS, EEH_VMS_LEN, 4);                      /* VMS area: size, */
eep_put (EEH_VMS + 4, 9, 2);                            /* type 9 */
eep_put (EEH_DIAG, EEH_DIAG_LEN, 4);                    /* diagnostic area */
eep_put (EEH_DIAG + 4, 0xA, 2);                         /* type A */
eep_put (0, ka64_eep_sum (), 4);                        /* checksum */
}

t_stat eep_reset (DEVICE *dptr)
{
if (eep == NULL) {
    eep = (uint8 *) calloc (EEPSIZE, sizeof (uint8));
    eep_unit.filebuf = eep;
    }
if (eep == NULL)
    return SCPE_MEM;
if (sys_ka64a || sys_ka66a)                             /* KA64A, KA65A, KA66A: */
    ka64_eep_init ();                                   /* table header */
return SCPE_OK;
}

t_stat eep_attach (UNIT *uptr, CONST char *cptr)
{
t_stat r;

uptr->flags = uptr->flags | (UNIT_ATTABLE | UNIT_BUFABLE);
r = attach_unit (uptr, cptr);
if (r != SCPE_OK)
    uptr->flags = uptr->flags & ~(UNIT_ATTABLE | UNIT_BUFABLE);
else {
    uptr->hwmark = (uint32) uptr->capac;
    if (sys_ka64a)                                      /* KA64A: a new or blank */
        ka64_eep_init ();                               /* file gets the header */
    }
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
    if (ka_lay_vec (c, KA_NCPU, sys_nvec))
        fprintf (st, "       FV64A vector processor at XMI node %X, ACCS<0> %d\n",
                 ka_lay_vec (c, KA_NCPU, sys_nvec), ka62a[c].accs & ACCS_VECTOR);
    }
return SCPE_OK;
}

/* A plain SHOW KA: the model in one line ("VAX 6420, 2 CPUs (KA64A), 1
   FV64A"; SCP adds the units), and for each unit which SSC timer it is */

static int32 ka_series (void)                           /* 2-6: 62x0-66x0 */
{
if (sys_ka66a)
    return 6;
if (sys_ka65a)
    return 5;
if (sys_ka64a)
    return 4;
return sys_ka62b? 3: 2;
}

t_stat ka_show_model (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 c, nv = 0;

for (c = 0; c < KA_NCPU; c++)
    nv = nv + (ka_lay_vec (c, KA_NCPU, sys_nvec) != 0);
fprintf (st, "VAX 6%d%d0, %d CPU%s (%s)", ka_series (), KA_NCPU, KA_NCPU,
         (KA_NCPU == 1)? "": "s", ka_mod_name ());
if (nv)
    fprintf (st, ", %d FV64A", nv);
return SCPE_OK;
}

t_stat ka_show_timer (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 u = (int32) (uptr - ka_unit);
int32 c = u / 2;
const char *ssc = sys_ka65a? "MSSC": (sys_ka64a? "RSSC": "SSC");

if ((u < 0) || (u >= 2 * KA_NUM))
    return SCPE_IERR;
fprintf (st, "CPU %d, %s timer %d", c, ssc, u & 1);
if (sys_ka66a)
    fprintf (st, " (not used: the KA66A has no SSC)");
else if (c >= KA_NCPU)
    fprintf (st, " (not used: the 6%d%d0 has %d CPU%s)", ka_series (), KA_NCPU,
             KA_NCPU, (KA_NCPU == 1)? "": "s");
return SCPE_OK;
}

/* CPU model */

t_stat cpu_set_model (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
static const struct {
    const char *name;                                   /* MODEL= */
    int32 series;                                       /* 2, 3 or 4 */
    int32 ncpu;                                         /* CPUs */
    } models[] = {
    { "6210", 2, 1 }, { "6220", 2, 2 }, { "6230", 2, 3 }, { "6240", 2, 4 },
    { "6310", 3, 1 }, { "6320", 3, 2 }, { "6330", 3, 3 }, { "6340", 3, 4 },
    { "6350", 3, 5 }, { "6360", 3, 6 },                 /* EK-624EA-MG-001: up */
    { "6410", 4, 1 }, { "6420", 4, 2 }, { "6430", 4, 3 }, { "6440", 4, 4 },
    { "6450", 4, 5 }, { "6460", 4, 6 },                 /* to six KA62B/KA64As */
    { "6510", 5, 1 }, { "6520", 5, 2 }, { "6530", 5, 3 }, { "6540", 5, 4 },
    { "6550", 5, 5 }, { "6560", 5, 6 },                 /* KA65As (EK-650EA-MG-001) */
    { "6610", 6, 1 }, { "6620", 6, 2 }, { "6630", 6, 3 }, { "6640", 6, 4 },
    { "6650", 6, 5 }, { "6660", 6, 6 },                 /* KA66As (EK-660EA-MG-001) */
    { NULL } };
int32 m, c, n;
uint32 msz;
const char *rule;

if (cptr == NULL)
    return SCPE_ARG;
for (m = 0; models[m].name != NULL; m++) {
    if (strcmp (cptr, models[m].name) == 0)
        break;
    }
if (models[m].name == NULL)
    return sim_messagef (SCPE_ARG, "MODEL=6210-6240 (KA62As), 6310-6360 (KA62Bs), 6410-6460 (KA64As), 6510-6560\n"
                         "(KA65As) or 6610-6660 (KA66As); the last digit is the number of CPUs\n");
if ((rule = ka_vec_rule (models[m].ncpu, sys_nvec, (models[m].series == 4) || (models[m].series == 5))) != NULL)
    return sim_messagef (SCPE_ARG, "%s (or SET CPU VECTOR=0)\n", rule);
n = mem_slots (models[m].ncpu, sys_nvec);
msz = (models[m].series >= 5)? MS65A_SIZE: MS62A_SIZE;  /* its memory modules */
if (MEMSIZE > (uint32) n * msz)                         /* CPUs 5, 6; MS62A */
    return sim_messagef (SCPE_ARG, "With %d CPUs the XMI has slots for %d %s modules (%dMB); SET CPU %dM first\n",
                         models[m].ncpu, n, (msz == MS65A_SIZE)? "MS65A": "MS62A",
                         n * (msz >> 20), n * (msz >> 20));
sys_model = models[m].ncpu - 1;                         /* MOD_6210.. MOD_6x60 */
sys_ka62b = models[m].series == 3;
sys_ka64a = (models[m].series == 4) || (models[m].series == 5); /* KA65A: as */
sys_ka65a = models[m].series == 5;                      /* the KA64A */
sys_ka66a = models[m].series == 6;                      /* KA66A: its own file */
sys_systype = (sys_systype & ~SYSTYPE_SERIES) |          /* VMS: 6000-200 or -300 */
    (sys_ka64a? SYSTYPE_6400: (sys_ka62b? SYSTYPE_6300: SYSTYPE_6200));
for (c = 0; c < KA_NUM; c++) {                          /* module names and */
    ka62a[c].xn.name = ka_mod_name ();                  /* XDEVs (not changed */
    ka62a[c].xn.xdev = ka_mod_xdev ();                  /* by a reset) */
    }
if (sys_ka64a || sys_ka66a)                             /* the KA64A's EEPROM */
    ka64_eep_init ();                                   /* table header (KA65A, */
                                                        /* KA66A: the same) */
reset_all (0);                                          /* the CPU nodes, halted */
return SCPE_OK;
}

/* SET CPU nnM: memory beside the model's CPUs (one MS62A per 32 MB in a
   slot no CPU holds: up to 224 MB with five CPUs, 192 MB with six) */

t_stat ka_set_size (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 n = mem_slots (KA_NCPU, sys_nvec);

if ((uint32) val > (uint32) n * MEM_MOD_SIZE)
    return sim_messagef (SCPE_ARG, "With %d CPUs%s the XMI has slots for %d %s modules (%dMB)\n",
                         KA_NCPU, sys_nvec? " and their FV64As": "", n,
                         SYS_XMI2? "MS65A": "MS62A", n * (MEM_MOD_SIZE >> 20));
return cpu_set_size (uptr, val, cptr, desc);
}

/* SET CPU VECTOR=n: n FV64A vector processors (KA64A models; see
   ka_lay_vec for their places) */

t_stat cpu_set_vector (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 nvec, n, c;
const char *rule;
t_stat r;

if (cptr == NULL)
    return SCPE_ARG;
nvec = (int32) get_uint (cptr, 10, 2, &r);
if (r != SCPE_OK)
    return sim_messagef (SCPE_ARG, "VECTOR=0, 1 or 2\n");
if ((rule = ka_vec_rule (KA_NCPU, nvec, sys_ka64a)) != NULL)
    return sim_messagef (SCPE_ARG, "%s\n", rule);
n = mem_slots (KA_NCPU, nvec);
if (MEMSIZE > (uint32) n * MEM_MOD_SIZE)
    return sim_messagef (SCPE_ARG, "With the FV64As the XMI has slots for %d memory modules (%dMB); SET CPU %dM first\n",
                         n, n * (MEM_MOD_SIZE >> 20), n * (MEM_MOD_SIZE >> 20));
sys_nvec = nvec;
reset_all (0);                                          /* nodes, FV64As */
for (c = 0; c < KA_NUM; c++) {                          /* ACCS<0>: the console */
    if (vec_attached (c))                               /* sets it for a CPU with */
        ka62a[c].accs = ka62a[c].accs | ACCS_VECTOR;    /* a working FV64A */
    else ka62a[c].accs = ka62a[c].accs & ~ACCS_VECTOR;
    }
return SCPE_OK;
}

t_stat cpu_show_vector (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 c, k = 0;

if (sys_nvec == 0) {
    fprintf (st, "no vector processors");
    return SCPE_OK;
    }
fprintf (st, "FV64A vector processors:");
for (c = 0; c < KA_NCPU; c++) {
    if (ka_lay_vec (c, KA_NCPU, sys_nvec))
        fprintf (st, "%s CPU %d (node %X) at node %X", (k++)? ",": "",
                 c, ka62a[c].node, ka_lay_vec (c, KA_NCPU, sys_nvec));
    }
return SCPE_OK;
}

t_stat cpu_print_model (FILE *st)
{
fprintf (st, "VAX 6%d%d0", sys_ka66a? 6: (sys_ka65a? 5: (sys_ka64a? 4: (sys_ka62b? 3: 2))), KA_NCPU);
return SCPE_OK;
}

t_stat cpu_model_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "Initial memory size is 64MB (two MS62A modules of 32MB).\n\n");
fprintf (st, "Models: SET CPU MODEL=6210-6240 (KA62A), 6310-6360 (KA62B: XDEV\n");
fprintf (st, "revision 8002, SYSTYPE series 2, VMS shows \"VAX 6000-3n0\") or 6410-6460\n");
fprintf (st, "(KA64A, a Rigel CPU: XDEV 0007 8082, VMS shows \"VAX 6000-4n0\"); the last\n");
fprintf (st, "digit is the number of CPUs (XMI nodes 1-4, up to 1-6 on the 6300 and\n");
fprintf (st, "6400).  Memory takes the XMI nodes A, 9, 8, 7, 6, 5, B, C that no CPU has,\n");
fprintf (st, "so a 6350 or 6450 holds up to 224MB, a 6360 or 6460 up to 192MB, and with\n");
fprintf (st, "memory at B and C only the VAXBIs at nodes D and E remain.  The CPUs take\n");
fprintf (st, "turns on the host, CPU register QUANTUM instructions at a time; SHOW KA\n");
fprintf (st, "CPUS shows them.\n\n");
fprintf (st, "The XMI-2 models: SET CPU MODEL=6510-6560 (KA65A, XDEV 0006 8080, VMS\n");
fprintf (st, "shows \"VAX 6000-5n0\") and 6610-6660 (KA66A, an NVAX CPU, XDEV 0006 8087,\n");
fprintf (st, "\"VAX 6000-6n0\").  Their memory is MS65A modules of 64MB (up to 512MB,\n");
fprintf (st, "HELP MEM), their VAXBI adapters DWMBBs (HELP XBI); the CPUs run in 30-bit\n");
fprintf (st, "mode, as VMS V5.5 leaves them (the I/O space E000 0000-FFFF FFFF is 2000\n");
fprintf (st, "0000-3FFF FFFF).  The 6500 boots with SIMH's built-in VMB or VMS's\n");
fprintf (st, "VMB.EXE; the 6600 needs VMS's (SET CPU VMB=file, from VMS V5.5 or later).\n");
fprintf (st, "The KA66A's watch chip is device WTC.  SET CPU VECTOR also works on the\n");
fprintf (st, "6500 (KA65A with FV64A).\n\n");
fprintf (st, "Vector processors (VAX 6400, 6500): SET CPU VECTOR=1 attaches an FV64A to the\n");
fprintf (st, "last CPU (up to four CPUs; the FV64A takes the next XMI node), VECTOR=2\n");
fprintf (st, "gives two scalar/vector pairs on a 6420 (CPU 0 at node 1 with its FV64A\n");
fprintf (st, "at 2, CPU 1 at 4 with its FV64A at 5); memory skips their nodes.  The\n");
fprintf (st, "console sets ACCS<0> and the CCA's vector fields; VMS then gives the CPU\n");
fprintf (st, "the VECTOR capability.  HELP VEC describes the vector processor.\n\n");
fprintf (st, "I/O: up to four VAXBIs, each behind a DWMBA (HELP XBI).  VAXBI options:\n");
fprintf (st, "KDB50 (KDB), DMB32 (DMB), DEBNA (ET), KLESI-B (TB) and the DWBUA (UBA)\n");
fprintf (st, "with the Unibus devices behind it (RQ, RQB-RQD, TQ, TS, RL, HK, RK, RY,\n");
fprintf (st, "DZ, VH, DMF, LPT, CR, DT, TDC, XU, XUB, DMC, DMP, DUP, CH, UW); SET dev\n");
fprintf (st, "BI=b and NODE=n place a VAXBI device, SHOW XBI NODES lists them.\n\n");
return con_help (st);
}
