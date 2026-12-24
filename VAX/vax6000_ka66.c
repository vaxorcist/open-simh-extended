/* vax6000_ka66.c: VAX 6000-600 KA66A CPU module (NVAX)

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

   ka66         the KA66A's own registers (part of device KA)

   24-Dec-2026  Ulli    MP=PROCESSES (vax_mp.c): ka66_mp_local (what a CPU
                        process does itself in the private space),
                        ka66_mp_setup (its NVAX IPRs, NCSR, ICR and P-cache
                        tags go with its process; CEFADR/CEFSTS of a failed
                        read the primary did come back with the machine
                        check); the B-cache tags stay with each process for
                        one run only
   22-Dec-2026  Ulli    First version (docs/VAX6000_plan.md section 19, phase 15)

   The KA66A (DEC: EK-660EA-TM-001, VAX 6000 Model 600 System Technical
   User's Guide, chapter 2) is the CPU module of the VAX 6000-600: an NVAX
   chip, its backup cache and the NEXMI chip that connects it to the XMI-2.
   vax6000_ka.c keeps what all VAX 6000 CPUs share (XMI node and its
   registers, the IVINTR windows, the console communications, interrupt
   evaluation, BOOT); this file has what the KA66A does differently:

   - the NVAX internal processor registers (table 2-26) that are not the
     architecture's: SID (CPU type 13), CPUID (the XMI node), the console
     IPRs also reachable in I/O space, NICR/ICR, and the many cache, Cbox,
     NDAL, Ibox and Mbox registers (A0-F8), which are kept and returned:
     there is no cache model and no hardware error, so their error bits
     never get set.  PAMODE (E7) is kept but the physical address width
     stays 30 bits (VMS V5.5 never writes it, plan section 19.3);
   - the private I/O space (figure 2-20, table 2-32; E000 0000 is 2000 0000
     in 30-bit mode): NCSR, the console ROM (SYSTYPE at + 4, zeros
     elsewhere), the EEPROM (vax6000_ka.c's, at E00C 0000 and E016 0000),
     the system support space with the watch chip (TOY clock registers and
     BBU RAM: vax_watch.c's MC146818, device WTC; one chip, the boot CPU's),
     the NEXMI RAM and stack RAM, IPORT, OPORT0/1 and the UART, and the IPR address space at
     E100 0000 (an IPR n at E100 0000 + 4 * n: the console registers,
     ICCS/NICR/ICR/TODR, IORESET, the IAK and CWB registers);
   - the NVAX machine check frame (figure 2-11, table 2-8: byte count 18,
     the code in <23:16> of the second longword, CPUID in <7:0>) and the
     NDAL error registers a failed read leaves for VMS.

   Reads return the longword with the addressed bytes in their lanes, as
   the CPU core expects; writes come right-justified.

   The console terminal and the interval timer stay vax_stddev.c's, as on
   the other models; the NVAX's ICCS/NICR/ICR are answered from it (NICR
   kept, ICR counts down from NICR as the instructions go by).  There is no
   SSC on the KA66A.
*/

#include "vax_defs.h"
#include "vax_xmi.h"

/* NVAX internal processor registers the KA66A implements (table 2-26) */

#define MT66_CPUID      0x0E                            /* CPU ID (node) */
#define MT66_NICR       0x19                            /* next interval count */
#define MT66_ICR        0x1A                            /* interval count */
#define MT66_MCESR      0x26                            /* machine check ack */
#define MT66_IAK14      0x40                            /* interrupt ACKs */
#define MT66_IAK17      0x43
#define MT66_CWB        0x44                            /* clear write buffer */
#define MT66_INTSYS     0x7A                            /* interrupt system status */
#define MT66_PCSCR      0x7C                            /* patchable control store */
#define MT66_ECR        0x7D                            /* Ebox control */
#define MT66_PAMODE     0xE7                            /* physical address mode */

#define NVAX_SID        (0x13 << 24)                    /* SID: CPU type 13 */
#define NVAX_UREV       6                               /* microcode revision */
                                                        /* (guessed) */

/* Private space (30-bit addresses; figure 2-20) */

