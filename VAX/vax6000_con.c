/* vax6000_con.c: VAX 6000 native console: BOOT, CCA, halts and restarts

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

   22-Dec-2026  Ulli    BOOT KDMn (KDM70s): R0 = 43 (BTD$K_KDM70), R1<7:4> =
                        XMI node; needs SET CPU VMB=file (the built-in VMB
                        has no KDM70 boot code)
   22-Dec-2026  Ulli    VAX 6500: SIMH's built-in VMB sees a KA64A SID at
                        its SID read and RCSR; VAX 6600: BOOT needs VMB.EXE
   22-Dec-2026  Ulli    VAX 6400 CCA (EK-640EB-TM-002 figure 3-31, table
                        3-19): revision 4, CCA$Q_VEC_ENABLED, VEC_PRESENT and
                        VEC_REVISION for the CPUs with an FV64A (VMS V5.5's
                        SYSLOA9RR uses the vector processor only with
                        revision 4 or more and the CPU's VEC_ENABLED bit)
   22-Dec-2026  Ulli    The secondaries' consoles (phase 5): CCA entries for
                        every KA62A, console mode on a halt, the CCA RX
                        commands D/G and START, console functions F02-F04
   22-Dec-2026  Ulli    First version (docs/VAX6000_plan.md, phase 4)

   The VAX 6200's console program is in the KA62A's ROM (DEC: EK-620AA-TM-
   001, 3.7 and 3.8); no ROM image is used (decision D-2).  This file does
   in SIMH what the console does for VMS:

   - BOOT dev{/R5:flags}: the registers of table 3-11 (R0 the VMB device
     type, R1 <7:4> the XMI node of the DWMBA and <3:0> the VAXBI node, R2
     the Unibus CSR for a disk behind the DWBUA, R3 the unit, R5 the boot
     flags, R7 the CCA), the console communications area (CCA, 3.8.2) and
     the memory bitmap at the top of memory, then VMB (an attached file,
     SET CPU VMB=file, or SIMH's built-in VMB, decision D-3) at 200 with
     SP = PC = 200 (the block of good memory starts at 0).
   - Console entry (con_halt): if the operating system asked for a reboot
     (CCA HFLAG REBOOT), the last BOOT command again.  A HALT instruction
     is an error halt (3.7.3.1): the console restarts the operating
     system through its restart parameter block (RPB: R10 halt PC, R11
     halt PSL, AP halt code, SP = RPB + 200, PC the restart address),
     unless this CPU's restart is already in progress (CCA$Q_RESTARTIP,
     the RPB's own flag) or no RPB is found; then it boots (3.7.3.2),
     unless a boot is in progress (CCA HFLAG BOOTIP).  CTRL/P (or a node
     halt) stops the simulator in "console mode"; CONTINUE resumes.
     SET CPU SIMHALT makes every HALT instruction stop the simulator.

   Decided by Claude (the manual leaves it open), for review:
   - the CCA is the top 7 pages of memory (3200 bytes, 16 node buffers),
     the bitmap the pages below it; CCA$B_NPROC 16; CCA$B_REVISION 2
     (VMS V5.5's SYSLOA9CC enables the second-level cache only when the
     revision is at least 2 and HFLAG USE_ECACHE and ECACHE_CLEARABLE are
     set; with revision 1 it prints "Secondary cache disabled");
     the boot CPU's CCA$Q_HW_REVISION: CVAX, SSC and FPA revision 1.0,
     COM_GRP 1 with COPR set, module revision "A1"; HFLAG USE_ICACHE,
     USE_ECACHE and ECACHE_CLEARABLE set (phase 0: VMS enables the
     caches only when they are);
   - SET CPU SERIAL=n gives CCA$Q_SERIALNUM (default 0).
*/

#include "vax_defs.h"

#define BOOT_CODE_FILENAME "vmb.exe"
#include "vax_vmb_exe.h"                                /* SIMH's built-in VMB */

/* CCA (EK-620AA-TM-001 figure 3-21, table 3-14; checked on the page
   images, phase 0) */

