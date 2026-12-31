/* open-simh-extended/PDP11/pdp11_vsv_cpu.c  v1

   pdp11_vsv_cpu.c: 68000 processor of the VSV21 graphics controller

   Copyright (c) 2026, Ulli and Claude (Anthropic)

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
   THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
   IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
   CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

   31-Dec-2026  Ulli and Claude (Anthropic)  Written for the VSV21
*/

/* The processor is Karl Stenerud's Musashi (MIT licence), which AltairZ80 already uses.  It is compiled
   here a second time, unchanged, as one module with its own configuration and the memory of the VSV21.
   (The larger processors are configured because its tables assume them; only the 68000 is used.)  All its names stay inside this file, except the functions at the end.

   The guard name of AltairZ80's configuration file is defined first, so that this file's settings are used.
*/

#include "sim_defs.h"
#include "pdp11_vsv.h"

#define M68KCONF__HEADER                                /* skip AltairZ80/m68k/m68kconf.h */

#define OPT_OFF                     0
#define OPT_ON                      1
#define OPT_SPECIFY_HANDLER         2

#define M68K_COMPILE_FOR_MAME       OPT_OFF
#define M68K_EMULATE_010            OPT_ON
#define M68K_EMULATE_EC020          OPT_ON
#define M68K_EMULATE_020            OPT_ON
#define M68K_EMULATE_030            OPT_ON
#define M68K_EMULATE_040            OPT_ON
#define M68K_SEPARATE_READS         OPT_OFF
#define M68K_SIMULATE_PD_WRITES     OPT_OFF
#define M68K_EMULATE_INT_ACK        OPT_OFF
#define M68K_INT_ACK_CALLBACK(A)    0
#define M68K_EMULATE_BKPT_ACK       OPT_OFF
#define M68K_BKPT_ACK_CALLBACK()
#define M68K_EMULATE_TRACE          OPT_OFF
#define M68K_EMULATE_RESET          OPT_OFF
#define M68K_RESET_CALLBACK()
#define M68K_CMPILD_HAS_CALLBACK    OPT_OFF
#define M68K_CMPILD_CALLBACK(v,r)
#define M68K_RTE_HAS_CALLBACK       OPT_OFF
#define M68K_RTE_CALLBACK()
#define M68K_TAS_HAS_CALLBACK       OPT_OFF
#define M68K_TAS_CALLBACK()         1
#define M68K_ILLG_HAS_CALLBACK      OPT_OFF
#define M68K_ILLG_CALLBACK(opcode)  0
#define M68K_EMULATE_FC             OPT_OFF
#define M68K_SET_FC_CALLBACK(A)
#define M68K_MONITOR_PC             OPT_OFF
#define M68K_SET_PC_CALLBACK(A)
#define M68K_INSTRUCTION_HOOK       OPT_SPECIFY_HANDLER
#define M68K_INSTRUCTION_CALLBACK(pc) vsv_cpu_hook (pc)
#define M68K_EMULATE_PREFETCH       OPT_OFF
#define M68K_EMULATE_ADDRESS_ERROR  OPT_OFF
#define M68K_LOG_ENABLE             OPT_OFF
#define M68K_LOG_1010_1111          OPT_OFF
#define M68K_LOG_FILEHANDLE         stdout
#define M68K_EMULATE_PMMU           OPT_OFF
#define M68K_USE_64_BIT             OPT_ON

static VSV_BD *vsv_cpu_bd;                              /* board whose program runs */
static t_bool vsv_cpu_end;                              /* the program returned */

static void vsv_cpu_hook (unsigned int pc);
static unsigned int vsv_cpu_rb (unsigned int a);
static unsigned int vsv_cpu_rw (unsigned int a);
static unsigned int vsv_cpu_rl (unsigned int a);
static void vsv_cpu_wb (unsigned int a, unsigned int d);
static void vsv_cpu_ww (unsigned int a, unsigned int d);
static void vsv_cpu_wl (unsigned int a, unsigned int d);

#define m68k_read_memory_8          vsv_cpu_rb
#define m68k_read_memory_16         vsv_cpu_rw
#define m68k_read_memory_32         vsv_cpu_rl
#define m68k_write_memory_8         vsv_cpu_wb
#define m68k_write_memory_16        vsv_cpu_ww
#define m68k_write_memory_32        vsv_cpu_wl

