/* vax820_ka.c: VAX 8200 CPU

   Copyright (c) 2019, Matt Burke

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
   THE AUTHOR BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
   IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
   CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

   Except as contained in this notice, the name of the author shall not be
   used in advertising or otherwise to promote the sale, use or other dealings
   in this Software without prior written authorization from the author.

   This module contains the VAX 8200 CPU registers and devices.

   ka0, ka1         KA820 CPU

   24-Dec-26    Ulli    SAVE/RESTORE of both KA820s: BIICs, PCSRs, RXCD,
                        CADR, machine check flags, the control store
                        patches, the KA1's console output (hidden C_
                        registers of KA0)
   24-Dec-26    Ulli    MP=PROCESSES (vax_mp.c, docs/SIMH_MP_processes_
                        design.md, step S8): the KA1 runs in a host process
                        of its own; the interrupt requests between the
                        processors (clock, IPINTR, console output, serial
                        lines) are shared and changed atomically; its
                        control store patches, CADR, cache marks, machine
                        check flag, console output registers and unit stay
                        with its process; its BIIC, boot RAM, EEPROM, PCSR,
                        serial lines, RXCD, TODR and the timer's ICR are the
                        primary's (ka_mp_setup)
   02-Dec-26    Ulli    For the VAX Diagnostic Supervisor (EVSBA, EBKAX):
                        boot RAM (2009 0000) and EEPROM (2009 8000) of each
                        KA820 (before: machine check), EEPROM defaults from
                        the KA820 Technical Manual, ATTACH KAn file, SET KAn
                        EEPROM=WRITE|NOWRITE; serial-line units 1-3 (device
                        SLU: loopback bus, done/ready, interrupts, baud
                        rates, telnet/serial lines); control store patches
                        (patch RAM, CAM, WCSA/WCSD/WCSL, EEPROM primary
                        patches); the BIIC's BCICSR, SADR/EADR, WSTAT,
                        FIPSCMD, UINTRCSR, GPRs, R/W DTYPE, byte and word
                        writes, IPINTR mask and W1C IPINTRSRC; RXCD of the
                        own node; PCntl CSR writes (before: could only
                        clear bits), CRD interrupt; the cache as software
                        sees it (CADR, forced wrong parity, CACHEX);
                        DTYPE loaded from the EEPROM at reset, ATTACH and
                        DETACH of the EEPROM act as a power-up of that
                        processor, ATTACH -R allowed; PCntl CSR RX IRQ
                        (bit 5) shown and cleared by bit 6; SET KAn
                        EEPROM=WRITE|NOWRITE works (one modifier with a
                        value; the two named "EEPROM=..." never matched)
*/

#include "vax_defs.h"
#include "sim_tmxr.h"

#define PCSR_RSTH       0x80000000                      /* restart halt */
#define PCSR_LCON       0x40000000                      /* logical console */
#define PCSR_CONEN      0x20000000                      /* console enable */
#define PCSR_BIRST      0x10000000                      /* BI reset */
#define PCSR_BISTF      0x08000000                      /* self test fast/slow */
#define PCSR_ENAPT      0x04000000                      /* APT connection status */
#define PCSR_STPASS     0x02000000                      /* self test pass */
#define PCSR_RUN        0x01000000                      /* pgm mode run */
#define PCSR_WWPE       0x00800000                      /* write wrong parity, even */
#define PCSR_EVLCK      0x00400000                      /* event lock */
#define PCSR_WMEM       0x00200000                      /* write mem status */
#define PCSR_V_EVENT    16
#define PCSR_M_EVENT    0xF
#define PCSR_EVENT      (PCSR_M_EVENT << PCSR_V_EVENT)  /* BI event */
#define PCSR_WWPO       0x00008000                      /* write wrong parity, odd */
#define PCSR_PER        0x00004000                      /* parity error */
#define PCSR_ENPIPE     0x00002000                      /* enable BI pipeline */
#define PCSR_TIMEOUT    0x00001000                      /* timeout */
#define PCSR_RSVD       0x00000800                      /* reserved */
#define PCSR_CONIE      0x00000400                      /* console interrupt enable */
#define PCSR_CONCLR     0x00000200                      /* clear console interrupt */
#define PCSR_V_CONINT   8
#define PCSR_CONINT     (1u << PCSR_V_CONINT)           /* console interrupt req */
#define PCSR_RXIE       KA_PCSR_RXIE                    /* RX50 interrupt enable */
#define PCSR_RXCLR      0x00000040                      /* clear RX50 interrupt */
#define PCSR_RXINT      0x00000020                      /* RX50 interrupt request */
#define PCSR_IPCLR      0x00000010                      /* clear IP interrupt */
#define PCSR_V_IPINT    3
#define PCSR_IPINT      (1u << PCSR_V_IPINT)            /* IP interrupt request */
#define PCSR_CRDEN      0x00000004                      /* enable CRD interrupts */
#define PCSR_CRDCLR     0x00000002                      /* clear CRD interrupt */
#define PCSR_CRDINT     0x00000001                      /* CRD interrupt request */
#define PCSR_WR         (PCSR_RUN | PCSR_WWPE | PCSR_WWPO | \
                         PCSR_ENPIPE | PCSR_CONIE | PCSR_RXIE | \
                         PCSR_CRDEN)
#define PCSR_W1C        (PCSR_EVLCK | PCSR_PER | PCSR_TIMEOUT)

int32 rxcd_count = 0;
char rxcd_ibuf[64];                                     /* command line to a secondary */
char rxcd_obuf[64];                                     /* its echo / prompt / halt message */
int32 rxcd_iptr = 0;
int32 rxcd_optr = 0;
char rxcd_char = '\0';
BIIC ka_biic[KA_NUM];

/* Boot RAM and EEPROM on the PCI bus of each KA820 (KA820/KA825 Technical
   Manual EK-KA820-TM-003, figure 2-9, tables 6-1 and 6-4, appendix H).
   Both lie in the node private space, so each processor sees its own.

   Boot RAM: 8 KB at 2009 0000 - 2009 1FFF; 2009 2000 - 2009 7FFF access
   the boot RAM again.  Any VAX data length at any address.

   EEPROM: 16 KB, one byte on each even address 2009 8000 - 2009 FFFE
   (first chip 2009 8000 - 2009 BFFE, second chip 2009 C000 - 2009 FFFE).
   Byte or word accesses; the data is in the low byte, the high byte of a
   word read is undefined (0 here).  The data survives power off: ATTACH
   KAn <file> keeps it in a file of 16384 bytes, byte n being the EEPROM
   location 2009 8000 + 2n.  A write only happens when the write enable
   (signal PNL ENB WT EEPROM H: key switch and jumper W4 on the real
   machine) is set: SET KAn EEPROM=WRITE.  Without it (the default,
   EEPROM=NOWRITE) a write is ignored, as on the real module.  The real
   EEPROM then takes 10 ms for the update; SIMH writes at once. */

#define KA_BRAM_SIZE    8192                            /* boot RAM, bytes */
#define KA_EEP_SIZE     16384                           /* EEPROM, bytes */
#define KA_BRAM_BASE    0x20090000
#define KA_EEP_BASE     0x20098000
#define KA_EEP_END      0x200A0000

#define KA_BCIC_RW      0x0003FFF8                      /* BCICSR <17:3> (TM D.5) */
#define KA_BCIC_INIT    0x00000778                      /* after power-up (TM appendix G) */

#define UNIT_V_EEPWE    (UNIT_V_UF + 0)                 /* EEPROM write enable */
#define UNIT_EEPWE      (1u << UNIT_V_EEPWE)

uint32 ka_bram[KA_NUM][KA_BRAM_SIZE >> 2];              /* boot RAM */
uint8 ka_eep[KA_NUM][KA_EEP_SIZE];                      /* EEPROM */
uint32 ka_rxcd[KA_NUM];
uint32 ka_pcsr[KA_NUM];

extern int32 rxcd_int;
extern int32 fl_int;                                    /* RCX50 RX IRQ (vax820_stddev.c) */
#if defined (VAX_MP)
extern int32 cur_cpu;
#else
int32 cur_cpu;
#endif