#define CCA_BASE        0x00                            /* own address */
#define CCA_SIZE        0x04                            /* size (word) */
#define CCA_IDENT       0x06                            /* "CC" (word) */
#define CCA_NPROC       0x08                            /* processors (byte) */
#define CCA_CHKSUM      0x09                            /* sum of bytes 0-8 */
#define CCA_HFLAG       0x0A
#define CCA_REVISION    0x0B
#define CCA_READY       0x0C                            /* quadword masks */
#define CCA_CONSOLE     0x14
#define CCA_ENABLED     0x1C
#define CCA_BITMAP_SZ   0x24
#define CCA_BITMAP      0x28
#define CCA_BITMAP_CK   0x2C
#define CCA_TK50_NODE   0x30
#define CCA_SECSTART    0x34
#define CCA_RESTARTIP   0x3C
#define CCA_USER_HALTED 0x50
#define CCA_SERIALNUM   0x58
#define CCA_HW_REV      0x60                            /* 16 quadwords */
#define CCA_VEC_ENABLED 0xE0                            /* VAX 6400, revision 4: */
#define CCA_VEC_PRESENT 0xE8                            /* quadword masks, */
#define CCA_VEC_REV     0xF0                            /* 16 longwords */
#define CCA_BUF         0x200                           /* node buffers */
#define CCA_BUFSIZE     0xA8
#define CCA_LNT         3200                            /* bytes */
#define CCA_PAGES       ((CCA_LNT + 511) / 512)

#define HF_BOOTIP       0x01                            /* HFLAG bits */
#define HF_USE_ICACHE   0x02
#define HF_USE_ECACHE   0x04
#define HF_ECACHE_CLR   0x08
#define HF_REBOOT       0x10
#define HF_REPROMPT     0x20
#define HF_CON_REBOOT   0x40

#define COM_GRP_DEF     0x41                            /* COPR, group 1 */
#define CCA_REV_6400    4                               /* VAX 6400 (vector fields) */
#define CCA_REV_DEF     2                               /* CCA$B_REVISION: VMS */
                                                        /* enables the second-level
                                                           cache only from 2 on */

/* Boot devices: VMB device types (BTD$K_...) */

struct boot_dev {
    const char          *name;
    int32               code;
    int32               let;
    };

static struct boot_dev boot_tab[] = {
    { "KDB", BOOT_BDA, 0 },                             /* KDB50: VAXBI node in R1 */
    { "KDM", BOOT_KDM70, 0 },                           /* KDM70s: XMI node in */
    { "KDMB", BOOT_KDM70, 0 },                          /* R1<7:4> (VMB) */
    { "KDMC", BOOT_KDM70, 0 },
    { "KDMD", BOOT_KDM70, 0 },
    { "RQ", BOOT_UDA, 1 << 24 },                        /* UDA50 behind the DWBUA */
    { "RQB", BOOT_UDA, 1 << 24 },
    { "RQC", BOOT_UDA, 1 << 24 },
    { "RQD", BOOT_UDA, 1 << 24 },
    { NULL }
    };

char cpu_boot_cmd[CBUFSIZE] = { 0 };                    /* last BOOT command */
static char vmb_file[CBUFSIZE] = { 0 };                 /* SET CPU VMB= */
uint32 con_cca = 0;                                     /* CCA address, 0 = none */
uint32 sys_serial = 0;                                  /* SET CPU SERIAL= */

#define KADEB_CON       0x0200                          /* KA debug flag CON */
extern DEVICE ka_dev;
extern int32 ka_cur_node (void);
extern void ka_halt_save (int32 code, int32 cc);
extern void ka_halt_save_cpu (int32 cpu, int32 code, int32 pc, int32 psl);
extern int32 ka_cpu_node (int32 cpu);
extern t_bool cpu_mp_run[];
extern void cpu_setreg (int32 cpu, int32 rg, int32 val);
extern void cpu_start (int32 cpu, uint32 addr);
extern int32 xbi_xmi_node_of_bi (int32 bi);
extern int32 uba_node (void);

t_stat vax6000_boot (int32 flag, CONST char *ptr);
t_stat vax6000_boot_parse (int32 flag, CONST char *ptr);

/* Special boot command, overrides regular boot */

CTAB vax6000_cmd[] = {
    { "BOOT", &vax6000_boot, RU_BOOT,
      "bo{ot} <device>{/R5:flg} boot device\n"
      "                         type HELP CPU to see bootable devices\n", NULL, &run_cmd_message },
    { NULL }
    };