#define K66_NCSR        0x20000000                      /* NCSR */
#define K66_NCSR_END    0x20040000                      /* (+ reserved to here) */
#define K66_ROM         0x20040000                      /* halt protected ROM */
#define K66_ROM_END     0x200C0000                      /* (with the expansion) */
#define K66_ROM2        0x200E0000                      /* not halt protected */
#define K66_ROM2_END    0x20160000
#define K66_SSPACE      0x20180000                      /* system support space */
#define K66_SSPACE_END  0x2018A000
#define K66_WATCH       0x20183000                      /* watch chip: TOY 00-0D, */
#define K66_WATCH_LEN   0x40                            /* BBU RAM 0E-3F */
#define K66_IPORT       0x20184000
#define K66_OPORT0      0x20185000
#define K66_OPORT1      0x20186000
#define K66_UART        0x20187000                      /* UART chip, 16 bytes */
#define K66_IPRSPC      0x21000000                      /* IPR address space */
#define K66_IPRSPC_END  0x21000400

#define IPORT_STLDIS    0x00000080                      /* no self-test loop */
#define IPORT_XACLO     0x00000040                      /* XMI AC LO deasserted */
#define IPORT_EEPEN     0x00000020                      /* front panel: update */

#define NCSR_W1C        0xE8000000                      /* NDPE, NDIPE, NRTAE, NWSE */
#define NCSR_RW         0x0007FFFF                      /* the control bits */

/* Per CPU */

typedef struct {
    uint32      *ipr;                                   /* ka66_ipr[cpu] */
    uint32      ncsr;                                   /* NCSR */
    uint32      oport0, oport1;                         /* output ports */
    uint8       uart[16];                               /* UART chip registers */
    uint8       sram[K66_SSPACE_END - K66_SSPACE];      /* the RAMs of the system */
                                                        /* support space (NEXMI */
                                                        /* RAM at + 1C00, stack */
                                                        /* RAM) */
    double      icr_last;                               /* ICR: instruction count */
    uint32      *bctag;                                 /* B-cache tags (64K) */
    uint32      pctag[512];                             /* P-cache tags and data */
                                                        /* parity, two sets */
    } KA66_CTX;                                         /* when NICR was loaded */

KA66_CTX ka66[KA_NUM];
uint32 ka66_ipr[KA_NUM][256];                           /* the NVAX's own IPRs, */
                                                        /* per CPU (in SAVE files: */
                                                        /* KA register NIPR) */

extern int32 cur_cpu;
extern uint32 sys_systype;
extern int32 ka_cpu_node (int32 cpu);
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
extern int32 ReadIPR (int32 rg);
extern void WriteIPR (int32 rg, int32 val);
extern int32 intexc (int32 vec, int32 cc, int32 ipl, int ei);
extern DEVICE ka_dev;
extern int32 wtc_rd (int32 rg);                         /* vax_watch.c: the */
extern void wtc_wr (int32 rg, int32 val);               /* MC146818 */

#define K66             (&ka66[cur_cpu])
#define KADEB_ERR       0x0040                          /* vax6000_ka.c's flags */
#define KADEB_IPR       0x0080                          /* (also private space) */

/* The IPRs that VMS's error logging reads and the analysis of a failed
   read: kept per CPU, set by ka66_bus_err */

#define MT66_CEFSTS     0xAC                            /* Cbox error fill status */
#define MT66_CEFADR     0xAB                            /* Cbox error fill address */
#define MT66_NESTS      0xAE                            /* NDAL error status */

/* SID and CPUID */

static uint32 ka66_sid (void)
{
return NVAX_SID | NVAX_UREV;
}

/* ICR: the interval count runs up from NICR towards 0 at 1 MHz; the model
   counts instructions instead (as the SSC timers do: at most 25 per
   microsecond, SSC_MAX_IPUS, known issue 220). */

static uint32 ka66_icr (KA66_CTX *k)
{
double us = (sim_gtime () - k->icr_last) / 25.0;

return k->ipr[MT66_NICR] + (uint32) us;
}

