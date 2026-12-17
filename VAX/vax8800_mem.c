/* vax8800_mem.c: VAX 8800 family memory controller (MCL)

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

   mctl         memory controller CSR0-CSR6

   17-Dec-2026  Ulli    First version (docs/VAX8800_plan.md phase 3)

   The memory controller (MCL) of the VAX 8800 family has seven CSRs at
   3E00 0000-3E00 0018 on the NMI.  What is known of them (docs/
   VAX8800_plan.md section 3.5 and 12):

   CSR0         interlock timeout, configuration; the console's boot command
                files write 020F 00F0 to it
   CSR1         decode RAM access: <28:22> select a 4 MB block of the
                memory address space (written), the low byte read back is
                that block's decode RAM entry, bit <3> "memory here" (the
                memory test of the console's VMB walks the 128 blocks and
                builds its memory descriptors from bit 3; the decode RAM's
                board numbers are not used by it and read as 0)
   CSR2         error bits <31:28>, write 1 to clear (the boot files write
                F000 0000)
   CSR4         reading it clears the memory interrupt (IPL 15, SCB 148)
   CSR5         reading it clears the NMI fault (IPL 1C, SCB 5C)

   The TDs give no complete bit table, so the simulator keeps what is
   written (CSR2's error bits excepted), never reports a memory error, and
   traces every access (SET MCTL DEBUG=REG) so that VMS's use of the CSRs
   can be compared with the documents.  Memory is error-free: no ECC or
   CRD reports.
*/

#include "vax_defs.h"

#define MCTL_NCSR       7                               /* CSR0-6 */
#define CSR1_V_BLK      22                              /* decode RAM block (= PA<28:22>) */
#define CSR1_M_BLK      0x7F
#define CSR1_MEM        0x08                            /* memory in block */
#define MCTL_BLKSIZE    (1u << 22)                      /* 4 MB per block */
#define CSR2_ERR        0xF0000000                      /* error bits W1C */

#define MCTLDEB_REG     0x01                            /* debug: CSR accesses */

int32 mctl_csr[MCTL_NCSR] = { 0 };                      /* CSRs */
int32 mctl_int = 0;                                     /* memory interrupt */

extern int32 nmi_fault_int;

t_stat mctl_reset (DEVICE *dptr);
const char *mctl_description (DEVICE *dptr);
t_stat mctl_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);

DEBTAB mctl_deb[] = {
    { "REG",   MCTLDEB_REG,  "CSR accesses" },
    { NULL, 0 }
    };

UNIT mctl_unit = { UDATA (NULL, 0, 0) };

REG mctl_reg[] = {
    { BRDATAD (CSR, mctl_csr, 16, 32, MCTL_NCSR, "CSR0-CSR6") },
    { FLDATAD (INT, mctl_int,  0, "memory interrupt request") },
    { NULL }
    };

DEVICE mctl_dev = {
    "MCTL", &mctl_unit, mctl_reg, NULL,
    1, 16, 16, 1, 16, 8,
    NULL, NULL, &mctl_reset,
    NULL, NULL, NULL,
    NULL, DEV_DEBUG, 0, mctl_deb, NULL, NULL, &mctl_help, NULL, NULL,
    &mctl_description
    };

/* CSR read: CSR4 clears the memory interrupt, CSR5 the NMI fault */

int32 mctl_rd (uint32 pa)
{
int32 rg = (int32) ((pa - MCTLBASE) >> 2);
int32 val;

if (rg >= MCTL_NCSR) {                                  /* 3E00 001C: */
    nmi_timeout (pa, NMIFSR_BUF_RD);                    /* nobody answers */
    return 0;
    }
val = mctl_csr[rg];
if (rg == 1) {                                          /* decode RAM entry */
    uint32 blk = (((uint32) val) >> CSR1_V_BLK) & CSR1_M_BLK;
    val = val & ~0xFF;
    if (((t_uint64) blk * MCTL_BLKSIZE) < (t_uint64) MEMSIZE)
        val = val | CSR1_MEM;
    }
else if (rg == 4)
    mctl_int = 0;
else if (rg == 5)
    nmi_fault_int = 0;
sim_debug (MCTLDEB_REG, &mctl_dev, "CSR%d -> %08X, PC %08X\n", rg, val, fault_PC);
return val;
}

/* CSR write: longword registers; CSR2's error bits are write 1 to clear */

void mctl_wr (uint32 pa, int32 val, int32 lnt)
{
int32 rg = (int32) ((pa - MCTLBASE) >> 2);

if (rg >= MCTL_NCSR) {
    nmi_timeout (pa, NMIFSR_BUF_WR);
    return;
    }
sim_debug (MCTLDEB_REG, &mctl_dev, "CSR%d <- %08X, PC %08X\n", rg, val, fault_PC);
if (rg == 1)                                            /* decode RAM select (the */
    mctl_csr[1] = val & ~0xFF;                          /* entries follow SET CPU nM) */
else if (rg == 2)
    mctl_csr[2] = (mctl_csr[2] & CSR2_ERR & ~val) | (val & ~CSR2_ERR);
else mctl_csr[rg] = val;
}

/* What the console's boot command files do before VMB: clear the
   interlock timeout, read CSR4 and CSR5, clear the RDS error bits */

t_stat mctl_reset_csrs (void)
{
mctl_csr[2] = mctl_csr[2] & ~CSR2_ERR;
mctl_int = 0;
nmi_fault_int = 0;
return SCPE_OK;
}

t_stat mctl_reset (DEVICE *dptr)
{
int32 i;

for (i = 0; i < MCTL_NCSR; i++)
    mctl_csr[i] = 0;
mctl_int = 0;
return SCPE_OK;
}

/* SHOW CPU MEMORY: MS88 arrays */

t_stat cpu_show_memory (FILE* st, UNIT* uptr, int32 val, CONST void* desc)
{
uint32 mb = (uint32) (MEMSIZE >> 20);

fprintf (st, "Memory: %u MB at 00000000-%08X (one memory controller)\n",
         mb, (uint32) (MEMSIZE - 1));
return SCPE_OK;
}

const char *mctl_description (DEVICE *dptr)
{
return "memory controller (MCL)";
}

t_stat mctl_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "Memory controller (MCTL)\n\n");
fprintf (st, "The memory controller's CSR0-CSR6 are at physical addresses 3E000000-\n");
fprintf (st, "3E000018.  Their contents are kept as written; CSR2<31:28> are error bits\n");
fprintf (st, "(write 1 to clear).  Reading CSR4 clears the memory interrupt, reading\n");
fprintf (st, "CSR5 clears the NMI fault (HELP NMI).  The simulated memory has no errors.\n");
fprintf (st, "The memory size is set with SET CPU nM.\n\n");
fprintf (st, "SET MCTL DEBUG=REG traces every CSR access.\n\n");
fprint_reg_help (st, dptr);
return SCPE_OK;
}
