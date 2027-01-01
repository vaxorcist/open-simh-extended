/* open-simh-extended/PDP11/pdp11_vsv.c  v1

   pdp11_vsv.c: VSV21 graphics controller simulator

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

   vsv          VSV21 (M7656) Q22-bus graphics controller
   vsl          its serial lines: host port, pointing device port, transparent port

   31-Dec-2026  Ulli and Claude (Anthropic)  New device
*/

/* The VSV21 is a quad Q22-bus module with a 68000 processor, an HD63484 Advanced CRT Controller, a colour
   look-up table (16 of 4096 colours), DMA, non-volatile RAM and four serial ports.  Its ROM contains the
   self-test, micro-diagnostics and a VT220 emulator, so that the board can be the console terminal of its
   own computer.  DEC's host software loads further programs into the board.

   No dump of the ROM is known.  This simulation therefore provides the functions of the ROM in C, as far as
   they are documented: by the manuals, by the listing of DEC's diagnostic CZVSWA0, by its successor
   CZVSWB0 and by the MicroVAX diagnostic NAVVA.  The last two run here without errors.  Programs
   of the host for the 68000 and drawing commands for the ACRTC are really executed (pdp11_vsv_cpu.c,
   hd63484.c).

   Registers (standard address 17772010, floating vector, BR4):

   +0   read: low 16 bits of the last DMA address; write: initialize the module
   +2   read: status; write: command
   +4   parameter register, both ways
   +6   not used

   Status register: 15 SVL status valid, 14 ERR module was reset, 13 PRY parameter ready, 12 CRY controller
   ready.  Each access by the host clears SVL until the firmware has reacted.  With interrupts enabled,
   SVL requests one when it is set: two bits select those with and without a parameter.

   Status packets: word 0 = type (high byte) and number of the following words (low byte).  They are read
   through the parameter register; or, after the host has defined its buffers, written into
   the status buffer.  Then the parameter register contains 100000, and the host acknowledges with a
   command.

   Addresses of the 68000 known from the diagnostics: ROM at 0, NVRAM at 8000, DUART with the NVRAM store
   signal (output 7) at A00021-A0003F, colour table at A00060-A0007E (hexadecimal).  The place and size of
   the RAM, the size of the pages in the host's commands, the contents of the error packets and the type of
   the packet after a successful DMA are assumptions; DEC's software for the board will show them.
*/

#if defined (VM_VAX)                                    /* VAX version */
#include "vax_defs.h"
#elif defined (VM_PDP10)                                /* PDP10 version */
#error "VSV21 is not supported on the PDP-10!"
#else                                                   /* PDP-11 version */
#include "pdp11_defs.h"
extern uint32 cpu_opt;
#endif

#include "sim_tmxr.h"
#include "pdp11_vsv.h"
#include "pdp11_vsv_font.h"

extern t_stat (*sim_con_wired_in) (void);
extern t_bool (*sim_con_wired_out) (int32 c);

/* Status register */

#define VS_SVL         0100000
#define VS_ERR         0040000
#define VS_PRY         0020000
#define VS_CRY         0010000

/* Commands of the host */

#define PI_IDM          0000400                         /* request the firmware's identification */
#define PI_SEN          0001000                         /* buffers were defined */
#define PI_CAN          0001001                         /* buffers are cancelled */
#define PI_INT          0001400                         /* interrupts: bit 1 = when a parameter is ready, */
                                                        /* bit 0 = when the controller is ready, none = disable */
#define PI_TST          0002000                         /* start a micro-diagnostic */
#define PI_CMA          0002400                         /* command in the command buffer */
#define PI_ACK          0003000                         /* status packet was read */
#define PI_AVA          0100000                         /* to the host: packet in the status buffer */

/* Commands in the command buffer */

#define DI_RDA          0002101                         /* read data */
#define DI_WOD          0002102                         /* write data */
#define DI_RRA          0002103                         /* read RAM */
#define DI_WRA          0002104                         /* write RAM */

/* Types of status packets.  The one of DMA is not documented. */

#define ST_DMA          0002                            /* DMA was done */
#define ST_ERP          0005                            /* error */
#define ST_IDM          0010                            /* identification */
#define ST_MIC          0011                            /* result of a micro-diagnostic */
#define ST_ERS          0176                            /* error log, firmware stops */
#define ST_ERL          0177                            /* error log */

#define ERS_WORDS       9                               /* words in the packet of a fatal error */
#define ERC_CMD         1                               /* error codes: undefined command */
#define ERC_NXM         2                               /* memory of the host did not answer */
#define ERC_ARG         3                               /* wrong parameter */

/* Micro-diagnostics */

#define MD_ALL          0                               /* all the following up to 10 */
#define MD_ROM          1
#define MD_NVC          2                               /* NVRAM checksum */
#define MD_DUB          9                               /* DUART basic and full test: need loopback connectors */
#define MD_DUF          10
#define MD_PORT         11                              /* write to and read from a serial port */
#define MD_PICT         12                              /* execute drawing commands */
#define MD_NVW          13                              /* NVRAM read and write */
#define MD_CODE         14                              /* execute a 68000 program */

#define MDM_WR          1                               /* mask for the port test: write */
#define MDM_RD          2                               /* read */
#define MDM_LOOP        8                               /* local loopback in the DUART */
#define MD_PAGE         120                             /* RAM page of the test data */

/* Serial ports */

#define PORT_KBD        0
#define PORT_HOST       1
#define PORT_PNT        2                               /* pointing device */
#define PORT_TRA        3                               /* transparent */
#define VSL_LINES       (3 * VSV_BOARDS)                /* lines of VSL: board * 3 + port - 1 */

/* NVRAM as this firmware uses it */

#define NV_KEY          0                               /* A5 = valid; the diagnostic writes 0F */
#define NV_KBD          1                               /* keyboard version */
#define NV_SUM          2                               /* complement of the sum */

/* Units */

#define VSV_UBD         0                               /* boards: NVRAM file */
#define VSV_UHI         VSV_BOARDS                      /* their host interfaces */
#define VSV_UTK         (2 * VSV_BOARDS)                /* their 60 Hz ticks: units of their own, "disabled",
                                                           so that SET VSV DISABLE doesn't find a busy board */

#define VSV_TICK        16667                           /* us */
#define VSV_HDELAY      60                              /* us, reaction of the firmware */
#define VSV_RDELAY      20000                           /* us, after a reset */

#define IOLN_VSV        010

#define DBG_REG         0x0001
#define DBG_CMD         0x0002
#define DBG_PKT         0x0004
#define DBG_DMA         0x0008
#define DBG_INT         0x0010
#define DBG_SER         0x0020
#define DBG_CPU         0x0040

static VSV_BD vsv_bd[VSV_BOARDS];
VSV_HD vsv_hd[VSV_BOARDS];
static uint32 vsv_num = 1;                              /* boards */
static int32 vsv_con = -1;                              /* board that is the console terminal */
static uint8 vsv_cin[256];                              /* console input typed there */
static uint32 vsv_cinh = 0, vsv_cinn = 0;
static t_bool vsv_cbrk = FALSE;                         /* BREAK pending */