/* R1 for a device on VAXBI nexus n: <7:4> its DWMBA's XMI node, <3:0> the
   VAXBI node */

static int32 con_bi_r1 (int32 nexus)
{
return (xbi_xmi_node_of_bi (BI_NEXUS_BI (nexus)) << 4) | BI_NEXUS_NODE (nexus);
}

/* Is there a valid CCA at con_cca? (3.8.2's search: own address, "CC",
   byte checksum) */

static t_bool con_cca_ok (void)
{
uint32 i, sum;

if ((con_cca == 0) || ((con_cca + CCA_LNT) > (uint32) MEMSIZE))
    return FALSE;
if (((uint32) ReadLP (con_cca + CCA_BASE) != con_cca) ||
    (((ReadLP (con_cca + CCA_SIZE) >> 16) & 0xFFFF) != 0x4343))
    return FALSE;
for (i = sum = 0; i < CCA_CHKSUM; i++)
    sum = sum + (uint32) ReadB (con_cca + i);
return ((sum & 0xFF) == (uint32) ReadB (con_cca + CCA_CHKSUM));
}

static void con_cca_bit (uint32 ofs, int32 node, t_bool set)
{
uint32 pa = con_cca + ofs + (node >> 3);
int32 b = ReadB (pa);

b = set ? (b | (1 << (node & 7))) : (b & ~(1 << (node & 7)));
WriteB (pa, b);
}

static t_bool con_cca_tst (uint32 ofs, int32 node)
{
return ((ReadB (con_cca + ofs + (node >> 3)) >> (node & 7)) & 1);
}

/* Build the CCA and the bitmap at the top of memory, as the boot CPU does
   after a system reset (3.7.2.6) */

static void con_build_cca (void)
{
uint32 cca = ((uint32) MEMSIZE - CCA_PAGES * 512);
uint32 pages = (uint32) MEMSIZE >> 9;
uint32 bmsize = (((pages + 63) >> 6) << 3);             /* bytes, even longwords */
uint32 bitmap = (cca - bmsize) & ~0x1FFu;               /* page aligned */
uint32 i, sum, first_used;
int32 c;

for (i = 0; i < CCA_PAGES * 512; i = i + 4)             /* clear the CCA */
    WriteLP (cca + i, 0);
WriteLP (cca + CCA_BASE, cca);
WriteLP (cca + CCA_SIZE, (0x4343 << 16) | CCA_LNT);     /* "CC", size */
WriteLP (cca + CCA_NPROC, 16 |                         /* NPROC, HFLAG, REVISION */
    ((HF_USE_ICACHE | HF_USE_ECACHE | HF_ECACHE_CLR) << 16) |
    ((sys_ka64a? CCA_REV_6400: CCA_REV_DEF) << 24));
WriteLP (cca + CCA_BITMAP_SZ, bmsize);
WriteLP (cca + CCA_BITMAP, bitmap);
WriteLP (cca + CCA_SERIALNUM, sys_serial);
con_cca = cca;
for (c = 0; c < KA_NCPU; c++) {                         /* every KA62A */
    int32 n = ka_cpu_node (c);
    WriteLP (cca + CCA_HW_REV + n * 8,                  /* CVAX, SSC, FPA 1.0, */
        0x10 | (0x10 << 8) | (0x10 << 16) | (COM_GRP_DEF << 24)); /* COM_GRP */
    WriteLP (cca + CCA_HW_REV + n * 8 + 4, 0x20203141); /* "A1  " */
    if (vec_attached (c)) {                             /* its FV64A: enabled */
        con_cca_bit (CCA_VEC_ENABLED, n, TRUE);         /* (EEPROM), working */
        con_cca_bit (CCA_VEC_PRESENT, n, TRUE);         /* (self-test), its */
        WriteLP (cca + CCA_VEC_REV + n * 4, vec_mod_rev ()); /* MOD_REV */
        }
    con_cca_bit (CCA_ENABLED, n, TRUE);                 /* it may leave the */
    if (c != 0)                                         /* console; the */
        con_cca_bit (CCA_CONSOLE, n, TRUE);             /* secondaries wait */
    }                                                   /* in it */
for (i = sum = 0; i < CCA_CHKSUM; i++)
    sum = sum + (uint32) ReadB (cca + i);
WriteB (cca + CCA_CHKSUM, sum & 0xFF);
first_used = bitmap >> 9;                               /* bitmap: all pages good */
for (i = 0; i < bmsize; i = i + 4) {                    /* but the bitmap's and */
    uint32 w = 0, b;                                    /* the CCA's */
    for (b = 0; b < 32; b++) {
        uint32 pg = i * 8 + b;
        if ((pg < pages) && (pg < first_used))
            w = w | (1u << b);
        }
    WriteLP (bitmap + i, w);
    }
}