/* The NVAX's cache IPR groups (figure 2-22): IPR numbers with <24> set;
   <23:22> select the B-cache tags (00, index <20:5>), the B-cache
   deallocate IPRs (01, write only), the P-cache tags (10) and the P-cache
   data parity bits (11), the P-cache ones with the set in <12> and the
   index in <11:5>.  The tags keep what is written (there is no cache:
   VMS writes them to initialize the caches); other numbers above FF read
   0 and ignore writes (the hardware does not check them either). */

static uint32 ka66_cache_ipr (KA66_CTX *k, uint32 rg, t_bool wr, uint32 val)
{
uint32 *p = NULL;

if ((rg & 0xFE000000) || !(rg & 0x01000000))            /* not a cache group */
    return 0;
switch ((rg >> 22) & 3) {

    case 0:                                             /* B-cache tag */
        if (k->bctag == NULL)
            k->bctag = (uint32 *) calloc (0x10000, sizeof (uint32));
        if (k->bctag != NULL)
            p = &k->bctag[(rg >> 5) & 0xFFFF];
        break;

    case 1:                                             /* B-cache deallocate */
        return 0;

    default:                                            /* P-cache tag, parity */
        p = &k->pctag[((((rg >> 22) & 1) << 8) | ((rg >> 12) & 1) << 7 |
                      ((rg >> 5) & 0x7F)) & 0x1FF];
        break;
        }
if (p == NULL)
    return 0;
if (wr)
    *p = val;
return *p;
}

/* Read an IPR the NVAX implements beyond the architecture's (vax6000_ka.c
   ReadIPR calls this first on a KA66A).  TRUE when it was one. */

t_bool ka66_ipr_rd (int32 rg, int32 *val)
{
KA66_CTX *k = K66;

if ((uint32) rg > 0xFF) {                               /* cache IPR groups */
    *val = (int32) ka66_cache_ipr (k, (uint32) rg, FALSE, 0);
    return TRUE;
    }
switch (rg) {

    case MT_SID:
        *val = (int32) ka66_sid ();
        return TRUE;

    case MT66_CPUID:                                    /* the XMI node */
        *val = ka_cpu_node (cur_cpu) & 0xFF;
        return TRUE;

    case MT66_NICR:                                     /* write only */
        *val = 0;
        return TRUE;

    case MT66_ICR:
        *val = (int32) ka66_icr (k);
        return TRUE;

    case MT66_IAK14: case MT66_IAK14 + 1:               /* interrupt ACKs: the */
    case MT66_IAK14 + 2: case MT66_IAK17:               /* model's interrupts are */
        *val = 0;                                       /* acknowledged by the */
        return TRUE;                                    /* CPU core */

    case MT66_CWB:                                      /* write buffer flushed */
        *val = 0;
        return TRUE;

    case MT_CONPC:                                      /* vax6000_ka.c's */
    case MT_CONPSL:
    case MT_ICCS:
    case MT_TODR:
    case MT_RXCS: case MT_RXDB: case MT_TXCS: case MT_TXDB:
    case MT_CSRS: case MT_CSRD: case MT_CSTS: case MT_CSTD:
    case MT_IORESET:
        return FALSE;

    default:
        break;
        }
if ((rg >= 0x40) && (rg <= 0xFF)) {                     /* the NVAX's own */
    *val = (int32) k->ipr[rg];
    return TRUE;
    }
if ((rg == 0x26) || (rg == 0x7A)) {                     /* MCESR (write only) */
    *val = 0;
    return TRUE;
    }
return FALSE;
}

/* Write.  Error status registers clear with a 1 (W1C); the others keep
   what is written. */

