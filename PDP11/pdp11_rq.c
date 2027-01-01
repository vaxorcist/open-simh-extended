/* pdp11_rq.c: MSCP disk controller simulator

   Copyright (c) 2002-2013, Robert M Supnik
   Derived from work by Stephen F. Shirron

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
   ROBERT M SUPNIK BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
   IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
   CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

   Except as contained in this notice, the name of Robert M Supnik shall not be
   used in advertising or otherwise to promote the sale, use or other dealings
   in this Software without prior written authorization from Robert M Supnik.

   rq           MSCP disk controller

   26-Dec-26    Ulli    A transfer cancelled by a controller reset or by the
                        MSCP ABORT command, or ended by a write protection
                        set meanwhile, no longer leaves its completion flag
                        set: the unit's next transfer ended at once with the
                        old buffer (known issue 252)
   23-Dec-26    Ulli    VAX 6000: the KDM70's tape side: TMSCP packets go to
                        the tape server in pdp11_tq.c (devices KDMT-KDMDT)
                        and its responses come back through this port with
                        its own credits; mapped tape transfers; the port's
                        resets reset it; realism mode port rule with tapes
                        (known issue 232)
   23-Dec-26    Ulli    KDB50, KDM70: their own SET/SHOW lists (rq_nat_mod):
                        no controller types (SET KDM RQDX3 ... were listed
                        but refused), SDI drive types only, the NODE help of
                        the device, no BI on the KDM70; HELP KDB and HELP
                        KDM without the RQ text (Ulli)
   22-Dec-26    Ulli    VAX 6000: up to four KDM70s (devices KDM-KDMD), XMI
                        nodes with IP/SA at +40/+44 and interrupt destination
                        +48, after VMS V5.5's PUDRIVER, SYSLOA1202 and VMB
                        (docs/VAX6000_KDM70_design.md); native controllers
                        (KDB50, KDM70) share the physical memory access and
                        30-bit ring addresses; SDI ports per controller type
                        (KDM70: 8); a KDM70 accepts a step 1 word without <15>
                        and answers its TMSCP connection with no tape units
   20-Dec-26    Ulli    Known issues 10, 12, 13: an MSCP AVAILABLE with
                        spin-down that unloads a removable medium now
                        ends like a DETACH (attention pending cleared,
                        realism state reset); the LBN plausibility check
                        documented as covered by the range checks; HELP
                        RQ names the controller type it is set to;
                        known issue 26: SET RQn UNIT=p takes a plug number
                        that only a disabled unit holds (the disabled
                        unit gets the old number in exchange); known
                        issue 50: a controller whose type was never set
                        follows the bus of the PDP-11 model (UDA50A on a
                        Unibus CPU, RQDX3/RQDX1 on a Qbus CPU) at every
                        reset instead of keeping the type of the first one
   18-Dec-26    Ulli    VAX 8800: on any of up to four VAXBIs (SET KDB BI=b);
                        the node is BI * 16 + node, its interrupt request
                        bit BI_REQ_SET/CLR (vax_bi.h)
   05-Dec-26    Ulli    Mapped transfers (KDB50): physical address 0 is a
                        valid map result; a write whose first word could
                        not be fetched ends with a host buffer access
                        error instead of never completing (VMS crash dump
                        hung in SHUTDOWN, known issue 184)
   01-Dec-26    Ulli    Help text of SET RQn RA8U (HELP/SHOW audit)
   17-Nov-26    Ulli    Realism mode: SET SOUND ENABLED checks the rules on
                        a snapshot first (dry run), so that a refusal by
                        another device leaves the RQ units as they were
   17-Nov-26    Ulli    KDB50 per its microcode listing (version 19): DTYPE
                        1311010E, versions 19/0x11 to the host, poll after
                        each ring interrupt
   16-Nov-26    Ulli    KDB50: a write to IP polls like a read (VMS V5.5
                        PUDRIVER writes IP to start the controller)
   16-Nov-26    Ulli    KDB50: ring descriptors carry 30-bit VAXBI physical
                        addresses, not 22-bit Qbus addresses (VMS V5.5
                        boot driver's packets above 4 MB)
   16-Nov-26    Ulli    Compare host data: a memory error stored the byte
                        count as the bad host address (ba + i, not bc - i)
   10-Nov-26    Ulli    Sound realism mode: SDI drives (RA, ESE, RA8U) only on
                        a UDA50, UDA50A or KDA50, at most 4 drives there;
                        UDA50/UDA50A only on the Unibus, KDA50 only on Qbus;
                        RA80 capacity explained (237212 as a real RA80);
                        RA81 start 20 s, RA80 40 s (User Guides)
   10-Nov-26    Ulli    Sound realism mode for the fixed RA drives (RA70,
                        RA71, RA72, RA73, RA80, RA81, RA82, RA90, RA92): each
                        has a RUN/STOP button (SET RQn ONLINE/OFFLINE, ATTACH
                        waits for ONLINE, AVAILABLE with spin-down spins the
                        drive down), registers SPINUPRAnn/SPINDOWNRAnn, a
                        realistic seek/rotation/transfer timing and seek
                        sounds (sound/ra70 ... ra92, registers SEEKRAnnS/
                        SEEKRAnnM); RA60/RC25 unchanged
   07-Nov-26    Ulli    Help: seek sounds fall back to sound/default_disk
   07-Nov-26    Ulli    RC25/RCF25 geometry 31 sectors x 2 surfaces x 821
                        cylinders (was 50 x 8 x 1260; GET UNIT STATUS); sound
                        realism mode: realistic configuration rules (RC25
                        pairs on a KLESI only, even/odd unit numbers, a KLESI
                        only with RC25 drives, at most 4 units), checked at
                        SET SOUND ENABLED and kept by SET RQ <ctype>, SET RQn
                        <type>, SET RQn UNIT=, DRIVES= and ATTACH; AVAILABLE
                        with spin-down always stops the whole RC25 drive;
                        KLESI controller timeout 15 s, ABORT only of queued
                        commands
   06-Nov-26    Ulli    Sound realism mode for the RC25: the removable RC25
                        and the fixed RCF25 of one drive share one spindle and
                        one actuator (RUN button: SET RQn ONLINE/OFFLINE on
                        either unit, registers SPINUPRC25/SPINDOWNRC25, the
                        fixed disk only turns with a cartridge loaded);
                        realistic RC25 seek/transfer times and seek sounds
                        (sound/rc25, registers SEEKRC25S/SEEKRC25M)
   04-Nov-26    Ulli    Sound realism mode (SET SOUND ENABLED) for the RA60,
                        the removable-pack drive: SET RQn ONLINE/OFFLINE (RUN/
                        STOP button) spins the drive up/down (registers SPINUP,
                        SPINDOWN), ATTACH waits for ONLINE, AVAILABLE with spin-
                        down spins down; realistic seek/transfer times and seek
                        sounds (sound/ra60, registers SEEKRA60S/SEEKRA60M)
   23-Oct-13    RMS     Revised for new boot setup routine
   09-Dec-12    MB      Added support for changing controller type.
   24-Oct-12    MB      Added mapped transfers for VAX
   29-Jan-11    HUH     Added RC25, RCF25 and RA80 disks
                        Not all disk parameters set yet
                        "KLESI" MSCP controller (3) / port (1) types for RC25 
                        not yet implemented
                        
                        Remarks on the RC25 disk drives: 
                        In "real" life the RC25 drives exist in pairs only,
                        one RC25 (removable) and one RCF25 (fixed) in one housing.
                        The removable platter has always got an even drive number 
                        (e.g. "0"), the fixed platter has always got the next (odd) 
                        drive number (e.g. "1"). These two rules are not enforced 
                        by the disk drive simulation.
   07-Mar-11    MP      Added working behaviors for removable device types.
                        This allows physical CDROM's to come online and be 
                        ejected.
   02-Mar-11    MP      Fixed missing information from save/restore which
                        caused operations to not complete correctly after 
                        a restore until the OS reset the controller.
   02-Feb-11    MP      Added Autosize support to rq_attach
   28-Jan-11    MP      Adopted use of sim_disk disk I/O library
                         - added support for the multiple formats sim_disk
                           provides (SimH, RAW, and VHD)
                         - adjusted to potentially leverage asynch I/O when 
                           available
                         - Added differing detailed debug output via sim_debug
   14-Jan-09    JH      Added support for RD32 disc drive
   18-Jun-07    RMS     Added UNIT_IDLE flag to timer thread
   31-Oct-05    RMS     Fixed address width for large files
   16-Aug-05    RMS     Fixed C++ declaration and cast problems
   22-Jul-05    RMS     Fixed warning from Solaris C (Doug Gwyn)
   17-Jan-05    RMS     Added more RA and RD disks
   31-Oct-04    RMS     Added -L switch (LBNs) to RAUSER size specification
   01-Oct-04    RMS     Revised Unibus interface
                        Changed to identify as UDA50 in Unibus configurations
                        Changed width to be 16b in all configurations
                        Changed default timing for VAX
   24-Jul-04    RMS     VAX controllers luns start with 0 (Andreas Cejna)
   05-Feb-04    RMS     Revised for file I/O library
   25-Jan-04    RMS     Revised for device debug support
   12-Jan-04    RMS     Fixed bug in interrupt control (Tom Evans)
   07-Oct-03    RMS     Fixed problem with multiple RAUSER drives
   17-Sep-03    RMS     Fixed MB to LBN conversion to be more accurate
   11-Jul-03    RMS     Fixed bug in user disk size (Chaskiel M Grundman)
   19-May-03    RMS     Revised for new conditional compilation scheme
   25-Apr-03    RMS     Revised for extended file support
   14-Mar-03    RMS     Fixed variable size interaction with save/restore
   27-Feb-03    RMS     Added user-defined drive support
   26-Feb-03    RMS     Fixed bug in vector calculation for VAXen
   22-Feb-03    RMS     Fixed ordering bug in queue process
   12-Oct-02    RMS     Added multicontroller support
   29-Sep-02    RMS     Changed addressing to 18b in Unibus mode
                        Added variable address support to bootstrap
                        Added vector display support
                        Fixed status code in HBE error log
                        Consolidated MSCP/TMSCP header file
                        New data structures
   16-Aug-02    RMS     Removed unused variables (David Hittner)
   04-May-02    RMS     Fixed bug in polling loop for queued operations
   26-Mar-02    RMS     Fixed bug, reset routine cleared UF_WPH
   09-Mar-02    RMS     Adjusted delays for M+ timing bugs
   04-Mar-02    RMS     Added delays to initialization for M+, RSTS/E
   16-Feb-02    RMS     Fixed bugs in host timeout logic, boot
   26-Jan-02    RMS     Revised bootstrap to conform to M9312
   06-Jan-02    RMS     Revised enable/disable support
   30-Dec-01    RMS     Revised show routines
   19-Dec-01    RMS     Added bigger drives
   17-Dec-01    RMS     Added queue process
*/

#if defined (VM_PDP10)                                  /* PDP10 version */
#error "RQDX3 not supported on PDP-10!"

#elif defined (VM_VAX)                                  /* VAX version */
#include "vax_defs.h"
#define RQ_QTIME        100
#define RQ_XTIME        1000                            /* VMS V4.7 boot misses a
                                                           read that completes
                                                           within ~200 instructions */
#define OLDPC           fault_PC
extern int32 fault_PC;

#else                                                   /* PDP-11 version */
#include "pdp11_defs.h"
#define RQ_QTIME        200
#define RQ_XTIME        500
#define OLDPC           MMR2
extern int32 MMR2;
#endif

/* VAX 8200/8300 and VAX 8800 family: a fifth controller, the KDB50 on the
   VAXBI (device KDB).
   It runs the same MSCP server as the Unibus/Qbus controllers; its host
   interface (BIIC registers, IP/SA in the BIIC general purpose registers,
   BI interrupts, physical memory access) is at the end of this file. */

/* VAX 6000: also up to four KDM70s, native XMI nodes (devices KDM, KDMB,
   KDMC, KDMD; controller indexes 5-8).  Their host interface (XMI
   registers, IP/SA at node +40/+44, XMI interrupts) is at the end of this
   file, after the KDB50's (docs/VAX6000_KDM70_design.md). */

#if defined (VAX_6000) && !defined (RQ_NUMCT)
#define RQ_KDB          1
#define RQ_KDB_CIDX     4                               /* the KDB50's index */
#define RQ_KDM          1
#define RQ_KDM_CIDX     5                               /* the first KDM70's index */
#define RQ_KDM_NUM      4                               /* KDM70s (EK-KDM70-UG table 1-2) */
#define RQ_NUMCT        9
#endif

#if defined (VAX_BI) && !defined (RQ_NUMCT)             /* VAX 8200, VAX 8800 */
#define RQ_KDB          1
#define RQ_KDB_CIDX     4                               /* its controller index */
#define RQ_NUMCT        5
#endif

#if !defined (RQ_NUMCT)
#define RQ_NUMCT        4
#elif (RQ_NUMCT > 4) && !defined (RQ_KDB)
#error "Assertion failure: RQ_NUMCT exceeds 4"
#endif

#if defined (VAX_610)
#define MICROVAX1       1
#else
#define MICROVAX1       0
#endif

#include "pdp11_uqssp.h"
#include "pdp11_mscp.h"
#include "sim_disk.h"
#include "sim_sound.h"
#include <math.h>

#define UF_MSK          (UF_CMR|UF_CMW)                 /* settable flags */

#define RQ_SH_MAX       24                              /* max display wds */
#define RQ_SH_PPL       8                               /* wds per line */
#define RQ_SH_DPL       4                               /* desc per line */
#define RQ_SH_RI        001                             /* show rings */
#define RQ_SH_FR        002                             /* show free q */
#define RQ_SH_RS        004                             /* show resp q */
#define RQ_SH_UN        010                             /* show unit q's */
#define RQ_SH_ALL       017                             /* show all */

#define RQ_CLASS        1                               /* RQ class: Mass storage controllers */
#define RQ_HVER         1                               /* hardware version */
#define RQ_SVER         3                               /* software version */
#define KDB_HVER        0x11                            /* KDB50: board revisions (DTYPE<23:16>) */
#define KDB_SVER        19                              /* KDB50: microcode version 19 (V2.0) */
#define RQ_DHTMO        60                              /* def host timeout */
#define RQ_DCTMO        120                             /* def ctrl timeout */
#define RQ_NUMDR        4                               /* def # drives */
#define RQ_MAXDR        254                             /* max # drives */
#define RQ_NUMBY        512                             /* bytes per block */
#define RQ_MAXFR        (1 << 16)                       /* max xfer */
#define RQ_MAPXFER      (1u << 31)                      /* mapped xfer */
#define RQ_M_PFN        0x1FFFFF                        /* map entry PFN */

#define UNIT_V_ONL      (DKUF_V_UF + 0)                 /* online */
#define UNIT_V_ATP      (UNIT_V_ONL + 1)                /* attn pending */
#define UNIT_V_DTYPE    (UNIT_V_ATP + 1)                /* drive type */
#define UNIT_W_DTYPE    6                               /* 6b drive type encode */
#define UNIT_M_DTYPE    ((1u << UNIT_W_DTYPE) - 1)
#define UNIT_ONL        (1 << UNIT_V_ONL)
#define UNIT_ATP        (1 << UNIT_V_ATP)
#define UNIT_NOAUTO     DKUF_NOAUTOSIZE                 /* noautosize */
#define UNIT_DTYPE      (UNIT_M_DTYPE << UNIT_V_DTYPE)
#define GET_DTYPE(x)    (((x) >> UNIT_V_DTYPE) & UNIT_M_DTYPE)
#define cpkt            us9                             /* current packet */
#define pktq            us10                            /* packet queue */
#define uf              buf                             /* settable unit flags */
#define cnum            wait                            /* controller index */
#define unit_plug       u4                              /* drive unit plug value */
#define io_status       u5                              /* io status from callback */
#define io_complete     u6                              /* io completion flag */
/* we can re-use filebuf because we don't set UNIT_BUFABLE in flags */
#define rqxb            filebuf                         /* xfer buffer */
#define RQ_RMV(u)       ((drv_tab[GET_DTYPE (u->flags)].flgs & RQDF_RMV)? \
                        UF_RMV: 0)
#define RQ_WPH(u)       (((drv_tab[GET_DTYPE (u->flags)].flgs & RQDF_RO) || \
                        (u->flags & UNIT_WPRT) || sim_disk_wrp (u))? UF_WPH: 0)

#define CST_S1          0                               /* init stage 1 */
#define CST_S1_WR       1                               /* stage 1 wrap */
#define CST_S2          2                               /* init stage 2 */
#define CST_S3          3                               /* init stage 3 */
#define CST_S3_PPA      4                               /* stage 3 sa wait */
#define CST_S3_PPB      5                               /* stage 3 ip wait */
#define CST_S4          6                               /* stage 4 */
#define CST_UP          7                               /* online */
#define CST_DEAD        8                               /* fatal error */

#define ERR             0                               /* must be SCPE_OK! */
#define OK              1

#define RQ_TIMER        (RQ_MAXDR)
#define RQ_QUEUE        (RQ_MAXDR + 1)

/* Internal packet management.  The real RQDX3 manages its packets as true
   linked lists.  However, use of actual addresses in structures won't work
   with save/restore.  Accordingly, the packets are an arrayed structure,
   and links are actually subscripts.  To minimize complexity, packet[0]
   is not used (0 = end of list), and the number of packets must be a power
   of two.
*/

#define RQ_NPKTS        32                              /* # packets (pwr of 2) */
#define RQ_M_NPKTS      (RQ_NPKTS - 1)                  /* mask */
#define RQ_PKT_SIZE_W   32                              /* payload size (wds) */
#define RQ_PKT_SIZE     (RQ_PKT_SIZE_W * sizeof (int16))

struct rqpkt {
    uint16      link;                                   /* link to next */
    uint16      d[RQ_PKT_SIZE_W];                       /* data */
    };

/* Packet payload extraction and insertion; cp defines controller */

#define GETP(p,w,f)     ((cp->pak[p].d[w] >> w##_V_##f) & w##_M_##f)
#define GETP32(p,w)     (((uint32) cp->pak[p].d[w]) | \
                        (((uint32) cp->pak[p].d[(w)+1]) << 16))
#define PUTP32(p,w,x)   cp->pak[p].d[w] = (x) & 0xFFFF; \
                        cp->pak[p].d[(w)+1] = ((x) >> 16) & 0xFFFF

/* Disk formats.  An RQDX3 disk consists of the following regions:

   XBNs         Extended blocks - contain information about disk format,
                also holds track being reformatted during bad block repl.
                Size = sectors/track + 1, replicated 3 times.
   DBNs         Diagnostic blocks - used by diagnostics.  Sized to pad
                out the XBNs to a cylinder boundary.
   LBNs         Logical blocks - contain user information.
   RCT          Replacement control table - first block contains status,
                second contains data from block being replaced, remaining
                contain information about replaced bad blocks.
                Size = RBNs/128 + 3, replicated 4-8 times.
   RBNs         Replacement blocks - used to replace bad blocks.

   The simulator does not need to perform bad block replacement; the
   information below is for simulating RCT reads, if required.

   Note that an RA drive has a different order: LBNs, RCT, XBN, DBN;
   the RBNs are spare blocks at the end of every track.
*/

#define RCT_OVHD        2                               /* #ovhd blks */
#define RCT_ENTB        128                             /* entries/blk */
#define RCT_END         0x80000000                      /* marks RCT end */

/* The RQDX3 supports multiple disk drive types (x = not implemented):

   type  sec  surf  cyl   tpg  gpc  RCT   LBNs    notes
   RX18  9    1     40    9    1    -     360
   RX50  10   1     80    5    16   -     800
   RX33  15   2     80    2    1    -     2400
x  RD50  17   4     153   ?    ?    ?     ?       Seagate ST-506
   RD51  18   4     306   4    1    36*4  21600   Seagate ST-412
   RD31  17   4     615   4    1    3*8   41560   Seagate ST-225
   RD52  17   8     512   8    1    4*8   60480   Quantum 540, ATASI 3046, Evotek ET3540
   RD32  17   6     820   6    1    4*8   83204   Seagate ST-251
   RD33  17   7     1170  7    1    5*8   138565  Microscience HH-1090
   RD53  17   8     1024  8    1    5*8   138672  Micropolis 1325, Micropolis 1335
   RD54  17   15    1225  15   1    7*8   311200  Maxtor XT-2190

   The simulator also supports larger drives that only existed
   on SDI controllers (UDA50/UDA50A, KDA50, KDB50).

   type  sec  surf  cyl   tpg  gpc  RCT   LBNs
   RA60  42+  6     1600  6    1    1008  400176
   RA80  31   14    546   ?    ?    ?     237212 (see below)
   RA81  51+  14    1258  14   1    2856  891072
   RA82  57+  15    1435  15   1    3420  1216665
   RA70  33+  11   >1507  11   1    ?     547041
   RA71  51+  14    1921  14   1    1428  1367310         
   RA72  51+  20    1921  20   1    2040  1953300
   RA73  70+  21   >2667  21   1    ?     3920490
   RA90  69+  13    2656  13   1    1794  2376153
   RA92  73+  13    3101  13   1    949   2940951
   ESE20 4    128   480   ?    ?    ?     245760
   ESE52 4    128   465   ?    ?    ?     238080
   ESE56 4    128   465   ?    ?    ?     1196544
   ESE58 4    128   465   ?    ?    ?     1915392

   RA80: the User Guide (EK-0RA80-UG-001) gives 546 logical cylinders and
   236,964 LBNs (31*14*546); a real RA80 reports 237,212 LBNs in its MSCP
   unit status (Usenet comp.periphs: "237212-236964 == 248 == 31*8"; a 4.3BSD
   site used 237,212 blocks without problems, comp.bugs.4bsd, Dec 1986).
   SIMH reports 237,212 like the real drive.  The R80 HDA (561 tracks per
   head) is also the RM80 (Massbus) and RB80 (RB730): there 31*14*559 =
   242,606 blocks, without the DSA replacement and table areas.

   LESI attached RC25 disks (one removable, one fixed)

   type  sec  surf  cyl   tpg  gpc  RCT   LBNs
   RC25  31   2     821   ?    ?    ?     50902
   RCF25 31   2     821   ?    ?    ?     50902

   DSSI attached ISEs, as the simulation currently stands the DSSI
   devices are accessed in a pseudo-KFQSA manner -- the ISEs are
   accessed as Storage System Port (SSP) devices, like the RQDX3 or
   UDA50/KDA50; however the exact function of the KFQSA is not, neither
   are the SHAC or EDA640 controllers.

   type  sec  surf  cyl   tpg  gpc  RCT   LBNs
   RF30  37   6     1320  ?    ?    ?     293040
   RF31  50   8     1861  ?    ?    ?     744400
   RF35  57   14    1861  ?    ?    ?     1485078
x  RF36  ?    ?     ?     ?    ?    ?     ?
   RF71  37   16    1320  ?    ?    ?     781440
   RF72  50   21    1861  ?    ?    ?     1954050
   RF73  71   21    2621  ?    ?    ?     3907911
x  RF74  ?    ?     ?     ?    ?    ?     ?
x  RF75  ?    ?     ?     ?    ?    ?     ?

   Each drive can be a different type.  The drive field in the
   unit flags specified the drive type and thus, indirectly,
   the drive size.
*/

#define RQDF_RMV       001                              /* removable */
#define RQDF_RO        002                              /* read only */
#define RQDF_SDI       004                              /* SDI drive */
#define RQDF_DSSI      010                              /* DSSI drive */

#define RX50_DTYPE      0
#define RX50_SECT       10
#define RX50_SURF       1
#define RX50_CYL        80
#define RX50_TPG        5
#define RX50_GPC        16
#define RX50_XBN        0
#define RX50_DBN        0
#define RX50_LBN        800
#define RX50_RCTS       0
#define RX50_RCTC       0
#define RX50_RBN        0
#define RX50_MOD        7
#define RX50_MED        0x25658032
#define RX50_FLGS       RQDF_RMV

#define RX33_DTYPE      1
#define RX33_SECT       15
#define RX33_SURF       2
#define RX33_CYL        80
#define RX33_TPG        2
#define RX33_GPC        1
#define RX33_XBN        0
#define RX33_DBN        0
#define RX33_LBN        2400
#define RX33_RCTS       0
#define RX33_RCTC       0
#define RX33_RBN        0
#define RX33_MOD        10
#define RX33_MED        0x25658021
#define RX33_FLGS       RQDF_RMV

#define RD51_DTYPE      2
#define RD51_SECT       18
#define RD51_SURF       4
#define RD51_CYL        306
#define RD51_TPG        4
#define RD51_GPC        1
#define RD51_XBN        57
#define RD51_DBN        87
#define RD51_LBN        21600
#define RD51_RCTS       36
#define RD51_RCTC       4
#define RD51_RBN        144
#define RD51_MOD        6
#define RD51_MED        0x25644033
#define RD51_FLGS       0

#define RD31_DTYPE      3
#define RD31_SECT       17
#define RD31_SURF       4
#define RD31_CYL        615                             /* last unused */
#define RD31_TPG        RD31_SURF
#define RD31_GPC        1
#define RD31_XBN        54
#define RD31_DBN        14
#define RD31_LBN        41560
#define RD31_RCTS       3
#define RD31_RCTC       8
#define RD31_RBN        100
#define RD31_MOD        12
#define RD31_MED        0x2564401F
#define RD31_FLGS       0

#define RD52_DTYPE      4
#define RD52_SECT       17
#define RD52_SURF       8
#define RD52_CYL        512
#define RD52_TPG        RD52_SURF
#define RD52_GPC        1
#define RD52_XBN        54
#define RD52_DBN        82
#define RD52_LBN        60480
#define RD52_RCTS       4
#define RD52_RCTC       8
#define RD52_RBN        168
#define RD52_MOD        8
#define RD52_MED        0x25644034
#define RD52_FLGS       0

#define RD53_DTYPE      5
#define RD53_SECT       17
#define RD53_SURF       8
#define RD53_CYL        1024                            /* last unused */
#define RD53_TPG        RD53_SURF
#define RD53_GPC        1
#define RD53_XBN        54
#define RD53_DBN        82
#define RD53_LBN        138672
#define RD53_RCTS       5
#define RD53_RCTC       8
#define RD53_RBN        280
#define RD53_MOD        9
#define RD53_MED        0x25644035
#define RD53_FLGS       0

#define RD54_DTYPE      6
#define RD54_SECT       17
#define RD54_SURF       15
#define RD54_CYL        1225                            /* last unused */
#define RD54_TPG        RD54_SURF
#define RD54_GPC        1
#define RD54_XBN        54
#define RD54_DBN        201
#define RD54_LBN        311200
#define RD54_RCTS       7
#define RD54_RCTC       8
#define RD54_RBN        609
#define RD54_MOD        13
#define RD54_MED        0x25644036
#define RD54_FLGS       0

#define RA82_DTYPE      7                               /* SDI drive */
#define RA82_SECT       57                              /* +1 spare/track */
#define RA82_SURF       15
#define RA82_CYL        1435                            /* 0-1422 user */
#define RA82_TPG        RA82_SURF
#define RA82_GPC        1
#define RA82_XBN        3480                            /* cyl 1427-1430 */
#define RA82_DBN        3480                            /* cyl 1431-1434 */
#define RA82_LBN        1216665                         /* 57*15*1423 */
#define RA82_RCTS       3420                            /* cyl 1423-1426 */
#define RA82_RCTC       1
#define RA82_RBN        21345                           /* 1 *15*1423 */
#define RA82_MOD        11
#define RA82_MED        0x25641052
#define RA82_FLGS       RQDF_SDI

#define RRD40_DTYPE     8
#define RRD40_SECT      128
#define RRD40_SURF      1
#define RRD40_CYL       10400
#define RRD40_TPG       RRD40_SURF
#define RRD40_GPC       1
#define RRD40_XBN       0
#define RRD40_DBN       0
#define RRD40_LBN       1331200
#define RRD40_RCTS      0
#define RRD40_RCTC      0
#define RRD40_RBN       0
#define RRD40_MOD       26
#define RRD40_MED       0x25652228
#define RRD40_FLGS      (RQDF_RMV | RQDF_RO)

#define RA72_DTYPE      9                               /* SDI drive */
#define RA72_SECT       51                              /* +1 spare/trk */
#define RA72_SURF       20
#define RA72_CYL        1921                            /* 0-1914 user */
#define RA72_TPG        RA72_SURF
#define RA72_GPC        1
#define RA72_XBN        2080                            /* cyl 1917-1918? */
#define RA72_DBN        2080                            /* cyl 1920-1921? */
#define RA72_LBN        1953300                         /* 51*20*1915 */
#define RA72_RCTS       2040                            /* cyl 1915-1916? */
#define RA72_RCTC       1
#define RA72_RBN        38300                           /* 1 *20*1915 */
#define RA72_MOD        37
#define RA72_MED        0x25641048
#define RA72_FLGS       RQDF_SDI

#define RA90_DTYPE      10                              /* SDI drive */
#define RA90_SECT       69                              /* +1 spare/trk */
#define RA90_SURF       13
#define RA90_CYL        2656                            /* 0-2648 user */
#define RA90_TPG        RA90_SURF
#define RA90_GPC        1
#define RA90_XBN        1820                            /* cyl 2651-2652? */
#define RA90_DBN        1820                            /* cyl 2653-2654? */
#define RA90_LBN        2376153                         /* 69*13*2649 */
#define RA90_RCTS       1794                            /* cyl 2649-2650? */
#define RA90_RCTC       1
#define RA90_RBN        34437                           /* 1 *13*2649 */
#define RA90_MOD        19
#define RA90_MED        0x2564105A
#define RA90_FLGS       RQDF_SDI

#define RA92_DTYPE      11                              /* SDI drive */
#define RA92_SECT       73                              /* +1 spare/trk */
#define RA92_SURF       13
#define RA92_CYL        3101                            /* 0-3098 user */
#define RA92_TPG        RA92_SURF
#define RA92_GPC        1
#define RA92_XBN        174                             /* cyl 3100? */
#define RA92_DBN        788
#define RA92_LBN        2940951                         /* 73*13*3099 */
#define RA92_RCTS       949                             /* cyl 3099? */
#define RA92_RCTC       1
#define RA92_RBN        40287                           /* 1 *13*3099 */
#define RA92_MOD        29
#define RA92_MED        0x2564105C
#define RA92_FLGS       RQDF_SDI

#define RA8U_DTYPE      12                              /* user defined */
#define RA8U_SECT       57                              /* from RA82 */
#define RA8U_SURF       15
#define RA8U_CYL        1435                            /* from RA82 */
#define RA8U_TPG        RA8U_SURF
#define RA8U_GPC        1
#define RA8U_XBN        0
#define RA8U_DBN        0
#define RA8U_LBN        1216665                         /* from RA82 */
#define RA8U_RCTS       400
#define RA8U_RCTC       8
#define RA8U_RBN        21345
#define RA8U_MOD        11                              /* RA82 */
#define RA8U_MED        0x25641052                      /* RA82 */
#define RA8U_FLGS       RQDF_SDI
#define RA8U_MINC       10000                           /* min cap LBNs */
#define RA8U_MAXC       4194303                         /* max cap LBNs */
#define RA8U_EMAXC      2147483647                      /* ext max cap */

#define RA60_DTYPE      13                              /* SDI drive */
#define RA60_SECT       42                              /* +1 spare/track */
#define RA60_SURF       6
#define RA60_CYL        1600                            /* 0-1587 user */
#define RA60_TPG        RA60_SURF
#define RA60_GPC        1
#define RA60_XBN        1032                            /* cyl 1592-1595 */
#define RA60_DBN        1032                            /* cyl 1596-1599 */
#define RA60_LBN        400176                          /* 42*6*1588 */
#define RA60_RCTS       1008                            /* cyl 1588-1591 */
#define RA60_RCTC       1
#define RA60_RBN        9528                            /* 1 *6*1588 */
#define RA60_MOD        4
#define RA60_MED        0x22A4103C
#define RA60_FLGS       (RQDF_RMV | RQDF_SDI)

#define RA81_DTYPE      14                              /* SDI drive */
#define RA81_SECT       51                              /* +1 spare/track */
#define RA81_SURF       14
#define RA81_CYL        1258                            /* 0-1247 user */
#define RA81_TPG        RA81_SURF
#define RA81_GPC        1
#define RA81_XBN        2436                            /* cyl 1252-1254? */
#define RA81_DBN        2436                            /* cyl 1255-1256? */
#define RA81_LBN        891072                          /* 51*14*1248 */
#define RA81_RCTS       2856                            /* cyl 1248-1251? */
#define RA81_RCTC       1
#define RA81_RBN        17472                           /* 1 *14*1248 */
#define RA81_MOD        5
#define RA81_MED        0x25641051
#define RA81_FLGS       RQDF_SDI

#define RA71_DTYPE      15                              /* SDI drive */
#define RA71_SECT       51                              /* +1 spare/track */
#define RA71_SURF       14
#define RA71_CYL        1921                            /* 0-1914 user */
#define RA71_TPG        RA71_SURF
#define RA71_GPC        1
#define RA71_XBN        1456                            /* cyl 1917-1918? */
#define RA71_DBN        1456                            /* cyl 1919-1920? */
#define RA71_LBN        1367310                         /* 51*14*1915 */
#define RA71_RCTS       1428                            /* cyl 1915-1916? */
#define RA71_RCTC       1
#define RA71_RBN        26810                           /* 1 *14*1915 */
#define RA71_MOD        40
#define RA71_MED        0x25641047
#define RA71_FLGS       RQDF_SDI

#define RD32_DTYPE      16
#define RD32_SECT       17
#define RD32_SURF       6
#define RD32_CYL        820
#define RD32_TPG        RD32_SURF
#define RD32_GPC        1
#define RD32_XBN        54
#define RD32_DBN        48
#define RD32_LBN        83236
#define RD32_RCTS       4
#define RD32_RCTC       8
#define RD32_RBN        200
#define RD32_MOD        15
#define RD32_MED        0x25644020
#define RD32_FLGS       0

#define RC25_DTYPE      17                              /*  */
#define RC25_SECT       31                              /* 31 sectors x 2 surfaces x 821 cyl */
#define RC25_SURF       2
#define RC25_CYL        821                             /* (RC25 User Guide, EK-ORC25-UG-002) */
#define RC25_TPG        RC25_SURF
#define RC25_GPC        1
#define RC25_XBN        0                               /*  */
#define RC25_DBN        0                               /*  */
#define RC25_LBN        50902                           /* 31*2*821, per platter */
#define RC25_RCTS       0                               /*  */
#define RC25_RCTC       1
#define RC25_RBN        0                               /*  */
#define RC25_MOD        2
#define RC25_MED        0x20643019
#define RC25_FLGS       RQDF_RMV

#define RCF25_DTYPE     18                              /*  */
#define RCF25_SECT      31                              /* 31 sectors x 2 surfaces x 821 cyl */
#define RCF25_SURF      2
#define RCF25_CYL       821                             /* (RC25 User Guide, EK-ORC25-UG-002) */
#define RCF25_TPG       RCF25_SURF
#define RCF25_GPC       1
#define RCF25_XBN       0                               /*  */
#define RCF25_DBN       0                               /*  */
#define RCF25_LBN       50902                           /* 31*2*821, per platter */
#define RCF25_RCTS      0                               /*  */
#define RCF25_RCTC      1
#define RCF25_RBN       0                               /*  */
#define RCF25_MOD       3
#define RCF25_MED       0x20643319
#define RCF25_FLGS      0

#define RA80_DTYPE      19                              /* SDI drive */
#define RA80_SECT       31                              /* +1 spare/track */
#define RA80_SURF       14
#define RA80_CYL        546                             /*  */
#define RA80_TPG        RA80_SURF
#define RA80_GPC        1
#define RA80_XBN        0                               /*  */
#define RA80_DBN        0                               /*  */
#define RA80_LBN        237212                          /* 31*14*546 + 248, as a real RA80 reports */
#define RA80_RCTS       0                               /*  */
#define RA80_RCTC       1
#define RA80_RBN        0                               /*  */
#define RA80_MOD        1
#define RA80_MED        0x25641050
#define RA80_FLGS       RQDF_SDI

// [RLA]   Most of these RA70 parameters came from doing a DUSTAT on a real
// [RLA] RA70 drive.  The remainder are just educated guesses...
#define RA70_DTYPE      20              /* SDI drive */
#define RA70_SECT       33              /* +1 spare/track */
#define RA70_SURF       11              /* tracks/cylinder */
#define RA70_CYL        1507            /* 0-1506 user */
#define RA70_TPG        RA70_SURF
#define RA70_GPC        1
#define RA70_XBN        0               /* ??? */
#define RA70_DBN        0               /* ??? */
#define RA70_LBN        547041          /* 33*11*1507 */
#define RA70_RCTS       198             /* Size of the RCT */
#define RA70_RCTC       7               /* Number of RCT copies */
#define RA70_RBN        16577           /* 1*11*1507 */
#define RA70_MOD        18              /* ??? */
#define RA70_MED        0x25641046      /* RA70 MEDIA ID */
#define RA70_FLGS       RQDF_SDI

// [RLA] Likewise for the RA73 ...
#define RA73_DTYPE      21              /* SDI drive */
#define RA73_SECT       70              /* +1 spare/track */
#define RA73_SURF       21              /* tracks/cylinder */
#define RA73_CYL        2667            /* 0-2666 user */
#define RA73_TPG        RA73_SURF
#define RA73_GPC        1
#define RA73_XBN        0               /* ??? */
#define RA73_DBN        0               /* ??? */
#define RA73_LBN        3920490         /* 70*21*2667 */
#define RA73_RCTS       198             /* Size of the RCT ??????*/
#define RA73_RCTC       7               /* Number of RCT copies */
#define RA73_RBN        56007           /* 1*21*2667 */
#define RA73_MOD        47              /* ??? */
#define RA73_MED        0x25641049      /* RA73 MEDIA ID */
#define RA73_FLGS       RQDF_SDI

/* The RF drives don't have any useful error parameters. */
/* These entries are derived from basic geometry and size */
/* info in Ultrix 4.5 disktab entries. */

#define RF30_DTYPE      22                              /* DSSI drive */
#define RF30_SECT       37                              /* +1 spare/track */
#define RF30_SURF       6
#define RF30_CYL        1320                            /* 0-1914 user */
#define RF30_TPG        RF30_SURF
#define RF30_GPC        1
#define RF30_XBN        1456                            /* cyl 1917-1918? */
#define RF30_DBN        1456                            /* cyl 1919-1920? */
#define RF30_LBN        293040                          /* 37*6*1320 */
#define RF30_RCTS       1428                            /* cyl 1915-1916? */
#define RF30_RCTC       1
#define RF30_RBN        26810                           /* 1 *14*1915 */
#define RF30_MOD        21
#define RF30_MED        0x2264601E
#define RF30_FLGS       RQDF_DSSI

#define RF31_DTYPE      23                              /* DSSI drive */
#define RF31_SECT       50                              /* +1 spare/track */
#define RF31_SURF       8
#define RF31_CYL        1861                            /* 0-1860 user */
#define RF31_TPG        RF31_SURF
#define RF31_GPC        1
#define RF31_XBN        1456                            /* cyl 1917-1918? */
#define RF31_DBN        1456                            /* cyl 1919-1920? */
#define RF31_LBN        744400                          /* 50*8*1861 */
#define RF31_RCTS       1428                            /* cyl 1915-1916? */
#define RF31_RCTC       1
#define RF31_RBN        26810                           /* 1 *14*1915 */
#define RF31_MOD        27
#define RF31_MED        0x2264601F
#define RF31_FLGS       RQDF_DSSI

#define RF35_DTYPE      24                              /* DSSI drive */
#define RF35_SECT       57                              /* +1 spare/track */
#define RF35_SURF       14
#define RF35_CYL        1861                            /* 0-1860 user */
#define RF35_TPG        RF35_SURF
#define RF35_GPC        1
#define RF35_XBN        1456                            /* cyl 1917-1918? */
#define RF35_DBN        1456                            /* cyl 1919-1920? */
#define RF35_LBN        1664628                         /* 57*14*1861 */
#define RF35_RCTS       1428                            /* cyl 1915-1916? */
#define RF35_RCTC       1
#define RF35_RBN        26810                           /* 1 *14*1915 */
#define RF35_MOD        27
#define RF35_MED        0x2264601F
#define RF35_FLGS       RQDF_DSSI

#define RF71_DTYPE      25                              /* DSSI drive */
#define RF71_SECT       37                              /* +1 spare/track */
#define RF71_SURF       16
#define RF71_CYL        1320                            /* 0-1914 user */
#define RF71_TPG        RF71_SURF
#define RF71_GPC        1
#define RF71_XBN        1456                            /* cyl 1917-1918? */
#define RF71_DBN        1456                            /* cyl 1919-1920? */
#define RF71_LBN        781440                          /* 37*16*1320 */
#define RF71_RCTS       1428                            /* cyl 1915-1916? */
#define RF71_RCTC       1
#define RF71_RBN        26810                           /* 1 *14*1915 */
#define RF71_MOD        40
#define RF71_MED        0x22646047
#define RF71_FLGS       RQDF_DSSI

#define RF72_DTYPE      26                              /* DSSI drive */
#define RF72_SECT       50                              /* +1 spare/track */
#define RF72_SURF       21
#define RF72_CYL        1861                            /* 0-1860 user */
#define RF72_TPG        RF72_SURF
#define RF72_GPC        1
#define RF72_XBN        1456                            /* cyl 1917-1918? */
#define RF72_DBN        1456                            /* cyl 1919-1920? */
#define RF72_LBN        1954050                         /* 50*21*1861 */
#define RF72_RCTS       1428                            /* cyl 1915-1916? */
#define RF72_RCTC       1
#define RF72_RBN        26810                           /* 1 *14*1915 */
#define RF72_MOD        28
#define RF72_MED        0x22646048
#define RF72_FLGS       RQDF_DSSI

#define RF73_DTYPE      27                              /* DSSI drive */
#define RF73_SECT       71                              /* +1 spare/track */
#define RF73_SURF       21
#define RF73_CYL        2621                            /* 0-2620 user */
#define RF73_TPG        RF73_SURF
#define RF73_GPC        1
#define RF73_XBN        1456                            /* cyl 1917-1918? */
#define RF73_DBN        1456                            /* cyl 1919-1920? */
#define RF73_LBN        3907911                         /* 71*21*2621 */
#define RF73_RCTS       1428                            /* cyl 1915-1916? */
#define RF73_RCTC       1
#define RF73_RBN        26810                           /* 1 *14*1915 */
#define RF73_MOD        35
#define RF73_MED        0x22646049
#define RF73_FLGS       RQDF_DSSI

/* The ESE20 and the ESE5x information comes from the "ESE50 Solid State
 * Disk User Guide" (EK-ESE50-UG.B01), and the "ESE20 Solid State Disk"
 * brochure.
 *
 * The ESE5x models are named using their "media name" from the MSCP
 * reference document.
 */
#define ESE20_DTYPE     28
#define ESE20_SECT      4
#define ESE20_SURF      128
#define ESE20_CYL       480
#define ESE20_TPG       ESE20_SURF
#define ESE20_GPC       1
#define ESE20_XBN       0
#define ESE20_DBN       0
#define ESE20_LBN       245760
#define ESE20_RCTS      0
#define ESE20_RCTC      1
#define ESE20_RBN       0
#define ESE20_MOD       25
#define ESE20_MED       0x254B3294
#define ESE20_FLGS      RQDF_SDI

#define ESE52_DTYPE     29
#define ESE52_SECT      4
#define ESE52_SURF      128
#define ESE52_CYL       465
#define ESE52_TPG       ESE52_SURF
#define ESE52_GPC       1
#define ESE52_XBN       0
#define ESE52_DBN       0
#define ESE52_LBN       238080
#define ESE52_RCTS      0
#define ESE52_RCTC      1
#define ESE52_RBN       0
#define ESE52_MOD       31
#define ESE52_MED       0x254B32B4
#define ESE52_FLGS      RQDF_SDI

#define ESE56_DTYPE     30
#define ESE56_SECT      4
#define ESE56_SURF      128
#define ESE56_CYL       2337
#define ESE56_TPG       ESE56_SURF
#define ESE56_GPC       1
#define ESE56_XBN       0
#define ESE56_DBN       0
#define ESE56_LBN       1196544
#define ESE56_RCTS      0
#define ESE56_RCTC      1
#define ESE56_RBN       0
#define ESE56_MOD       48
#define ESE56_MED       0x254B32B8
#define ESE56_FLGS      RQDF_SDI

#define ESE58_DTYPE     31
#define ESE58_SECT      4
#define ESE58_SURF      128
#define ESE58_CYL       3741
#define ESE58_TPG       ESE58_SURF
#define ESE58_GPC       1
#define ESE58_XBN       0
#define ESE58_DBN       0
#define ESE58_LBN       1915392
#define ESE58_RCTS      0
#define ESE58_RCTC      1
#define ESE58_RBN       0
#define ESE58_MOD       49
#define ESE58_MED       0x254B32BA
#define ESE58_FLGS      RQDF_SDI

/* The RD33 information comes from the Ultrix-32 v4.5 disktab file and
 * from Phil Budne's "dec.disks" file.
 */
#define RD33_DTYPE      32
#define RD33_SECT       17
#define RD33_SURF       7
#define RD33_CYL        1170
#define RD33_TPG        RD33_SURF
#define RD33_GPC        1
#define RD33_XBN        54
#define RD33_DBN        65
#define RD33_LBN        138635
#define RD33_RCTS       5
#define RD33_RCTC       8
#define RD33_RBN        317
#define RD33_MOD        24
#define RD33_MED        0x25644021
#define RD33_FLGS       0

/* The RX18 information comes from the VT-180 Series Technical Manual
 * (EK-VT18X-TM-001) and from the MSCP specification document as well as
 * references in the RSX-11/M+ documentation to the RX18 existing as a
 * device attachable to the RUX50.
 */
#define RX18_DTYPE      33
#define RX18_SECT       9
#define RX18_SURF       1
#define RX18_CYL        40
#define RX18_TPG        RD33_SURF
#define RX18_GPC        1
#define RX18_XBN        0
#define RX18_DBN        0
#define RX18_LBN        360
#define RX18_RCTS       0
#define RX18_RCTC       0
#define RX18_RBN        0
#define RX18_MOD        17
#define RX18_MED        0x25658012
#define RX18_FLGS       RQDF_RMV

/* Controller parameters */

#define DEFAULT_CTYPE   0

// AFAIK the UNIBUS KLESI and QBUS KLESI used the same controller type ...
#define KLESI_CTYPE     1               // RC25 controller (UNIBUS and QBUS both)
#define KLESI_UQPM      3
#define KLESI_MODEL     3
#define KLESI_MAX_UNITS 4               /* master + slave RC25 drive (realism mode) */
#define KLESI_CTMO      15              /* RC25 controller timeout, s (realism mode) */
#define SDI_MAX_UNITS   4               /* UDA50/UDA50A/KDA50: SDI drive ports (realism mode) */

#define RUX50_CTYPE     2               // UNIBUS RX50-only controller
#define RUX50_UQPM      10		// this should be 10 according to the MSCP spec
#define RUX50_MODEL     10

#define UDA50A_CTYPE    3               // UNIBUS SDI (RAxx) controller
#define UDA50A_UQPM     6               // The new model - SIMH default model
#define UDA50A_MODEL    6

#define RQDX1_CTYPE     4               // QBUS RX50/RDxx controller,
#define RQDX1_UQPM      7               // first version; RQDX2 has the same id
#define RQDX1_MODEL     7

#define RQDX3_CTYPE     5               // QBUS RX50/RDxx controller
#define RQDX3_UQPM      19
#define RQDX3_MODEL     19

#define KDA50_CTYPE     6               // QBUS SDI (RAxx) controller
#define KDA50_UQPM      13              // KDA50-Q
#define KDA50_MODEL     13

#define KRQ50_CTYPE     7               // QBUS RRD40/50 CDROM controller
#define KRQ50_UQPM      16
#define KRQ50_MODEL     16

#define KRU50_CTYPE     8               // UNIBUS RRD40/50 CDROM controller
#define KRU50_UQPM      26              // unassigned in appendix C
#define KRU50_MODEL     26

#define RQDX4_CTYPE     9               // QBUS RXxx/RDxx controller
#define RQDX4_UQPM      20              // CSS, Reading Special
#define RQDX4_MODEL     20

#define UDA50_CTYPE     10              // Old UNIBUS SDI (RAxx) controller
#define UDA50_UQPM      2
#define UDA50_MODEL     2

#define KDB50_CTYPE     11              // VAXBI SDI (RAxx) controller (VAX 8200 only,
#define KDB50_UQPM      18              //   device KDB; MSCP$K_CM_KDB50 = 18)
#define KDB50_MODEL     18

#define KDM70_CTYPE     12              // XMI SDI controller (VAX 6000 only, devices
#define KDM70_UQPM      27              //   KDM-KDMD; MSCP$K_CM_KDM70 = 27 in VMS V5.5's
#define KDM70_MODEL     27              //   STARLET definitions)
#define KDM70_MAX_UNITS 8               /* eight SDI/STI ports (EK-KDM70-UG 1.1) */

struct drvtyp {
    uint16      sect;                                   /* sectors */
    int32       surf;                                   /* surfaces */
    int32       cyl;                                    /* cylinders */
    uint16      tpg;                                    /* trk/grp */
    uint16      gpc;                                    /* grp/cyl */
    int32       xbn;                                    /* XBN size */
    int32       dbn;                                    /* DBN size */
    uint32      lbn;                                    /* LBN size */
    uint16      rcts;                                   /* RCT size */
    int32       rctc;                                   /* RCT copies */
    int32       rbn;                                    /* RBNs */
    uint16      mod;                                    /* MSCP model */
    int32       MediaId;                                /* MSCP media */
    int32       flgs;                                   /* flags */
    const char  *name;                                  /* name */
    };

#define RQ_DRV(d) \
  { d##_SECT, d##_SURF, d##_CYL,  d##_TPG, \
    d##_GPC,  d##_XBN,  d##_DBN,  d##_LBN, \
    d##_RCTS, d##_RCTC, d##_RBN,  d##_MOD, \
    d##_MED, d##_FLGS, #d }
#define RQ_SIZE(d)      d##_LBN

static struct drvtyp drv_tab[] = {
    RQ_DRV (RX50),
    RQ_DRV (RX33),
    RQ_DRV (RD51),
    RQ_DRV (RD31),
    RQ_DRV (RD52),
    RQ_DRV (RD53),
    RQ_DRV (RD54),
    RQ_DRV (RA82),
    RQ_DRV (RRD40),
    RQ_DRV (RA72),
    RQ_DRV (RA90),
    RQ_DRV (RA92),
    RQ_DRV (RA8U),
    RQ_DRV (RA60),
    RQ_DRV (RA81),
    RQ_DRV (RA71),
    RQ_DRV (RD32),
    RQ_DRV (RC25),
    RQ_DRV (RCF25),
    RQ_DRV (RA80),
    RQ_DRV (RA70),
    RQ_DRV (RA73),
    RQ_DRV (RF30),
    RQ_DRV (RF31),
    RQ_DRV (RF35),
    RQ_DRV (RF71),
    RQ_DRV (RF72),
    RQ_DRV (RF73),
    RQ_DRV (ESE20),
    RQ_DRV (ESE52),
    RQ_DRV (ESE56),
    RQ_DRV (ESE58),
    RQ_DRV (RD33),
    RQ_DRV (RX18),
    { 0 }
    };

#undef RQ_DRV
#define RQ_DRV(d) #d

static const char *drv_types[] = {
    RQ_DRV (RX50),
    RQ_DRV (RX33),
    RQ_DRV (RD51),
    RQ_DRV (RD31),
    RQ_DRV (RD52),
    RQ_DRV (RD53),
    RQ_DRV (RD54),
    RQ_DRV (RA82),
    RQ_DRV (RRD40),
    RQ_DRV (RA72),
    RQ_DRV (RA90),
    RQ_DRV (RA92),
    RQ_DRV (RA8U),
    RQ_DRV (RA60),
    RQ_DRV (RA81),
    RQ_DRV (RA71),
    RQ_DRV (RD32),
    RQ_DRV (RC25),
    RQ_DRV (RCF25),
    RQ_DRV (RA80),
    RQ_DRV (RA70),
    RQ_DRV (RA73),
    RQ_DRV (RF30),
    RQ_DRV (RF31),
    RQ_DRV (RF35),
    RQ_DRV (RF71),
    RQ_DRV (RF72),
    RQ_DRV (RF73),
    RQ_DRV (ESE20),
    RQ_DRV (ESE52),
    RQ_DRV (ESE56),
    RQ_DRV (ESE58),
    RQ_DRV (RD33),
    RQ_DRV (RX18),
    NULL
    };

struct ctlrtyp {
    uint32      uqpm;                                   /* port model */
    uint16      model;                                  /* controller model */
    const char  *name;                                  /* name */
    };

#define RQ_CTLR(d) \
    { d##_UQPM, d##_MODEL, #d }

static struct ctlrtyp ctlr_tab[] = {
    { 0, 0, "DEFAULT" },
    RQ_CTLR (KLESI),
    RQ_CTLR (RUX50),
    RQ_CTLR (UDA50A),
    RQ_CTLR (RQDX1),
    RQ_CTLR (RQDX3),
    RQ_CTLR (KDA50),
    RQ_CTLR (KRQ50),
    RQ_CTLR (KRU50),
    RQ_CTLR (RQDX4),
    RQ_CTLR (UDA50),
    RQ_CTLR (KDB50),
    RQ_CTLR (KDM70),
    { 0 }
    };

int32 rq_itime = 450;                                   /* init time, except */
int32 rq_itime4 = 10;                                   /* stage 4 */
int32 rq_qtime = RQ_QTIME;                              /* queue time */
int32 rq_xtime = RQ_XTIME;                              /* transfer time */

/* Realism mode (SET REALISM ENABLED) for the drives with a RUN/STOP
   button: every RA drive (RA60, RA70, RA71, RA72, RA73, RA80, RA81, RA82,
   RA90, RA92) and the RC25

   The RA60 is the only removable-pack drive of the RA series; the other RA
   drives are fixed (Winchester) disks, but each of them has a RUN/STOP
   switch on its front panel too (RA80/RA81 User Guides, RA90/RA92 User
   Guide, RA7x/SA7x Pocket Reference Guide: "Run/Stop switch in/out").  In
   SIMH the ATTACHed file is the pack (RA60) or the head disk assembly (the
   fixed RA drives).  The RC25 is one drive with two platters on one
   spindle: a removable cartridge (MSCP unit RC25, even unit number) and a
   fixed platter (unit RCF25, the next odd unit number).  Both platters are
   reached by one head actuator.  The fixed platter only turns with a
   cartridge loaded (RC25 User Guide, EK-ORC25-UG-002).  In SIMH an RCF25
   belongs to the RC25 in the unit just before it (units 0/1, 2/3, ...); an
   RCF25 without such a partner is a fixed disk of its own, as before.

   The RUN/STOP (RA) or Run (RC25) button is SET RQn ONLINE / SET RQn
   OFFLINE: OFFLINE spins the drive down (the pack, disk or cartridge stays
   attached), ONLINE spins it up.  On an RC25 drive both units act on the
   one spindle.  A spindle (SND_SPINDLE, common support in sim_sound) times
   this with the registers SPINUP/SPINDOWN (RA60), SPINUPRAnn/SPINDOWNRAnn
   (the fixed RA drives, e.g. SPINUPRA81) or SPINUPRC25/SPINDOWNRC25
   (RC25); at the sim> prompt the commands wait unless SET -N.
   While the spindle is not up to speed, the units on it report "offline,
   no volume" (the MSCP status for a drive stopped by its RUN/STOP switch):
   GET UNIT STATUS and ONLINE fail, transfers end with that status, and a
   unit that was online loses its online state (the host must bring it
   online again, e.g. VMS mount verification).  When the spindle is up to
   speed, the controller sends an "available" attention message for each
   attached unit on it, as after an ATTACH.

   - Realism mode: ATTACH only loads the pack, disk or cartridge; the drive
     waits for SET RQn ONLINE (the RUN/STOP switch is out).  An RC25 drive
     cannot start without a cartridge:
     ONLINE needs the RC25 unit attached, and DETACH of the cartridge stops
     the fixed platter too.  AVAILABLE with the spin-down modifier (VMS
     DISMOUNT/UNLOAD) spins the drive down instead of detaching the pack
     (an RA drive then needs SET RQn ONLINE again, as the real drive needs
     its RUN/STOP button released and pressed);
     on an RC25 drive both platters stop and the other unit goes offline
     too.  The configuration must be realistic: RC25 drives only as pairs
     (even/odd units and unit numbers) on a KLESI controller, which only
     connects RC25 drives (at most two: 4 units); RA drives only on a
     UDA50, UDA50A (Unibus) or KDA50 (Qbus), at most 4 drives; see
     "configuration rules" below.  A KLESI also reports the RC25's controller timeout
     (15 s) and aborts only queued commands.
     Transfers take realistic times: seek t(d) = a + b * d^e (d cylinders)
     through the track-to-track, average (at a third of the stroke) and
     maximum seek times, plus rotational latency (0 .. one revolution) and
     one sector slot per block (the sectors of a track plus the spare
     sector), plus the time to go on to the next track (RA: a
     track-to-track seek per cylinder crossed; RC25: per track crossed,
     from the spiral read time).  Seeks play <prefix>-s.wav, -m.wav or
     -l.wav from the drive's sound directory (ra60, ra70, ..., ra92, rc25;
     if missing, seek-s/m/l.wav from default_disk) for short, medium and
     long seeks (registers SEEKRA60S/M, SEEKRA70S/M, ..., SEEKRC25S/M, in
     cylinders).  Optional spindle sounds <prefix>_spinup.wav,
     _running.wav and _spindown.wav play if found.
   - Normal mode: ATTACH spins up at once and ONLINE/OFFLINE take effect at
     once; the timing is unchanged (QTIME/XTIME).  An RCF25 whose RC25 has
     no cartridge works as before (it is ready when attached).

   The RD/RX/RF and other drives are unchanged in both modes.

   Published figures (rpm; seek track-to-track / average / maximum; start
   = until the drive is ready, stop = until the disks are at rest):
   - RA60 (DEC RA60/RA80/RA81 brochure, Aug 1982): 3600 rpm, seek 7 ms
     track-to-track, 42 ms average, 70 ms maximum, start 35 s, stop 35 s.
   - RA80 (RA80 User Guide EK-0RA80-UG-001; brochure): 3600 rpm, seek
     6 / 25 / 50 ms; start 40 s (User Guide "Single Start/Stop Time":
     40 s maximum, 15 s typical; the brochure says 50 s), stop 20 s
     (brochure; the User Guide gives none).
   - RA81 (RA81 User Guide EK-0RA81-UG-001; brochure): 3600 rpm, seek
     7 / 28 / 50 ms (User Guide maxima; brochure 6 / 28 / 52 ms), head
     switch 4 ms typical; start 20 s, stop 20 s (User Guide "Disk
     rotation start/stop times", maxima; the brochure says start 50 s).
     The drive manuals win over the brochure (Ulli, 2026-11-10).
   - RA82 (Computer History Wiki): 3600 rpm, seek 6 / 24 / 38 ms, start
     50 s, stop 20 s.
   - RA90 (RA90/RA92 User Guide EK-ORA90-UG-002): 3600 rpm, seek 5.5 /
     18.5 / 31.5 ms, start 40 s; no stop time is published (only "inhibit
     between stop and restart 40 s"): 30 s, provisional.
   - RA92 (same guide): 3405 rpm, seek 3.0 / 16.0 / 29.0 ms, start 40 s,
     stop 30 s (provisional, as the RA90).
   - RA70 (RA7x/SA7x Pocket Reference Guide EK-RSA7X-PG-002: 4000 rpm;
     Computer History Wiki: average seek 19.5 ms, start 59 s, stop 15 s):
     track-to-track 4 ms and maximum 35 ms are provisional.
   - RA71, RA72, RA73 (Pocket Reference Guide: 3600 rpm, the spindle at
     speed within 15 s): no seek or start/stop figures are published; the
     RF72 (DSSI drive of the same family, Computer History Wiki: average
     seek 13.3 ms, start < 60 s, stop < 15 s) gives the provisional values
     3 / 13.3 / 26 ms, start 60 s, stop 15 s.
   - RC25 (RC25 Disk Subsystem User Guide, EK-ORC25-UG-002, Sep 1983):
     2850 rpm, seek 10 ms one track, 35 ms average, 55 ms maximum, spiral
     read 31 ms per track, start 60 s (including purge and self-test), stop
     30 s; 31 sectors, 2 surfaces, 821 cylinders per platter (50,902
     blocks; geometry from the Computer History Wiki and the table above).
   Seek sound limits: about 6 % and 37 % of the cylinders, as for the RA60.

   The per-unit realism state (spindle, current cylinder) is allocated when
   first needed, since a controller can have up to RQ_MAXDR units. */

#define RQ_SEEK_GAIN    0.3
#define RQ_SPIN_GAIN    1.0

int32 rq_spinup_ms = 35000;                             /* realism: RA60 spin-up time (ms) */
int32 rq_spindown_ms = 35000;                           /* realism: RA60 spin-down time (ms) */
int32 rq_seek60s = 100;                                 /* RA60 short seek up to n cylinders */
int32 rq_seek60m = 600;                                 /* RA60 medium seek up to n cylinders */
int32 rq_spinup25_ms = 60000;                           /* realism: RC25 spin-up time (ms) */
int32 rq_spindown25_ms = 30000;                         /* realism: RC25 spin-down time (ms) */
int32 rq_seek25s = 50;                                  /* RC25 short seek up to n cylinders */
int32 rq_seek25m = 300;                                 /* RC25 medium seek up to n cylinders */

/* The fixed RA drives: spin-up and spin-down time (ms), short and medium
   seek sound limit (cylinders); registers SPINUPRAnn, SPINDOWNRAnn,
   SEEKRAnnS, SEEKRAnnM */

int32 rq_spinup70_ms = 59000, rq_spindown70_ms = 15000, rq_seek70s =  90, rq_seek70m =  550;
int32 rq_spinup71_ms = 60000, rq_spindown71_ms = 15000, rq_seek71s = 120, rq_seek71m =  700;
int32 rq_spinup72_ms = 60000, rq_spindown72_ms = 15000, rq_seek72s = 120, rq_seek72m =  700;
int32 rq_spinup73_ms = 60000, rq_spindown73_ms = 15000, rq_seek73s = 160, rq_seek73m =  980;
int32 rq_spinup80_ms = 40000, rq_spindown80_ms = 20000, rq_seek80s =  35, rq_seek80m =  200;
int32 rq_spinup81_ms = 20000, rq_spindown81_ms = 20000, rq_seek81s =  75, rq_seek81m =  460;
int32 rq_spinup82_ms = 50000, rq_spindown82_ms = 20000, rq_seek82s =  90, rq_seek82m =  530;
int32 rq_spinup90_ms = 40000, rq_spindown90_ms = 30000, rq_seek90s = 160, rq_seek90m =  980;
int32 rq_spinup92_ms = 40000, rq_spindown92_ms = 30000, rq_seek92s = 190, rq_seek92m = 1150;

/* Drive types with realistic timing */

typedef struct {
    uint32      dtype;                                  /* drive type (RCF25: shares the RC25 entry) */
    const char  *name;                                  /* for messages */
    const char  *snd;                                   /* sound directory and prefix */
    double      rpm;                                    /* rotation speed */
    double      t2t_ms;                                 /* track-to-track seek */
    double      avg_ms;                                 /* average seek */
    double      max_ms;                                 /* maximum seek */
    double      next_trk_ms;                            /* to the next track (0: t2t per cylinder) */
    uint32      sect;                                   /* sectors per track */
    uint32      slots;                                  /* sector slots per revolution */
    uint32      surf;                                   /* surfaces (tracks per cylinder) */
    uint32      cyl;                                    /* cylinders */
    int32       *spinup_ms;                             /* spin-up time register */
    int32       *spindown_ms;                           /* spin-down time register */
    int32       *seek_s;                                /* short seek limit register */
    int32       *seek_m;                                /* medium seek limit register */
    SND_SAMPLE  *smp[3];                                /* seek sounds */
    t_bool      fitted;                                 /* seek curve fitted? */
    double      ea, ca, cb;                             /* t(d) = ca + cb * d^ea (ms) */
    } RQ_RLZ_TYPE;

/* A fixed RA drive: geometry from its defines, one spare sector slot per
   track, a track-to-track seek per cylinder crossed */

#define RQ_RLZ_RA(n,rpm,t2t,avg,max) \
    { RA##n##_DTYPE, "RA" #n, "ra" #n, rpm, t2t, avg, max, 0.0, \
      RA##n##_SECT, RA##n##_SECT + 1, RA##n##_SURF, RA##n##_CYL, \
      &rq_spinup##n##_ms, &rq_spindown##n##_ms, &rq_seek##n##s, &rq_seek##n##m }

static RQ_RLZ_TYPE rq_rlz_types[] = {
    { RA60_DTYPE, "RA60", "ra60", 3600.0, 7.0,  42.0, 70.0, 0.0,
      42, 43, 6, 1600,                                  /* 42 + 1 spare slot per track */
      &rq_spinup_ms, &rq_spindown_ms, &rq_seek60s, &rq_seek60m },
    { RC25_DTYPE, "RC25", "rc25", 2850.0, 10.0, 35.0, 55.0, 31.0 - 60000.0 / 2850.0,
      31, 31, 2, 821,                                   /* next track: spiral 31 ms - 1 rev */
      &rq_spinup25_ms, &rq_spindown25_ms, &rq_seek25s, &rq_seek25m },
    RQ_RLZ_RA (70, 4000.0, 4.0, 19.5, 35.0),            /* t2t, max provisional */
    RQ_RLZ_RA (71, 3600.0, 3.0, 13.3, 26.0),            /* seeks provisional (RF72) */
    RQ_RLZ_RA (72, 3600.0, 3.0, 13.3, 26.0),            /* seeks provisional (RF72) */
    RQ_RLZ_RA (73, 3600.0, 3.0, 13.3, 26.0),            /* seeks provisional (RF72) */
    RQ_RLZ_RA (80, 3600.0, 6.0, 25.0, 50.0),
    RQ_RLZ_RA (81, 3600.0, 7.0, 28.0, 50.0),
    RQ_RLZ_RA (82, 3600.0, 6.0, 24.0, 38.0),
    RQ_RLZ_RA (90, 3600.0, 5.5, 18.5, 31.5),
    RQ_RLZ_RA (92, 3405.0, 3.0, 16.0, 29.0),
    };

typedef struct {
    SND_SPINDLE         sp;                             /* the drive's spindle (owner unit) */
    RQ_RLZ_TYPE         *sp_type;                       /* type the spindle is set up for */
    int32               cyl;                            /* current cylinder (actuator) */
    SND_FLOPPY          flp;                            /* RX50: this diskette slot's mechanics */
    } RQ_RLZ;

/* RX50 (realism mode): drive mechanics from sim_flp_rx50; the times
   are registers of the RQ device (all controllers), defaults from the
   type.  Two RX50 units with consecutive unit numbers (DUAn, DUAn+1,
   pairing from the lowest number up) are the two slots of one drive:
   one spindle motor and one head carriage. */

static SND_FLP_REGS rq_flp_regs;
static t_bool rq_flp_regs_inited = FALSE;

static RQ_RLZ *rq_rlz[RQ_NUMCT][RQ_MAXDR + 2];          /* per-unit realism state */
static uint32 rq_rand_state = 1;                        /* rotational latency */

typedef struct {
    uint32              cnum;                           /* ctrl number */
    uint32              sa;                             /* status, addr */
    uint32              saw;                            /* written data */
    uint32              s1dat;                          /* S1 data */
    uint32              comm;                           /* comm region */
    uint32              csta;                           /* ctrl state */
    uint16              perr;                           /* last error */
    uint16              cflgs;                          /* ctrl flags */
    uint32              irq;                            /* intr request */
    uint32              prgi;                           /* purge int */
    uint32              pip;                            /* poll in progress */
    uint16              freq;                           /* free list */
    uint16              rspq;                           /* resp list */
    uint32              pbsy;                           /* #busy pkts */
    uint32              credits;                        /* credits */
    uint32              hat;                            /* host timer */
    uint32              htmo;                           /* host timeout */
    uint32              ctype;                          /* controller type */
    struct uq_ring      cq;                             /* cmd ring */
    struct uq_ring      rq;                             /* rsp ring */
    struct rqpkt        pak[RQ_NPKTS];                  /* packet queue */
    uint16              max_plug;                       /* highest unit plug number */
    } MSC;

/* debugging bitmaps */
#define DBG_TRC  0x0001                                 /* trace routine calls */
#define DBG_INI  0x0002                                 /* display setup/init sequence info */
#define DBG_REG  0x0004                                 /* trace read/write registers */
#define DBG_REQ  0x0008                                 /* display transfer requests */
#define DBG_DSK  0x0010                                 /* display sim_disk activities */
#define DBG_DAT  0x0020                                 /* display transfer data */

DEBTAB rq_debug[] = {
  {"TRACE",  DBG_TRC, "trace routine calls"},
  {"INIT",   DBG_INI, "display setup/init sequence info"},
  {"REG",    DBG_REG, "trace read/write registers"},
  {"REQ",    DBG_REQ, "display transfer requests"},
  {"DISK",   DBG_DSK, "display sim_disk activities"},
  {"DATA",   DBG_DAT, "display transfer data"},
  {0}
};

static const char *rq_cmdname[] = {
    "",                                                 /*  0 */
    "ABO",                                              /*  1 b: abort */
    "GCS",                                              /*  2 b: get command status */
    "GUS",                                              /*  3 b: get unit status */
    "SCC",                                              /*  4 b: set controller char */
    "","","",                                           /*  5-7 */
    "AVL",                                              /*  8 b: available */
    "ONL",                                              /*  9 b: online */
    "SUC",                                              /* 10 b: set unit char */
    "DAP",                                              /* 11 b: det acc paths - nop */
    "","","","",                                        /* 12-15 */
    "ACC",                                              /* 16 b: access */
    "CCD",                                              /* 17 d: compare - nop */
    "ERS",                                              /* 18 b: erase */
    "FLU",                                              /* 19 d: flush - nop */
    "","",                                              /* 20-21 */
    "ERG",                                              /* 22 t: erase gap */
    "","","","","","","","","",                         /* 23-31 */
    "CMP",                                              /* 32 b: compare */
    "RD",                                               /* 33 b: read */
    "WR",                                               /* 34 b: write */
    "",                                                 /* 35 */
    "WTM",                                              /* 36 t: write tape mark */
    "POS",                                              /* 37 t: reposition */
    "","","","","","","","","",                         /* 38-46 */
    "FMT",                                              /* 47 d: format */
    "","","","","","","","","","","","","","","","",    /* 48-63 */
    "AVA",                                              /* 64 b: unit now avail */
    };

t_stat rq_rd (int32 *data, int32 PA, int32 access);
t_stat rq_wr (int32 data, int32 PA, int32 access);
t_stat rq_svc (UNIT *uptr);
t_stat rq_tmrsvc (UNIT *uptr);
t_stat rq_quesvc (UNIT *uptr);
t_stat rq_reset (DEVICE *dptr);
t_stat rq_attach (UNIT *uptr, CONST char *cptr);
t_stat rq_detach (UNIT *uptr);
t_stat rq_boot (int32 unitno, DEVICE *dptr);
t_stat rq_set_wlk (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
t_stat rq_set_type (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
t_stat rq_set_ctype (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
t_stat rq_show_addr (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
t_stat rq_show_vec (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
#if defined (RQ_KDB)
t_stat kdb_set_node (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
t_stat kdb_show_node (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
t_stat kdb_show_node_nl (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
#endif
#if defined (RQ_KDM)
t_stat kdm_set_node (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
void kdm_help_intro (FILE *st);
extern DIB kdm_dib[RQ_KDM_NUM];
#endif
t_stat rq_set_plug (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_bool rq_ctype_auto[RQ_NUMCT + 1];              /* type chosen by rq_reset */
                                                        /* (not set by hand) */
t_stat rq_show_plug (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
t_stat rq_set_drives (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
t_stat rq_show_type (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
t_stat rq_show_ctype (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
t_stat rq_show_wlk (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
t_stat rq_show_ctrl (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
t_stat rq_show_unitq (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
t_stat rq_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
static void rq_nat_mod_build (void);
static void rq_help_nat (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
const char *rq_description (DEVICE *dptr);
t_stat rq_set_online (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static const char *rq_boot_check (UNIT *uptr, char *buf, size_t size);
t_stat rq_show_spindle (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static RQ_RLZ_TYPE *rq_rlz_type (UNIT *uptr);
static UNIT *rq_spindle_owner (UNIT *uptr);
static t_bool rq_ready (UNIT *uptr);
static void rq_spin_down (UNIT *uptr);
static t_bool rq_avl_spins_down (UNIT *uptr);
static t_bool rq_rlz_attach (UNIT *uptr);
static void rq_rlz_detach (UNIT *uptr);
struct rq_usnap;                                        /* (rq_snap_take) */
static t_stat rq_rlz_rules (DEVICE *dptr, const char *prefix);
static int32 rq_eff_ctype (MSC *cp);
static t_bool rq_is_sdi_ctype (int32 ct);
static int32 rq_sdi_ports (int32 ct);
static t_stat rq_rlz_enable_check (t_bool apply);
static t_stat rq_rlz_set_type (UNIT *uptr, struct rq_usnap *s);
static t_stat rq_rlz_set_ctype (UNIT *uptr, int32 newtype);
static t_stat rq_rlz_set_plug (UNIT *uptr, uint32 plug);
static struct rq_usnap *rq_snap_take (DEVICE *dptr);
static uint32 rq_dflt_dtype[RQ_NUMCT][RQ_NUMDR];        /* initial drive types (realism rules) */
static double rq_rlz_xfer_us (UNIT *uptr, uint32 lbn, uint32 bc);
static SND_FLOPPY *rq_flp_setup (UNIT *uptr);
static t_bool rq_rx50_pair (UNIT *uptr, UNIT **mate);
static t_bool rq_unit_enabled (UNIT *uptr);
static double rq_flp_xfer_us (UNIT *uptr, uint32 lbn, uint32 bc);

t_bool rq_step4 (MSC *cp);
void rq_ip_read (int32 cidx);
void rq_sa_write (int32 cidx, int32 data);
t_bool rq_mscp (MSC *cp, uint16 pkt, t_bool q);
t_bool rq_tmscp_none (MSC *cp, uint16 pkt);
#if defined (RQ_KDM)
static t_bool kdm_tmscp (MSC *cp, uint16 pkt);
extern DEVICE kdmt_dev[];                               /* pdp11_tq.c */
#define kdm_tape_dev(k) (&kdmt_dev[k])
extern t_bool tq_kdm_enabled (int32 k);                 /* pdp11_tq.c */
extern void tq_kdm_port_reset (int32 k);
extern t_bool tq_kdm_cmd (int32 k, const uint16 *d);
extern int32 tq_kdm_ports (int32 k, const char **why);
#endif
t_bool rq_abo (MSC *cp, uint16 pkt, t_bool q);
t_bool rq_avl (MSC *cp, uint16 pkt, t_bool q);
t_bool rq_fmt (MSC *cp, uint16 pkt, t_bool q);
t_bool rq_gcs (MSC *cp, uint16 pkt, t_bool q);
t_bool rq_gus (MSC *cp, uint16 pkt, t_bool q);
t_bool rq_onl (MSC *cp, uint16 pkt, t_bool q);
t_bool rq_rw (MSC *cp, uint16 pkt, t_bool q);
t_bool rq_scc (MSC *cp, uint16 pkt, t_bool q);
t_bool rq_suc (MSC *cp, uint16 pkt, t_bool q);
t_bool rq_plf (MSC *cp, uint16 err);
t_bool rq_dte (MSC *cp, UNIT *uptr, uint16 err);
t_bool rq_hbe (MSC *cp, UNIT *uptr);
t_bool rq_una (MSC *cp, uint16 un);
t_bool rq_deqf (MSC *cp, uint16 *pkt);
uint16 rq_deqh (MSC *cp, uint16 *lh);
void rq_enqh (MSC *cp, uint16 *lh, uint16 pkt);
void rq_enqt (MSC *cp, uint16 *lh, uint16 pkt);
t_bool rq_getpkt (MSC *cp, uint16 *pkt);
t_bool rq_putpkt (MSC *cp, uint16 pkt, t_bool qt);
t_bool rq_getdesc (MSC *cp, struct uq_ring *ring, uint32 *desc);
t_bool rq_putdesc (MSC *cp, struct uq_ring *ring, uint32 desc);
uint16 rq_rw_valid (MSC *cp, uint16 pkt, UNIT *uptr, uint16 cmd);
t_bool rq_rw_end (MSC *cp, UNIT *uptr, uint16 flg, uint16 sts);
t_bool rq_map_ba (MSC *cp, uint32 ba, uint32 ma, uint32 *pba);
int32 rq_readb (MSC *cp, uint32 ba, int32 bc, uint32 ma, uint8 *buf);
int32 rq_readw (MSC *cp, uint32 ba, int32 bc, uint32 ma, uint16 *buf);
int32 rq_writew (MSC *cp, uint32 ba, int32 bc, uint32 ma, uint16 *buf);

static DEVICE *rq_devmap[RQ_NUMCT];                     /* (defined below) */

/* Host memory access of a controller: through the Unibus/Qbus map, or
   for the KDB50 and the KDM70s ("native" controllers: VAXBI and XMI
   nodes) straight to physical memory.  Like the Map_ routines they return
   the number of bytes NOT transferred. */

#if defined (RQ_KDB)
#define RQ_IS_KDB(cp)   ((cp)->cnum == RQ_KDB_CIDX)
#if defined (RQ_KDM)
#define RQ_IS_KDM(cp)   ((cp)->cnum >= RQ_KDM_CIDX)
#else
#define RQ_IS_KDM(cp)   FALSE
#endif
#define RQ_IS_NAT(cp)   (RQ_IS_KDB (cp) || RQ_IS_KDM (cp))
int32 kdb_readb (DEVICE *dptr, uint32 pa, int32 bc, uint8 *buf);
int32 kdb_readw (DEVICE *dptr, uint32 pa, int32 bc, uint16 *buf);
int32 kdb_writew (DEVICE *dptr, uint32 pa, int32 bc, uint16 *buf);
t_bool kdb_read_pte (uint32 pa, uint32 *pte);
void kdb_update_int (void);
uint32 kdb_vector (void);
#if defined (RQ_KDM)
void kdm_update_int (MSC *cp);
#define KDM_HVER        0x11                            /* KDM70: hardware revision */
#define KDM_SVER        30                              /* and firmware 3.0 (XDEV 1E11) */
#endif
#define RQ_RB(cp,a,n,b) (RQ_IS_NAT (cp) ? kdb_readb (rq_devmap[(cp)->cnum], a, n, b) : Map_ReadB (a, n, b))
#define RQ_RW(cp,a,n,b) (RQ_IS_NAT (cp) ? kdb_readw (rq_devmap[(cp)->cnum], a, n, b) : Map_ReadW (a, n, b))
#define RQ_WW(cp,a,n,b) (RQ_IS_NAT (cp) ? kdb_writew (rq_devmap[(cp)->cnum], a, n, b) : Map_WriteW (a, n, b))
#define RQ_HAS_VEC(cp)  (((cp)->s1dat & SA_S1H_VEC) || (RQ_IS_KDB (cp) && kdb_vector ()))
/* Packet address in a ring descriptor: a VAXBI or XMI address has 30 bits
   (<29:0>; <31> is OWN, <30> FLAG), a Qbus/Unibus address 22 bits. */
#define KDB_DESC_ADDR   0x3FFFFFFE                      /* 30 bits, word aligned */
#define RQ_DESC_ADDR(cp,d) ((d) & (RQ_IS_NAT (cp) ? KDB_DESC_ADDR : UQ_ADDR))
/* Versions the controller reports (end and error log packets; step 4
   sends the software version modulo 16). */
#if defined (RQ_KDM)
#define RQ_HVER_OF(cp)  (RQ_IS_KDB (cp) ? KDB_HVER : (RQ_IS_KDM (cp) ? KDM_HVER : RQ_HVER))
#define RQ_SVER_OF(cp)  (RQ_IS_KDB (cp) ? KDB_SVER : (RQ_IS_KDM (cp) ? KDM_SVER : RQ_SVER))
#else
#define RQ_HVER_OF(cp)  (RQ_IS_KDB (cp) ? KDB_HVER : RQ_HVER)
#define RQ_SVER_OF(cp)  (RQ_IS_KDB (cp) ? KDB_SVER : RQ_SVER)
#endif
#else
#define RQ_IS_KDB(cp)   FALSE
#define RQ_IS_KDM(cp)   FALSE
#define RQ_IS_NAT(cp)   FALSE
#define RQ_RB(cp,a,n,b) Map_ReadB (a, n, b)
#define RQ_RW(cp,a,n,b) Map_ReadW (a, n, b)
#define RQ_WW(cp,a,n,b) Map_WriteW (a, n, b)
#define RQ_HAS_VEC(cp)  ((cp)->s1dat & SA_S1H_VEC)
#define RQ_DESC_ADDR(cp,d) ((d) & UQ_ADDR)
#define RQ_HVER_OF(cp)  (RQ_HVER)
#define RQ_SVER_OF(cp)  (RQ_SVER)
#endif
void rq_putr (MSC *cp, uint16 pkt, uint16 cmd, uint16 flg,
    uint16 sts, uint16 lnt, uint16 typ);
void rq_putr_unit (MSC *cp, uint16 pkt, UNIT *uptr, uint16 lu, t_bool all);
void rq_setf_unit (MSC *cp, uint16 pkt, UNIT *uptr);
void rq_init_int (MSC *cp);
void rq_ring_int (MSC *cp, struct uq_ring *ring);
t_bool rq_fatal (MSC *cp, uint16 err);
UNIT *rq_getucb (MSC *cp, uint16 lu);
int32 rq_map_pa (uint32 pa);
void rq_setint (MSC *cp);
void rq_clrint (MSC *cp);
int32 rq_inta (void);

/* RQ data structures

   rq_dev       RQ device descriptor
   rq_unit      RQ unit list
   rq_reg       RQ register list
   rq_mod       RQ modifier list
*/

MSC rq_ctx = { 0 };

#define IOLN_RQ         004

DIB rq_dib = {
    IOBA_AUTO, IOLN_RQ, &rq_rd, &rq_wr,
    1, IVCL (RQ), 0, { &rq_inta }, IOLN_RQ
    };

UNIT rq_unit[RQ_MAXDR + 2] = {
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RD54_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RD54)) },
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RD54_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RD54)) },
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RD54_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RD54)) },
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RX50_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RX50)) },
    };

REG rq_reg[] = {
    { GRDATAD (SA,      rq_ctx.sa,      DEV_RDX, 16, 0, "status/address register") },
    { GRDATAD (SAW,     rq_ctx.saw,     DEV_RDX, 16, 0, "written data") },
    { GRDATAD (S1DAT,   rq_ctx.s1dat,   DEV_RDX, 16, 0, "step 1 init host data") },
    { GRDATAD (COMM,    rq_ctx.comm,    DEV_RDX, 22, 0, "comm region") },
    { GRDATAD (CQIOFF,  rq_ctx.cq.ioff, DEV_RDX, 32, 0, "command queue intr offset") },
    { GRDATAD (CQBA,    rq_ctx.cq.ba,   DEV_RDX, 22, 0, "command queue base address") },
    { GRDATAD (CQLNT,   rq_ctx.cq.lnt,  DEV_RDX,  8, 2, "command queue length"), REG_NZ },
    { GRDATAD (CQIDX,   rq_ctx.cq.idx,  DEV_RDX,  8, 2, "command queue index") },
    { GRDATAD (RQIOFF,  rq_ctx.rq.ioff, DEV_RDX, 32, 0, "request queue intr offset") },
    { GRDATAD (RQBA,    rq_ctx.rq.ba,   DEV_RDX, 22, 0, "request queue base address") },
    { GRDATAD (RQLNT,   rq_ctx.rq.lnt,  DEV_RDX,  8, 2, "request queue length"), REG_NZ },
    { GRDATAD (RQIDX,   rq_ctx.rq.idx,  DEV_RDX,  8, 2, "request queue index") },
    { DRDATAD (FREE,    rq_ctx.freq,                 5, "head of free packet list") },
    { DRDATAD (RESP,    rq_ctx.rspq,                 5, "head of response packet list") },
    { DRDATAD (PBSY,    rq_ctx.pbsy,                 5, "number of busy packets") },
    { GRDATAD (CFLGS,   rq_ctx.cflgs,   DEV_RDX, 16, 0, "controller flags") },
    { GRDATAD (CSTA,    rq_ctx.csta,    DEV_RDX,  4, 0, "controller state") },
    { GRDATAD (PERR,    rq_ctx.perr,    DEV_RDX,  9, 0, "port error number") },
    { DRDATAD (CRED,    rq_ctx.credits,              5, "host credits") },
    { DRDATAD (HAT,     rq_ctx.hat,                 17, "host available timer") },
    { DRDATAD (HTMO,    rq_ctx.htmo,                17, "host timeout value") },
    { FLDATA  (PRGI,    rq_ctx.prgi,                 0), REG_HIDDEN },
    { FLDATA  (PIP,     rq_ctx.pip,                  0), REG_HIDDEN },
    { BINRDATA(CTYPE,   rq_ctx.ctype,               32), REG_HIDDEN },
    { DRDATAD (ITIME,   rq_itime,                   24, "init time delay, except stage 4"), PV_LEFT + REG_NZ },
    { DRDATAD (I4TIME,  rq_itime4,                  24, "init stage 4 delay"), PV_LEFT + REG_NZ },
    { DRDATAD (QTIME,   rq_qtime,                   24, "response time for 'immediate' packets"), PV_LEFT + REG_NZ },
    { DRDATAD (XTIME,   rq_xtime,                   24, "response time for data transfers"), PV_LEFT + REG_NZ },
    { DRDATAD (SPINUP,  rq_spinup_ms,               24, "RA60 spin-up time in ms (realism mode)"), PV_LEFT },
    { DRDATAD (SPINDOWN, rq_spindown_ms,            24, "RA60 spin-down time in ms (realism mode)"), PV_LEFT },
    { DRDATAD (SEEKRA60S, rq_seek60s,               24, "RA60 short seek sound up to n cylinders"), PV_LEFT },
    { DRDATAD (SEEKRA60M, rq_seek60m,               24, "RA60 medium seek sound up to n cylinders"), PV_LEFT },
    { DRDATAD (SPINUPRC25, rq_spinup25_ms,          24, "RC25 spin-up time in ms (realism mode)"), PV_LEFT },
    { DRDATAD (SPINDOWNRC25, rq_spindown25_ms,      24, "RC25 spin-down time in ms (realism mode)"), PV_LEFT },
    { DRDATAD (SEEKRC25S, rq_seek25s,               24, "RC25 short seek sound up to n cylinders"), PV_LEFT },
    { DRDATAD (SEEKRC25M, rq_seek25m,               24, "RC25 medium seek sound up to n cylinders"), PV_LEFT },
#define RQ_RA_REGS(n) \
    { DRDATAD (SPINUPRA##n,   rq_spinup##n##_ms,    24, "RA" #n " spin-up time in ms (realism mode)"), PV_LEFT }, \
    { DRDATAD (SPINDOWNRA##n, rq_spindown##n##_ms,  24, "RA" #n " spin-down time in ms (realism mode)"), PV_LEFT }, \
    { DRDATAD (SEEKRA##n##S,  rq_seek##n##s,        24, "RA" #n " short seek sound up to n cylinders"), PV_LEFT }, \
    { DRDATAD (SEEKRA##n##M,  rq_seek##n##m,        24, "RA" #n " medium seek sound up to n cylinders"), PV_LEFT }
    RQ_RA_REGS (70), RQ_RA_REGS (71), RQ_RA_REGS (72), RQ_RA_REGS (73),
    RQ_RA_REGS (80), RQ_RA_REGS (81), RQ_RA_REGS (82),
    RQ_RA_REGS (90), RQ_RA_REGS (92),
    { DRDATAD (RX50STEP,   rq_flp_regs.step_us,     24, "RX50 step time per track in us (realism mode)"), PV_LEFT },
    { DRDATAD (RX50SETTLE, rq_flp_regs.settle_us,   24, "RX50 head settle time in us"), PV_LEFT },
    { DRDATAD (RX50HDLOAD, rq_flp_regs.hdload_us,   24, "RX50 head load time in us"), PV_LEFT },
    { DRDATAD (RX50HDUNLOAD, rq_flp_regs.hdunload_ms, 24, "RX50 head unloaded after n ms idle (provisional)"), PV_LEFT },
    { DRDATAD (RX50MOTORUP, rq_flp_regs.motorup_ms, 24, "RX50 motor start in ms"), PV_LEFT },
    { DRDATAD (RX50MOTOROFF, rq_flp_regs.motoroff_ms, 24, "RX50 motor off after n ms idle (provisional)"), PV_LEFT },
    { VBRDATAD (PKTS,   rq_ctx.pak,     DEV_RDX,    16, sizeof(rq_ctx.pak)/2, "packet buffers, 33W each, 32 entries") },
    { URDATAD (CPKT,    rq_unit[0].cpkt, 10, 5, 0, RQ_NUMDR, 0, "current packet, units 0 to 3") },
    { URDATAD (UCNUM,   rq_unit[0].cnum, 10, 5, 0, RQ_NUMDR, 0, "ctrl number, units 0 to 3") },
    { URDATAD (PKTQ,    rq_unit[0].pktq, 10, 5, 0, RQ_NUMDR, 0, "packet queue, units 0 to 3") },
    { URDATAD (UFLG,    rq_unit[0].uf,  DEV_RDX, 16, 0, RQ_NUMDR, 0, "unit flags, units 0 to 3") },
    { URDATA  (CAPAC,   rq_unit[0].capac, 10, T_ADDR_W, 0, RQ_NUMDR, PV_LEFT | REG_HRO) },
    { URDATAD (PLUG,    rq_unit[0].unit_plug, 10, 32, 0, RQ_NUMDR, PV_LEFT | REG_RO, "unit plug value, units 0 to 3") },
    { GRDATA  (DEVADDR, rq_dib.ba,      DEV_RDX, 32, 0), REG_HRO },
    { GRDATA  (DEVVEC,  rq_dib.vec,     DEV_RDX, 16, 0), REG_HRO },
    { DRDATA  (DEVLBN,  drv_tab[RA8U_DTYPE].lbn, 22), REG_HRO },
    { NULL }
    };

MTAB rq_mod[] = {
    { MTAB_XTD|MTAB_VUN,        0,  "write enable", "WRITEENABLED", 
        &rq_set_wlk, &rq_show_wlk, NULL, "Write enable disk drive" },
    { MTAB_XTD|MTAB_VUN,        1,  NULL, "LOCKED", 
        &rq_set_wlk, NULL, NULL, "Write lock disk drive"  },
    { MTAB_XTD|MTAB_VUN,        1,  NULL, "ONLINE",
        &rq_set_online, NULL, NULL, "RA/RC25 RUN/STOP button: spin the drive up" },
    { MTAB_XTD|MTAB_VUN,        0,  NULL, "OFFLINE",
        &rq_set_online, NULL, NULL, "RA/RC25 RUN/STOP button: spin the drive down" },
    { MTAB_XTD|MTAB_VUN|MTAB_NMO, 0, "SPINDLE", NULL,
        NULL, &rq_show_spindle, NULL, "Display the RA/RC25 spindle or the RX50 drive state" },
    { MTAB_XTD|MTAB_VUN|MTAB_NMO, 0, "DRIVE", NULL,
        NULL, &rq_show_spindle, NULL, "Display the RA/RC25 spindle or the RX50 drive state" },
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, RQ_SH_RI, "RINGS", NULL,
      NULL, &rq_show_ctrl, NULL, "Display command and response rings" },
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, RQ_SH_FR, "FREEQ", NULL,
      NULL, &rq_show_ctrl, NULL, "Display free queue" },
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, RQ_SH_RS, "RESPQ", NULL,
      NULL, &rq_show_ctrl, NULL, "Display response queue" },
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, RQ_SH_UN, "UNITQ", NULL,
      NULL, &rq_show_ctrl, NULL, "Display all unit queues" },
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, RQ_SH_ALL, "ALL", NULL,
      NULL, &rq_show_ctrl, NULL, "Display complete controller state" },
    { MTAB_XTD|MTAB_VDV, RQDX1_CTYPE, NULL, "RQDX1",
      &rq_set_ctype, NULL, NULL, "Set RQDX1/2 (QBUS RX50/RDnn) Controller Type" },
    { MTAB_XTD|MTAB_VDV, RQDX3_CTYPE, NULL, "RQDX3",
      &rq_set_ctype, NULL, NULL, "Set RQDX3 (QBUS RX50/RDnn) Controller Type" },
    { MTAB_XTD|MTAB_VDV, RQDX4_CTYPE, NULL, "RQDX4",
      &rq_set_ctype, NULL, NULL, "Set RQDX4 (QBUS RX50/RDnn) Controller Type" },
    { MTAB_XTD|MTAB_VDV, UDA50_CTYPE, NULL, "UDA50",
      &rq_set_ctype, NULL, NULL, "Set UDA50 (UNIBUS SDI RAnn) Controller Type" },
    { MTAB_XTD|MTAB_VDV, UDA50A_CTYPE, NULL, "UDA50A",
      &rq_set_ctype, NULL, NULL, "Set UDA50A (UNIBUS SDI RAnn) Controller Type" },
    { MTAB_XTD|MTAB_VDV, KDA50_CTYPE, NULL, "KDA50",
      &rq_set_ctype, NULL, NULL, "Set KDA50 (QBUS SDI RAnn) Controller Type" },
    { MTAB_XTD|MTAB_VDV, KRQ50_CTYPE, NULL, "KRQ50",
      &rq_set_ctype, NULL, NULL, "Set KRQ50 (QBUS CDROM) Controller Type" },
    { MTAB_XTD|MTAB_VDV, KRU50_CTYPE, NULL, "KRU50",
      &rq_set_ctype, NULL, NULL, "Set KRU50 (UNIBUS CDROM) Controller Type" },
    { MTAB_XTD|MTAB_VDV, KLESI_CTYPE, NULL, "KLESI",
      &rq_set_ctype, NULL, NULL, "Set KLESI (RC25) Controller Type"  },
    { MTAB_XTD|MTAB_VDV, RUX50_CTYPE, NULL, "RUX50",
      &rq_set_ctype, NULL, NULL, "Set RUX50 (UNIBUS RX50) Controller Type" },
    { MTAB_XTD|MTAB_VUN|MTAB_NMO, 0, "UNITQ", NULL,
      NULL, &rq_show_unitq, NULL, "Display unit queue" },
    { MTAB_XTD|MTAB_VUN, RX18_DTYPE, NULL, "RX18",
      &rq_set_type, NULL, NULL, "Set RX18 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RX50_DTYPE, NULL, "RX50",
      &rq_set_type, NULL, NULL, "Set RX50 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RX33_DTYPE, NULL, "RX33",
      &rq_set_type, NULL, NULL, "Set RX33 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RD31_DTYPE, NULL, "RD31",
      &rq_set_type, NULL, NULL, "Set RD31 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RD32_DTYPE, NULL, "RD32",
      &rq_set_type, NULL, NULL, "Set RD32 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RD33_DTYPE, NULL, "RD33",
      &rq_set_type, NULL, NULL, "Set RD33 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RD51_DTYPE, NULL, "RD51",
      &rq_set_type, NULL, NULL, "Set RD51 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RD52_DTYPE, NULL, "RD52",
      &rq_set_type, NULL, NULL, "Set RD52 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RD53_DTYPE, NULL, "RD53",
      &rq_set_type, NULL, NULL, "Set RD53 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RD54_DTYPE, NULL, "RD54",
      &rq_set_type, NULL, NULL, "Set RD54 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RRD40_DTYPE, NULL, "RRD40",
      &rq_set_type, NULL, NULL, "Set RRD40 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RA60_DTYPE, NULL, "RA60",
      &rq_set_type, NULL, NULL, "Set RA60 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RA80_DTYPE, NULL, "RA80",
      &rq_set_type, NULL, NULL, "Set RA80 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RA81_DTYPE, NULL, "RA81",
      &rq_set_type, NULL, NULL, "Set RA81 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RA82_DTYPE, NULL, "RA82",
      &rq_set_type, NULL, NULL, "Set RA82 Disk Type" },
    { MTAB_XTD|MTAB_VUN, ESE20_DTYPE, NULL, "ESE20",
      &rq_set_type, NULL, NULL, "Set ESE20 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RA70_DTYPE, NULL, "RA70",
      &rq_set_type, NULL, NULL, "Set RA70 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RA71_DTYPE, NULL, "RA71",
      &rq_set_type, NULL, NULL, "Set RA71 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RA72_DTYPE, NULL, "RA72",
      &rq_set_type, NULL, NULL, "Set RA72 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RA73_DTYPE, NULL, "RA73",
      &rq_set_type, NULL, NULL, "Set RA73 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RA90_DTYPE, NULL, "RA90",
      &rq_set_type, NULL, NULL, "Set RA90 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RA92_DTYPE, NULL, "RA92",
      &rq_set_type, NULL, NULL, "Set RA92 Disk Type" },
    { MTAB_XTD|MTAB_VUN, ESE52_DTYPE, NULL, "ESE52",
      &rq_set_type, NULL, NULL, "Set ESE52 Disk Type" },
    { MTAB_XTD|MTAB_VUN, ESE56_DTYPE, NULL, "ESE56",
      &rq_set_type, NULL, NULL, "Set ESE56 Disk Type" },
    { MTAB_XTD|MTAB_VUN, ESE58_DTYPE, NULL, "ESE58",
      &rq_set_type, NULL, NULL, "Set ESE58 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RC25_DTYPE, NULL, "RC25",
      &rq_set_type, NULL, NULL, "Set RC25 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RCF25_DTYPE, NULL, "RCF25",
      &rq_set_type, NULL, NULL, "Set RCF25 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RF30_DTYPE, NULL, "RF30",
      &rq_set_type, NULL, NULL, "Set RF30 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RF31_DTYPE, NULL, "RF31",
      &rq_set_type, NULL, NULL, "Set RF31 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RF35_DTYPE, NULL, "RF35",
      &rq_set_type, NULL, NULL, "Set RF35 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RF71_DTYPE, NULL, "RF71",
      &rq_set_type, NULL, NULL, "Set RF71 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RF72_DTYPE, NULL, "RF72",
      &rq_set_type, NULL, NULL, "Set RF72 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RF73_DTYPE, NULL, "RF73",
      &rq_set_type, NULL, NULL, "Set RF73 Disk Type" },
    { MTAB_XTD|MTAB_VUN, RRD40_DTYPE, NULL, "CDROM",
      &rq_set_type, NULL, NULL, "Set CDROM Disk Type" },
    { MTAB_XTD|MTAB_VUN|MTAB_VALR, RA8U_DTYPE, NULL, "RAUSER=SizeInMB",
      &rq_set_type, NULL, NULL, "Set RAUSER Disk Type and its size" },
    { MTAB_XTD|MTAB_VUN, RA8U_DTYPE, NULL, "RA8U",
      &rq_set_type, NULL, NULL, "Set the user defined disk type (as RAUSER)" },
    { MTAB_XTD|MTAB_VUN, 0, "TYPE", NULL,
      NULL, &rq_show_type, NULL, "Display device type" },
    { MTAB_XTD|MTAB_VUN|MTAB_VALR, 0, "UNIT", "UNIT=val (0-65534)",
      &rq_set_plug, &rq_show_plug, NULL, "Set/Display Unit plug value" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, NULL, "DRIVES=val (4-254)",
      &rq_set_drives, NULL, NULL, "Set Number of Drives" },
    { UNIT_NOAUTO, UNIT_NOAUTO, "noautosize", "NOAUTOSIZE", NULL, NULL, NULL, "Disable disk autosize on attach" },
    { UNIT_NOAUTO,           0, "autosize",   "AUTOSIZE",   NULL, NULL, NULL, "Enable disk autosize on attach" },
    { MTAB_XTD|MTAB_VUN|MTAB_VALR, 0, "FORMAT", "FORMAT={AUTO|SIMH|VHD|RAW}",
      &sim_disk_set_fmt, &sim_disk_show_fmt, NULL, "Set/Display disk format" },
#if defined (VM_PDP11)
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 004, "ADDRESS", "ADDRESS",
      &set_addr, &show_addr, NULL, "Bus address" },
    { MTAB_XTD | MTAB_VDV, 0, NULL, "AUTOCONFIGURE",
      &set_addr_flt, NULL, NULL, "Enable autoconfiguration of address & vector" },
#else
    { MTAB_XTD|MTAB_VDV, 004, "ADDRESS", NULL,
      NULL, &rq_show_addr, NULL, "Bus address (KDB: VAXBI node)" },
#endif
#if defined (RQ_KDB)
    { MTAB_XTD|MTAB_VDV|MTAB_VALR|MTAB_NMO, 0, "NODE", "NODE=n",
      &kdb_set_node, &kdb_show_node_nl, NULL, "KDB50: VAXBI node number (0-15, default 4); KDM70: XMI node (1-D, default B)" },
    BI_MTAB_BI                                          /* VAX 8800: SET KDB BI=b */
#endif
    { MTAB_XTD|MTAB_VDV, 0, "VECTOR", NULL,
      NULL, &rq_show_vec, NULL, "Interrupt vector" },
    { MTAB_XTD | MTAB_VDV, 0, "TYPE", NULL,
      NULL, &rq_show_ctype, NULL, "Display controller type" },
    { 0 }
    };

/* The SET/SHOW lists of the native controllers (KDB50, KDM70): rq_mod
   without the controller types (their type is fixed) and without the
   drive types that are not SDI drives, with the help texts of the device
   (built by rq_nat_mod_build at the first reset) */

#define RQ_NMOD         (sizeof (rq_mod) / sizeof (rq_mod[0]))
#if defined (RQ_KDB)
static MTAB rq_kdb_mod[RQ_NMOD];
#endif
#if defined (RQ_KDM)
static MTAB rq_kdm_mod[RQ_NMOD];
#endif

DEVICE rq_dev = {
    "RQ", rq_unit, rq_reg, rq_mod,
    RQ_MAXDR + 2, DEV_RDX, T_ADDR_W, 2, DEV_RDX, 16,
    NULL, NULL, &rq_reset,
    &rq_boot, &rq_attach, &rq_detach,
    &rq_dib, DEV_DISABLE | DEV_UBUS | DEV_QBUS | DEV_DEBUG | DEV_DISK | DEV_SECTORS,
    0, rq_debug, NULL, NULL, &rq_help, NULL, NULL,
    &rq_description
    };

/* RQB data structures

   rqb_dev      RQB device descriptor
   rqb_unit     RQB unit list
   rqb_reg      RQB register list
   rqb_mod      RQB modifier list
*/

MSC rqb_ctx = { 1 };

DIB rqb_dib = {
    IOBA_AUTO, IOLN_RQ, &rq_rd, &rq_wr,
    1, IVCL (RQ), 0, { &rq_inta }, IOLN_RQ
    };

UNIT rqb_unit[RQ_MAXDR + 2] = {
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RD54_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RD54)) },
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RD54_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RD54)) },
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RD54_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RD54)) },
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RD54_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RD54)) },
    };

REG rqb_reg[] = {
    { GRDATAD (SA,      rqb_ctx.sa,      DEV_RDX, 16, 0, "status/address register") },
    { GRDATAD (SAW,     rqb_ctx.saw,     DEV_RDX, 16, 0, "written data") },
    { GRDATAD (S1DAT,   rqb_ctx.s1dat,   DEV_RDX, 16, 0, "step 1 init host data") },
    { GRDATAD (COMM,    rqb_ctx.comm,    DEV_RDX, 22, 0, "comm region") },
    { GRDATAD (CQIOFF,  rqb_ctx.cq.ioff, DEV_RDX, 32, 0, "command queue intr offset") },
    { GRDATAD (CQBA,    rqb_ctx.cq.ba,   DEV_RDX, 22, 0, "command queue base address") },
    { GRDATAD (CQLNT,   rqb_ctx.cq.lnt,  DEV_RDX,  8, 2, "command queue length"), REG_NZ },
    { GRDATAD (CQIDX,   rqb_ctx.cq.idx,  DEV_RDX,  8, 2, "command queue index") },
    { GRDATAD (RQIOFF,  rqb_ctx.rq.ioff, DEV_RDX, 32, 0, "request queue intr offset") },
    { GRDATAD (RQBA,    rqb_ctx.rq.ba,   DEV_RDX, 22, 0, "request queue base address") },
    { GRDATAD (RQLNT,   rqb_ctx.rq.lnt,  DEV_RDX,  8, 2, "request queue length"), REG_NZ },
    { GRDATAD (RQIDX,   rqb_ctx.rq.idx,  DEV_RDX,  8, 2, "request queue index") },
    { DRDATAD (FREE,    rqb_ctx.freq,                 5, "head of free packet list") },
    { DRDATAD (RESP,    rqb_ctx.rspq,                 5, "head of response packet list") },
    { DRDATAD (PBSY,    rqb_ctx.pbsy,                 5, "number of busy packets") },
    { GRDATAD (CFLGS,   rqb_ctx.cflgs,   DEV_RDX, 16, 0, "controller flags") },
    { GRDATAD (CSTA,    rqb_ctx.csta,    DEV_RDX,  4, 0, "controller state") },
    { GRDATAD (PERR,    rqb_ctx.perr,    DEV_RDX,  9, 0, "port error number") },
    { DRDATAD (CRED,    rqb_ctx.credits,              5, "host credits") },
    { DRDATAD (HAT,     rqb_ctx.hat,                 17, "host available timer") },
    { DRDATAD (HTMO,    rqb_ctx.htmo,                17, "host timeout value") },
    { FLDATA  (PRGI,    rqb_ctx.prgi,                 0), REG_HIDDEN },
    { FLDATA  (PIP,     rqb_ctx.pip,                  0), REG_HIDDEN },
    { BINRDATA(CTYPE,   rqb_ctx.ctype,               32), REG_HIDDEN },
    { VBRDATAD (PKTS,   rqb_ctx.pak,     DEV_RDX,    16, sizeof(rq_ctx.pak)/2, "packet buffers, 33W each, 32 entries") },
    { URDATAD (CPKT,    rqb_unit[0].cpkt, 10, 5, 0, RQ_NUMDR, 0, "current packet, units 0 to 3") },
    { URDATAD (UCNUM,   rqb_unit[0].cnum, 10, 5, 0, RQ_NUMDR, 0, "ctrl number, units 0 to 3") },
    { URDATAD (PKTQ,    rqb_unit[0].pktq, 10, 5, 0, RQ_NUMDR, 0, "packet queue, units 0 to 3") },
    { URDATAD (UFLG,    rqb_unit[0].uf,  DEV_RDX, 16, 0, RQ_NUMDR, 0, "unit flags, units 0 to 3") },
    { URDATA  (CAPAC,   rqb_unit[0].capac, 10, T_ADDR_W, 0, RQ_NUMDR, PV_LEFT | REG_HRO) },
    { URDATAD (PLUG,    rqb_unit[0].unit_plug, 10, 32, 0, RQ_NUMDR, PV_LEFT | REG_RO, "unit plug value, units 0 to 3") },
    { GRDATA  (DEVADDR, rqb_dib.ba,      DEV_RDX, 32, 0), REG_HRO },
    { GRDATA  (DEVVEC,  rqb_dib.vec,     DEV_RDX, 16, 0), REG_HRO },
    { NULL }
    };

DEVICE rqb_dev = {
    "RQB", rqb_unit, rqb_reg, rq_mod,
    RQ_MAXDR + 2, DEV_RDX, T_ADDR_W, 2, DEV_RDX, 16,
    NULL, NULL, &rq_reset,
    &rq_boot, &rq_attach, &rq_detach,
    &rqb_dib, DEV_DISABLE | DEV_DIS | DEV_UBUS | DEV_QBUS | DEV_DEBUG | DEV_DISK | DEV_SECTORS,
    0, rq_debug, NULL, NULL, &rq_help, NULL, NULL,
    &rq_description
    };

/* RQC data structures

   rqc_dev      RQC device descriptor
   rqc_unit     RQC unit list
   rqc_reg      RQC register list
   rqc_mod      RQC modifier list
*/

MSC rqc_ctx = { 2 };

DIB rqc_dib = {
    IOBA_AUTO, IOLN_RQ, &rq_rd, &rq_wr,
    1, IVCL (RQ), 0, { &rq_inta }, IOLN_RQ
    };

UNIT rqc_unit[RQ_MAXDR + 2] = {
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RD54_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RD54)) },
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RD54_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RD54)) },
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RD54_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RD54)) },
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RD54_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RD54)) },
    };

REG rqc_reg[] = {
    { GRDATAD (SA,      rqc_ctx.sa,      DEV_RDX, 16, 0, "status/address register") },
    { GRDATAD (SAW,     rqc_ctx.saw,     DEV_RDX, 16, 0, "written data") },
    { GRDATAD (S1DAT,   rqc_ctx.s1dat,   DEV_RDX, 16, 0, "step 1 init host data") },
    { GRDATAD (COMM,    rqc_ctx.comm,    DEV_RDX, 22, 0, "comm region") },
    { GRDATAD (CQIOFF,  rqc_ctx.cq.ioff, DEV_RDX, 32, 0, "command queue intr offset") },
    { GRDATAD (CQBA,    rqc_ctx.cq.ba,   DEV_RDX, 22, 0, "command queue base address") },
    { GRDATAD (CQLNT,   rqc_ctx.cq.lnt,  DEV_RDX,  8, 2, "command queue length"), REG_NZ },
    { GRDATAD (CQIDX,   rqc_ctx.cq.idx,  DEV_RDX,  8, 2, "command queue index") },
    { GRDATAD (RQIOFF,  rqc_ctx.rq.ioff, DEV_RDX, 32, 0, "request queue intr offset") },
    { GRDATAD (RQBA,    rqc_ctx.rq.ba,   DEV_RDX, 22, 0, "request queue base address") },
    { GRDATAD (RQLNT,   rqc_ctx.rq.lnt,  DEV_RDX,  8, 2, "request queue length"), REG_NZ },
    { GRDATAD (RQIDX,   rqc_ctx.rq.idx,  DEV_RDX,  8, 2, "request queue index") },
    { DRDATAD (FREE,    rqc_ctx.freq,                 5, "head of free packet list") },
    { DRDATAD (RESP,    rqc_ctx.rspq,                 5, "head of response packet list") },
    { DRDATAD (PBSY,    rqc_ctx.pbsy,                 5, "number of busy packets") },
    { GRDATAD (CFLGS,   rqc_ctx.cflgs,   DEV_RDX, 16, 0, "controller flags") },
    { GRDATAD (CSTA,    rqc_ctx.csta,    DEV_RDX,  4, 0, "controller state") },
    { GRDATAD (PERR,    rqc_ctx.perr,    DEV_RDX,  9, 0, "port error number") },
    { DRDATAD (CRED,    rqc_ctx.credits,              5, "host credits") },
    { DRDATAD (HAT,     rqc_ctx.hat,                 17, "host available timer") },
    { DRDATAD (HTMO,    rqc_ctx.htmo,                17, "host timeout value") },
    { FLDATA  (PRGI,    rqc_ctx.prgi,                 0), REG_HIDDEN },
    { FLDATA  (PIP,     rqc_ctx.pip,                  0), REG_HIDDEN },
    { BINRDATA(CTYPE,   rqc_ctx.ctype,               32), REG_HIDDEN },
    { VBRDATAD (PKTS,   rqc_ctx.pak,     DEV_RDX,    16, sizeof(rq_ctx.pak)/2, "packet buffers, 33W each, 32 entries") },
    { URDATAD (CPKT,    rqc_unit[0].cpkt, 10, 5, 0, RQ_NUMDR, 0, "current packet, units 0 to 3") },
    { URDATAD (UCNUM,   rqc_unit[0].cnum, 10, 5, 0, RQ_NUMDR, 0, "ctrl number, units 0 to 3") },
    { URDATAD (PKTQ,    rqc_unit[0].pktq, 10, 5, 0, RQ_NUMDR, 0, "packet queue, units 0 to 3") },
    { URDATAD (UFLG,    rqc_unit[0].uf,  DEV_RDX, 16, 0, RQ_NUMDR, 0, "unit flags, units 0 to 3") },
    { URDATA  (CAPAC,   rqc_unit[0].capac, 10, T_ADDR_W, 0, RQ_NUMDR, PV_LEFT | REG_HRO) },
    { URDATAD (PLUG,    rqc_unit[0].unit_plug, 10, 32, 0, RQ_NUMDR, PV_LEFT | REG_RO, "unit plug value, units 0 to 3") },
    { GRDATA  (DEVADDR, rqc_dib.ba,      DEV_RDX, 32, 0), REG_HRO },
    { GRDATA  (DEVVEC,  rqc_dib.vec,     DEV_RDX, 16, 0), REG_HRO },
    { NULL }
    };

DEVICE rqc_dev = {
    "RQC", rqc_unit, rqc_reg, rq_mod,
    RQ_MAXDR + 2, DEV_RDX, T_ADDR_W, 2, DEV_RDX, 16,
    NULL, NULL, &rq_reset,
    &rq_boot, &rq_attach, &rq_detach,
    &rqc_dib, DEV_DISABLE | DEV_DIS | DEV_UBUS | DEV_QBUS | DEV_DEBUG | DEV_DISK | DEV_SECTORS,
    0, rq_debug, NULL, NULL, &rq_help, NULL, NULL,
    &rq_description
    };

/* RQD data structures

   rqd_dev      RQ device descriptor
   rqd_unit     RQ unit list
   rqd_reg      RQ register list
   rqd_mod      RQ modifier list
*/

MSC rqd_ctx = { 3 };

DIB rqd_dib = {
    IOBA_AUTO, IOLN_RQ, &rq_rd, &rq_wr,
    1, IVCL (RQ), 0, { &rq_inta }, IOLN_RQ
    };

UNIT rqd_unit[RQ_MAXDR + 2] = {
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RD54_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RD54)) },
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RD54_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RD54)) },
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RD54_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RD54)) },
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RD54_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RD54)) },
    };

REG rqd_reg[] = {
    { GRDATAD (SA,      rqd_ctx.sa,      DEV_RDX, 16, 0, "status/address register") },
    { GRDATAD (SAW,     rqd_ctx.saw,     DEV_RDX, 16, 0, "written data") },
    { GRDATAD (S1DAT,   rqd_ctx.s1dat,   DEV_RDX, 16, 0, "step 1 init host data") },
    { GRDATAD (COMM,    rqd_ctx.comm,    DEV_RDX, 22, 0, "comm region") },
    { GRDATAD (CQIOFF,  rqd_ctx.cq.ioff, DEV_RDX, 32, 0, "command queue intr offset") },
    { GRDATAD (CQBA,    rqd_ctx.cq.ba,   DEV_RDX, 22, 0, "command queue base address") },
    { GRDATAD (CQLNT,   rqd_ctx.cq.lnt,  DEV_RDX,  8, 2, "command queue length"), REG_NZ },
    { GRDATAD (CQIDX,   rqd_ctx.cq.idx,  DEV_RDX,  8, 2, "command queue index") },
    { GRDATAD (RQIOFF,  rqd_ctx.rq.ioff, DEV_RDX, 32, 0, "request queue intr offset") },
    { GRDATAD (RQBA,    rqd_ctx.rq.ba,   DEV_RDX, 22, 0, "request queue base address") },
    { GRDATAD (RQLNT,   rqd_ctx.rq.lnt,  DEV_RDX,  8, 2, "request queue length"), REG_NZ },
    { GRDATAD (RQIDX,   rqd_ctx.rq.idx,  DEV_RDX,  8, 2, "request queue index") },
    { DRDATAD (FREE,    rqd_ctx.freq,                 5, "head of free packet list") },
    { DRDATAD (RESP,    rqd_ctx.rspq,                 5, "head of response packet list") },
    { DRDATAD (PBSY,    rqd_ctx.pbsy,                 5, "number of busy packets") },
    { GRDATAD (CFLGS,   rqd_ctx.cflgs,   DEV_RDX, 16, 0, "controller flags") },
    { GRDATAD (CSTA,    rqd_ctx.csta,    DEV_RDX,  4, 0, "controller state") },
    { GRDATAD (PERR,    rqd_ctx.perr,    DEV_RDX,  9, 0, "port error number") },
    { DRDATAD (CRED,    rqd_ctx.credits,              5, "host credits") },
    { DRDATAD (HAT,     rqd_ctx.hat,                 17, "host available timer") },
    { DRDATAD (HTMO,    rqd_ctx.htmo,                17, "host timeout value") },
    { FLDATA  (PRGI,    rqd_ctx.prgi,                 0), REG_HIDDEN },
    { FLDATA  (PIP,     rqd_ctx.pip,                  0), REG_HIDDEN },
    { BINRDATA(CTYPE,   rqd_ctx.ctype,               32), REG_HIDDEN },
    { VBRDATAD (PKTS,   rqd_ctx.pak,     DEV_RDX,    16, sizeof(rq_ctx.pak)/2, "packet buffers, 33W each, 32 entries") },
    { URDATAD (CPKT,    rqd_unit[0].cpkt, 10, 5, 0, RQ_NUMDR, 0, "current packet, units 0 to 3") },
    { URDATAD (UCNUM,   rqd_unit[0].cnum, 10, 5, 0, RQ_NUMDR, 0, "ctrl number, units 0 to 3") },
    { URDATAD (PKTQ,    rqd_unit[0].pktq, 10, 5, 0, RQ_NUMDR, 0, "packet queue, units 0 to 3") },
    { URDATAD (UFLG,    rqd_unit[0].uf,  DEV_RDX, 16, 0, RQ_NUMDR, 0, "unit flags, units 0 to 3") },
    { URDATA  (CAPAC,   rqd_unit[0].capac, 10, T_ADDR_W, 0, RQ_NUMDR, PV_LEFT | REG_HRO) },
    { URDATAD (PLUG,    rqd_unit[0].unit_plug, 10, 32, 0, RQ_NUMDR, PV_LEFT | REG_RO, "unit plug value, units 0 to 3") },
    { GRDATA  (DEVADDR, rqd_dib.ba,      DEV_RDX, 32, 0), REG_HRO },
    { GRDATA  (DEVVEC,  rqd_dib.vec,     DEV_RDX, 16, 0), REG_HRO },
    { NULL }
    };

DEVICE rqd_dev = {
    "RQD", rqd_unit, rqd_reg, rq_mod,
    RQ_MAXDR + 2, DEV_RDX, T_ADDR_W, 2, DEV_RDX, 16,
    NULL, NULL, &rq_reset,
    &rq_boot, &rq_attach, &rq_detach,
    &rqd_dib, DEV_DISABLE | DEV_DIS | DEV_UBUS | DEV_QBUS | DEV_DEBUG | DEV_DISK | DEV_SECTORS,
    0, rq_debug, NULL, NULL, &rq_help, NULL, NULL,
    &rq_description
    };

#if defined (RQ_KDB)
extern DEVICE kdb_dev;
extern MSC kdb_ctx;
#endif
#if defined (RQ_KDM)
extern DEVICE kdm_dev[RQ_KDM_NUM];
extern MSC kdm_ctx[RQ_KDM_NUM];
#endif

static DEVICE *rq_devmap[RQ_NUMCT] = {
    &rq_dev, &rqb_dev, &rqc_dev, &rqd_dev
#if defined (RQ_KDB)
    , &kdb_dev
#endif
#if defined (RQ_KDM)
    , &kdm_dev[0], &kdm_dev[1], &kdm_dev[2], &kdm_dev[3]
#endif
    };

static MSC *rq_ctxmap[RQ_NUMCT] = {
    &rq_ctx, &rqb_ctx, &rqc_ctx, &rqd_ctx
#if defined (RQ_KDB)
    , &kdb_ctx
#endif
#if defined (RQ_KDM)
    , &kdm_ctx[0], &kdm_ctx[1], &kdm_ctx[2], &kdm_ctx[3]
#endif
    };

/* I/O dispatch routines, I/O addresses 17772150 - 17772152

   base + 0     IP      read/write
   base + 2     SA      read/write
*/

t_stat rq_rd (int32 *data, int32 PA, int32 access)
{
int32 cidx = rq_map_pa ((uint32) PA);
MSC *cp;
DEVICE *dptr;

if (cidx < 0)
    return SCPE_IERR;
cp = rq_ctxmap[cidx];
dptr = rq_devmap[cidx];

sim_debug(DBG_REG, dptr, "rq_rd(PA=0x%08X [%s], access=%d)=0x%04X\n", PA, ((PA >> 1) & 01) ? "SA" : "IP", access, ((PA >> 1) & 01) ? cp->sa : 0);

switch ((PA >> 1) & 01) {                               /* decode PA<1> */

    case 0:                                             /* IP */
        *data = 0;                                      /* reads zero */
        rq_ip_read (cidx);
        break;

    case 1:                                             /* SA */
        *data = cp->sa;
        break;
        }
return SCPE_OK;
}

t_stat rq_wr (int32 data, int32 PA, int32 access)
{
int32 cidx = rq_map_pa ((uint32) PA);
MSC *cp;
DEVICE *dptr;

if (cidx < 0)
    return SCPE_IERR;
cp = rq_ctxmap[cidx];
dptr = rq_devmap[cidx];

sim_debug(DBG_REG, dptr, "rq_wr(PA=0x%08X [%s], access=%d, data=0x%04X)\n", PA, ((PA >> 1) & 01) ? "SA" : "IP", access, data);

switch ((PA >> 1) & 01) {                               /* decode PA<1> */

    case 0:                                             /* IP */
        rq_reset (rq_devmap[cidx]);                     /* init device */
        sim_debug (DBG_REQ, dptr, "initialization started\n");
        break;

    case 1:                                             /* SA */
        rq_sa_write (cidx, data);
        break;
        }

return SCPE_OK;
}

/* IP read: start the purge/poll test's step 4, or poll the host's
   command ring (shared by all controllers, KDB50 included). */

void rq_ip_read (int32 cidx)
{
MSC *cp = rq_ctxmap[cidx];
DEVICE *dptr = rq_devmap[cidx];

if (cp->csta == CST_S3_PPB)                             /* waiting for poll? */
    rq_step4 (cp);
else if (cp->csta == CST_UP) {                          /* if up */
    sim_debug (DBG_REQ, dptr, "poll started, PC=%X\n", OLDPC);
    cp->pip = 1;                                        /* poll host */
    sim_activate (dptr->units + RQ_QUEUE, rq_qtime);
    }
}

/* SA write: host data for the initialization steps. */

void rq_sa_write (int32 cidx, int32 data)
{
MSC *cp = rq_ctxmap[cidx];
DEVICE *dptr = rq_devmap[cidx];

cp->saw = data;
if (cp->csta < CST_S4)                                  /* stages 1-3 */
    sim_activate (dptr->units + RQ_QUEUE, rq_itime);
else if (cp->csta == CST_S4)                            /* stage 4 (fast) */
    sim_activate (dptr->units + RQ_QUEUE, rq_itime4);
}

/* Map physical address to device context */

int32 rq_map_pa (uint32 pa)
{
int32 i;
DEVICE *dptr;
DIB *dibp;

for (i = 0; i < RQ_NUMCT; i++) {                        /* loop thru ctrls */
    dptr = rq_devmap[i];                                /* get device */
    dibp = (DIB *) dptr->ctxt;                          /* get DIB */
    if ((pa >= dibp->ba) &&                             /* in range? */
        (pa < (dibp->ba + dibp->lnt)))
        return i;                                       /* return ctrl idx */
    }
return -1;
}

/* Transition to step 4 - init communications region */

t_bool rq_step4 (MSC *cp)
{
int32 i, lnt;
uint32 base;
uint16 zero[SA_COMM_MAX >> 1];

cp->rq.ioff = SA_COMM_RI;                               /* set intr offset */
cp->rq.ba = cp->comm;                                   /* set rsp q base */
cp->rq.lnt = SA_S1H_RQ (cp->s1dat) << 2;                /* get resp q len */
cp->cq.ioff = SA_COMM_CI;                               /* set intr offset */
cp->cq.ba = cp->comm + cp->rq.lnt;                      /* set cmd q base */
cp->cq.lnt = SA_S1H_CQ (cp->s1dat) << 2;                /* get cmd q len */
cp->cq.idx = cp->rq.idx = 0;                            /* clear q idx's */
if (cp->prgi)
    base = cp->comm + SA_COMM_QQ;
else base = cp->comm + SA_COMM_CI;
lnt = cp->comm + cp->cq.lnt + cp->rq.lnt - base;        /* comm lnt */
if (lnt > SA_COMM_MAX)                                  /* paranoia */
    lnt = SA_COMM_MAX;
for (i = 0; i < (lnt >> 1); i++)                        /* clr buffer */
    zero[i] = 0;
if (RQ_WW (cp, base, lnt, zero))                        /* zero comm area */
    return rq_fatal (cp, PE_QWE);                       /* error? */
cp->sa = SA_S4 |                                        /* send step 4 */
    (ctlr_tab[cp->ctype].uqpm << SA_S4C_V_MOD) |
    ((RQ_SVER_OF (cp) & 0xF) << SA_S4C_V_VER);
cp->csta = CST_S4;                                      /* set step 4 */
rq_init_int (cp);                                       /* poke host */
return OK;
}

/* Queue service - invoked when any of the queues (host queue, unit
   queues, response queue) require servicing.  Also invoked during
   initialization to provide some delay to the next step.

   Process at most one item off each unit queue
   If the unit queues were empty, process at most one item off the host queue
   Process at most one item off the response queue

   If all queues are idle, terminate thread
*/

t_stat rq_quesvc (UNIT *uptr)
{
int32 i, cnid;
uint16 pkt = 0;
UNIT *nuptr;
MSC *cp = rq_ctxmap[uptr->cnum];
DEVICE *dptr = rq_devmap[uptr->cnum];
DIB *dibp = (DIB *) dptr->ctxt;

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_quesvc\n");

if (cp->csta < CST_UP) {                                /* still init? */

    sim_debug(DBG_INI, dptr, "CSTA=%d, SAW=0x%X\n", cp->csta, cp->saw);

    switch (cp->csta) {                                 /* controller state? */

    case CST_S1:                                        /* need S1 reply */
        if ((cp->saw & SA_S1H_VL) ||                    /* valid?  (VMS V5.5's */
            RQ_IS_KDM (cp)) {                           /* PUDRIVER clears <15> */
                                                        /* for a KDM70, VMB sets it) */
            if (cp->saw & SA_S1H_WR) {                  /* wrap? */
                cp->sa = cp->saw;                       /* echo data */
                cp->csta = CST_S1_WR;                   /* endless loop */
                }
            else {
                cp->s1dat = cp->saw;                    /* save data */
                dibp->vec = (cp->s1dat & SA_S1H_VEC) << 2; /* get vector */
                cp->sa = SA_S2 | SA_S2C_PT | SA_S2C_EC (cp->s1dat);
                cp->csta = CST_S2;                      /* now in step 2 */
                rq_init_int (cp);                       /* intr if req */
                }
            }                                           /* end if valid */
        break;

    case CST_S1_WR:                                     /* wrap mode */
        cp->sa = cp->saw;                               /* echo data */
        break;

    case CST_S2:                                        /* need S2 reply */
        cp->comm = cp->saw & SA_S2H_CLO;                /* get low addr */
        cp->prgi = cp->saw & SA_S2H_PI;                 /* get purge int */
        cp->sa = SA_S3 | SA_S3C_EC (cp->s1dat);
        cp->csta = CST_S3;                              /* now in step 3 */
        rq_init_int (cp);                               /* intr if req */
        break;

    case CST_S3:                                        /* need S3 reply */
        cp->comm = ((cp->saw & SA_S3H_CHI) << 16) | cp->comm;
        if (cp->saw & SA_S3H_PP) {                      /* purge/poll test? */
            cp->sa = 0;                                 /* put 0 */
            cp->csta = CST_S3_PPA;                      /* wait for 0 write */
            }
        else rq_step4 (cp);                             /* send step 4 */
        break;

    case CST_S3_PPA:                                    /* need purge test */
        if (cp->saw)                                    /* data not zero? */
            rq_fatal (cp, PE_PPF);
        else cp->csta = CST_S3_PPB;                     /* wait for poll */
        break;

    case CST_S4:                                        /* need S4 reply */
        if (cp->saw & SA_S4H_GO) {                      /* go set? */
            sim_debug (DBG_REQ, dptr, "initialization complete\n");
            cp->csta = CST_UP;                          /* we're up */
            cp->sa = 0;                                 /* clear SA */
            sim_activate_after (dptr->units + RQ_TIMER, 1000000);
            if ((cp->saw & SA_S4H_LF)
                && cp->perr) rq_plf (cp, cp->perr);
            cp->perr = 0;
            }
        break;
        }                                               /* end switch */  
                      
    return SCPE_OK;
    }                                                   /* end if */

for (i = 0; i < RQ_NUMDR; i++) {                        /* chk unit q's */
    nuptr = dptr->units + i;                            /* ptr to unit */
    if (nuptr->cpkt || (nuptr->pktq == 0))
        continue;
    pkt = rq_deqh (cp, &nuptr->pktq);                   /* get top of q */
    if (!rq_mscp (cp, pkt, FALSE))                      /* process */
        return SCPE_OK;
    }
if ((pkt == 0) && cp->pip) {                            /* polling? */
    if (!rq_getpkt (cp, &pkt))                          /* get host pkt */
        return SCPE_OK;
    if (pkt) {                                          /* got one? */
        sim_debug (DBG_REQ, dptr, "cmd=%04X(%3s), mod=%04X, unit=%d, bc=%04X%04X, ma=%04X%04X, lbn=%04X%04X\n", 
                cp->pak[pkt].d[CMD_OPC], rq_cmdname[cp->pak[pkt].d[CMD_OPC]&0x3f],
                cp->pak[pkt].d[CMD_MOD], cp->pak[pkt].d[CMD_UN],
                cp->pak[pkt].d[RW_BCH], cp->pak[pkt].d[RW_BCL],
                cp->pak[pkt].d[RW_BAH], cp->pak[pkt].d[RW_BAL],
                cp->pak[pkt].d[RW_LBNH], cp->pak[pkt].d[RW_LBNL]);
        if (GETP (pkt, UQ_HCTC, TYP) != UQ_TYP_SEQ)     /* seq packet? */
            return rq_fatal (cp, PE_PIE);               /* no, term thread */
        cnid = GETP (pkt, UQ_HCTC, CID);                /* get conn ID */
        if (cnid == UQ_CID_MSCP) {                      /* MSCP packet? */
            if (!rq_mscp (cp, pkt, TRUE))               /* proc, q non-seq */
                return SCPE_OK;
            }
        else if (cnid == UQ_CID_DUP) {                  /* DUP packet? */
            rq_putr (cp, pkt, OP_END, 0, ST_CMD | I_OPCD, RSP_LNT, UQ_TYP_SEQ);
            if (!rq_putpkt (cp, pkt, TRUE))             /* ill cmd */
                return SCPE_OK;
            }
#if defined (RQ_KDM)
        else if ((cnid == UQ_CID_TMSCP) && RQ_IS_KDM (cp)) { /* KDM70: TMSCP */
            if (!kdm_tmscp (cp, pkt))                   /* (the tape server) */
                return SCPE_OK;
            }
#endif
        else return rq_fatal (cp, PE_ICI);              /* no, term thread */
        }                                               /* end if pkt */
    else cp->pip = 0;                                   /* discontinue poll */
    }                                                   /* end if pip */
if (cp->rspq) {                                         /* resp q? */
    pkt = rq_deqh (cp, &cp->rspq);                      /* get top of q */
    if (!rq_putpkt (cp, pkt, FALSE))                    /* send to host */
        return SCPE_OK;
    sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_quesvc - rq_putpkt failed - 1\n");
    }                                                   /* end if resp q */
if (pkt)                                                /* more to do? */
    sim_activate (uptr, rq_qtime);
return SCPE_OK;                                         /* done */
}

/* Clock service (roughly once per second) */

t_stat rq_tmrsvc (UNIT *uptr)
{
uint16 i;
UNIT *nuptr;
MSC *cp = rq_ctxmap[uptr->cnum];
DEVICE *dptr = rq_devmap[uptr->cnum];

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_tmrsvc\n");
sim_activate_after (uptr, 1000000);                     /* reactivate */
for (i = 0; i < dptr->numunits - 2; i++) {                        /* poll */
    nuptr = dptr->units + i;
    if ((nuptr->flags & UNIT_ATP) &&                    /* ATN pending? */
        (nuptr->flags & UNIT_ATT) &&                    /* still online? */
        (cp->cflgs & CF_ATN)) {                         /* wanted? */
        if (!rq_una (cp, nuptr->unit_plug))
            return SCPE_OK;
        }
    nuptr->flags = nuptr->flags & ~UNIT_ATP;
    }
if ((cp->hat > 0) && (--cp->hat == 0))                  /* host timeout? */
    rq_fatal (cp, PE_HAT);                              /* fatal err */ 
return SCPE_OK;
}

/* MSCP packet handling */

/* KDM70: the TMSCP server of a KDM70 whose tape device (KDMT ...) is
   disabled: no tape units.  VMS V5.5's PUDRIVER connects to the TMSCP
   server for a KDM70 (MSCP model 27).  Here it answers SET CONTROLLER
   CHARACTERISTICS and ABORT with success and every unit command with
   "unit offline, unknown" (decided by Claude).  The end packet returns
   the command's credit only, so that the MSCP connection's credits are
   not touched.  With the tape device enabled, kdm_tmscp passes the
   packets to the tape server in pdp11_tq.c. */

t_bool rq_tmscp_none (MSC *cp, uint16 pkt)
{
uint16 sts, cmd = GETP (pkt, CMD_OPC, OPC);
uint16 lnt = RSP_LNT;

sim_debug (DBG_REQ, rq_devmap[cp->cnum], "TMSCP cmd=%04X, unit=%d: no tape units\n",
           cmd, cp->pak[pkt].d[CMD_UN]);
switch (cmd) {

    case OP_SCC:                                        /* set ctrl char */
        if (cp->pak[pkt].d[SCC_MSV]) {                  /* (T)MSCP version 0? */
            sts = ST_CMD | I_VRSN;
            cmd = OP_END;
            break;
            }
        sts = ST_SUC;
        cmd = cmd | OP_END;
        cp->pak[pkt].d[SCC_TMO] = RQ_DCTMO;             /* ctrl timeout */
        cp->pak[pkt].d[SCC_VER] = (RQ_HVER_OF (cp) << SCC_VER_V_HVER) |
            (RQ_SVER_OF (cp) << SCC_VER_V_SVER);
        cp->pak[pkt].d[SCC_CIDA] = 0;                   /* ctrl ID */
        cp->pak[pkt].d[SCC_CIDB] = 0;
        cp->pak[pkt].d[SCC_CIDC] = 0;
        cp->pak[pkt].d[SCC_CIDD] = (RQ_CLASS << SCC_CIDD_V_CLS) |
            (ctlr_tab[cp->ctype].model << SCC_CIDD_V_MOD);
        cp->pak[pkt].d[SCC_MBCL] = 0;                   /* max bc */
        cp->pak[pkt].d[SCC_MBCH] = 0;
        lnt = SCC_LNT;
        break;

    case OP_ABO:                                        /* abort: nothing */
    case OP_FLU:                                        /* flush */
        sts = ST_SUC;
        cmd = cmd | OP_END;
        break;

    default:
        if (cmd & OP_END) {                             /* (not a command) */
            sts = ST_CMD | I_OPCD;
            cmd = OP_END;
            break;
            }
        if ((cmd == OP_GUS) && (cp->pak[pkt].d[CMD_MOD] & MD_NXU))
            cp->pak[pkt].d[RSP_UN] = 0;                 /* no next unit */
        sts = ST_OFL;                                   /* offline, unknown unit */
        cmd = cmd | OP_END;
        break;
        }
rq_putr (cp, pkt, cmd, 0, sts, lnt, UQ_TYP_SEQ);
cp->pak[pkt].d[UQ_HCTC] = (cp->pak[pkt].d[UQ_HCTC] & ~(0xFF << UQ_HCTC_V_CID)) |
    (UQ_CID_TMSCP << UQ_HCTC_V_CID);                    /* on the TMSCP connection */
return rq_putpkt (cp, pkt, TRUE);
}

t_bool rq_mscp (MSC *cp, uint16 pkt, t_bool q)
{
uint16 sts, cmd = GETP (pkt, CMD_OPC, OPC);

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_mscp - %s\n", q? "Queue" : "No Queue");

switch (cmd) {

    case OP_ABO:                                        /* abort */
        return rq_abo (cp, pkt, q);

    case OP_AVL:                                        /* avail */
        return rq_avl (cp, pkt, q);

    case OP_FMT:                                        /* format */
        return rq_fmt (cp, pkt, q);

    case OP_GCS:                                        /* get cmd status */
        return rq_gcs (cp, pkt, q);

    case OP_GUS:                                        /* get unit status */
        return rq_gus (cp, pkt, q);

    case OP_ONL:                                        /* online */
        return rq_onl (cp, pkt, q);

    case OP_SCC:                                        /* set ctrl char */
        return rq_scc (cp, pkt, q);

    case OP_SUC:                                        /* set unit char */
        return rq_suc (cp, pkt, q);

    case OP_ACC:                                        /* access */
    case OP_CMP:                                        /* compare */
    case OP_ERS:                                        /* erase */
    case OP_RD:                                         /* read */
    case OP_WR:                                         /* write */
        return rq_rw (cp, pkt, q);

    case OP_CCD:                                        /* nops */
    case OP_DAP:
    case OP_FLU:
        cmd = cmd | OP_END;                             /* set end flag */
        sts = ST_SUC;                                   /* success */
        break;

    default:
        cmd = OP_END;                                   /* set end op */
        sts = ST_CMD | I_OPCD;                          /* ill op */
        break;
        }

rq_putr (cp, pkt, cmd, 0, sts, RSP_LNT, UQ_TYP_SEQ);
return rq_putpkt (cp, pkt, TRUE);
}

/* Abort a command - 1st parameter is ref # of cmd to abort */

t_bool rq_abo (MSC *cp, uint16 pkt, t_bool q)
{
uint16 lu = cp->pak[pkt].d[CMD_UN];                     /* unit # */
uint16 cmd = GETP (pkt, CMD_OPC, OPC);                  /* opcode */
uint32 ref = GETP32 (pkt, ABO_REFL);                    /* cmd ref # */
uint16 tpkt, prv;
UNIT *uptr;
DEVICE *dptr = rq_devmap[cp->cnum];

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_abo\n");

tpkt = 0;                                               /* set no mtch */
if ((uptr = rq_getucb (cp, lu))) {                      /* get unit */
    if (uptr->cpkt &&                                   /* curr pkt? */
        (GETP32 (uptr->cpkt, CMD_REFL) == ref) &&       /* match ref? */
        !(sim_sound_enabled () &&                       /* (realism: an RC25 can */
          (cp->ctype == KLESI_CTYPE))) {                /* only abort queued cmds) */
        tpkt = uptr->cpkt;                              /* save match */
        uptr->cpkt = 0;                                 /* gonzo */
        sim_cancel (uptr);                              /* cancel unit */
        uptr->io_complete = 0;                          /* (its result is lost) */
        sim_activate (dptr->units + RQ_QUEUE, rq_qtime);
        }
    else if (uptr->pktq &&                              /* head of q? */
        (GETP32 (uptr->pktq, CMD_REFL) == ref)) {       /* match ref? */
        tpkt = uptr->pktq;                              /* save match */
        uptr->pktq = cp->pak[tpkt].link;                /* unlink */
        }
    else if ((prv = uptr->pktq)) {                      /* srch pkt q */
        while ((tpkt = cp->pak[prv].link)) {            /* walk list */
            if (GETP32 (tpkt, RSP_REFL) == ref) {       /* match? unlink */
                cp->pak[prv].link = cp->pak[tpkt].link;
                break;
                }
            prv = tpkt;                                 /* no match, next */
            }
        }
    if (tpkt) {                                         /* found target? */
        uint16 tcmd = GETP (tpkt, CMD_OPC, OPC);        /* get opcode */
        rq_putr (cp, tpkt, tcmd | OP_END, 0, ST_ABO, RSP_LNT, UQ_TYP_SEQ);
        if (!rq_putpkt (cp, tpkt, TRUE))
            return ERR;
        }
    }                                                   /* end if unit */
rq_putr (cp, pkt, cmd | OP_END, 0, ST_SUC, ABO_LNT, UQ_TYP_SEQ);
return rq_putpkt (cp, pkt, TRUE);
}

/* Unit available - set unit status to available - defer if q'd cmds */

t_bool rq_avl (MSC *cp, uint16 pkt, t_bool q)
{
uint16 lu = cp->pak[pkt].d[CMD_UN];                     /* unit # */
uint16 cmd = GETP (pkt, CMD_OPC, OPC);                  /* opcode */
uint32 mdf = cp->pak[pkt].d[CMD_MOD];                   /* modifier */
uint16 sts;
UNIT *uptr;

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_avl\n");

if ((uptr = rq_getucb (cp, lu))) {                      /* unit exist? */
    if (q && uptr->cpkt) {                              /* need to queue? */
        rq_enqt (cp, &uptr->pktq, pkt);                 /* do later */
        return OK;
        }
    uptr->flags = uptr->flags & ~UNIT_ONL;              /* not online */
    if ((mdf & MD_SPD) && RQ_RMV (uptr)) {              /* unload of removable device */
        if (sim_sound_enabled () && (GET_DTYPE (uptr->flags) == RX50_DTYPE))
            sim_floppy_motor_off (rq_flp_setup (uptr)); /* realism: RX50 motor off, */
                                                        /* the diskette stays in */
        else if (sim_sound_enabled () && (rq_spindle_owner (uptr) != NULL)) {
            if (rq_avl_spins_down (uptr))               /* realism: RA60, RC25 */
                rq_spin_down (uptr);                    /* spin down, pack stays */
            }
        else {
            sim_disk_unload (uptr);                     /* SIMH/VHD: detaches */
            if (!(uptr->flags & UNIT_ATT)) {            /* gone: end as rq_detach */
                uptr->flags = uptr->flags & ~UNIT_ATP;  /* does (known issue 10) */
                rq_rlz_detach (uptr);
                }
            }
        }
    else if ((mdf & MD_SPD) && sim_sound_enabled () &&  /* realism: fixed RA drive */
             (rq_spindle_owner (uptr) != NULL) &&       /* or the RCF25 of an RC25 */
             rq_avl_spins_down (uptr))                  /* drive: its spindle */
        rq_spin_down (uptr);
    uptr->uf = 0;                                       /* clr flags */
    sts = ST_SUC;                                       /* success */
    }
else sts = ST_OFL;                                      /* offline */
rq_putr (cp, pkt, cmd | OP_END, 0, sts, AVL_LNT, UQ_TYP_SEQ);
return rq_putpkt (cp, pkt, TRUE);
}

/* Get command status - only interested in active xfr cmd */

t_bool rq_gcs (MSC *cp, uint16 pkt, t_bool q)
{
uint16 lu = cp->pak[pkt].d[CMD_UN];                     /* unit # */
uint16 cmd = GETP (pkt, CMD_OPC, OPC);                  /* opcode */
uint32 ref = GETP32 (pkt, GCS_REFL);                    /* ref # */
int32 tpkt;
UNIT *uptr;

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_gcs\n");

if ((uptr = rq_getucb (cp, lu)) &&                      /* valid lu? */
    (tpkt = uptr->cpkt) &&                              /* queued pkt? */
    (GETP32 (tpkt, CMD_REFL) == ref) &&                 /* match ref? */
    (GETP (tpkt, CMD_OPC, OPC) >= OP_ACC)) {            /* rd/wr cmd? */
    cp->pak[pkt].d[GCS_STSL] = cp->pak[tpkt].d[RW_WBCL];
    cp->pak[pkt].d[GCS_STSH] = cp->pak[tpkt].d[RW_WBCH];
    }
else {
    cp->pak[pkt].d[GCS_STSL] = 0;                       /* return 0 */
    cp->pak[pkt].d[GCS_STSH] = 0;
    }
rq_putr (cp, pkt, cmd | OP_END, 0, ST_SUC, GCS_LNT, UQ_TYP_SEQ);
return rq_putpkt (cp, pkt, TRUE);
}

/* Get unit status */

t_bool rq_gus (MSC *cp, uint16 pkt, t_bool q)
{
uint16 lu = cp->pak[pkt].d[CMD_UN];                     /* unit # */
uint16 cmd = GETP (pkt, CMD_OPC, OPC);                  /* opcode */
uint16 dtyp, sts, rbpar;
UNIT *uptr;

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_gus\n");

if (cp->pak[pkt].d[CMD_MOD] & MD_NXU) {                 /* next unit? */
    if (lu > cp->max_plug) {                            /* beyond last unit plug? */
        lu = 0;                                         /* reset to 0 */
        cp->pak[pkt].d[RSP_UN] = lu;
        }
    }
if ((uptr = rq_getucb (cp, lu))) {                      /* unit exist? */
    if (!rq_ready (uptr))                               /* not attached, spun down? */
        sts = ST_OFL | SB_OFL_NV;                       /* offl no vol */
    else if (uptr->flags & UNIT_ONL)                    /* online */
        sts = ST_SUC;
    else sts = ST_AVL;                                  /* avail */
    rq_putr_unit (cp, pkt, uptr, lu, FALSE);            /* fill unit fields */
    dtyp = GET_DTYPE (uptr->flags);                     /* get drive type */
    if (drv_tab[dtyp].rcts)                             /* ctrl bad blk? */
        rbpar = 1;
    else rbpar = 0;                                     /* fill geom, bblk */
    cp->pak[pkt].d[GUS_TRK] = drv_tab[dtyp].sect;
    cp->pak[pkt].d[GUS_GRP] = drv_tab[dtyp].tpg;
    cp->pak[pkt].d[GUS_CYL] = drv_tab[dtyp].gpc;
    cp->pak[pkt].d[GUS_UVER] = 0;
    cp->pak[pkt].d[GUS_RCTS] = drv_tab[dtyp].rcts;
    cp->pak[pkt].d[GUS_RBSC] =
        (rbpar << GUS_RB_V_RBNS) | (rbpar << GUS_RB_V_RCTC);
    }
else sts = ST_OFL;                                      /* offline */
cp->pak[pkt].d[GUS_SHUN] = lu;                          /* shadowing */
cp->pak[pkt].d[GUS_SHST] = 0;
rq_putr (cp, pkt, cmd | OP_END, 0, sts, GUS_LNT_D, UQ_TYP_SEQ);
return rq_putpkt (cp, pkt, TRUE);
}

/* Unit online - defer if q'd commands */

t_bool rq_onl (MSC *cp, uint16 pkt, t_bool q)
{
uint16 lu = cp->pak[pkt].d[CMD_UN];                     /* unit # */
uint16 cmd = GETP (pkt, CMD_OPC, OPC);                  /* opcode */
uint16 sts;
UNIT *uptr;

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_onl\n");

if ((uptr = rq_getucb (cp, lu))) {                      /* unit exist? */
    if (q && uptr->cpkt) {                              /* need to queue? */
        rq_enqt (cp, &uptr->pktq, pkt);                 /* do later */
        return OK;
        }
    if (!rq_ready (uptr))                               /* not attached, spun down? */
        sts = ST_OFL | SB_OFL_NV;                       /* offl no vol */
    else if (uptr->flags & UNIT_ONL)                    /* already online? */
        sts = ST_SUC | SB_SUC_ON;
    else if (sim_disk_isavailable (uptr))
        {                                              /* mark online */
        sts = ST_SUC;
        uptr->flags = uptr->flags | UNIT_ONL;
        rq_setf_unit (cp, pkt, uptr);                   /* hack flags */
        }
    else
        sts = ST_OFL | SB_OFL_NV;                       /* offl no vol */
    rq_putr_unit (cp, pkt, uptr, lu, TRUE);             /* set fields */
    }
else sts = ST_OFL;                                      /* offline */
cp->pak[pkt].d[ONL_SHUN] = lu;                          /* shadowing */
cp->pak[pkt].d[ONL_SHST] = 0;
rq_putr (cp, pkt, cmd | OP_END, 0, sts, ONL_LNT, UQ_TYP_SEQ);
return rq_putpkt (cp, pkt, TRUE);
}

/* Set controller characteristics */

t_bool rq_scc (MSC *cp, uint16 pkt, t_bool q)
{
uint16 sts, cmd;

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_scc\n");

if (cp->pak[pkt].d[SCC_MSV]) {                          /* MSCP ver = 0? */
    sts = ST_CMD | I_VRSN;                              /* no, lose */
    cmd = 0;
    }
else {
    sts = ST_SUC;                                       /* success */
    cmd = GETP (pkt, CMD_OPC, OPC);                     /* get opcode */
    cp->cflgs = (cp->cflgs & CF_RPL) |                  /* hack ctrl flgs */
        cp->pak[pkt].d[SCC_CFL];
    if ((cp->htmo = cp->pak[pkt].d[SCC_TMO]))           /* set timeout */
        cp->htmo = cp->htmo + 2;                        /* if nz, round up */
    cp->pak[pkt].d[SCC_CFL] = cp->cflgs;                /* return flags */
    cp->pak[pkt].d[SCC_TMO] = (sim_sound_enabled () && (cp->ctype == KLESI_CTYPE)) ?
        KLESI_CTMO : RQ_DCTMO;                          /* ctrl timeout (realism: RC25) */
    cp->pak[pkt].d[SCC_VER] = (RQ_HVER_OF (cp) << SCC_VER_V_HVER) |
        (RQ_SVER_OF (cp) << SCC_VER_V_SVER);
    cp->pak[pkt].d[SCC_CIDA] = 0;                       /* ctrl ID */
    cp->pak[pkt].d[SCC_CIDB] = 0;
    cp->pak[pkt].d[SCC_CIDC] = 0;
    cp->pak[pkt].d[SCC_CIDD] = (RQ_CLASS << SCC_CIDD_V_CLS) |
        (ctlr_tab[cp->ctype].model << SCC_CIDD_V_MOD);
    cp->pak[pkt].d[SCC_MBCL] = 0;                       /* max bc */
    cp->pak[pkt].d[SCC_MBCH] = 0;
    }
rq_putr (cp, pkt, cmd | OP_END, 0, sts, SCC_LNT, UQ_TYP_SEQ);
return rq_putpkt (cp, pkt, TRUE);
}
    
/* Set unit characteristics - defer if q'd commands */

t_bool rq_suc (MSC *cp, uint16 pkt, t_bool q)
{
uint16 lu = cp->pak[pkt].d[CMD_UN];                     /* unit # */
uint16 cmd = GETP (pkt, CMD_OPC, OPC);                  /* opcode */
uint16 sts;
UNIT *uptr;

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_suc\n");

if ((uptr = rq_getucb (cp, lu))) {                      /* unit exist? */
    if (q && uptr->cpkt) {                              /* need to queue? */
        rq_enqt (cp, &uptr->pktq, pkt);                 /* do later */
        return OK;
        }
    if ((uptr->flags & UNIT_ATT) == 0)                  /* not attached? */
        sts = ST_OFL | SB_OFL_NV;                       /* offl no vol */
    else {                                              /* avail or onl */
        sts = ST_SUC;
        rq_setf_unit (cp, pkt, uptr);                   /* hack flags */
        }
    rq_putr_unit (cp, pkt, uptr, lu, TRUE);             /* set fields */
    }
else sts = ST_OFL;                                      /* offline */
cp->pak[pkt].d[ONL_SHUN] = lu;                          /* shadowing */
cp->pak[pkt].d[ONL_SHST] = 0;
rq_putr (cp, pkt, cmd | OP_END, 0, sts, SUC_LNT, UQ_TYP_SEQ);
return rq_putpkt (cp, pkt, TRUE);
}

/* Format command - floppies only */

t_bool rq_fmt (MSC *cp, uint16 pkt, t_bool q)
{
uint16 lu = cp->pak[pkt].d[CMD_UN];                     /* unit # */
uint16 cmd = GETP (pkt, CMD_OPC, OPC);                  /* opcode */
uint16 sts;
UNIT *uptr;

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_fmt\n");

if ((uptr = rq_getucb (cp, lu))) {                      /* unit exist? */
    if (q && uptr->cpkt) {                              /* need to queue? */
        rq_enqt (cp, &uptr->pktq, pkt);                 /* do later */
        return OK;
        }
    if (GET_DTYPE (uptr->flags) != RX33_DTYPE)          /* RX33? */
        sts = ST_CMD | I_OPCD;                          /* no, err */
    else if ((cp->pak[pkt].d[FMT_IH] & 0100000) == 0)   /* magic bit set? */
        sts = ST_CMD | I_FMTI;                          /* no, err */
    else if ((uptr->flags & UNIT_ATT) == 0)             /* offline? */
        sts = ST_OFL | SB_OFL_NV;                       /* no vol */
    else if (uptr->flags & UNIT_ONL) {                  /* online? */
        uptr->flags = uptr->flags & ~UNIT_ONL;
        uptr->uf = 0;                                   /* clear flags */
        sts = ST_AVL | SB_AVL_INU;                      /* avail, in use */
        }
    else if (RQ_WPH (uptr))                             /* write prot? */
        sts = ST_WPR | SB_WPR_HW;                       /* can't fmt */
    else sts = ST_SUC;                                  /*** for now ***/
    }
else sts = ST_OFL;                                      /* offline */
rq_putr (cp, pkt, cmd | OP_END, 0, sts, FMT_LNT, UQ_TYP_SEQ);
return rq_putpkt (cp, pkt, TRUE);
}

/* Data transfer commands */

t_bool rq_rw (MSC *cp, uint16 pkt, t_bool q)
{
uint16 lu = cp->pak[pkt].d[CMD_UN];                     /* unit # */
uint16 cmd = GETP (pkt, CMD_OPC, OPC);                  /* opcode */
uint16 sts;
UNIT *uptr;

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_rw(lu=%d, pkt=%d, queue=%s)\n", lu, pkt, q?"yes" : "no");

if ((uptr = rq_getucb (cp, lu))) {                      /* unit exist? */
    if (q && uptr->cpkt) {                              /* need to queue? */
        uint16 tpktq = uptr->pktq;

        sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_rw - queued\n");

        rq_enqt (cp, &tpktq, pkt);                      /* do later */
        uptr->pktq = tpktq;
        return OK;
        }
    sts = rq_rw_valid (cp, pkt, uptr, cmd);             /* validity checks */
    if (sts == 0) {                                     /* ok? */
        uptr->cpkt = pkt;                               /* op in progress */
        cp->pak[pkt].d[RW_WBAL] = cp->pak[pkt].d[RW_BAL];
        cp->pak[pkt].d[RW_WBAH] = cp->pak[pkt].d[RW_BAH];
        cp->pak[pkt].d[RW_WBCL] = cp->pak[pkt].d[RW_BCL];
        cp->pak[pkt].d[RW_WBCH] = cp->pak[pkt].d[RW_BCH];
        cp->pak[pkt].d[RW_WBLL] = cp->pak[pkt].d[RW_LBNL];
        cp->pak[pkt].d[RW_WBLH] = cp->pak[pkt].d[RW_LBNH];
        cp->pak[pkt].d[RW_WMPL] = cp->pak[pkt].d[RW_MAPL];
        cp->pak[pkt].d[RW_WMPH] = cp->pak[pkt].d[RW_MAPH];
        uptr->iostarttime = sim_grtime();
        if (sim_sound_enabled () && (rq_rlz_type (uptr) != NULL)) /* realism: seek, */
            sim_sound_activate_us (uptr,                /* sector times, seek sound */
                rq_rlz_xfer_us (uptr, GETP32 (pkt, RW_LBNL), GETP32 (pkt, RW_BCL)));
        else if (sim_sound_enabled () && (GET_DTYPE (uptr->flags) == RX50_DTYPE))
            sim_sound_activate_us (uptr,                /* realism: RX50 motor, steps, */
                rq_flp_xfer_us (uptr, GETP32 (pkt, RW_LBNL), GETP32 (pkt, RW_BCL)));
        else
            sim_activate (uptr, 0);                     /* activate */
        sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_rw - started\n");
        return OK;                                      /* done */
        }
    }
else sts = ST_OFL;                                      /* offline */
cp->pak[pkt].d[RW_BCL] = cp->pak[pkt].d[RW_BCH] = 0;    /* bad packet */
rq_putr (cp, pkt, cmd | OP_END, 0, sts, RW_LNT_D, UQ_TYP_SEQ);
return rq_putpkt (cp, pkt, TRUE);
}

/* Validity checks */

uint16 rq_rw_valid (MSC *cp, uint16 pkt, UNIT *uptr, uint16 cmd)
{
uint32 dtyp = GET_DTYPE (uptr->flags);                  /* get drive type */
uint32 lbn = GETP32 (pkt, RW_LBNL);                     /* get lbn */
uint32 bc = GETP32 (pkt, RW_BCL);                       /* get byte cnt */
uint32 maxlbn = (uint32)uptr->capac;                    /* get max lbn */

if (!rq_ready (uptr))                                   /* not attached, spun down? */
    return (ST_OFL | SB_OFL_NV);                        /* offl no vol */
if ((uptr->flags & UNIT_ONL) == 0)                      /* not online? */
    return ST_AVL;                                      /* only avail */
if ((cmd != OP_ACC) && (cmd != OP_ERS) &&               /* 'real' xfer */
    (cp->pak[pkt].d[RW_BAL] & 1))                       /* odd address? */
    return (ST_HST | SB_HST_OA);                        /* host buf odd */
if (bc & 1)                                             /* odd byte cnt? */
    return (ST_HST | SB_HST_OC);
if (bc & 0xF0000000)                                    /* 'reasonable' bc? */
    return (ST_CMD | I_BCNT);
/* No separate "reasonable LBN" test (known issue 12): any LBN at or beyond
   maxlbn is caught below (beyond the RCT copy: invalid LBN), and an LBN
   below maxlbn plus at most 2^28 / 512 blocks cannot overflow 32 bits */
if (lbn >= maxlbn) {                                    /* accessing RCT? */
    if (lbn >= (maxlbn + drv_tab[dtyp].rcts))           /* beyond copy 1? */
        return (ST_CMD | I_LBN);                        /* lbn err */
    if (bc != RQ_NUMBY)                                 /* bc must be 512 */
        return (ST_CMD | I_BCNT);
    }
else if ((lbn + ((bc + (RQ_NUMBY - 1)) / RQ_NUMBY)) > maxlbn)
    return (ST_CMD | I_BCNT);                           /* spiral to RCT */
if ((cmd == OP_WR) || (cmd == OP_ERS)) {                /* write op? */
    if (lbn >= maxlbn)                                  /* accessing RCT? */
        return (ST_CMD | I_LBN);                        /* lbn err */
    if (uptr->uf & UF_WPS)                              /* swre wlk? */
        return (ST_WPR | SB_WPR_SW);
    if (RQ_WPH (uptr))                                  /* hwre wlk? */
        return (ST_WPR | SB_WPR_HW);
    }
return 0;                                               /* success! */
}

/* I/O completion callback */

void rq_io_complete (UNIT *uptr, t_stat status)
{
MSC *cp = rq_ctxmap[uptr->cnum];

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_io_complete(status=%d)\n", status);

uptr->io_status = status;
uptr->io_complete = 1;
/* Reschedule for the appropriate delay */
sim_activate_notbefore (uptr, uptr->iostarttime+rq_xtime);
}

/* Map buffer address: TRUE and the physical address in *pba if the map
   entry is valid.  Physical address 0 is a valid result (page frame 0,
   offset 0; e.g. the first page of a VMS crash dump on a KDB50), so it
   is not used as the failure value (it was: a mapped transfer starting
   at physical address 0 never completed, see known issue 184). */

t_bool rq_map_ba (MSC *cp, uint32 ba, uint32 ma, uint32 *pba)
{
#if defined (VM_VAX)                                    /* VAX version */
int32 idx;
uint32 rg;

idx = (VA_GETVPN(ba) << 2);                            /* map register index */
#if defined (RQ_KDB)
if (RQ_IS_NAT (cp)) {                                  /* KDB50, KDM70: map base is */
    if (!kdb_read_pte (ma + idx, &rg))                 /* the physical address of PTEs */
        return FALSE;
    }
else
#endif
rg = ReadL (ma + idx);                                 /* map register */
if (rg & PTE_V) {                                      /* valid? */
    *pba = ((rg & RQ_M_PFN) << VA_N_OFF) | (ba & VA_M_OFF);
    return TRUE;
    }
#endif
return FALSE;
}

/* Read byte buffer from memory */

int32 rq_readb (MSC *cp, uint32 ba, int32 bc, uint32 ma, uint8 *buf)
{
#if defined (VM_VAX)                                    /* VAX version */
int32 lbc, t, tbc = 0;
uint32 pba;

if (ba & RQ_MAPXFER) {                                  /* mapped xfer? */
    while (tbc < bc) {
        if (!rq_map_ba (cp, ba, ma, &pba))                  /* get physical ba */
            return (bc - tbc);
        lbc = 0x200 - (ba & VA_M_OFF);                  /* bc for this tx */
        if (lbc > (bc - tbc)) lbc = (bc - tbc);
        t = RQ_RB (cp, pba, lbc, buf);
        tbc += (lbc - t);                               /* bytes xfer'd so far */
        if (t) return (bc - tbc);                       /* incomplete xfer? */
        ba += lbc;
        buf += lbc;
        }
    return 0;
    }
#endif
return RQ_RB (cp, ba, bc, buf);                         /* unmapped xfer */
}

/* Read word buffer from memory */

int32 rq_readw (MSC *cp, uint32 ba, int32 bc, uint32 ma, uint16 *buf)
{
#if defined (VM_VAX)                                    /* VAX version */
int32 lbc, t, tbc = 0;
uint32 pba;

if (ba & RQ_MAPXFER) {                                  /* mapped xfer? */
    while (tbc < bc) {
        if (!rq_map_ba (cp, ba, ma, &pba))                  /* get physical ba */
            return (bc - tbc);
        lbc = 0x200 - (ba & VA_M_OFF);                  /* bc for this tx */
        if (lbc > (bc - tbc)) lbc = (bc - tbc);
        t = RQ_RW (cp, pba, lbc, buf);
        tbc += (lbc - t);                               /* bytes xfer'd so far */
        if (t) return (bc - tbc);                       /* incomplete xfer? */
        ba += lbc;
        buf += (lbc >> 1);
        }
    return 0;
    }
#endif
return RQ_RW (cp, ba, bc, buf);                         /* unmapped xfer */
}

/* Write word buffer to memory */

int32 rq_writew (MSC *cp, uint32 ba, int32 bc, uint32 ma, uint16 *buf)
{
#if defined (VM_VAX)                                    /* VAX version */
int32 lbc, t, tbc = 0;
uint32 pba;

if (ba & RQ_MAPXFER) {                                  /* mapped xfer? */
    while (tbc < bc) {
        if (!rq_map_ba (cp, ba, ma, &pba))                  /* get physical ba */
            return (bc - tbc);
        lbc = 0x200 - (ba & VA_M_OFF);                  /* bc for this tx */
        if (lbc > (bc - tbc)) lbc = (bc - tbc);
        t = RQ_WW (cp, pba, lbc, buf);
        tbc += (lbc - t);                               /* bytes xfer'd so far */
        if (t) return (bc - tbc);                       /* incomplete xfer? */
        ba += lbc;
        buf += (lbc >> 1);
        }
    return 0;
    }
#endif
return RQ_WW (cp, ba, bc, buf);                        /* unmapped xfer */
}

/* Unit service for data transfer commands */

t_stat rq_svc (UNIT *uptr)
{
MSC *cp = rq_ctxmap[uptr->cnum];
uint32 i, t, tbc, abc, wwc;
uint32 err = 0;
int32 pkt = uptr->cpkt;                                 /* get packet */
uint32 cmd, ba, bc, bl, ma;

if ((cp == NULL) || (pkt == 0))                         /* what??? */
    return STOP_RQ;
cmd = GETP (pkt, CMD_OPC, OPC);                         /* get cmd */
ba = GETP32 (pkt, RW_WBAL);                             /* buf addr */
bc = GETP32 (pkt, RW_WBCL);                             /* byte count */
bl = GETP32 (pkt, RW_WBLL);                             /* block addr */
ma = GETP32 (pkt, RW_WMPL);                             /* block addr */

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_svc(%s,unit=%d, pkt=%d, cmd=%s, lbn=%0X, bc=%0x, phase=%s)\n",
           sim_uname (uptr), uptr->unit_plug, pkt, rq_cmdname[cp->pak[pkt].d[CMD_OPC]&0x3f], bl, bc,
           uptr->io_complete ? "bottom" : "top");

tbc = (bc > RQ_MAXFR)? RQ_MAXFR: bc;                    /* trim cnt to max */

if (!rq_ready (uptr)) {                                 /* not attached, spun down? */
    uptr->io_complete = 0;                              /* (a finished part is lost) */
    rq_rw_end (cp, uptr, 0, ST_OFL | SB_OFL_NV);        /* offl no vol */
    return SCPE_OK;
    }
if (bc == 0) {                                          /* no xfer? */
    rq_rw_end (cp, uptr, 0, ST_SUC);                    /* ok by me... */
    return SCPE_OK;
    }

if ((cmd == OP_ERS) || (cmd == OP_WR)) {                /* write op? */
    if (RQ_WPH (uptr)) {
        uptr->io_complete = 0;                          /* (locked meanwhile) */
        rq_rw_end (cp, uptr, 0, ST_WPR | SB_WPR_HW);
        return SCPE_OK;
        }
    if (uptr->uf & UF_WPS) {
        uptr->io_complete = 0;
        rq_rw_end (cp, uptr, 0, ST_WPR | SB_WPR_SW);
        return SCPE_OK;
        }
    }

if (!uptr->io_complete) { /* Top End (I/O Initiation) Processing */
    if (cmd == OP_ERS) {                                /* erase? */
        wwc = ((tbc + (RQ_NUMBY - 1)) & ~(RQ_NUMBY - 1)) >> 1;
        memset (uptr->rqxb, 0, wwc * sizeof(uint16));   /* clr buf */
        sim_disk_data_trace(uptr, (uint8 *)uptr->rqxb, bl, wwc << 1, "sim_disk_wrsect-ERS", DBG_DAT & rq_devmap[cp->cnum]->dctrl, DBG_REQ);
        err = sim_disk_wrsect_a (uptr, bl, (uint8 *)uptr->rqxb, NULL, (wwc << 1) / RQ_NUMBY, rq_io_complete);
        }

    else if (cmd == OP_WR) {                            /* write? */
        t = rq_readw (cp, ba, tbc, ma, (uint16 *)uptr->rqxb);/* fetch buffer */
        if ((abc = tbc - t)) {                          /* any xfer? */
            wwc = ((abc + (RQ_NUMBY - 1)) & ~(RQ_NUMBY - 1)) >> 1;
            for (i = (abc >> 1); i < wwc; i++)
                ((uint16 *)(uptr->rqxb))[i] = 0;
            sim_disk_data_trace(uptr, (uint8 *)uptr->rqxb, bl, wwc << 1, "sim_disk_wrsect-WR", DBG_DAT & rq_devmap[cp->cnum]->dctrl, DBG_REQ);
            err = sim_disk_wrsect_a (uptr, bl, (uint8 *)uptr->rqxb, NULL, (wwc << 1) / RQ_NUMBY, rq_io_complete);
            }
        else {                                          /* nothing fetched (nxm */
            if (rq_hbe (cp, uptr))                      /* at the first word): */
                rq_rw_end (cp, uptr, EF_LOG, ST_HST | SB_HST_NXM);/* end with */
            return SCPE_OK;                             /* nxm, as the bottom */
            }                                           /* end does (else the */
        }                                               /* command hung, 184) */

    else {  /* OP_RD & OP_CMP */
        err = sim_disk_rdsect_a (uptr, bl, (uint8 *)uptr->rqxb, NULL, (tbc + RQ_NUMBY - 1) / RQ_NUMBY, rq_io_complete);
        }                                               /* end else read */
    return SCPE_OK;                                     /* done for now until callback */    
    }
else { /* Bottom End (After I/O processing) */
    uptr->io_complete = 0;
    err = uptr->io_status;
    if (cmd == OP_ERS) {                                /* erase? */
        }

    else if (cmd == OP_WR) {                            /* write? */
        t = rq_readw (cp, ba, tbc, ma, (uint16 *)uptr->rqxb);/* fetch buffer */
        abc = tbc - t;                                  /* any xfer? */
        if (t) {                                        /* nxm? */
            PUTP32 (pkt, RW_WBCL, bc - abc);            /* adj bc */
            PUTP32 (pkt, RW_WBAL, ba + abc);            /* adj ba */
            if (rq_hbe (cp, uptr))                      /* post err log */
                rq_rw_end (cp, uptr, EF_LOG, ST_HST | SB_HST_NXM);  
            return SCPE_OK;                             /* end else wr */
            }
        }

    else {
        sim_disk_data_trace(uptr, (uint8 *)uptr->rqxb, bl, tbc, "sim_disk_rdsect", DBG_DAT & rq_devmap[cp->cnum]->dctrl, DBG_REQ);
        if ((cmd == OP_RD) && !err) {                   /* read? */
            if ((t = rq_writew (cp, ba, tbc, ma, (uint16 *)uptr->rqxb))) {/* store, nxm? */
                PUTP32 (pkt, RW_WBCL, bc - (tbc - t));  /* adj bc */
                PUTP32 (pkt, RW_WBAL, ba + (tbc - t));  /* adj ba */
                if (rq_hbe (cp, uptr))                  /* post err log */
                    rq_rw_end (cp, uptr, EF_LOG, ST_HST | SB_HST_NXM);      
                return SCPE_OK;
                }
            }
        else if ((cmd == OP_CMP) && !err) {             /* compare? */
            uint8 dby, mby;
            for (i = 0; i < tbc; i++) {                 /* loop */
                if (rq_readb (cp, ba + i, 1, ma, &mby)) {   /* fetch, nxm? */
                    PUTP32 (pkt, RW_WBCL, bc - i);      /* adj bc */
                    PUTP32 (pkt, RW_WBAL, ba + i);      /* adj ba */
                    if (rq_hbe (cp, uptr))              /* post err log */
                        rq_rw_end (cp, uptr, EF_LOG, ST_HST | SB_HST_NXM);
                    return SCPE_OK;
                    }
                dby = (((uint16 *)(uptr->rqxb))[i >> 1] >> ((i & 1)? 8: 0)) & 0xFF;
                if (mby != dby) {                       /* cmp err? */
                    PUTP32 (pkt, RW_WBCL, bc - i);      /* adj bc */
                    rq_rw_end (cp, uptr, 0, ST_CMP);    /* done */
                    return SCPE_OK;                     /* exit */
                    }                                   /* end if */
                }                                       /* end for */
            }                                           /* end else if */
        }                                               /* end else read */
    }                                                   /* end else bottom end */
if (err != 0) {                                         /* error? */
    if (rq_dte (cp, uptr, ST_DRV))                      /* post err log */
        rq_rw_end (cp, uptr, EF_LOG, ST_DRV);           /* if ok, report err */
    sim_disk_perror (uptr, "RQ I/O error");
    sim_disk_clearerr (uptr);
    return SCPE_IOERR;
    }
ba = ba + tbc;                                          /* incr bus addr */
bc = bc - tbc;                                          /* decr byte cnt */
bl = bl + ((tbc + (RQ_NUMBY - 1)) / RQ_NUMBY);          /* incr blk # */
PUTP32 (pkt, RW_WBAL, ba);                              /* update pkt */
PUTP32 (pkt, RW_WBCL, bc);
PUTP32 (pkt, RW_WBLL, bl);
if (bc)                                                 /* more? resched */
    sim_activate (uptr, 0);
else rq_rw_end (cp, uptr, 0, ST_SUC);                   /* done! */
return SCPE_OK;
}

/* Transfer command complete */

t_bool rq_rw_end (MSC *cp, UNIT *uptr, uint16 flg, uint16 sts)
{
uint16 pkt = uptr->cpkt;                                /* packet */
uint16 cmd = GETP (pkt, CMD_OPC, OPC);                  /* get cmd */
uint32 bc = GETP32 (pkt, RW_BCL);                       /* init bc */
uint32 wbc = GETP32 (pkt, RW_WBCL);                     /* work bc */
DEVICE *dptr = rq_devmap[uptr->cnum];

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_rw_end\n");

uptr->cpkt = 0;                                         /* done */
PUTP32 (pkt, RW_BCL, bc - wbc);                         /* bytes processed */
cp->pak[pkt].d[RW_WBAL] = 0;                            /* clear temps */
cp->pak[pkt].d[RW_WBAH] = 0;
cp->pak[pkt].d[RW_WBCL] = 0;
cp->pak[pkt].d[RW_WBCH] = 0;
cp->pak[pkt].d[RW_WBLL] = 0;
cp->pak[pkt].d[RW_WBLH] = 0;
cp->pak[pkt].d[RW_WMPL] = 0;
cp->pak[pkt].d[RW_WMPH] = 0;
rq_putr (cp, pkt, cmd | OP_END, flg, sts, RW_LNT_D, UQ_TYP_SEQ); /* fill pkt */
if (!rq_putpkt (cp, pkt, TRUE))                         /* send pkt */
    return ERR;
if (uptr->pktq)                                         /* more to do? */
    sim_activate (dptr->units + RQ_QUEUE, rq_qtime);    /* activate thread */
return OK;
}

/* Data transfer error log packet */

t_bool rq_dte (MSC *cp, UNIT *uptr, uint16 err)
{
uint16 pkt, tpkt;
uint16 lu, ccyl, csurf, csect;
uint32 dtyp, lbn, t;

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_dte\n");

if ((cp->cflgs & CF_THS) == 0)                          /* logging? */
    return OK;
if (!rq_deqf (cp, &pkt))                                /* get log pkt */
    return ERR;
tpkt = uptr->cpkt;                                      /* rw pkt */
lu = cp->pak[tpkt].d[CMD_UN];                           /* unit # */
lbn = GETP32 (tpkt, RW_WBLL);                           /* recent LBN */
dtyp = GET_DTYPE (uptr->flags);                         /* drv type */
if (drv_tab[dtyp].flgs & RQDF_SDI)                      /* SDI? ovhd @ end */
    t = 0;
else t = (drv_tab[dtyp].xbn + drv_tab[dtyp].dbn) /      /* ovhd cylinders */
    (drv_tab[dtyp].sect * drv_tab[dtyp].surf);
ccyl = (uint16)(t + (lbn / drv_tab[dtyp].cyl));         /* curr real cyl */
t = lbn % drv_tab[dtyp].cyl;                            /* trk relative blk */
csurf = (uint16)(t / drv_tab[dtyp].surf);               /* curr surf */
csect = (uint16)(t % drv_tab[dtyp].surf);               /* curr sect */

cp->pak[pkt].d[ELP_REFL] = cp->pak[tpkt].d[CMD_REFL];   /* copy cmd ref */
cp->pak[pkt].d[ELP_REFH] = cp->pak[tpkt].d[CMD_REFH];
cp->pak[pkt].d[ELP_UN] = lu;                            /* copy unit */
cp->pak[pkt].d[ELP_SEQ] = 0;                            /* clr seq # */
cp->pak[pkt].d[DTE_CIDA] = 0;                           /* ctrl ID */
cp->pak[pkt].d[DTE_CIDB] = 0;
cp->pak[pkt].d[DTE_CIDC] = 0;
cp->pak[pkt].d[DTE_CIDD] = (RQ_CLASS << DTE_CIDD_V_CLS) |
    (ctlr_tab[cp->ctype].model << DTE_CIDD_V_MOD);
cp->pak[pkt].d[DTE_VER] = (RQ_HVER_OF (cp) << DTE_VER_V_HVER) |
    (RQ_SVER_OF (cp) << DTE_VER_V_SVER);
cp->pak[pkt].d[DTE_MLUN] = lu;                          /* MLUN */
cp->pak[pkt].d[DTE_UIDA] = lu;                          /* unit ID */
cp->pak[pkt].d[DTE_UIDB] = 0;
cp->pak[pkt].d[DTE_UIDC] = 0;
cp->pak[pkt].d[DTE_UIDD] = (UID_DISK << DTE_UIDD_V_CLS) |
    (drv_tab[dtyp].mod << DTE_UIDD_V_MOD);
cp->pak[pkt].d[DTE_UVER] = 0;                           /* unit versn */
cp->pak[pkt].d[DTE_SCYL] = ccyl;                        /* cylinder */
cp->pak[pkt].d[DTE_VSNL] = 01234 + lu;                  /* vol ser # */
cp->pak[pkt].d[DTE_VSNH] = 0;
cp->pak[pkt].d[DTE_D1] = 0;
cp->pak[pkt].d[DTE_D2] = csect << DTE_D2_V_SECT;        /* geometry */
cp->pak[pkt].d[DTE_D3] = (ccyl << DTE_D3_V_CYL) |
    (csurf << DTE_D3_V_SURF);
rq_putr (cp, pkt, FM_SDE, LF_SNR, err, DTE_LNT, UQ_TYP_DAT);
return rq_putpkt (cp, pkt, TRUE);
}

/* Host bus error log packet */

t_bool rq_hbe (MSC *cp, UNIT *uptr)
{
uint16 pkt, tpkt;

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_hbe\n");

if ((cp->cflgs & CF_THS) == 0)                          /* logging? */
    return OK;
if (!rq_deqf (cp, &pkt))                                /* get log pkt */
    return ERR;
tpkt = uptr->cpkt;                                      /* rw pkt */
cp->pak[pkt].d[ELP_REFL] = cp->pak[tpkt].d[CMD_REFL];   /* copy cmd ref */
cp->pak[pkt].d[ELP_REFH] = cp->pak[tpkt].d[CMD_REFH];
cp->pak[pkt].d[ELP_UN] = cp->pak[tpkt].d[CMD_UN];       /* copy unit */
cp->pak[pkt].d[ELP_SEQ] = 0;                            /* clr seq # */
cp->pak[pkt].d[HBE_CIDA] = 0;                           /* ctrl ID */
cp->pak[pkt].d[HBE_CIDB] = 0;
cp->pak[pkt].d[HBE_CIDC] = 0;
cp->pak[pkt].d[HBE_CIDD] = (RQ_CLASS << DTE_CIDD_V_CLS) |
    (ctlr_tab[cp->ctype].model << DTE_CIDD_V_MOD);
cp->pak[pkt].d[HBE_VER] = (RQ_HVER_OF (cp) << HBE_VER_V_HVER) | /* versions */
    (RQ_SVER_OF (cp) << HBE_VER_V_SVER);
cp->pak[pkt].d[HBE_RSV] = 0;
cp->pak[pkt].d[HBE_BADL] = cp->pak[tpkt].d[RW_WBAL];    /* bad addr */
cp->pak[pkt].d[HBE_BADH] = cp->pak[tpkt].d[RW_WBAH];
rq_putr (cp, pkt, FM_BAD, LF_SNR, ST_HST | SB_HST_NXM, HBE_LNT, UQ_TYP_DAT);
return rq_putpkt (cp, pkt, TRUE);
}

/* Port last failure error log packet */

t_bool rq_plf (MSC *cp, uint16 err)
{
uint16 pkt;

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_plf\n");

if (!rq_deqf (cp, &pkt))                                /* get log pkt */
    return ERR;
cp->pak[pkt].d[ELP_REFL] = 0;                           /* ref = 0 */
cp->pak[pkt].d[ELP_REFH] = 0;
cp->pak[pkt].d[ELP_UN] = 0;                             /* no unit */
cp->pak[pkt].d[ELP_SEQ] = 0;                            /* no seq */
cp->pak[pkt].d[PLF_CIDA] = 0;                           /* cntl ID */
cp->pak[pkt].d[PLF_CIDB] = 0;
cp->pak[pkt].d[PLF_CIDC] = 0;
cp->pak[pkt].d[PLF_CIDD] = (RQ_CLASS << PLF_CIDD_V_CLS) |
    (ctlr_tab[cp->ctype].model << PLF_CIDD_V_MOD);
cp->pak[pkt].d[PLF_VER] = (RQ_SVER_OF (cp) << PLF_VER_V_SVER) |
    (RQ_HVER_OF (cp) << PLF_VER_V_HVER);
cp->pak[pkt].d[PLF_ERR] = err;
rq_putr (cp, pkt, FM_CNT, LF_SNR, ST_CNT, PLF_LNT, UQ_TYP_DAT);
cp->pak[pkt].d[UQ_HCTC] |= (UQ_CID_DIAG << UQ_HCTC_V_CID);
return rq_putpkt (cp, pkt, TRUE);
}

/* Unit now available attention packet */

t_bool rq_una (MSC *cp, uint16 lu)
{
uint16 pkt;
UNIT *uptr = rq_getucb (cp, lu);

if (uptr == NULL)                                       /* huh? */
    return OK;
sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_una (%s. Unit=%d)\n", sim_uname (uptr), lu);
if (!rq_deqf (cp, &pkt))                                /* get log pkt */
    return ERR;
cp->pak[pkt].d[RSP_REFL] = 0;                           /* ref = 0 */
cp->pak[pkt].d[RSP_REFH] = 0;
cp->pak[pkt].d[RSP_UN] = lu;
cp->pak[pkt].d[RSP_RSV] = 0;
rq_putr_unit (cp, pkt, uptr, lu, FALSE);                /* fill unit fields */
rq_putr (cp, pkt, OP_AVA, 0, 0, UNA_LNT, UQ_TYP_SEQ);   /* fill std fields */
return rq_putpkt (cp, pkt, TRUE);
}

/* List handling

   rq_deqf      -       dequeue head of free list (fatal err if none)
   rq_deqh      -       dequeue head of list
   rq_enqh      -       enqueue at head of list
   rq_enqt      -       enqueue at tail of list
*/

t_bool rq_deqf (MSC *cp, uint16 *pkt)
{
*pkt = 0;
if (cp->freq == 0)                                      /* no free pkts?? */
    return rq_fatal (cp, PE_NSR);
cp->pbsy = cp->pbsy + 1;                                /* cnt busy pkts */
*pkt = cp->freq;                                        /* head of list */
cp->freq = cp->pak[cp->freq].link;                      /* next */
return OK;
}

uint16 rq_deqh (MSC *cp, uint16 *lh)
{
uint16 ptr = *lh;                                        /* head of list */

if (ptr)                                                /* next */
    *lh = cp->pak[ptr].link;
return ptr;
}

void rq_enqh (MSC *cp, uint16 *lh, uint16 pkt)
{
if (pkt == 0)                                           /* any pkt? */
    return;
cp->pak[pkt].link = *lh;                                /* link is old lh */
*lh = pkt;                                              /* pkt is new lh */
return;
}

void rq_enqt (MSC *cp, uint16 *lh, uint16 pkt)
{
if (pkt == 0)                                           /* any pkt? */
    return;
cp->pak[pkt].link = 0;                                  /* it will be tail */
if (*lh == 0)                                           /* if empty, enqh */
    *lh = pkt;
else {
    uint32 ptr = *lh;                                   /* chase to end */
    while (cp->pak[ptr].link)
        ptr = cp->pak[ptr].link;
    cp->pak[ptr].link = pkt;                            /* enq at tail */
    }
return;
}

/* Packet and descriptor handling */

/* Get packet from command ring */

t_bool rq_getpkt (MSC *cp, uint16 *pkt)
{
uint32 addr, desc;

*pkt = 0;
if (!rq_getdesc (cp, &cp->cq, &desc))                   /* get cmd desc */
    return ERR;
if ((desc & UQ_DESC_OWN) == 0) {                        /* none */
    *pkt = 0;                                           /* pkt = 0 */
    return OK;                                          /* no error */
    }
if (!rq_deqf (cp, pkt))                                 /* get cmd pkt */
    return ERR;
cp->hat = 0;                                            /* dsbl hst timer */
addr = RQ_DESC_ADDR (cp, desc);                         /* Q22 or BI addr */
if (RQ_RW (cp, addr + UQ_HDR_OFF, RQ_PKT_SIZE, cp->pak[*pkt].d))
    return rq_fatal (cp, PE_PRE);                       /* read pkt */
return rq_putdesc (cp, &cp->cq, desc);                  /* release desc */
}

/* Put packet to response ring - note the clever hack about credits.
   The controller sends all its credits to the host.  Thereafter, it
   supplies one credit for every response packet sent over.  Simple!
*/

t_bool rq_putpkt (MSC *cp, uint16 pkt, t_bool qt)
{
uint32 addr, desc, lnt, cr;
DEVICE *dptr = rq_devmap[cp->cnum];

if (pkt == 0)                                           /* any packet? */
    return OK;
sim_debug (DBG_REQ, dptr, "rsp=%04X, sts=%04X\n", 
                           cp->pak[pkt].d[RSP_OPF], cp->pak[pkt].d[RSP_STS]);
if (!rq_getdesc (cp, &cp->rq, &desc))                   /* get rsp desc */
    return ERR;
if ((desc & UQ_DESC_OWN) == 0) {                        /* not valid? */
    if (qt)                                             /* normal? q tail */
        rq_enqt (cp, &cp->rspq, pkt);
    else
        rq_enqh (cp, &cp->rspq, pkt);                   /* resp q call */
    sim_activate (dptr->units + RQ_QUEUE, rq_qtime);    /* activate q thrd */
    return OK;
    }
addr = RQ_DESC_ADDR (cp, desc);                         /* Q22 or BI addr */
lnt = cp->pak[pkt].d[UQ_HLNT] - UQ_HDR_OFF;             /* size, with hdr */
if ((GETP (pkt, UQ_HCTC, TYP) == UQ_TYP_SEQ) &&         /* seq packet? */
    (GETP (pkt, CMD_OPC, OPC) & OP_END)) {              /* end packet? */
    if (GETP (pkt, UQ_HCTC, CID) == UQ_CID_TMSCP) {     /* KDM70 TMSCP: the tape */
        if (GETP (pkt, UQ_HCTC, CR) == 0)               /* server's credits, set */
            cp->pak[pkt].d[UQ_HCTC] |= (1 << UQ_HCTC_V_CR); /* by it (else only the */
        }                                               /* command's own credit) */
    else {
        cr = (cp->credits >= 14)? 14: cp->credits;      /* max 14 credits */
        cp->credits = cp->credits - cr;                 /* decr credits */
        cp->pak[pkt].d[UQ_HCTC] |= ((cr + 1) << UQ_HCTC_V_CR);
        }
    }
if (RQ_WW (cp, addr + UQ_HDR_OFF, lnt, cp->pak[pkt].d))
    return rq_fatal (cp, PE_PWE);                       /* write pkt */
rq_enqh (cp, &cp->freq, pkt);                           /* pkt is free */
cp->pbsy = cp->pbsy - 1;                                /* decr busy cnt */
if (cp->pbsy == 0)                                      /* idle? strt hst tmr */
    cp->hat = cp->htmo;
return rq_putdesc (cp, &cp->rq, desc);                  /* release desc */
}

/* Get a descriptor from the host */

t_bool rq_getdesc (MSC *cp, struct uq_ring *ring, uint32 *desc)
{
uint32 addr = ring->ba + ring->idx;
uint16 d[2];

*desc = 0;
if (RQ_RW (cp, addr, 4, d))                             /* fetch desc */
    return rq_fatal (cp, PE_QRE);                       /* err? dead */
*desc = ((uint32) d[0]) | (((uint32) d[1]) << 16);
return OK;
}

/* Return a descriptor to the host, clearing owner bit
   If rings transitions from "empty" to "not empty" or "full" to
   "not full", and interrupt bit was set, interrupt the host.
   Actually, test whether previous ring entry was owned by host.
*/

t_bool rq_putdesc (MSC *cp, struct uq_ring *ring, uint32 desc)
{
uint32 prvd, newd = (desc & ~UQ_DESC_OWN) | UQ_DESC_F;
uint32 prva, addr = ring->ba + ring->idx;
uint16 d[2];

d[0] = newd & 0xFFFF;                                   /* 32b to 16b */
d[1] = (newd >> 16) & 0xFFFF;
if (RQ_WW (cp, addr, 4, d))                             /* store desc */
    return rq_fatal (cp, PE_QWE);                       /* err? dead */
if (desc & UQ_DESC_F) {                                 /* was F set? */
    if (ring->lnt <= 4)                                 /* lnt = 1? intr */
        rq_ring_int (cp, ring);
    else {                                              /* prv desc */
        prva = ring->ba + ((ring->idx - 4) & (ring->lnt - 1));
        if (RQ_RW (cp, prva, 4, d))                     /* read prv */
            return rq_fatal (cp, PE_QRE);
        prvd = ((uint32) d[0]) | (((uint32) d[1]) << 16);
        if (prvd & UQ_DESC_OWN)
            rq_ring_int (cp, ring);
        }
    }
ring->idx = (ring->idx + 4) & (ring->lnt - 1);
return OK;
}

/* Get unit descriptor for logical unit */

UNIT *rq_getucb (MSC *cp, uint16 lu)
{
DEVICE *dptr = rq_devmap[cp->cnum];
uint32 i;

for (i = 0; i < dptr->numunits - 2; i++)
    if ((lu == dptr->units[i].unit_plug) &&
        !(dptr->units[i].flags & UNIT_DIS))
        return &dptr->units[i];
return NULL;
}

/* Hack unit flags */

void rq_setf_unit (MSC *cp, uint16 pkt, UNIT *uptr)
{
uptr->uf = cp->pak[pkt].d[ONL_UFL] & UF_MSK;            /* settable flags */
if ((cp->pak[pkt].d[CMD_MOD] & MD_SWP) &&               /* swre wrp enb? */
    (cp->pak[pkt].d[ONL_UFL] & UF_WPS))                 /* swre wrp on? */
    uptr->uf = uptr->uf | UF_WPS;                       /* simon says... */
return;
}

/* Unit response fields */

void rq_putr_unit (MSC *cp, uint16 pkt, UNIT *uptr, uint16 lu, t_bool all)
{
uint32 dtyp = GET_DTYPE (uptr->flags);                  /* get drive type */
uint32 maxlbn = (uint32)uptr->capac;                    /* get max lbn */

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_putr_unit\n");

cp->pak[pkt].d[ONL_MLUN] = lu;                          /* unit */
cp->pak[pkt].d[ONL_UFL] = (uint16)(uptr->uf | UF_RPL | RQ_WPH (uptr) | RQ_RMV (uptr));
cp->pak[pkt].d[ONL_RSVL] = 0;                           /* reserved */
cp->pak[pkt].d[ONL_RSVH] = 0;
cp->pak[pkt].d[ONL_UIDA] = lu;                          /* UID low */
cp->pak[pkt].d[ONL_UIDB] = 0;
cp->pak[pkt].d[ONL_UIDC] = 0;
cp->pak[pkt].d[ONL_UIDD] = (UID_DISK << ONL_UIDD_V_CLS) |
    (drv_tab[dtyp].mod << ONL_UIDD_V_MOD);              /* UID hi */
PUTP32 (pkt, ONL_MEDL, drv_tab[dtyp].MediaId);          /* media type */
if (all) {                                              /* if long form */
    PUTP32 (pkt, ONL_SIZL, maxlbn);                     /* user LBNs */
    cp->pak[pkt].d[ONL_VSNL] = 01234 + lu;              /* vol serial # */
    cp->pak[pkt].d[ONL_VSNH] = 0;
    }
return;
}

/* UQ_HDR and RSP_OP fields */

void rq_putr (MSC *cp, uint16 pkt, uint16 cmd, uint16 flg,
          uint16 sts, uint16 lnt, uint16 typ)
{
cp->pak[pkt].d[RSP_OPF] = (cmd << RSP_OPF_V_OPC) |      /* set cmd, flg */
    (flg << RSP_OPF_V_FLG);
cp->pak[pkt].d[RSP_STS] = sts;
cp->pak[pkt].d[UQ_HLNT] = lnt;                          /* length */
cp->pak[pkt].d[UQ_HCTC] = (typ << UQ_HCTC_V_TYP) |      /* type, cid */
    (UQ_CID_MSCP << UQ_HCTC_V_CID);                     /* clr credits */
return;
}

/* Post interrupt during init */

void rq_init_int (MSC *cp)
{
if ((cp->s1dat & SA_S1H_IE) &&                          /* int enab & */
    RQ_HAS_VEC (cp))                                    /* vec set? int */
    rq_setint (cp);
return;
}

/* Post interrupt during putpkt - note that NXMs are ignored! */

void rq_ring_int (MSC *cp, struct uq_ring *ring)
{
uint32 iadr = cp->comm + ring->ioff;                    /* addr intr wd */
uint16 flag = 1;

(void)RQ_WW (cp, iadr, 2, &flag);                       /* write flag */
if (RQ_HAS_VEC (cp)) {                                  /* if enb, intr */
    rq_setint (cp);
#if defined (RQ_KDB)
    if (RQ_IS_KDB (cp) && (cp->csta == CST_UP))         /* KDB50: after each ring */
        rq_ip_read (cp->cnum);                          /* interrupt it polls again */
#endif
    }
return;
}

/* Set RQ interrupt */

void rq_setint (MSC *cp)
{
sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_setint\n");

cp->irq = 1;                                            /* set ctrl int */
#if defined (RQ_KDB)
if (RQ_IS_KDB (cp)) {                                   /* KDB50: a BI interrupt */
    kdb_update_int ();
    return;
    }
#endif
#if defined (RQ_KDM)
if (RQ_IS_KDM (cp)) {                                   /* KDM70: an XMI interrupt */
    kdm_update_int (cp);
    return;
    }
#endif
SET_INT (RQ);                                           /* set master int */
return;
}

/* Clear RQ interrupt */

void rq_clrint (MSC *cp)
{
int32 i;
MSC *ncp;

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_clrint\n");

cp->irq = 0;                                            /* clr ctrl int */
#if defined (RQ_KDB)
if (RQ_IS_KDB (cp)) {                                   /* KDB50: a BI interrupt */
    kdb_update_int ();
    return;
    }
#endif
#if defined (RQ_KDM)
if (RQ_IS_KDM (cp)) {                                   /* KDM70: an XMI interrupt */
    kdm_update_int (cp);
    return;
    }
#endif
for (i = 0; i < RQ_NUMCT; i++) {                        /* loop thru ctrls */
    ncp = rq_ctxmap[i];                                 /* get context */
    if (RQ_IS_NAT (ncp))                                /* not on the Unibus */
        continue;
    if (ncp->irq) {                                     /* other interrupt? */
        SET_INT (RQ);                                   /* yes, set master */
        return;
        }
    }
CLR_INT (RQ);                                           /* no, clr master */
return;
}

/* Return interrupt vector */

int32 rq_inta (void)
{
int32 i;
MSC *ncp;
DEVICE *dptr;
DIB *dibp;

for (i = 0; i < RQ_NUMCT; i++) {                        /* loop thru ctrl */
    ncp = rq_ctxmap[i];                                 /* get context */
    if (RQ_IS_NAT (ncp))                                /* not on the Unibus */
        continue;
    if (ncp->irq) {                                     /* ctrl int set? */
        dptr = rq_devmap[i];                            /* get device */
        dibp = (DIB *) dptr->ctxt;                      /* get DIB */
        rq_clrint (ncp);                                /* clear int req */
        return dibp->vec;                               /* return vector */
        }
    }
return 0;                                               /* no intr req */
}

/* Fatal error */

t_bool rq_fatal (MSC *cp, uint16 err)
{
DEVICE *dptr = rq_devmap[cp->cnum];

sim_debug (DBG_TRC, rq_devmap[cp->cnum], "rq_fatal\n");

sim_debug (DBG_REQ, dptr, "fatal err=%X\n", err);
rq_reset (rq_devmap[cp->cnum]);                         /* reset device */
cp->sa = SA_ER | err;                                   /* SA = dead code */
cp->csta = CST_DEAD;                                    /* state = dead */
cp->perr = err;                                         /* save error */
return ERR;
}

/* Set/clear hardware write lock */

t_stat rq_set_wlk (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
uint32 dtyp = GET_DTYPE (uptr->flags);                  /* get drive type */

if ((drv_tab[dtyp].flgs & RQDF_RO) && (val == 0))       /* not on read only */
    return sim_messagef (SCPE_NOFNC, "%s: Can't enable write on Read Only device\n", sim_uname (uptr));
return set_writelock (uptr, val, cptr, desc);
}

/* Show write lock status */

t_stat rq_show_wlk (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
uint32 dtyp = GET_DTYPE (uptr->flags);                  /* get drive type */

if (drv_tab[dtyp].flgs & RQDF_RO)
    fprintf (st, "read only");
else
    show_writelock (st, uptr, val, desc);
return SCPE_OK;
}

/* Set unit type (and capacity if user defined) */

t_stat rq_set_type (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
uint32 cap;
uint32 max = sim_toffset_64? RA8U_EMAXC: RA8U_MAXC;
t_stat r;

if ((val < 0) || ((val != RA8U_DTYPE) && cptr))
    return SCPE_ARG;
if (uptr->flags & UNIT_ATT)
    return SCPE_ALATT;
if (cptr) {
    cap = (uint32) get_uint (cptr, 10, 0xFFFFFFFF, &r);
    if ((sim_switches & SWMASK ('L')) == 0)
        cap = cap * ((sim_switches & SWMASK ('B')) ? 2048 : 1954);
    if ((r != SCPE_OK) || (cap < RA8U_MINC) || (cap > max))
        return SCPE_ARG;
    drv_tab[val].lbn = cap;
    }
if (sim_sound_enabled ()) {                             /* realism: keep to the rules */
    struct rq_usnap *s = rq_snap_take (rq_devmap[uptr->cnum]);

    if (s == NULL)
        return SCPE_MEM;
    uptr->flags = (uptr->flags & ~UNIT_DTYPE) | (val << UNIT_V_DTYPE);
    uptr->capac = (t_addr)drv_tab[val].lbn;
    return rq_rlz_set_type (uptr, s);                   /* (RC25 pairs; undone if refused) */
    }
uptr->flags = (uptr->flags & ~UNIT_DTYPE) | (val << UNIT_V_DTYPE);
uptr->capac = (t_addr)drv_tab[val].lbn;
return SCPE_OK;
}

/* Show unit plug */

t_stat rq_show_plug (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
fprintf (st, "UNIT=%d", uptr->unit_plug);
return SCPE_OK;
}

/* Set unit plug */

t_stat rq_set_plug (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 plug, old;
uint32 i;
t_stat r;
UNIT *holder;
DEVICE *dptr = find_dev_from_unit (uptr);

if (cptr == NULL)
    return sim_messagef (SCPE_ARG, "Must specify UNIT=value\n");
plug = (int32) get_uint (cptr, 10, 0xFFFFFFFF, &r);
if ((r != SCPE_OK) || (plug > 65534))
    return sim_messagef (SCPE_ARG, "Invalid Unit Plug Number: %s\n", cptr);
if (uptr->unit_plug == plug)
    return SCPE_OK;
holder = NULL;
for (i=0; i < dptr->numunits - 2; i++) {
    if (dptr->units[i].unit_plug != plug)
        continue;
    if (!(dptr->units[i].flags & UNIT_DIS))             /* an enabled unit has it */
        return sim_messagef (SCPE_ARG, "Unit Plug %d Already In Use on %s\n", plug, sim_uname (&dptr->units[i]));
    holder = &dptr->units[i];                           /* a disabled unit: it gets */
    }                                                   /* our number (issue 26) */
old = uptr->unit_plug;
if (holder != NULL)
    holder->unit_plug = old;
if (sim_sound_enabled ()) {                             /* realism: RC25 pair numbers */
    r = rq_rlz_set_plug (uptr, (uint32) plug);
    if ((r != SCPE_OK) && (holder != NULL))             /* refused: undo the exchange */
        holder->unit_plug = plug;
    if ((r == SCPE_OK) && (holder != NULL))
        sim_printf ("%s: disabled %s takes unit plug %d\n", sim_uname (uptr), sim_uname (holder), old);
    return r;
    }
uptr->unit_plug = plug;
if (holder != NULL)
    sim_printf ("%s: disabled %s takes unit plug %d\n", sim_uname (uptr), sim_uname (holder), old);
return SCPE_OK;
}

/* Set number of drives */

t_stat rq_set_drives (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
uint32 new_drives;
uint32 i;
t_stat r;
DEVICE *dptr = find_dev_from_unit (uptr);
uint32 old_drives = 0;

if ((cptr == NULL) || (*cptr == '\0'))
    return sim_messagef (SCPE_ARG, "Must specify DRIVES=value\n");
for (i=0; i < dptr->numunits; i++) {
    if (dptr->units[i].flags & UNIT_DISABLE)
        ++old_drives;
    }
new_drives = (int32) get_uint (cptr, 10, RQ_MAXDR, &r);
if ((r != SCPE_OK) || (new_drives > RQ_MAXDR) || (new_drives < RQ_NUMDR))
    return sim_messagef (SCPE_ARG, "Invalid Number of Drives: %s\n", cptr);
if (old_drives == new_drives)
    return SCPE_OK;                         /* Nothing to do */
if (sim_sound_enabled () && (rq_ctxmap[uptr->cnum]->ctype == KLESI_CTYPE) &&
    (new_drives > KLESI_MAX_UNITS))         /* realism: master + slave drive */
    return sim_messagef (SCPE_ARG, "%s: a KLESI connects at most two RC25 drives (%d units)\n",
                         dptr->name, KLESI_MAX_UNITS);
if (sim_sound_enabled () && rq_is_sdi_ctype (rq_eff_ctype (rq_ctxmap[uptr->cnum])) &&
    (new_drives > rq_sdi_ports (rq_eff_ctype (rq_ctxmap[uptr->cnum]))))  /* realism: SDI drive ports */
    return sim_messagef (SCPE_ARG, "%s: a %s connects at most %d drives\n",
                         dptr->name, ctlr_tab[rq_eff_ctype (rq_ctxmap[uptr->cnum])].name,
                         rq_sdi_ports (rq_eff_ctype (rq_ctxmap[uptr->cnum])));
for (i=new_drives; i < old_drives; i++) {
    if (dptr->units[i].flags & UNIT_ATT)
        return sim_messagef (SCPE_ALATT, "Can't change number of drives on %s with %s attached to %s.\n", 
                                         dptr->name, sim_uname (&dptr->units[i]), dptr->units[i].filename);
    }
for (i=old_drives; i < new_drives; i++) {
    dptr->units[i].flags &= ~UNIT_DIS;
    dptr->units[i].flags |= UNIT_DISABLE;
    }
for (i=new_drives; i < old_drives; i++) {
    dptr->units[i].flags |= UNIT_DIS;
    dptr->units[i].flags &= ~UNIT_DISABLE;
    }
return SCPE_OK;
}

/* Show unit type */

t_stat rq_show_type (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
fprintf (st, "%s", drv_tab[GET_DTYPE (uptr->flags)].name);
return SCPE_OK;
}

/* Set controller type */

t_stat rq_set_ctype (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
MSC *cp = rq_ctxmap[uptr->cnum];

if (val < 0)
    return SCPE_ARG;
if (RQ_IS_KDB (cp))                                     /* fixed type */
    return sim_messagef (SCPE_NOFNC, "The KDB is a KDB50; its type cannot be changed\n");
if (RQ_IS_KDM (cp))
    return sim_messagef (SCPE_NOFNC, "%s is a KDM70; its type cannot be changed\n",
                         rq_devmap[cp->cnum]->name);
if (sim_sound_enabled ()) {                             /* realism: units follow */
    t_stat r = rq_rlz_set_ctype (uptr, val);

    if (r == SCPE_OK)
        rq_ctype_auto[uptr->cnum] = FALSE;              /* set by hand */
    return r;
    }
cp->ctype = val;
rq_ctype_auto[uptr->cnum] = FALSE;                      /* set by hand */
return SCPE_OK;
}

/* Show controller type */

t_stat rq_show_ctype (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
MSC *cp = rq_ctxmap[uptr->cnum];
fprintf (st, "%s", ctlr_tab[cp->ctype].name);
return SCPE_OK;
}

/* Device attach */

t_stat rq_attach (UNIT *uptr, CONST char *cptr)
{
MSC *cp = rq_ctxmap[uptr->cnum];
t_stat r;
t_bool dontchangecapac = (uptr->flags & UNIT_NOAUTO);

if (sim_sound_enabled () &&                             /* realism: the rules */
    ((r = rq_rlz_rules (rq_devmap[uptr->cnum], "ATTACH: ")) != SCPE_OK))
    return r;
if (drv_tab[GET_DTYPE (uptr->flags)].flgs & RQDF_RO) {
    sim_switches |= SWMASK ('R');
    dontchangecapac = FALSE;
    }
r = sim_disk_attach_ex (uptr, cptr, RQ_NUMBY, sizeof (uint16), dontchangecapac, DBG_DSK, 
                        drv_tab[GET_DTYPE (uptr->flags)].name, 0, 0, (uptr->flags & UNIT_NOAUTO) ? NULL : drv_types);
if (r != SCPE_OK)
    return r;

if (GET_DTYPE (uptr->flags) == RX50_DTYPE)              /* RX50: diskette in, door closed */
    sim_floppy_insert (rq_flp_setup (uptr));
if (!rq_rlz_attach (uptr))                              /* realism: waits for ONLINE */
    return SCPE_OK;
if ((cp->csta == CST_UP) && sim_disk_isavailable (uptr))
    uptr->flags = uptr->flags | UNIT_ATP;
return SCPE_OK;
}

/* Device detach */

t_stat rq_detach (UNIT *uptr)
{
t_stat r;

if ((uptr->flags & UNIT_ATT) && (GET_DTYPE (uptr->flags) == RX50_DTYPE))
    sim_floppy_remove (rq_flp_setup (uptr));            /* RX50: door opened */

r = sim_disk_detach (uptr);                             /* detach unit */
if (r != SCPE_OK)
    return r;
uptr->flags = uptr->flags & ~(UNIT_ONL | UNIT_ATP);     /* clr onl, atn pend */
uptr->uf = 0;                                           /* clr unit flgs */
rq_rlz_detach (uptr);                                   /* the pack is gone */
return SCPE_OK;
} 

/* Device reset */

t_stat rq_reset (DEVICE *dptr)
{
uint32 i;
int32 j, cidx;
UNIT *uptr;
MSC *cp;
static t_bool plugs_inited = FALSE;
DIB *dibp = (DIB *) dptr->ctxt;

sim_debug (DBG_TRC, dptr, "rq_reset\n");
rq_nat_mod_build ();                                    /* KDB50, KDM70 SET lists */
if (!rq_flp_regs_inited) {                              /* RX50 register defaults, once */
    rq_flp_regs_inited = TRUE;
    sim_floppy_set_defaults (&rq_flp_regs, &sim_flp_rx50);
    }

for (i = 0, cidx = -1; i < RQ_NUMCT; i++) {             /* find ctrl num */
    if (rq_devmap[i] == dptr)
        cidx = i;
    }
if (cidx < 0)                                           /* not found??? */
    return SCPE_IERR;
cp = rq_ctxmap[cidx];                                   /* get context */
cp->cnum = cidx;                                        /* init index */
sim_sound_register_boot_check (dptr, &rq_boot_check);   /* (once) */
if ((cp->ctype == DEFAULT_CTYPE) || rq_ctype_auto[cidx]) {  /* never set by hand: */
    cp->ctype = (UNIBUS    ? UDA50A_CTYPE :         /* the bus's default, at every */
                 MICROVAX1 ? RQDX1_CTYPE : RQDX3_CTYPE);    /* reset (a PDP-11 */
    rq_ctype_auto[cidx] = TRUE;                     /* model change can change the */
    }                                               /* bus: known issue 50) */

sim_sound_register_enable_check (&rq_rlz_enable_check);/* SET REALISM ENABLED rules */
if (!plugs_inited ) {
#if !defined (VM_VAX)
    uint32 u = 0;
#endif
    uint32 d;
    char uname[16];

    plugs_inited  = TRUE;
    for (i = 0; i < RQ_NUMCT; i++) {
        rq_devmap[i]->units[RQ_TIMER].action = &rq_tmrsvc;
        rq_devmap[i]->units[RQ_TIMER].flags = UNIT_IDLE|UNIT_DIS;
        sprintf (uname, "%s-TIMER", rq_devmap[i]->name);
        sim_set_uname (&rq_devmap[i]->units[RQ_TIMER], uname);
        rq_devmap[i]->units[RQ_QUEUE].action = &rq_quesvc;
        rq_devmap[i]->units[RQ_QUEUE].flags = UNIT_DIS;
        sprintf (uname, "%s-QUESVC", rq_devmap[i]->name);
        sim_set_uname (&rq_devmap[i]->units[RQ_QUEUE], uname);
        free (rq_devmap[i]->units[0].uname);    /* We're going to use unit 0 as a template for extended units */
        rq_devmap[i]->units[0].uname = NULL;    /* free the only potentially allocated pointer in the structure */
        for (d = 0; d < rq_devmap[i]->numunits - 2; d++) {
            if (d >= RQ_NUMDR) {
                free (rq_devmap[i]->units[d].uname);    /* Make sure to not lose a populated uname pointer */
                rq_devmap[i]->units[d].uname = NULL;
                rq_devmap[i]->units[d] = rq_devmap[i]->units[0]; /* Overwrite additional unit with unit0 as a template */
                rq_devmap[i]->units[d].flags |= UNIT_DIS;
                rq_devmap[i]->units[d].flags &= ~UNIT_DISABLE;
                }
            if (d < RQ_NUMDR)                           /* initial types (realism rules) */
                rq_dflt_dtype[i][d] = GET_DTYPE (rq_devmap[i]->units[d].flags);
            rq_devmap[i]->units[d].unit_plug = 
#if defined (VM_VAX)
                d;          /* VAX default units */
#else           
                (d < RQ_NUMDR) ? u++ : d;          /* PDP11 unique unit numbers */
#endif
            }
        }
    }

cp->csta = CST_S1;                                      /* init stage 1 */
cp->s1dat = 0;                                          /* no S1 data */
dibp->vec = 0;                                          /* no vector */
cp->comm = 0;                                           /* no comm region */
if (UNIBUS || RQ_IS_NAT (cp))                           /* Unibus, VAXBI or XMI? */
    cp->sa = SA_S1 | SA_S1C_DI | SA_S1C_MP;
else
    cp->sa = SA_S1 | SA_S1C_Q22 | SA_S1C_DI | SA_S1C_MP;/* init SA val */
cp->cflgs = CF_RPL;                                     /* ctrl flgs off */
cp->htmo = RQ_DHTMO;                                    /* default timeout */
cp->hat = cp->htmo;                                     /* default timer */
cp->cq.ba = cp->cq.lnt = cp->cq.idx = 0;                /* clr cmd ring */
cp->rq.ba = cp->rq.lnt = cp->rq.idx = 0;                /* clr rsp ring */
cp->credits = (RQ_NPKTS / 2) - 1;                       /* init credits */
cp->freq = 1;                                           /* init free list */
for (i = 0; i < RQ_NPKTS; i++) {                        /* all pkts free */
    if (i)
        cp->pak[i].link = (i + 1) & RQ_M_NPKTS;
    else cp->pak[i].link = 0;
    for (j = 0; j < RQ_PKT_SIZE_W; j++)
        cp->pak[i].d[j] = 0;
    }
cp->rspq = 0;                                           /* no q'd rsp pkts */
cp->pbsy = 0;                                           /* all pkts free */
cp->pip = 0;                                            /* not polling */
rq_clrint (cp);                                         /* clr intr req */
for (i = 0; i < dptr->numunits; i++) {                  /* init units */
    uptr = &dptr->units[i];
    sim_cancel (uptr);                                  /* clr activity */
    uptr->io_complete = 0;                              /* a cancelled transfer is lost */
    sim_disk_reset (uptr);
    uptr->cnum = cidx;                                  /* set ctrl index */
    uptr->flags = uptr->flags & ~(UNIT_ONL | UNIT_ATP);
    uptr->uf = 0;                                       /* clr unit flags */
    uptr->cpkt = uptr->pktq = 0;                        /* clr pkt q's */
    uptr->rqxb = (uint16 *) realloc (uptr->rqxb, (RQ_MAXFR >> 1) * sizeof (uint16));
    if (uptr->rqxb == NULL)
        return SCPE_MEM;
    }
for (i=cp->max_plug = 0; i < (dptr->numunits - 2); i++)
    if ((0 == (dptr->units[i].flags & UNIT_DIS)) && (dptr->units[i].unit_plug > cp->max_plug))
        cp->max_plug = (uint16)dptr->units[i].unit_plug;
#if defined (RQ_KDM)
if (RQ_IS_KDM (cp))                                     /* KDM70: its tape server */
    tq_kdm_port_reset (cidx - RQ_KDM_CIDX);             /* is reset with the port */
#endif
return auto_config (0, 0);                              /* run autoconfig */
}

/* Device bootstrap */

#if defined (VM_PDP11)

#define BOOT_START      016000                          /* start */
#define BOOT_ENTRY      (BOOT_START + 002)              /* entry */
#define BOOT_UNIT       (BOOT_START + 010)              /* unit number */
#define BOOT_CSR        (BOOT_START + 014)              /* CSR */
#define BOOT_LEN        (sizeof (boot_rom) / sizeof (int16))

static const uint16 boot_rom[] = {

    0042125,                        /* st: "UD" */

                                    /* Four step init process */

    0012706, 0016000,               /*   mov  #st,sp */
    0012700, 0000000,               /*   mov  #unit,r0 */
    0012701, 0172150,               /*   mov  #172150, r1   ; ip addr */
    0012704, 0016162,               /*   mov  #it, r4 */
    0012705, 0004000,               /*   mov  #4000,r5      ; s1 mask */
    0010102,                        /*   mov  r1,r2 */
    0005022,                        /*   clr  (r2)+         ; init */
    0005712,                        /* 10$: tst (r2)        ; err? */
    0100001,                        /*   bpl  20$ */
    0000000,                        /*   halt */
    0030512,                        /* 20$: bit r5,(r2)     ; step set? */
    0001773,                        /*   beq  10$           ; wait */
    0012412,                        /*   mov  (r4)+,(r2)    ; send next */
    0006305,                        /*   asl  r5            ; next mask */
    0100370,                        /*   bpl 10$            ; s4 done? */

                                    /* Send ONL, READ commands */

    0105714,                        /* 30$: tstb    (r4)    ; end tbl? */
    0001434,                        /*   beq  done          ; 0 = yes */
    0012702, 0007000,               /*   mov  #rpkt-4,r2    ; clr pkts */
    0005022,                        /* 40$: clr (r2)+ */
    0020227, 0007204,               /*   cmp  r2,#comm */
    0103774,                        /*   blo  40$ */
    0112437, 0007100,               /*   movb (r4)+,cpkt-4  ; set lnt */
    0110037, 0007110,               /*   movb r0,cpkt+4     ; set unit */
    0112437, 0007114,               /*   movb (r4)+,cpkt+10 ; set op */
    0112437, 0007121,               /*   movb (r4)+,cpkt+15 ; set param */
    0012722, 0007004,               /*   mov  #rpkt,(r2)+   ; rq desc */
    0010522,                        /*   mov  r5,(r2)+      ; rq own */
    0012722, 0007104,               /*   mov  #ckpt,(r2)+   ; cq desc */
    0010512,                        /*   mov  r5,(r2)       ; cq own */
    0024242,                        /*   cmp  -(r2),-(r2)   ; back up */
    0005711,                        /*   tst  (r1)          ; wake ctrl */
    0005712,                        /* 50$: tst (r2)        ; rq own clr? */
    0100776,                        /*   bmi  50$           ; wait */
    0005737, 0007016,               /*   tst  rpkt+12       ; stat ok? */
    0001743,                        /*   beq  30$           ; next cmd */
    0000000,                        /*   halt */

                                    /* Boot block read in, jump to 0 */

    0005011,                        /* done: clr (r1)       ; for M+ */
    0005003,                        /*   clr  r3 */
    0012704, BOOT_START+020,        /*   mov  #st+020,r4 */
    0005005,                        /*   clr  r5 */
    0005007,                        /*   clr  pc */

                                    /* Data */

    0100000,                        /* it: no ints, ring sz = 1 */
    0007204,                        /*    .word comm */
    0000000,                        /*    .word 0 */
    0000001,                        /*    .word 1 */
    0004420,                        /*   .byte 20,11 */
    0020000,                        /*   .byte 0,40 */
    0001041,                        /*   .byte 41,2 */
    0000000
    };

t_stat rq_boot (int32 unitno, DEVICE *dptr)
{
size_t i;
DIB *dibp = (DIB *) dptr->ctxt;
UNIT *uptr = &dptr->units[unitno];

for (i = 0; i < BOOT_LEN; i++)
    WrMemW (BOOT_START + (2 * i), boot_rom[i]);
WrMemW (BOOT_UNIT, (uint16)uptr->unit_plug);
WrMemW (BOOT_CSR, dibp->ba & DMASK);
cpu_set_boot (BOOT_ENTRY);
return SCPE_OK;
}

#else

t_stat rq_boot (int32 unitno, DEVICE *dptr)
{
return SCPE_NOFNC;
}
#endif

/* Special show commands */

void rq_show_ring (FILE *st, struct uq_ring *rp)
{
uint32 i, desc;
uint16 d[2];

#if defined (VM_PDP11)
fprintf (st, "ring, base = %o, index = %d, length = %d\n",
     rp->ba, rp->idx >> 2, rp->lnt >> 2);
#else
fprintf (st, "ring, base = %x, index = %d, length = %d\n",
     rp->ba, rp->idx >> 2, rp->lnt >> 2);
#endif
for (i = 0; i < (rp->lnt >> 2); i++) {
    if (Map_ReadW (rp->ba + (i << 2), 4, d)) {
        fprintf (st, " %3d: non-existent memory\n", i);
        break;
        }
    desc = ((uint32) d[0]) | (((uint32) d[1]) << 16);
#if defined (VM_PDP11)
    fprintf (st, " %3d: %011o\n", i, desc);
#else
    fprintf (st, " %3d: %08x\n", i, desc);
#endif
    }
return;
}

void rq_show_pkt (FILE *st, MSC *cp, int32 pkt)
{
int32 i, j;
uint32 cr = GETP (pkt, UQ_HCTC, CR);
uint32 typ = GETP (pkt, UQ_HCTC, TYP);
uint32 cid = GETP (pkt, UQ_HCTC, CID);

fprintf (st, "packet %d, credits = %d, type = %d, cid = %d\n",
    pkt, cr, typ, cid);
for (i = 0; i < RQ_SH_MAX; i = i + RQ_SH_PPL) {
    fprintf (st, " %2d:", i);
    for (j = i; j < (i + RQ_SH_PPL); j++)
#if defined (VM_PDP11)
    fprintf (st, " %06o", cp->pak[pkt].d[j]);
#else
    fprintf (st, " %04x", cp->pak[pkt].d[j]);
#endif
    fprintf (st, "\n");
    }
return;
}

t_stat rq_show_unitq (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
MSC *cp = rq_ctxmap[uptr->cnum];
DEVICE *dptr = rq_devmap[uptr->cnum];
int32 pkt, u;

u = (int32) (uptr - dptr->units);
if (cp->csta != CST_UP) {
    fprintf (st, "Controller is not initialized\n");
    return SCPE_OK;
    }
if ((uptr->flags & UNIT_ONL) == 0) {
    if (uptr->flags & UNIT_ATT)
        fprintf (st, "Unit %d is available\n", u);
    else fprintf (st, "Unit %d is offline\n", u);
    return SCPE_OK;
    }
if (uptr->cpkt) {
    fprintf (st, "Unit %d current ", u);
    rq_show_pkt (st, cp, uptr->cpkt);
    if ((pkt = uptr->pktq)) {
        do {
            fprintf (st, "Unit %d queued ", u);
            rq_show_pkt (st, cp, pkt);
            } while ((pkt = cp->pak[pkt].link));
        }
    }
else fprintf (st, "Unit %d queues are empty\n", u);
return SCPE_OK;
}

t_stat rq_show_ctrl (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
MSC *cp = rq_ctxmap[uptr->cnum];
DEVICE *dptr = rq_devmap[uptr->cnum];
uint32 i;
int32 pkt;

if (cp->csta != CST_UP) {
    fprintf (st, "Controller is not initialized\n");
    return SCPE_OK;
    }
if (val & RQ_SH_RI) {
    if (cp->pip)
        fprintf (st, "Polling in progress, host timer = %d\n", cp->hat);
    else fprintf (st, "Host timer = %d\n", cp->hat);
    fprintf (st, "Command ");
    rq_show_ring (st, &cp->cq);
    fprintf (st, "Response ");
    rq_show_ring (st, &cp->rq);
    }
if (val & RQ_SH_FR) {
    if ((pkt = cp->freq)) {
        for (i = 0; pkt != 0; i++, pkt = cp->pak[pkt].link) {
            if (i == 0)
                fprintf (st, "Free queue = %d", pkt);
            else if ((i % 16) == 0)
                fprintf (st, ",\n %d", pkt);
            else fprintf (st, ", %d", pkt);
            }
        fprintf (st, "\n");
        }
    else fprintf (st, "Free queue is empty\n");
    }
if (val & RQ_SH_RS) {
    if ((pkt = cp->rspq)) {
        do {
            fprintf (st, "Response ");
            rq_show_pkt (st, cp, pkt);
            } while ((pkt = cp->pak[pkt].link));
        }
    else fprintf (st, "Response queue is empty\n");
    }
if (val & RQ_SH_UN) {
    for (i = 0; i < (dptr->numunits - 2); i++)
        if (0 == (dptr->units[i].flags & UNIT_DIS)) 
            rq_show_unitq (st, &dptr->units[i], 0, desc);
    }
return SCPE_OK;
}

/* Realism mode: the RA drives and the RC25 (see the description at
   rq_spinup_ms) */

/* Unit index within its controller */

static int32 rq_unit_index (UNIT *uptr)
{
return (int32) (uptr - rq_devmap[uptr->cnum]->units);
}

/* The RC25 that an RCF25 belongs to: the unit just before it, if that is
   an RC25 and the RCF25 has an odd unit index.  NULL for anything else. */

static UNIT *rq_rc25_of (UNIT *uptr)
{
int32 u;

if (GET_DTYPE (uptr->flags) != RCF25_DTYPE)
    return NULL;
u = rq_unit_index (uptr);
if (((u & 1) == 0) || (u >= RQ_MAXDR))
    return NULL;
if (GET_DTYPE (rq_devmap[uptr->cnum]->units[u - 1].flags) != RC25_DTYPE)
    return NULL;
return &rq_devmap[uptr->cnum]->units[u - 1];
}

/* The RCF25 that belongs to an RC25 (the unit just after it), NULL if none */

static UNIT *rq_rcf25_of (UNIT *uptr)
{
int32 u;
UNIT *fptr;

if (GET_DTYPE (uptr->flags) != RC25_DTYPE)
    return NULL;
u = rq_unit_index (uptr);
if (((u & 1) != 0) || ((u + 1) >= RQ_MAXDR))
    return NULL;
fptr = &rq_devmap[uptr->cnum]->units[u + 1];
return (rq_rc25_of (fptr) == uptr) ? fptr : NULL;
}

/* The unit that owns the spindle (RUN/STOP button) a unit turns on: the
   unit itself for an RA drive and an RC25 (every type with a realistic
   timing), the RC25 for an RCF25 that belongs to one; NULL for a unit
   without a button (RD/RX/RF and other drives, a lone RCF25). */

static UNIT *rq_spindle_owner (UNIT *uptr)
{
if (GET_DTYPE (uptr->flags) == RCF25_DTYPE)
    return rq_rc25_of (uptr);
return (rq_rlz_type (uptr) != NULL) ? uptr : NULL;
}

/* What ATTACH puts into a drive with a RUN/STOP button, for messages:
   the RC25's cartridge, the RA60's pack, the fixed disk (head disk
   assembly) of the other RA drives */

static const char *rq_medium_name (UNIT *uptr)
{
switch (GET_DTYPE (uptr->flags)) {
    case RC25_DTYPE:
        return "cartridge";
    case RA60_DTYPE:
        return "pack";
    default:
        return "disk";
    }
}

/* The realistic timing of a unit's drive type, NULL if none.  An RCF25
   uses the RC25 entry, whether it belongs to an RC25 or not. */

static RQ_RLZ_TYPE *rq_rlz_type (UNIT *uptr)
{
uint32 dt = GET_DTYPE (uptr->flags);
size_t i;

if (dt == RCF25_DTYPE)
    dt = RC25_DTYPE;
for (i = 0; i < sizeof (rq_rlz_types) / sizeof (rq_rlz_types[0]); i++)
    if (rq_rlz_types[i].dtype == dt)
        return &rq_rlz_types[i];
return NULL;
}

/* The spindle is up to speed: every attached unit on it is available again,
   so the controller sends an "available" attention message (rq_tmrsvc). */

static void rq_on_ready_unit (UNIT *uptr)
{
MSC *cp = rq_ctxmap[uptr->cnum];

if ((uptr->flags & UNIT_ATT) && (cp->csta == CST_UP) && sim_disk_isavailable (uptr))
    uptr->flags = uptr->flags | UNIT_ATP;
}

static void rq_on_ready (UNIT *uptr)
{
UNIT *fptr = rq_rcf25_of (uptr);

sim_debug (DBG_TRC, rq_devmap[uptr->cnum], "%s: %s up to speed\n", sim_uname (uptr),
           drv_tab[GET_DTYPE (uptr->flags)].name);
rq_on_ready_unit (uptr);
if (fptr != NULL)                                       /* RC25: the fixed platter too */
    rq_on_ready_unit (fptr);
}

/* The unit's realism state, allocated on first use; NULL only if out of
   memory or the unit is not part of a controller. */

static RQ_RLZ *rq_rlz_get (UNIT *uptr)
{
uint32 c = uptr->cnum;
int32 u = rq_unit_index (uptr);
RQ_RLZ *rz;

if ((c >= RQ_NUMCT) || (u < 0) || (u >= (RQ_MAXDR + 2)))
    return NULL;
rz = rq_rlz[c][u];
if (rz == NULL) {
    rz = (RQ_RLZ *) calloc (1, sizeof (*rz));
    if (rz == NULL)
        return NULL;
    rq_rlz[c][u] = rz;
    }
return rz;
}

/* The realism state that holds the spindle of a unit's drive, with the
   spindle set up for the drive type (on first use, and again when the
   owner's type was changed meanwhile).  NULL for a unit without a button. */

static RQ_RLZ *rq_rlz_spindle (UNIT *uptr)
{
UNIT *optr = rq_spindle_owner (uptr);
RQ_RLZ_TYPE *ty;
RQ_RLZ *rz;

if ((optr == NULL) || ((ty = rq_rlz_type (optr)) == NULL) ||
    ((rz = rq_rlz_get (optr)) == NULL))
    return NULL;
if (rz->sp.uptr == NULL)                                /* first use */
    sim_spindle_init (&rz->sp, optr, ty->spinup_ms, ty->spindown_ms,
                      &rq_on_ready, NULL, SND_GRP_DISK, RQ_SPIN_GAIN);
if (rz->sp.uptr == NULL)                                /* no spindle slot left */
    return NULL;
if (rz->sp_type != ty) {                                /* (new) type: its times */
    sim_spindle_off (&rz->sp);
    rz->sp.spinup_ms = ty->spinup_ms;
    rz->sp.spindown_ms = ty->spindown_ms;
    rz->sp_type = ty;
    }
return rz;
}

/* The spindle a unit turns on, if it was ever set up (no allocation) */

static SND_SPINDLE *rq_spindle_peek (UNIT *uptr)
{
UNIT *optr = rq_spindle_owner (uptr);
RQ_RLZ *rz;

if ((optr == NULL) || (optr->cnum >= RQ_NUMCT) ||
    ((rz = rq_rlz[optr->cnum][rq_unit_index (optr)]) == NULL) ||
    (rz->sp.uptr == NULL) || (rz->sp_type != rq_rlz_type (optr)))
    return NULL;
return &rz->sp;
}

/* Is the unit ready: attached and its spindle up to speed?  A unit whose
   spindle was never set up (never attached since the start) counts as
   ready if attached, as do units without a button.  An RCF25 needs the
   cartridge of its RC25 in the realism mode; in the normal mode an RCF25
   whose RC25 has no cartridge works as before. */

static t_bool rq_ready (UNIT *uptr)
{
UNIT *optr;
SND_SPINDLE *sp;

if (!(uptr->flags & UNIT_ATT))
    return FALSE;
if ((optr = rq_spindle_owner (uptr)) == NULL)
    return TRUE;
if (optr != uptr) {                                     /* RCF25 of an RC25 */
    if (!(optr->flags & UNIT_ATT))                      /* no cartridge: */
        return !sim_sound_enabled ();                   /* platters stopped (realism) */
    }
if ((sp = rq_spindle_peek (uptr)) == NULL)
    return (optr == uptr) || !sim_sound_enabled ();
return (sim_spindle_state (sp) == SND_SPIN_READY);
}

/* BOOT: what is wrong if the drive is not ready (sim_boot_unit_check) */

static const char *rq_boot_check (UNIT *uptr, char *buf, size_t size)
{
UNIT *optr = rq_spindle_owner (uptr);
SND_SPINDLE *sp = rq_spindle_peek (uptr);

if (!sim_sound_enabled () || rq_ready (uptr))
    return NULL;
if ((optr != NULL) && (optr != uptr) && !(optr->flags & UNIT_ATT)) {
    snprintf (buf, size, "is offline: the RC25 has no cartridge in %s; the boot will wait or fail", sim_uname (optr));
    return buf;
    }
return (sp != NULL) ? sim_spindle_boot_check (sp, buf, size) : NULL;
}

/* A unit loses its online state because its spindle stops or its
   cartridge is gone; a transfer in progress ends with "offline, no
   volume" when it is serviced next (rq_svc). */

static void rq_unit_stopped (UNIT *uptr)
{
uptr->flags = uptr->flags & ~(UNIT_ONL | UNIT_ATP);
uptr->uf = 0;
}

/* Spin a drive down (RUN/STOP button, or AVAILABLE with spin-down in the
   realism mode).  Every unit on the spindle leaves the online state.  The
   pack, disk or cartridge stays attached. */

static void rq_spin_down (UNIT *uptr)
{
RQ_RLZ *rz = rq_rlz_spindle (uptr);
UNIT *optr = rq_spindle_owner (uptr);
UNIT *fptr;
int32 st;

if ((rz == NULL) || (optr == NULL))
    return;
st = sim_spindle_state (&rz->sp);
if ((st == SND_SPIN_STOPPED) || (st == SND_SPIN_DOWN))
    return;
sim_debug (DBG_TRC, rq_devmap[optr->cnum], "%s: %s spin down\n", sim_uname (optr),
           drv_tab[GET_DTYPE (optr->flags)].name);
rq_unit_stopped (optr);
if ((fptr = rq_rcf25_of (optr)) != NULL)                /* RC25: the fixed platter too */
    rq_unit_stopped (fptr);
sim_spindle_stop (&rz->sp);
}

/* AVAILABLE with the spin-down modifier in the realism mode: does it spin
   the drive down?  Always for a unit with a RUN/STOP button: on an RC25
   drive this stops both platters, and the other unit goes offline too,
   as on the real drive (decided 2026-11-07; up to sound patch v12 only if
   the other unit was not online). */

static t_bool rq_avl_spins_down (UNIT *uptr)
{
return (rq_spindle_owner (uptr) != NULL);
}

/* SET RQn ONLINE / OFFLINE: the RUN/STOP button of an RA drive, the Run
   button of the RC25 (on either unit of the drive).  Realism mode at the
   sim> prompt: wait until ready or at rest unless SET -N. */

t_stat rq_set_online (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
UNIT *optr = rq_spindle_owner (uptr);
RQ_RLZ *rz;

if (cptr != NULL)
    return SCPE_ARG;
if (optr == NULL) {
    if (GET_DTYPE (uptr->flags) == RCF25_DTYPE)
        return sim_messagef (SCPE_NOFNC, "%s: this RCF25 belongs to no RC25 (the RC25 must be the unit before it, at an even unit)\n",
                             sim_uname (uptr));
    return sim_messagef (SCPE_NOFNC, "%s: the %s has no RUN/STOP button (only the RA drives and the RC25)\n",
                         sim_uname (uptr), drv_tab[GET_DTYPE (uptr->flags)].name);
    }
if (!(optr->flags & UNIT_ATT)) {
    if (optr != uptr)
        return sim_messagef (SCPE_UNATT, "%s: no cartridge in %s: the RC25 does not start without one\n",
                             sim_uname (uptr), sim_uname (optr));
    return sim_messagef (SCPE_UNATT, "%s: no %s loaded (not attached)\n", sim_uname (uptr),
                         rq_medium_name (uptr));
    }
if ((rz = rq_rlz_spindle (uptr)) == NULL)
    return SCPE_MEM;
if (val) {
    sim_debug (DBG_TRC, rq_devmap[optr->cnum], "%s: %s spin up\n", sim_uname (optr),
               drv_tab[GET_DTYPE (optr->flags)].name);
    sim_spindle_start (&rz->sp);
    }
else
    rq_spin_down (uptr);
if (!(sim_switches & SWMASK ('N')))
    sim_spindle_wait (&rz->sp);                         /* (realism mode, prompt) */
return SCPE_OK;
}

/* SHOW RQn SPINDLE.  MTAB_NMO: SCP adds no line end, so this does. */

t_stat rq_show_spindle (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
UNIT *optr = rq_spindle_owner (uptr);
t_stat r = SCPE_OK;

if (GET_DTYPE (uptr->flags) == RX50_DTYPE) {            /* an RX50 slot */
    UNIT *mate = NULL;
    SND_FLOPPY *f = rq_flp_setup (uptr);

    if (f == NULL)
        return SCPE_MEM;
    rq_rx50_pair (uptr, &mate);
    if (mate != NULL)
        fprintf (st, "RX50 drive with %s (unit numbers %d/%d), this slot: ", sim_uname (mate),
                 (int)((uptr->unit_plug < mate->unit_plug) ? uptr->unit_plug : mate->unit_plug),
                 (int)((uptr->unit_plug < mate->unit_plug) ? mate->unit_plug : uptr->unit_plug));
    else
        fprintf (st, "RX50 drive, one slot used: ");
    return sim_floppy_show (st, f);                     /* (ends the line) */
    }

if (optr == NULL)
    fprintf (st, "fixed disk (no RUN/STOP button)");
else if (!(optr->flags & UNIT_ATT)) {
    if (optr != uptr)                                   /* (normal mode: usable) */
        fprintf (st, sim_sound_enabled () ? "no cartridge in %s, stopped" :
                     "no cartridge in %s (fixed disk usable: realism mode off)", sim_uname (optr));
    else
        fprintf (st, "no %s", rq_medium_name (uptr));
    }
else if (rq_rlz_spindle (uptr) == NULL)
    r = SCPE_MEM;
else {
    if (optr != uptr)
        fprintf (st, "spindle of %s: ", sim_uname (optr));
    r = sim_spindle_show (st, &rq_rlz_spindle (uptr)->sp);
    }
fputc ('\n', st);
return r;
}

/* ATTACH in the realism mode or the normal mode (rq_attach): set up the
   spindle and the actuator.  Returns TRUE if the unit is ready (then the
   controller reports it available). */

static t_bool rq_rlz_attach (UNIT *uptr)
{
RQ_RLZ_TYPE *ty = rq_rlz_type (uptr);
UNIT *optr = rq_spindle_owner (uptr);
RQ_RLZ *rz;

if (ty == NULL)                                         /* no realistic timing */
    return TRUE;
if (sim_sound_enabled ())
    sim_sound_seek_load (ty->smp, ty->snd, ty->snd);
if ((rz = rq_rlz_get (uptr)) != NULL)                   /* a lone RCF25: own actuator */
    rz->cyl = 0;
if (optr == NULL)                                       /* lone RCF25: no button */
    return TRUE;
if (optr != uptr)                                       /* RCF25 of an RC25: */
    return rq_ready (uptr);                             /* as the spindle is */
if ((rz = rq_rlz_spindle (uptr)) == NULL)
    return TRUE;
rz->cyl = 0;                                            /* heads at home */
if (sim_sound_enabled ()) {                             /* realism: pack loaded, */
    sim_spindle_load (&rz->sp, ty->snd, ty->snd);
    sim_spindle_off (&rz->sp);                          /* waits for SET RQn ONLINE */
    return FALSE;
    }
sim_spindle_ready (&rz->sp);                            /* normal: spins up at once */
return TRUE;
}

/* DETACH: the pack or cartridge is gone.  The spindle stops at once; on
   an RC25 drive the fixed platter stops too (realism mode). */

static void rq_rlz_detach (UNIT *uptr)
{
SND_SPINDLE *sp;
UNIT *fptr;

if (rq_spindle_owner (uptr) != uptr)                    /* no button or an RCF25 */
    return;
if ((sp = rq_spindle_peek (uptr)) != NULL)
    sim_spindle_off (sp);
if (sim_sound_enabled () && ((fptr = rq_rcf25_of (uptr)) != NULL))
    rq_unit_stopped (fptr);
}

/* Seek curve t(d) = a + b * d^e (us): the exponent is fitted (bisection)
   so that the curve goes through the track-to-track, the average (at a
   third of the stroke) and the maximum seek time. */

static double rq_seek_us (RQ_RLZ_TYPE *ty, int32 dist)
{
if (!ty->fitted) {
    double d = (double) (ty->cyl - 1);
    double want = (ty->avg_ms - ty->t2t_ms) / (ty->max_ms - ty->t2t_ms);
    double lo = 0.2, hi = 1.5, e = 0.69;
    int32 i;

    for (i = 0; i < 60; i++) {                          /* ratio falls with e */
        e = (lo + hi) / 2.0;
        if (((pow (d / 3.0, e) - 1.0) / (pow (d, e) - 1.0)) > want)
            lo = e;
        else
            hi = e;
        }
    ty->cb = (ty->max_ms - ty->t2t_ms) / (pow (d, e) - 1.0);
    ty->ca = ty->t2t_ms - ty->cb;
    ty->ea = e;
    ty->fitted = TRUE;
    }
if (dist <= 0)
    return 0.0;
return (ty->ca + ty->cb * pow ((double) dist, ty->ea)) * 1000.0;
}

/* Realistic time of a transfer command (us): seek from the current
   cylinder of the drive's actuator (with its sound), rotational latency,
   one sector slot per block and the time to go on to each next track.
   Updates the current cylinder.  The units of an RC25 drive share the
   actuator; both platters have the same geometry. */

static double rq_rlz_xfer_us (UNIT *uptr, uint32 lbn, uint32 bc)
{
RQ_RLZ_TYPE *ty = rq_rlz_type (uptr);
UNIT *optr = rq_spindle_owner (uptr);
RQ_RLZ *rz = rq_rlz_get ((optr != NULL) ? optr : uptr);
uint32 nblk = (bc + RQ_NUMBY - 1) / RQ_NUMBY;
uint32 lpc, t0, t1;
double rev_us;
int32 c0, c1, from, dist, cls;
double us;

if ((rz == NULL) || (ty == NULL))
    return 0.0;
lpc = ty->sect * ty->surf;                              /* blocks per cylinder */
rev_us = 60000000.0 / ty->rpm;
if (nblk == 0)
    nblk = 1;
c0 = (int32) (lbn / lpc);                               /* first and last cylinder */
c1 = (int32) ((lbn + nblk - 1) / lpc);
from = rz->cyl;
dist = abs (c0 - from);
us = rq_seek_us (ty, dist);
cls = sim_sound_seek (ty->smp, dist, *ty->seek_s, *ty->seek_m, FALSE, SND_GRP_DISK, RQ_SEEK_GAIN);
if (cls >= 0)
    sim_debug (DBG_TRC, rq_devmap[uptr->cnum], "%s: %s seek sound %s (%d cylinders)\n",
               sim_uname (uptr), ty->name, (cls == 0) ? "short" : ((cls == 1) ? "medium" : "long"), dist);
rq_rand_state = rq_rand_state * 1103515245u + 12345u;   /* latency 0 .. one rev */
us += fmod ((double) (rq_rand_state >> 8), rev_us);
us += (double) nblk * rev_us / ty->slots;               /* sector slots */
if (ty->next_trk_ms > 0.0) {                            /* per track crossed */
    t0 = lbn / ty->sect;
    t1 = (lbn + nblk - 1) / ty->sect;
    us += (double) (t1 - t0) * ty->next_trk_ms * 1000.0;
    }
else                                                    /* per cylinder crossed */
    us += (double) (c1 - c0) * ty->t2t_ms * 1000.0;
rz->cyl = c1;
if (us < 100.0)
    us = 100.0;
sim_debug (DBG_TRC, rq_devmap[uptr->cnum], "%s: %s LBN %u, %u blocks: from cylinder %d, cylinders %d-%d, %.0f us\n",
           sim_uname (uptr), ty->name, lbn, nblk, from, c0, c1, us);
return us;
}

/* RX50 (realism mode)

   Pairs: two enabled RX50 units of a controller with consecutive unit
   numbers (PLUG, SET RQn UNIT=) are the two slots of one RX50 drive, as
   DUA1 and DUA2 on a MicroVAX II.  Pairing goes from the lowest unit
   number up, so RX50s with numbers 1, 2, 3 make a drive 1/2 and a drive
   whose second slot is not configured (3).  Returns TRUE if uptr is the
   first slot of its drive (it owns the motor and the carriage) and sets
   *mate to the other slot or NULL. */

static t_bool rq_rx50_pair (UNIT *uptr, UNIT **mate)
{
DEVICE *dptr = rq_devmap[uptr->cnum];
int32 n = (int32) dptr->numunits - 2;
int32 u;
int32 done[RQ_MAXDR];
int32 nd = 0, i;

*mate = NULL;
for (;;) {                                              /* lowest unpaired RX50 number */
    UNIT *lo = NULL, *nx = NULL;

    for (u = 0; u < n; u++) {
        UNIT *xptr = &dptr->units[u];
        t_bool used = FALSE;

        if (!rq_unit_enabled (xptr) || (GET_DTYPE (xptr->flags) != RX50_DTYPE))
            continue;
        for (i = 0; i < nd; i++)
            used = used || (done[i] == (int32) xptr->unit_plug);
        if (!used && ((lo == NULL) || (xptr->unit_plug < lo->unit_plug)))
            lo = xptr;
        }
    if (lo == NULL)
        return TRUE;                                    /* (not an enabled RX50) */
    for (u = 0; u < n; u++) {                           /* the next number an RX50? */
        UNIT *xptr = &dptr->units[u];

        if (rq_unit_enabled (xptr) && (GET_DTYPE (xptr->flags) == RX50_DTYPE) &&
            (xptr->unit_plug == lo->unit_plug + 1))
            nx = xptr;
        }
    if ((lo == uptr) || (nx == uptr)) {
        *mate = (lo == uptr) ? nx : lo;
        return (lo == uptr);
        }
    if (nd + 2 > RQ_MAXDR)
        return TRUE;
    done[nd++] = (int32) lo->unit_plug;
    if (nx != NULL)
        done[nd++] = (int32) nx->unit_plug;
    }
}

/* The diskette slot's mechanics, set up and joined to its drive */

static SND_FLOPPY *rq_flp_setup (UNIT *uptr)
{
RQ_RLZ *rz = rq_rlz_get (uptr);
UNIT *mate;
t_bool first;

if (rz == NULL)
    return NULL;
if (rz->flp.uptr == NULL) {
    if (!rq_flp_regs_inited) {
        rq_flp_regs_inited = TRUE;
        sim_floppy_set_defaults (&rq_flp_regs, &sim_flp_rx50);
        }
    sim_floppy_init (&rz->flp, uptr, &sim_flp_rx50, &rq_flp_regs, SND_GRP_DISK, 1.0);
    }
first = rq_rx50_pair (uptr, &mate);
if (!first && (mate != NULL)) {
    RQ_RLZ *mz = rq_rlz_get (mate);

    if ((mz != NULL) && (mz->flp.uptr == NULL))
        sim_floppy_init (&mz->flp, mate, &sim_flp_rx50, &rq_flp_regs, SND_GRP_DISK, 1.0);
    sim_floppy_share (&rz->flp, (mz != NULL) ? &mz->flp : NULL);
    }
else
    sim_floppy_share (&rz->flp, NULL);
return &rz->flp;
}

/* Physical place of an RX50 logical block, as the RQDX controllers (and
   RT-11's DZ handler, VMS's DUDRIVER for the PRO) map it: logical track
   lbn / 10 is physical track + 1, the last ten blocks on physical track
   0; within a track a 2:1 interleave (blocks 0-4 on sectors 1, 3, 5, 7,
   9, blocks 5-9 on 2, 4, 6, 8, 10) and a skew of two sectors per track.
   Returns the physical track, *sec the 0-based sector. */

static int32 rq_rx50_place (uint32 lbn, int32 *sec)
{
int32 ltrk = (int32) (lbn / RX50_SECT);
int32 c = (int32) (lbn % RX50_SECT);
int32 s = (c < 5) ? (2 * c) : (2 * (c - 5) + 1);

*sec = (s + 2 * ltrk) % RX50_SECT;
return (ltrk + 1) % RX50_CYL;
}

/* Realistic time of an RX50 transfer (us): the motor started if it was
   off (0.5 s), the head of the other slot unloaded (the drive selects one
   side), steps to the track (6 ms each; one carriage for both slots), the
   head loaded and settled (30 ms), then block by block the sector coming
   round under the head (300 rpm, 10 sectors), one step to each next
   track.  The command end restarts the head unload and motor-off timers. */

static double rq_flp_xfer_us (UNIT *uptr, uint32 lbn, uint32 bc)
{
SND_FLOPPY *f = rq_flp_setup (uptr);
UNIT *mate;
uint32 nblk = (bc + RQ_NUMBY - 1) / RQ_NUMBY;
uint32 b;
int32 trk, sec, cur = -1, from;
double t, tm;

if (f == NULL)
    return 0.0;
if (nblk == 0)
    nblk = 1;
(void) rq_rx50_pair (uptr, &mate);
if (mate != NULL) {                                     /* one side at a time */
    RQ_RLZ *mz = rq_rlz_get (mate);

    if ((mz != NULL) && (mz->flp.uptr != NULL))
        sim_floppy_unload (&mz->flp);
    }
from = sim_floppy_track (f);
tm = sim_floppy_motor (f);                              /* motor on, time to speed */
t = 0.0;
for (b = 0; (b < nblk) && ((lbn + b) < RX50_LBN); b++) {
    trk = rq_rx50_place (lbn + b, &sec);
    if (trk != cur) {                                   /* steps, head load, settle */
        t += sim_floppy_seek (f, trk, TRUE);
        cur = trk;
        if (t < tm)                                     /* (the steps go on while */
            t = tm;                                     /* the motor runs up) */
        }
    t = sim_floppy_rotate (f, t, sec, 1);
    }
sim_floppy_end (f, t);
if (t < 100.0)
    t = 100.0;
sim_debug (DBG_TRC, rq_devmap[uptr->cnum], "%s: RX50 LBN %u, %u blocks: track %d -> %d, %.2f ms\n",
           sim_uname (uptr), lbn, nblk, from, cur, t / 1000.0);
return t;
}

/* Realism mode: configuration rules ("as realistic as possible")

   With SET REALISM ENABLED the RQ controllers must look like real ones:
   - RC25 drives only on a KLESI controller (the RC25's bus adapter), and a
     KLESI only connects RC25 drives: a master and at most one slave, i.e.
     at most 4 enabled units, all RC25 or RCF25;
   - an RC25 drive is always a pair: the RC25 (cartridge) at an even unit,
     its RCF25 (fixed platter) at the next unit;
   - the unit select plug of the drive numbers the pair: the RC25 has an
     even unit number (PLUG, SET RQn UNIT=), the RCF25 that number + 1;
   - SDI drives (the RA drives; also the ESE20/5x and the user-sized RA8U,
     which SIMH marks as SDI drives) only on an SDI controller: UDA50,
     UDA50A or KDA50 (Ulli, 2026-11-10);
   - an SDI controller has four drive ports: at most 4 enabled units;
   - an SDI controller only on its bus: the UDA50 and UDA50A on the
     Unibus, the KDA50 on the Qbus (Ulli, 2026-11-10; a PDP-11 is checked
     with the bus of its current CPU model);
   - RX50 drives only on an RX50 controller: RQDX1 (also the RQDX2),
     RQDX3, RQDX4 (Qbus) or RUX50 (Unibus), and a RUX50 only connects RX50
     drives (Ulli, 2026-11-11).  No bus rule for them: a PDP-11 keeps the
     RQDX3 chosen at start-up for the default (Qbus) CPU after SET CPU
     11/70 (known issues 50), so a bus rule would refuse every Unibus
     PDP-11 configuration.  SET REALISM ENABLED and SET RQ <other controller
     type> disable RX50 units on the other controllers (with a message)
     instead of refusing, so the default Unibus configuration (UDA50A with
     an RX50 at RQ3) keeps working; SET RQ RUX50 makes the units 0-3 RX50
     units (two drives) and disables the others, SET RQ <other type> on a
     RUX50 gives its units their initial drive types back.
   SET REALISM ENABLED refuses a configuration that breaks a rule
   (rq_rlz_enable_check, registered with sim_sound).  While sound is
   enabled, SET RQ <controller type>, SET RQn <drive type>, SET RQn UNIT=,
   SET RQ DRIVES= and ATTACH keep to the rules:
   - SET RQ KLESI sets units 0/1 and 2/3 to RC25/RCF25 (unit numbers as
     pairs) and disables the units from 4 on;
   - SET RQ <other type> on a KLESI sets the RC25/RCF25 units back to the
     unit's initial drive type, and so does SET RQ <type without SDI> for
     the SDI drive units; SET RQ UDA50, UDA50A or KDA50 disables the units
     from 4 on;
   - SET RQn RC25 also sets the next unit to RCF25 (SET RQn RCF25: the unit
     before it to RC25), SET RQn UNIT=m also renumbers the other unit of
     the pair;
   - anything else that breaks a rule is refused, with the unit's settings
     unchanged.
   Without the realism mode none of this applies (quick setups as before). */

static t_bool rq_unit_enabled (UNIT *uptr)
{
return ((uptr->flags & UNIT_DIS) == 0);
}

static t_bool rq_is_rc25_type (uint32 dt)
{
return ((dt == RC25_DTYPE) || (dt == RCF25_DTYPE));
}

/* An SDI drive (RA drives, ESE, RA8U): needs an SDI controller */

static t_bool rq_is_sdi_type (uint32 dt)
{
return ((drv_tab[dt].flgs & RQDF_SDI) != 0);
}

/* The controller type in effect (DEFAULT is resolved at reset; before
   that, the type reset will choose) */

static int32 rq_eff_ctype (MSC *cp)
{
if (cp->ctype != DEFAULT_CTYPE)
    return cp->ctype;
return (UNIBUS ? UDA50A_CTYPE : (MICROVAX1 ? RQDX1_CTYPE : RQDX3_CTYPE));
}

/* An RX50 controller: RQDX1/RQDX2, RQDX3, RQDX4 (Qbus), RUX50 (Unibus) */

static t_bool rq_is_rx50_ctype (int32 ct)
{
return ((ct == RQDX1_CTYPE) || (ct == RQDX3_CTYPE) || (ct == RQDX4_CTYPE) || (ct == RUX50_CTYPE));
}

static t_bool rq_is_sdi_ctype (int32 ct);

/* Realism mode: units a controller cannot have are disabled, with a
   message (SET REALISM ENABLED, SET RQ <controller type>):
   - RX50 units on a controller that is not an RX50 controller;
   - non-SDI drives (RD, RX33, RF, ...) on an SDI controller (UDA50,
     UDA50A, KDA50, KDB50), which only connects SDI drives (Ulli,
     2026-11-16: known issues case 68).  The default RD54 units of the
     Unibus VAXen's UDA50A are disabled this way.
   An attached one is left alone (the rules then refuse). */

static void rq_rlz_rx50_disable (DEVICE *dptr, int32 ctype, const char *prefix)
{
int32 n = (int32) dptr->numunits - 2;
int32 u;
const char *art = ((ctlr_tab[ctype].name[0] == 'U') || (ctlr_tab[ctype].name[0] == 'K')) ? "" : "n";

if (dptr->flags & DEV_DIS)
    return;
for (u = 0; u < n; u++) {
    UNIT *xptr = &dptr->units[u];
    uint32 dt = GET_DTYPE (xptr->flags);

    if (!rq_unit_enabled (xptr) || (xptr->flags & UNIT_ATT) || !(xptr->flags & UNIT_DISABLE))
        continue;
    if ((dt == RX50_DTYPE) && !rq_is_rx50_ctype (ctype)) {
        xptr->flags = xptr->flags | UNIT_DIS;
        if (prefix != NULL)                     /* (NULL: quietly, dry run) */
            sim_printf ("%s%s disabled: an RX50 needs an RQDX1, RQDX3, RQDX4 or RUX50 controller, %s is a%s %s\n",
                        prefix, sim_uname (xptr), dptr->name, art, ctlr_tab[ctype].name);
        }
    else if (rq_is_sdi_ctype (ctype) && !rq_is_sdi_type (dt)) {
        xptr->flags = xptr->flags | UNIT_DIS;
        if (prefix != NULL)
            sim_printf ("%s%s disabled: a%s %s only connects SDI drives (RA family, ESE), %s is an %s\n",
                        prefix, sim_uname (xptr), art, ctlr_tab[ctype].name, sim_uname (xptr),
                        drv_tab[dt].name);
        }
    }
}

/* An SDI controller: UDA50, UDA50A (Unibus), KDA50 (Qbus), KDB50 (VAXBI),
   KDM70 (XMI); the KDM70 has eight drive ports, the others four */

static t_bool rq_is_sdi_ctype (int32 ct)
{
return ((ct == UDA50_CTYPE) || (ct == UDA50A_CTYPE) || (ct == KDA50_CTYPE) ||
        (ct == KDB50_CTYPE) || (ct == KDM70_CTYPE));
}

static int32 rq_sdi_ports (int32 ct)
{
return (ct == KDM70_CTYPE) ? KDM70_MAX_UNITS : SDI_MAX_UNITS;
}

/* Check the rules for one controller.  Returns SCPE_OK, or prints the
   first rule broken (with the prefix) and returns SCPE_ARG. */

static t_stat rq_rlz_rules (DEVICE *dptr, const char *prefix)
{
MSC *cp = rq_ctxmap[dptr->units[0].cnum];
t_bool klesi = (cp->ctype == KLESI_CTYPE);
t_bool sdi = rq_is_sdi_ctype (rq_eff_ctype (cp));
t_bool rx50c = rq_is_rx50_ctype (rq_eff_ctype (cp));
t_bool rux50 = (rq_eff_ctype (cp) == RUX50_CTYPE);
int32 n = (int32) dptr->numunits - 2;
int32 u, n_en = 0;

if (dptr->flags & DEV_DIS)
    return SCPE_OK;
if ((rq_eff_ctype (cp) == KDA50_CTYPE) && UNIBUS)      /* SDI controller on its bus */
    return sim_messagef (SCPE_ARG, "%s%s: the KDA50 is a Qbus controller: on the Unibus use a UDA50 or UDA50A (SET %s UDA50A)\n",
                         prefix, dptr->name, dptr->name);
if (((rq_eff_ctype (cp) == UDA50_CTYPE) || (rq_eff_ctype (cp) == UDA50A_CTYPE)) && !UNIBUS)
    return sim_messagef (SCPE_ARG, "%s%s: the %s is a Unibus controller: on the Qbus use a KDA50 (SET %s KDA50)\n",
                         prefix, dptr->name, ctlr_tab[rq_eff_ctype (cp)].name, dptr->name);
for (u = 0; u < n; u++) {
    UNIT *uptr = &dptr->units[u];
    uint32 dt = GET_DTYPE (uptr->flags);

    if (!rq_unit_enabled (uptr))
        continue;
    n_en = n_en + 1;
    if (klesi && !rq_is_rc25_type (dt))
        return sim_messagef (SCPE_ARG, "%s%s: a KLESI only connects RC25 drives, %s is an %s\n",
                             prefix, dptr->name, sim_uname (uptr), drv_tab[dt].name);
    if (!klesi && rq_is_rc25_type (dt))
        return sim_messagef (SCPE_ARG, "%s%s: an %s needs a KLESI controller (SET %s KLESI)\n",
                             prefix, sim_uname (uptr), drv_tab[dt].name, dptr->name);
    if (!sdi && rq_is_sdi_type (dt))
        return sim_messagef (SCPE_ARG, "%s%s: an %s is an SDI drive: it needs a UDA50, UDA50A, KDA50, KDB50 or KDM70 controller (SET %s KDA50)\n",
                             prefix, sim_uname (uptr), drv_tab[dt].name, dptr->name);
    if (!rx50c && (dt == RX50_DTYPE))
        return sim_messagef (SCPE_ARG, "%s%s: an RX50 needs an RQDX1, RQDX3, RQDX4 (Qbus) or RUX50 (Unibus) controller\n",
                             prefix, sim_uname (uptr));
    if (sdi && !rq_is_sdi_type (dt))                    /* SDI controller: SDI drives only */
        return sim_messagef (SCPE_ARG, "%s%s: a %s only connects SDI drives (RA family, ESE), %s is an %s\n",
                             prefix, dptr->name, ctlr_tab[rq_eff_ctype (cp)].name, sim_uname (uptr),
                             drv_tab[dt].name);
    if (rux50 && (dt != RX50_DTYPE))
        return sim_messagef (SCPE_ARG, "%s%s: a RUX50 only connects RX50 drives, %s is an %s\n",
                             prefix, dptr->name, sim_uname (uptr), drv_tab[dt].name);
    }
for (u = 0; u < n; u++) {                               /* (types first, then the pairs) */
    UNIT *uptr = &dptr->units[u];
    uint32 dt = GET_DTYPE (uptr->flags);
    UNIT *pptr;

    if (!rq_unit_enabled (uptr))
        continue;
    if (dt == RC25_DTYPE) {
        if (u & 1)
            return sim_messagef (SCPE_ARG, "%s%s: the RC25 (cartridge) must be at an even unit\n",
                                 prefix, sim_uname (uptr));
        pptr = ((u + 1) < n) ? &dptr->units[u + 1] : NULL;
        if ((pptr == NULL) || !rq_unit_enabled (pptr) || (GET_DTYPE (pptr->flags) != RCF25_DTYPE))
            return sim_messagef (SCPE_ARG, "%s%s: an RC25 drive is a pair: the RCF25 (fixed platter) must follow at %s%d\n",
                                 prefix, sim_uname (uptr), dptr->name, u + 1);
        if ((uptr->unit_plug & 1) || (pptr->unit_plug != (uptr->unit_plug + 1)))
            return sim_messagef (SCPE_ARG, "%s%s/%s: an RC25 drive has an even/odd pair of unit numbers (UNIT=%d/%d)\n",
                                 prefix, sim_uname (uptr), sim_uname (pptr), uptr->unit_plug, pptr->unit_plug);
        }
    if (dt == RCF25_DTYPE) {
        pptr = (u > 0) ? &dptr->units[u - 1] : NULL;
        if (((u & 1) == 0) || (pptr == NULL) || !rq_unit_enabled (pptr) ||
            (GET_DTYPE (pptr->flags) != RC25_DTYPE))
            return sim_messagef (SCPE_ARG, "%s%s: an RC25 drive is a pair: the RCF25 (fixed platter) must follow its RC25 (cartridge) at an even unit\n",
                                 prefix, sim_uname (uptr));
        }
    }
if (klesi && (n_en > KLESI_MAX_UNITS))
    return sim_messagef (SCPE_ARG, "%s%s: a KLESI connects at most two RC25 drives (%d units), %d units are enabled\n",
                         prefix, dptr->name, KLESI_MAX_UNITS, n_en);
if (sdi && (n_en > rq_sdi_ports (rq_eff_ctype (cp))))
    return sim_messagef (SCPE_ARG, "%s%s: a %s connects at most %d drives, %d units are enabled\n",
                         prefix, dptr->name, ctlr_tab[rq_eff_ctype (cp)].name,
                         rq_sdi_ports (rq_eff_ctype (cp)), n_en);
return SCPE_OK;
}

/* A snapshot of a controller's unit settings (flags, capacity, unit
   number), so that a SET that would break a rule can be undone */

typedef struct rq_usnap {
    uint32      flags;
    t_addr      capac;
    uint32      plug;
    } RQ_USNAP;

static RQ_USNAP *rq_snap_take (DEVICE *dptr)
{
int32 n = (int32) dptr->numunits - 2;
RQ_USNAP *s = (RQ_USNAP *) calloc ((size_t) n, sizeof (*s));
int32 u;

if (s != NULL)
    for (u = 0; u < n; u++) {
        s[u].flags = dptr->units[u].flags;
        s[u].capac = dptr->units[u].capac;
        s[u].plug = dptr->units[u].unit_plug;
        }
return s;
}

static void rq_snap_restore (DEVICE *dptr, RQ_USNAP *s)
{
int32 n = (int32) dptr->numunits - 2;
int32 u;

for (u = 0; u < n; u++) {
    dptr->units[u].flags = s[u].flags;
    dptr->units[u].capac = s[u].capac;
    dptr->units[u].unit_plug = s[u].plug;
    }
}

/* SET REALISM ENABLED: every RQ controller must keep to the rules.  The
   units that do not fit their controller (RX50s off the RQDX/RUX50,
   non-SDI drives on SDI controllers) are disabled first.  In the dry run
   (apply FALSE, sim_sound.h) this happens quietly on snapshots that are
   restored, so only a broken rule is printed and nothing changes. */

static t_stat rq_rlz_enable_check (t_bool apply)
{
RQ_USNAP *snap[RQ_NUMCT];
int32 i;
t_stat r = SCPE_OK;

for (i = 0; i < RQ_NUMCT; i++)
    snap[i] = apply ? NULL : rq_snap_take (rq_devmap[i]);
for (i = 0; i < RQ_NUMCT; i++)                          /* RX50s on other controllers: off */
    rq_rlz_rx50_disable (rq_devmap[i], rq_eff_ctype (rq_ctxmap[rq_devmap[i]->units[0].cnum]),
                         apply ? "SET REALISM ENABLED: " : NULL);
for (i = 0; (i < RQ_NUMCT) && (r == SCPE_OK); i++)
    r = rq_rlz_rules (rq_devmap[i], "SET REALISM ENABLED: ");
for (i = 0; i < RQ_NUMCT; i++)                          /* dry run: undo */
    if (snap[i] != NULL) {
        rq_snap_restore (rq_devmap[i], snap[i]);
        free (snap[i]);
        }
return r;
}

/* After a change made with a snapshot: keep it if the rules hold, else
   undo it.  Frees the snapshot. */

static t_stat rq_snap_check (DEVICE *dptr, RQ_USNAP *s)
{
t_stat r = rq_rlz_rules (dptr, "");

if (r != SCPE_OK)
    rq_snap_restore (dptr, s);
free (s);
return r;
}

/* Set a unit's drive type (not attached) */

static void rq_put_dtype (UNIT *uptr, uint32 dt)
{
uptr->flags = (uptr->flags & ~UNIT_DTYPE) | (dt << UNIT_V_DTYPE);
uptr->capac = (t_addr) drv_tab[dt].lbn;
}

/* Is a unit number free on the controller (apart from the units given)? */

static t_bool rq_plug_free (DEVICE *dptr, uint32 plug, UNIT *a, UNIT *b)
{
int32 n = (int32) dptr->numunits - 2;
int32 u;

for (u = 0; u < n; u++)
    if ((&dptr->units[u] != a) && (&dptr->units[u] != b) &&
        (dptr->units[u].unit_plug == plug))
        return FALSE;
return TRUE;
}

/* Give a pair the unit numbers p (even) and p + 1, if they are free */

static t_stat rq_pair_plugs (DEVICE *dptr, UNIT *rptr, UNIT *fptr, uint32 p)
{
if ((p & 1) || (p >= 65534) || !rq_plug_free (dptr, p, rptr, fptr) || !rq_plug_free (dptr, p + 1, rptr, fptr))
    return sim_messagef (SCPE_ARG, "%s/%s: unit numbers %u/%u for the RC25 drive are not free\n",
                         sim_uname (rptr), sim_uname (fptr), p, p + 1);
rptr->unit_plug = p;
fptr->unit_plug = p + 1;
return SCPE_OK;
}

/* SET RQn <drive type> in the realism mode: an RC25 or RCF25 brings its
   other half along (unless that unit is attached).  Called by
   rq_set_type after the type of uptr was set; s is the snapshot from
   before. */

static t_stat rq_rlz_set_type (UNIT *uptr, RQ_USNAP *s)
{
DEVICE *dptr = rq_devmap[uptr->cnum];
int32 u = rq_unit_index (uptr);
int32 n = (int32) dptr->numunits - 2;
uint32 dt = GET_DTYPE (uptr->flags);
UNIT *rptr = NULL, *fptr = NULL;
t_stat r;

if ((dt == RC25_DTYPE) && ((u & 1) == 0) && ((u + 1) < n)) {
    rptr = uptr;
    fptr = &dptr->units[u + 1];
    }
else if ((dt == RCF25_DTYPE) && (u & 1)) {
    rptr = &dptr->units[u - 1];
    fptr = uptr;
    }
if (rptr != NULL) {
    UNIT *other = (rptr == uptr) ? fptr : rptr;
    uint32 odt = (other == fptr) ? RCF25_DTYPE : RC25_DTYPE;

    if (GET_DTYPE (other->flags) != odt) {
        if (other->flags & UNIT_ATT) {
            rq_snap_restore (dptr, s);
            free (s);
            return sim_messagef (SCPE_ALATT, "%s: the other half of the RC25 drive, %s, is attached as an %s\n",
                                 sim_uname (uptr), sim_uname (other), drv_tab[GET_DTYPE (other->flags)].name);
            }
        rq_put_dtype (other, odt);
        }
    other->flags = other->flags & ~UNIT_DIS;
    if (((rptr->unit_plug & 1) || (fptr->unit_plug != rptr->unit_plug + 1)) &&
        ((r = rq_pair_plugs (dptr, rptr, fptr, rptr->unit_plug & ~1)) != SCPE_OK) &&
        ((r = rq_pair_plugs (dptr, rptr, fptr, (uint32) u & ~1)) != SCPE_OK)) {
        rq_snap_restore (dptr, s);
        free (s);
        return r;
        }
    }
return rq_snap_check (dptr, s);
}

/* SET RQ <controller type> in the realism mode (rq_set_ctype, before the
   type is changed): to a KLESI, units 0-3 become two RC25 drives and the
   units from 4 on are disabled; from a KLESI to another type, the RC25
   and RCF25 units get their initial drive types back; to a type without
   SDI, so do the SDI drive units; to an SDI controller (UDA50, UDA50A,
   KDA50), the units from 4 on are disabled.  Refused while a unit that
   would change is attached. */

static t_stat rq_rlz_set_ctype (UNIT *uptr, int32 newtype)
{
MSC *cp = rq_ctxmap[uptr->cnum];
DEVICE *dptr = rq_devmap[uptr->cnum];
int32 n = (int32) dptr->numunits - 2;
int32 u, oldtype = cp->ctype;
t_bool sdi = rq_is_sdi_ctype (newtype);
RQ_USNAP *s;
t_stat r;

if (newtype == cp->ctype)
    return SCPE_OK;
for (u = 0; u < n; u++) {                               /* nothing attached that changes */
    UNIT *xptr = &dptr->units[u];
    uint32 dt = GET_DTYPE (xptr->flags);
    t_bool changes = (newtype == KLESI_CTYPE) ?
        ((u >= KLESI_MAX_UNITS) || !rq_is_rc25_type (dt)) :
        ((newtype == RUX50_CTYPE) ?
         (((u >= 4) && rq_unit_enabled (xptr)) || (dt != RX50_DTYPE)) :
         (rq_is_rc25_type (dt) || (!sdi && rq_is_sdi_type (dt)) ||
          (sdi && (u >= SDI_MAX_UNITS) && rq_unit_enabled (xptr)) ||
          ((oldtype == RUX50_CTYPE) && (dt == RX50_DTYPE)) ||
          (!rq_is_rx50_ctype (newtype) && (dt == RX50_DTYPE) && rq_unit_enabled (xptr))));

    if ((xptr->flags & UNIT_ATT) && changes)
        return sim_messagef (SCPE_ALATT, "%s: %s is attached and would have to change\n",
                             dptr->name, sim_uname (xptr));
    }
if ((s = rq_snap_take (dptr)) == NULL)
    return SCPE_MEM;
if (newtype == KLESI_CTYPE) {
    for (u = 0; u < n; u++) {
        UNIT *xptr = &dptr->units[u];

        if (u >= KLESI_MAX_UNITS) {
            if (xptr->flags & UNIT_DISABLE)
                xptr->flags = xptr->flags | UNIT_DIS;
            continue;
            }
        xptr->flags = xptr->flags & ~UNIT_DIS;
        if (!(xptr->flags & UNIT_ATT))
            rq_put_dtype (xptr, (u & 1) ? RCF25_DTYPE : RC25_DTYPE);
        }
    for (u = 0; u + 1 < KLESI_MAX_UNITS; u += 2) {
        UNIT *rptr = &dptr->units[u], *fptr = &dptr->units[u + 1];

        if (((rptr->unit_plug & 1) == 0) && (fptr->unit_plug == rptr->unit_plug + 1))
            continue;                                   /* already a pair */
        if (((r = rq_pair_plugs (dptr, rptr, fptr, rptr->unit_plug & ~1)) != SCPE_OK) &&
            ((r = rq_pair_plugs (dptr, rptr, fptr, (uint32) u)) != SCPE_OK)) {
            rq_snap_restore (dptr, s);
            free (s);
            return r;
            }
        }
    }
else if (newtype == RUX50_CTYPE) {                      /* RUX50: two RX50 drives */
    for (u = 0; u < n; u++) {
        UNIT *xptr = &dptr->units[u];

        if (u >= 4) {
            if (xptr->flags & UNIT_DISABLE)
                xptr->flags = xptr->flags | UNIT_DIS;
            continue;
            }
        xptr->flags = xptr->flags & ~UNIT_DIS;
        if (!(xptr->flags & UNIT_ATT))
            rq_put_dtype (xptr, RX50_DTYPE);
        }
    }
else
    for (u = 0; u < n; u++) {
        UNIT *xptr = &dptr->units[u];
        uint32 dt = GET_DTYPE (xptr->flags);

        if (sdi && (u >= rq_sdi_ports (newtype))) {     /* SDI: its drive ports */
            if (xptr->flags & UNIT_DISABLE)
                xptr->flags = xptr->flags | UNIT_DIS;
            continue;
            }
        if (rq_is_rc25_type (dt) || (!sdi && rq_is_sdi_type (dt)) ||
            ((oldtype == RUX50_CTYPE) && (dt == RX50_DTYPE))) { /* (from a RUX50: initial types) */
            uint32 ndt = (u < RQ_NUMDR) ? rq_dflt_dtype[uptr->cnum][u] : rq_dflt_dtype[uptr->cnum][0];

            if (!sdi && rq_is_sdi_type (ndt))           /* initial type also SDI */
                ndt = RD54_DTYPE;
            rq_put_dtype (xptr, ndt);
            }
        }
rq_rlz_rx50_disable (dptr, newtype, "");               /* RX50s on another type: off */
cp->ctype = newtype;
r = rq_rlz_rules (dptr, "");
if (r != SCPE_OK) {
    rq_snap_restore (dptr, s);
    cp->ctype = oldtype;
    }
free (s);
return r;
}

/* SET RQn UNIT=m in the realism mode (rq_set_plug, uniqueness already
   checked): the other half of an RC25 drive gets m + 1 or m - 1 */

static t_stat rq_rlz_set_plug (UNIT *uptr, uint32 plug)
{
DEVICE *dptr = rq_devmap[uptr->cnum];
uint32 dt = GET_DTYPE (uptr->flags);
int32 u = rq_unit_index (uptr);
RQ_USNAP *s;
t_stat r;

if (!rq_is_rc25_type (dt)) {
    uptr->unit_plug = plug;
    return SCPE_OK;
    }
if ((plug & 1) != (uint32) (dt == RCF25_DTYPE))
    return sim_messagef (SCPE_ARG, "%s: the %s needs an %s unit number\n", sim_uname (uptr),
                         drv_tab[dt].name, (dt == RC25_DTYPE) ? "even" : "odd");
if ((s = rq_snap_take (dptr)) == NULL)
    return SCPE_MEM;
if ((dt == RC25_DTYPE) && ((u + 1) < (int32) dptr->numunits - 2))
    r = rq_pair_plugs (dptr, uptr, &dptr->units[u + 1], plug);
else if ((dt == RCF25_DTYPE) && (u > 0))
    r = rq_pair_plugs (dptr, &dptr->units[u - 1], uptr, plug - 1);
else {
    uptr->unit_plug = plug;
    r = SCPE_OK;
    }
if (r != SCPE_OK) {
    free (s);
    return r;
    }
return rq_snap_check (dptr, s);
}

/* Build the native controllers' SET/SHOW lists (once) */

static void rq_nat_mod_build (void)
{
#if defined (RQ_KDB) || defined (RQ_KDM)
static t_bool built = FALSE;
uint32 i, nb = 0, nm = 0;
const MTAB *e;

if (built)
    return;
built = TRUE;
for (i = 0; i < RQ_NMOD; i++) {
    MTAB m = rq_mod[i];

    e = &rq_mod[i];
    if (e->valid == &rq_set_ctype)                      /* fixed controller type */
        continue;
    if ((e->valid == &rq_set_type) && !rq_is_sdi_type (e->match))
        continue;                                       /* SDI drives only */
    if (e->valid == &rq_set_online)                     /* (no RC25) */
        m.help = (e->match ? "RA RUN/STOP button: spin the drive up" :
                             "RA RUN/STOP button: spin the drive down");
    if (e->disp == &rq_show_spindle)
        m.help = "Display the RA spindle state";
#if defined (RQ_KDB)
    if (e->valid == &kdb_set_node)
        m.help = "VAXBI node number (0-15, default 4)";
    if ((e->disp == &rq_show_addr) && e->pstring)
        m.help = "Bus address (the VAXBI node)";
    rq_kdb_mod[nb++] = m;
#endif
#if defined (RQ_KDM)
    if ((e->mstring != NULL) && (strcmp (e->mstring, "BI=b") == 0))
        continue;                                       /* (an XMI node) */
    if (e->valid == &kdb_set_node)
        m.help = "XMI node of the processor module (1-D, default B for KDM; the SI module takes the next slot)";
    if ((e->disp == &rq_show_addr) && e->pstring)
        m.help = "Bus address (the XMI node)";
    rq_kdm_mod[nm++] = m;
#endif
    }
#endif
}

t_stat rq_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
#if defined (RQ_KDB)
if (dptr == &kdb_dev) {
    fprintf (st, "KDB50 VAXBI MSCP Disk Controller (KDB)\n\n");
    fprintf (st, "The KDB50 is the disk controller of a real VAX 8200/8300: a VAXBI node with\n");
    fprintf (st, "four SDI drives (KDB0-KDB3, RA81 by default).  It is enabled by default at\n");
    fprintf (st, "BI node 4; the UDA50 behind the Unibus adapter (RQ) remains available as\n");
    fprintf (st, "the alternative.  Its type cannot be changed.\n\n");
    fprintf (st, "   sim> SET KDB NODE=3       (another free BI node, 0-15)\n");
    fprintf (st, "   sim> ATTACH KDB0 vms.dsk\n");
    fprintf (st, "   sim> BOOT KDB0\n\n");
    fprintf (st, "BOOT KDBn starts VMB with the BI disk adapter boot code (R0 = 33) and the\n");
    fprintf (st, "KDB50's node in R1.  VMS names the disks DUAn, or DUBn when the UDA50's\n");
    fprintf (st, "port is configured first.  After its node reset VMS (PUDRIVER) waits about\n");
    fprintf (st, "20 seconds for the KDB50's self-test before it uses the controller.\n\n");
    rq_help_nat (st, dptr, uptr, flag, cptr);
    return SCPE_OK;
    }
#endif
#if defined (RQ_KDM)
if (RQ_IS_KDM (rq_ctxmap[dptr->units->cnum])) {
    kdm_help_intro (st);
    rq_help_nat (st, dptr, uptr, flag, cptr);
    return SCPE_OK;
    }
#endif
    {
    fprintf (st, "%s (%s)\n\n", rq_description (dptr), dptr->name);
    fprintf (st, "The simulator implements four MSCP disk controllers, RQ, RQB, RQC, RQD.\n");
    fprintf (st, "Initially, RQB, RQC, and RQD are disabled.  Each RQ controller simulates\n");
    fprintf (st, "an MSCP disk controller with four drives.  The MSCP controller type can be\n");
    fprintf (st, "specified as one of RQDX1, RQDX3, RQDX4, KDA50, UDA50, UDA50A, KRQ50,\n");
    fprintf (st, "KRU50, KLESI or RUX50.\n");
    }
fprintf (st, "RQ options include the ability to set units write enabled or write locked,\n");
fprintf (st, "and to set the drive type to one of many disk types:\n");
fprint_set_help (st, dptr);
fprintf (st, "set RQn RAUSER{=n}        Set disk type to RA82 with n MB's\n");
fprintf (st, "                          (1MB is 1000000 bytes)\n");
fprintf (st, "set -L RQn RAUSER{=n}     Set disk type to RA82 with n LBN's\n\n");
fprintf (st, "set -B RQn RAUSER{=n}     Set disk type to RA82 with n MB's\n");
fprintf (st, "                          (1MB is 2048 512 byte sectors)\n\n");
fprintf (st, "The type options can be used only when a unit is not attached to a file.\n");
fprintf (st, "RAUSER is a \"user specified\" disk; the user can specify the size of the\n");
fprintf (st, "disk in either MB (1000000 bytes) or logical block numbers (LBN's, 512 bytes\n");
fprintf (st, "each), or binary MB (1024*1024 bytes).  The minimum size is 5MB; the maximum\n");
fprintf (st, "size is 2GB without extended file support, 1TB with extended file support.\n\n");
fprintf (st, "The %s controllers support the BOOT command.\n\n", dptr->name);
fprintf (st, "SET RQn ONLINE and SET RQn OFFLINE are the RUN/STOP button of the RA drives\n");
fprintf (st, "(RA60, RA70, RA71, RA72, RA73, RA80, RA81, RA82, RA90, RA92) and the Run\n");
fprintf (st, "button of the RC25: OFFLINE spins the drive down (the pack, disk or\n");
fprintf (st, "cartridge stays attached, the unit reports offline, no volume), ONLINE\n");
fprintf (st, "spins it up; the controller then reports the unit available.  SHOW RQn\n");
fprintf (st, "SPINDLE shows the spindle state.  The other drive types (RD, RX, RF, ...)\n");
fprintf (st, "have no such button.\n\n");
fprintf (st, "An RC25 drive has two platters on one spindle: the removable cartridge (set\n");
fprintf (st, "an even unit to RC25) and the fixed platter (set the next unit to RCF25,\n");
fprintf (st, "e.g. SET RQ0 RC25, SET RQ1 RCF25).  The Run button acts on both units, so\n");
fprintf (st, "SET RQ0 ONLINE and SET RQ1 ONLINE do the same.  An RCF25 that does not follow\n");
fprintf (st, "an RC25 is a fixed disk of its own.\n\n");
fprintf (st, "With SET REALISM ENABLED (the realism mode, see HELP SET SOUND):\n");
fprintf (st, "  - ATTACH of an RA drive or an RC25 only loads the pack, the disk or the\n");
fprintf (st, "    cartridge; the drive stays stopped until SET RQn ONLINE (also the fixed\n");
fprintf (st, "    RA drives: e.g. SET RQ0 ONLINE before BOOT RQ0).  Spin-up and spin-down\n");
fprintf (st, "    times are registers (ms): SPINUP and SPINDOWN (RA60, 35000 each),\n");
fprintf (st, "    SPINUPRAnn and SPINDOWNRAnn for the fixed RA drives (e.g. SPINUPRA81\n");
fprintf (st, "    20000, SPINDOWNRA81 20000), SPINUPRC25 and SPINDOWNRC25 (60000 and\n");
fprintf (st, "    30000), set e.g. with DEPOSIT RQ SPINUPRA81 5000; at the sim> prompt the\n");
fprintf (st, "    commands wait until the drive is ready or at rest (SET -N RQn ...\n");
fprintf (st, "    returns at once);\n");
fprintf (st, "  - an RC25 drive does not start without a cartridge: its RCF25 stays\n");
fprintf (st, "    offline until the RC25 unit is attached and the drive is spun up, and\n");
fprintf (st, "    DETACH of the cartridge stops the fixed platter too;\n");
fprintf (st, "  - an AVAILABLE command with spin-down (e.g. VMS DISMOUNT/UNLOAD, also a\n");
fprintf (st, "    plain DISMOUNT) spins the drive down instead of detaching the pack or\n");
fprintf (st, "    disk (SET RQn ONLINE spins it up again); on an RC25 drive both platters\n");
fprintf (st, "    stop, so the other unit goes offline too;\n");
fprintf (st, "  - the configuration must be realistic: RC25 drives only on a KLESI\n");
fprintf (st, "    controller, which only connects RC25 drives (a master and at most one\n");
fprintf (st, "    slave: 4 units); an RC25 drive is a pair, the RC25 at an even unit with\n");
fprintf (st, "    an even unit number (SET RQn UNIT=), its RCF25 at the next unit with the\n");
fprintf (st, "    next number.  SET REALISM ENABLED refuses other configurations.  While\n");
fprintf (st, "    sound is enabled, SET RQ KLESI sets units 0/1 and 2/3 to RC25/RCF25 and\n");
fprintf (st, "    disables the others, SET RQ <other type> gives them their initial types\n");
fprintf (st, "    back, SET RQn RC25 (or RCF25) also sets the other half of the pair, SET\n");
fprintf (st, "    RQn UNIT=m also renumbers it, and settings or an ATTACH that would break\n");
fprintf (st, "    a rule are refused.  RA drives (SDI drives) only on a UDA50, UDA50A,\n");
fprintf (st, "    KDA50 or KDB50, which connect at most 4 drives, and only SDI drives:\n");
fprintf (st, "    SET REALISM ENABLED and SET RQ <SDI controller type> disable the other\n");
fprintf (st, "    drives (RD, RX, RC25, ...) that are not attached, with a message (e.g.\n");
fprintf (st, "    the RD54 units of the default Unibus configuration); an attached one is\n");
fprintf (st, "    refused.  To make such a unit an RA drive, enable it first, one unit at\n");
fprintf (st, "    a time: SET RQ KDA50, SET RQ0 ENABLED, SET RQ0 RA81, SET RQ1 ENABLED,\n");
fprintf (st, "    SET RQ1 RA92 on a Qbus machine.  SET RQ UDA50, UDA50A or KDA50 also\n");
fprintf (st, "    disables the units from 4 on, SET RQ <other type> gives the RA units\n");
fprintf (st, "    their initial types back (RD54 if that is an RA as well), SET RQ\n");
fprintf (st, "    DRIVES= above 4 is refused on them.  The UDA50 and UDA50A only on the\n");
fprintf (st, "    Unibus, the KDA50 only on the Qbus.  RX50 drives only on an RQDX1\n");
fprintf (st, "    (RQDX2), RQDX3, RQDX4 or RUX50 controller, and a RUX50 only connects\n");
fprintf (st, "    RX50 drives:\n");
fprintf (st, "    SET REALISM ENABLED and SET RQ <other controller type> disable RX50 units\n");
fprintf (st, "    on the other controllers (with a message, e.g. RQ3 of the default\n");
fprintf (st, "    Unibus configuration), SET RQ RUX50 makes units 0-3 RX50 units, SET\n");
fprintf (st, "    RQ <other type> on a RUX50 gives them their initial types back;\n");
fprintf (st, "  - RX50: two RX50 units with consecutive unit numbers (DUA1 and DUA2;\n");
fprintf (st, "    pairing from the lowest number up) are the two diskette slots of one\n");
fprintf (st, "    drive, with one spindle motor and one head carriage.  The controller\n");
fprintf (st, "    switches the motor on for a transfer (at speed in RX50MOTORUP, 500 ms)\n");
fprintf (st, "    and off after RX50MOTOROFF (2000 ms, provisional) without a command;\n");
fprintf (st, "    the head steps 6 ms per track (RX50STEP), is loaded and settles 30 ms\n");
fprintf (st, "    (RX50HDLOAD, RX50SETTLE), unloads after RX50HDUNLOAD (2000 ms,\n");
fprintf (st, "    provisional) or when the other slot is used; the blocks are read where\n");
fprintf (st, "    the controller puts them (logical track + 1, 2:1 interleave, a skew of\n");
fprintf (st, "    two sectors per track, the last ten blocks on track 0) when they come\n");
fprintf (st, "    round (300 rpm, 10 sectors).  ATTACH and DETACH are the door; an\n");
fprintf (st, "    AVAILABLE with spin-down (VMS DISMOUNT) stops the motor and leaves the\n");
fprintf (st, "    diskette in (without the realism mode it detaches, as before).  SHOW\n");
fprintf (st, "    RQn DRIVE shows the slot; sounds from sound/rx50 (else\n");
fprintf (st, "    sound/default_floppy);\n");
fprintf (st, "  - a KLESI reports the RC25's controller timeout (15 s) and aborts only\n");
fprintf (st, "    queued commands, never the active one;\n");
fprintf (st, "  - RA and RC25 transfers take realistic times: seek, rotational latency\n");
fprintf (st, "    and the sectors (rpm; seek track-to-track / average / maximum):\n");
fprintf (st, "      RA60 3600 rpm, 7 / 42 / 70 ms    RA80 3600 rpm, 6 / 25 / 50 ms\n");
fprintf (st, "      RA70 4000 rpm, 4 / 19.5 / 35 ms  RA81 3600 rpm, 7 / 28 / 50 ms\n");
fprintf (st, "      RA71 3600 rpm, 3 / 13.3 / 26 ms  RA82 3600 rpm, 6 / 24 / 38 ms\n");
fprintf (st, "      RA72 3600 rpm, 3 / 13.3 / 26 ms  RA90 3600 rpm, 5.5 / 18.5 / 31.5 ms\n");
fprintf (st, "      RA73 3600 rpm, 3 / 13.3 / 26 ms  RA92 3405 rpm, 3 / 16 / 29 ms\n");
fprintf (st, "      RC25 2850 rpm, 10 / 35 / 55 ms, 31 ms per track spiral read; the two\n");
fprintf (st, "      units of an RC25 drive share the head actuator;\n");
fprintf (st, "  - seeks play <type>-s.wav, <type>-m.wav or <type>-l.wav from the sound\n");
fprintf (st, "    directory of the drive type (ra60, ra70, ..., ra92, rc25; if missing,\n");
fprintf (st, "    the default disk sounds seek-s/m/l.wav in default_disk) for short,\n");
fprintf (st, "    medium and long seeks (limits in cylinders in the registers SEEKRA60S/\n");
fprintf (st, "    SEEKRA60M, default 100/600, SEEKRAnnS/SEEKRAnnM, e.g. SEEKRA81S/\n");
fprintf (st, "    SEEKRA81M 75/460, and SEEKRC25S/SEEKRC25M, default 50/300); optional\n");
fprintf (st, "    spindle sounds <type>_spinup.wav, <type>_running.wav and\n");
fprintf (st, "    <type>_spindown.wav are used if found (no default);\n");
fprintf (st, "  - the other drive types (RD, RX33, ...) keep the QTIME/XTIME timing.\n");
fprintf (st, "Without the realism mode an RA drive or RC25 spins up at ATTACH, ONLINE and\n");
fprintf (st, "OFFLINE take effect at once, an RCF25 works without a cartridge in its RC25,\n");
fprintf (st, "the timing is unchanged, and any configuration is accepted, as before.\n\n");
fprint_show_help (st, dptr);
fprint_reg_help (st, dptr);
fprintf (st, "\nWhile VMS is not timing sensitive, most of the BSD-derived operating systems\n");
fprintf (st, "(NetBSD, OpenBSD, etc) are.  The QTIME and XTIME parameters are set to values\n");
fprintf (st, "that allow these operating systems to run correctly.\n\n");
fprintf (st, "\nError handling is as follows:\n\n");
fprintf (st, "    error         processed as\n");
fprintf (st, "    not attached  disk not ready\n");
fprintf (st, "    end of file   assume rest of disk is zero\n");
fprintf (st, "    OS I/O error  report error and stop\n");
fprintf (st, "\nDisk drives on the %s device can be attacbed to simulated storage in the\n", dptr->name);
fprintf (st, "following ways:\n\n");
sim_disk_attach_help (st, dptr, uptr, flag, cptr);
return SCPE_OK;
}

/* HELP of the native controllers (KDB50, KDM70) after their introduction:
   SDI drives only, the type is fixed */

static void rq_help_nat (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
const char *n = dptr->name;
int32 ports = rq_sdi_ports (rq_ctxmap[dptr->units->cnum]->ctype);

fprintf (st, "The units are SDI drives: RA60, RA70-RA73, RA80-RA82, RA90, RA92, the\n");
fprintf (st, "solid state disks ESE20, ESE52, ESE56, ESE58, or RAUSER (an RA82 of a size\n");
fprintf (st, "of your choice).  Units can be write enabled or write locked; the type can\n");
fprintf (st, "be set only while a unit is not attached:\n\n");
fprint_set_help (st, dptr);
fprintf (st, "\nset %sn RAUSER{=n}       Set disk type to RA82 with n MB's\n", n);
fprintf (st, "                          (1MB is 1000000 bytes)\n");
fprintf (st, "set -L %sn RAUSER{=n}    Set disk type to RA82 with n LBN's\n", n);
fprintf (st, "set -B %sn RAUSER{=n}    Set disk type to RA82 with n MB's\n", n);
fprintf (st, "                          (1MB is 2048 512 byte sectors)\n\n");
fprintf (st, "The minimum size is 5MB; the maximum size is 2GB without extended file\n");
fprintf (st, "support, 1TB with extended file support.\n\n");
fprintf (st, "SET %sn ONLINE and SET %sn OFFLINE are the RUN/STOP button of the RA drives:\n", n, n);
fprintf (st, "OFFLINE spins the drive down (the pack or disk stays attached, the unit\n");
fprintf (st, "reports offline, no volume), ONLINE spins it up; the controller then\n");
fprintf (st, "reports the unit available.  SHOW %sn SPINDLE shows the spindle state.\n\n", n);
fprintf (st, "With SET REALISM ENABLED (the realism mode, see HELP SET SOUND) ATTACH of an\n");
fprintf (st, "RA drive only loads the pack or disk (SET %sn ONLINE spins it up), RA\n", n);
fprintf (st, "transfers take realistic times with seek sounds (as on RQ, HELP RQ), and the\n");
fprintf (st, "%s connects at most %d drives.  Without the realism mode an RA drive spins\n",
         ctlr_tab[rq_ctxmap[dptr->units->cnum]->ctype].name, ports);
fprintf (st, "up at ATTACH and any number of units is accepted.\n\n");
fprint_show_help (st, dptr);
fprint_reg_help (st, dptr);
fprintf (st, "\nError handling is as follows:\n\n");
fprintf (st, "    error         processed as\n");
fprintf (st, "    not attached  disk not ready\n");
fprintf (st, "    end of file   assume rest of disk is zero\n");
fprintf (st, "    OS I/O error  report error and stop\n");
fprintf (st, "\nDisk drives on the %s device can be attached to simulated storage in the\n", n);
fprintf (st, "following ways:\n\n");
sim_disk_attach_help (st, dptr, uptr, flag, cptr);
}

const char *rq_description (DEVICE *dptr)
{
static char buf[80];

sprintf (buf, "%s MSCP disk controller", ctlr_tab[rq_ctxmap[dptr->units->cnum]->ctype].name);
return buf;
}

/* Bus address and vector: the KDB50 has a BI node instead of an I/O page
   address, and its vector is the one the host set (UINTRCSR or step 1);
   a KDM70 has an XMI node, and its vector is the one of step 1 */

t_stat rq_show_addr (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
#if defined (RQ_KDB)
if (RQ_IS_NAT (rq_ctxmap[uptr->cnum]))
    return kdb_show_node (st, uptr, val, desc);
#endif
#if defined (VM_PDP11)
return show_addr (st, uptr, val, desc);
#else
return show_addr (st, uptr, val, desc);
#endif
}

t_stat rq_show_vec (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
#if defined (RQ_KDB)
if (RQ_IS_KDB (rq_ctxmap[uptr->cnum])) {
    fprintf (st, "vector=%X", kdb_vector ());
    return SCPE_OK;
    }
#endif
#if defined (RQ_KDM)
if (RQ_IS_KDM (rq_ctxmap[uptr->cnum])) {
    fprintf (st, "vector=%X", (rq_ctxmap[uptr->cnum]->s1dat & SA_S1H_VEC) << 2);
    return SCPE_OK;
    }
#endif
return show_vec (st, uptr, val, desc);
}

#if defined (RQ_KDB)

/* ---------------------------------------------------------------------------
   KDB50: the VAXBI host interface (VAX 8200/8300)

   References: EK-KDB50-UG-001 KDB50 Controller User Guide, chapter 3;
   VMS V4.7 (MSCP$K_CM_KDB50 = 18, BTD$K_BDA = 33).

   The KDB50 is a VAXBI node with the usual BIIC registers (DTYPE 010E).
   Its UQSSP registers are the BIIC general purpose registers:

     bb+F2   IP     upper half of GPR0: a read or a write polls the
                    command ring (VMS V4.7 and VMB read it, VMS V5.5's
                    PUDRIVER writes 0 to it; unlike on the UDA50 a write
                    does not initialize: that is BICSR NRST here)
     bb+F4   SAr    lower half of GPR1, read only
     bb+F6   SAw    upper half of GPR1, write only

   A node reset (BICSR NRST) restarts the controller: self-test (BROKE set
   until it passes, which VMS waits for), then step 1 in SA.  The host
   sets the interrupt vector in UINTRCSR (a step 1 vector is used if
   UINTRCSR has none); the controller interrupts at BR5 through the node's
   request bit (vector supplied through nexusA, vax820_bi.c).

   Memory: the KDB50 is a BI master and reads and writes physical memory.
   A mapped buffer descriptor (bit 31 set) has the physical address of the
   buffer's PTEs in its map field (rq_map_ba).
   --------------------------------------------------------------------------- */

#include "vax_bi.h"
#include "vax_bi_dma.h"

#define KDB_DEF_NODE    4                               /* (patch 14; D2: 6) */
#define KDB_DTYPE       0x1311010E                      /* microcode 19 (V2.0), SDI 1, proc 1, KDB50 */
#define KDB_IPL         0x15                            /* BR5 */

#define KOF_DTYPE       0x000                           /* BIIC registers */
#define KOF_BICSR       0x004
#define KOF_BER         0x008
#define KOF_EICR        0x00C
#define KOF_IDEST       0x010
#define KOF_IMSK        0x014
#define KOF_FIDEST      0x018
#define KOF_ISRC        0x01C
#define KOF_SADR        0x020
#define KOF_EADR        0x024
#define KOF_BCICSR      0x028
#define KOF_UINTRCSR    0x040
#define KOF_GPR0        0x0F0                           /* IP in <31:16> */
#define KOF_GPR1        0x0F4                           /* SAr <15:0>, SAw <31:16> */
#define KOF_GPR2        0x0F8
#define KOF_GPR3        0x0FC


int32 kdb_ack (void);
t_stat kdb_rd (int32 *val, int32 pa, int32 lnt);
t_stat kdb_wr (int32 val, int32 pa, int32 lnt);
t_stat kdb_reset (DEVICE *dptr);

static BIIC kdb_biic;                                   /* BIIC registers */

MSC kdb_ctx = { RQ_KDB_CIDX };

DIB kdb_dib = { KDB_DEF_NODE, 0, &kdb_rd, &kdb_wr, 0, 0, 0, { &kdb_ack } };

UNIT kdb_unit[RQ_MAXDR + 2] = {
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RA81_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RA81)) },
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RA81_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RA81)) },
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RA81_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RA81)) },
    { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+
            (RA81_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RA81)) },
    };

REG kdb_reg[] = {
    { GRDATAD (SA,      kdb_ctx.sa,      DEV_RDX, 16, 0, "status/address register") },
    { GRDATAD (SAW,     kdb_ctx.saw,     DEV_RDX, 16, 0, "written data") },
    { GRDATAD (S1DAT,   kdb_ctx.s1dat,   DEV_RDX, 16, 0, "step 1 init host data") },
    { GRDATAD (COMM,    kdb_ctx.comm,    DEV_RDX, 32, 0, "comm region") },
    { GRDATAD (CQIOFF,  kdb_ctx.cq.ioff, DEV_RDX, 32, 0, "command queue intr offset") },
    { GRDATAD (CQBA,    kdb_ctx.cq.ba,   DEV_RDX, 32, 0, "command queue base address") },
    { GRDATAD (CQLNT,   kdb_ctx.cq.lnt,  DEV_RDX,  8, 2, "command queue length"), REG_NZ },
    { GRDATAD (CQIDX,   kdb_ctx.cq.idx,  DEV_RDX,  8, 2, "command queue index") },
    { GRDATAD (RQIOFF,  kdb_ctx.rq.ioff, DEV_RDX, 32, 0, "request queue intr offset") },
    { GRDATAD (RQBA,    kdb_ctx.rq.ba,   DEV_RDX, 32, 0, "request queue base address") },
    { GRDATAD (RQLNT,   kdb_ctx.rq.lnt,  DEV_RDX,  8, 2, "request queue length"), REG_NZ },
    { GRDATAD (RQIDX,   kdb_ctx.rq.idx,  DEV_RDX,  8, 2, "request queue index") },
    { DRDATAD (FREE,    kdb_ctx.freq,                 5, "head of free packet list") },
    { DRDATAD (RESP,    kdb_ctx.rspq,                 5, "head of response packet list") },
    { DRDATAD (PBSY,    kdb_ctx.pbsy,                 5, "number of busy packets") },
    { GRDATAD (CFLGS,   kdb_ctx.cflgs,   DEV_RDX, 16, 0, "controller flags") },
    { GRDATAD (CSTA,    kdb_ctx.csta,    DEV_RDX,  4, 0, "controller state") },
    { GRDATAD (PERR,    kdb_ctx.perr,    DEV_RDX,  9, 0, "port error number") },
    { DRDATAD (CRED,    kdb_ctx.credits,              5, "host credits") },
    { DRDATAD (HAT,     kdb_ctx.hat,                 17, "host available timer") },
    { DRDATAD (HTMO,    kdb_ctx.htmo,                17, "host timeout value") },
    { FLDATA  (PRGI,    kdb_ctx.prgi,                 0), REG_HIDDEN },
    { FLDATA  (PIP,     kdb_ctx.pip,                  0), REG_HIDDEN },
    { FLDATA  (IRQ,     kdb_ctx.irq,                  0), REG_HIDDEN },
    { BINRDATA(CTYPE,   kdb_ctx.ctype,               32), REG_HIDDEN },
    { VBRDATAD (PKTS,   kdb_ctx.pak,     DEV_RDX,    16, sizeof(rq_ctx.pak)/2, "packet buffers, 33W each, 32 entries") },
    { URDATAD (CPKT,    kdb_unit[0].cpkt, 10, 5, 0, RQ_NUMDR, 0, "current packet, units 0 to 3") },
    { URDATAD (UCNUM,   kdb_unit[0].cnum, 10, 5, 0, RQ_NUMDR, 0, "ctrl number, units 0 to 3") },
    { URDATAD (PKTQ,    kdb_unit[0].pktq, 10, 5, 0, RQ_NUMDR, 0, "packet queue, units 0 to 3") },
    { URDATAD (UFLG,    kdb_unit[0].uf,  DEV_RDX, 16, 0, RQ_NUMDR, 0, "unit flags, units 0 to 3") },
    { URDATA  (CAPAC,   kdb_unit[0].capac, 10, T_ADDR_W, 0, RQ_NUMDR, PV_LEFT | REG_HRO) },
    { URDATAD (PLUG,    kdb_unit[0].unit_plug, 10, 32, 0, RQ_NUMDR, PV_LEFT | REG_RO, "unit plug value, units 0 to 3") },
    { HRDATAD (BICSR,   kdb_biic.csr,   32, "BI control and status") },
    { HRDATAD (BER,     kdb_biic.ber,   32, "BI bus error") },
    { HRDATAD (EINTRCSR, kdb_biic.eicr, 32, "BI error interrupt control") },
    { HRDATAD (INTRDES, kdb_biic.idest, 16, "BI interrupt destination") },
    { HRDATAD (BCICSR,  kdb_biic.bcic,  32, "BCI control and status") },
    { HRDATAD (UINTRCSR, kdb_biic.uiic, 32, "BI user interrupt control (vector)") },
    { GRDATA  (NODE,    kdb_dib.ba,     DEV_RDX, 6, 0), REG_HRO },
    { NULL }
    };

DEVICE kdb_dev = {
    "KDB", kdb_unit, kdb_reg, rq_kdb_mod,
    RQ_MAXDR + 2, DEV_RDX, T_ADDR_W, 2, DEV_RDX, 16,
    NULL, NULL, &kdb_reset,
    &rq_boot, &rq_attach, &rq_detach,
    &kdb_dib, DEV_NEXUS | DEV_DISABLE | DEV_DEBUG | DEV_DISK | DEV_SECTORS,
    0, rq_debug, NULL, NULL, &rq_help, NULL, NULL,
    &rq_description
    };

/* Physical memory, as a VAXBI master (KDB50) or an XMI commander
   (KDM70; the same physical access, shared).  Return the bytes not moved. */

static int32 kdb_xfer (DEVICE *dptr, uint32 pa, int32 bc, uint8 *buf, t_bool wr)
{
BI_DMA d;
int32 err, n;

bi_dma_setup (&d, pa, 0, (uint32) bc, BIDMA_PHYS, NULL, dptr, DBG_DAT);
n = bi_dma_xfer (&d, buf, bc, wr, &err);
if (err)
    sim_debug (DBG_DAT, dptr, "non-existent memory at %08X\n", d.err_addr);
return bc - n;
}

int32 kdb_readb (DEVICE *dptr, uint32 pa, int32 bc, uint8 *buf)
{
return kdb_xfer (dptr, pa, bc, buf, FALSE);
}

int32 kdb_readw (DEVICE *dptr, uint32 pa, int32 bc, uint16 *buf)
{
uint8 b[2];
int32 i, n = bc & ~1;

for (i = 0; i < n; i += 2) {                            /* little endian words */
    if (kdb_xfer (dptr, pa + i, 2, b, FALSE))
        return bc - i;
    buf[i >> 1] = (uint16) (b[0] | (b[1] << 8));
    }
return 0;
}

int32 kdb_writew (DEVICE *dptr, uint32 pa, int32 bc, uint16 *buf)
{
uint8 b[2];
int32 i, n = bc & ~1;

for (i = 0; i < n; i += 2) {
    b[0] = (uint8) buf[i >> 1];
    b[1] = (uint8) (buf[i >> 1] >> 8);
    if (kdb_xfer (dptr, pa + i, 2, b, TRUE))
        return bc - i;
    }
return 0;
}

t_bool kdb_read_pte (uint32 pa, uint32 *pte)
{
return bi_mem_rl (pa, pte);
}

/* Interrupts */

uint32 kdb_vector (void)
{
uint32 v = kdb_biic.uiic & BIICR_VEC;                   /* set by the host */

if (v == 0)                                             /* else from step 1 */
    v = (kdb_ctx.s1dat & SA_S1H_VEC) << 2;
return v;
}

static int32 kdb_node (void)
{
return (int32) (kdb_dib.ba & BI_NEXUS_MASK);         /* BI * 16 + node */
}

void kdb_update_int (void)
{
if (kdb_ctx.irq && !(kdb_dev.flags & DEV_DIS))
    BI_REQ_SET (KDB_IPL - IPL_HMIN, kdb_node ());
else
    BI_REQ_CLR (KDB_IPL - IPL_HMIN, kdb_node ());
}

int32 kdb_ack (void)
{
if (!kdb_ctx.irq)
    return 0;                                           /* passive release */
rq_clrint (&kdb_ctx);
sim_debug (DBG_REQ, &kdb_dev, "interrupt acknowledge, vector %03X\n", kdb_vector ());
return (int32) kdb_vector ();
}

/* Node reset (BICSR NRST, power-up): the controller restarts; the
   self-test passes at once (BROKE clear, STS set), then SA shows step 1. */

static void kdb_node_reset (const char *why)
{
sim_debug (DBG_INI, &kdb_dev, "node reset (%s)\n", why);
kdb_ctx.ctype = KDB50_CTYPE;
rq_reset (&kdb_dev);
kdb_biic.csr = (kdb_biic.csr & ~(BICSR_BRK|BICSR_INI)) | BICSR_STS;
kdb_update_int ();
}

/* Register access (longword registers; the CPU picks bytes and words) */

t_stat kdb_rd (int32 *val, int32 pa, int32 lnt)
{
int32 ofs = pa & 0x1FFC;
uint32 v;

switch (ofs) {
    case KOF_DTYPE:    v = KDB_DTYPE; break;
    case KOF_BICSR:    v = kdb_biic.csr & BICSR_RD; break;
    case KOF_BER:      v = kdb_biic.ber; break;
    case KOF_EICR:     v = kdb_biic.eicr & BIECR_RD; break;
    case KOF_IDEST:    v = kdb_biic.idest & BIID_RD; break;
    case KOF_IMSK:     v = kdb_biic.imsk & 0xFFFF0000; break;
    case KOF_FIDEST:   v = kdb_biic.fidest & 0xFFFF0000; break;
    case KOF_ISRC:     v = kdb_biic.isrc & 0xFFFF0000; break;
    case KOF_SADR:     v = kdb_biic.sa & 0x3FFC0000; break;
    case KOF_EADR:     v = kdb_biic.ea & 0x3FFC0000; break;
    case KOF_BCICSR:   v = kdb_biic.bcic; break;
    case KOF_UINTRCSR: v = kdb_biic.uiic & BIICR_RD; break;
    case KOF_GPR0:                                      /* IP: a read polls */
        v = 0;
        if ((pa & 3) <= 2)                              /* covers bytes 2-3 */
            rq_ip_read (RQ_KDB_CIDX);
        break;
    case KOF_GPR1:     v = kdb_ctx.sa & 0xFFFF; break;  /* SAr; SAw reads 0 */
    case KOF_GPR2:
    case KOF_GPR3:     v = 0; break;
    default:
        if (ofs < 0x100)                                /* other BIIC registers */
            v = 0;
        else
            return SCPE_NXM;                            /* no user registers */
        break;
    }
*val = (int32) v;
sim_debug (DBG_REG, &kdb_dev, "kdb_rd (%03X) = %08X\n", pa & 0x1FFF, v);
return SCPE_OK;
}

t_stat kdb_wr (int32 val, int32 pa, int32 lnt)
{
int32 ofs = pa & 0x1FFC;
uint32 data = (uint32) val;

sim_debug (DBG_REG, &kdb_dev, "kdb_wr (%03X, %d bytes) = %08X\n", pa & 0x1FFF,
           (lnt == L_BYTE) ? 1 : ((lnt == L_WORD) ? 2 : 4), data);
if (lnt != L_LONG) {                                    /* to a longword */
    int32 sc = (pa & 3) << 3;

    if (ofs == KOF_GPR1) {                              /* SAw is the upper word */
        if ((lnt == L_WORD) && ((pa & 3) == 2)) {
            rq_sa_write (RQ_KDB_CIDX, (int32) (data & 0xFFFF));
            }
        return SCPE_OK;
        }
    if (ofs == KOF_GPR0) {                              /* IP is the upper word */
        if ((pa & 3) >= 2)                              /* a write to IP polls */
            rq_ip_read (RQ_KDB_CIDX);
        return SCPE_OK;
        }
    data = data << sc;                                  /* other registers: merge */
    if (ofs == KOF_BICSR)
        data = (kdb_biic.csr & ~(((lnt == L_BYTE) ? 0xFFu : 0xFFFFu) << sc)) | data;
    }
switch (ofs) {
    case KOF_BICSR:
        if (data & BICSR_RST) {                         /* node reset */
            kdb_biic.csr = (kdb_biic.csr & ~BICSR_RW) | (data & BICSR_RW & ~BICSR_RST);
            kdb_node_reset ("BICSR NRST");
            break;
            }
        kdb_biic.csr = (kdb_biic.csr & ~BICSR_RW) | (data & BICSR_RW);
        kdb_biic.csr &= ~(data & (BICSR_UWP|BICSR_BRK));/* write 1 to clear */
        break;
    case KOF_BER:      kdb_biic.ber &= ~(data & BIBER_W1C); break;
    case KOF_EICR:
        kdb_biic.eicr = (kdb_biic.eicr & ~BIECR_RW) | (data & BIECR_RW);
        kdb_biic.eicr &= ~(data & BIECR_W1C);
        break;
    case KOF_IDEST:    kdb_biic.idest = data & BIID_RW; break;
    case KOF_IMSK:     kdb_biic.imsk = data & 0xFFFF0000; break;
    case KOF_FIDEST:   kdb_biic.fidest = data & 0xFFFF0000; break;
    case KOF_ISRC:     kdb_biic.isrc &= ~(data & 0xFFFF0000); break;
    case KOF_SADR:     kdb_biic.sa = data & 0x3FFC0000; break;
    case KOF_EADR:     kdb_biic.ea = data & 0x3FFC0000; break;
    case KOF_BCICSR:   kdb_biic.bcic = data; break;
    case KOF_UINTRCSR:
        kdb_biic.uiic = ((kdb_biic.uiic & ~BIICR_RW) | (data & BIICR_RW)) & ~(data & BIICR_W1C);
        sim_debug (DBG_INI, &kdb_dev, "vector %03X (UINTRCSR)\n", kdb_biic.uiic & BIICR_VEC);
        break;
    case KOF_GPR0:                                      /* IP: a write polls */
        rq_ip_read (RQ_KDB_CIDX);
        break;
    case KOF_GPR1:                                      /* SAw: upper word */
        rq_sa_write (RQ_KDB_CIDX, (int32) ((data >> 16) & 0xFFFF));
        break;
    default:
        if (ofs >= 0x100)
            return SCPE_NXM;
        break;
    }
return SCPE_OK;
}

/* Device reset (power-up, RESET): BIIC registers to their state after the
   self-test, then the controller as after a node reset */

t_stat kdb_reset (DEVICE *dptr)
{
memset (&kdb_biic, 0, sizeof (kdb_biic));
kdb_biic.csr = (1u << BICSR_V_IF) | BICSR_STS | (kdb_node () & BICSR_NODE);
kdb_ctx.cnum = RQ_KDB_CIDX;
kdb_ctx.ctype = KDB50_CTYPE;
BI_REQ_CLR (KDB_IPL - IPL_HMIN, kdb_node ());
return rq_reset (dptr);
}

/* SET KDB NODE=n */

t_stat kdb_set_node (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
t_stat r;
int32 node;

#if defined (RQ_KDM)
if (RQ_IS_KDM (rq_ctxmap[uptr->cnum]))                  /* a KDM70: its XMI node */
    return kdm_set_node (uptr, val, cptr, desc);
#endif
if (!RQ_IS_KDB (rq_ctxmap[uptr->cnum]))
    return SCPE_NOFNC;
if ((r = bi_get_node (cptr, &kdb_dev, -1, &node)) != SCPE_OK)
    return r;                                           /* 0-15, free */
BI_REQ_CLR (KDB_IPL - IPL_HMIN, kdb_node ());
kdb_dib.ba = (uint32) node;
kdb_biic.csr = (kdb_biic.csr & ~BICSR_NODE) | ((uint32) node & BICSR_NODE);
kdb_update_int ();
return SCPE_OK;
}

t_stat kdb_show_node (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
#if defined (RQ_KDM)
if (RQ_IS_KDM (rq_ctxmap[uptr->cnum])) {                /* a KDM70: its XMI node */
    fprintf (st, "XMI node %X", kdm_dib[uptr->cnum - RQ_KDM_CIDX].ba);
    return SCPE_OK;
    }
#endif
if (!RQ_IS_KDB (rq_ctxmap[uptr->cnum]))
    return SCPE_NOFNC;
bi_fprint_node (st, kdb_node ());
return SCPE_OK;
}

/* SHOW KDB NODE (an MTAB_NMO entry: SCP adds no line end) */

t_stat kdb_show_node_nl (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
t_stat r = kdb_show_node (st, uptr, val, desc);

if (r == SCPE_OK)
    fprintf (st, "\n");
return r;
}

#endif /* RQ_KDB */

#if defined (RQ_KDM)

/* ---------------------------------------------------------------------------
   KDM70: the XMI host interface (VAX 6000)

   References: EK-KDM70-UG-003 KDM70 Controller User Guide (configuration
   only); VMS V5.5 (PUDRIVER, SYSLOA1202, VMB.EXE and the STARLET
   definitions on the system disk; facts only); docs/VAX6000_KDM70_design.md.

   The KDM70 is one XMI node (device type 0C22, NDT$_KDM70 = 3106), whose
   processor module (T2022) sits in the node's slot and whose SI module
   (T2023) takes the next slot (node + 1, the recommended order).  Its
   registers in node space:

     +00   XDEV     1E11 0C22 (firmware 3.0, hardware 11: decided by Claude
                    after DEC's firmware table, which names 3.00 [1E11])
     +04   XBER     NRST (node reset: self-test, then step 1), NHALT (kept,
                    no effect seen: VMB leaves it set during its step 1-4
                    handshake), STF/ETF and the commander errors (W1C)
     +08   XFADR    (commander)
     +10, +2C, +4C  read as 0, writes ignored: PUDRIVER's error log reads
                    them; their contents are unknown
     +40   IP       a read, or a write of 0, polls the command ring (also
                    completes the purge/poll test); a write of anything
                    else initializes the port (step 1): VMB and PUDRIVER
                    write 1 there (with NHALT) to restart a running KDM70
                    without its self-test
     +44   SA       <15:0> read: status, write: host data (steps 1-4)
     +48   IDEST    interrupt destination (name chosen here): PUDRIVER
                    writes the primary CPU's mask (1 << its XMI node) to
                    <15:0> and 2 to <19:16>; <19:16> is taken as a one-hot
                    level mask (bit 0 = IPL 14 ... bit 3 = IPL 17), so 2 is
                    IPL 15 = BR5 like the KDB50 and UDA50 (decided by
                    Claude, for review)

   The UQSSP initialization is the one of the other controllers with two
   differences seen in PUDRIVER: its step 1 word has <15> clear (VMB's has
   it set; both are accepted), and its step 3 word asks for the purge/poll
   test.  The step 1 vector (PUDRIVER: SCB offset 100 + 4 * node, / 4) is
   the vector of the XMI interrupts, at the level of IDEST and to the CPUs
   in its mask.  Memory: physical addresses, mapped buffer descriptors
   like the KDB50's (PTE list address in the map field).  MSCP model 27,
   eight SDI ports (disks only: the KDM70's tape (STI/TMSCP) side is not
   simulated).
   --------------------------------------------------------------------------- */

#include "vax_xmi.h"

#define KDM_XDEV        0x1E110C22                      /* rev 1E11, type 0C22 */
#define KDM_DEF_NODE    0xB                             /* (EK-6234A-UP SHOW ALL example) */
#define KDM_IPL_DEF     0x15                            /* IPL when IDEST names none */

#define KOFM_XCOMM      0x10                            /* read as 0 */
#define KOFM_R2C        0x2C
#define KOFM_R4C        0x4C
#define KOFM_IP         0x40
#define KOFM_SA         0x44
#define KOFM_IDEST      0x48

#define KDM_IDEST_RW    0x000FFFFF                      /* <19:16> levels, <15:0> CPUs */
#define KDM_IDEST_V_LVL 16
#define KDM_XBER_IMPL   (XBER_NRST | XBER_NHALT | XBER_STF | XBER_ETF | XBER_CMDR_ERRS)

typedef struct {
    XMI_NODE    xn;                                     /* its XMI node */
    uint32      idest;                                  /* +48 */
    } KDM_CTX;

static KDM_CTX kdm_x[RQ_KDM_NUM];

t_stat kdm_reset (DEVICE *dptr);
static t_bool kdm_xmi_rd (XMI_NODE *xn, uint32 ofs, uint32 *val);
static t_bool kdm_xmi_wr (XMI_NODE *xn, uint32 ofs, uint32 val, int32 lnt);
static void kdm_xmi_ctl (XMI_NODE *xn, uint32 bit);

MSC kdm_ctx[RQ_KDM_NUM] = {
    { RQ_KDM_CIDX }, { RQ_KDM_CIDX + 1 }, { RQ_KDM_CIDX + 2 }, { RQ_KDM_CIDX + 3 }
    };

DIB kdm_dib[RQ_KDM_NUM] = {                             /* ba: the XMI node (decided */
    { KDM_DEF_NODE }, { 0x3 }, { 0x5 }, { 0x7 }         /* by Claude: SI modules in */
    };                                                  /* C, 4, 6, 8) */

#define KDM_UNITS \
    { { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+ \
            (RA81_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RA81)) }, \
      { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+ \
            (RA81_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RA81)) }, \
      { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+ \
            (RA81_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RA81)) }, \
      { UDATA (&rq_svc, UNIT_FIX+UNIT_ATTABLE+UNIT_DISABLE+UNIT_ROABLE+ \
            (RA81_DTYPE << UNIT_V_DTYPE), RQ_SIZE (RA81)) } }

UNIT kdm_unit[RQ_KDM_NUM][RQ_MAXDR + 2] = {
    KDM_UNITS, KDM_UNITS, KDM_UNITS, KDM_UNITS
    };

#define KDM_REGS(n) \
    { GRDATAD (SA,      kdm_ctx[n].sa,      DEV_RDX, 16, 0, "status/address register") }, \
    { GRDATAD (SAW,     kdm_ctx[n].saw,     DEV_RDX, 16, 0, "written data") }, \
    { GRDATAD (S1DAT,   kdm_ctx[n].s1dat,   DEV_RDX, 16, 0, "step 1 init host data") }, \
    { GRDATAD (COMM,    kdm_ctx[n].comm,    DEV_RDX, 32, 0, "comm region") }, \
    { GRDATAD (CQIOFF,  kdm_ctx[n].cq.ioff, DEV_RDX, 32, 0, "command queue intr offset") }, \
    { GRDATAD (CQBA,    kdm_ctx[n].cq.ba,   DEV_RDX, 32, 0, "command queue base address") }, \
    { GRDATAD (CQLNT,   kdm_ctx[n].cq.lnt,  DEV_RDX,  8, 2, "command queue length"), REG_NZ }, \
    { GRDATAD (CQIDX,   kdm_ctx[n].cq.idx,  DEV_RDX,  8, 2, "command queue index") }, \
    { GRDATAD (RQIOFF,  kdm_ctx[n].rq.ioff, DEV_RDX, 32, 0, "request queue intr offset") }, \
    { GRDATAD (RQBA,    kdm_ctx[n].rq.ba,   DEV_RDX, 32, 0, "request queue base address") }, \
    { GRDATAD (RQLNT,   kdm_ctx[n].rq.lnt,  DEV_RDX,  8, 2, "request queue length"), REG_NZ }, \
    { GRDATAD (RQIDX,   kdm_ctx[n].rq.idx,  DEV_RDX,  8, 2, "request queue index") }, \
    { DRDATAD (FREE,    kdm_ctx[n].freq,                 5, "head of free packet list") }, \
    { DRDATAD (RESP,    kdm_ctx[n].rspq,                 5, "head of response packet list") }, \
    { DRDATAD (PBSY,    kdm_ctx[n].pbsy,                 5, "number of busy packets") }, \
    { GRDATAD (CFLGS,   kdm_ctx[n].cflgs,   DEV_RDX, 16, 0, "controller flags") }, \
    { GRDATAD (CSTA,    kdm_ctx[n].csta,    DEV_RDX,  4, 0, "controller state") }, \
    { GRDATAD (PERR,    kdm_ctx[n].perr,    DEV_RDX,  9, 0, "port error number") }, \
    { DRDATAD (CRED,    kdm_ctx[n].credits,              5, "host credits") }, \
    { DRDATAD (HAT,     kdm_ctx[n].hat,                 17, "host available timer") }, \
    { DRDATAD (HTMO,    kdm_ctx[n].htmo,                17, "host timeout value") }, \
    { FLDATA  (PRGI,    kdm_ctx[n].prgi,                 0), REG_HIDDEN }, \
    { FLDATA  (PIP,     kdm_ctx[n].pip,                  0), REG_HIDDEN }, \
    { FLDATA  (IRQ,     kdm_ctx[n].irq,                  0), REG_HIDDEN }, \
    { BINRDATA(CTYPE,   kdm_ctx[n].ctype,               32), REG_HIDDEN }, \
    { VBRDATAD (PKTS,   kdm_ctx[n].pak,     DEV_RDX,    16, sizeof(rq_ctx.pak)/2, "packet buffers, 33W each, 32 entries") }, \
    { URDATAD (CPKT,    kdm_unit[n][0].cpkt, 10, 5, 0, RQ_NUMDR, 0, "current packet, units 0 to 3") }, \
    { URDATAD (UCNUM,   kdm_unit[n][0].cnum, 10, 5, 0, RQ_NUMDR, 0, "ctrl number, units 0 to 3") }, \
    { URDATAD (PKTQ,    kdm_unit[n][0].pktq, 10, 5, 0, RQ_NUMDR, 0, "packet queue, units 0 to 3") }, \
    { URDATAD (UFLG,    kdm_unit[n][0].uf,  DEV_RDX, 16, 0, RQ_NUMDR, 0, "unit flags, units 0 to 3") }, \
    { URDATA  (CAPAC,   kdm_unit[n][0].capac, 10, T_ADDR_W, 0, RQ_NUMDR, PV_LEFT | REG_HRO) }, \
    { URDATAD (PLUG,    kdm_unit[n][0].unit_plug, 10, 32, 0, RQ_NUMDR, PV_LEFT | REG_RO, "unit plug value, units 0 to 3") }, \
    { HRDATAD (XBER,    kdm_x[n].xn.xber,  32, "XMI bus error register") }, \
    { HRDATAD (XFADR,   kdm_x[n].xn.xfadr, 32, "XMI failing address register") }, \
    { HRDATAD (IDEST,   kdm_x[n].idest,    20, "interrupt destination (+48): <19:16> level, <15:0> CPUs") }, \
    { GRDATA  (NODE,    kdm_dib[n].ba,     DEV_RDX, 4, 0), REG_HRO }, \
    { NULL }

REG kdm_reg0[] = { KDM_REGS (0) };
REG kdm_reg1[] = { KDM_REGS (1) };
REG kdm_reg2[] = { KDM_REGS (2) };
REG kdm_reg3[] = { KDM_REGS (3) };

#define KDM_DEV(nm,n,r) \
    { nm, kdm_unit[n], r, rq_kdm_mod, \
      RQ_MAXDR + 2, DEV_RDX, T_ADDR_W, 2, DEV_RDX, 16, \
      NULL, NULL, &kdm_reset, \
      &rq_boot, &rq_attach, &rq_detach, \
      &kdm_dib[n], DEV_DISABLE | DEV_DIS | DEV_DEBUG | DEV_DISK | DEV_SECTORS, \
      0, rq_debug, NULL, NULL, &rq_help, NULL, NULL, \
      &rq_description }

DEVICE kdm_dev[RQ_KDM_NUM] = {
    KDM_DEV ("KDM",  0, kdm_reg0),
    KDM_DEV ("KDMB", 1, kdm_reg1),
    KDM_DEV ("KDMC", 2, kdm_reg2),
    KDM_DEV ("KDMD", 3, kdm_reg3)
    };

static int32 kdm_idx (XMI_NODE *xn)
{
return (int32) ((KDM_CTX *) xn->ctx - kdm_x);
}

static int32 kdm_node (int32 k)
{
return (int32) (kdm_dib[k].ba & 0xF);
}

/* Interrupts: the XMI INTR levels a KDM70 requests of the CPU at XMI node
   cpu, and the IDENT (vector) at IPL 14 + l.  The KDM70s answer in the
   order of their node IDs (decided by Claude). */

static int32 kdm_level (int32 k)                        /* 0-3, -1 = none */
{
int32 l, m = (int32) ((kdm_x[k].idest >> KDM_IDEST_V_LVL) & 0xF);

if (m == 0)
    return KDM_IPL_DEF - IPL_HMIN;
for (l = 3; l >= 0; l--) {
    if ((m >> l) & 1)
        return l;
    }
return -1;
}

static t_bool kdm_requests (int32 k, int32 cpu, int32 l)
{
return kdm_ctx[k].irq && !(kdm_dev[k].flags & DEV_DIS) &&
       ((kdm_x[k].idest >> cpu) & 1) && (kdm_level (k) == l);
}

int32 kdm_int_levels (int32 cpu)
{
int32 k, l, m = 0;

for (k = 0; k < RQ_KDM_NUM; k++) {
    for (l = 0; l < 4; l++) {
        if (kdm_requests (k, cpu, l))
            m = m | (1 << l);
        }
    }
return m;
}

int32 kdm_vector (int32 cpu, int32 l)
{
int32 k, n, best = -1;
uint32 vec;

for (k = 0; k < RQ_KDM_NUM; k++) {                      /* lowest node first */
    if (kdm_requests (k, cpu, l) &&
        ((best < 0) || (kdm_node (k) < kdm_node (best))))
        best = k;
    }
if (best < 0)
    return 0;                                           /* passive release */
rq_clrint (&kdm_ctx[best]);
vec = (kdm_ctx[best].s1dat & SA_S1H_VEC) << 2;
n = kdm_node (best);
sim_debug (DBG_REQ, &kdm_dev[best], "interrupt acknowledge (XMI node %X, IPL %X, CPU %X), vector %03X\n",
           n, l + IPL_HMIN, cpu, vec);
return (int32) vec;
}

void kdm_update_int (MSC *cp)                           /* (requests are polled */
{                                                       /* by eval_int) */
sim_debug (DBG_TRC, rq_devmap[cp->cnum], "kdm_update_int: irq %d\n", cp->irq);
}

/* XMI node registers (other than XDEV, XBER, XFADR: vax_xmi.c) */

static t_bool kdm_xmi_rd (XMI_NODE *xn, uint32 ofs, uint32 *val)
{
int32 k = kdm_idx (xn);

switch (ofs) {

    case KOFM_XCOMM:
    case KOFM_R2C:
    case KOFM_R4C:
        *val = 0;
        break;

    case KOFM_IP:                                       /* a read polls */
        *val = 0;
        if (!sim_is_running)                            /* (not EXAMINE XMI) */
            break;
        rq_ip_read (RQ_KDM_CIDX + k);
        break;

    case KOFM_SA:
        *val = kdm_ctx[k].sa & 0xFFFF;
        break;

    case KOFM_IDEST:
        *val = kdm_x[k].idest;
        break;

    default:
        return FALSE;                                   /* NO ACK */
        }
sim_debug (DBG_REG, &kdm_dev[k], "kdm_rd (+%02X) = %08X\n", ofs, *val);
return TRUE;
}

static t_bool kdm_xmi_wr (XMI_NODE *xn, uint32 ofs, uint32 val, int32 lnt)
{
int32 k = kdm_idx (xn);
uint32 vmask = xmi_wr_vmask;                            /* the bytes written */

sim_debug (DBG_REG, &kdm_dev[k], "kdm_wr (+%02X, mask %08X) = %08X\n", ofs, vmask, val);
switch (ofs) {

    case KOFM_XCOMM:
    case KOFM_R2C:
    case KOFM_R4C:
        break;

    case KOFM_IP:
        if ((vmask & 0xFFFF) == 0)                      /* upper half (+42): */
            break;                                      /* ignored */
        if ((val & 0xFFFF) == 0)                        /* 0: poll */
            rq_ip_read (RQ_KDM_CIDX + k);
        else {                                          /* else initialize */
            sim_debug (DBG_INI, &kdm_dev[k], "IP write %04X: initialization\n", val & 0xFFFF);
            kdm_ctx[k].ctype = KDM70_CTYPE;
            rq_reset (&kdm_dev[k]);
            }
        break;

    case KOFM_SA:
        if (vmask & 0xFFFF)                             /* <15:0> */
            rq_sa_write (RQ_KDM_CIDX + k, (int32) (val & 0xFFFF));
        break;

    case KOFM_IDEST:
        kdm_x[k].idest = ((kdm_x[k].idest & ~vmask) | (val & vmask)) & KDM_IDEST_RW;
        sim_debug (DBG_INI, &kdm_dev[k], "interrupt destination %05X: CPUs %04X, IPL %X\n",
                   kdm_x[k].idest, kdm_x[k].idest & 0xFFFF, kdm_level (k) + IPL_HMIN);
        break;

    default:
        return FALSE;                                   /* NO ACK */
        }
return TRUE;
}

/* Node reset (XBER NRST): the self-test passes at once (STF stays clear),
   then the port is uninitialized (step 1); IDEST cleared (decided by
   Claude: PUDRIVER writes it after each reset) */

static void kdm_node_reset (int32 k, const char *why)
{
sim_debug (DBG_INI, &kdm_dev[k], "node reset (%s)\n", why);
kdm_x[k].xn.xber = kdm_x[k].xn.xber & XBER_NHALT;       /* NRST done, errors gone */
kdm_x[k].xn.xfadr = 0;
kdm_x[k].idest = 0;
kdm_ctx[k].ctype = KDM70_CTYPE;
rq_reset (&kdm_dev[k]);
}

static void kdm_xmi_ctl (XMI_NODE *xn, uint32 bit)
{
int32 k = kdm_idx (xn);

if (bit == XBER_NRST)
    kdm_node_reset (k, "XBER NRST");
else
    sim_debug (DBG_INI, &kdm_dev[k], "XBER NHALT set (no effect)\n");
}

static void kdm_xn_init (int32 k)
{
KDM_CTX *x = &kdm_x[k];

x->xn.name = "KDM70";
x->xn.dev = &kdm_dev[k];
x->xn.xdev = KDM_XDEV;
x->xn.xber_impl = KDM_XBER_IMPL;
x->xn.cmdr = TRUE;
x->xn.rd = &kdm_xmi_rd;
x->xn.wr = &kdm_xmi_wr;
x->xn.ctl = &kdm_xmi_ctl;
x->xn.nses = NULL;
x->xn.ctx = x;
}

/* Device reset (power-up, RESET): as after a node reset */

t_stat kdm_reset (DEVICE *dptr)
{
int32 k = (int32) (dptr - kdm_dev);

kdm_xn_init (k);
kdm_x[k].xn.xber = 0;
kdm_x[k].xn.xfadr = 0;
kdm_x[k].idest = 0;
kdm_ctx[k].cnum = RQ_KDM_CIDX + k;
kdm_ctx[k].ctype = KDM70_CTYPE;
return rq_reset (dptr);
}

/* The enabled KDM70s into the XMI node table (the system's build_dib_tab,
   after the CPUs, memories and DWMBAs): the node of the processor module,
   and the next slot free for the SI module */

t_stat kdm_build_tab (void)
{
int32 k, j, n;
t_stat r;

for (k = 0; k < RQ_KDM_NUM; k++) {
    if (kdm_dev[k].flags & DEV_DIS)
        continue;
    if (kdm_x[k].xn.rd == NULL)                         /* before its first reset */
        kdm_xn_init (k);
    n = kdm_node (k);
    if ((r = xmi_add_node (&kdm_x[k].xn, n)) != SCPE_OK)
        return sim_messagef (r, "%s: the KDM70 needs XMI node %X (SET %s NODE=n)\n",
                             kdm_dev[k].name, n, kdm_dev[k].name);
    }
for (k = 0; k < RQ_KDM_NUM; k++) {                      /* the SI modules' slots */
    if (kdm_dev[k].flags & DEV_DIS)
        continue;
    n = kdm_node (k) + 1;
    if (xmi_tab[n] != NULL)
        return sim_messagef (SCPE_STOP, "%s: the KDM70's SI module needs XMI slot %X, which %s uses (SET %s NODE=n)\n",
                             kdm_dev[k].name, n, xmi_tab[n]->name, kdm_dev[k].name);
    for (j = 0; j < RQ_KDM_NUM; j++) {
        if ((j != k) && !(kdm_dev[j].flags & DEV_DIS) && (kdm_node (j) + 1 == n))
            return sim_messagef (SCPE_STOP, "%s and %s: both KDM70s at XMI node %X\n",
                                 kdm_dev[k].name, kdm_dev[j].name, kdm_node (k));
        }
    }
for (k = 0; k < RQ_KDM_NUM; k++) {                      /* the tape sides */
    const char *why;
    int32 tp, dp, u;

    if (!tq_kdm_enabled (k))
        continue;
    if (kdm_dev[k].flags & DEV_DIS)
        return sim_messagef (SCPE_STOP, "%s: the KDM70's tape side needs %s enabled (SET %s ENABLED)\n",
                             sim_dname (kdm_tape_dev (k)), kdm_dev[k].name, kdm_dev[k].name);
    if (!sim_sound_enabled ())                          /* port rules: realism mode */
        continue;
    tp = tq_kdm_ports (k, &why);
    if (tp < 0)
        return sim_messagef (SCPE_STOP, "%s: %s (realism mode)\n", sim_dname (kdm_tape_dev (k)), why);
    for (u = 0, dp = 0; u < (int32) (kdm_dev[k].numunits - 2); u++) {
        if (!(kdm_dev[k].units[u].flags & UNIT_DIS))
            dp = dp + 1;
        }
    if ((dp + tp) > KDM70_MAX_UNITS)
        return sim_messagef (SCPE_STOP, "%s and %s: the disks (%d) and tape formatters (%d) need %d SDI/STI ports, a KDM70 has %d (realism mode)\n",
                             kdm_dev[k].name, sim_dname (kdm_tape_dev (k)), dp, tp, dp + tp, KDM70_MAX_UNITS);
    }
return SCPE_OK;
}

/* SET KDMx NODE=n: the processor module's slot, 1-D (the SI module takes
   the next one) */

t_stat kdm_set_node (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
int32 k = uptr->cnum - RQ_KDM_CIDX;
t_stat r;
uint32 n;

if ((k < 0) || (k >= RQ_KDM_NUM))
    return SCPE_IERR;
if ((cptr == NULL) || (*cptr == 0))
    return sim_messagef (SCPE_ARG, "%s: NODE=n expected (XMI node 1-D)\n", kdm_dev[k].name);
n = (uint32) get_uint (cptr, 16, 0xD, &r);
if ((r != SCPE_OK) || (n < 1))
    return sim_messagef (SCPE_ARG, "%s: the XMI node is 1 to D (the SI module takes the next slot)\n",
                         kdm_dev[k].name);
kdm_dib[k].ba = n;
return SCPE_OK;
}

/* The tape side (known issue 232): TMSCP packets go to the tape server
   in pdp11_tq.c (a hosted context per KDM70, devices KDMT-KDMDT), which
   sends its responses back through this port (kdm_tape_put, with its
   own credits), transfers data through kdm_tape_xfer and stops the port
   with kdm_tape_fatal.  With the tape device disabled, rq_tmscp_none
   answers (no units). */

static t_bool kdm_tmscp (MSC *cp, uint16 pkt)
{
int32 k = cp->cnum - RQ_KDM_CIDX;
uint16 d[RQ_PKT_SIZE_W];

if (!tq_kdm_enabled (k))                                /* no tape device */
    return rq_tmscp_none (cp, pkt);
memcpy (d, cp->pak[pkt].d, sizeof (d));                 /* the command, then */
rq_enqh (cp, &cp->freq, pkt);                           /* this port's packet */
cp->pbsy = cp->pbsy - 1;                                /* is free again */
return tq_kdm_cmd (k, d);
}

t_bool kdm_tape_put (int32 k, uint16 *d)                /* a response of the */
{                                                       /* tape server */
MSC *cp = &kdm_ctx[k];
uint16 pkt;

if (cp->csta != CST_UP) {                               /* port not up: dropped */
    sim_debug (DBG_REQ, &kdm_dev[k], "TMSCP response %04X dropped: port not up\n", d[RSP_OPF]);
    return OK;
    }
if (!rq_deqf (cp, &pkt))                                /* (none free: fatal) */
    return ERR;
memcpy (cp->pak[pkt].d, d, RQ_PKT_SIZE);
return rq_putpkt (cp, pkt, TRUE);
}

void kdm_tape_fatal (int32 k, uint32 err)
{
rq_fatal (&kdm_ctx[k], (uint16) err);
}

/* Tape data transfer: physical, or mapped (bit 31: the map field has the
   physical address of the buffer's PTEs), split at pages as rq_readb */

int32 kdm_tape_xfer (int32 k, uint32 ba, uint32 ma, int32 bc, uint8 *buf, t_bool wr)
{
MSC *cp = &kdm_ctx[k];
int32 lbc, t, tbc = 0;
uint32 pba;

if (ba & RQ_MAPXFER) {                                  /* mapped xfer? */
    while (tbc < bc) {
        if (!rq_map_ba (cp, ba, ma, &pba))              /* get physical ba */
            return (bc - tbc);
        lbc = 0x200 - (ba & VA_M_OFF);                  /* bc for this tx */
        if (lbc > (bc - tbc))
            lbc = (bc - tbc);
        t = kdb_xfer (&kdm_dev[k], pba, lbc, buf, wr);
        tbc += (lbc - t);                               /* bytes xfer'd so far */
        if (t)                                          /* incomplete xfer? */
            return (bc - tbc);
        ba += lbc;
        buf += lbc;
        }
    return 0;
    }
return kdb_xfer (&kdm_dev[k], ba, bc, buf, wr);         /* unmapped xfer */
}

void kdm_tape_show (FILE *st, int32 k)                  /* SHOW KDMT KDM70 */
{
if (kdm_dev[k].flags & DEV_DIS)
    fprintf (st, "on %s (disabled)", kdm_dev[k].name);
else fprintf (st, "on %s (XMI node %X)", kdm_dev[k].name, kdm_node (k));
}

void kdm_help_intro (FILE *st)
{
fprintf (st, "KDM70 XMI MSCP Disk Controller (KDM, KDMB, KDMC, KDMD)\n\n");
fprintf (st, "The KDM70 is the disk and tape controller of the XMI: one XMI node (device\n");
fprintf (st, "type 0C22) whose processor module is in the node's slot and whose SI module\n");
fprintf (st, "takes the next slot.  It has eight SDI/STI ports for disks (these devices,\n");
fprintf (st, "RA81 by default) and tapes (the devices KDMT, KDMBT, KDMCT, KDMDT, see\n");
fprintf (st, "HELP KDMT).  The four KDM70s are disabled by default; their default XMI\n");
fprintf (st, "nodes are B, 3, 5 and 7:\n\n");
fprintf (st, "   sim> SET CPU VMB=vmb.exe     (VMS V5.5's [SYSEXE]VMB.EXE)\n");
fprintf (st, "   sim> SET KDM ENABLED\n");
fprintf (st, "   sim> SET KDM NODE=B          (XMI node 1-D; slot C must be free)\n");
fprintf (st, "   sim> ATTACH KDM0 vms.dsk\n");
fprintf (st, "   sim> BOOT KDM0\n\n");
fprintf (st, "BOOT KDMn starts VMB with the KDM70 boot code (R0 = 43, BTD$K_KDM70) and the\n");
fprintf (st, "KDM70's XMI node in R1<7:4>.  SIMH's built-in VMB has no KDM70 boot code, so\n");
fprintf (st, "BOOT needs SET CPU VMB=file with the VMB.EXE of VMS V5.5 or later.  VMS names\n");
fprintf (st, "the port PUAn and the disks DUAn (DUBn ... when other MSCP ports are\n");
fprintf (st, "configured first).  The KDM70 interrupts the CPUs that VMS names in its\n");
fprintf (st, "register +48 (EXAMINE KDM IDEST).  SET KDM DEBUG=REG traces its node\n");
fprintf (st, "registers, DEBUG=INIT the initialization, DEBUG=REQ the interrupts and\n");
fprintf (st, "packets.\n\n");
}

#endif /* RQ_KDM */
