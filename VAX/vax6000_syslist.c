/* vax6000_syslist.c: VAX 6000 (XMI) device list

   Copyright (c) 2026, Ulli (open-simh-extended); written by Claude
   This module incorporates code from SimH, Copyright (c) 1998-2008,
   Robert M Supnik (vax_syslist.c)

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

   23-Dec-2026  Ulli    EX, EXB-EXF: up to six DEMNAs (XMI nodes, vax_demna.c)
   23-Dec-2026  Ulli    KDMT, KDMBT, KDMCT, KDMDT: the KDM70s' tape sides
                        (pdp11_tq.c)
   22-Dec-2026  Ulli    KDM, KDMB, KDMC, KDMD: the KDM70s (XMI nodes, pdp11_rq.c)
   22-Dec-2026  Ulli    WTC: the KA66A's watch chip (VAX 6600)
   22-Dec-2026  Ulli    VEC: the FV64A vector processors (VAX 6400)
   22-Dec-2026  Ulli    Phase 6: DMB32, DEBNA (VAXBI nodes) and the Unibus
                        devices of the 8800 behind the DWBUA
   22-Dec-2026  Ulli    VAXBI (phase 3): XBI (DWMBA), KDB50, KLESI-B, DWBUA
                        with RQ, RQB-RQD, TQ
   21-Dec-2026  Ulli    First version: CPU, XMI, KA62A, MS62A, console
                        terminal and clock (docs/VAX6000_plan.md, phase 2)
*/

#include "vax_defs.h"

char sim_name[] = "VAX 6000 (KA62A)";

void vax_init(void)
{
sim_savename = "VAX6000";
}

extern DEVICE cpu_dev;
extern DEVICE tlb_dev;
extern DEVICE xmi_dev;
extern DEVICE ka_dev;
extern DEVICE nvr_dev;
extern DEVICE eep_dev;
extern DEVICE wtc_dev;
extern DEVICE mem_dev;
extern DEVICE clk_dev;
extern DEVICE tti_dev, tto_dev;
extern DEVICE xbi_dev;
extern DEVICE kdb_dev;
extern DEVICE kdm_dev[];
extern DEVICE kdmt_dev[];
extern DEVICE ex_devs[];
extern DEVICE tb_dev;
extern DEVICE uba_dev;
extern DEVICE rq_dev, rqb_dev, rqc_dev, rqd_dev;
extern DEVICE tq_dev;
extern DEVICE dmb_dev, et_dev;
extern DEVICE dt_dev, tdc_dev, cr_dev, lpt_dev, rl_dev, hk_dev, rk_dev, ry_dev, ts_dev;
extern DEVICE dz_dev, dmf_dev, vh_dev, xu_dev, xub_dev, dmc_dev, dmp_dev, dup_dev, pcl_dev, ch_dev, uw_dev;
extern DEVICE dz_dev, dmf_dev, vh_dev, xu_dev, xub_dev, dmc_dev, dmp_dev, dup_dev, kms_dev, ch_dev, uw_dev;
extern UNIT cpu_unit;
extern void WriteB (uint32 pa, int32 val);

DEVICE *sim_devices[] = {
    &cpu_dev,
    &tlb_dev,
    &xmi_dev,                                   /* XMI bus: node table, node space */
    &ka_dev,                                    /* KA62A: CSRs, XMI registers, SSC */
    &vec_dev,                                   /* FV64A vector processors */
    &nvr_dev,                                   /* SSC battery RAM */
    &eep_dev,                                   /* EEPROM */
    &wtc_dev,                                           /* KA66A watch chip */
    &mem_dev,                                   /* MS62A memory modules */
    &clk_dev,                                   /* interval timer, TODR */
    &tti_dev,                                   /* console terminal */
    &tto_dev,
    &xbi_dev,                                   /* DWMBAs: XMI to VAXBI */
    &kdb_dev,                                   /* KDB50 (VAXBI node) */
    &kdm_dev[0],                                /* KDM70s (XMI nodes) */
    &kdm_dev[1],
    &kdm_dev[2],
    &kdm_dev[3],
    &kdmt_dev[0],                               /* their tape sides */
    &kdmt_dev[1],
    &kdmt_dev[2],
    &kdmt_dev[3],
    &ex_devs[0],                                /* DEMNAs (XMI nodes) */
    &ex_devs[1],
    &ex_devs[2],
    &ex_devs[3],
    &ex_devs[4],
    &ex_devs[5],
    &dmb_dev,                                   /* DMB32 (VAXBI node) */
    &et_dev,                                    /* DEBNA (VAXBI node) */
    &tb_dev,                                    /* KLESI-B (VAXBI node) */
    &uba_dev,                                   /* DWBUA (VAXBI node) and its */
    &dt_dev,                                    /* Unibus devices */
    &tdc_dev,
    &dz_dev,
    &dmf_dev,
    &vh_dev,
    &cr_dev,
    &lpt_dev,
    &rl_dev,
    &hk_dev,
    &rk_dev,
    &rq_dev,
    &rqb_dev,
    &rqc_dev,
    &rqd_dev,
    &ry_dev,
    &ts_dev,
    &tq_dev,
    &xu_dev,
    &xub_dev,
    &dmc_dev,
    &dmp_dev,
    &dup_dev,
    &pcl_dev,
    &kms_dev,
    &ch_dev,
    &uw_dev,
    NULL
    };

/* Binary loader

   The binary loader handles absolute system images, that is, system
   images linked /SYSTEM.  These are simply a byte stream, with no
   origin or relocation information.

   -o           for memory, specify origin
*/

t_stat sim_load (FILE *fileref, CONST char *cptr, CONST char *fnam, int flag)
{
t_stat r;
int32 val;
uint32 origin, limit;

if (flag)                                               /* dump? */
    return sim_messagef (SCPE_NOFNC, "Command Not Implemented\n");
origin = 0;                                             /* memory */
limit = (uint32) cpu_unit.capac;
if (sim_switches & SWMASK ('O')) {                      /* origin? */
    origin = (int32) get_uint (cptr, 16, 0xFFFFFFFF, &r);
    if (r != SCPE_OK)
        return SCPE_ARG;
    }

while ((val = Fgetc (fileref)) != EOF) {                /* read byte stream */
    if (origin >= limit)                                /* NXM? */
        return SCPE_NXM;
    WriteB (origin, val);                               /* memory */
    origin = origin + 1;
    }
return SCPE_OK;
}
