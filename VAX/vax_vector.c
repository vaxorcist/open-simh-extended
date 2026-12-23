/* vax_vector.c: VAX vector processor (FV64A for the VAX 6000-400)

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

   vec          vector processors (one per scalar processor at most)

   23-Dec-2026  Ulli    MP=PROCESSES (vax_mp.c): each vector processor's
                        state goes with its scalar CPU's process
   22-Dec-2026  Ulli    Registers VR and IND over their elements: SAVE
                        crashed (known issue 228)
   22-Dec-2026  Ulli    First version (docs/VAX6000_vector_design.md)

   The VAX vector architecture (DEC STD 032 chapters 13 and 14) as the
   FV64A implements it (EK-640EB-TM-002 chapter 4), simplified the way a
   simulator may:

   - every vector instruction runs to completion inside the scalar
     instruction that issues it, so the vector processor is never busy
     (VPSR<BSY> 0), VSYNC, SYNC and MSYNC have nothing to wait for and VMAC
     reads 0;
   - memory management exceptions are synchronous (the architecture's
     first method; the FV64A's too): the vector memory instruction uses the
     scalar processor's memory management (so VTBIA has nothing to do) and
     takes an ordinary ACV, TNV or modify fault with the PC at the vector
     instruction; an element that is not naturally aligned gives an ACV
     with the parameter's VAL bit (<3>).  VLD and VGATH collect the
     elements and write the register only when all were read, so that the
     restarted instruction still has its index register (VGATH Vb = Vc);
   - arithmetic exceptions: the element gets the encoded reserved operand
     (sign 1, exponent 0, ETYPE <3:0>; integer overflow keeps the low 32
     bits), VAER records the condition and the destination register, the
     instruction completes, and then the vector processor disables itself
     (VPSR<AEX> set, <VEN> clear), so that the next vector instruction
     takes the vector processor disabled fault (SCB 68);
   - an illegal vector instruction (VCMP function 3, 7 or with cntrl<3>,
     VVCVT function 0, B or E) loads VCTL_ILL, sets VPSR<IVO> and disables
     the vector processor (no hard error interrupt);
   - elements bits <63:32> that the architecture leaves UNPREDICTABLE are
     written as 0;
   - the FV64A's indirect registers (VIADR, VIDLO, VIDHI): the vector
     register file (addresses 000-3FF) and the module's control registers
     (400-7FF), which are kept and returned, with the reset values and
     read-only fields the TM gives; MOD_REV reads VECTL revision 2, module
     revision 2, the LSX_CCSR's load/store chip revision is 2.
*/

#include "vax_defs.h"
#include "vax_mmu.h"
#include "vax_vector.h"
#include <setjmp.h>

#if defined (VAX_VEC)

/* cntrl word */

#define CN_MOE          0x8000                          /* masked operation */
#define CN_MTF          0x4000                          /* match true/false */
#define CN_EXC          0x2000                          /* exception enable */
#define CN_GETVA(c)     (((c) >> 8) & 0xF)              /* Va / convert func */
#define CN_GETVB(c)     (((c) >> 4) & 0xF)
#define CN_GETVC(c)     ((c) & 0xF)                     /* Vc / compare func */

/* FV64A indirect registers (VIADR address <10:0>) */

#define IND_SIZE        0x800
#define IND_CTL         0x400                           /* <10>: control regs */
#define IND_ALU_EXC     0x454
#define IND_VCTL_ILL    0x488
#define IND_VCTL_CSR    0x489
#define IND_MOD_REV     0x48A
#define IND_LSX_CCSR    0x520

#define VCTL_CSR_RO1    0x00030100                      /* <17:16>, MCC 1,0 */
#define LSX_CCSR_INIT   0x00038000                      /* ENA, SEE, CEE */
#define LSX_LSREV       2                               /* load/store chip rev */
#define MOD_REV_VAL     ((2 << 8) | 2)                  /* VECTL 2, module 2 */

#define ELEM_LO(x)      ((uint32) ((x) & 0xFFFFFFFF))
#define ELEM_HI(x)      ((uint32) (((x) >> 32) & 0xFFFFFFFF))
#define ELEM(lo,hi)     ((((t_uint64) (uint32) (hi)) << 32) | (t_uint64) (uint32) (lo))

extern int32 cur_cpu;
extern int32 fault_PC;

/* State of the vector processors, one per scalar processor */

t_uint64 vec_vr[VEC_NUM][VEC_NREG][VEC_NELEM];          /* vector registers */
t_uint64 vec_vmr[VEC_NUM];                              /* mask */
uint32 vec_vlr[VEC_NUM];                                /* length (7 bits) */
uint32 vec_vcr[VEC_NUM];                                /* count (7 bits) */
uint32 vec_vpsr[VEC_NUM];                               /* status */
uint32 vec_vaer[VEC_NUM];                               /* arith exceptions */
uint32 vec_viadr[VEC_NUM];                              /* indirect address */
uint32 vec_vidhi[VEC_NUM];                              /* indirect data <63:32> */
uint32 vec_ind[VEC_NUM][IND_SIZE - IND_CTL];            /* control registers */
int32 vec_node[VEC_NUM];                                /* XMI node, 0 = none */