t_bool ka66_ipr_wr (int32 rg, int32 val)
{
KA66_CTX *k = K66;

if ((uint32) rg > 0xFF) {                               /* cache IPR groups */
    ka66_cache_ipr (k, (uint32) rg, TRUE, (uint32) val);
    return TRUE;
    }
switch (rg) {

    case MT66_CPUID:                                    /* the console writes */
        return TRUE;                                    /* the node: as read */

    case MT66_NICR:
        k->ipr[MT66_NICR] = (uint32) val;
        k->icr_last = sim_gtime ();
        return TRUE;

    case MT66_ICR:                                      /* read only */
        return TRUE;

    case MT66_MCESR:                                    /* machine check done */
        return TRUE;

    case MT66_CWB:
        return TRUE;

    case MT66_NESTS:                                    /* error status: W1C */
    case MT66_CEFSTS:
    case 0xA3:                                          /* BCETSTS */
    case 0xA6:                                          /* BCEDSTS */
    case 0xED:                                          /* TBSTS */
    case 0xF4:                                          /* PCSTS */
        k->ipr[rg] = k->ipr[rg] & ~(uint32) val;
        return TRUE;

    case MT_CONPC:
    case MT_CONPSL:
    case MT_ICCS:
    case MT_TODR:
    case MT_RXCS: case MT_RXDB: case MT_TXCS: case MT_TXDB:
    case MT_CSRS: case MT_CSRD: case MT_CSTS: case MT_CSTD:
    case MT_IORESET:
        return FALSE;

    default:
        break;
        }
if ((rg >= 0x40) && (rg <= 0xFF)) {
    k->ipr[rg] = (uint32) val;
    return TRUE;
    }
return FALSE;
}

/* The IPR address space (E100 0000 + 4 * IPR): the NEXMI's console, clock
   and interrupt registers are reached through it too (table 2-25, 2-26) */

static t_bool ka66_iprspc_rd (uint32 pa, int32 *val)
{
int32 rg = (int32) ((pa - K66_IPRSPC) >> 2);

*val = ReadIPR (rg);
return TRUE;
}

static t_bool ka66_iprspc_wr (uint32 pa, int32 val)
{
int32 rg = (int32) ((pa - K66_IPRSPC) >> 2);

WriteIPR (rg, val);
return TRUE;
}

/* Private space reads; FALSE: not one of the KA66A's (vax6000_ka.c goes on
   with the EEPROM, the IVINTR windows, or a bus timeout) */

static t_bool ka66_priv_rd1 (uint32 pa, int32 lnt, int32 *val);

t_bool ka66_priv_rd (uint32 pa, int32 lnt, int32 *val)
{
t_bool r = ka66_priv_rd1 (pa, lnt, val);

if (r && ((pa < K66_IPRSPC) || (pa >= K66_IPRSPC_END)))
    sim_debug (KADEB_IPR, &ka_dev, "private space read %08X -> %08X, PC %08X\n",
               pa, *val, fault_PC);
return r;
}

static t_bool ka66_priv_rd1 (uint32 pa, int32 lnt, int32 *val)
{
KA66_CTX *k = K66;

if ((pa >= K66_NCSR) && (pa < K66_NCSR_END)) {          /* NCSR (+ reserved) */
    *val = (pa < (K66_NCSR + 4))? (int32) k->ncsr: 0;
    return TRUE;
    }
if (((pa >= K66_ROM) && (pa < K66_ROM_END)) ||          /* console ROM: SYSTYPE */
    ((pa >= K66_ROM2) && (pa < K66_ROM2_END))) {        /* at + 4 */
    uint32 ofs = pa - (((pa >= K66_ROM) && (pa < K66_ROM_END))? K66_ROM: K66_ROM2);
    *val = ((ofs & ~3u) == 4)? (int32) sys_systype: 0;
    return TRUE;
    }
if ((pa >= K66_SSPACE) && (pa < K66_SSPACE_END)) {      /* system support */
    if ((pa >= K66_WATCH) && (pa < (K66_WATCH + K66_WATCH_LEN)))
        *val = wtc_rd ((int32) (pa - K66_WATCH)) <<     /* watch chip: bytes */
            ((pa & 3) << 3);                            /* (in their byte lane) */
    else if ((pa & ~3u) == K66_IPORT)
        *val = IPORT_STLDIS | IPORT_XACLO | IPORT_EEPEN |
            (ka_cpu_node (cur_cpu) & 0xF);
    else if ((pa & ~3u) == K66_OPORT0)
        *val = (int32) k->oport0;
    else if ((pa & ~3u) == K66_OPORT1)
        *val = (int32) k->oport1;
    else if ((pa >= K66_UART) && (pa < (K66_UART + 16)))
        *val = k->uart[pa - K66_UART] << ((pa & 3) << 3);
    else {                                              /* NEXMI RAM, stack */
        uint32 a = (pa - K66_SSPACE) & ~3u;             /* RAM: the longword, */
        *val = (int32) (k->sram[a] | (k->sram[a + 1] << 8) | /* the core picks */
            (k->sram[a + 2] << 16) | ((uint32) k->sram[a + 3] << 24)); /* the bytes */
        }
    return TRUE;
    }
if ((pa >= K66_IPRSPC) && (pa < K66_IPRSPC_END))        /* IPR space */
    return ka66_iprspc_rd (pa, val);
return FALSE;
}