t_stat ka_reset (DEVICE *dptr);
void ka_mp_setup (void);
t_stat ka_rdreg (int32 *val, int32 pa, int32 mode);
t_stat ka_wrreg (int32 val, int32 pa, int32 mode);
t_stat ka_svc (UNIT *uptr);
t_stat ka_attach (UNIT *uptr, CONST char *cptr);
t_stat ka_set_eep (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
t_stat ka_show_eep (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
t_stat ka_detach (UNIT *uptr);
t_stat ka_eep_help_attach (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
t_stat ka0_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
void ka_eep_defaults (int32 cpu);
void ka_send_ipintr (int32 src, uint32 mask);
static void ka_cache_upd (void);
uint32 ka_eep_rev (void);
uint32 ka_eep_dtype (int32 cpu);
static void ka_eep_powerup (int32 cpu);
void wcs_powerup (int32 cpu);
static t_bool wcs_init = FALSE;                         /* control store loaded */
t_stat ka1_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
const char *ka1_description (DEVICE *dptr);
const char *ka0_description (DEVICE *dptr);

#if defined (VAX_MP)
extern void cpu_setreg (int32 cpu, int32 rg, int32 val);
extern void cpu_start (int32 cpu, uint32 addr);
extern t_bool cpu_mp_stop (int32 cpu, int32 code);

void rxcd_halt (int32 cpu, int32 code, int32 pc);
#endif

/* KAx data structures

   kax_dev      KAx device descriptor
   kax_unit     KAx unit
   kax_reg      KAx register list
*/

t_stat ka_set_node (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
t_stat ka_show_node (FILE *st, UNIT *uptr, int32 val, CONST void *desc);

DIB ka0_dib[] = { { TR_KA0_DEF, 0, &ka_rdreg, &ka_wrreg, 0 } };

UNIT ka0_unit = { UDATA (&ka_svc, UNIT_ATTABLE+UNIT_ROABLE, 0) };

extern int32 wcs_wcsa[KA_NUM];
extern t_uint64 wcs_ram[KA_NUM][1024];                  /* (WCS_RAM_SIZE) */
extern int32 wcs_cam[KA_NUM][160];                      /* (WCS_CAM_SIZE) */
extern int32 wcs_hi[KA_NUM];
extern int32 tto_csr[KA_NUM], mchk_flag[KA_NUM], rxcd_int;
static int32 ka_cadr[KA_NUM];

REG ka0_reg[] = {
    { HRDATAD (WCSA, wcs_wcsa[0], 22, "control store address register (WCSA)") },
    /* SAVE/RESTORE of both KA820s (2026-12-24; before: their BIICs, PCSRs,
       RXCD, cache and control store state, the KA1's console output were
       not saved): hidden */
    { BRDATA (C_BIIC, (uint32 *) ka_biic, 16, 32, KA_NUM * (sizeof (BIIC) / sizeof (uint32))), REG_HRO },
    { BRDATA (C_PCSR, ka_pcsr, 16, 32, KA_NUM), REG_HRO },
    { BRDATA (C_RXCD, ka_rxcd, 16, 32, KA_NUM), REG_HRO },
    { DRDATA (C_RXCNT, rxcd_count, 32), REG_HRO },
    { DRDATA (C_RXIP, rxcd_iptr, 32), REG_HRO },
    { DRDATA (C_RXOP, rxcd_optr, 32), REG_HRO },
    { BRDATA (C_RXIB, rxcd_ibuf, 16, 8, sizeof (rxcd_ibuf)), REG_HRO },
    { BRDATA (C_RXOB, rxcd_obuf, 16, 8, sizeof (rxcd_obuf)), REG_HRO },
    { FLDATA (C_RXINT, rxcd_int, 0), REG_HRO },
    { BRDATA (C_CADR, ka_cadr, 16, 32, KA_NUM), REG_HRO },
    { BRDATA (C_MCHK, mchk_flag, 16, 32, KA_NUM), REG_HRO },
    { BRDATA (C_TTOCSR, tto_csr, 16, 32, KA_NUM), REG_HRO },
    { BRDATA (C_WCSA, wcs_wcsa, 16, 32, KA_NUM), REG_HRO },
    { BRDATA (C_WCSHI, wcs_hi, 16, 32, KA_NUM), REG_HRO },
    { BRDATA (C_WCSRAM, (t_uint64 *) wcs_ram, 16, 40, KA_NUM * 1024), REG_HRO },
    { BRDATA (C_WCSCAM, (int32 *) wcs_cam, 16, 32, KA_NUM * 160), REG_HRO },
    { NULL }
    };

MTAB ka0_mod[] = {
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "NODE", "NODE=n",
      &ka_set_node, &ka_show_node, NULL, "VAXBI node of the primary KA820 (0-15, default 2)" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "EEPROM", "EEPROM={WRITE|NOWRITE}",
      &ka_set_eep, &ka_show_eep, NULL, "EEPROM update switch: WRITE allows writes, NOWRITE ignores them (default)" },
    { 0 }
    };

DIB ka1_dib[] = { { TR_KA1_DEF, 0, &ka_rdreg, &ka_wrreg, 0 } };

UNIT ka1_unit = { UDATA (&ka_svc, UNIT_ATTABLE+UNIT_ROABLE, 0) };

#if defined (VAX_MP)
t_stat ka_show_state (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
#endif

MTAB ka1_mod[] = {
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 1, "NODE", "NODE=n",
      &ka_set_node, &ka_show_node, NULL, "VAXBI node of the attached KA820 (0-15, default 1)" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "EEPROM", "EEPROM={WRITE|NOWRITE}",
      &ka_set_eep, &ka_show_eep, NULL, "EEPROM update switch: WRITE allows writes, NOWRITE ignores them (default)" },
#if defined (VAX_MP)
    { MTAB_XTD|MTAB_VDV, 0, "STATE", NULL,
      NULL, &ka_show_state, NULL, "Display the attached processor's state" },
#endif
    { 0 }  };

#if defined (VAX_MP)
extern CPU_CTX cpu_ctx[];                               /* parked processors (vax_cpu.c) */
extern t_bool cpu_mp_run[];

/* KA1's registers: the attached processor's state (outside of execution
   the secondary is always parked in cpu_ctx[1]) */

REG ka1_reg[] = {
    { HRDATAD (R0,     cpu_ctx[1].R[0],  32, "general register 0") },
    { HRDATAD (R1,     cpu_ctx[1].R[1],  32, "general register 1") },
    { HRDATAD (R2,     cpu_ctx[1].R[2],  32, "general register 2") },
    { HRDATAD (R3,     cpu_ctx[1].R[3],  32, "general register 3") },
    { HRDATAD (R4,     cpu_ctx[1].R[4],  32, "general register 4") },
    { HRDATAD (R5,     cpu_ctx[1].R[5],  32, "general register 5") },
    { HRDATAD (R6,     cpu_ctx[1].R[6],  32, "general register 6") },
    { HRDATAD (R7,     cpu_ctx[1].R[7],  32, "general register 7") },
    { HRDATAD (R8,     cpu_ctx[1].R[8],  32, "general register 8") },
    { HRDATAD (R9,     cpu_ctx[1].R[9],  32, "general register 9") },
    { HRDATAD (R10,    cpu_ctx[1].R[10], 32, "general register 10") },
    { HRDATAD (R11,    cpu_ctx[1].R[11], 32, "general register 11") },
    { HRDATAD (AP,     cpu_ctx[1].R[12], 32, "argument pointer (R12)") },
    { HRDATAD (FP,     cpu_ctx[1].R[13], 32, "frame pointer (R13)") },
    { HRDATAD (SP,     cpu_ctx[1].R[14], 32, "stack pointer (R14)") },
    { HRDATAD (PC,     cpu_ctx[1].R[15], 32, "program counter (R15)") },
    { HRDATAD (PSL,    cpu_ctx[1].PSL,   32, "processor status longword") },
    { HRDATAD (SCBB,   cpu_ctx[1].SCBB,  32, "system control block base") },
    { HRDATAD (PCBB,   cpu_ctx[1].PCBB,  32, "process control block base") },
    { HRDATAD (SBR,    cpu_ctx[1].SBR,   32, "system base register") },
    { HRDATAD (SLR,    cpu_ctx[1].SLR,   22, "system length register") },
    { HRDATAD (P0BR,   cpu_ctx[1].P0BR,  32, "P0 base register") },
    { HRDATAD (P1BR,   cpu_ctx[1].P1BR,  32, "P1 base register") },
    { FLDATAD (MAPEN,  cpu_ctx[1].mapen,  0, "memory management enable") },
    { FLDATAD (RUN,    cpu_mp_run[1],     0, "processor runs (0 = halted, console mode)"), REG_RO },
    { NULL }
    };

/* SHOW KA1 STATE */

t_stat ka_show_state (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
if (cpu_mp_run[1])
    fprintf (st, "running, PC=%08X, PSL=%08X", cpu_ctx[1].R[15], cpu_ctx[1].PSL);
else
    fprintf (st, "halted (console mode), PC=%08X", cpu_ctx[1].R[15]);
return SCPE_OK;
}
#else
REG ka1_reg[] = {
    { NULL }
    };
#endif

/* KA1 help */

t_stat ka1_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "KA820 attached processor (KA1): a VAX 8300\n\n");
fprintf (st, "SET KA1 ENABLE adds a second KA820 at VAXBI node 1 (SET KA1 NODE=n; the\n");
fprintf (st, "primary, KA0, is node 2, SET KA0 NODE=n).  VMS's START/CPU takes the\n");
fprintf (st, "node number as the CPU ID (START/CPU 1).  The primary (KA0,\n");
fprintf (st, "the CPU device) starts it through the console channel between the\n");
fprintf (st, "processors (RXCD register) with the console commands I, D/G and S, as on\n");
fprintf (st, "a real VAX 8300.  Both processors execute; they take turns on the host,\n");
fprintf (st, "switching every CPU QUANTUM instructions (default 100) at an instruction\n");
fprintf (st, "boundary.  Simulated time runs with the primary, so in guest time both run\n");
fprintf (st, "at full speed; with SET REALISM ENABLED (THROTTLE 400K) each processor gets\n");
fprintf (st, "400K instructions per second.  The host does not idle while KA1 runs.\n\n");
fprintf (st, "VAX/VMS V4.4 and later (with the VMS/8300 multiprocessing key) run it as\n");
fprintf (st, "an attached processor (asymmetric multiprocessing).  VMS V4.7, as tested:\n\n");
fprintf (st, "   $ DEFINE/SYSTEM/EXEC MP MP8SS\n");
fprintf (st, "   $ START/CPU\n");
fprintf (st, "   $ SHOW CPU\n");
fprintf (st, "           Attached processor is in the IDLE state.\n\n");
fprintf (st, "(The image SYS$SYSTEM:MP8SS.EXE must exist; if the kit has it as\n");
fprintf (st, "MP_8SS.EXE, copy it.)  STOP/CPU halts it; VMS then parks it until the next\n");
fprintf (st, "START/CPU.  The attached processor takes only its own clock, inter-\n");
fprintf (st, "processor and software interrupts; all device interrupts go to KA0.\n\n");
fprintf (st, "SHOW KA1 STATE shows whether it runs; EXAMINE KA1 PC, PSL, R0 ... show its\n");
fprintf (st, "registers (EXAMINE CPU ... and memory examines use KA0).  A stop while\n");
fprintf (st, "KA1 runs prints KA1's PC first.  SET KA1 DEBUG=RXCD;MP traces the console\n");
fprintf (st, "characters and the start/halt of the attached processor.\n\n");
ka_eep_help_attach (st, dptr, uptr, flag, cptr);
fprint_set_help (st, dptr);
fprint_show_help (st, dptr);
fprint_reg_help (st, dptr);
return SCPE_OK;
}

/* KA0 help */

t_stat ka0_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "KA820 primary processor (KA0)\n\n");
fprintf (st, "KA0 is the VAXBI node of the primary KA820 (SET KA0 NODE=n, default 2);\n");
fprintf (st, "the processor itself is the CPU device.  Each KA820 has its own boot\n");
fprintf (st, "RAM and EEPROM.\n\n");
ka_eep_help_attach (st, dptr, uptr, flag, cptr);
fprint_set_help (st, dptr);
fprint_show_help (st, dptr);
return SCPE_OK;
}

/* Boot RAM and EEPROM help (HELP KA0, HELP KA1, HELP KAn ATTACH) */

t_stat ka_eep_help_attach (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "Boot RAM and EEPROM\n\n");
fprintf (st, "The boot RAM (8 KB, 2009 0000 - 2009 1FFF, repeated up to 2009 7FFF) and\n");
fprintf (st, "the EEPROM (16 KB, one byte on each even address 2009 8000 - 2009 FFFE)\n");
fprintf (st, "are in the node private space; the program reads them as on a KA820.\n");
fprintf (st, "Without a file the EEPROM holds the defaults of the KA820 Technical\n");
fprintf (st, "Manual, appendix H: test constants, device type 0105, the CPU and patch\n");
fprintf (st, "revision, logical console node 2, console 1200 baud, RCX50 self-test\n");
fprintf (st, "disabled, and the second chip's test constants at 2009 FFF8 - 2009 FFFE.\n");
fprintf (st, "The boot dispatcher, boot code and microcode patch areas are zero (SIMH\n");
fprintf (st, "boots without them).\n\n");
fprintf (st, "   ATTACH %s eeprom.bin      keep the EEPROM in a file\n", dptr->name);
fprintf (st, "   DETACH %s                 back to the defaults\n\n", dptr->name);
fprintf (st, "The file has 16384 bytes, byte n is EEPROM location 2009 8000 + 2n.  A\n");
fprintf (st, "new or empty file gets the defaults; a shorter file is filled with zero.\n");
fprintf (st, "ATTACH -R leaves the file unchanged (writes reach the memory copy only).\n");
fprintf (st, "ATTACH and DETACH act as a power-up of that processor: as on a KA820,\n");
fprintf (st, "the VAXBI device register (DTYPE) is loaded from the EEPROM's device type\n");
fprintf (st, "and revision (2009 8168 - 2009 816E), and its primary control store\n");
fprintf (st, "patches (2009 8A00) are loaded; a reset reloads DTYPE.  The file format is\n");
fprintf (st, "that of the EEPROM image file EEPROM.IMA saved by DEC's EEPROM utility\n");
fprintf (st, "EBUCA, so a saved image can be attached directly.\n\n");
fprintf (st, "Writing the EEPROM needs the write enable (on a real VAX 8200 the lower\n");
fprintf (st, "key switch and jumper W4):\n\n");
fprintf (st, "   SET %s EEPROM=WRITE       writes allowed\n", dptr->name);
fprintf (st, "   SET %s EEPROM=NOWRITE     writes ignored (default)\n\n", dptr->name);
return SCPE_OK;
}