static uint32 vec_count = 0;                            /* instructions done */
static t_bool vec_exc_any = FALSE;                      /* exception in this one */

t_stat vec_reset (DEVICE *dptr);
t_stat vec_show_regs (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
t_stat vec_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
const char *vec_description (DEVICE *dptr);
static void vec_clear (int32 c);
static int32 vec_fop (int32 op, int32 *a, int32 *rl, int32 *rh, int32 cntrl);
static void vec_illegal (int32 c, int32 opc, int32 cntrl);

/* VEC data structures

   vec_dev      VEC device descriptor
   vec_unit     VEC unit
   vec_reg      VEC register list (all processors)
*/

#define VECDEB_INST     0x01                            /* debug: instructions */
#define VECDEB_IPR      0x02                            /* debug: IPRs */
#define VECDEB_EXC      0x04                            /* debug: exceptions */

UNIT vec_unit = { UDATA (NULL, 0, 0) };

REG vec_reg[] = {
    { BRDATAD (VR, vec_vr[0][0], 16, 64, VEC_NUM * VEC_NREG * VEC_NELEM,
               "vector registers (CPU, register, element)") },
    { BRDATAD (VMR, vec_vmr, 16, 64, VEC_NUM, "vector mask registers") },
    { BRDATAD (VLR, vec_vlr, 16, 7, VEC_NUM, "vector length registers") },
    { BRDATAD (VCR, vec_vcr, 16, 7, VEC_NUM, "vector count registers") },
    { BRDATAD (VPSR, vec_vpsr, 16, 32, VEC_NUM, "vector processor status") },
    { BRDATAD (VAER, vec_vaer, 16, 32, VEC_NUM, "vector arithmetic exceptions") },
    { BRDATAD (VIADR, vec_viadr, 16, 11, VEC_NUM, "indirect register address") },
    { BRDATAD (VIDHI, vec_vidhi, 16, 32, VEC_NUM, "indirect data <63:32>") },
    { BRDATAD (IND, vec_ind[0], 16, 32, VEC_NUM * (IND_SIZE - IND_CTL),
               "control registers 400-7FF") },
    { BRDATAD (NODE, vec_node, 16, 4, VEC_NUM, "XMI nodes (0 = none)") },
    { DRDATAD (COUNT, vec_count, 32, "vector instructions executed") },
    { NULL }
    };

MTAB vec_mod[] = {
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "REGISTERS", NULL,
      NULL, &vec_show_regs, NULL, "Display the vector state of each CPU" },
    { 0 }
    };

DEBTAB vec_deb[] = {
    { "INST", VECDEB_INST, "vector instructions" },
    { "IPR", VECDEB_IPR, "vector IPR accesses" },
    { "EXC", VECDEB_EXC, "vector exceptions and disabling" },
    { NULL, 0 }
    };

DEVICE vec_dev = {
    "VEC", &vec_unit, vec_reg, vec_mod,
    1, 16, 8, 1, 16, 64,
    NULL, NULL, &vec_reset,
    NULL, NULL, NULL,
    NULL, DEV_DEBUG, 0, vec_deb, NULL, NULL,
    &vec_help, NULL, NULL, &vec_description
    };

/* Element selection: masked operations (cntrl<MOE>) operate only on the
   elements whose VMR bit matches cntrl<MTF> */

#define SELECTED(c,cn,i) (!((cn) & CN_MOE) || \
    ((int32) ((vec_vmr[c] >> (i)) & 1) == (((cn) & CN_MTF)? 1: 0)))

/* Floating element operations for vec_fop */

enum {
    FOP_ADDF, FOP_ADDD, FOP_ADDG, FOP_SUBF, FOP_SUBD, FOP_SUBG,
    FOP_MULF, FOP_MULD, FOP_MULG, FOP_DIVF, FOP_DIVD, FOP_DIVG,
    FOP_CMPF, FOP_CMPD, FOP_CMPG,
    FOP_CVTLF, FOP_CVTLD, FOP_CVTLG, FOP_CVTFL, FOP_CVTRFL, FOP_CVTFD,
    FOP_CVTFG, FOP_CVTDL, FOP_CVTDF, FOP_CVTRDL, FOP_CVTGL, FOP_CVTGF,
    FOP_CVTRGL
    };

/* Result format of each operation: 0 longword (F or integer), 1 D, 2 G */

#define FMT_L           0
#define FMT_D           1
#define FMT_G           2

/* VVCVT functions (cntrl<11:8>): operation, -1 = illegal */

static const int32 cvt_fop[16] = {
    -1, FOP_CVTLF, FOP_CVTLD, FOP_CVTLG,
    FOP_CVTFL, FOP_CVTRFL, FOP_CVTFD, FOP_CVTFG,
    FOP_CVTDL, FOP_CVTDF, FOP_CVTRDL, -1,
    FOP_CVTGL, FOP_CVTGF, FOP_CVTRGL, -1
    };