/* Console entry (only reached with SET CPU CONHALT for a HALT
   instruction; always for CTRL/P and node halt) */

static t_stat con_reboot (void)
{
if ((cpu_boot_cmd[0] == 0) ||                           /* saved boot cmd? */
    (vax6000_boot_parse (0, cpu_boot_cmd) != SCPE_OK) || /* reparse the boot cmd */
    (reset_all (0) != SCPE_OK) ||                       /* reset the world */
    (cpu_boot (0, NULL) != SCPE_OK))                    /* set up boot code */
    return SCPE_IERR;
return SCPE_OK;
}

static int32 con_find_rpb (void)                        /* RPB (figure 3-20), -1 */
{
uint32 pa, rst, sum, top = (con_cca != 0) ? con_cca : (uint32) MEMSIZE;
int32 i;

for (pa = 0; (pa + 0x200) <= top; pa = pa + 0x200) {
    if ((uint32) ReadLP (pa) != pa)
        continue;
    rst = (uint32) ReadLP (pa + 4);
    if ((rst == 0) || ((rst + 31 * 4) > (uint32) MEMSIZE))
        continue;
    for (i = 0, sum = 0; i < 31; i++)
        sum = sum + (uint32) ReadLP (rst + 4 * i);
    if (sum == (uint32) ReadLP (pa + 8))
        return (int32) pa;
    }
return -1;
}

int32 con_halt (int32 code, int32 cc)
{
int32 node = ka_cur_node ();
int32 hpc = PC, hpsl = PSL | cc, rpb;
t_bool cca = con_cca_ok ();

ka_halt_save (code, cc);                                /* SAVPC, SAVPSL */
if (cca && (ReadB (con_cca + CCA_HFLAG) & HF_REBOOT)) { /* reboot requested */
    WriteB (con_cca + CCA_HFLAG, ReadB (con_cca + CCA_HFLAG) & ~HF_REBOOT);
    sim_printf ("\r\n%%SIM-INFO: VAX 6000 console: reboot requested by the operating system\r\n");
    if (con_reboot () != SCPE_OK)
        ABORT (STOP_BOOT);
    return 0;
    }
if (code != CON_HLTINS) {                               /* CTRL/P, node halt: */
    if (cca) {                                          /* console mode */
        con_cca_bit (CCA_CONSOLE, node, TRUE);
        con_cca_bit (CCA_USER_HALTED, node, TRUE);
        }
    sim_printf ("\r\n%%SIM-INFO: VAX 6000 console: ?02 External halt (CTRL/P, BREAK or node halt), PC: %08X, PSL: %08X\r\n",
                hpc, hpsl);
    ABORT (STOP_HALT);
    }
sim_printf ("\r\n%%SIM-INFO: VAX 6000 console: ?06 HALT instruction, PC: %08X, PSL: %08X\r\n",
            hpc, hpsl);
if (((rpb = con_find_rpb ()) >= 0) &&                   /* restart: RPB, not */
    ((ReadLP (rpb + 0xC) & 1) == 0) &&                  /* in progress */
    (!cca || !con_cca_tst (CCA_RESTARTIP, node))) {
    if (cca)
        con_cca_bit (CCA_RESTARTIP, node, TRUE);
    sim_printf ("%%SIM-INFO: restarting the operating system (RPB at %08X)\r\n", rpb);
    R[10] = hpc;                                        /* halt PC, PSL, code */
    R[11] = hpsl;
    R[nAP] = CON_HLTINS >> 8;
    mapen = 0;
    PSL = PSL_IS | PSL_IPL1F;
    SP = rpb + 0x200;
    zap_tb (1);
    JUMP ((uint32) ReadLP (rpb + 4));
    return 0;
    }
sim_printf ("%%SIM-INFO: restart failed (%s)\r\n", (rpb < 0) ? "no restart parameter block" :
            "restart already in progress");
if (cca && (ReadB (con_cca + CCA_HFLAG) & HF_BOOTIP)) {
    sim_printf ("%%SIM-INFO: a bootstrap is in progress: no new bootstrap\r\n");
    ABORT (STOP_HALT);
    }
if (con_reboot () != SCPE_OK)                           /* failing restart: boot */
    ABORT (STOP_HALT);
sim_printf ("%%SIM-INFO: bootstrapping\r\n");
return 0;
}