const char *ka1_description (DEVICE *dptr)
{
return "KA820 attached processor";
}

const char *ka0_description (DEVICE *dptr)
{
return "KA820 primary processor";
}

/* Debug flags (on KA1: the second processor and its console traffic) */

#define DBG_RXCD        0x0001                          /* RXCD characters */
#define DBG_MP          0x0002                          /* start, halt, IPI */
#define DBG_EEP         0x0004                          /* EEPROM, boot RAM */
#define DBG_WCS         0x0008                          /* control store patches */
#define DBG_BIIC        0x0010                          /* BIIC register accesses */

DEBTAB ka_deb[] = {
    { "RXCD",   DBG_RXCD,   "console characters between the processors (RXCD)" },
    { "MP",     DBG_MP,     "secondary processor start/halt and interprocessor interrupts" },
    { "EEPROM", DBG_EEP,    "EEPROM and boot RAM accesses" },
    { "WCS",    DBG_WCS,    "control store patch loads and reads (WCSA, WCSD, WCSL)" },
    { "BIIC",   DBG_BIIC,   "accesses to the KA820's BIIC registers" },
    { NULL, 0 }
    };

DEVICE ka_dev[] = {
    {
    "KA0", &ka0_unit, ka0_reg, ka0_mod,
    1, 16, 16, 1, 16, 8,
    NULL, NULL, &ka_reset,
    NULL, &ka_attach, &ka_detach,
    &ka0_dib, DEV_NEXUS | DEV_DEBUG, 0, ka_deb,
    NULL, NULL, &ka0_help, &ka_eep_help_attach, NULL, &ka0_description
    },
    {
    "KA1", &ka1_unit, ka1_reg, ka1_mod,
    1, 16, 16, 1, 16, 8,
    NULL, NULL, &ka_reset,
    NULL, &ka_attach, &ka_detach,
    &ka1_dib, DEV_NEXUS | DEV_DISABLE | DEV_DIS | DEV_DEBUG, 0, ka_deb,
    NULL, NULL, &ka1_help, &ka_eep_help_attach, NULL, &ka1_description
    }
    };

/* KA read */

/* KA0/KA1 nodes: the DIBs' base addresses (SET KAn NODE=n) */

int32 ka_node (int32 cpu)
{
return (int32) ((cpu == 0) ? ka0_dib[0].ba : ka1_dib[0].ba) & 0xF;
}

int32 ka_cpu_of_node (int32 node)                       /* -1: no KA820 */
{
if (node == ka_node (0))
    return 0;
if ((node == ka_node (1)) && !(ka_dev[1].flags & DEV_DIS))
    return 1;
return -1;
}

/* SET KAn NODE=n, SHOW KAn NODE (val = processor) */

t_stat ka_set_node (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 node;
t_stat r;

r = bi_get_node (cptr, &ka_dev[val], -1, &node);
if (r != SCPE_OK)
    return r;
if (val == 0)
    ka0_dib[0].ba = (uint32) node;
else
    ka1_dib[0].ba = (uint32) node;
ka_biic[val].csr = (ka_biic[val].csr & ~BICSR_NODE) | ((uint32) node & BICSR_NODE);
return SCPE_OK;
}

t_stat ka_show_node (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
fprintf (st, "node=%d", ka_node (val));
return SCPE_OK;
}

t_stat ka_rdreg (int32 *val, int32 pa, int32 lnt)
{
int32 ka, ofs;

ka = ka_cpu_of_node (NEXUS_GETNEX (pa));                /* get CPU num */
if (ka < 0)
    return SCPE_NXM;
ofs = NEXUS_GETOFS (pa);                                /* get offset */
sim_debug (DBG_BIIC, &ka_dev[ka], "CPU%d reads BIIC %08X (offset %02X)\n", cur_cpu, pa, ofs << 2);
switch (ofs) {

    case BI_DTYPE:                                      /* R/W (TM D.1) */
        *val = (int32) ka_biic[ka].dtype;
        break;

    case BI_CSR:
        *val = ka_biic[ka].csr & BICSR_RD;
        break;

    case BI_BER:
        *val = ka_biic[ka].ber & BIBER_RD;
        break;

    case BI_EICR:
        *val = ka_biic[ka].eicr & BIECR_RD;
        break;

    case BI_IDEST:
        *val = ka_biic[ka].idest & BIID_RD;
        break;

    case BI_SA:                                         /* (unused on the */
        *val = (int32) ka_biic[ka].sa;                  /* KA820; the BIIC */
        break;                                          /* keeps them) */

    case BI_EA:
        *val = (int32) ka_biic[ka].ea;
        break;

    case BI_BCIC:                                       /* BCI control (D.5) */
        *val = (int32) (ka_biic[ka].bcic & KA_BCIC_RW);
        break;

    case BI_WSTS:                                       /* write status */
        *val = (int32) ka_biic[ka].wsts;
        break;

    case BI_FICMD:                                      /* force IPINTR/STOP command */
        *val = (int32) ka_biic[ka].ficmd;
        break;

    case BI_UIIC:                                       /* user interface intr control */
        *val = (int32) ka_biic[ka].uiic;
        break;

    case BI_GPR0:                                       /* general purpose */
        *val = (int32) ka_biic[ka].gpr0;
        break;

    case BI_GPR1:
        *val = (int32) ka_biic[ka].gpr1;
        break;

    case BI_GPR2:
        *val = (int32) ka_biic[ka].gpr2;
        break;

    case BI_GPR3:
        *val = (int32) ka_biic[ka].gpr3;
        break;

    case BI_IMSK:                                       /* IPINTR mask (VMS: */
        *val = ka_biic[ka].imsk;                        /* the processors that may */
        break;                                          /* interrupt this one) */

    case BI_FIDEST:                                     /* force IPINTR destination */
        *val = ka_biic[ka].fidest;
        break;

    case BI_ISRC:                                       /* IPINTR source */
        *val = ka_biic[ka].isrc;
        break;

    default:
        return SCPE_NXM;
        }

return SCPE_OK;
}

/* Node private space 2008 0000 - 2008 00FF: the local KA820's own BIIC
   registers (VMS's secondary start code writes its IPINTR mask there) */

int32 ka_priv_rd (int32 pa)
{
int32 val = 0;

if (ka_rdreg (&val, REGBASE + (ka_node (cur_cpu) << REG_V_NEXUS) + (pa & 0xFF), L_LONG) != SCPE_OK)
    val = 0;
return val;
}

void ka_priv_wr (int32 pa, int32 val, int32 lnt)
{
ka_wrreg (val, REGBASE + (ka_node (cur_cpu) << REG_V_NEXUS) + (pa & 0xFF), lnt);
}

/* KA write */

t_stat ka_wrreg (int32 val, int32 pa, int32 lnt)
{
int32 ka, ofs;


ka = ka_cpu_of_node (NEXUS_GETNEX (pa));                /* get CPU num */
if (ka < 0)
    return SCPE_NXM;
ofs = NEXUS_GETOFS (pa);                                /* get offset */
sim_debug (DBG_BIIC, &ka_dev[ka], "CPU%d writes BIIC %08X (offset %02X) = %08X\n", cur_cpu, pa, ofs << 2, val);
if (lnt != L_LONG) {                                    /* byte or word: merge */
    int32 old = 0;                                      /* with the register */
    if (ka_rdreg (&old, pa & ~3, L_LONG) != SCPE_OK)
        return SCPE_NXM;
    val = bi_merge_write (old, val, pa, lnt,
        (ofs == BI_BER) ? BIBER_W1C: ((ofs == BI_EICR) ? BIECR_W1C: 0));
    }
switch (ofs) {

    case BI_DTYPE:                                      /* R/W (TM D.1) */
        ka_biic[ka].dtype = (uint32) val;
        break;

    case BI_CSR:
        ka_biic[ka].csr = (ka_biic[ka].csr & ~BICSR_RW) | (val & BICSR_RW);
        break;

    case BI_SA:
        ka_biic[ka].sa = (uint32) val;
        break;

    case BI_EA:
        ka_biic[ka].ea = (uint32) val;
        break;

    case BI_BCIC:                                       /* BCI control (D.5) */
        ka_biic[ka].bcic = (uint32) val & KA_BCIC_RW;
        if (ka_biic[ka].bcic & BIBCI_IPI) {             /* IPINTR/STOP FORCE: */
            ka_send_ipintr (ka_node (ka), ka_biic[ka].fidest); /* an IPINTR to */
            ka_biic[ka].bcic &= ~BIBCI_IPI;             /* FIPSDES; clears itself */
            }
        break;

    case BI_WSTS:
        ka_biic[ka].wsts = (uint32) val;
        break;

    case BI_FICMD:
        ka_biic[ka].ficmd = (uint32) val;
        break;

    case BI_UIIC:
        ka_biic[ka].uiic = (uint32) val;
        break;

    case BI_GPR0:
        ka_biic[ka].gpr0 = (uint32) val;
        break;

    case BI_GPR1:
        ka_biic[ka].gpr1 = (uint32) val;
        break;

    case BI_GPR2:
        ka_biic[ka].gpr2 = (uint32) val;
        break;

    case BI_GPR3:
        ka_biic[ka].gpr3 = (uint32) val;
        break;

    case BI_BER:
        ka_biic[ka].ber = ka_biic[ka].ber & ~(val & BIBER_W1C);
        break;

    case BI_EICR:
        ka_biic[ka].eicr = (ka_biic[ka].eicr & ~BIECR_RW) | (val & BIECR_RW);
        ka_biic[ka].eicr = ka_biic[ka].eicr & ~(val & BIECR_W1C);
        break;

    case BI_IDEST:
        ka_biic[ka].idest = val & BIID_RW;
        break;

    case BI_IMSK:                                       /* IPINTR mask */
        ka_biic[ka].imsk = val;
        break;

    case BI_FIDEST:                                     /* force IPINTR destination */
        ka_biic[ka].fidest = val;
        break;

    case BI_ISRC:                                       /* IPINTR source <31:16>: */
        ka_biic[ka].isrc &= ~((uint32) val & 0xFFFF0000);   /* write 1 to clear */
        break;

    default:
        return SCPE_NXM;
        }

return SCPE_OK;
}

