/* vax820_syslist.c: VAX 8200 device list

   Copyright (c) 2019, Matt Burke
   This module incorporates code from SimH, Copyright (c) 1998-2008, Robert M Supnik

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
*/

#include "vax_defs.h"
#include "sim_sound.h"

char sim_name[] = "VAX 8200 (KA820)";

void vax_init(void)
{
sim_savename = "VAX820";
/* Realistic CPU speed in the realism mode: a VAX 8200 (one KA820) is
   about 0.8 of a VAX-11/780 (0.8 VUP), so about 400K instructions per
   second (VUPs times the VAX-11/780's 500K, the method of the VAX-11/750's
   300K). Provisional: to be calibrated with a CPU benchmark on a real
   machine. */
sim_sound_set_throttle ("400K");
}

extern DEVICE cpu_dev;
extern DEVICE tlb_dev;
extern DEVICE bi_dev;
extern DEVICE ka_dev[KA_NUM];
extern DEVICE slu_dev;
extern DEVICE mctl_dev;
extern DEVICE uba_dev;
extern DEVICE clk_dev;
extern DEVICE wtc_dev;
extern DEVICE tmr_dev;
extern DEVICE tti_dev, tto_dev;
extern DEVICE fl_dev;
extern DEVICE dt_dev;
extern DEVICE tdc_dev;
extern DEVICE cr_dev;
extern DEVICE lpt_dev;
extern DEVICE rq_dev, rqb_dev, rqc_dev, rqd_dev;
extern DEVICE rl_dev;
extern DEVICE hk_dev;
extern DEVICE rk_dev;
extern DEVICE ry_dev;
extern DEVICE ts_dev;
extern DEVICE tq_dev;
extern DEVICE dz_dev;
extern DEVICE dmf_dev;
extern DEVICE dmb_dev;
extern DEVICE kdb_dev;
extern DEVICE et_dev;
extern DEVICE tb_dev;
extern DEVICE vh_dev;
extern DEVICE xu_dev, xub_dev;
extern DEVICE dmc_dev;
extern DEVICE dmp_dev;
extern DEVICE dup_dev;
extern DEVICE pcl_dev;
extern DEVICE kms_dev;
extern DEVICE ch_dev;
extern DEVICE uw_dev;

extern UNIT cpu_unit;
extern void WriteB (uint32 pa, int32 val);
extern void rom_wr_B (int32 pa, int32 val);

DEVICE *sim_devices[] = { 
    &cpu_dev,
    &tlb_dev,
    &bi_dev,
    &ka_dev[0],
    &ka_dev[1],
    &slu_dev,
    &mctl_dev,                                  /* MS820 memory boards MCTL0-MCTL11 */
    &uba_dev,
    &clk_dev,
    &wtc_dev,
    &tmr_dev,
    &tti_dev,
    &tto_dev,
    &fl_dev,
    &dt_dev,
    &tdc_dev,
    &dz_dev,
    &dmf_dev,                                   /* DMF32 (async + LP) */
    &dmb_dev,                                   /* DMB32 (VAXBI node) */
    &kdb_dev,                                   /* KDB50 (VAXBI node) */
    &et_dev,                                    /* DEBNA (VAXBI node) */
    &tb_dev,                                    /* KLESI-B (VAXBI node) */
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
    &dmp_dev,                                   /* DMP11 (Unibus) */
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
