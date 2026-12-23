/* vax_mp.h: one host process per simulated CPU (multiprocessor VAXen)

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

   23-Dec-2026  Ulli    First version (docs/SIMH_MP_processes_design.md,
                        steps S1 and S2)

   The multiprocessor simulators (VAX 8300, VAX 8800 family, VAX 6000;
   VAX_MP in vax_defs.h) keep every CPU's state in cpu_ctx[].  With
   SET CPU MP=TURNS (the default) the CPUs take turns in this process, as
   before.  With SET CPU MP=PROCESSES each secondary CPU runs in a host
   process of its own while the simulator runs: guest memory is a shared
   memory segment, byte and word writes and the interlocked instructions
   are atomic across the processes.  See vax_mp.c.
*/

#ifndef VAX_MP_H_
#define VAX_MP_H_       0

#if defined (VAX_MP)

#define MP_TURNS        0                               /* CPUs take turns (default) */
#define MP_PROCESSES    1                               /* one host process per CPU */

extern int32 mp_mode;                                   /* MP_TURNS, MP_PROCESSES */
extern int32 mp_self;                                   /* 0: the primary process (SCP,
                                                           devices, CPU 0); n: the
                                                           process of CPU n */
extern int32 mp_atomic;                                 /* CPU processes run: memory
                                                           writes must be atomic */
extern int32 mp_window;                                 /* time window (instructions) */
extern int32 mp_ilock_held;                             /* this process holds the
                                                           interlock of the
                                                           interlocked instructions */

t_stat mp_set_mode (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
t_stat mp_set_window (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
t_stat mp_set_start (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
t_stat mp_show (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
void mp_help (FILE *st);

t_stat mp_run_start (void);                             /* sim_instr entry: start the
                                                           CPU processes (returns in
                                                           each of them, mp_self = n) */
t_stat mp_run_end (t_stat reason);                      /* sim_instr exit (primary):
                                                           stop them, take their state */
void mp_child_exit (t_stat reason);                     /* CPU process: hand over its
                                                           state and end (no return) */
t_stat mp_poll (void);                                  /* a stop request? (both) */
void mp_child_halted (void);                            /* CPU process: wait while its
                                                           CPU is halted */
t_bool mp_route_check (const char *what, int32 cpu);    /* primary: CPU n is in its own
                                                           process (not yet routed) */

void mp_register_state (void *base, size_t elem_size);  /* per-CPU state the CPU
                                                           process hands back: element
                                                           n of an array */

uint32 *mp_mem_alloc (uint32 size);                     /* guest memory (shared with
                                                           MP=PROCESSES) */
void mp_mem_free (uint32 *mem);

void mp_merge (uint32 *p, uint32 mask, uint32 val);     /* atomic merge into a longword */
void mp_ilock_take (void);                              /* interlocked instructions */
void mp_ilock_release (void);

/* A byte or word store into a longword of guest memory: an atomic merge
   while CPU processes run (another CPU may write the other bytes of the
   longword at the same time), the plain read-modify-write otherwise */

#define MP_MERGE(p,mask,val) \
    do { \
        if (mp_atomic) \
            mp_merge ((p), (uint32) (mask), (uint32) (val)); \
        else \
            *(p) = (*(p) & ~((uint32) (mask))) | ((uint32) (val)); \
        } while (0)

/* The interlocked instructions (BBSSI, BBCCI, ADAWI, INSQHI, INSQTI,
   REMQHI, REMQTI) hold the interlock while CPU processes run; an abort
   (fault, stop) releases it */

#define MP_ILOCK        do { if (mp_atomic) mp_ilock_take (); } while (0)
#define MP_IUNLOCK      do { if (mp_ilock_held) mp_ilock_release (); } while (0)

#else

#define MP_MERGE(p,mask,val) \
    do { \
        *(p) = (*(p) & ~((uint32) (mask))) | ((uint32) (val)); \
        } while (0)
#define MP_ILOCK        do { } while (0)
#define MP_IUNLOCK      do { } while (0)

#endif

#endif