/* KA reset */

t_stat ka_reset (DEVICE *dptr)
{
int32 i;

if (ka_eep[0][0] == 0) {                                /* first reset (power-up): */
    for (i = 0; i < KA_NUM; i++)                        /* EEPROM defaults unless */
        if (!(ka_dev[i].units->flags & UNIT_ATT))       /* a file is attached */
            ka_eep_defaults (i);
    }
if ((sim_switches & SWMASK ('P')) || !wcs_init) {       /* power-up: control store */
    for (i = 0; i < KA_NUM; i++)                        /* patches from the EEPROM */
        wcs_powerup (i);
    wcs_init = TRUE;
    }
rxcd_count = 0;
ka_rxcd[0] = 0;
ka_rxcd[1] = 0;
for (i = 0; i < KA_NUM; i++) {
    ka_biic[i].csr = (1u << BICSR_V_IF) | BICSR_STS | (ka_node (i) & BICSR_NODE);
    ka_biic[i].ber = 0;
    ka_biic[i].eicr = 0;
    ka_biic[i].idest = 0;
    ka_biic[i].dtype = ka_eep_dtype (i);                /* from the EEPROM (TM D.1) */
    ka_biic[i].sa = 0;
    ka_biic[i].ea = 0;
    ka_biic[i].bcic = KA_BCIC_INIT;                     /* as the microcode loads it */
    ka_biic[i].wsts = 0;
    ka_biic[i].ficmd = 0;
    ka_biic[i].uiic = 0;
    ka_biic[i].gpr0 = ka_biic[i].gpr1 = ka_biic[i].gpr2 = ka_biic[i].gpr3 = 0;
    }
ka_pcsr[0] = PCSR_CONEN | PCSR_ENAPT | PCSR_STPASS | PCSR_RUN;
ka_pcsr[1] = PCSR_RSTH | PCSR_LCON | PCSR_CONEN | PCSR_ENAPT | PCSR_STPASS | PCSR_RUN;
sim_cancel (&ka0_unit);
sim_cancel (&ka1_unit);
ka_mp_setup ();                                         /* MP=PROCESSES */
return SCPE_OK;
}

t_stat ka_svc (UNIT *uptr)
{
if ((rxcd_count > 0) && rxcd_int)
    sim_activate (uptr, 20);
rxcd_int = 1;
return SCPE_OK;
}

/* RXCD (KA820 TM D.6): each KA820's own register, BUSY <15>, sender node
   <11:8>, data <7:0>.  A processor that writes its own node's RXCD finds
   the character there itself (EBKAX test 56); between the two processors
   of an 8300 the attached processor's console microcode answers
   (rxcd_obuf, below). */

#define RXCD_BUSY       0x8000

int32 rxcd_rd (void)
{
int32 val;

if (ka_rxcd[cur_cpu] & RXCD_BUSY) {                     /* own register full: */
    val = ka_rxcd[cur_cpu] & 0xFFF;                     /* sender and data */
    ka_rxcd[cur_cpu] = 0;                               /* BUSY goes */
    sim_debug (DBG_RXCD, &ka_dev[1], "CPU%d MFPR RXCD: %02X from node %d (own register)\n",
               cur_cpu, val & 0xFF, (val >> 8) & 0xF);
    return val;
    }
if (rxcd_count && (cur_cpu == 0)) {                     /* data available? */
    val = rxcd_obuf[rxcd_optr] | (ka_node (1) << 8);    /* sender: the attached one */
    sim_debug (DBG_RXCD, &ka_dev[1], "CPU%d MFPR RXCD: %02X '%c' from node %d\n", cur_cpu, val & 0xFF,
               isprint (val & 0xFF) ? (val & 0xFF) : '.', ka_node (1));
    rxcd_optr++;
    rxcd_count--;
    if (rxcd_count)
        sim_activate (&ka0_unit, 20);
    }
else {
    val = 0x52584344;                                   /* "RXCD" */
    mxpr_cc_vc |= CC_V;                                 /* set overflow */
    }

return val;
}

void rxcd_wr (int32 val)
{
int32 node = (val >> 8) & 0xF;                          /* destination node */
int32 cpu = ka_cpu_of_node (node);
int32 ch = val & 0xFF;
int32 rg;
int32 rval;
t_stat r;
char conv[10];

sim_debug (DBG_RXCD, &ka_dev[1], "CPU%d MTPR RXCD: %02X '%c' to node %d\n", cur_cpu, ch,
           isprint (ch) ? ch : '.', node);
if (cpu < 0) {                                          /* no KA820 there: */
    mxpr_cc_vc |= CC_V;                                 /* not taken */
    return;
    }
if (cpu == cur_cpu) {                                   /* its own register: */
    if (ka_rxcd[cpu] & RXCD_BUSY) {                     /* full: not taken */
        mxpr_cc_vc |= CC_V;
        return;
        }
    ka_rxcd[cpu] = RXCD_BUSY | (ka_node (cpu) << 8) | ch;
    if ((cpu == 0) && (ka_pcsr[0] & PCSR_CONIE))        /* console interrupt */
        rxcd_int = 1;
    return;
    }
if (ka_rxcd[cpu] & 0x8000) {                            /* busy? */
    mxpr_cc_vc |= CC_V;                                 /* set overflow */
    return;
    }

switch (ch) {

    case 0x0D:                                          /* CR */
        rxcd_ibuf[rxcd_iptr++] = '\0';                  /* terminator */
        sim_debug (DBG_MP, &ka_dev[1], "KA%d console command: %s\n", cpu, &rxcd_ibuf[0]);
        if (rxcd_ibuf[0] == 'D') {                      /* DEPOSIT */
            conv[0] = rxcd_ibuf[4];
            conv[1] = '\0';
            rg = (int32)get_uint (conv, 16, 0xF, &r); /* get register number */
            strlcpy (conv, &rxcd_ibuf[6], 9);
            rval = (int32)get_uint (conv, 16, 0xFFFFFFFF, &r); /* get deposit value */
#if defined (VAX_MP)
            cpu_setreg (cpu, rg, rval);
#endif
            rxcd_count = 3;                             /* ready for next cmd */
            sprintf (&rxcd_obuf[0], ">>>");
            rxcd_optr = 0;
            }
        else if (rxcd_ibuf[0] == 'I') {                 /* INIT */
            rxcd_count = 3;                             /* ready for next cmd */
            sprintf (&rxcd_obuf[0], ">>>");
            rxcd_optr = 0;
            }
        else if (rxcd_ibuf[0] == 'S') {                 /* START */
            strlcpy (conv, &rxcd_ibuf[2], 9);
            rval = (int32)get_uint (conv, 16, 0xFFFFFFFF, &r);
#if defined (VAX_MP)
            cpu_start (cpu, rval);
#endif
            }
        rxcd_iptr = 0;
        break;

    case 0x10:                                          /* CTRL-P */
#if defined (VAX_MP)
        if (cpu_mp_stop (cpu, 0x0200)) {                /* halts a running one: */
            rxcd_iptr = 0;                              /* (the halt message is */
            break;                                      /* the answer) */
            }
#endif
        rxcd_count = 3;                                 /* ready for next cmd */
        sprintf (&rxcd_obuf[0], ">>>");
        rxcd_optr = 0;
        break;

    default:
        rxcd_count = 1;
        rxcd_obuf[0] = ch;                              /* echo characters back */
        rxcd_optr = 0;
        if (rxcd_iptr < (int32)(sizeof (rxcd_ibuf) - 1))
            rxcd_ibuf[rxcd_iptr++] = ch;                /* store incoming charactes */
        break;
        }
if (rxcd_count) {
    if (cpu == 0)
        sim_activate (&ka0_unit, 20);
    else
        sim_activate (&ka1_unit, 20);
    }
return;
}

int32 pcsr_rd (int32 pa)
{
int32 data;
int32 ip_int = (ipir >> cur_cpu) & 0x1;
data = ka_pcsr[cur_cpu] | (rxcd_int << PCSR_V_CONINT) | (ip_int << PCSR_V_IPINT);
if ((cur_cpu == 0) && fl_int)                           /* RX IRQ: the console */
    data |= PCSR_RXINT;                                 /* RCX50 is KA0's */
return data;
}

void pcsr_wr (int32 pa, int32 val, int32 lnt)
{
ka_pcsr[cur_cpu] &= ~(val & PCSR_W1C);
ka_pcsr[cur_cpu] = (ka_pcsr[cur_cpu] & ~PCSR_WR) |      /* writable bits (before: */
    (val & PCSR_WR);                                    /* &= could only clear) */
ka_cache_upd ();                                        /* (WWPE, WWPO) */
if (val & PCSR_CONCLR)
    rxcd_int = 0;
if (val & PCSR_IPCLR)
    MP_BCLR (ipir, 1u << cur_cpu);
if ((val & PCSR_RXCLR) && (cur_cpu == 0))               /* clear RX IRQ */
    fl_int = 0;
if (val & PCSR_CRDCLR) {                                /* clear CRD interrupt */
    ka_pcsr[cur_cpu] &= ~PCSR_CRDINT;
    crd_err = 0;
    }
}

#if defined (VAX_MP)
/* A secondary halted (HALT instruction, CTRL/P from the primary, error
   halt): like the KA820 console microcode it sends its halt code, PC and
   prompt to the primary's RXCD register ("?06", "  PC = xxxxxxxx", ">>>",
   Owner's/Technical Manual).  The primary reads them with MFPR RXCD. */

void rxcd_halt (int32 cpu, int32 code, int32 pc)
{
sprintf (rxcd_obuf, "\r\n?%02X\r\n  PC = %08X\r\n>>> ", (code >> 8) & 0xFF, pc);
rxcd_count = (int32) strlen (rxcd_obuf);
rxcd_optr = 0;
rxcd_iptr = 0;
sim_debug (DBG_MP, &ka_dev[1], "KA%d halted, code %02X, PC %08X\n", cpu, (code >> 8) & 0xFF, pc);
sim_activate (&ka0_unit, 20);
}
#endif

/* EEPROM defaults (KA820 Technical Manual, appendix H); the boot dispatcher,
   boot code and control-store patch sections are left zero */

/* VAXBI revision word: in the EEPROM (2009 816C) and in DTYPE <31:16> */

uint32 ka_eep_rev (void)
{
return (((VAX820_REV >> 19) & 0x1F) << 11) |           /* CPU revision <15:11> */
       (((VAX820_PATCH >> 9) & 0x3FF) << 1) |           /* patch revision <10:1> */
       1;                                               /* no secondary patches */
}

/* BIIC DTYPE as the processor initialization microcode loads it from the
   EEPROM (TM initialization step 23, appendix D.1): device type <15:0>
   from 2009 8168/816A, revision <31:16> from 2009 816C/816E (CPU revision,
   patch revision, secondary patch bit) */