static const int32 cvt_fmt[16] = {                      /* result formats */
    0, FMT_L, FMT_D, FMT_G, FMT_L, FMT_L, FMT_D, FMT_G,
    FMT_L, FMT_L, FMT_L, 0, FMT_L, FMT_L, FMT_L, 0
    };

static const t_bool cvt_toint[16] = {                   /* to longword */
    0, 0, 0, 0, 1, 1, 0, 0, 1, 0, 1, 0, 1, 0, 1, 0
    };

/* Encoded reserved operand of a floating exception (DEC STD 032 figure
   13-12): sign 1, exponent and (F, D) bits <6:4> 0, ETYPE in <3:0> */

static t_uint64 vec_rsvd (int32 etype)
{
return (t_uint64) (0x8000 | (etype & 0xF));
}

/* Record an arithmetic exception of destination register vc */

static void vec_exc (int32 c, int32 cond, int32 vc)
{
vec_vaer[c] = vec_vaer[c] | cond | ((vc >= 0)? (1u << (VAER_V_DST + vc)): 0);
vec_exc_any = TRUE;
}

/* After an instruction with arithmetic exceptions: disable */

static void vec_exc_done (int32 c, int32 opc)
{
vec_vpsr[c] = (vec_vpsr[c] | VPSR_AEX) & ~VPSR_VEN;
sim_debug (VECDEB_EXC, &vec_dev, "CPU %d: %s at PC %08X: VAER %08X, disabled\n",
    c, opcode[opc], fault_PC, vec_vaer[c]);
}

/* Vector memory reference: alignment */

static void vec_align (uint32 va, int32 lnt, t_bool wr)
{
if (va & (lnt - 1)) {                                   /* not naturally aligned? */
    p1 = MM_PARAM (wr, 0) | 0x8;                        /* ACV, VAL */
    p2 = va;
    ABORT (ABORT_ACV);
    }
}

/* Execute a vector instruction (vax_cpu.c, after operand evaluation; the
   operands are as drom gives them: opnd[0] cntrl (or regnum), then the
   address, stride or scalar operand (two longwords for .rq, low first).
   Returns MFVP's result, else 0 */

