/* vax_watch.c: VAX watch chip

   Copyright (c) 2011-2012, Matt Burke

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
   THE AUTHOR BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
   IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
   CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

   Except as contained in this notice, the name of the author shall not be
   used in advertising or otherwise to promote the sale, use or other dealings
   in this Software without prior written authorization from the author.

   wtc          Watch chip
   
   22-Dec-2026  Ulli    VAX 6000 (KA66A): battery-backed as on the KA820
   02-Dec-2026  Ulli    KA820 (wtc_rd_pa/wtc_wr_pa): registers on even
                        addresses with the data in their byte lane, the RAM
                        reachable, the PCI bus's one-bit data rotation, and
                        the clock registers as on the chip (they keep
                        written values and count on); the other VAXen
                        unchanged
   05-Dec-2026  Ulli    KA820: the chip is battery-backed (known issue 185):
                        valid from power-up, VMS mode loads year 82 (VMS
                        asked for the date at every boot: it read the
                        host's year), and with ATTACH TODR the chip's time
                        is kept in the TODR file across simulator runs
   08-Nov-2012  MB      First version

   This file covers the watch chip (MC146818) which is used by several VAX
   models including the KA620, KA630, KA410, KA420 and KA820.
*/

#include "vax_defs.h"

/* control/status registers */

#define WTC_CSRA_RS     0x0F                            /* Rate Select Bits (Not Used by VMS) */
#define WTC_CSRA_V_DV   4
#define WTC_CSRA_M_DV   0x7
#define WTC_CSRA_DV     (WTC_CSRA_M_DV << WTC_CSRA_V_DV)
#define WTC_CSRA_UIP    0x80                            /* update in progess (BUSY) */
#define WTC_CSRA_WR     (WTC_CSRA_RS | WTC_CSRA_DV)
const char *wtc_dv_modes[] = {"4.194304MHz", "1.048576MHz", "32.768KHz", "Any", "Any", "Test-Only", "Test-Only", "Test-Only"};
BITFIELD wtc_csra_bits[] = {
    BITNCF(4),                              /* Rate Select - unused MBZ for VMS */
    BITFNAM(DV,3,wtc_dv_modes),             /* Divider Select */
    BIT(UIP),                               /* Update In Progress */
    ENDBITS
};

#define WTC_CSRB_DSE    0x01                            /* daylight saving en */
#define WTC_CSRB_2412   0x02                            /* 24/12hr select (1 -> 24 hr) */
#define WTC_CSRB_DM     0x04                            /* data mode (1 -> binary, 0 -> BCD) */
#define WTC_CSRB_SET    0x80                            /* set time */
#define WTC_CSRB_PIE    0x40                            /* periodic interrupt enable (Not Used by VMS) */
#define WTC_CSRB_AIE    0x20                            /* alarm interrupt enable (Not Used by VMS) */
#define WTC_CSRB_UIE    0x10                            /* update ended interrupt enable (Not Used by VMS) */
#define WTC_CSRB_SQWE   0x08                            /* square wave enable (Not Used by VMS) */
#define WTC_CSRB_WR     (WTC_CSRB_DSE | WTC_CSRB_2412 | WTC_CSRB_DM | WTC_CSRB_SET)
const char *wtc_dse_modes[] = {"Disabled", "Enabled"};
const char *wtc_hr_modes[] = {"12Hr", "24Hr"};
const char *wtc_data_modes[] = {"BCD", "Binary"};
BITFIELD wtc_csrb_bits[] = {
    BITFNAM(DST,1,wtc_dse_modes),           /* Daylight Savings Time Enable */
    BITFNAM(24HR,1,wtc_hr_modes),           /* 24/12 Hour Mode */
    BITFNAM(DM,1,wtc_data_modes),           /* Data Mode */
    BITNCF(4),                              /* Unused SQWE, UIE, AIE, PIE */
    BIT(SET),                               /* Set In Progress */
    ENDBITS
};

BITFIELD wtc_csrc_bits[] = {
    BITF(VALUE,8),                          /* Should be unused */
    ENDBITS
};
#define WTC_CSRD_VRT    0x80                            /* valid time */
#define WTC_CSRD_RD     (WTC_CSRD_VRT)
#define WTC_CSRD_WR     (WTC_CSRD_VRT)
BITFIELD wtc_csrd_bits[] = {
    BITNCF(7),
    BIT(VALID),                             /* Valid RAM and Time (VRT) */
    ENDBITS
};