uint32 ka_eep_dtype (int32 cpu)
{
uint8 *e = ka_eep[cpu];

#define EEP(a)  ((uint32) e[((a) - KA_EEP_BASE) >> 1])
return (EEP (0x2009816E) << 24) | (EEP (0x2009816C) << 16) |
       (EEP (0x2009816A) << 8) | EEP (0x20098168);
#undef EEP
}

/* A changed EEPROM (ATTACH, DETACH) takes effect as at power-up of that
   processor: DTYPE and the primary control store patches */

static void ka_eep_powerup (int32 cpu)
{
ka_biic[cpu].dtype = ka_eep_dtype (cpu);
wcs_powerup (cpu);
}

void ka_eep_defaults (int32 cpu)
{
uint8 *e = ka_eep[cpu];
uint32 rev = ka_eep_rev ();

memset (e, 0, KA_EEP_SIZE);
#define EEP(a)  e[((a) - KA_EEP_BASE) >> 1]
EEP (0x20098000) = 0xFF;                                /* EEPROM test constants */
EEP (0x20098002) = 0x55;
EEP (0x20098154) = 0xAA;
EEP (0x200981FC) = 0x33;
EEP (0x200981FE) = 0x01;
EEP (0x2009FFF8) = 0x52;                                /* second chip's test */
EEP (0x2009FFFA) = 0x56;                                /* constants (not in the */
EEP (0x2009FFFC) = 0x69;                                /* TM; EBKAX test 43 */
EEP (0x2009FFFE) = 0x67;                                /* checks them) */
EEP (0x20098168) = DTYPE_KA820 & 0xFF;                  /* VAXBI device type 0105 */
EEP (0x2009816A) = (DTYPE_KA820 >> 8) & 0xFF;
EEP (0x2009816C) = rev & 0xFF;                          /* VAXBI revision */
EEP (0x2009816E) = (rev >> 8) & 0xFF;
EEP (0x20098176) = 0x10;                                /* RCX50 self-test disabled */
EEP (0x20098178) = 2;                                   /* logical console node 2 */
EEP (0x2009817C) = 0x33;                                /* console UART 1200 baud */
EEP (0x2009817E) = 0;                                   /* F chip, cache enabled */
#undef EEP
}

/* Boot RAM: longword storage, the program may use any data length */

int32 ka_bram_rd (int32 pa)
{
return (int32) ka_bram[cur_cpu][(pa & (KA_BRAM_SIZE - 1)) >> 2];
}

void ka_bram_wr (int32 pa, int32 val, int32 lnt)
{
int32 i = (pa & (KA_BRAM_SIZE - 1)) >> 2;
int32 sc = (pa & 3) << 3;
uint32 m = (lnt == L_BYTE) ? 0xFF: ((lnt == L_WORD) ? 0xFFFF: 0xFFFFFFFF);

ka_bram[cur_cpu][i] = (ka_bram[cur_cpu][i] & ~(m << sc)) | (((uint32) val & m) << sc);
}

/* EEPROM: one byte per even address, returned in the byte lane of the
   address (the caller picks the byte or word) */

int32 ka_eep_rd (int32 pa)
{
sim_debug (DBG_EEP, &ka_dev[cur_cpu], "EEPROM read %08X = %02X\n", pa,
           (pa & 1) ? 0: ka_eep[cur_cpu][(pa - KA_EEP_BASE) >> 1]);
if (pa & 1)                                             /* odd address: */
    return 0;                                           /* no data */
return ((int32) ka_eep[cur_cpu][(pa - KA_EEP_BASE) >> 1]) << ((pa & 2) ? 16: 0);
}

void ka_eep_wr (int32 pa, int32 val, int32 lnt)
{
UNIT *uptr = ka_dev[cur_cpu].units;
int32 n;

sim_debug (DBG_EEP, &ka_dev[cur_cpu], "EEPROM write %08X = %02X%s\n", pa, val & 0xFF,
           (uptr->flags & UNIT_EEPWE) ? "": " (write protected, ignored)");
if ((pa & 1) || !(uptr->flags & UNIT_EEPWE))            /* odd or protected: */
    return;                                             /* ignored */
n = (pa - KA_EEP_BASE) >> 1;
ka_eep[cur_cpu][n] = (uint8) val;                       /* low byte is the data */
if ((uptr->flags & UNIT_ATT) && !(uptr->flags & UNIT_RO) && uptr->fileref) {
    if ((sim_fseek (uptr->fileref, n, SEEK_SET) == 0) &&
        (fputc (val & 0xFF, uptr->fileref) != EOF))
        fflush (uptr->fileref);
    else
        sim_printf ("%s: EEPROM file write error\n", sim_dname (&ka_dev[cur_cpu]));
    }
}

/* ATTACH KAn file: the EEPROM's contents; a new or empty file gets the
   defaults written */

/* EEPROM update switch (key switch and jumper W4 on the real machine):
   SET KAn EEPROM=WRITE | EEPROM=NOWRITE */

t_stat ka_set_eep (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
char gbuf[CBUFSIZE];

if ((cptr == NULL) || (*cptr == 0))
    return sim_messagef (SCPE_ARG, "Missing value: EEPROM=WRITE or EEPROM=NOWRITE\n");
get_glyph (cptr, gbuf, 0);
if (MATCH_CMD (gbuf, "WRITE") == 0)
    uptr->flags |= UNIT_EEPWE;
else if (MATCH_CMD (gbuf, "NOWRITE") == 0)
    uptr->flags &= ~UNIT_EEPWE;
else
    return sim_messagef (SCPE_ARG, "Unknown value %s: EEPROM=WRITE or EEPROM=NOWRITE\n", gbuf);
return SCPE_OK;
}

t_stat ka_show_eep (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
fprintf (st, (uptr->flags & UNIT_EEPWE) ? "EEPROM writes enabled": "EEPROM write protected");
return SCPE_OK;
}

t_stat ka_attach (UNIT *uptr, CONST char *cptr)
{
int32 cpu = (uptr == &ka1_unit) ? 1: 0;
size_t n;
t_stat r;

r = attach_unit (uptr, cptr);
if (r != SCPE_OK)
    return r;
memset (ka_eep[cpu], 0, KA_EEP_SIZE);
n = fread (ka_eep[cpu], 1, KA_EEP_SIZE, uptr->fileref);
if (n == 0) {                                           /* new or empty: */
    ka_eep_defaults (cpu);                              /* defaults */
    if (!(uptr->flags & UNIT_RO)) {
        if ((sim_fseek (uptr->fileref, 0, SEEK_SET) != 0) ||
            (fwrite (ka_eep[cpu], 1, KA_EEP_SIZE, uptr->fileref) != KA_EEP_SIZE)) {
            detach_unit (uptr);
            ka_eep_defaults (cpu);
            ka_eep_powerup (cpu);
            return SCPE_IOERR;
            }
        fflush (uptr->fileref);
        }
    }
ka_eep_powerup (cpu);                                   /* new EEPROM: as at power-up */
return SCPE_OK;
}

/* DETACH KAn: back to the defaults */

t_stat ka_detach (UNIT *uptr)
{
int32 cpu = (uptr == &ka1_unit) ? 1: 0;
t_stat r;

r = detach_unit (uptr);
if (r == SCPE_OK) {
    ka_eep_defaults (cpu);
    ka_eep_powerup (cpu);                               /* as at power-up */
    }
return r;
}

/* Serial-line units 1-3 (KA820 Technical Manual 6.1, tables 6-2 and 6-3)

   Each KA820 has four UARTs in its M chip: unit 0 is the console (TTI/TTO
   devices), units 1-3 are these.  Each unit has a receive CSR (LP <12>,
   DON <7>, IE <6>), a receive data buffer (ERR <15>, BRK <14>, data <7:0>,
   cleared by the read), a transmit CSR (LP <13>, BRK <12>, baud rate
   <11:9> with BRE <8>, all write only; RDY <7>, IE <6>) and a transmit
   data buffer (write only).  Receive and transmit interrupt at IPL 14,
   vectors C8/CC (unit 1), D0/D4 (unit 2), D8/DC (unit 3).

   Loopback: a character sent by a unit whose transmit LP bit is set goes
   onto the loopback bus instead of its line; every unit whose receive LP
   bit is set takes its input from that bus instead of its line.

   The lines: ATTACH SLU port connects them to telnet (or, with SET SLU
   LINE=n,CONNECT=..., serial) ports through TMXR, lines 0-2 are SLU1-3 of
   KA0, lines 3-5 SLU1-3 of KA1.  Without a connection a character sent
   is lost and nothing arrives.  A received character that finds DON
   still set overruns (ERR); a break sets BRK.

   SLU unit 0 is the multiplexer (ATTACH, input polling); units 1-3 time
   the characters of KA0's SLU1-3, units 4-6 those of KA1.  A character
   takes its line time at the unit's baud rate (10 bits: start, 8 data,
   stop) in simulated time; the diagnostics count the characters sent in a
   given time (EBKAX test 41). */

#define SLU_LINES       3                               /* units 1-3 */
#define SLU_RXCS_LP     0x1000                          /* receive loopback */
#define SLU_RXCS_RW     (SLU_RXCS_LP | CSR_IE)
#define SLU_RXDB_ERR    0x8000                          /* overrun/framing */
#define SLU_RXDB_BRK    0x4000                          /* break */
#define SLU_TXCS_LP     0x2000                          /* transmit loopback */
#define SLU_TXCS_BRK    0x1000                          /* send break */
#define SLU_TXCS_V_BAUD 9
#define SLU_TXCS_M_BAUD 7
#define SLU_TXCS_BRE    0x0100                          /* baud rate enable */
#define SLU_BAUD_1200   3                               /* power-up rate */
static const int32 slu_baud[8] = {                      /* TXCS <11:9> */
    150, 300, 600, 1200, 2400, 4800, 9600, 19200
    };
#define SLU_CHAR_USEC(b) (10000000 / slu_baud[b])       /* 10 bits per char */

typedef struct {
    int32       rxcs;                                   /* LP, DON, IE */
    int32       rxdb;                                   /* ERR, BRK, data */
    int32       txie;                                   /* transmit IE */
    int32       txrdy;                                  /* transmit ready */
    int32       txlp;                                   /* transmit loopback */
    int32       txbrk;                                  /* sending break */
    int32       baud;                                   /* baud rate code */
    int32       txbuf;                                  /* char in progress */
    } SLU_LINE;

SLU_LINE slu_ln[KA_NUM][SLU_LINES];
int32 slu_int_h[KA_NUM] = { 0 };                        /* requests: bit 2n
                                                           rx of unit n+1,
                                                           bit 2n+1 its tx */
int32 *slu_int_p = slu_int_h;                           /* (used as slu_int: */
                                                        /* vax820_defs.h) */