int32 vec_op (int32 opc, int32 *opnd, int32 acc)
{
int32 c = cur_cpu;
int32 cn = opnd[0] & WMASK;
int32 va = CN_GETVA (cn), vb = CN_GETVB (cn), vc = CN_GETVC (cn);
int32 i, j, vl, exc = 0;
t_uint64 tmp[VEC_NELEM];
t_uint64 sq;
uint32 addr, a32, b32, r32;
t_bool qw, scal;

if (!(vec_vpsr[c] & VPSR_VEN))                          /* disabled? */
    ABORT (ABORT_VPDIS);                                /* fault (SCB 68) */
vec_count++;
vec_exc_any = FALSE;
vl = (vec_vlr[c] > VEC_NELEM)? VEC_NELEM: (int32) vec_vlr[c];
sim_debug (VECDEB_INST, &vec_dev, "CPU %d: %08X %s %04X, VLR %d\n",
    c, fault_PC, opcode[opc], cn, vl);
scal = (opc & 1) != 0;                                  /* VSxxx: scalar operand */
sq = ELEM (opnd[1], opnd[2]);                           /* (.rl: low only) */
switch (opc) {

/* Miscellaneous */

    case MFVP:                                          /* move from */
        switch (opnd[0] & WMASK) {
        case 0: return (int32) vec_vcr[c];
        case 1: return (int32) vec_vlr[c];
        case 2: return (int32) ELEM_LO (vec_vmr[c]);
        case 3: return (int32) ELEM_HI (vec_vmr[c]);
        default: return 0;                              /* SYNC, MSYNC: done */
            }

    case MTVP:                                          /* move to */
        switch (opnd[0] & WMASK) {
        case 0: vec_vcr[c] = opnd[1] & 0x7F; break;
        case 1: vec_vlr[c] = opnd[1] & 0x7F; break;
        case 2: vec_vmr[c] = (vec_vmr[c] & 0xFFFFFFFF00000000ull) | (uint32) opnd[1]; break;
        case 3: vec_vmr[c] = (vec_vmr[c] & 0xFFFFFFFFull) | (((t_uint64) (uint32) opnd[1]) << 32); break;
        default: break;                                 /* reserved */
            }
        return 0;

    case VSYNC:                                         /* nothing to wait for */
        return 0;

/* Memory: load, gather (into tmp, then the register), store, scatter */

    case VLDL: case VLDQ: case VGATHL: case VGATHQ:
        qw = (opc == VLDQ) || (opc == VGATHQ);
        for (i = 0; i < vl; i++) {
            tmp[i] = vec_vr[c][vc][i];
            if (!SELECTED (c, cn, i))
                continue;
            if ((opc == VLDL) || (opc == VLDQ))
                addr = (uint32) opnd[1] + (uint32) i * (uint32) opnd[2];
            else addr = (uint32) opnd[1] + ELEM_LO (vec_vr[c][vb][i]);
            vec_align (addr, qw? 8: 4, FALSE);
            if (qw) {
                a32 = (uint32) Read (addr, L_LONG, RA);
                b32 = (uint32) Read (addr + 4, L_LONG, RA);
                tmp[i] = ELEM (a32, b32);
                }
            else tmp[i] = (uint32) Read (addr, L_LONG, RA);
            }
        for (i = 0; i < vl; i++)
            vec_vr[c][vc][i] = tmp[i];
        return 0;

    case VSTL: case VSTQ: case VSCATL: case VSCATQ:
        qw = (opc == VSTQ) || (opc == VSCATQ);
        for (i = 0; i < vl; i++) {                      /* in element order: */
            if (!SELECTED (c, cn, i))                   /* the last one of */
                continue;                               /* equal addresses wins */
            if ((opc == VSTL) || (opc == VSTQ))
                addr = (uint32) opnd[1] + (uint32) i * (uint32) opnd[2];
            else addr = (uint32) opnd[1] + ELEM_LO (vec_vr[c][vb][i]);
            vec_align (addr, qw? 8: 4, TRUE);
            Write (addr, (int32) ELEM_LO (vec_vr[c][vc][i]), L_LONG, WA);
            if (qw)
                Write (addr + 4, (int32) ELEM_HI (vec_vr[c][vc][i]), L_LONG, WA);
            }
        return 0;

/* Integer */

    case VVADDL: case VSADDL: case VVSUBL: case VSSUBL:
    case VVMULL: case VSMULL:
        for (i = 0; i < vl; i++) {
            if (!SELECTED (c, cn, i))
                continue;
            a32 = scal? (uint32) opnd[1]: ELEM_LO (vec_vr[c][va][i]);
            b32 = ELEM_LO (vec_vr[c][vb][i]);
            if ((opc == VVADDL) || (opc == VSADDL)) {
                r32 = a32 + b32;
                if ((~(a32 ^ b32) & (a32 ^ r32)) & LSIGN)
                    exc = VAER_IOV;
                }
            else if ((opc == VVSUBL) || (opc == VSSUBL)) {  /* Va - Vb */
                r32 = a32 - b32;
                if (((a32 ^ b32) & (a32 ^ r32)) & LSIGN)
                    exc = VAER_IOV;
                }
            else {
                t_int64 p = (t_int64) (int32) a32 * (t_int64) (int32) b32;
                r32 = (uint32) p;
                if (p != (t_int64) (int32) r32)
                    exc = VAER_IOV;
                }
            vec_vr[c][vc][i] = r32;
            if (exc && (cn & CN_EXC))                   /* enabled? */
                vec_exc (c, exc, vc);
            exc = 0;
            }
        break;

    case VVBISL: case VSBISL: case VVBICL: case VSBICL:
    case VVXORL: case VSXORL:                           /* <63:32> from Vb */
        for (i = 0; i < vl; i++) {
            if (!SELECTED (c, cn, i))
                continue;
            a32 = scal? (uint32) opnd[1]: ELEM_LO (vec_vr[c][va][i]);
            b32 = ELEM_LO (vec_vr[c][vb][i]);
            if ((opc == VVBISL) || (opc == VSBISL))
                r32 = a32 | b32;
            else if ((opc == VVBICL) || (opc == VSBICL))
                r32 = ~a32 & b32;
            else r32 = a32 ^ b32;
            vec_vr[c][vc][i] = ELEM (r32, ELEM_HI (vec_vr[c][vb][i]));
            }
        break;

    case VVSRLL: case VSSRLL: case VVSLLL: case VSSLLL:
        for (i = 0; i < vl; i++) {
            int32 sc;
            if (!SELECTED (c, cn, i))
                continue;
            sc = (scal? opnd[1]: (int32) ELEM_LO (vec_vr[c][va][i])) & 0x1F;
            b32 = ELEM_LO (vec_vr[c][vb][i]);
            vec_vr[c][vc][i] = ((opc == VVSRLL) || (opc == VSSRLL))?
                (b32 >> sc): ((b32 << sc) & LMASK);
            }
        break;

    case VVCMPL: case VSCMPL:
        if ((cn & 0x8) || ((cn & 3) == 3)) {            /* reserved function? */
            vec_illegal (c, opc, cn);
            return 0;
            }
        for (i = 0; i < vl; i++) {
            int32 x, y, rel;
            if (!SELECTED (c, cn, i))
                continue;
            x = scal? opnd[1]: (int32) ELEM_LO (vec_vr[c][va][i]);
            y = (int32) ELEM_LO (vec_vr[c][vb][i]);
            switch (cn & 7) {
            case 0: rel = x > y; break;                 /* GTR */
            case 1: rel = x == y; break;                /* EQL */
            case 2: rel = x < y; break;                 /* LSS */
            case 4: rel = x <= y; break;                /* LEQ */
            case 5: rel = x != y; break;                /* NEQ */
            default: rel = x >= y; break;               /* GEQ */
                }
            if (rel)
                vec_vmr[c] = vec_vmr[c] | (1ull << i);
            else vec_vmr[c] = vec_vmr[c] & ~(1ull << i);
            }
        return 0;

/* Floating */

    case VVADDF: case VSADDF: case VVADDD: case VSADDD:
    case VVADDG: case VSADDG: case VVSUBF: case VSSUBF:
    case VVSUBD: case VSSUBD: case VVSUBG: case VSSUBG:
    case VVMULF: case VSMULF: case VVMULD: case VSMULD:
    case VVMULG: case VSMULG: case VVDIVF: case VSDIVF:
    case VVDIVD: case VSDIVD: case VVDIVG: case VSDIVG: {
        static const int32 fmt_of[4] = { FMT_L, FMT_G, FMT_L, FMT_D }; /* by <2:1> */
        int32 fmt = fmt_of[(opc >> 1) & 3];
        int32 kind = ((opc & 0xF8) == 0x80)? 0:        /* add */
                     ((opc & 0xF8) == 0x88)? 1:         /* subtract */
                     ((opc & 0xF8) == 0xA0)? 2: 3;      /* multiply, divide */
        int32 fop = kind * 3 + ((fmt == FMT_L)? 0: (fmt == FMT_D)? 1: 2);
        for (i = 0; i < vl; i++) {
            int32 a[4], rl, rh, et;
            t_uint64 x, y;
            if (!SELECTED (c, cn, i))
                continue;
            x = scal? sq: vec_vr[c][va][i];             /* Va or scalar */
            y = vec_vr[c][vb][i];                       /* Vb */
            if (fmt == FMT_L) {                         /* F: Va op Vb is */
                a[0] = ELEM_LO (y);                     /* (opnd[1] op opnd[0]) */
                a[1] = ELEM_LO (x);                     /* for SUB and DIV */
                }
            else {
                a[0] = ELEM_LO (y); a[1] = ELEM_HI (y);
                a[2] = ELEM_LO (x); a[3] = ELEM_HI (x);
                }
            if ((kind == 0) || (kind == 2)) {           /* add, multiply: */
                if (fmt == FMT_L) {                     /* commutative, but */
                    a[0] = ELEM_LO (x); a[1] = ELEM_LO (y); /* keep Va first */
                    }
                else {
                    a[0] = ELEM_LO (x); a[1] = ELEM_HI (x);
                    a[2] = ELEM_LO (y); a[3] = ELEM_HI (y);
                    }
                }
            et = vec_fop (fop, a, &rl, &rh, cn);
            if (et) {
                vec_vr[c][vc][i] = vec_rsvd (et);
                vec_exc (c, et, vc);
                }
            else vec_vr[c][vc][i] = (fmt == FMT_L)? (t_uint64) (uint32) rl: ELEM (rl, rh);
            }
        break;
        }

    case VVCMPF: case VSCMPF: case VVCMPD: case VSCMPD:
    case VVCMPG: case VSCMPG: {
        int32 fop = ((opc & 6) == 4)? FOP_CMPF: ((opc & 6) == 6)? FOP_CMPD: FOP_CMPG;
        if ((cn & 0x8) || ((cn & 3) == 3)) {            /* reserved function? */
            vec_illegal (c, opc, cn);
            return 0;
            }
        for (i = 0; i < vl; i++) {
            int32 a[4], cc, rh, et, rel;
            t_uint64 x, y;
            if (!SELECTED (c, cn, i))
                continue;
            x = scal? sq: vec_vr[c][va][i];
            y = vec_vr[c][vb][i];
            a[0] = ELEM_LO (x); a[1] = ELEM_HI (x);
            a[2] = ELEM_LO (y); a[3] = ELEM_HI (y);
            et = vec_fop (fop, a, &cc, &rh, cn);
            if (et) {                                   /* reserved operand: */
                vec_exc (c, et, -1);                    /* no destination */
                rel = 0;                                /* (VMR<i> unpredictable) */
                }
            else switch (cn & 7) {
            case 0: rel = (cc & (CC_N | CC_Z)) == 0; break; /* GTR */
            case 1: rel = (cc & CC_Z) != 0; break;      /* EQL */
            case 2: rel = (cc & CC_N) != 0; break;      /* LSS */
            case 4: rel = (cc & (CC_N | CC_Z)) != 0; break; /* LEQ */
            case 5: rel = (cc & CC_Z) == 0; break;      /* NEQ */
            default: rel = (cc & CC_N) == 0; break;     /* GEQ */
                }
            if (rel)
                vec_vmr[c] = vec_vmr[c] | (1ull << i);
            else vec_vmr[c] = vec_vmr[c] & ~(1ull << i);
            }
        break;
        }

    case VVCVT: {
        int32 fn = va;                                  /* cntrl<11:8> */
        if (cvt_fop[fn] < 0) {                          /* reserved function? */
            vec_illegal (c, opc, cn);
            return 0;
            }
        for (i = 0; i < vl; i++) {
            int32 a[4], rl, rh, et;
            t_uint64 y;
            if (!SELECTED (c, cn, i))
                continue;
            y = vec_vr[c][vb][i];
            a[0] = ELEM_LO (y); a[1] = ELEM_HI (y);
            et = vec_fop (cvt_fop[fn], a, &rl, &rh, cn);
            if (et & VAER_IOV) {                        /* integer overflow: */
                vec_vr[c][vc][i] = (uint32) rl;         /* the low 32 bits */
                if (cn & CN_EXC)
                    vec_exc (c, VAER_IOV, vc);
                }
            else if (et) {
                vec_vr[c][vc][i] = cvt_toint[fn]? 0: vec_rsvd (et);
                vec_exc (c, et, vc);
                }
            else vec_vr[c][vc][i] = (cvt_fmt[fn] == FMT_L)?
                (t_uint64) (uint32) rl: ELEM (rl, rh);
            }
        break;
        }

/* Edit */

    case VVMERGE: case VSMERGE:                         /* not masked */
        for (i = 0; i < vl; i++) {
            if ((int32) ((vec_vmr[c] >> i) & 1) == ((cn & CN_MTF)? 1: 0))
                vec_vr[c][vc][i] = scal? sq: vec_vr[c][va][i];
            else vec_vr[c][vc][i] = vec_vr[c][vb][i];
            }
        return 0;

    case IOTA:                                          /* compressed iota */
        for (i = j = 0, r32 = 0; i < vl; i++) {
            if ((int32) ((vec_vmr[c] >> i) & 1) == ((cn & CN_MTF)? 1: 0))
                vec_vr[c][vc][j++] = r32;
            r32 = r32 + (uint32) opnd[1];               /* overflow ignored */
            }
        vec_vcr[c] = (uint32) j;
        return 0;

    default:                                            /* (not reached) */
        RSVD_INST_FAULT (opc);
        }

if (vec_exc_any)                                        /* exceptions? */
    vec_exc_done (c, opc);
return 0;
}