static t_stat vsv_rd (int32 *data, int32 PA, int32 access);
static t_stat vsv_wr (int32 data, int32 PA, int32 access);
static int32 vsv_inta (void);
static t_stat vsv_svc (UNIT *uptr);
static t_stat vsv_hsvc (UNIT *uptr);
static t_stat vsv_reset (DEVICE *dptr);
static t_stat vsv_attach (UNIT *uptr, CONST char *cptr);
static t_stat vsv_detach (UNIT *uptr);
static t_stat vsv_set_num (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat vsv_show_num (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat vsv_set_res (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat vsv_show_res (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat vsv_set_kbd (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat vsv_show_kbd (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat vsv_set_scale (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat vsv_show_scale (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat vsv_set_host (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat vsv_show_host (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat vsv_set_opt (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
static t_stat vsv_show_opt (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat vsv_show_state (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
static t_stat vsv_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
static const char *vsv_description (DEVICE *dptr);
static t_stat vsl_reset (DEVICE *dptr);
static t_bool vsv_alloc (VSV_BD *b);
static void vsv_wire (void);
static t_stat vsl_attach (UNIT *uptr, CONST char *cptr);
static t_stat vsl_detach (UNIT *uptr);
static t_stat vsl_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
static const char *vsl_description (DEVICE *dptr);

/* VSV data structures

   vsv_dev      VSV device descriptor
   vsv_unit     units: boards, host interfaces, ticks
   vsv_reg      registers
   vsv_mod      modifiers
*/

static DIB vsv_dib = {
    IOBA_AUTO, IOLN_VSV, &vsv_rd, &vsv_wr,
    1, IVCL (VSV), VEC_AUTO, { &vsv_inta }, IOLN_VSV
    };

#define VSV_UFLAGS      UNIT_ATTABLE

UNIT vsv_unit[] = {
    { UDATA (NULL, VSV_UFLAGS, 0) },
    { UDATA (NULL, VSV_UFLAGS, 0) },
    { UDATA (NULL, VSV_UFLAGS, 0) },
    { UDATA (NULL, VSV_UFLAGS, 0) },
    { UDATA (&vsv_hsvc, UNIT_DIS, 0) },
    { UDATA (&vsv_hsvc, UNIT_DIS, 0) },
    { UDATA (&vsv_hsvc, UNIT_DIS, 0) },
    { UDATA (&vsv_hsvc, UNIT_DIS, 0) },
    { UDATA (&vsv_svc, UNIT_IDLE | UNIT_DIS, 0) },
    { UDATA (&vsv_svc, UNIT_IDLE | UNIT_DIS, 0) },
    { UDATA (&vsv_svc, UNIT_IDLE | UNIT_DIS, 0) },
    { UDATA (&vsv_svc, UNIT_IDLE | UNIT_DIS, 0) }
    };

static REG vsv_reg[] = {
    { STRDATAD (CSR, vsv_bd[0].csr, 8, 16, 0, VSV_BOARDS, sizeof (VSV_BD), 0, "status registers") },
    { STRDATAD (PAR, vsv_bd[0].pout, 8, 16, 0, VSV_BOARDS, sizeof (VSV_BD), 0, "parameter registers to the host") },
    { STRDATAD (DMA, vsv_bd[0].dmaa, 8, 22, 0, VSV_BOARDS, sizeof (VSV_BD), 0, "last DMA addresses") },
    { STRDATAD (IE, vsv_bd[0].ie, 8, 2, 0, VSV_BOARDS, sizeof (VSV_BD), 0, "interrupts enabled: bit 1 parameter ready, bit 0 controller ready") },
    { STRDATAD (MODE, vsv_bd[0].mode, 8, 2, 0, VSV_BOARDS, sizeof (VSV_BD), 0, "firmware: 0, 1 self-test, 2 test picture, 3 terminal"), REG_HRO },
    { STRDATAD (LEDS, vsv_bd[0].leds, 8, 2, 0, VSV_BOARDS, sizeof (VSV_BD), 0, "LEDs: bit 0 green, bit 1 red") },
    { STRDATAD (KEYBOARD, vsv_bd[0].kbcode, 10, 8, 0, VSV_BOARDS, sizeof (VSV_BD), 0, "keyboard versions") },
    { DRDATAD (NUM, vsv_num, 8, "number of boards"), REG_HRO },
    { DRDATAD (CONSOLE, vsv_con, 8, "board that is the console terminal"), REG_HRO },
    { BRDATAD (BOARDS, ((uint32 *) vsv_bd), 16, 32, sizeof (vsv_bd) / (sizeof (uint32)), "state of the boards"), REG_HRO },
    { GRDATA (DEVADDR, vsv_dib.ba, DEV_RDX, 32, 0), REG_HRO },
    { DRDATAD (DEVLNT, vsv_dib.lnt, 32, "size of the register block"), REG_HRO },
    { GRDATA (DEVVEC, vsv_dib.vec, DEV_RDX, 16, 0), REG_HRO },
    { NULL }
    };

#define OPT_NOVIDEO     0                               /* vsv_set_opt: option * 2 + new state */
#define OPT_NOINIT      1
#define OPT_LOOPBACK    2

static MTAB vsv_mod[] = {
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "DEVICES", "DEVICES=n",
      &vsv_set_num, &vsv_show_num, NULL, "Number of boards (1-4)" },
    { MTAB_XTD|MTAB_VUN|MTAB_VALR, 0, "RESOLUTION", "RESOLUTION={640x480|640x240|512x512|512x256}",
      &vsv_set_res, &vsv_show_res, NULL, "Switches E48-9 and E48-10: resolution" },
    { MTAB_XTD|MTAB_VUN|MTAB_VALR, 0, "HOST", "HOST={CONSOLE|LINE}",
      &vsv_set_host, &vsv_show_host, NULL, "Cable of the host port: console port, or line of VSL" },
    { MTAB_XTD|MTAB_VUN|MTAB_VALR, 0, "KEYBOARD", "KEYBOARD={HOST|US}",
      &vsv_set_kbd, &vsv_show_kbd, NULL, "Keyboard: as the host system's one, or US" },
    { MTAB_XTD|MTAB_VUN, (OPT_NOVIDEO * 2) + 0, "VIDEO", "VIDEO",
      &vsv_set_opt, &vsv_show_opt, NULL, "Show the monitor in a window" },
    { MTAB_XTD|MTAB_VUN, (OPT_NOVIDEO * 2) + 1, NULL, "NOVIDEO",
      &vsv_set_opt, NULL, NULL, "No window" },
    { MTAB_XTD|MTAB_VUN|MTAB_VALR, 0, "SCALE", "SCALE=n",
      &vsv_set_scale, &vsv_show_scale, NULL, "Size of the window: 1 = 640 by 480, 2 = 1280 by 960, ... 4" },
    { MTAB_XTD|MTAB_VUN, (OPT_NOINIT * 2) + 0, "BUSINIT", "BUSINIT",
      &vsv_set_opt, &vsv_show_opt, NULL, "Switch E48-8 on: bus initialize resets the board" },
    { MTAB_XTD|MTAB_VUN, (OPT_NOINIT * 2) + 1, NULL, "NOBUSINIT",
      &vsv_set_opt, NULL, NULL, "Switch E48-8 off: bus initialize is ignored" },
    { MTAB_XTD|MTAB_VUN, (OPT_LOOPBACK * 2) + 1, "LOOPBACK", "LOOPBACK",
      &vsv_set_opt, &vsv_show_opt, NULL, "Loopback connectors on the serial ports" },
    { MTAB_XTD|MTAB_VUN, (OPT_LOOPBACK * 2) + 0, NULL, "NOLOOPBACK",
      &vsv_set_opt, NULL, NULL, "Remove the loopback connectors" },
    { MTAB_XTD|MTAB_VUN|MTAB_NMO, 0, "STATE", NULL,
      NULL, &vsv_show_state, NULL, "State of the board" },
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "VIDEO", NULL,
      NULL, &vid_show_video, NULL, "Video capabilities of the host system" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, IOLN_VSV, "CSR", "CSR",
      &set_addr, &show_addr, NULL, "Bus address" },
    { MTAB_XTD|MTAB_VDV, 1, NULL, "AUTOCONFIGURE",
      &set_addr_flt, NULL, NULL, "Automatic configuration of address and vector" },
    { MTAB_XTD|MTAB_VDV|MTAB_VALR, 0, "VECTOR", "VECTOR",
      &set_vec, &show_vec, NULL, "Interrupt vector" },
    { 0 }
    };

static DEBTAB vsv_debug[] = {
    { "REG", DBG_REG, "Register accesses" },
    { "CMD", DBG_CMD, "Commands of the host" },
    { "PACKET", DBG_PKT, "Status packets" },
    { "DMA", DBG_DMA, "DMA" },
    { "INT", DBG_INT, "Interrupts" },
    { "SERIAL", DBG_SER, "Characters of the serial ports" },
    { "CPU", DBG_CPU, "Input and output of 68000 programs" },
    { "VMOUSE", SIM_VID_DBG_MOUSE, "Video mouse" },
    { "VKEY", SIM_VID_DBG_KEY, "Video keyboard" },
    { "VVIDEO", SIM_VID_DBG_VIDEO, "Video window" },
    { 0 }
    };

DEVICE vsv_dev = {
    "VSV", vsv_unit, vsv_reg, vsv_mod,
    3 * VSV_BOARDS, DEV_RDX, 8, 1, DEV_RDX, 8,
    NULL, NULL, &vsv_reset,
    NULL, &vsv_attach, &vsv_detach,
    &vsv_dib, DEV_DISABLE | DEV_DIS | DEV_QBUS | DEV_DEBUG, 0,
    vsv_debug, NULL, NULL, &vsv_help, NULL, NULL,
    &vsv_description
    };

/* VSL data structures: serial lines */

static TMLN vsl_ldsc[VSL_LINES] = { { 0 } };
static TMXR vsl_mux = { 3, 0, 0, vsl_ldsc };

UNIT vsl_unit = { UDATA (NULL, UNIT_ATTABLE, 0) };

static REG vsl_reg[] = {
    { NULL }
    };

static MTAB vsl_mod[] = {
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 1, "CONNECTIONS", NULL,
      NULL, &tmxr_show_cstat, (void *) &vsl_mux, "Connections of the lines" },
    { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "STATISTICS", NULL,
      NULL, &tmxr_show_cstat, (void *) &vsl_mux, "Statistics of the lines" },
    { 0 }
    };

DEVICE vsl_dev = {
    "VSL", &vsl_unit, vsl_reg, vsl_mod,
    1, 10, 31, 1, 8, 8,
    NULL, NULL, &vsl_reset,
    NULL, &vsl_attach, &vsl_detach,
    NULL, DEV_DIS | DEV_NOSAVE | DEV_MUX, 0,
    NULL, NULL, NULL, &vsl_help, NULL, (void *) &vsl_mux,
    &vsl_description
    };

/* Default colours: names from the User Guide, 3.7.1.1; the intensities are not documented there */

static const uint16 def_clut[16] = {
    0x000, 0x00F, 0xF00, 0x90F, 0x060, 0x06F, 0xF80, 0xC9F,
    0x0A0, 0x8CF, 0xFB6, 0xF9B, 0x0F0, 0xF0F, 0xFF0, 0xFFF };

static const struct {
    uint32 w, h;
    } vsv_res[4] = {                                    /* index: E48-9, E48-10 */
    { 640, 240 }, { 640, 480 }, { 512, 256 }, { 512, 512 } };

/* Interrupts: one request per board on a common line */

static void vsv_upd_int (void)
{
uint32 i;

for (i = 0; i < vsv_num; i++)
    if (vsv_bd[i].irq) {
        SET_INT (VSV);
        return;
        }
CLR_INT (VSV);
}

static int32 vsv_inta (void)
{
uint32 i;

for (i = 0; i < vsv_num; i++)
    if (vsv_bd[i].irq) {
        vsv_bd[i].irq = FALSE;
        vsv_upd_int ();
        sim_debug (DBG_INT, &vsv_dev, "board %d: interrupt\n", i);
        return vsv_dib.vec + (int32)(i * 4);
        }
return 0;
}

/* Status register: the firmware makes the bits valid.  The controller is not ready while a parameter
   waits for the host (the MicroVAX diagnostic NAVVA compares all four bits). */

static void vsv_valid (VSV_BD *b)
{
b->csr |= VS_SVL | ((b->csr & VS_PRY) ? 0 : VS_CRY);
if (b->ie & ((b->csr & VS_PRY) ? 2 : 1)) {
    b->irq = TRUE;
    vsv_upd_int ();
    }
sim_debug (DBG_REG, &vsv_dev, "board %d: status %06o\n", b->num, b->csr);
}

static void vsv_busy (VSV_BD *b)                        /* access by the host: firmware has to react */
{
b->csr &= ~(VS_SVL | VS_CRY);
if (b->ready)
    sim_activate_after (&vsv_unit[VSV_UHI + b->num], VSV_HDELAY);
}

/* DMA: words between the host's memory and the board.  Returns FALSE if memory did not answer. */

static t_bool vsv_dma (VSV_BD *b, uint32 ba, uint32 words, uint16 *buf, t_bool wr)
{
int32 left = wr ? Map_WriteW (ba, (int32)(words * 2), buf) : Map_ReadW (ba, (int32)(words * 2), buf);

b->dmaa = (ba + (words * 2) - (uint32)left) & 017777777;
sim_debug (DBG_DMA, &vsv_dev, "board %d: DMA %s host memory %08o, %d words%s\n", b->num,
    wr ? "to" : "from", ba, words, left ? ": no answer" : "");
return (left == 0);
}

/* Status packets */

static void vsv_packet (VSV_BD *b, uint32 type, uint32 n, const uint16 *d)
{
uint16 *p;

if (b->pktn >= VSV_PKT) {                               /* cannot happen: commands wait for the host */
    sim_debug (DBG_PKT, &vsv_dev, "board %d: packet lost\n", b->num);
    return;
    }
p = b->pkt[b->pktn++];
p[0] = (uint16)((type << 8) | n);
if (n)
    memcpy (&p[1], d, n * sizeof (*d));
sim_debug (DBG_PKT, &vsv_dev, "board %d: status packet type %o, %d words, %06o\n", b->num, type, n, n ? d[0] : 0);
}

static void vsv_error (VSV_BD *b, uint32 type, uint32 code, uint32 info)
{
uint16 d[ERS_WORDS];                                    /* only the lengths are known (from NAVVA) */

memset (d, 0, sizeof (d));
d[0] = (uint16)code;
d[1] = (uint16)info;
vsv_packet (b, type, (type == ST_ERS) ? ERS_WORDS : 2, d);
if (type == ST_ERS)
    b->stop = TRUE;                                     /* only a reset helps */
}

/* Offer the next word or packet to the host */

static void vsv_offer (VSV_BD *b)
{
uint16 *p = b->pkt[0];

if ((b->pktn == 0) || b->ackw || (b->csr & VS_PRY))
    return;
if (b->dma) {
    uint32 n = (uint32)(p[0] & 0377) + 1;

    if (n > b->sblen)
        n = b->sblen;
    vsv_dma (b, b->sbuf, n, p, TRUE);
    b->pout = PI_AVA;
    b->ackw = TRUE;
    }
else
    b->pout = p[b->pkti];
b->csr |= VS_PRY;
}

static void vsv_next (VSV_BD *b)                        /* first packet is done */
{
if (b->pktn > 0) {
    b->pktn--;
    memmove (b->pkt[0], b->pkt[1], b->pktn * sizeof (b->pkt[0]));
    }
b->pkti = 0;
}

/* NVRAM */

static uint32 nv_sum (const uint8 *nv)
{
uint32 i, s = 0;

for (i = 0; i < VSV_NVSIZE; i++)
    if (i != NV_SUM)
        s += nv[i];
return ~s & 0xFF;
}

static void nv_recall (VSV_BD *b)                       /* power up: take the stored parameters */
{
memcpy (b->nv, b->nvs, sizeof (b->nv));
b->nvok = (b->nv[NV_KEY] == 0xA5) && (b->nv[NV_SUM] == nv_sum (b->nv));
b->kbcode = b->nvok ? b->nv[NV_KBD] : 0;
}

static void nv_store (VSV_BD *b)                        /* store signal */
{
UNIT *uptr = &vsv_unit[VSV_UBD + b->num];

memcpy (b->nvs, b->nv, sizeof (b->nvs));
b->nvcnt++;
if (uptr->flags & UNIT_ATT) {
    rewind (uptr->fileref);
    sim_fwrite (b->nvs, 1, sizeof (b->nvs), uptr->fileref);
    fflush (uptr->fileref);
    }
}

static void nv_save (VSV_BD *b)                         /* firmware saves its parameters */
{
b->nv[NV_KEY] = 0xA5;
b->nv[NV_KBD] = (uint8)b->kbcode;
b->nv[NV_SUM] = (uint8)nv_sum (b->nv);
nv_store (b);
b->nvok = TRUE;
}

/* 68000 input and output, called by the programs of the host */

uint32 vsv_io_rd (VSV_BD *b, uint32 a)
{
uint32 d = 0;

if ((a >= VSV_NVBASE) && (a < (VSV_NVBASE + VSV_NVSIZE)))
    d = ((uint32)b->nv[a - VSV_NVBASE] << 8) | b->nv[a + 1 - VSV_NVBASE];
sim_debug (DBG_CPU, &vsv_dev, "board %d: 68000 reads %06X: %04X\n", b->num, a, d);
return d;
}

void vsv_io_wr (VSV_BD *b, uint32 a, uint32 d, uint32 mask)
{
sim_debug (DBG_CPU, &vsv_dev, "board %d: 68000 writes %06X: %04X (%04X)\n", b->num, a, d, mask);
if ((a >= VSV_NVBASE) && (a < (VSV_NVBASE + VSV_NVSIZE))) {
    if (mask & 0xFF00)
        b->nv[a - VSV_NVBASE] = (uint8)(d >> 8);
    if (mask & 0x00FF)
        b->nv[a + 1 - VSV_NVBASE] = (uint8)d;
    return;
    }
if ((a >= VSV_CLUT) && (a < (VSV_CLUT + 32))) {         /* bits 4-6 select red, green, blue; 0-3 = intensity */
    uint32 i = (a - VSV_CLUT) >> 1, c = b->clut[i];

    if (d & 0x10)
        c = (c & 0x0FF) | ((d & 0xF) << 8);
    if (d & 0x20)
        c = (c & 0xF0F) | ((d & 0xF) << 4);
    if (d & 0x40)
        c = (c & 0xFF0) | (d & 0xF);
    b->clut[i] = (uint16)c;
    return;
    }
if ((a >= VSV_DUART) && (a < (VSV_DUART + 32)) && (mask & 0x00FF))
    switch ((a - VSV_DUART) >> 1) {

        case 5:                                         /* interrupt mask: 0 stops the blinking */
            b->blink = ((d & 0xFF) != 0);
            break;

        case 14:                                        /* set output bits */
            if (d & 0x80)                               /* output 7: store NVRAM */
                nv_store (b);
            break;
            }
}

/* Serial ports: characters from the board */

static TMLN *vsv_line (VSV_BD *b, uint32 port)
{
return &vsl_ldsc[(b->num * 3) + port - 1];
}

void vsv_send (VSV_BD *b, uint32 port, uint8 c)
{
sim_debug (DBG_SER, &vsv_dev, "board %d: port %d sends %02X\n", b->num, port, c);
if ((port == PORT_HOST) && (vsv_con == (int32)b->num)) { /* cable to the console port */
    if (vsv_cinn < sizeof (vsv_cin))
        vsv_cin[(vsv_cinh + vsv_cinn++) % sizeof (vsv_cin)] = c;
    return;
    }
if (b->txn[port] < VSV_TXQ)
    b->txq[port][(b->txh[port] + b->txn[port]++) % VSV_TXQ] = c;
}

void vsv_break (VSV_BD *b)
{
if (vsv_con == (int32)b->num)
    vsv_cbrk = TRUE;
}

void vsv_bell (VSV_BD *b)
{
if (vsv_hd[b->num].win)
    vid_beep ();
}

/* Received characters */

static void vsv_rcv (VSV_BD *b, uint32 port, uint8 c)
{
sim_debug (DBG_SER, &vsv_dev, "board %d: port %d received %02X\n", b->num, port, c);
if (b->rdon && (b->rdport == port)) {                   /* a micro-diagnostic reads */
    if (b->rdhave < b->rdwant)
        b->rdbuf[b->rdhave++] = c;
    return;
    }
if (port == PORT_HOST)
    vsvt_putc (b, c);
}

/* Console port: called by sim_console.c */

static t_stat vsv_con_in (void)
{
t_stat c;

if (vsv_cbrk) {
    vsv_cbrk = FALSE;
    return SCPE_BREAK;
    }
if (vsv_cinn == 0)
    return SCPE_OK;
c = vsv_cin[vsv_cinh];
vsv_cinh = (vsv_cinh + 1) % sizeof (vsv_cin);
vsv_cinn--;
return c | SCPE_KFLAG;
}

static t_bool vsv_con_out (int32 c)
{
if ((vsv_con < 0) || (vsv_hd[vsv_con].win == NULL))     /* no window: use the normal console */
    return FALSE;
vsv_rcv (&vsv_bd[vsv_con], PORT_HOST, (uint8)c);
return TRUE;
}

/* Window */

static void vsv_open (VSV_BD *b)
{
VSV_HD *h = &vsv_hd[b->num];
char title[40];
t_stat r;

if (h->win || b->novideo || h->winfail || (h->shown == NULL))
    return;
sprintf (title, "VSV21 %d", (int)b->num);
r = vid_open_window (&h->win, &vsv_dev, title, b->w, b->h, SIM_VID_RESIZABLE | SIM_VID_WINDOW_INPUT);
if (r != SCPE_OK) {
    h->win = NULL;
    h->winfail = TRUE;                                  /* do not try again with every reset */
    sim_printf ("VSV%d: no window (%s); the board works without its monitor\n",
        (int)b->num, sim_error_text (r));
    return;
    }
if (b->scale == 0)
    b->scale = 1;
vid_set_display_aspect (h->win, 640 * b->scale, 480 * b->scale); /* the monitor's shape is 4:3 in all resolutions */
h->all = TRUE;
}

static void vsv_close (VSV_BD *b)
{
VSV_HD *h = &vsv_hd[b->num];

if (h->win)
    vid_close_window (h->win);
h->win = NULL;
}

/* Bring the changed lines into the window */

static void vsv_show (VSV_BD *b)
{
VSV_HD *h = &vsv_hd[b->num];
uint32 pal[16], i, x, y, first = 0, n = 0, cur = 0;
uint32 cx = 0, cy = 0, cw = 0, ch = 0, sx0 = 0, sx1 = 0;
uint8 pix[640];
uint32 on = (b->frames >> 5) & 1;                       /* blink phase: about half a second */
t_bool drawn = FALSE;

if (h->win == NULL)
    return;
if (!vsvt_cursor (b, &cx, &cy, &cw, &ch) || on)
    cw = 0;
else
    cur = (cy << 16) | (cx << 1) | 1;
for (i = 0; i < 16; i++) {                              /* colours: the blinking ones alternate */
    uint16 c = (on && b->blink && (b->mode == VSM_TERM) && ((b->bmask >> i) & 1)) ? b->bclut[i] : b->clut[i];

    if (c != h->pal[i]) {
        h->pal[i] = c;
        h->all = TRUE;
        }
    pal[i] = vid_map_rgb_window (h->win, (uint8)(((c >> 8) & 0xF) * 17), (uint8)(((c >> 4) & 0xF) * 17), (uint8)((c & 0xF) * 17));
    }
if (!b->crt.dirty && !h->all && (cur == h->cur))        /* nothing new */
    return;
for (y = 0; y <= b->h; y++) {                           /* consecutive changed lines are drawn together */
    t_bool chg = FALSE;

    if (y < b->h) {
        uint8 *s = &h->shown[y * b->w];

        acrtc_line (&b->crt, y, b->w, pix);
        if (vsvt_selected (b, y, &sx0, &sx1))           /* selected text: reversed */
            for (x = sx0; x < sx1; x++)
                pix[x] ^= 0xF;
        if (cw && (y >= cy) && (y < (cy + ch)))         /* cursor: reversed */
            for (x = cx; x < (cx + cw); x++)
                pix[x] ^= 0xF;
        chg = h->all || (memcmp (s, pix, b->w) != 0);
        if (chg) {
            memcpy (s, pix, b->w);
            if (n == 0)
                first = y;
            for (x = 0; x < b->w; x++)
                h->lbuf[(n * b->w) + x] = pal[pix[x]];
            n++;
            }
        }
    if (!chg && (n > 0)) {
        vid_draw_window (h->win, 0, (int32)first, (int32)b->w, (int32)n, h->lbuf);
        n = 0;
        drawn = TRUE;
        }
    }
if (drawn)
    vid_refresh_window (h->win);
h->cur = cur;
h->all = FALSE;
b->crt.dirty = FALSE;
}

/* Video set-up of the firmware */

static void vsv_video (VSV_BD *b)
{
ACRTC *a = &b->crt;
uint32 i;

acrtc_reset (a);
acrtc_set (a, 0x02, 2 << CCR_V_GBM);                    /* 4 bits per dot */
for (i = 0; i < 4; i++) {                               /* all screens show the same memory */
    acrtc_set (a, 0xC2 + (i * 8), VSV_MW);
    acrtc_set (a, 0xC4 + (i * 8), 0);
    acrtc_set (a, 0xC6 + (i * 8), 0);
    }
acrtc_set (a, 0x84, (b->w / 16) - 1);                   /* horizontal display width */
acrtc_set (a, 0x8A, b->h);                              /* rasters of the base screen */
acrtc_set (a, 0x06, DCR_SE1);
acrtc_set (a, 0x04, OMR_STR);
memcpy (b->clut, def_clut, sizeof (b->clut));
memset (b->bclut, 0, sizeof (b->bclut));                /* blinking text: against the background */
b->bmask = (1u << 9) | (1u << 13);
b->blink = TRUE;
memset (VSV_FB (b), 0, VSV_FBSIZE * sizeof (uint16));
}

/* Test picture of the self-test (Installation Manual, figure 4-2).  It is drawn with commands of the
   ACRTC in 640 by 480 coordinates; DEC's logo at the top is left out. */

static VSV_BD *pb;                                      /* board, and scale factors */
static int32 psx, psy;

#define PX(x)           ((int32)((x) * psx) / 640)
#define PY(y)           ((int32)((y) * psy) / 480)

static void p_cmd (uint32 n, uint32 c, int32 p1, int32 p2)
{
acrtc_cmd (&pb->crt, c);
if (n > 1)
    acrtc_cmd (&pb->crt, (uint32)p1 & 0xFFFF);
if (n > 2)
    acrtc_cmd (&pb->crt, (uint32)p2 & 0xFFFF);
}

static void p_box (int32 x, int32 y, int32 w, int32 h, uint32 c, t_bool fill)
{
p_cmd (2, 0x0801, (int32)(c * 0x1111), 0);              /* colour register 1 */
p_cmd (3, 0x8000, PX (x), -PY (y));                     /* AMOVE */
p_cmd (3, fill ? 0xC000 : 0x9000, PX (x + w) - 1, 1 - PY (y + h)); /* AFRCT, ARCT */
}

static void vsv_text (VSV_BD *b, int32 cx, int32 cy, uint32 fg, uint32 bg, uint32 sx, uint32 sy, const char *s)
{
if (b->h < 480)                                         /* half as many lines */
    sy = (sy + 1) / 2;
vsvt_text (b, PX (cx) - (int32)(strlen (s) * 4 * sx), PY (cy) - (int32)(5 * sy), fg, bg, sx, sy, (const uint8 *)s);
}

static void vsv_picture (VSV_BD *b)
{
int32 i, j;
char s[16];

pb = b;
psx = (int32)b->w;
psy = (int32)b->h;
memset (VSV_FB (b), 0, VSV_FBSIZE * sizeof (uint16));
p_cmd (3, 0x0400, 0x4000, 0);                           /* ORG: base screen, top left */
p_cmd (3, 0x1800, 1, 0xFFFF);                           /* pattern: solid */
p_cmd (2, 0x0805, 0, 0);
p_cmd (2, 0x0806, 0, 0);
p_cmd (2, 0x0807, 0x00F0, 0);
p_box (0, 0, 640, 480, 4, TRUE);                        /* dark green, black lines */
p_cmd (2, 0x0801, 0, 0);
for (i = 8; i < 640; i += 8) {
    p_cmd (3, 0x8000, PX (i), 0);
    p_cmd (3, 0x8800, PX (i), -PY (479));
    }
p_box (0, 0, 640, 480, 15, FALSE);                      /* white border */
p_box (1, 1, 638, 478, 15, FALSE);
for (i = 0; i < 4; i++)                                 /* coloured squares */
    for (j = 0; j < 7; j++) {
        static const int32 col[4] = { 48, 100, 504, 556 };

        p_box (col[i], 124 + (j * 34), 34, 34, (uint32)((i * 7) + j + 1) & 15, TRUE);
        p_box (col[i], 124 + (j * 34), 34, 34, 0, FALSE);
        }
p_box (276, 262, 92, 32, 15, TRUE);                     /* resolution grid */
p_cmd (2, 0x0801, 0, 0);
for (i = PX (276); i < PX (368); i += (i < PX (322)) ? 2 : 4) {
    p_cmd (3, 0x8000, i, -PY (262));
    p_cmd (3, 0x8800, i, -PY (294));
    }
p_cmd (2, 0x0801, 14 * 0x1111, 0);                      /* yellow circle: an ellipse where dots are not square */
for (i = 0; i < 2; i++) {
    int32 rx = PX (96 - i), ry = PY (96 - i);

    p_cmd (3, 0x8000, PX (320), -PY (246));
    acrtc_cmd (&b->crt, 0xAC00);
    acrtc_cmd (&b->crt, (uint32)(rx * rx) / 4);
    acrtc_cmd (&b->crt, (uint32)(ry * ry) / 4);
    acrtc_cmd (&b->crt, (uint32)rx);
    }
vsv_text (b, 320, 214, 2, 16, 3, 4, "VSV21");
p_box (146, 312, 92, 26, b->nvok ? 8 : 2, TRUE);        /* NVRAM: tick on green, X on red */
sprintf (s, "NVRAM %c", b->nvok ? VSV_FNT_TICK : 'X');
vsv_text (b, 192, 325, 15, 16, 1, 2, s);
p_box (221, 424, 38, 38, 2, TRUE);                      /* keyboard version */
sprintf (s, "%02d", (int)b->kbcode);
vsv_text (b, 240, 443, 15, 16, 2, 2, s);
}

/* Firmware: start after power up or reset */

static void vsv_mode (VSV_BD *b, uint32 mode)
{
b->mode = mode;
b->tick = 0;
switch (mode) {

    case VSM_TEST1:
        b->leds = 3;
        vsv_video (b);
        break;

    case VSM_TEST2:
        b->leds = 2;
        break;

    case VSM_PICT:
        b->leds = 1;
        vsv_picture (b);
        break;

    case VSM_TERM:
        b->leds = 1;
        memset (VSV_FB (b), 0, VSV_FBSIZE * sizeof (uint16));
        b->vt.dirty = (1u << VT_ROWS) - 1;              /* what the host sent during the test appears now */
        b->crt.dirty = TRUE;
        break;
        }
}

static void vsv_start (VSV_BD *b)                       /* reset of the board */
{
b->csr = 0;
b->pout = b->cmd = b->pin = 0;
b->cmdv = b->pinv = FALSE;
b->npar = b->pktn = b->pkti = 0;
b->ie = 0;
b->irq = b->dma = b->stop = b->ackw = b->ready = b->rdon = FALSE;
b->dmaa = 0;
memset (b->txn, 0, sizeof (b->txn));
nv_recall (b);
vsvt_reset (b);
vsv_mode (b, VSM_TEST1);
sim_activate_after (&vsv_unit[VSV_UHI + b->num], VSV_RDELAY);
vsv_upd_int ();
}

/* Micro-diagnostics */

static void vsv_result (VSV_BD *b, uint32 r)
{
uint16 d = (uint16)r;

vsv_packet (b, ST_MIC, 1, &d);
}

static uint16 *vsv_page (uint32 page, uint32 words, VSV_BD *b) /* RAM of the host's DMA commands */
{
uint32 a = page * VSV_PAGE;

if ((a < VSV_RAMBASE) || ((a + (words * 2)) > (VSV_RAMBASE + VSV_RAMSIZE)))
    return NULL;
return &VSV_RAM (b)[(a - VSV_RAMBASE) >> 1];
}

static void vsv_rdone (VSV_BD *b)                       /* all characters have arrived */
{
uint16 *p = vsv_page (MD_PAGE, 128, b);
uint32 i;

for (i = 0; i < b->rdwant; i += 2)                      /* the 68000 has its first byte in the high half */
    p[i >> 1] = (uint16)((b->rdbuf[i] << 8) | b->rdbuf[i + 1]);
b->rdon = FALSE;
vsv_result (b, 0);
}

static void vsv_micro (VSV_BD *b)
{
uint32 n = b->par[0], mask = b->par[1], port = b->par[2] & 3, len = b->par[3], r = 0, i, d0;
uint16 *p = vsv_page (MD_PAGE, 128, b);

sim_debug (DBG_CMD, &vsv_dev, "board %d: micro-diagnostic %d, mask %06o, %o, %o\n", b->num, n, mask, b->par[2], len);
switch (n) {

    case MD_ALL: case MD_DUB: case MD_DUF:              /* need the connectors */
        r = b->loopback ? 0 : (1u << PORT_HOST);
        break;

    case MD_PORT:
        if ((len == 0) || (len > sizeof (b->rdbuf))) {
            r = ERC_ARG;
            break;
            }
        b->rdhave = 0;
        if (mask & MDM_WR)
            for (i = 0; i < len; i++) {
                uint8 c = (uint8)((i & 1) ? p[i >> 1] : (p[i >> 1] >> 8));

                if ((mask & MDM_LOOP) || b->loopback)
                    b->rdbuf[b->rdhave++] = c;
                else
                    vsv_send (b, port, c);
                }
        if (mask & MDM_RD) {
            if ((mask & MDM_WR) && (b->rdhave == 0)) {  /* loopback test without a connector */
                r = 1u << port;
                break;
                }
            b->rdport = port;
            b->rdwant = len;
            b->rdon = TRUE;
            if (b->rdhave >= len)
                vsv_rdone (b);
            return;                                     /* the result comes with the last character */
            }
        break;

    case MD_PICT:                                       /* length is in bytes */
        len = b->par[2];
        if (len > (VSV_PAGE * 8)) {
            r = ERC_ARG;
            break;
            }
        b->vt.dirty = 0;
        for (i = 0; i < (len / 2); i++)
            acrtc_cmd (&b->crt, p[i]);
        r = (acrtc_rd (&b->crt, 0) & ACS_CER) ? 1 : 0;
        break;

    case MD_NVW:                                        /* leaves the parameters stored */
        if (!b->nvok)
            b->kbcode = 0;
        nv_save (b);
        break;

    case MD_CODE:
        if (vsv_cpu_call (b, MD_PAGE * VSV_PAGE, 8000000, &d0) != VSV_CPU_OK) {
            sim_debug (DBG_CPU, &vsv_dev, "board %d: 68000 program did not return\n", b->num);
            r = 1;
            }
        break;

    default:                                            /* ROM, NVRAM, RAM, processor, exceptions, ACRTC */
        if (n > MD_CODE)
            r = ERC_ARG;
        break;
        }
vsv_result (b, r);
}

/* Command in the host's command buffer: opcode, address (high, low), length in bytes, RAM page */

static void vsv_command (VSV_BD *b)
{
uint16 c[8];
uint32 ba, n;
uint16 *p;

memset (c, 0, sizeof (c));
n = (b->cblen < 5) ? b->cblen : 5;
if (!b->dma || !vsv_dma (b, b->cbuf, n, c, FALSE)) {
    vsv_error (b, ST_ERS, ERC_NXM, 0);
    return;
    }
ba = ((uint32)(c[1] & 077) << 16) | c[2];
sim_debug (DBG_CMD, &vsv_dev, "board %d: command buffer: %06o, address %08o, length %o, page %o\n", b->num, c[0], ba, c[3], c[4]);
switch (c[0]) {

    case DI_RRA: case DI_WRA:
        n = (uint32)(c[3] + 1) >> 1;
        if ((p = vsv_page (c[4], n, b)) == NULL)
            vsv_error (b, ST_ERL, ERC_ARG, c[4]);
        else if (!vsv_dma (b, ba, n, p, c[0] == DI_RRA))
            vsv_error (b, ST_ERS, ERC_NXM, b->dmaa & 0xFFFF);
        else
            vsv_packet (b, ST_DMA, 0, NULL);
        break;

    default:                                            /* the others belong to programs that the host loads */
        vsv_error (b, ST_ERL, ERC_CMD, c[0]);
        break;
        }
}

/* Host interface: the firmware reacts to an access of the host */

static t_stat vsv_hsvc (UNIT *uptr)
{
VSV_BD *b = &vsv_bd[uptr - &vsv_unit[VSV_UHI]];
static const char id[] = "V2.0SIM";                     /* 4 words with the final 0, first character in the high byte */
uint16 d[4];
uint32 i;

if (!vsv_alloc (b))
    return SCPE_MEM;
b->crt.fb = VSV_FB (b);
if (!b->ready) {                                        /* after a reset */
    b->ready = TRUE;
    b->csr |= VS_ERR;
    vsv_valid (b);
    return SCPE_OK;
    }
if (b->stop && (b->pktn == 0))
    return SCPE_OK;
if (b->pinv) {
    b->pinv = FALSE;
    if (b->npar < 8)
        b->par[b->npar++] = b->pin;
    }
if (b->cmdv) {
    b->cmdv = FALSE;
    sim_debug (DBG_CMD, &vsv_dev, "board %d: command %06o\n", b->num, b->cmd);
    if ((b->mode != VSM_TERM) && ((b->cmd == PI_TST) || (b->cmd == PI_CMA)))
        vsv_mode (b, VSM_TERM);                         /* the host uses the board: end of the test picture */
    switch (b->cmd) {

        case PI_IDM:
            for (i = 0; i < 4; i++)
                d[i] = (uint16)((id[i * 2] << 8) | id[(i * 2) + 1]);
            vsv_packet (b, ST_IDM, 4, d);
            break;

        case PI_SEN:                                    /* command buffer, status buffer: length and high address, low address */
            b->cbuf = ((b->par[0] & 077) << 16) | b->par[1];
            b->cblen = b->par[0] >> 8;
            b->sbuf = ((b->par[2] & 077) << 16) | b->par[3];
            b->sblen = b->par[2] >> 8;
            b->dma = (b->npar >= 4) && (b->sblen > 0);
            sim_debug (DBG_CMD, &vsv_dev, "board %d: command buffer %08o, %d words; status buffer %08o, %d words\n",
                b->num, b->cbuf, b->cblen, b->sbuf, b->sblen);
            break;

        case PI_CAN:
            b->dma = FALSE;
            break;

        case PI_INT: case PI_INT + 1: case PI_INT + 2: case PI_INT + 3:
            b->ie = b->cmd & 3;
            break;

        case PI_TST:
            vsv_micro (b);
            break;

        case PI_CMA:
            vsv_command (b);
            break;

        case PI_ACK:
            if (b->ackw) {
                b->ackw = FALSE;
                vsv_next (b);
                }
            break;

        default:
            vsv_error (b, ST_ERL, ERC_CMD, b->cmd);
            break;
            }
    b->npar = 0;
    }
vsv_offer (b);
vsv_valid (b);
return SCPE_OK;
}

/* Registers */

static t_stat vsv_rd (int32 *data, int32 PA, int32 access)
{
VSV_BD *b = &vsv_bd[((uint32)PA - vsv_dib.ba) / IOLN_VSV];

switch ((PA >> 1) & 3) {

    case 0:                                             /* DMA address */
        *data = b->dmaa & 0177777;
        break;

    case 1:                                             /* status */
        *data = b->csr;
        return SCPE_OK;                                 /* not in the debug output: the host polls it */

    case 2:                                             /* parameter */
        *data = b->pout;
        if ((b->csr & VS_PRY) && (b->csr & VS_SVL)) {
            b->csr &= ~(VS_PRY | VS_ERR);
            if (!b->dma && (++b->pkti > (uint32)(b->pkt[0][0] & 0377)))
                vsv_next (b);
            vsv_busy (b);
            }
        break;

    default:
        *data = 0;
        break;
        }
sim_debug (DBG_REG, &vsv_dev, "board %d: read +%o: %06o\n", b->num, PA & 6, *data);
return SCPE_OK;
}

static t_stat vsv_wr (int32 data, int32 PA, int32 access)
{
VSV_BD *b = &vsv_bd[((uint32)PA - vsv_dib.ba) / IOLN_VSV];

if (access == WRITEB)
    data = (PA & 1) ? (data << 8) : (data & 0377);
sim_debug (DBG_REG, &vsv_dev, "board %d: write +%o: %06o\n", b->num, PA & 6, data);
switch ((PA >> 1) & 3) {

    case 0:                                             /* initialize */
        vsv_start (b);
        break;

    case 1:                                             /* command */
        b->cmd = (uint32)data & 0177777;
        b->cmdv = TRUE;
        b->csr &= ~VS_ERR;
        vsv_busy (b);
        break;

    case 2:                                             /* parameter */
        b->pin = (uint32)data & 0177777;
        b->pinv = TRUE;
        b->csr &= ~VS_ERR;                              /* not in the manual, but NAVVA wants it */
        vsv_busy (b);
        break;
        }
return SCPE_OK;
}

/* LK201 key codes, by position */

static uint8 vsv_lk201 (uint32 k)
{
static const uint8 digit[] = { 0xEF, 0xC0, 0xC5, 0xCB, 0xD0, 0xD6, 0xDB, 0xE0, 0xE5, 0xEA };
static const uint8 letter[] = {
    0xC2, 0xD9, 0xCE, 0xCD, 0xCC, 0xD2, 0xD8, 0xDD, 0xE6, 0xE2, 0xE7, 0xEC, 0xE3,
    0xDE, 0xEB, 0xF0, 0xC1, 0xD1, 0xC7, 0xD7, 0xE1, 0xD3, 0xC6, 0xC8, 0xDC, 0xC3 };
static const uint8 func[] = { 0x56, 0x57, 0x58, 0x59, 0x5A, 0x64, 0x65, 0x66, 0x67, 0x68, 0x71, 0x72 };
static const struct { uint8 key, code; } other[] = {
    { SIM_KEY_BACKQUOTE, 0xBF }, { SIM_KEY_MINUS, 0xF9 }, { SIM_KEY_EQUALS, 0xF5 },
    { SIM_KEY_LEFT_BRACKET, 0xFA }, { SIM_KEY_RIGHT_BRACKET, 0xF6 }, { SIM_KEY_SEMICOLON, 0xF2 },
    { SIM_KEY_SINGLE_QUOTE, 0xFB }, { SIM_KEY_BACKSLASH, 0xF7 }, { SIM_KEY_LEFT_BACKSLASH, 0xC9 },
    { SIM_KEY_COMMA, 0xE8 }, { SIM_KEY_PERIOD, 0xED }, { SIM_KEY_SLASH, 0xF3 },
    { SIM_KEY_BACKSPACE, 0xBC }, { SIM_KEY_TAB, 0xBE }, { SIM_KEY_ENTER, 0xBD }, { SIM_KEY_SPACE, 0xD4 },
    { SIM_KEY_HOME, 0x8A }, { SIM_KEY_INSERT, 0x8B }, { SIM_KEY_DELETE, 0x8C }, { SIM_KEY_END, 0x8D },
    { SIM_KEY_PAGE_UP, 0x8E }, { SIM_KEY_PAGE_DOWN, 0x8F }, { SIM_KEY_UP, 0xAA }, { SIM_KEY_DOWN, 0xA9 },
    { SIM_KEY_LEFT, 0xA7 }, { SIM_KEY_RIGHT, 0xA8 }, { SIM_KEY_CAPS_LOCK, 0xB0 },
    { SIM_KEY_CTRL_L, 0xAF }, { SIM_KEY_CTRL_R, 0xAF }, { SIM_KEY_SHIFT_L, 0xAE }, { SIM_KEY_SHIFT_R, 0xAE },
    { SIM_KEY_ALT_L, 0xB1 }, { SIM_KEY_ALT_R, 0xB1 },
    { SIM_KEY_NUM_LOCK, 0xA1 }, { SIM_KEY_KP_DIVIDE, 0xA2 }, { SIM_KEY_KP_MULTIPLY, 0xA3 },
    { SIM_KEY_KP_SUBTRACT, 0xA4 }, { SIM_KEY_KP_ADD, 0x9C }, { SIM_KEY_KP_ENTER, 0x95 },
    { SIM_KEY_KP_DELETE, 0x94 }, { SIM_KEY_KP_INSERT, 0x92 }, { SIM_KEY_KP_END, 0x96 },
    { SIM_KEY_KP_DOWN, 0x97 }, { SIM_KEY_KP_PAGE_DOWN, 0x98 }, { SIM_KEY_KP_LEFT, 0x99 },
    { SIM_KEY_KP_5, 0x9A }, { SIM_KEY_KP_RIGHT, 0x9B }, { SIM_KEY_KP_HOME, 0x9D },
    { SIM_KEY_KP_UP, 0x9E }, { SIM_KEY_KP_PAGE_UP, 0x9F } };
uint32 i;

if (k <= SIM_KEY_F12)
    return func[k - SIM_KEY_F1];
if (k <= SIM_KEY_9)
    return digit[k - SIM_KEY_0];
if (k <= SIM_KEY_Z)
    return letter[k - SIM_KEY_A];
for (i = 0; i < (sizeof (other) / sizeof (other[0])); i++)
    if (k == other[i].key)
        return other[i].code;
return 0;
}

/* Keyboard while the test picture is shown: number of the keyboard version, Return starts the terminal */

static void vsv_pict_key (VSV_BD *b, const SIM_WINDOW_INPUT *ev)
{
uint32 k = ev->key;

if ((ev->state != SIM_KEYPRESS_DOWN) || (k >= SIM_KEY_UNKNOWN) ||
    ((k >= SIM_KEY_ALT_L) && (k <= SIM_KEY_MENU)))      /* shift, control, ... alone do nothing */
    return;
if ((k >= SIM_KEY_KP_ADD) && (k <= SIM_KEY_KP_DIVIDE)) { /* digits of the keypad */
    static const uint8 kp[] = { 99, 99, 1, 2, 3, 4, 6, 7, 8, 9, 0, 99, 5, 99, 99, 99 };
    uint32 d = kp[k - SIM_KEY_KP_ADD];

    if (d < 10)
        k = SIM_KEY_0 + d;
    }
if (!b->nvok && (k >= SIM_KEY_0) && (k <= SIM_KEY_9)) {
    uint32 n = ((b->kbcode % 10) * 10) + (k - SIM_KEY_0);

    b->kbcode = (n <= 14) ? n : (k - SIM_KEY_0);        /* 15 versions */
    vsv_picture (b);
    return;
    }
vsv_mode (b, VSM_TERM);
b->vt.swallow = TRUE;                                   /* the key itself is not sent to the host */
}

static void vsv_input (VSV_BD *b)
{
SIM_WINDOW_INPUT ev;

while (vid_poll_input_window (vsv_hd[b->num].win, &ev) == SCPE_OK) {
    if (ev.state == SIM_MOUSE_INPUT) {
        if ((b->mode == VSM_TERM) && !b->rdon)
            vsvt_mouse (b, &ev, b->mb);
        b->mx += ev.x_rel;
        b->my += ev.y_rel;
        b->mb = ev.buttons;
        continue;
        }
    if (b->rdon && (b->rdport == PORT_KBD)) {           /* micro-diagnostic reads key codes */
        if (ev.state == SIM_KEYPRESS_DOWN) {
            uint8 c = vsv_lk201 (ev.pos);

            if (c)
                vsv_rcv (b, PORT_KBD, c);
            }
        b->vt.swallow = TRUE;
        continue;
        }
    if (b->mode == VSM_TERM)
        vsvt_key (b, &ev);
    else if (b->mode == VSM_PICT)
        vsv_pict_key (b, &ev);
    }
}

/* Pointing device: the mouse of the window as a trackball.  The format is that of the diagnostic's
   "Measurement Systems" device: 3 bytes with X, Y (6 bits, two's complement) and 3 buttons, of
   which bit 2 is the first. */

static void vsv_mouse (VSV_BD *b)
{
if (!(b->rdon && (b->rdport == PORT_PNT))) {            /* nobody listens */
    b->mx = b->my = 0;
    b->mbs = b->mb;
    return;
    }
while ((b->mx || b->my || (b->mb != b->mbs)) && b->rdon && (b->rdhave < b->rdwant)) {
    int32 x = (b->mx > 31) ? 31 : ((b->mx < -31) ? -31 : b->mx);
    int32 y = (b->my > 31) ? 31 : ((b->my < -31) ? -31 : b->my);

    b->mx -= x;
    b->my -= y;
    b->mbs = b->mb;
    vsv_rcv (b, PORT_PNT, (uint8)(x & 077));
    vsv_rcv (b, PORT_PNT, (uint8)(-y & 077));           /* up is positive */
    vsv_rcv (b, PORT_PNT, (uint8)(((b->mb & 1) << 2) | (b->mb & 2) | ((b->mb >> 2) & 1)));
    }
}

/* Lines of VSL */

static void vsv_lines (VSV_BD *b)
{
uint32 port, n;
int32 c;

for (port = PORT_HOST; port <= PORT_TRA; port++) {
    TMLN *lp = vsv_line (b, port);

    if (lp->conn == 0) {
        b->txn[port] = 0;                               /* nothing connected */
        continue;
        }
    lp->rcve = 1;
    for (n = 0; (n < 512) && ((c = tmxr_getc_ln (lp)) != 0); n++)
        if (((c & SCPE_BREAK) == 0) && !((port == PORT_HOST) && (vsv_con == (int32)b->num)))
            vsv_rcv (b, port, (uint8)c);
    while (b->txn[port] > 0) {
        if (tmxr_putc_ln (lp, b->txq[port][b->txh[port]]) == SCPE_STALL)
            break;
        b->txh[port] = (b->txh[port] + 1) % VSV_TXQ;
        b->txn[port]--;
        }
    }
}

/* 60 times per second: everything that is not caused by the host */

static t_stat vsv_svc (UNIT *uptr)
{
VSV_BD *b = &vsv_bd[uptr - &vsv_unit[VSV_UTK]];
VSV_HD *h = &vsv_hd[b->num];

sim_activate_after (uptr, VSV_TICK);
if (h->frames != b->frames) {                           /* RESTORE: only the state of the boards was saved */
    if (!vsv_alloc (b))
        return SCPE_MEM;
    memset (h->fb, 0, VSV_FBSIZE * sizeof (uint16));
    b->crt.fb = h->fb;
    vsv_close (b);                                      /* the resolution can be another one */
    vsv_open (b);
    vsv_wire ();
    vsl_mux.lines = (int32)(vsv_num * 3);
    vsl_dev.flags &= ~DEV_DIS;
    b->vt.dirty = (1u << VT_ROWS) - 1;
    if (b->mode == VSM_PICT)
        vsv_picture (b);
    h->all = TRUE;
    }
b->tick++;
h->frames = ++b->frames;
if (b->num == 0) {
    int32 n = tmxr_poll_conn (&vsl_mux);

    if (n >= 0)
        vsl_ldsc[n].rcve = 1;
    tmxr_poll_rx (&vsl_mux);
    }
if (vsv_hd[b->num].win) {
    vsv_input (b);
    if (vsv_con == (int32)b->num)                       /* pasted text: the console takes single characters */
        vsvt_paste (b, (vsv_cinn < 8) ? (8 - vsv_cinn) : 0);
    else                                                /* line: 9600 baud */
        vsvt_paste (b, (b->txn[PORT_HOST] < 16) ? 16 : 0);
    }
vsv_mouse (b);
vsv_lines (b);
if (b->num == (vsv_num - 1))
    tmxr_poll_tx (&vsl_mux);
if (b->rdon && (b->rdhave >= b->rdwant)) {              /* micro-diagnostic has its data */
    vsv_rdone (b);
    if (b->csr & VS_SVL)
        vsv_busy (b);
    }
if ((b->mode == VSM_TEST1) && (b->tick >= 60))          /* self-test: 1 s and 4 s */
    vsv_mode (b, VSM_TEST2);
else if ((b->mode == VSM_TEST2) && (b->tick >= 240))
    vsv_mode (b, VSM_PICT);
if (b->mode == VSM_TERM)
    vsvt_draw (b);
vsv_show (b);
return SCPE_OK;
}

/* Memory of a board: at the first use */

static t_bool vsv_alloc (VSV_BD *b)
{
VSV_HD *h = &vsv_hd[b->num];

if (h->fb == NULL) {
    h->fb = (uint16 *)calloc (VSV_FBSIZE, sizeof (uint16));
    h->ram = (uint16 *)calloc (VSV_RAMSIZE / 2, sizeof (uint16));
    h->shown = (uint8 *)calloc (640 * 512, 1);
    h->lbuf = (uint32 *)calloc (640 * 512, sizeof (uint32));
    }
return (h->fb != NULL) && (h->ram != NULL) && (h->shown != NULL) && (h->lbuf != NULL);
}

static void vsv_wire (void)                             /* cable to the console port */
{
sim_con_wired_in = (vsv_con >= 0) ? &vsv_con_in : NULL;
sim_con_wired_out = (vsv_con >= 0) ? &vsv_con_out : NULL;
}

/* Reset.  Power up starts all boards; BUSINIT only those with switch E48-8 on. */

static t_stat vsv_reset (DEVICE *dptr)
{
uint32 i;
t_bool dis = ((dptr->flags & DEV_DIS) != 0);
t_bool pup = ((sim_switches & SWMASK ('P')) != 0);

if (dis) {
    vsl_dev.flags |= DEV_DIS;
    tmxr_detach (&vsl_mux, &vsl_unit);
    }
else
    vsl_dev.flags &= ~DEV_DIS;
vsv_dib.lnt = (int32)(vsv_num * IOLN_VSV);
vsl_mux.lines = (int32)(vsv_num * 3);
for (i = 0; i < VSV_BOARDS; i++) {
    VSV_BD *b = &vsv_bd[i];
    t_bool on = !dis && (i < vsv_num);

    vsv_unit[VSV_UBD + i].flags = (i < vsv_num) ? (vsv_unit[VSV_UBD + i].flags & ~UNIT_DIS) :
        (vsv_unit[VSV_UBD + i].flags | UNIT_DIS);
    b->num = i;
    if (!on) {
        sim_cancel (&vsv_unit[VSV_UTK + i]);
        sim_cancel (&vsv_unit[VSV_UHI + i]);
        vsv_close (b);
        b->irq = b->ready = FALSE;
        continue;
        }
    if (VSV_FB (b) == NULL) {                           /* first use */
        if (!vsv_alloc (b))
            return SCPE_MEM;
        acrtc_init (&b->crt, VSV_FB (b), VSV_FBSIZE);
        if (b->w == 0)
            b->res = 1;                                 /* 640 x 480 */
        pup = TRUE;
        }
    b->w = vsv_res[b->res].w;
    b->h = vsv_res[b->res].h;
    vsv_open (b);
    if (pup || !b->noinit || !sim_is_active (&vsv_unit[VSV_UTK + i])) {
        sim_cancel (&vsv_unit[VSV_UHI + i]);
        vsv_start (b);
        }
    if (!sim_is_active (&vsv_unit[VSV_UTK + i]))
        sim_activate_after (&vsv_unit[VSV_UTK + i], VSV_TICK);
    }
if (dis)
    vsv_con = -1;
vsv_wire ();
vsv_upd_int ();
return auto_config (dptr->name, dis ? 0 : (int32)vsv_num);
}

/* NVRAM file */

static t_stat vsv_attach (UNIT *uptr, CONST char *cptr)
{
VSV_BD *b = &vsv_bd[uptr - vsv_unit];
uint8 buf[VSV_NVSIZE];
t_stat r;

if ((uint32)(uptr - vsv_unit) >= VSV_BOARDS)
    return SCPE_NOATT;
r = attach_unit (uptr, cptr);
if (r != SCPE_OK)
    return r;
rewind (uptr->fileref);
if (sim_fread (buf, 1, sizeof (buf), uptr->fileref) == sizeof (buf))
    memcpy (b->nvs, buf, sizeof (b->nvs));              /* used after the next reset of the board */
else if ((uptr->flags & UNIT_RO) == 0) {                /* new file */
    rewind (uptr->fileref);
    sim_fwrite (b->nvs, 1, sizeof (b->nvs), uptr->fileref);
    fflush (uptr->fileref);
    }
if (VSV_FB (b) && (b->mode < VSM_TERM)) {                    /* still in the self-test: as if it had been there before */
    nv_recall (b);
    if (b->mode == VSM_PICT)
        vsv_picture (b);
    }
return SCPE_OK;
}

static t_stat vsv_detach (UNIT *uptr)
{
return detach_unit (uptr);
}

/* SET and SHOW */

static VSV_BD *vsv_ubd (UNIT *uptr)
{
return ((uptr >= vsv_unit) && (uptr < &vsv_unit[VSV_BOARDS])) ? &vsv_bd[uptr - vsv_unit] : NULL;
}

static t_stat vsv_set_num (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
t_stat r;
int32 n;

if (cptr == NULL)
    return SCPE_ARG;
n = (int32)get_uint (cptr, 10, VSV_BOARDS, &r);
if ((r != SCPE_OK) || (n == 0))
    return SCPE_ARG;
if (vsl_unit.flags & UNIT_ATT)
    return sim_messagef (SCPE_ALATT, "Detach VSL first\n");
if (vsv_con >= n)
    vsv_con = -1;
vsv_num = (uint32)n;
return vsv_reset (&vsv_dev);
}

static t_stat vsv_show_num (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
fprintf (st, "%d board%s", (int)vsv_num, (vsv_num == 1) ? "" : "s");
return SCPE_OK;
}

static t_stat vsv_set_res (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
VSV_BD *b = vsv_ubd (uptr);
char s[16];
uint32 i;

if ((b == NULL) || (cptr == NULL))
    return SCPE_ARG;
b->num = (uint32)(uptr - vsv_unit);
for (i = 0; i < 4; i++) {
    sprintf (s, "%dX%d", (int)vsv_res[i].w, (int)vsv_res[i].h);
    if (strcmp (cptr, s) == 0) {
        b->res = i;
        b->w = vsv_res[i].w;
        b->h = vsv_res[i].h;
        if (VSV_FB (b) && ((vsv_dev.flags & DEV_DIS) == 0)) { /* new window, and power up */
            vsv_close (b);
            vsv_open (b);
            vsv_start (b);
            }
        return SCPE_OK;
        }
    }
return SCPE_ARG;
}

static t_stat vsv_show_res (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
VSV_BD *b = vsv_ubd (uptr);
uint32 i;

if (b == NULL)
    return SCPE_OK;
i = b->w ? b->res : 1;
fprintf (st, "%dx%d", (int)vsv_res[i].w, (int)vsv_res[i].h);
return SCPE_OK;
}

static t_stat vsv_set_kbd (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
VSV_BD *b = vsv_ubd (uptr);
char gbuf[CBUFSIZE];

if ((b == NULL) || (cptr == NULL))
    return SCPE_ARG;
cptr = get_glyph (cptr, gbuf, 0);
if (*cptr != 0)
    return SCPE_2MARG;
if (MATCH_CMD (gbuf, "HOST") == 0)
    b->uskbd = FALSE;
else if (MATCH_CMD (gbuf, "US") == 0)
    b->uskbd = TRUE;
else
    return SCPE_ARG;
return SCPE_OK;
}

static t_stat vsv_show_kbd (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
VSV_BD *b = vsv_ubd (uptr);

if (b)
    fprintf (st, "keyboard=%s", b->uskbd ? "US" : "HOST");
return SCPE_OK;
}

static t_stat vsv_set_scale (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
VSV_BD *b = vsv_ubd (uptr);
VID_DISPLAY *win;
t_stat r;
uint32 n;

if ((b == NULL) || (cptr == NULL))
    return SCPE_ARG;
n = (uint32)get_uint (cptr, 10, 4, &r);
if ((r != SCPE_OK) || (n == 0))
    return SCPE_ARG;
b->scale = n;
if ((win = vsv_hd[uptr - vsv_unit].win) != NULL)
    vid_set_display_aspect (win, 640 * n, 480 * n);
return SCPE_OK;
}

static t_stat vsv_show_scale (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
VSV_BD *b = vsv_ubd (uptr);

if (b)
    fprintf (st, "scale=%d", (int)(b->scale ? b->scale : 1));
return SCPE_OK;
}

static t_stat vsv_set_host (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
VSV_BD *b = vsv_ubd (uptr);
int32 n = (int32)(uptr - vsv_unit);

if ((b == NULL) || (cptr == NULL))
    return SCPE_ARG;
if (strcmp (cptr, "CONSOLE") == 0) {
    if (vsv_dev.flags & DEV_DIS)
        return SCPE_UDIS;
    if (vsv_hd[b->num].win == NULL)
        return sim_messagef (SCPE_NOFNC, "VSV%d has no window: it cannot be the console terminal\n", (int)n);
    vsv_con = n;
    }
else if (strcmp (cptr, "LINE") == 0) {
    if (vsv_con == n)
        vsv_con = -1;
    }
else
    return SCPE_ARG;
vsv_cinn = 0;
vsv_cbrk = FALSE;
vsv_wire ();
return SCPE_OK;
}

static t_stat vsv_show_host (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
int32 n = (int32)(uptr - vsv_unit);

if (vsv_con == n)
    fprintf (st, "host port=console");
else
    fprintf (st, "host port=VSL line %d", (int)(n * 3));
return SCPE_OK;
}

static t_stat vsv_set_opt (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
VSV_BD *b = vsv_ubd (uptr);
t_bool on = (val & 1);

if ((b == NULL) || cptr)
    return SCPE_ARG;
b->num = (uint32)(uptr - vsv_unit);
switch (val >> 1) {

    case OPT_NOVIDEO:
        b->novideo = on;
        vsv_hd[b->num].winfail = FALSE;
        if (on) {
            vsv_close (b);
            if (vsv_con == (int32)(uptr - vsv_unit))
                return vsv_set_host (uptr, 0, "LINE", NULL);
            }
        else if (VSV_FB (b) && ((vsv_dev.flags & DEV_DIS) == 0) && !(uptr->flags & UNIT_DIS))
            vsv_open (b);
        break;

    case OPT_NOINIT:
        b->noinit = on;
        break;

    case OPT_LOOPBACK:
        b->loopback = on;
        break;
        }
return SCPE_OK;
}

static t_stat vsv_show_opt (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
VSV_BD *b = vsv_ubd (uptr);

if (b) switch (val >> 1) {

    case OPT_NOVIDEO:
        fprintf (st, b->novideo ? "no video" : (vsv_hd[b->num].win ? "video" : "video, no window"));
        break;

    case OPT_NOINIT:
        fprintf (st, b->noinit ? "BUSINIT ignored" : "BUSINIT");
        break;

    case OPT_LOOPBACK:
        fprintf (st, b->loopback ? "loopback connectors" : "no loopback");
        break;
        }
return SCPE_OK;
}

static t_stat vsv_show_state (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
static const char *mode[] = { "self-test, first part", "self-test, second part", "test picture, waiting for a key", "terminal" };
VSV_BD *b = vsv_ubd (uptr);
uint32 i;

if ((b == NULL) || (VSV_FB (b) == NULL)) {
    fprintf (st, "not started\n");
    return SCPE_OK;
    }
fprintf (st, "firmware: %s\nLEDs: green %s, red %s\n", mode[b->mode], (b->leds & 1) ? "on" : "off", (b->leds & 2) ? "on" : "off");
fprintf (st, "keyboard version %02d, NVRAM %s, stored %d times\n", (int)b->kbcode,
    b->nvok ? "contains parameters" : "is empty", (int)b->nvcnt);
fprintf (st, "host interface: status %06o, interrupts %s, DMA buffers %s%s\n", b->csr, b->ie ? "enabled" : "disabled",
    b->dma ? "defined" : "not defined", b->stop ? ", stopped by an error" : "");
fprintf (st, "colours (RGB):");
for (i = 0; i < 16; i++)
    fprintf (st, " %03X", b->clut[i]);
fprintf (st, "\n");
return SCPE_OK;
}

static const char *vsv_description (DEVICE *dptr)
{
return "VSV21 graphics controller";
}

static t_stat vsv_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
const char helpText[] =
/***************** 80 character line width template *************************/
" The VSV21 (M7656) is a colour graphics controller for the Q22-bus with a\n"
" 68000 processor, an HD63484 graphics chip, 16 colours of 4096, DMA and four\n"
" serial ports.  A VT220 emulator in its ROM makes it a terminal, which can be\n"
" the console terminal of its own computer.\n\n"
" The monitor and the keyboard are a window on the simulator's host system.\n"
" After SET VSV ENABLE and at every reset, the board shows its self-test:\n"
" after 5 seconds the test picture appears.  Return starts the terminal.\n"
" The host's programs also end the picture.\n\n"
" The two digits at the bottom are the number of the keyboard version, the\n"
" national variant of the LK201.  While the NVRAM is empty, it can be typed\n"
" before Return.  It has no effect on the simulated terminal: see SET VSVn\n"
" KEYBOARD.\n\n"
"+00 US       04 Flemish           08 German         12 Norwegian\n"
"+01 UK       05 Canadian/French   09 Italian        13 French\n"
"+02 Swedish  06 Danish            10 Swiss/French   14 Spanish\n"
"+03 Dutch    07 Finnish           11 Swiss/German\n\n"
" DEC's diagnostics CZVSWB0 (PDP-11) and NAVVA (MicroVAX) are the programs\n"
" that are known to use the board.  DEC's graphics software (VCP, VIVID, VSV11\n"
" emulation) loads its own programs into the board: these are not supported\n"
" yet.\n"
/***************** 80 character line width template *************************/
"1 Hardware Description\n"
" The board has four word registers at 17772010 (more boards follow every 10\n"
" octal).  The vector is a floating one: 300 octal if there is no other device\n"
" with a floating vector.  Interrupts have the bus request level 4.\n\n"
"++offset  read                        write\n"
"++0       low bits of the DMA address initialize the board\n"
"++2       status                      command\n"
"++4       parameter                   parameter\n\n"
" Status: bit 15 status valid, 14 board was reset, 13 parameter ready, 12\n"
" controller ready.\n"
"2 $Registers\n"
"1 Configuration\n"
" A %D device is configured with various simh SET commands\n"
"2 $Set commands\n"
"3 DEVICES\n"
" Up to 4 boards, each with a window, are possible.  Units VSV0 to VSV3 are\n"
" the boards; the following settings are made for each unit.\n"
"3 RESOLUTION\n"
" The switches 9 and 10 of switchpack E48.  The window has the shape of the\n"
" monitor (4 to 3) in all four resolutions; it can be enlarged.\n"
"3 SCALE\n"
" Size of the window: SCALE=2 shows every dot as 2 by 2 dots (1280 by 960).\n"
"3 HOST\n"
" The cable of the host port.  CONSOLE connects it to the console port of the\n"
" computer: the console's output appears in the board's window, and its\n"
" keyboard is the console keyboard.  The simulator's own window still accepts\n"
" input; only there, ^E stops the simulator.  SET CONSOLE LOG, SEND and EXPECT\n"
" work as usual.  LINE connects it to a line of the device VSL.\n"
"3 BUSINIT\n"
" Switch 8 of switchpack E48.  With BUSINIT (switch on, the normal position)\n"
" every bus initialize starts the self-test again; the terminal then waits for\n"
" a key.  DEC recommends the other position for a console terminal while\n"
" diagnostics are running.\n"
"3 LOOPBACK\n"
" Puts loopback connectors on the serial ports, as the diagnostics want them\n"
" for the tests 12 to 16.\n"
"3 VIDEO\n"
" With NOVIDEO, the board works without a window, for instance if there is\n"
" no display.\n"
"2 Files\n"
" The NVRAM can be kept in a file:\n\n"
"+sim> ATTACH VSVn filename\n\n"
" A new file is created if necessary.  The simulated firmware only keeps the\n"
" keyboard version there; only the diagnostics' NVRAM write test stores it.\n"
" On the real board, DEC's program VCP also stores colours, monitor timing and\n"
" the settings of serial ports, keyboard and pointing device.\n"
"2 Console terminal\n"
"+sim> SET VSV ENABLE\n"
"+sim> SET VSV0 NOBUSINIT\n"
"+sim> SET VSV0 HOST=CONSOLE\n"
"1 Terminal\n"
" The terminal is a VT220 with 24 lines and 80 columns, without VT52 mode,\n"
" 132 columns, double size characters and SET-UP.  Special keys:\n\n"
"++F1             Hold Screen\n"
"++F5             Break\n"
"++F11, Esc       ESC\n"
"++F12            backspace (^H)\n"
"++Backspace      <X| (DEL)\n"
"++Home           Find\n"
"++Insert         Insert Here\n"
"++Delete         Remove\n"
"++End            Select\n"
"++Page Up, Down  Prev Screen, Next Screen\n"
"++Num Lock       PF1\n"
"++keypad / * -   PF2, PF3, PF4\n"
"++keypad +       keypad comma\n"
"2 Keyboard\n"
" With SET VSVn KEYBOARD=HOST, the terminal takes the characters that the\n"
" keyboard of the host system gives, whatever its language is.  For a program\n"
" that does not understand national characters:\n\n"
"+sim> SET VSV0 KEYBOARD=US\n\n"
" Now the keys count by their position, as if a US keyboard was connected.\n"
" On a German keyboard, Y and Z change places, and these keys are:\n\n"
"++key      sends     with SHIFT\n"
"++U umlaut [         {\n"
"++O umlaut ;         :\n"
"++A umlaut '         \"\n"
"++sharp s  -         _\n"
"++^        `         ~\n"
"++plus     ]         }\n"
"++#        \\         |\n"
"++-        /         ?\n\n"
" Pasted text is not changed.\n"
"2 Copy and paste\n"
" Drag with the left mouse button over the text: it is shown reversed, and\n"
" copied to the clipboard of the host system when the button is released.\n"
" CTRL/SHIFT/C copies it again.  CTRL/SHIFT/V, SHIFT/Insert or the middle\n"
" mouse button paste the clipboard as if it were typed.  XOFF and XON of the\n"
" computer are obeyed; any key stops pasting.  CTRL/C and CTRL/V alone go to\n"
" the computer.  (On a Mac, Command-C and Command-V work, too.)\n"
"1 Diagnostics\n"
" The PDP-11 diagnostic is ZVSWB0 of XXDP.  Enter the address 172010 and the\n"
" vector that SHOW VSV displays.  Tests 12 to 16 need SET VSV0 LOOPBACK, and a\n"
" line of VSL must not be connected.  Tests 18 to 22 are started separately:\n"
" test pictures, keyboard, pointing device (the mouse of the window is the\n"
" Measurement Systems device), other ports, NVRAM reset.  The keyboard and\n"
" pointing device tests wait for a fixed number of instructions: with SET\n"
" THROTTLE 500K, this is about 20 seconds as on a real PDP-11.\n\n"
" For a MicroVAX, the diagnostic VSV21A (NAVVA) belongs to the MicroVAX\n"
" Diagnostic Monitor; it needs SET VSV0 LOOPBACK, too.\n"
"1 Status\n"
"+sim> SHOW VSVn STATE\n\n"
" shows what the firmware is doing, the LEDs, the NVRAM and the colours.\n"
;
char ln[8];

sprintf (ln, "%d", (int)VSV_BOARDS);
return scp_help (st, dptr, uptr, flag, helpText, cptr, ln);
}

/* VSL: serial lines */

static t_stat vsl_reset (DEVICE *dptr)
{
return SCPE_OK;                                         /* the boards do everything */
}

static t_stat vsl_attach (UNIT *uptr, CONST char *cptr)
{
return tmxr_attach (&vsl_mux, uptr, cptr);
}

static t_stat vsl_detach (UNIT *uptr)
{
return tmxr_detach (&vsl_mux, uptr);
}

static const char *vsl_description (DEVICE *dptr)
{
return "VSV21 serial ports";
}

static t_stat vsl_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
const char helpText[] =
/***************** 80 character line width template *************************/
" The serial ports of the VSV21 boards are lines that can be connected with\n"
" TCP ports or with serial ports of the host system.  Each board has 3 lines:\n\n"
"++line n*3      host port, used by the terminal unless it is the console\n"
"++line n*3 + 1  pointing device port\n"
"++line n*3 + 2  transparent port\n\n"
" The device is enabled together with VSV.\n"
"1 Configuration\n"
" To use the terminal on a line of a terminal multiplexer of the same\n"
" simulator:\n\n"
"+sim> ATTACH DZ 10001\n"
"+sim> ATTACH VSL Line=0,Connect=127.0.0.1:10001\n\n"
" All other forms of the ATTACH command for multiplexers are possible as well.\n"
"2 $Set commands\n"
"2 $Show commands\n"
;

return scp_help (st, dptr, uptr, flag, helpText, cptr);
}