/* BOOT dev{/R5:flags} */

t_stat vax6000_boot (int32 flag, CONST char *ptr)
{
t_stat r;

r = vax6000_boot_parse (flag, ptr);                     /* parse the boot cmd */
if (r != SCPE_OK) {                                     /* error? */
    if (r >= SCPE_BASE) {                               /* message available? */
        sim_printf ("%s\n", sim_error_text (r));
        r |= SCPE_NOMESSAGE;
        }
    return r;
    }
strlcpy (cpu_boot_cmd, ptr, sizeof (cpu_boot_cmd));     /* save for reboot */
return run_cmd (flag, "CPU");
}

t_stat vax6000_boot_parse (int32 flag, CONST char *ptr)
{
char gbuf[CBUFSIZE];
char *slptr;
const char *regptr;
int32 i, r5v, unitno;
DEVICE *dptr;
UNIT *uptr;
DIB *dibp;
t_stat r;

if (!ptr || !*ptr)
    return SCPE_2FARG;
if ((ptr = get_sim_sw (ptr)) == NULL)                   /* get switches */
    return SCPE_INVSW;
regptr = get_glyph (ptr, gbuf, 0);                      /* get glyph */
if ((slptr = strchr (gbuf, '/'))) {                     /* found slash? */
    regptr = strchr (ptr, '/');                         /* locate orig */
    *slptr = 0;                                         /* zero in string */
    }
dptr = find_unit (gbuf, &uptr);                         /* find device */
if ((dptr == NULL) || (uptr == NULL))
    return SCPE_ARG;
if (dptr->flags & DEV_DIS)
    return sim_messagef (SCPE_NOFNC, "%s is disabled\n", dptr->name);
dibp = (DIB *) dptr->ctxt;
unitno = (int32) (uptr - dptr->units);
r5v = 0;
/* coverity[NULL_RETURNS] */
if ((strncmp (regptr, "/R5:", 4) == 0) ||
    (strncmp (regptr, "/R5=", 4) == 0) ||
    (strncmp (regptr, "/r5:", 4) == 0) ||
    (strncmp (regptr, "/r5=", 4) == 0)) {
    r5v = (int32) get_uint (regptr + 4, 16, LMASK, &r);
    if (r != SCPE_OK)
        return r;
    }
else if (*regptr != 0)
    return SCPE_ARG;
for (i = 0; boot_tab[i].name != NULL; i++) {
    if (strcmp (dptr->name, boot_tab[i].name) == 0) {
        R[0] = boot_tab[i].code;
        if (boot_tab[i].code == BOOT_BDA) {             /* VAXBI disk adapter */
            R[1] = con_bi_r1 ((int32) (dibp->ba & BI_NEXUS_MASK));
            R[2] = 0;
            }
        else if (boot_tab[i].code == BOOT_KDM70) {      /* KDM70: its XMI node */
            R[1] = (int32) ((dibp->ba & 0xF) << 4);     /* (VMB: node space at */
            R[2] = 0;                                   /* 2180 0000 + 8 0000 * */
            }                                           /* R1<7:4>) */
        else {                                          /* behind the DWBUA */
            R[1] = con_bi_r1 (uba_node ());
            R[2] = boot_tab[i].let | (dibp->ba & UBADDRMASK);
            }
        R[3] = unitno;
        R[4] = 0;
        R[5] = r5v;
        return SCPE_OK;
        }
    }
return sim_messagef (SCPE_NOFNC, "%s is not a boot device of the VAX 6000 (HELP CPU)\n", dptr->name);
}