BITFIELD wtc_value_bits[] = {
    BITFFMT(VALUE,8,%d),                    /* Decimal Value */
    ENDBITS
};
BITFIELD* wtc_bitdefs[] = {wtc_value_bits, wtc_value_bits, wtc_value_bits, wtc_value_bits,
                           wtc_value_bits, wtc_value_bits, wtc_value_bits, wtc_value_bits, 
                           wtc_value_bits, wtc_value_bits, wtc_csra_bits,  wtc_csrb_bits, 
                           wtc_csrc_bits,  wtc_csrd_bits,  wtc_value_bits, wtc_value_bits};

#define WTC_MODE_STD    0
#define WTC_MODE_VMS    1
const char *wtc_modes[] = {"Std", "VMS"};
BITFIELD wtc_mode_bits[] = {
    BITFNAM(MODE,1,wtc_modes),              /* Watch Date/Time mode */
    ENDBITS
};

int32 wtc_csra = 0;
int32 wtc_csrb = 0;
int32 wtc_csrc = 0;
int32 wtc_csrd = 0;
int32 wtc_mode = WTC_MODE_VMS;
uint8 wtc_ram[64];

t_stat wtc_set (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
t_stat wtc_show (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
t_stat wtc_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
const char *wtc_description (DEVICE *dptr);
t_stat wtc_reset (DEVICE *dptr);
void wtc_set_valid (void);
void wtc_set_invalid (void);

t_stat wtc_svc (UNIT *uptr);

UNIT wtc_unit = { UDATA (&wtc_svc, 0, 0) };             /* (svc: KA820 only) */

REG wtc_reg[] = {
    { HRDATADF (CSRA, wtc_csra, 8, "CSRA", wtc_csra_bits) },
    { HRDATADF (CSRB, wtc_csrb, 8, "CSRB", wtc_csrb_bits) },
    { HRDATADF (CSRC, wtc_csrc, 8, "CSRC", wtc_csrc_bits) },
    { HRDATADF (CSRD, wtc_csrd, 8, "CSRD", wtc_csrd_bits) },
    { HRDATADF (MODE, wtc_mode, 8, "Watch Mode", wtc_mode_bits) },
    { BRDATAD  (RAM,  wtc_ram,  8, 8, sizeof (wtc_ram), "RAM") },
    { NULL }
    };

MTAB wtc_mod[] = {
    { MTAB_XTD|MTAB_VDV, 0, "TIME", "TIME={VMS|STD}", &wtc_set, &wtc_show, NULL, "Display watch time mode" },
    { 0 }
    };

/* debugging bitmaps */
#define DBG_REG  0x0001                                 /* trace read/write registers */

DEBTAB wtc_debug[] = {
  {"REG",    DBG_REG},
  {0}
};

DEVICE wtc_dev = {
    "WTC", &wtc_unit, wtc_reg, wtc_mod,
    1, 16, 16, 1, 16, 8,
    NULL, NULL, &wtc_reset,
    NULL, NULL, NULL,
    NULL, DEV_DEBUG, 0, wtc_debug, NULL, NULL, &wtc_help, NULL, NULL,
    &wtc_description
    };

/* Register names for Debug tracing */
static const char *wtc_regs[] =
    {"SEC ", "SECA", "MIN ", "MINA", 
     "HR  ", "HRA ", "DOW ", "DOM ", 
     "MON ", "YEAR", "CSRA", "CSRB", 
     "CSRC", "CSRD"};



/* VMS mode: VMS takes the chip's date as a date of 1982 (no leap year),
   so in a leap year the host's date past February is moved on by a day,
   and 29 February becomes 1 March */

static void wtc_vms_date (struct tm *ctm)
{
static int mdays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

if ((ctm->tm_year % 4) == 0) {                          /* Leap Year? */
    if (ctm->tm_mon > 1) {                              /* Past February? */
        ++ctm->tm_mday;                                 /* Adjust for Leap Day */
        if (ctm->tm_mday > mdays[ctm->tm_mon]) {        /* wrap to last day of prior month */
            ++ctm->tm_mon;
            ctm->tm_mday = 1;
            }
        }
    else
        if ((ctm->tm_mon == 1) &&                       /* February 29th? */
            (ctm->tm_mday == 29)) {
            ctm->tm_mon = 2;                            /* Is March 1 in 1982 */
            ctm->tm_mday = 1;
            }
    }
}

int32 wtc_rd (int32 rg)
{
int32 val = 0;
time_t curr;
struct timespec now;
struct tm *ctm = NULL;

if (rg < 10) {                                          /* time reg? */
    sim_rtcn_get_time (&now, TMR_CLK);
    curr = now.tv_sec;                                  /* get curr time */
    if (curr == (time_t) -1)                            /* error? */
        return 0;
    ctm = localtime (&curr);                            /* decompose */
    if (ctm == NULL)                                    /* error? */
        return 0;
    if (wtc_mode == WTC_MODE_VMS)
        wtc_vms_date (ctm);                             /* the 1982 calendar */
    }

val = wtc_ram[rg];                                      /* start with RAM data */

if (rg < 14) {
    switch(rg) {

        case 0:                                         /* seconds */
            val = ctm->tm_sec;
            break;

        case 2:                                         /* minutes */
            val = ctm->tm_min;
            break;

        case 4:                                         /* hours */
            val = ctm->tm_hour;
            break;

        case 6:                                         /* day of week */
            val = ctm->tm_wday;
            break;

        case 7:                                         /* day of month */
            val = ctm->tm_mday;
            break;

        case 8:                                         /* month */
            val = ctm->tm_mon + 1;
            break;

        case 9:                                         /* year */
            if (wtc_mode == WTC_MODE_VMS)
                val = 82;                               /* always 1982 for VMS */
            else
                val = (int32)(ctm->tm_year % 100);
            break;

        case 10:                                        /* CSR A */
            val = wtc_csra;
            break;

        case 11:                                        /* CSR B */
            val = wtc_csrb;
            break;

        case 12:                                        /* CSR C */
            val = wtc_csrc;
            break;

        case 13:                                        /* CSR D */
            val = wtc_csrd & WTC_CSRD_RD;
            wtc_set_valid ();
            break;
            }
    sim_debug(DBG_REG, &wtc_dev, "wtc_rd(rg=%d [%s], data=0x%X) ", rg, wtc_regs[rg], val);
    sim_debug_bits(DBG_REG, &wtc_dev, wtc_bitdefs[rg], (uint32)val, (uint32)val, TRUE);
    }
else
    sim_debug(DBG_REG, &wtc_dev, "wtc_rd(rg=%d [RAM], data=0x%X)\n", rg, val);

return val;
}

/* KA820 (VAX 8200): the chip as it is (MC146818 data sheet, KA820 TM 6.4).
   The time registers keep what the program writes and the clock runs on
   from there, once a second in simulated time, in binary or BCD and 12 or
   24 hour mode as CSR B selects; with SET (CSR B <7>) it stands still.  A
   register counts up and carries only when it reaches its limit, so an
   invalid value written by a diagnostic reads back as written (EBKAX
   tests 48 and 49).  At power-up the chip starts from the host's time;
   then its one-second update is an event (wtc_svc) in simulated time,
   scheduled like the guest's interval timer, which the diagnostics measure
   with.  The divider keeps running while SET holds the update.  The other
   VAXen keep the host clock behaviour of wtc_rd/wtc_wr (their unit is
   never scheduled). */

static uint8 wtc_tr[10];                                /* time registers */
static t_bool wtc_tinit = FALSE;                        /* registers loaded */

static int32 wtc_tobin (int32 v)
{
return (wtc_csrb & WTC_CSRB_DM) ? v: (((v >> 4) * 10) + (v & 0xF));
}

static int32 wtc_frombin (int32 v)
{
return (wtc_csrb & WTC_CSRB_DM) ? v: (((v / 10) << 4) | (v % 10));
}

/* One register counts up; TRUE when it reached its limit and wrapped */

static t_bool wtc_inc (int32 rg, int32 lim, int32 first)
{
int32 v = wtc_tr[rg];

if (wtc_csrb & WTC_CSRB_DM)                             /* binary */
    v = (v + 1) & 0xFF;
else {                                                  /* BCD */
    v = v + 1;
    if ((v & 0xF) > 9)
        v = (v + 6) & 0xFF;
    }
if (v == wtc_frombin (lim)) {                           /* limit reached */
    wtc_tr[rg] = (uint8) wtc_frombin (first);
    return TRUE;
    }
wtc_tr[rg] = (uint8) v;
return FALSE;
}

static void wtc_tick (void)
{
static const int32 mdays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
int32 mon, yr, dim, hr, pm;

if (!wtc_inc (0, 60, 0))                                /* seconds */
    return;
if (!wtc_inc (2, 60, 0))                                /* minutes */
    return;
if (wtc_csrb & WTC_CSRB_2412) {                         /* 24 hour mode */
    if (!wtc_inc (4, 24, 0))
        return;
    }
else {                                                  /* 12 hour mode: */
    pm = wtc_tr[4] & 0x80;                              /* 1-12, <7> PM */
    wtc_tr[4] &= 0x7F;
    hr = wtc_tobin (wtc_tr[4]);
    if (hr == 12) {                                     /* 12 -> 1 */
        wtc_tr[4] = (uint8) (wtc_frombin (1) | pm);
        return;
        }
    wtc_inc (4, 256, 0);
    if (wtc_tobin (wtc_tr[4]) != 12) {
        wtc_tr[4] |= pm;
        return;
        }
    if (!pm) {                                          /* 11:59 AM -> 12 PM */
        wtc_tr[4] |= 0x80;
        return;
        }
    }                                                   /* 11:59 PM -> 12 AM: */
wtc_inc (6, 8, 1);                                      /* day of week 1-7 */
mon = wtc_tobin (wtc_tr[8]);
yr = wtc_tobin (wtc_tr[9]);
dim = ((mon >= 1) && (mon <= 12)) ? mdays[mon - 1]: 31;
if ((mon == 2) && ((yr % 4) == 0))                      /* leap year (the chip */
    dim = 29;                                           /* knows no centuries) */
if (!wtc_inc (7, dim + 1, 1))                           /* day of month */
    return;
if (!wtc_inc (8, 13, 1))                                /* month */
    return;
wtc_inc (9, 100, 0);                                    /* year */
}

/* The once-a-second update (KA820) */

t_stat wtc_svc (UNIT *uptr)
{
sim_activate_after (uptr, 1000000);                     /* the divider runs on */
if (!(wtc_csrb & WTC_CSRB_SET))                         /* SET holds the update */
    wtc_tick ();
return SCPE_OK;
}

#if defined (VAX_820)
/* The battery file (ATTACH TODR, vax820_stddev.c) keeps the chip's time as
   the difference in seconds between the chip's time and the host's local
   time when the program last set it (known issue 185) */

extern t_bool clk_wtc_offset (int32 *off);              /* offset saved? */
extern void clk_wtc_save (int32 off);                   /* save offset */
#endif

/* Calendar arithmetic on the chip's fields (proleptic Gregorian, days
   since 1 January 1970; no time zone: chip and host times are both local
   time).  A two-digit year below 70 is 20xx, else 19xx; VMS's 82 is 1982. */

static int32 wtc_days (int32 y, int32 m, int32 d)       /* y, m 1-12, d 1-31 */
{
int32 era, yoe, doy, doe;

y = y - ((m <= 2) ? 1: 0);
era = ((y >= 0) ? y: (y - 399)) / 400;
yoe = y - era * 400;
doy = (153 * (m + ((m > 2) ? -3: 9)) + 2) / 5 + d - 1;
doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
return era * 146097 + doe - 719468;
}

static void wtc_civil (int32 z, int32 *py, int32 *pm, int32 *pd)
{
int32 era, doe, yoe, doy, mp, y;

z = z + 719468;
era = ((z >= 0) ? z: (z - 146096)) / 146097;
doe = z - era * 146097;
yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
y = yoe + era * 400;
doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
mp = (5 * doy + 2) / 153;
*pd = doy - (153 * mp + 2) / 5 + 1;
*pm = mp + ((mp < 10) ? 3: -9);
*py = y + ((*pm <= 2) ? 1: 0);
}

static t_int64 wtc_host_secs (void)                     /* host local time */
{
struct timespec now;
struct tm *ctm;
time_t curr;

sim_rtcn_get_time (&now, TMR_CLK);
curr = now.tv_sec;
ctm = localtime (&curr);
if (ctm == NULL)
    return 0;
return ((t_int64) wtc_days (ctm->tm_year + 1900, ctm->tm_mon + 1, ctm->tm_mday) * 86400) +
    (ctm->tm_hour * 3600) + (ctm->tm_min * 60) + ctm->tm_sec;
}

static int32 wtc_hour24 (void)                          /* chip's hour, 0-23 */
{
int32 h;

if (wtc_csrb & WTC_CSRB_2412)
    return wtc_tobin (wtc_tr[4]);
h = wtc_tobin (wtc_tr[4] & 0x7F) % 12;                  /* 12 hour mode */
return h + ((wtc_tr[4] & 0x80) ? 12: 0);
}

/* Load the time registers at the first access after power-up: from the
   battery file when it holds the chip's time, else from the host's time,
   in VMS mode with year 82 and VMS's 1982 calendar (the VMS mode of the
   other VAXen; with the host's year VMS took the time as invalid and asked
   for it at every boot, known issue 185) */

static void wtc_update (void)
{
struct timespec now;
struct tm *ctm;
time_t curr;
#if defined (VAX_820)
int32 off;
#endif

if (!wtc_tinit) {                                       /* power-up: */
#if defined (VAX_820)
    if (clk_wtc_offset (&off)) {                        /* time in the file: */
        t_int64 t = wtc_host_secs () + off;             /* the chip's time now */
        int32 days = (int32) (t / 86400);
        int32 secs = (int32) (t % 86400);
        int32 y, m, d, h;

        if (secs < 0) {
            secs = secs + 86400;
            days = days - 1;
            }
        wtc_civil (days, &y, &m, &d);
        h = secs / 3600;
        wtc_tr[0] = (uint8) wtc_frombin (secs % 60);
        wtc_tr[2] = (uint8) wtc_frombin ((secs / 60) % 60);
        wtc_tr[4] = (uint8) wtc_frombin (h);
        if (!(wtc_csrb & WTC_CSRB_2412))                /* 12 hour mode */
            wtc_tr[4] = (uint8) (wtc_frombin ((h % 12) ? (h % 12): 12) | ((h >= 12) ? 0x80: 0));
        wtc_tr[6] = (uint8) wtc_frombin (((days % 7 + 11) % 7) + 1);/* 1970-01-01: Thursday (5) */
        wtc_tr[7] = (uint8) wtc_frombin (d);
        wtc_tr[8] = (uint8) wtc_frombin (m);
        wtc_tr[9] = (uint8) wtc_frombin (y % 100);
        wtc_tinit = TRUE;
        sim_activate_after (&wtc_unit, 1000000);        /* start counting */
        return;
        }
#endif
    sim_rtcn_get_time (&now, TMR_CLK);
    curr = now.tv_sec;
    ctm = localtime (&curr);                            /* the host's time */
    if (ctm != NULL) {
        if (wtc_mode == WTC_MODE_VMS) {                 /* VMS mode: */
            wtc_vms_date (ctm);                         /* VMS's calendar */
            ctm->tm_year = 82;                          /* and year */
            }
        wtc_tr[0] = (uint8) wtc_frombin (ctm->tm_sec);
        wtc_tr[2] = (uint8) wtc_frombin (ctm->tm_min);
        wtc_tr[4] = (uint8) wtc_frombin (ctm->tm_hour);
        if (!(wtc_csrb & WTC_CSRB_2412)) {              /* 12 hour mode */
            int32 h = ctm->tm_hour % 12;
            wtc_tr[4] = (uint8) (wtc_frombin (h ? h: 12) | ((ctm->tm_hour >= 12) ? 0x80: 0));
            }
        wtc_tr[6] = (uint8) wtc_frombin (ctm->tm_wday + 1);
        wtc_tr[7] = (uint8) wtc_frombin (ctm->tm_mday);
        wtc_tr[8] = (uint8) wtc_frombin (ctm->tm_mon + 1);
        wtc_tr[9] = (uint8) wtc_frombin (ctm->tm_year % 100);
        }
    wtc_tinit = TRUE;
    sim_activate_after (&wtc_unit, 1000000);            /* start counting */
    }
}

/* KA820: the watch chip is a byte device on the PCI bus, one register on
   each even address (200B 8000 + 2 * register, KA820 TM 6.4 and table
   6-1); the data comes in the byte lane of the address, the caller picks
   the byte (before: (pa & 63) >> 1 reached only registers 0-31, so the
   RAM at 200B 8040 and up aliased the clock registers, and registers at
   addresses with bit <1> set read as 0).  The PCI bus rotates the chip's
   data one bit to the left (TM figure 6-6, tables 6-6 and 6-7): software
   reads the chip's bit n as bit n+1 and its bit 7 as bit 0, and a write
   goes the other way (year 82 reads as A4, seconds 21 as 2A). */

#define WTC_ROL(v)      ((((v) << 1) | ((v) >> 7)) & 0xFF)  /* chip -> software */
#define WTC_ROR(v)      ((((v) >> 1) | ((v) << 7)) & 0xFF)  /* software -> chip */

int32 wtc_rd_pa (int32 pa)
{
int32 rg = (pa >> 1) & (sizeof (wtc_ram) - 1);
int32 val;

if (pa & 1)                                             /* odd address: */
    return 0;                                           /* no data */
if ((rg < 10) && (rg != 1) && (rg != 3) && (rg != 5)) { /* clock register: */
    wtc_update ();                                      /* the counting chip */
    val = wtc_tr[rg];
    sim_debug (DBG_REG, &wtc_dev, "wtc_rd(rg=%d [%s], data=0x%X)\n", rg, wtc_regs[rg], val);
    }
else val = wtc_rd (rg);                                 /* alarms, CSRs, RAM */
return WTC_ROL (val & 0xFF) << ((pa & 2) ? 16: 0);
}

void wtc_wr (int32 rg, int32 val)
{
int32 new_val = val;

val = val & 0xFF;

wtc_ram[rg] = val;                                      /* Save data in RAM */
switch(rg) {                                            /* register behaviors */

    case 10:                                            /* CSR A */
        val = val & WTC_CSRA_WR;
        new_val = wtc_csra = (wtc_csra & ~WTC_CSRA_WR) | val;
        break;

    case 11:                                            /* CSR B */
        val = val & WTC_CSRB_WR;
        new_val = wtc_csrb = (wtc_csrb & ~WTC_CSRB_WR) | val;
        break;

    case 12:                                            /* CSR C */
        break;

    case 13:                                            /* CSR D */
        val = val & WTC_CSRD_WR;
        new_val = wtc_csrd = (wtc_csrd & ~WTC_CSRD_WR) | val;
        break;
        }

if (rg < 14) {
    sim_debug(DBG_REG, &wtc_dev, "wtc_wr(rg=%d [%s], data=0x%X) ", rg, wtc_regs[rg], val);
    sim_debug_bits(DBG_REG, &wtc_dev, wtc_bitdefs[rg], (uint32)new_val, (uint32)new_val, TRUE);
    }
else
    sim_debug(DBG_REG, &wtc_dev, "wtc_wr(rg=%d [RAM], data=0x%X)\n", rg, val);
}

void wtc_wr_pa (int32 pa, int32 val, int32 lnt)
{
int32 rg = (pa >> 1) & (sizeof (wtc_ram) - 1);

if (pa & 1)                                             /* odd address: */
    return;                                             /* not decoded */
val = WTC_ROR (val & 0xFF);                             /* the bus rotation */
if ((rg < 10) && (rg != 1) && (rg != 3) && (rg != 5)) { /* clock register: */
    wtc_update ();                                      /* the counting chip */
    wtc_tr[rg] = (uint8) val;                           /* keeps what is written */
    }
else if (rg == 11)                                      /* CSR B: SET or mode */
    wtc_update ();                                      /* change from now on */
wtc_wr (rg, val & 0xFF);                                /* (also RAM, CSRs) */
#if defined (VAX_820)
if ((rg == 11) && !(wtc_csrb & WTC_CSRB_SET)) {         /* time set or kept: */
    int32 y = wtc_tobin (wtc_tr[9]);                    /* save it in the */
    t_int64 t = ((t_int64) wtc_days (y + ((y < 70) ? 2000: 1900),/* battery */
                                     wtc_tobin (wtc_tr[8]), /* file (known */
                                     wtc_tobin (wtc_tr[7])) * 86400) +/* issue 185) */
                (wtc_hour24 () * 3600) + (wtc_tobin (wtc_tr[2]) * 60) + wtc_tobin (wtc_tr[0]);

    clk_wtc_save ((int32) (t - wtc_host_secs ()));
    }
#endif
}

/* KA820: a new battery file was attached: the chip takes its time from it
   at the next access (vax820_stddev.c) */

void wtc_reload (void)
{
wtc_tinit = FALSE;
sim_cancel (&wtc_unit);
}

t_stat wtc_reset (DEVICE *dptr)
{
if (sim_switches & SWMASK ('P')) {                      /* powerup? */
    wtc_tinit = FALSE;                                  /* (KA820: host time) */
    sim_cancel (&wtc_unit);
    wtc_csra = 0;
    wtc_csrb = 0;
    wtc_csrc = 0;
    wtc_csrd = 0;
    wtc_mode = WTC_MODE_VMS;
#if defined (VAX_820) || defined (VAX_6000)
    wtc_set_valid ();                                   /* KA820, KA66A: */
#endif                                                  /* battery-backed (185) */
    }
return SCPE_OK;
}

t_stat wtc_set (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
char gbuf[CBUFSIZE];

if (cptr != NULL) {
    cptr = get_glyph (cptr, gbuf, 0);
    if (*cptr)
        return SCPE_2MARG;
    if (strcmp (gbuf, "STD") == 0)
        wtc_mode = WTC_MODE_STD;
    else {
        if (strcmp (gbuf, "VMS") == 0)
            wtc_mode = WTC_MODE_VMS;
        else
            return SCPE_ARG;
        }
    }
return SCPE_OK;
}

t_stat wtc_show (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
fprintf(st, "time=%s", (wtc_mode ? "vms" :"std"));
return SCPE_OK;
}

void wtc_set_valid (void)
{
wtc_csra |= (2 << WTC_CSRA_V_DV);
wtc_csrb |= (WTC_CSRB_DM | WTC_CSRB_2412);
wtc_csrd |= WTC_CSRD_VRT;
}

void wtc_set_invalid (void)
{
wtc_csrd &= ~WTC_CSRD_VRT;
}

t_stat wtc_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "Watch Chip (WTC)\n\n");
fprintf (st, "The WTC simulates the MC146818 watch chip.  It recognizes the following options:\n\n");
fprintf (st, "  SET WTC TIME=STD            standard time mode\n");
fprintf (st, "  SET WTC TIME=VMS            VMS time mode\n\n");
fprintf (st, "When running in standard mode the current year reported by the watch chip is\n");
fprintf (st, "determined by the date/time of the host system.  When running in VMS mode the\n");
fprintf (st, "year is fixed at 1982, which is one of the conditions VMS expects in order to\n");
fprintf (st, "verify that the time reported is valid.  The default mode is VMS.\n\n");
#if defined (VAX_820)
fprintf (st, "VAX 8200: the chip behaves as on the KA820 (its PCI bus): the registers\n");
fprintf (st, "are on the even addresses 200B 8000 - 200B 807E with their data rotated\n");
fprintf (st, "one bit to the left (software reads year 82 as A4), the 50 bytes of RAM\n");
fprintf (st, "keep what is written, and the clock registers keep the time the program\n");
fprintf (st, "writes and count on from it once a second (simulated time; SET in CSR B\n");
fprintf (st, "holds the count).  The chip is battery-backed: its time is valid from\n");
fprintf (st, "power-up.  Without a TODR file it starts from the host's time (VMS mode:\n");
fprintf (st, "year 82, so VMS takes the time without asking for it).  With a TODR\n");
fprintf (st, "file (sim> ATTACH TODR file) the chip keeps the time the program last set\n");
fprintf (st, "in that file and runs on from it across simulator runs; a new file starts\n");
fprintf (st, "from the host's time with its real year (STD mode), so VMS asks once.\n\n");
#endif
#if defined (VAX_6000)
fprintf (st, "VAX 6000: the chip is the KA66A's (VAX 6600), at E018 3000 - E018 303F\n");
fprintf (st, "(2018 3000 in 30-bit mode): the clock registers give the host's time, the\n");
fprintf (st, "50 bytes of RAM keep what is written, and the chip is battery-backed, so\n");
fprintf (st, "VMS takes its time without asking.  The other VAX 6000 CPUs do not have\n");
fprintf (st, "it (their TODR is the SSC's).\n\n");
#endif
return SCPE_OK;
}

const char *wtc_description (DEVICE *dptr)
{
return "watch chip";
}