/* Private space writes; the ROM is not writable (a bus timeout) */

t_bool ka66_priv_wr (uint32 pa, int32 val, int32 lnt)
{
KA66_CTX *k = K66;

if ((pa < K66_IPRSPC) || (pa >= K66_IPRSPC_END))
    sim_debug (KADEB_IPR, &ka_dev, "private space write %08X <- %08X, PC %08X\n",
               pa, val, fault_PC);

if ((pa >= K66_NCSR) && (pa < K66_NCSR_END)) {
    if (pa < (K66_NCSR + 4))
        k->ncsr = ((k->ncsr & ~((uint32) val & NCSR_W1C)) & ~NCSR_RW) |
            ((uint32) val & NCSR_RW);
    return TRUE;
    }
if ((pa >= K66_SSPACE) && (pa < K66_SSPACE_END)) {
    if ((pa >= K66_WATCH) && (pa < (K66_WATCH + K66_WATCH_LEN)))
        wtc_wr ((int32) (pa - K66_WATCH), val & 0xFF);  /* (vax_watch.c) */
    else if ((pa & ~3u) == K66_OPORT0)
        k->oport0 = (uint32) val & 0x7F;
    else if ((pa & ~3u) == K66_OPORT1)
        k->oport1 = (uint32) val;
    else if ((pa >= K66_UART) && (pa < (K66_UART + 16)))
        k->uart[pa - K66_UART] = (uint8) val;
    else if ((pa & ~3u) != K66_IPORT) {                 /* RAMs (IPORT: read */
        uint32 a = pa - K66_SSPACE;                     /* only) */
        int32 i, n = (lnt == L_LONG)? 4: ((lnt == L_WORD)? 2: 1);
        a = a & ~((uint32) n - 1);
        for (i = 0; i < n; i++)
            k->sram[a + i] = (uint8) (((uint32) val) >> (8 * i));
        }
    return TRUE;
    }
if ((pa >= K66_IPRSPC) && (pa < K66_IPRSPC_END))
    return ka66_iprspc_wr (pa, val);
return FALSE;
}

/* A failed read on the XMI (a NO ACK, a read error response, a private
   space address nobody answers): the Cbox's view that VMS reads after
   the machine check.  SYSLOA1302 takes a machine check as the expected
   result of a probe (a nonexistent node or VAXBI address) when, among
   others, the NDAL error status NESTS is clear, the Cbox error fill
   status CEFSTS has <1> and <3> set and CEFADR holds the failing
   address (32 bits, quadword aligned) that XFADR0 also gives; XBER, XFAER0
   come from vax6000_ka.c.  pa is the 30-bit address.  A failed write is
   the NEXMI's XBER error with a hard error interrupt only. */

#define CEFSTS_RDLK     0x00000002                      /* (VMS: <1> and <3> */
#define CEFSTS_TIMEOUT  0x00000008                      /* of a failed fill) */

void ka66_bus_err (uint32 pa, t_bool wr)
{
KA66_CTX *k = K66;
uint32 xpa = (pa & 0x20000000)? (pa | 0xE0000000): pa;

if (wr)
    return;
k->ipr[MT66_CEFADR] = xpa & ~7u;
k->ipr[MT66_CEFSTS] = k->ipr[MT66_CEFSTS] | CEFSTS_RDLK | CEFSTS_TIMEOUT;
}

/* The NVAX machine check frame (figure 2-11): byte count 18, then AST
   level <31:29>, code <23:16>, CPUID <7:0>; INT.SYS; SAVEPC; VA; Q;
   Rn/mode/opcode/VR; PC; PSL.  A failed read or write is a synchronous
   hardware error (code 06, table 2-9); everything else keeps the common
   code's code number. */