/* Bootstrap: CCA and bitmap, VMB at 200 (R0-R5 from the BOOT command) */

t_stat cpu_boot (int32 unitno, DEVICE *dptr)
{
t_stat r;
int32 node;

if ((R[0] == BOOT_KDM70) && (vmb_file[0] == 0))         /* built-in VMB: no KDM70 */
    return sim_messagef (SCPE_NOFNC, "SIMH's built-in VMB has no KDM70 boot code: SET CPU VMB=file with the\n"
                         "VMB.EXE of a VMS disk (VMS V5.5 or later; [SYSEXE]VMB.EXE) first\n");
if (sys_ka66a && (vmb_file[0] == 0))                    /* built-in VMB: no KA66A */
    return sim_messagef (SCPE_NOFNC, "SIMH's built-in VMB does not know the KA66A: SET CPU VMB=file with the\n"
                         "VMB.EXE of a VMS disk (VMS V5.5 or later; [SYSEXE]VMB.EXE) first\n");
con_build_cca ();
node = ka_cur_node ();
WriteB (con_cca + CCA_HFLAG, ReadB (con_cca + CCA_HFLAG) | HF_BOOTIP);
if (vmb_file[0])                                        /* SET CPU VMB=file */
    r = cpu_load_bootcode (vmb_file, NULL, 0, FALSE, 0x200);
else
    r = cpu_load_bootcode (BOOT_CODE_FILENAME, BOOT_CODE_ARRAY, BOOT_CODE_SIZE, FALSE, 0x200);
if (r != SCPE_OK)
    return r;
R[6] = 0;
R[7] = (int32) con_cca;                                 /* the CCA */
R[8] = R[9] = 0;
R[10] = R[11] = 0;                                      /* halt PC, PSL */
R[nAP] = CON_PWRUP >> 8;                                /* halt code */
R[nFP] = 0;
SP = PC = 0x200;                                        /* good memory + 200 */
sim_debug (KADEB_CON, &ka_dev, "BOOT: R0 %X R1 %X R2 %X R3 %X R5 %X, CCA %08X (node %X)\n",
           R[0], R[1], R[2], R[3], R[5], con_cca, node);
return SCPE_OK;
}

/* SIMH's built-in VMB predates the KA65A and KA66A: it halts on their SID
   CPU types (12, 13) and reads the KA64A's RCSR (node + 10).  So the
   XMI-2 CPUs show it the KA64A's SID type 0B, whose XMI code is the same,
   at its one SID read (the MFPR at 5FF6 of the image loaded at 200), and
   answer RCSR while memory management is off.  SYSBOOT, which VMB loads
   into the same low memory, reads the real SID (it picks SYSLOA1202 or
   SYSLOA1302 with it), and so does VMS.  A VMB.EXE from the VMS disk (SET
   CPU VMB=file) sees the real KA65A throughout.  The KA66A cannot be shown
   as a KA64A (no RSSC, other private space): its BOOT needs VMS's VMB.EXE
   (SET CPU VMB=file; cpu_boot says so). */

#define CON_VMB_SID_PC  0x5FF6                          /* built-in VMB's MFPR SID */

t_bool con_vmb_old_sid (void)                           /* fake SID now? */
{
return sys_ka65a && (vmb_file[0] == 0) && !mapen && (fault_PC == CON_VMB_SID_PC);
}

t_bool con_vmb_old_rcsr (void)                          /* answer RCSR now? */
{
return sys_ka65a && (vmb_file[0] == 0) && !mapen;
}

/* SET CPU VMB=file / VMB=BUILTIN */

t_stat cpu_set_vmb (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
if ((cptr == NULL) || (*cptr == 0))
    return SCPE_ARG;
if (strcasecmp (cptr, "BUILTIN") == 0)
    vmb_file[0] = 0;
else {
    FILE *f = sim_fopen (cptr, "rb");

    if (f == NULL)
        return sim_messagef (SCPE_OPENERR, "VMB file %s not found\n", cptr);
    fclose (f);
    strlcpy (vmb_file, cptr, sizeof (vmb_file));
    }
return SCPE_OK;
}