t_stat slu_svc (UNIT *uptr);
t_stat slu_poll_svc (UNIT *uptr);
t_stat slu_reset (DEVICE *dptr);
t_stat slu_attach (UNIT *uptr, CONST char *cptr);
t_stat slu_detach (UNIT *uptr);
t_stat slu_help_attach (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
t_stat slu_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
const char *slu_description (DEVICE *dptr);

extern int32 tmxr_poll;                                 /* poll interval (vax820_stddev.c) */
TMLN slu_ldsc[KA_NUM * SLU_LINES] = { { 0 } };          /* line descriptors */
TMXR slu_desc = { KA_NUM * SLU_LINES, 0, 0, slu_ldsc };  /* multiplexer */

UNIT slu_unit[1 + KA_NUM * SLU_LINES] = {
    { UDATA (&slu_poll_svc, UNIT_ATTABLE | TT_MODE_8B, 0) }, /* multiplexer */
    { UDATA (&slu_svc, TT_MODE_8B, 0) },                /* KA0 SLU1-3: */
    { UDATA (&slu_svc, TT_MODE_8B, 0) },                /* SET SLUn 7B/8B/7P */
    { UDATA (&slu_svc, TT_MODE_8B, 0) },                /* is their line's */
    { UDATA (&slu_svc, TT_MODE_8B, 0) },                /* character mode */
    { UDATA (&slu_svc, TT_MODE_8B, 0) },                /* (KA1 SLU1-3) */
    { UDATA (&slu_svc, TT_MODE_8B, 0) }
    };

REG slu_reg[] = {
    { BRDATAD (RXCS, &slu_ln[0][0].rxcs, 16, 16, sizeof (slu_ln) / sizeof (int32), "line state (8 words per line)"), REG_HRO },
    { HRDATAD (INT0, slu_int_h[0], 6, "interrupt requests of KA0's lines") },
    { HRDATAD (INT1, slu_int_h[1], 6, "interrupt requests of KA1's lines") },
    { NULL }
    };

MTAB slu_mod[] = {
    { TT_MODE, TT_MODE_7B, "7b", "7B", NULL, NULL, NULL, "7 bit mode" },
    { TT_MODE, TT_MODE_8B, "8b", "8B", NULL, NULL, NULL, "8 bit mode" },
    { TT_MODE, TT_MODE_7P, "7p", "7P", NULL, NULL, NULL, "7 bit mode - non printing suppressed" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 1, NULL, "DISCONNECT",
        &tmxr_dscln, NULL, &slu_desc, "Disconnect a specific line" },
    { UNIT_ATT, UNIT_ATT, "summary", NULL,
        NULL, &tmxr_show_summ, (void *) &slu_desc, "Display a summary of line states" },
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 1, "CONNECTIONS", NULL,
        NULL, &tmxr_show_cstat, (void *) &slu_desc, "Display current connections" },
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "STATISTICS", NULL,
        NULL, &tmxr_show_cstat, (void *) &slu_desc, "Display multiplexer statistics" },
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "LINES", NULL,
        NULL, &tmxr_show_lines, (void *) &slu_desc, "Display number of lines" },
    { 0 }
    };

DEBTAB slu_deb[] = {
    { "XMT",  TMXR_DBG_XMT,  "Transmitted Data" },
    { "RCV",  TMXR_DBG_RCV,  "Received Data" },
    { "CONN", TMXR_DBG_CON,  "Connection Activities" },
    { "TRC",  TMXR_DBG_TRC,  "trace routine calls" },
    { NULL, 0 }
    };

DEVICE slu_dev = {
    "SLU", slu_unit, slu_reg, slu_mod,
    1 + KA_NUM * SLU_LINES, 10, 31, 1, 16, 8,
    &tmxr_ex, &tmxr_dep, &slu_reset,
    NULL, &slu_attach, &slu_detach,
    NULL, DEV_MUX | DEV_DEBUG, 0, slu_deb,
    NULL, NULL, &slu_help, &slu_help_attach, (void *) &slu_desc, &slu_description
    };

/* Interrupt requests are edges, as with the DL11-like UARTs: a request
   comes when DON (RDY) sets while IE is set, or when IE is set while DON
   (RDY) is set; it goes when the processor takes the interrupt, when IE
   is cleared, or when RXDB is read (TXDB written) */

#define SLU_RXREQ(n)    (1 << (2 * (n)))
#define SLU_TXREQ(n)    (2 << (2 * (n)))

/* IPR access; rg is the IPR number (50-5B), cpu the processor */

int32 slu_rd (int32 rg)
{
int32 n = (rg - MT_RXCS1) >> 2;
SLU_LINE *l = &slu_ln[cur_cpu][n];
int32 val = 0;

switch ((rg - MT_RXCS1) & 3) {

    case 0:                                             /* RXCS */
        val = l->rxcs;
        break;

    case 1:                                             /* RXDB */
        val = l->rxdb;
        l->rxdb = 0;                                    /* read clears it */
        l->rxcs &= ~CSR_DONE;                           /* and DON */
        slu_int[cur_cpu] &= ~SLU_RXREQ (n);
        break;

    case 2:                                             /* TXCS */
        val = (l->txrdy ? CSR_DONE: 0) | (l->txie ? CSR_IE: 0);
        break;
        }
return val;
}

void slu_wr (int32 rg, int32 val)
{
int32 n = (rg - MT_RXCS1) >> 2;
SLU_LINE *l = &slu_ln[cur_cpu][n];
UNIT *uptr = &slu_unit[1 + cur_cpu * SLU_LINES + n];

switch ((rg - MT_RXCS1) & 3) {

    case 0:                                             /* RXCS */
        if (!(val & CSR_IE))                            /* IE off: no request */
            slu_int[cur_cpu] &= ~SLU_RXREQ (n);
        else if (!(l->rxcs & CSR_IE) && (l->rxcs & CSR_DONE))
            slu_int[cur_cpu] |= SLU_RXREQ (n);          /* IE on with DON */
        l->rxcs = (l->rxcs & ~SLU_RXCS_RW) | (val & SLU_RXCS_RW);
        break;

    case 2:                                             /* TXCS */
        if (!(val & CSR_IE))                            /* IE off: no request */
            slu_int[cur_cpu] &= ~SLU_TXREQ (n);
        else if (!l->txie && l->txrdy)                  /* IE on with RDY */
            slu_int[cur_cpu] |= SLU_TXREQ (n);
        l->txie = (val & CSR_IE) ? 1: 0;
        l->txlp = (val & SLU_TXCS_LP) ? 1: 0;
        l->txbrk = (val & SLU_TXCS_BRK) ? 1: 0;
        if (val & SLU_TXCS_BRE)
            l->baud = (val >> SLU_TXCS_V_BAUD) & SLU_TXCS_M_BAUD;
        break;

    case 3:                                             /* TXDB */
        l->txbuf = val & 0xFF;
        l->txrdy = 0;
        slu_int[cur_cpu] &= ~SLU_TXREQ (n);
        sim_activate_after (uptr, SLU_CHAR_USEC (l->baud));
        break;
        }
}

/* A character is through the transmitter: onto the loopback bus or lost */

t_stat slu_svc (UNIT *uptr)
{
int32 u = (int32) (uptr - slu_unit) - 1;                /* line 0-5 */
int32 cpu = u / SLU_LINES;
int32 n = u % SLU_LINES;
SLU_LINE *l = &slu_ln[cpu][n];
TMLN *lp = &slu_ldsc[u];
int32 i;

if (!l->txlp) {                                         /* to the line: */
    if (lp->conn) {                                     /* (if connected) */
        int32 c = sim_tt_outcvt (l->txbuf, TT_GET_MODE (uptr->flags));
        if (c >= 0)
            tmxr_putc_ln (lp, c);
        tmxr_poll_tx (&slu_desc);
        }
    }
else {                                                  /* on the loopback bus: */
    for (i = 0; i < SLU_LINES; i++) {                   /* every receiver */
        SLU_LINE *r = &slu_ln[cpu][i];                  /* listening to it */
        if (r->rxcs & SLU_RXCS_LP) {
            r->rxdb = l->txbuf | (l->txbrk ? SLU_RXDB_BRK: 0) |
                ((r->rxcs & CSR_DONE) ? SLU_RXDB_ERR: 0); /* overrun */
            if (!(r->rxcs & CSR_DONE) && (r->rxcs & CSR_IE))
                slu_int[cpu] |= SLU_RXREQ (i);          /* DON sets with IE */
            r->rxcs |= CSR_DONE;
            }
        }
    }
if (!l->txrdy && l->txie)                               /* RDY sets with IE */
    slu_int[cpu] |= SLU_TXREQ (n);
l->txrdy = 1;                                           /* ready for the next */
return SCPE_OK;
}

/* Vector of the highest request of the current processor's lines */

int32 slu_vector (void)
{
int32 i;

for (i = 0; i < 2 * SLU_LINES; i++) {
    if ((slu_int[cur_cpu] >> i) & 1) {
        slu_int[cur_cpu] &= ~(1 << i);                  /* taken */
        return 0xC8 + (i << 2);                         /* C8, CC, D0 ... DC */
        }
    }
return 0;
}

/* Power-up state: receivers empty, transmitters ready at 1200 baud */

t_stat slu_reset (DEVICE *dptr)
{
int32 c, n;

for (c = 0; c < KA_NUM; c++) {
    for (n = 0; n < SLU_LINES; n++) {
        memset (&slu_ln[c][n], 0, sizeof (SLU_LINE));
        slu_ln[c][n].txrdy = 1;
        slu_ln[c][n].baud = SLU_BAUD_1200;
        sim_cancel (&slu_unit[1 + c * SLU_LINES + n]);
        }
    slu_int[c] = 0;
    }
if (slu_unit[0].flags & UNIT_ATT)                       /* lines attached: poll */
    sim_clock_coschedule (&slu_unit[0], tmxr_poll);
else sim_cancel (&slu_unit[0]);
return SCPE_OK;
}

/* Multiplexer: new connections, input for receivers not in loopback */

t_stat slu_poll_svc (UNIT *uptr)
{
int32 u, c, cpu, n;

if (!(uptr->flags & UNIT_ATT))
    return SCPE_OK;
u = tmxr_poll_conn (&slu_desc);                         /* new connection: */
if (u >= 0)                                             /* a UART always */
    slu_ldsc[u].rcve = 1;                               /* receives */
tmxr_poll_rx (&slu_desc);
for (u = 0; u < KA_NUM * SLU_LINES; u++) {
    SLU_LINE *l;
    cpu = u / SLU_LINES;
    n = u % SLU_LINES;
    l = &slu_ln[cpu][n];
    if ((l->rxcs & SLU_RXCS_LP) || !slu_ldsc[u].conn)   /* looped or no line */
        continue;
    c = tmxr_getc_ln (&slu_ldsc[u]);
    if (!(c & TMXR_VALID))
        continue;
    l->rxdb = (c & SCPE_BREAK) ? SLU_RXDB_BRK:
        sim_tt_inpcvt (c & 0xFF, TT_GET_MODE (slu_unit[1 + u].flags));
    if (l->rxcs & CSR_DONE)                             /* not read yet: */
        l->rxdb |= SLU_RXDB_ERR;                        /* overrun */
    else if (l->rxcs & CSR_IE)                          /* DON sets with IE */
        slu_int[cpu] |= SLU_RXREQ (n);
    l->rxcs |= CSR_DONE;
    }
tmxr_poll_tx (&slu_desc);
sim_clock_coschedule (uptr, tmxr_poll);
return SCPE_OK;
}