#include "../AltairZ80/m68k/m68kcpu.c"
#include "../AltairZ80/m68k/m68kops.c"
#include "../AltairZ80/m68k/m68kopac.c"
#include "../AltairZ80/m68k/m68kopdm.c"
#include "../AltairZ80/m68k/m68kopnz.c"
#include "../AltairZ80/m68k/softfloat/softfloat.c"

#define VSV_CPU_RET     0x00FFFFF0                      /* return address of a called program */
#define VSV_CPU_NOP     0x4E71

/* Memory: the bus is 16 bits wide.  Pages of the RAM hold the words as the host's DMA wrote them. */

static unsigned int vsv_cpu_rw (unsigned int a)
{
a &= 0xFFFFFE;
if ((a >= VSV_RAMBASE) && (a < (VSV_RAMBASE + VSV_RAMSIZE)))
    return VSV_RAM (vsv_cpu_bd)[(a - VSV_RAMBASE) >> 1];
if (a >= VSV_CPU_RET)
    return VSV_CPU_NOP;
return vsv_io_rd (vsv_cpu_bd, a) & 0xFFFF;
}

static unsigned int vsv_cpu_rb (unsigned int a)
{
unsigned int d = vsv_cpu_rw (a);

return (a & 1) ? (d & 0xFF) : ((d >> 8) & 0xFF);
}

static unsigned int vsv_cpu_rl (unsigned int a)
{
return (vsv_cpu_rw (a) << 16) | vsv_cpu_rw (a + 2);
}

static void vsv_cpu_wm (unsigned int a, unsigned int d, unsigned int mask)
{
a &= 0xFFFFFE;
if ((a >= VSV_RAMBASE) && (a < (VSV_RAMBASE + VSV_RAMSIZE))) {
    uint16 *p = &VSV_RAM (vsv_cpu_bd)[(a - VSV_RAMBASE) >> 1];

    *p = (uint16)((*p & ~mask) | (d & mask));
    }
else
    vsv_io_wr (vsv_cpu_bd, a, d & mask, mask);
}

static void vsv_cpu_ww (unsigned int a, unsigned int d)
{
vsv_cpu_wm (a, d, 0xFFFF);
}

static void vsv_cpu_wb (unsigned int a, unsigned int d)
{
vsv_cpu_wm (a, (a & 1) ? (d & 0xFF) : ((d & 0xFF) << 8), (a & 1) ? 0x00FF : 0xFF00);
}

static void vsv_cpu_wl (unsigned int a, unsigned int d)
{
vsv_cpu_ww (a, (d >> 16) & 0xFFFF);
vsv_cpu_ww (a + 2, d & 0xFFFF);
}

static void vsv_cpu_hook (unsigned int pc)              /* before every instruction */
{
if ((pc & 0xFFFFFF) == VSV_CPU_RET) {
    vsv_cpu_end = TRUE;
    m68k_end_timeslice ();
    }
}

/* Call a program.  It runs to its RTS, or until the number of cycles is used up. */

uint32 vsv_cpu_call (VSV_BD *b, uint32 pc, uint32 cycles, uint32 *d0)
{
static t_bool init = FALSE;
uint32 used = 0, sp = VSV_RAMBASE + VSV_RAMSIZE - 16;

vsv_cpu_bd = b;
vsv_cpu_end = FALSE;
if (!init) {
    m68k_init ();
    init = TRUE;
    }
m68k_set_cpu_type (M68K_CPU_TYPE_68000);
m68k_pulse_reset ();
vsv_cpu_wl (sp, VSV_CPU_RET);
m68k_set_reg (M68K_REG_SP, sp);
m68k_set_reg (M68K_REG_D0, 0);
m68k_set_reg (M68K_REG_PC, pc);
while (!vsv_cpu_end && (used < cycles))
    used += m68k_execute (10000);
*d0 = m68k_get_reg (NULL, M68K_REG_D0);
return vsv_cpu_end ? VSV_CPU_OK : VSV_CPU_TIME;
}