t_stat cpu_show_vmb (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
fprintf (st, "VMB=%s", vmb_file[0]? vmb_file: "built-in");
return SCPE_OK;
}

/* SET CPU SERIAL=n (CCA$Q_SERIALNUM) */

t_stat cpu_set_serial (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
t_stat r;
uint32 v;

if ((cptr == NULL) || (*cptr == 0))
    return SCPE_ARG;
v = (uint32) get_uint (cptr, 10, 0xFFFFFFFF, &r);
if (r != SCPE_OK)
    return r;
sys_serial = v;
return SCPE_OK;
}

t_stat cpu_show_serial (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
fprintf (st, "serial=%u", sys_serial);
return SCPE_OK;
}

/* Console part of HELP CPU */

/* Console functions VMS writes to TXDB (<11:8> = F, the VAX convention
   for console processor requests): 02 reboot (HFLAG REBOOT), 03 clear
   this CPU's restart in progress flag (CCA$Q_RESTARTIP), 04 clear the
   bootstrap in progress flag (HFLAG BOOTIP).  VMS V5.5 writes F03 on each
   CPU after it has started (seen on the secondaries, phase 5). */

void con_txdb_func (int32 cpu, int32 fnc)
{
int32 node = ka_cpu_node (cpu);

sim_debug (KADEB_CON, &ka_dev, "CPU %d: console function %02X\n", cpu, fnc);
if (!con_cca_ok ())
    return;
switch (fnc) {
    case 0x02:                                          /* reboot */
        WriteB (con_cca + CCA_HFLAG, ReadB (con_cca + CCA_HFLAG) | HF_REBOOT);
        break;
    case 0x03:                                          /* clear restart in progress */
        con_cca_bit (CCA_RESTARTIP, node, FALSE);
        break;
    case 0x04:                                          /* clear boot in progress */
        WriteB (con_cca + CCA_HFLAG, ReadB (con_cca + CCA_HFLAG) & ~HF_BOOTIP);
        break;
    default:
        break;
        }
}

/* The secondaries' consoles (CPUs 1-3, 3.8): a secondary that halts
   (a HALT instruction, NHALT, NRST) enters console mode: SAVPC/SAVPSL,
   its CCA$Q_CONSOLE bit.  rxcd_halt is the core's name for it
   (vax_cpu.c, cpu_mp_stop). */

void con_sec_halt (int32 cpu, int32 code, int32 pc)
{
int32 node = ka_cpu_node (cpu);

ka_halt_save_cpu (cpu, code, pc, cpu_ctx[cpu].PSL);
if (con_cca_ok ()) {
    con_cca_bit (CCA_CONSOLE, node, TRUE);
    if (code == CON_HLTPIN)
        con_cca_bit (CCA_USER_HALTED, node, TRUE);
    }
sim_debug (KADEB_CON, &ka_dev, "CPU %d (node %X) halted, code %X, PC %08X\n", cpu, node, code >> 8, pc);
}

void rxcd_halt (int32 cpu, int32 code, int32 pc)
{
con_sec_halt (cpu, code, pc);
}

/* A halted secondary's console takes the commands the primary (VMS)
   writes into its CCA RX buffer (3.8.2, table 3-15; the commands VMS
   V5.5 sends to start a secondary were traced in phase 0):
     D/G r v    deposit general register r (hex) = v (hex)
     S a        start at a (kernel mode, IS, IPL 1F, memory management
                off, as a console START)
   Other commands are taken and ignored.  RXRDY (flags <0>) is cleared
   when the command has been read. */

static uint32 con_hex (const char **cp, t_bool *ok)
{
uint32 v = 0;
const char *p = *cp;
int32 n = 0;

while (*p == ' ')
    p++;
while (isxdigit ((unsigned char) *p)) {
    v = (v << 4) | (uint32) (isdigit ((unsigned char) *p) ? (*p - '0') : ((toupper ((unsigned char) *p) - 'A') + 10));
    p++;
    n++;
    }
*ok = (n > 0);
*cp = p;
return v;
}