t_stat slu_attach (UNIT *uptr, CONST char *cptr)
{
t_stat r;

if (uptr != &slu_unit[0])                               /* the multiplexer only */
    return SCPE_NOATT;
r = tmxr_attach (&slu_desc, uptr, cptr);
if (r != SCPE_OK)
    return r;
sim_clock_coschedule (uptr, tmxr_poll);
return SCPE_OK;
}

t_stat slu_detach (UNIT *uptr)
{
t_stat r = tmxr_detach (&slu_desc, uptr);

sim_cancel (uptr);
return r;
}

t_stat slu_help_attach (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "The SLU lines (0-2: SLU1-3 of KA0, 3-5: SLU1-3 of KA1) connect to telnet\n");
fprintf (st, "or serial ports like the DZ's:\n\n");
fprintf (st, "   ATTACH SLU 2300                  telnet port for all lines\n");
fprintf (st, "   ATTACH SLU LINE=1,2301           KA0's SLU2 on port 2301\n");
fprintf (st, "   ATTACH SLU LINE=0,CONNECT=ser0   KA0's SLU1 on a serial port\n\n");
fprintf (st, "SET SLU1 7B (8B, 7P) sets the character mode of KA0's SLU1 (SLU4-6: KA1's\n");
fprintf (st, "SLU1-3); the default is 8B.\n\n");
return tmxr_attach_help (st, dptr, uptr, flag, cptr);
}

t_stat slu_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "KA820 serial-line units 1-3 (SLU)\n\n");
fprintf (st, "Each KA820 has four serial-line units (UARTs) in its M chip: unit 0 is\n");
fprintf (st, "the console (TTI, TTO), units 1-3 are modelled here, accessed through\n");
fprintf (st, "the processor registers RXCS1-TXDB3 (IPR 50-5B).  They interrupt at IPL\n");
fprintf (st, "14, vectors C8/CC, D0/D4 and D8/DC.\n\n");
fprintf (st, "The loopback function works as on the real module: a line whose\n");
fprintf (st, "transmit CSR has LP set sends onto the loopback bus, every line whose\n");
fprintf (st, "receive CSR has LP set receives from it (the diagnostics use this).\n\n");
fprintf (st, "The lines connect to telnet or serial ports (HELP SLU ATTACH): lines 0-2\n");
fprintf (st, "are SLU1-3 of KA0, lines 3-5 SLU1-3 of KA1.  Unit 0 is the multiplexer,\n");
fprintf (st, "units 1-3 and 4-6 time the characters of KA0's and KA1's lines.  Without\n");
fprintf (st, "a connection a character sent is lost and nothing arrives.  A character\n");
fprintf (st, "that arrives before the previous one was read sets ERR (overrun).\n\n");
fprintf (st, "A character takes its time on the line at the baud rate the program set\n");
fprintf (st, "(TXCS <11:9>, 150 to 19200 baud; 1200 after power-up), in simulated\n");
fprintf (st, "time.\n\n");
fprint_set_help (st, dptr);
fprint_show_help (st, dptr);
fprint_reg_help (st, dptr);
return SCPE_OK;
}

const char *slu_description (DEVICE *dptr)
{
return "KA820 serial-line units 1-3";
}

/* Control store patches (KA820 Technical Manual 2.1.5, 3.4.2.3, figure
   3-5, appendix F: WCSA, WCSD, WCSL; appendix H: EEPROM patch section)

   Each KA820 has 15360 40-bit ROM microwords, 1024 40-bit patch RAM words
   and 160 CAM entries.  A CAM entry holds the ROM address at which a patch
   sequence starts; the sequence is in the RAM word with the same address
   bits <9:0>.  SIMH executes no microcode: the patches are kept so that
   the program can load and read them back as on the real processor.  The
   ROM contents are not known except two test words, AAAAAAAAAA at 1555 and
   5555555555 at 2AAA (microword bits <39:0>; EBKAX test 51 reads them);
   any other unpatched ROM word reads as 0.  Words are kept in the block's
   (and read) layout: <39:32> = microword <16:9>, <31:0> = <8:0, 39,
   17:38>, each list from the most significant bit down.

   Patch block (in memory for WCSL, at 2009 8A00 in the EEPROM): 7-byte
   header (checksum <31:0>, CAM address <39:32>, number of patches <55:40>)
   and 7 bytes per patch (microword <39:0> in the order <16:9, 8:0, 39,
   17:38>, ROM address <53:40> with its bits reversed, <55> C: load the
   CAM).  The longword sum of the block, padded to a longword, must be
   6969 6969.  Reading: MTPR WCSA with the address (bits reversed) in
   <21:8>, MFPR WCSD gives the microword's <31:0> of the block layout,
   MFPR WCSA its <39:32> in <7:0>. */

#define WCS_RAM_SIZE    1024
#define WCS_CAM_SIZE    160
#define WCS_ROM_END     0x3C00                          /* ROM 0000 - 3BFF */
#define WCS_RAM_END     0x3FFC                          /* RAM 3C00 - 3FFB */
#define WCS_CHECKSUM    0x69696969
#define WCS_MAX_PATCH   0x3FC

t_uint64 wcs_ram[KA_NUM][WCS_RAM_SIZE];                 /* patch RAM, 40 bits */
int32 wcs_cam[KA_NUM][WCS_CAM_SIZE];                    /* ROM addresses, -1 = none */
int32 wcs_wcsa[KA_NUM];                                 /* WCSA as written */
int32 wcs_hi[KA_NUM];                                   /* microword <39:32> of the last read */

static int32 wcs_rev14 (int32 a)                        /* bits <0:13> <-> <13:0> */
{
int32 i, r = 0;

for (i = 0; i < 14; i++)
    if (a & (1 << i))
        r |= 1 << (13 - i);
return r;
}

/* Load a patch block; get (n) fetches byte n of the block.  FALSE if the
   checksum is wrong (then nothing is loaded). */

static t_bool wcs_load_block (int32 cpu, int32 (*get) (uint32 n, void *ctx), void *ctx)
{
uint32 np, cam, i, k, nl, sum = 0;
t_uint64 f;
int32 rom;

np = get (5, ctx) | (get (6, ctx) << 8);                /* number of patches */
if (np > WCS_MAX_PATCH)
    return FALSE;
nl = (((np + 1) * 7) + 3) / 4;                          /* longwords to sum */
for (i = 0; i < nl; i++) {
    uint32 lw = 0;
    for (k = 0; k < 4; k++)
        lw |= ((uint32) get (i * 4 + k, ctx)) << (k * 8);
    sum += lw;
    }
sim_debug (DBG_WCS, &ka_dev[cpu], "patch block: %d patches, CAM %d, sum %08X%s\n",
           np, get (4, ctx), sum, (sum != WCS_CHECKSUM) ? " (bad, not loaded)": "");
if (sum != WCS_CHECKSUM)
    return FALSE;
cam = get (4, ctx);                                     /* first CAM location */
for (i = 1; i <= np; i++) {
    f = 0;
    for (k = 0; k < 7; k++)
        f |= ((t_uint64) get (i * 7 + k, ctx)) << (k * 8);
    rom = wcs_rev14 ((int32) ((f >> 40) & 0x3FFF));     /* ROM address */
    wcs_ram[cpu][rom & (WCS_RAM_SIZE - 1)] = f & 0xFFFFFFFFFFull;
    sim_debug (DBG_WCS, &ka_dev[cpu], "  patch ROM %04X = %010llX%s\n", rom,
               (unsigned long long) (f & 0xFFFFFFFFFFull), ((f >> 55) & 1) ? " (CAM)": "");
    if ((f >> 55) & 1) {                                /* C: into the CAM */
        if (cam < WCS_CAM_SIZE)
            wcs_cam[cpu][cam] = rom;
        cam++;
        }
    }
return TRUE;
}

static int32 wcs_get_mem (uint32 n, void *ctx)          /* block in memory */
{
return ReadB (*(uint32 *) ctx + n);
}

static int32 wcs_get_eep (uint32 n, void *ctx)          /* block in the EEPROM */
{
int32 cpu = *(int32 *) ctx;
uint32 i = ((0x20098A00 - KA_EEP_BASE) >> 1) + n;

return (i < KA_EEP_SIZE) ? ka_eep[cpu][i]: 0;
}

/* MTPR WCSL: load the block at physical address pa; V set if refused */

void wcs_load (int32 pa)
{
uint32 base = (uint32) pa;

sim_debug (DBG_WCS, &ka_dev[cur_cpu], "MTPR WCSL %08X\n", pa);
if (!wcs_load_block (cur_cpu, &wcs_get_mem, &base))
    mxpr_cc_vc |= CC_V;
}

/* Power-up: patch RAM and CAM cleared, primary patches from the EEPROM */

void wcs_powerup (int32 cpu)
{
int32 i;

memset (wcs_ram[cpu], 0, sizeof (wcs_ram[cpu]));
for (i = 0; i < WCS_CAM_SIZE; i++)
    wcs_cam[cpu][i] = -1;
wcs_wcsa[cpu] = 0;
wcs_hi[cpu] = 0;
wcs_load_block (cpu, &wcs_get_eep, &cpu);               /* (count 0: nothing) */
}

void wcsa_wr (int32 val)
{
wcs_wcsa[cur_cpu] = val & 0x3FFFFF;
}

int32 wcsa_rd (void)
{
return (wcs_wcsa[cur_cpu] & 0x3FFF00) | (wcs_hi[cur_cpu] & 0xFF);
}

/* MFPR WCSD: the microword at the address in WCSA */

int32 wcsd_rd (void)
{
int32 a = wcs_rev14 ((wcs_wcsa[cur_cpu] >> 8) & 0x3FFF);
t_uint64 w = 0;
int32 i;

if (a < WCS_ROM_END) {                                  /* ROM: */
    if (a == 0x1555)                                    /* the ROM's test words */
        w = 0x55556AAAAAull;                            /* (AAAAAAAAAA) */
    else if (a == 0x2AAA)
        w = 0xAAAA955555ull;                            /* (5555555555) */
    for (i = 0; i < WCS_CAM_SIZE; i++)                  /* patched? */
        if (wcs_cam[cur_cpu][i] == a) {
            w = wcs_ram[cur_cpu][a & (WCS_RAM_SIZE - 1)];
            break;
            }
    }
else if (a < WCS_RAM_END)                               /* patch RAM */
    w = wcs_ram[cur_cpu][a & (WCS_RAM_SIZE - 1)];
wcs_hi[cur_cpu] = (int32) ((w >> 32) & 0xFF);
sim_debug (DBG_WCS, &ka_dev[cur_cpu], "WCSD read, address %04X: %010llX\n", a, (unsigned long long) w);
return (int32) (w & 0xFFFFFFFF);
}