/* Illegal vector instruction: FV64A VCTL_ILL, VPSR<IVO>, disabled */

static void vec_illegal (int32 c, int32 opc, int32 cntrl)
{
vec_ind[c][IND_VCTL_ILL - IND_CTL] = ((uint32) (opc & 0xFF) << 24) | (uint32) cntrl;
vec_vpsr[c] = (vec_vpsr[c] | VPSR_IVO) & ~VPSR_VEN;
sim_debug (VECDEB_EXC, &vec_dev, "CPU %d: illegal %s %04X at PC %08X, disabled\n",
    c, opcode[opc], cntrl, fault_PC);
}

/* One floating element operation, with the scalar floating-point routines
   of vax_fpa.c; their faults (longjmp to save_env) are caught here and
   returned as an ETYPE (VAER summary bits): FUN (only with cntrl<EXC>, as
   PSL<FU> is set for the operation), FDZ, FRS, FOV; VAER_IOV for a convert
   to longword that overflows (rl: the low 32 bits).  a[]: the operands as
   vax_fpa.c takes them; *rl, *rh: the result (compare: *rl the CC) */

static int32 vec_fop (int32 op, int32 *a, int32 *rl, int32 *rh, int32 cntrl)
{
jmp_buf save;
int32 save_psl = PSL, save_p1 = p1;
volatile int32 et = 0, vr = 0, vh = 0;
int32 abo;

memcpy (save, save_env, sizeof (jmp_buf));
if (cntrl & CN_EXC)                                     /* underflow enable */
    PSL = PSL | PSW_FU;
else PSL = PSL & ~PSW_FU;
abo = setjmp (save_env);
if (abo == 0) {
    int32 r = 0, h = 0, flg = 0;

    switch (op) {
    case FOP_ADDF: r = op_addf (a, FALSE); break;
    case FOP_SUBF: r = op_addf (a, TRUE); break;
    case FOP_ADDD: r = op_addd (a, &h, FALSE); break;
    case FOP_SUBD: r = op_addd (a, &h, TRUE); break;
    case FOP_ADDG: r = op_addg (a, &h, FALSE); break;
    case FOP_SUBG: r = op_addg (a, &h, TRUE); break;
    case FOP_MULF: r = op_mulf (a); break;
    case FOP_MULD: r = op_muld (a, &h); break;
    case FOP_MULG: r = op_mulg (a, &h); break;
    case FOP_DIVF: r = op_divf (a); break;
    case FOP_DIVD: r = op_divd (a, &h); break;
    case FOP_DIVG: r = op_divg (a, &h); break;
    case FOP_CMPF: r = op_cmpfd (a[0], 0, a[2], 0); break;
    case FOP_CMPD: r = op_cmpfd (a[0], a[1], a[2], a[3]); break;
    case FOP_CMPG: r = op_cmpg (a[0], a[1], a[2], a[3]); break;
    case FOP_CVTLF: r = op_cvtifdg (a[0], NULL, CVTLF); break;
    case FOP_CVTLD: r = op_cvtifdg (a[0], &h, CVTLD); break;
    case FOP_CVTLG: r = op_cvtifdg (a[0], &h, CVTLG); break;
    case FOP_CVTFL: r = op_cvtfdgi (a, &flg, CVTFL); break;
    case FOP_CVTRFL: r = op_cvtfdgi (a, &flg, CVTRFL); break;
    case FOP_CVTDL: r = op_cvtfdgi (a, &flg, CVTDL); break;
    case FOP_CVTRDL: r = op_cvtfdgi (a, &flg, CVTRDL); break;
    case FOP_CVTGL: r = op_cvtfdgi (a, &flg, CVTGL); break;
    case FOP_CVTRGL: r = op_cvtfdgi (a, &flg, CVTRGL); break;
    case FOP_CVTFD: r = op_movfd (a[0]); h = 0; break;
    case FOP_CVTFG: r = op_cvtfg (a, &h); break;
    case FOP_CVTDF: r = op_cvtdf (a); break;
    case FOP_CVTGF: r = op_cvtgf (a); break;
        }
    if (flg)                                            /* convert overflow */
        et = VAER_IOV;
    vr = r;
    vh = h;
    }
else if (abo == ABORT_ARITH)                            /* floating fault */
    et = (p1 == FLT_OVRFLO)? VAER_FOV: ((p1 == FLT_DIVZRO)? VAER_FDZ: VAER_FUN);
else if (abo == ABORT_RESOP)                            /* reserved operand */
    et = VAER_FRS;
memcpy (save_env, save, sizeof (jmp_buf));              /* restore */
PSL = save_psl;
p1 = save_p1;
if ((abo != 0) && (abo != ABORT_ARITH) && (abo != ABORT_RESOP))
    ABORT (abo);                                        /* anything else */
*rl = vr;
*rh = vh;
return et;
}

