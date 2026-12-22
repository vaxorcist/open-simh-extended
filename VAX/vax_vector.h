/* vax_vector.h: VAX vector processor, interface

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

   22-Dec-2026  Ulli    First version (docs/VAX6000_vector_design.md)

   A system with vector processors defines in its model header
   (vaxNNN_defs.h):

   VAX_VEC              (defined) the system can have vector processors;
                        vax_cpu.c then sends the 63 vector instructions
                        (instruction group IG_VECTR) to vec_op
   VEC_NUM              the number of scalar processors that can each have
                        a vector processor attached (cur_cpu indexes them)
   VEC_PRESENT          an expression, TRUE when the running processor has
                        a vector processor that it may use; when FALSE,
                        every vector instruction is a reserved instruction
                        fault, before its operands are evaluated (so that
                        VMS's vector instruction emulator can take over)

   and calls:

   vec_attach (cpu, node)       processor cpu has a vector processor at XMI
                                node node (0: none); also its power-up reset
   vec_attached (cpu)           TRUE if it has one
   vec_ipr_rd/vec_ipr_wr        the vector IPRs 90-9F of the running
                                processor (TRUE when it has a vector
                                processor and the register was handled)
   vec_mod_rev ()               the Module Revision Register (the console
                                puts it in the CCA)

   The device VEC (vec_dev) holds the vector registers of all processors
   for SAVE, RESTORE and EXAMINE.
*/

#ifndef VAX_VECTOR_H_
#define VAX_VECTOR_H_ 0

#ifndef VEC_NUM
#define VEC_NUM         1
#endif

#define VEC_NREG        16                              /* vector registers */
#define VEC_NELEM       64                              /* elements of each */

/* Vector IPRs (DEC STD 032 13.2.3; 94 VSAR is omitted with the synchronous
   handling of memory management exceptions) */

#define MT_VPSR         0x90
#define MT_VAER         0x91
#define MT_VMAC         0x92
#define MT_VTBIA        0x93
#define MT_VIADR        0x9D                            /* FV64A: indirect */
#define MT_VIDLO        0x9E                            /* register address, */
#define MT_VIDHI        0x9F                            /* data low and high */

/* VPSR */

#define VPSR_VEN        0x00000001                      /* enabled (R/W) */
#define VPSR_RST        0x00000002                      /* reset (W) */
#define VPSR_STS        0x00000004                      /* store state (W) */
#define VPSR_RLD        0x00000008                      /* reload state (W) */
#define VPSR_MF         0x00000020                      /* memory fault (W1C) */
#define VPSR_PMF        0x00000040                      /* pending mem fault */
#define VPSR_AEX        0x00000080                      /* arith exception (W1C) */
#define VPSR_IMP        0x01000000                      /* hardware error (W1C) */
#define VPSR_IVO        0x02000000                      /* illegal opcode (W1C) */
#define VPSR_BSY        0x80000000                      /* busy (R) */
#define VPSR_W1C        (VPSR_MF | VPSR_PMF | VPSR_AEX | VPSR_IMP | VPSR_IVO)

/* VAER: exception condition summary <15:0>, destination registers <31:16> */

#define VAER_FUN        0x0001                          /* floating underflow */
#define VAER_FDZ        0x0002                          /* floating divide by 0 */
#define VAER_FRS        0x0004                          /* floating rsvd operand */
#define VAER_FOV        0x0008                          /* floating overflow */
#define VAER_IOV        0x0020                          /* integer overflow */
#define VAER_V_DST      16

extern DEVICE vec_dev;

int32 vec_op (int32 opc, int32 *opnd, int32 acc);
void vec_attach (int32 cpu, int32 node);
t_bool vec_attached (int32 cpu);
t_bool vec_ipr_rd (int32 rg, int32 *val);
t_bool vec_ipr_wr (int32 rg, int32 val);
uint32 vec_mod_rev (void);

#endif