int32 ka66_mchk (int32 p1, int32 p2, int32 opc, int32 cc, int32 delta)
{
int32 code, acc, w1, w6;

if (((p1 & 0xFE) == MCHK_READ) || ((p1 & 0xF0) == 0x80))
    code = 0x06;                                        /* MCHK_SYNC_ERROR */
else code = p1 & 0xFF;
w1 = ((ASTLVL & 7) << 29) | (code << 16) | (ka_cpu_node (cur_cpu) & 0xFF);
w6 = (((PSL >> PSL_V_CUR) & 3) << 24) | ((opc & 0xFF) << 16) | 0x80;
sim_debug (KADEB_ERR, &ka_dev, "machine check %02X (NVAX %02X), VA %08X, PC %08X\n",
           p1, code, p2, fault_PC);
cc = intexc (SCB_MCHK, cc, 0, IE_SVE);                  /* take exception */
acc = ACC_MASK (KERN);                                  /* in kernel mode */
in_ie = 1;
SP = SP - 28;                                           /* push 7 words */
Write (SP, 0x18, L_LONG, WA);                           /* # bytes */
Write (SP + 4, w1, L_LONG, WA);                         /* AST, code, CPUID */
Write (SP + 8, (int32) K66->ipr[MT66_INTSYS], L_LONG, WA); /* INT.SYS */
Write (SP + 12, fault_PC, L_LONG, WA);                  /* SAVEPC */
Write (SP + 16, p2, L_LONG, WA);                        /* VA */
Write (SP + 20, 0, L_LONG, WA);                         /* Q */
Write (SP + 24, w6, L_LONG, WA);                        /* mode, opcode, VR */
in_ie = 0;
return cc;
}

/* MP=PROCESSES (vax_mp.c, docs/SIMH_MP_processes_design.md): in the
   private space a CPU process does its NCSR, ROM, IPORT and IPR window
   itself (an IPR the primary must do goes there through ReadIPR and
   WriteIPR); the watch chip (one, the boot CPU's), OPORTs, UART, the RAMs,
   the EEPROM and an address nobody answers are the primary's.
   -1: not a KA66A address, 0: the primary's, 1: its own */

int32 ka66_mp_local (uint32 pa, t_bool wr)
{
if ((pa >= K66_IPRSPC) && (pa < K66_IPRSPC_END))
    return 1;
if ((pa >= K66_NCSR) && (pa < K66_NCSR_END))
    return 1;
if (((pa >= K66_ROM) && (pa < K66_ROM_END)) ||
    ((pa >= K66_ROM2) && (pa < K66_ROM2_END)))
    return wr? 0: 1;                                    /* (a write times out) */
if ((pa & ~3u) == K66_IPORT)
    return 1;
if ((pa >= K66_SSPACE) && (pa < K66_SSPACE_END))
    return 0;
return -1;
}

void ka66_mp_setup (void)
{
mp_register_state (ka66_ipr, sizeof (ka66_ipr[0]));
mp_register_state_part (&ka66[0].ncsr, sizeof (KA66_CTX), sizeof (ka66[0].ncsr));
mp_register_state_part (&ka66[0].icr_last, sizeof (KA66_CTX), sizeof (ka66[0].icr_last));
mp_register_state_part (&ka66[0].pctag, sizeof (KA66_CTX), sizeof (ka66[0].pctag));
mp_register_abort_state_cpu (&ka66_ipr[0][MT66_CEFADR], sizeof (ka66_ipr[0]), 2 * sizeof (uint32));
}

/* Reset of one CPU's KA66A registers (power-up values: all zero, the
   console-written ones as the console leaves them) */

void ka66_reset (int32 c)
{
KA66_CTX *k = &ka66[c];

k->ipr = ka66_ipr[c];
memset (k->ipr, 0, 256 * sizeof (uint32));
memset (k->pctag, 0, sizeof (k->pctag));
if (k->bctag != NULL)
    memset (k->bctag, 0, 0x10000 * sizeof (uint32));
k->ncsr = 0;
k->oport0 = k->oport1 = 0;
memset (k->uart, 0, sizeof (k->uart));
k->icr_last = sim_gtime ();
}