/* Vector IPRs of the running processor */

t_bool vec_ipr_rd (int32 rg, int32 *val)
{
int32 c = cur_cpu;
uint32 adr;

if (!vec_attached (c))
    return FALSE;
switch (rg) {
    case MT_VPSR:                                       /* never busy */
        *val = (int32) (vec_vpsr[c] & ~VPSR_BSY);
        break;
    case MT_VAER:
        *val = (int32) vec_vaer[c];
        break;
    case MT_VMAC:                                       /* nothing pending */
    case MT_VTBIA:
        *val = 0;
        break;
    case MT_VIADR:
        *val = (int32) vec_viadr[c];
        break;
    case MT_VIDLO:                                      /* also loads VIDHI */
        adr = vec_viadr[c] & (IND_SIZE - 1);
        if (adr < IND_CTL) {                            /* vector register */
            t_uint64 e = vec_vr[c][(adr >> 6) & 0xF][adr & 0x3F];
            vec_vidhi[c] = ELEM_HI (e);
            *val = (int32) ELEM_LO (e);
            }
        else {
            uint32 v = vec_ind[c][adr - IND_CTL];
            if (adr == IND_MOD_REV)
                v = MOD_REV_VAL;
            else if (adr == IND_VCTL_CSR)
                v = v | VCTL_CSR_RO1;
            else if (adr == IND_LSX_CCSR)
                v = (v & ~0x1FEu) | ((uint32) vec_node[c] << 5) | (LSX_LSREV << 1);
            vec_vidhi[c] = 0;
            *val = (int32) v;
            }
        break;
    case MT_VIDHI:
        *val = (int32) vec_vidhi[c];
        break;
    default:                                            /* VSAR (omitted), */
        *val = 0;                                       /* 95-9C */
        break;
        }
sim_debug (VECDEB_IPR, &vec_dev, "CPU %d: MFPR %02X = %08X\n", c, rg, *val);
return TRUE;
}

