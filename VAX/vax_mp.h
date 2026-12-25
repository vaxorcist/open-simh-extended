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

   23-Dec-2026  Ulli    mp_register_state_part, mp_register_abort_state_cpu,
                        model hooks mp_io_local, mp_publish, mp_call,
                        MP_CALL (VAX 6000)
   23-Dec-2026  Ulli    Step S3 and the shared part of S6-S8: the I/O
                        mailbox (MP_READIO ... MP_WRITEREGU, mp_ipr_rd,
                        mp_ipr_wr), shared interrupt flags (mp_share),
                        per-CPU timer units (mp_register_unit), the
                        machine check state of a failed access
                        (mp_register_abort_state), start and halt of a
                        secondary across the processes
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
extern int32 mp_model_ok;                               /* the model routes its CPUs'
                                                           hardware (start, halt,
                                                           interrupts, consoles) */
extern int32 mp_ilock_held;                             /* this process holds the
                                                           interlock of the
                                                           interlocked instructions */

#define MP_IPI_STRIDE   16                              /* uint32s per CPU in mp_ipi_seq */
#define MP_IPI_GRACE    20                              /* instructions of the target
                                                           before it acknowledges */
#define MP_IPI_WAIT     10                              /* ms a sender waits at most */
extern volatile uint32 *mp_ipi_seq;                     /* IPIs sent to CPU n (a count,
                                                           [n * MP_IPI_STRIDE]) */
extern uint32 mp_ipi_seen;                              /* this process: the last seen */
extern int32 mp_ipi_grace;                              /* instructions until its ack */
extern uint32 mp_ipi_timeouts;                          /* sender waits that timed out */
void mp_ipi_post (int32 n);                             /* count an IPI to CPU n, wait
                                                           for its acknowledgement */
void mp_ipi_ack (void);                                 /* acknowledge what was seen */
void cpu_mp_ipi (int32 target);                         /* a model: this CPU sent an
                                                           IPI to CPU target
                                                           (vax_cpu.c) */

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
void mp_register_state_part (void *base, size_t stride, size_t size);
                                                        /* the same for size bytes at
                                                           base + n * stride */
void mp_share (void **pptr, void *home, size_t size);   /* *pptr points to home; while
                                                           CPU processes run, to a
                                                           copy all processes share */
void mp_register_unit (UNIT *uptr, int32 cpu);          /* a timer unit of CPU cpu: it
                                                           runs in that CPU's process */
void mp_register_abort_state (void *ptr, size_t size);  /* model state a failed access
                                                           sets for the machine check */
void mp_register_abort_state_cpu (void *base, size_t stride, size_t size);
                                                        /* the same, per CPU (element n
                                                           of an array) */
extern int32 (*mp_io_local)(int32 op, uint32 pa);       /* model: an I/O access the CPU
                                                           process does itself (its own
                                                           private hardware) */
extern void (*mp_publish)(void);                        /* model: primary, at its turn
                                                           ends (interrupt levels for
                                                           the CPU processes) */
extern int32 (*mp_call)(int32 a, int32 b);              /* model: an MP_CALL request
                                                           (e.g. an IDENT), primary */
extern int32 (*mp_cpu_num)(int32 n);                    /* model: the CPU number the
                                                           guest knows for context n
                                                           (VAX 8800: the primary need
                                                           not be CPU 0); NULL: n */
extern int32 (*mp_cpu_count)(void);                     /* model: the CPUs of the
                                                           model; NULL: KA_NUM */
int32 mp_cpu_name (int32 n);                            /* mp_cpu_num, or n */

/* The I/O mailbox: in a CPU process every access to I/O space and to the
   IPRs the model names (MP_IPR_REMOTE) is carried out by the primary,
   with cur_cpu set to the asking CPU; an abort there (machine check,
   reserved operand) is raised again in the CPU process */

#define MP_RIO          1
#define MP_RIOU         2
#define MP_RREG         3
#define MP_RREGU        4
#define MP_WIO          5
#define MP_WIOU         6
#define MP_WREG         7
#define MP_WREGU        8
#define MP_RIPR         9
#define MP_WIPR         10
#define MP_CALL         11

int32 mp_io (int32 op, int32 a, int32 val, int32 lnt);
t_bool mp_child_halt_req (int32 *code);                 /* CPU process: the primary asks
                                                           its CPU to halt */
void mp_child_start_check (void);                       /* CPU process: a pending start */
t_bool mp_halt_note (int32 cpu, int32 code, int32 pc);  /* CPU process: its CPU halted */
t_bool mp_start_reg (int32 cpu, int32 rg, int32 val);   /* primary: console deposit and */
t_bool mp_start_cpu (int32 cpu, uint32 addr);           /* start of a secondary in its
                                                           own process */
t_bool mp_halt_cpu (int32 cpu, int32 code);             /* primary: halt it there */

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

/* The I/O calls of vax_mmu.h */

#define MP_READIO(p,l)      (mp_self? mp_io (MP_RIO, (int32) (p), 0, (l)): ReadIO ((p), (l)))
#define MP_READIOU(p,l)     (mp_self? mp_io (MP_RIOU, (int32) (p), 0, (l)): ReadIOU ((p), (l)))
#define MP_READREG(p,l)     (mp_self? mp_io (MP_RREG, (int32) (p), 0, (l)): ReadReg ((p), (l)))
#define MP_READREGU(p,l)    (mp_self? mp_io (MP_RREGU, (int32) (p), 0, (l)): ReadRegU ((p), (l)))
#define MP_WRITEIO(p,v,l)   do { if (mp_self) mp_io (MP_WIO, (int32) (p), (v), (l)); else WriteIO ((p), (v), (l)); } while (0)
#define MP_WRITEIOU(p,v,l)  do { if (mp_self) mp_io (MP_WIOU, (int32) (p), (v), (l)); else WriteIOU ((p), (v), (l)); } while (0)
#define MP_WRITEREG(p,v,l)  do { if (mp_self) mp_io (MP_WREG, (int32) (p), (v), (l)); else WriteReg ((p), (v), (l)); } while (0)
#define MP_WRITEREGU(p,v,l) do { if (mp_self) mp_io (MP_WREGU, (int32) (p), (v), (l)); else WriteRegU ((p), (v), (l)); } while (0)

#else

#define MP_MERGE(p,mask,val) \
    do { \
        *(p) = (*(p) & ~((uint32) (mask))) | ((uint32) (val)); \
        } while (0)
#define MP_ILOCK        do { } while (0)
#define MP_IUNLOCK      do { } while (0)
#define MP_READIO(p,l)      ReadIO ((p), (l))
#define MP_READIOU(p,l)     ReadIOU ((p), (l))
#define MP_READREG(p,l)     ReadReg ((p), (l))
#define MP_READREGU(p,l)    ReadRegU ((p), (l))
#define MP_WRITEIO(p,v,l)   WriteIO ((p), (v), (l))
#define MP_WRITEIOU(p,v,l)  WriteIOU ((p), (v), (l))
#define MP_WRITEREG(p,v,l)  WriteReg ((p), (v), (l))
#define MP_WRITEREGU(p,v,l) WriteRegU ((p), (v), (l))

#endif

#endif