static void con_sec_cmd (int32 cpu, const char *cmd)
{
const char *p = cmd;
uint32 r, v;
t_bool ok1, ok2;

while (*p == ' ')
    p++;
if ((toupper ((unsigned char) p[0]) == 'D') &&          /* DEPOSIT /G */
    (strchr (p, '/') != NULL) &&
    (toupper ((unsigned char) strchr (p, '/')[1]) == 'G')) {
    p = strchr (p, '/') + 2;
    while (isalpha ((unsigned char) *p))                /* rest of the qualifier */
        p++;
    r = con_hex (&p, &ok1);
    v = con_hex (&p, &ok2);
    if (ok1 && ok2 && (r < 16)) {
        cpu_setreg (cpu, (int32) r, (int32) v);
        sim_debug (KADEB_CON, &ka_dev, "CPU %d console: D/G %X %08X\n", cpu, r, v);
        return;
        }
    }
else if (toupper ((unsigned char) p[0]) == 'S') {       /* START */
    while (isalpha ((unsigned char) *p))
        p++;
    v = con_hex (&p, &ok1);
    if (ok1) {
        sim_debug (KADEB_CON, &ka_dev, "CPU %d console: START %08X\n", cpu, v);
        con_cca_bit (CCA_CONSOLE, ka_cpu_node (cpu), FALSE);
        con_cca_bit (CCA_USER_HALTED, ka_cpu_node (cpu), FALSE);
        cpu_start (cpu, v);
        return;
        }
    }
sim_debug (KADEB_CON, &ka_dev, "CPU %d console: command ignored: %s\n", cpu, cmd);
}

void con_poll (void)
{
int32 c, node, len, i;
uint32 buf;
char cmd[81];

if (!con_cca_ok ())
    return;
for (c = 1; c < KA_NCPU; c++) {
    if (cpu_mp_run[c])                                  /* running: no console */
        continue;
    node = ka_cpu_node (c);
    buf = con_cca + CCA_BUF + node * CCA_BUFSIZE;
    if ((ReadB (buf) & 1) == 0)                         /* RXRDY */
        continue;
    len = ReadB (buf + 5);                              /* RXLEN */
    if (len > 80)
        len = 80;
    for (i = 0; i < len; i++) {
        cmd[i] = (char) ReadB (buf + 0x58 + i);
        if ((cmd[i] == '\r') || (cmd[i] == '\n'))
            break;
        }
    cmd[i] = 0;
    WriteB (buf, ReadB (buf) & ~1);                     /* taken */
    con_sec_cmd (c, cmd);
    }
}

t_stat con_help (FILE *st)
{
fprintf (st, "Booting\n\n");
fprintf (st, "The VAX 6000 has no console ROM image; SIMH does what the KA62A console\n");
fprintf (st, "does to boot VMS:\n\n");
fprintf (st, "   sim> BOOT KDB0                      the KDB50's unit 0\n");
fprintf (st, "   sim> BOOT KDB0/R5:1                 conversational boot (VMS SYSBOOT>)\n");
fprintf (st, "   sim> BOOT RQ0                       a UDA50 disk behind the DWBUA\n");
fprintf (st, "   sim> BOOT KDM0                      a KDM70's unit 0 (needs SET CPU VMB=file)\n\n");
fprintf (st, "BOOT builds the console communications area (CCA) and the memory\n");
fprintf (st, "bitmap at the top of memory, sets R0-R5 and R7 (the CCA) as the console\n");
fprintf (st, "does, and starts VMB at 200: SIMH's built-in VMB, or a VMB.EXE copied\n");
fprintf (st, "from a VMS disk:\n\n");
fprintf (st, "   sim> SET CPU VMB=file               boot with this VMB.EXE\n");
fprintf (st, "   sim> SET CPU VMB=BUILTIN            boot with SIMH's built-in VMB\n\n");
fprintf (st, "Halts: with SET CPU CONHALT a HALT instruction enters the console, which\n");
fprintf (st, "restarts VMS through its restart parameter block, or boots again with\n");
fprintf (st, "the last BOOT command when the restart fails or VMS asked for a reboot.\n");
fprintf (st, "With SET CPU SIMHALT (the default) a HALT instruction stops the simulator.\n");
fprintf (st, "CTRL/P on the console terminal stops the simulator (console mode);\n");
fprintf (st, "CONTINUE resumes.  SET CPU SERIAL=n sets the system serial number.\n\n");
return SCPE_OK;
}