t_bool vec_ipr_wr (int32 rg, int32 val)
{
int32 c = cur_cpu;
uint32 adr;

if (!vec_attached (c))
    return FALSE;
sim_debug (VECDEB_IPR, &vec_dev, "CPU %d: MTPR %08X, %02X\n", c, val, rg);
switch (rg) {
    case MT_VPSR:
        if (val & VPSR_RST) {                           /* reset: VPSR, VAER */
            vec_vpsr[c] = 0;
            vec_vaer[c] = 0;
            }
        if (val & VPSR_AEX)                             /* AEX: also VAER */
            vec_vaer[c] = 0;
        vec_vpsr[c] = (vec_vpsr[c] & ~((uint32) val & VPSR_W1C) & ~VPSR_VEN) |
            ((uint32) val & VPSR_VEN);                  /* STS, RLD ignored */
        break;
    case MT_VIADR:
        vec_viadr[c] = (uint32) val & (IND_SIZE - 1);
        break;
    case MT_VIDLO:                                      /* with VIDHI */
        adr = vec_viadr[c] & (IND_SIZE - 1);
        if (adr < IND_CTL)
            vec_vr[c][(adr >> 6) & 0xF][adr & 0x3F] = ELEM (val, vec_vidhi[c]);
        else if (adr != IND_MOD_REV)                    /* read only */
            vec_ind[c][adr - IND_CTL] = (uint32) val;
        break;
    case MT_VIDHI:
        vec_vidhi[c] = (uint32) val;
        break;
    default:                                            /* VAER, VMAC: read */
        break;                                          /* only; VTBIA: no TB */
        }
return TRUE;
}

/* Configuration: processor cpu's vector processor at XMI node node */

void vec_attach (int32 cpu, int32 node)
{
if ((cpu < 0) || (cpu >= VEC_NUM) || (vec_node[cpu] == node))
    return;                                             /* (unchanged: keep the */
vec_node[cpu] = node;                                   /* state) */
vec_clear (cpu);
}