/* An IPINTR from the KA820 at node src to the nodes in mask (MTPR IPIR,
   BCICSR IPINTR/STOP FORCE).  A receiving KA820's BIIC takes it only if
   its IPINTR mask register has the source node's bit (<31:16>); it notes
   the source in its IPINTR source register.  A request stays until the
   processor takes it. */

void ka_send_ipintr (int32 src, uint32 mask)
{
int32 c;

for (c = 0; c < KA_NUM; c++) {
    if ((c == 1) && (ka_dev[1].flags & DEV_DIS))        /* no attached KA820 */
        continue;
    if (!((mask >> ka_node (c)) & 1))                   /* not a destination */
        continue;
    if (!((ka_biic[c].imsk >> (16 + src)) & 1)) {       /* masked out */
        sim_debug (DBG_MP, &ka_dev[1], "IPINTR from node %d to KA%d blocked by its mask %08X\n",
                   src, c, ka_biic[c].imsk);
        continue;
        }
    ka_biic[c].isrc |= 1u << (16 + src);                /* source */
    MP_BSET (ipir, 1 << c);
    cpu_mp_ipi (c);                                     /* delivered at once */
    }                                                   /* (vax_cpu.c, known */
}                                                       /* issue 243) */

/* The KA820 cache as software sees it (KA820 TM appendix F: CADR, CACHEX;
   appendix E: PCntl CSR WWPE <23>, WWPO <15>).  SIMH keeps no cache
   contents; it models what a program can observe:

   - CADR <0> disables the cache (CADR reads <0> and <3> = 1).  A memory
     read and instruction fetch then goes to the bus each time and costs
     simulated time (here one instruction's worth: the diagnostic
     supervisor calibrates its delay loops with the cache off, so a much
     higher cost makes its waits far too long), so a program runs slower
     (EBKAX test 45).  The MAR then holds the address of the last memory read.
   - While WWPE (WWPO) is set in the PCntl CSR, whatever goes into the
     cache gets wrong parity in its even (odd) bytes: the octaword filled
     by a read, the bytes of a write.  A later read of such a byte from
     the cache takes machine check 08 (cache data parity, EBKAX test 47).
     A write without the force, MTPR CACHEX or disabling the cache clears
     the marks.

   ka_cache_ctl tells the hooks in vax_mmu.h whether any of this is active,
   so the normal path costs one test per access. */

#define KA_CADR_DIS     0x00000001                      /* cache disabled */
#define KA_CADR_RD1     0x00000008                      /* reads as 1 */
#define KA_CACHE_MISS   1                               /* cost of a read, insts */
#define KA_CBAD_MAX     64                              /* marked longwords */

int32 ka_cache_ctl = 0;
static int32 ka_cadr[KA_NUM] = { 0 };                   /* (declared above: SAVE) */
static struct {
    uint32      lw;                                     /* longword address */
    uint32      bytes;                                  /* bytes with bad parity */
    } ka_cbad[KA_NUM][KA_CBAD_MAX];
static int32 ka_ncbad[KA_NUM] = { 0 };

/* MP=PROCESSES (vax_mp.c): what the KA1's process keeps, what both
   processes share, and what the primary does for it */

static int32 ka_mp_call (int32 a, int32 b)              /* primary: the vector of */
{                                                       /* a KA1 serial-line unit */
return slu_vector ();                                   /* (cur_cpu = 1) */
}

static int32 ka_mp_ncpu (void)                          /* the CPUs: KA0, and KA1 if */
{                                                       /* enabled */
return (ka_dev[1].flags & DEV_DIS)? 1: 2;
}

void ka_mp_setup (void)
{
extern int32 slu_int_h[KA_NUM], tmr_int_h, tto_int_h, ipir_h, tmr1_iccs_h;
extern uint32 tmr1_nicr_h;
extern int32 tto_csr[KA_NUM], mchk_flag[KA_NUM];
extern UNIT tto_unit[];

mp_model_ok = 1;
mp_call = &ka_mp_call;
mp_cpu_count = &ka_mp_ncpu;                             /* KA1 enabled: 2 */
mp_share ((void **) &slu_int_p, slu_int_h, sizeof (slu_int_h));
mp_share ((void **) &tmr_int_p, &tmr_int_h, sizeof (tmr_int_h));
mp_share ((void **) &tto_int_p, &tto_int_h, sizeof (tto_int_h));
mp_share ((void **) &ipir_p, &ipir_h, sizeof (ipir_h));
mp_share ((void **) &tmr1_iccs_p, &tmr1_iccs_h, sizeof (tmr1_iccs_h));
mp_share ((void **) &tmr1_nicr_p, &tmr1_nicr_h, sizeof (tmr1_nicr_h));
mp_register_unit (&tto_unit[1], 1);                     /* its console output */
mp_register_state (tto_csr, sizeof (tto_csr[0]));
mp_register_state (mchk_flag, sizeof (mchk_flag[0]));
mp_register_state (ka_cadr, sizeof (ka_cadr[0]));
mp_register_state (ka_cbad, sizeof (ka_cbad[0]));
mp_register_state (ka_ncbad, sizeof (ka_ncbad[0]));
mp_register_state (wcs_ram, sizeof (wcs_ram[0]));
mp_register_state (wcs_cam, sizeof (wcs_cam[0]));
mp_register_state (wcs_wcsa, sizeof (wcs_wcsa[0]));
mp_register_state (wcs_hi, sizeof (wcs_hi[0]));
mp_register_abort_state_cpu (&ka_pcsr[0], sizeof (ka_pcsr[0]), sizeof (ka_pcsr[0]));
}

extern int32 mctl_ecc_diag;

static void ka_cache_upd (void)
{
int32 c;

ka_cache_ctl = mctl_ecc_diag;                           /* (MS820 ECC diagnostic) */
for (c = 0; c < KA_NUM; c++)
    if ((ka_cadr[c] & KA_CADR_DIS) || ka_ncbad[c] ||
        (ka_pcsr[c] & (PCSR_WWPE | PCSR_WWPO)))
        ka_cache_ctl = 1;
}

/* Bytes pa ... pa+lnt-1: mask per longword, for each longword touched */

static void ka_cache_mark (int32 cpu, uint32 lw, uint32 bytes, t_bool bad)
{
int32 i;

for (i = 0; i < ka_ncbad[cpu]; i++) {
    if (ka_cbad[cpu][i].lw == lw) {
        if (bad)
            ka_cbad[cpu][i].bytes |= bytes;
        else ka_cbad[cpu][i].bytes &= ~bytes;
        if (ka_cbad[cpu][i].bytes == 0)                 /* clean again: */
            ka_cbad[cpu][i] = ka_cbad[cpu][--ka_ncbad[cpu]];
        return;
        }
    }
if (bad && (ka_ncbad[cpu] < KA_CBAD_MAX)) {
    ka_cbad[cpu][ka_ncbad[cpu]].lw = lw;
    ka_cbad[cpu][ka_ncbad[cpu]].bytes = bytes;
    ka_ncbad[cpu]++;
    }
}

void ka_cache_wr (uint32 pa, int32 lnt)
{
uint32 a, end = pa + (uint32) lnt;
uint32 force = 0;

if (ka_cadr[cur_cpu] & KA_CADR_DIS)                     /* not via the cache */
    return;
if (ka_pcsr[cur_cpu] & PCSR_WWPE)                       /* even bytes */
    force |= 0x5;
if (ka_pcsr[cur_cpu] & PCSR_WWPO)                       /* odd bytes */
    force |= 0xA;
for (a = pa & ~3u; a < end; a += 4) {                   /* each longword */
    uint32 bytes = 0, b;
    for (b = 0; b < 4; b++)
        if (((a + b) >= pa) && ((a + b) < end))
            bytes |= 1u << b;
    if (bytes & force)
        ka_cache_mark (cur_cpu, a, bytes & force, TRUE);
    if (bytes & ~force)
        ka_cache_mark (cur_cpu, a, bytes & ~force, FALSE);
    }
ka_cache_upd ();
}

void ka_cache_rd (uint32 pa, int32 lnt)
{
uint32 a, end = pa + (uint32) lnt;
int32 i;

if (ka_cadr[cur_cpu] & KA_CADR_DIS) {                   /* cache off: the bus */
    sim_interval -= KA_CACHE_MISS;                      /* (slower) */
    bi_last_mar = 0xC0000000 | (pa & 0x3FFFFFF0);       /* MAR: the read */
    return;
    }
for (a = pa & ~3u; a < end; a += 4) {
    for (i = 0; i < ka_ncbad[cur_cpu]; i++) {
        if (ka_cbad[cur_cpu][i].lw == a) {
            uint32 bytes = 0, b;
            for (b = 0; b < 4; b++)
                if (((a + b) >= pa) && ((a + b) < end))
                    bytes |= 1u << b;
            if (ka_cbad[cur_cpu][i].bytes & bytes) {    /* bad parity read: */
                ka_cbad[cur_cpu][i] = ka_cbad[cur_cpu][--ka_ncbad[cur_cpu]];
                ka_cache_upd ();                        /* (the line goes) */
                bi_mchk_cache ();                       /* machine check 08 */
                }
            }
        }
    }
if (ka_pcsr[cur_cpu] & (PCSR_WWPE | PCSR_WWPO)) {       /* fill with wrong parity: */
    uint32 force = ((ka_pcsr[cur_cpu] & PCSR_WWPE) ? 0x5: 0) |
                   ((ka_pcsr[cur_cpu] & PCSR_WWPO) ? 0xA: 0);
    for (a = pa & ~0xFu; a < end; a += 16) {            /* each octaword filled */
        uint32 l;
        for (l = 0; l < 16; l += 4)
            ka_cache_mark (cur_cpu, a + l, force, TRUE);
        }
    ka_cache_upd ();
    }
}

/* Instruction fetch from memory: with the cache off each longword comes
   from the bus */

void ka_cache_ifetch (uint32 pa)
{
if (ka_cadr[cur_cpu] & KA_CADR_DIS) {
    sim_interval -= KA_CACHE_MISS;
    bi_last_mar = 0xC0000000 | (pa & 0x3FFFFFF0);
    }
}

int32 cadr_rd (void)
{
return (ka_cadr[cur_cpu] & KA_CADR_DIS) | KA_CADR_RD1;
}

void cadr_wr (int32 val)
{
ka_cadr[cur_cpu] = val & KA_CADR_DIS;
if (val & KA_CADR_DIS)                                  /* off: contents gone */
    ka_ncbad[cur_cpu] = 0;
ka_cache_upd ();
}

void cachex_wr (int32 val)
{
ka_ncbad[cur_cpu] = 0;                                  /* invalidated */
ka_cache_upd ();
}

/* For the MS820: re-evaluate the memory hooks; a corrected read (CRD) */

void ka_cache_check (void)
{
ka_cache_upd ();
}

void ka_crd (void)
{
if (ka_pcsr[cur_cpu] & PCSR_CRDEN) {                    /* PCntl CSR: CRD enabled */
    ka_pcsr[cur_cpu] |= PCSR_CRDINT;
    crd_err = 1;                                        /* IPL 1A, vector 54 */
    }
}