t_bool vec_attached (int32 cpu)
{
return (cpu >= 0) && (cpu < VEC_NUM) && (vec_node[cpu] != 0);
}

uint32 vec_mod_rev (void)
{
return MOD_REV_VAL;
}

/* Power-up state of one vector processor: registers 0, disabled; the
   control registers' reset values */

static void vec_clear (int32 c)
{
memset (vec_vr[c], 0, sizeof (vec_vr[c]));
memset (vec_ind[c], 0, sizeof (vec_ind[c]));
vec_vmr[c] = 0;
vec_vlr[c] = vec_vcr[c] = 0;
vec_vpsr[c] = vec_vaer[c] = 0;
vec_viadr[c] = vec_vidhi[c] = 0;
vec_ind[c][IND_LSX_CCSR - IND_CTL] = LSX_CCSR_INIT;
vec_ind[c][IND_ALU_EXC - IND_CTL] = 0xFFFFFFFF;         /* unused bits read 1 */
}

t_stat vec_reset (DEVICE *dptr)
{
int32 c;

mp_register_state (vec_vr, sizeof (vec_vr[0]));        /* MP=PROCESSES: each vector */
mp_register_state (vec_vmr, sizeof (vec_vmr[0]));      /* processor runs in its */
mp_register_state (vec_vlr, sizeof (vec_vlr[0]));      /* scalar CPU's process */
mp_register_state (vec_vcr, sizeof (vec_vcr[0]));
mp_register_state (vec_vpsr, sizeof (vec_vpsr[0]));
mp_register_state (vec_vaer, sizeof (vec_vaer[0]));
mp_register_state (vec_viadr, sizeof (vec_viadr[0]));
mp_register_state (vec_vidhi, sizeof (vec_vidhi[0]));
mp_register_state (vec_ind, sizeof (vec_ind[0]));

if (sim_switches & SWMASK ('P')) {                      /* power-up */
    for (c = 0; c < VEC_NUM; c++)
        vec_clear (c);
    }
else {                                                  /* console reset: */
    for (c = 0; c < VEC_NUM; c++) {                     /* disabled */
        vec_vpsr[c] = 0;
        vec_vaer[c] = 0;
        }
    }
return SCPE_OK;
}

/* SHOW VEC REGISTERS */

t_stat vec_show_regs (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 c, r, i, n = 0;

for (c = 0; c < VEC_NUM; c++) {
    if (!vec_attached (c))
        continue;
    n++;
    fprintf (st, "CPU %d, vector processor at XMI node %X:\n", c, vec_node[c]);
    fprintf (st, "  VPSR %08X  VAER %08X  VLR %d  VCR %d  VMR %016" LL_FMT "X\n",
        vec_vpsr[c], vec_vaer[c], vec_vlr[c], vec_vcr[c], vec_vmr[c]);
    for (r = 0; r < VEC_NREG; r++) {
        int32 lim = (vec_vlr[c] > VEC_NELEM)? VEC_NELEM: (int32) vec_vlr[c];
        if (lim == 0)
            lim = 1;
        fprintf (st, "  V%-2d", r);
        for (i = 0; (i < lim) && (i < 4); i++)
            fprintf (st, " %016" LL_FMT "X", vec_vr[c][r][i]);
        if (lim > 4)
            fprintf (st, " ...");
        fprintf (st, "\n");
        }
    }
if (n == 0)
    fprintf (st, "No vector processors (SET CPU VECTOR=n)\n");
return SCPE_OK;
}

const char *vec_description (DEVICE *dptr)
{
return "vector processors";
}

t_stat vec_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "Vector processors (VEC)\n\n");
fprintf (st, "VEC holds the state of the vector processors that the CPU configuration\n");
fprintf (st, "attaches to scalar processors (VAX 6000-400: FV64A, SET CPU VECTOR=n).\n");
fprintf (st, "A vector instruction executes completely within the scalar instruction\n");
fprintf (st, "that issues it: the vector processor is never busy, memory management\n");
fprintf (st, "exceptions are synchronous (the faulting vector instruction is restarted),\n");
fprintf (st, "and after an arithmetic exception the vector processor disables itself,\n");
fprintf (st, "so the next vector instruction takes the vector processor disabled fault.\n");
fprintf (st, "A processor without a vector processor, or whose ACCS<0> is clear, takes a\n");
fprintf (st, "reserved instruction fault on every vector instruction (VMS then emulates\n");
fprintf (st, "them if the vector instruction emulator is loaded).\n\n");
fprintf (st, "   SHOW VEC REGISTERS     display each vector processor's state\n");
fprintf (st, "   EXAMINE VEC VR[n]      element n of the register file; n = ((cpu * 16)\n");
fprintf (st, "                          + register) * 64 + element\n");
fprint_reg_help (st, dptr);
fprint_show_help (st, dptr);
fprintf (st, "\nDebug flags (SET VEC DEBUG=flag): INST, IPR, EXC.\n");
return SCPE_OK;
}

#endif
