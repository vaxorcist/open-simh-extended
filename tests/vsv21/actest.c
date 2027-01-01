/* open-simh-extended/tests/vsv21/actest.c  v1, 2027-01-01
   Test of the HD63484 (ACRTC) model: examples of Hitachi's manual and comparisons of commands with each other.
   gcc -I <fork> -I <fork>/PDP11 -o actest actest.c <fork>/PDP11/hd63484.c && ./actest */
#include <stdarg.h>
#include "hd63484.h"
static uint16 fb[1 << 14]; static ACRTC a; static int bad = 0, n = 0;
static void c (int k, ...) { va_list v; va_start (v, k); while (k--) acrtc_cmd (&a, (uint32) va_arg (v, int) & 0xFFFF); va_end (v); }
static void start (void) {
    int i; memset (fb, 0, sizeof (fb)); acrtc_init (&a, fb, 1 << 14); acrtc_set (&a, 2, 0x200);
    for (i = 0; i < 4; i++) acrtc_set (&a, 0xC2 + 8 * i, 16);        /* 64 dots per line */
    c (3, 0x0400, 0x4000, 16 * 63 * 16); c (3, 0x1800, 1, 0xFFFF); c (2, 0x0805, 0); c (2, 0x0806, 0); c (2, 0x0807, 0x00F0); c (2, 0x0801, 0x1111); c (2, 0x0800, 0x2222); }
static int px (int x, int y) { return (fb[(63 - y) * 16 + x / 4] >> (4 * (x & 3))) & 15; }
static void show (int w, int h) { int x, y; for (y = h - 1; y >= 0; y--) { for (x = 0; x < w; x++) putchar (px (x, y) ? "0123456789ABCDEF"[px (x, y)] : '.'); putchar ('\n'); } }
static int cnt (int col) { int x, y, k = 0; for (y = 0; y < 64; y++) for (x = 0; x < 64; x++) k += px (x, y) == col; return k; }
static void ok (int t, const char *s) { n++; if (!t) { bad++; printf ("FAILED: %s\n", s); show (40, 30); } }
int main (int ac, char **av) {
    int x, y, i, e;
    start (); c (3, 0x8000, 16, 10); c (4, 0xAC00, 9, 4, 9);                             /* ELPS, manual page 252 */
    for (e = 0, y = 0; y < 21; y++) for (x = 0; x < 33; x++) e += (px (x, y) != px (32 - x, y)) + (px (x, y) != px (x, 20 - y));
    ok (!e && px (25, 10) && px (7, 10) && px (16, 16) && px (16, 4) && !px (16, 10), "ellipse 9:4"); if (ac > 1) show (34, 20);
    start (); c (3, 0x8000, 20, 20); c (2, 0xA800, 15); { uint16 f1[1 << 14]; memcpy (f1, fb, sizeof (fb)); start (); c (3, 0x8000, 20, 20); c (2, 0xA900, 15); ok (!memcmp (f1, fb, sizeof (fb)), "circle in both directions"); }
    for (e = 0, x = 0; x < 41; x++) for (y = 0; y < 41; y++) { int d = (x - 20) * (x - 20) + (y - 20) * (y - 20); if (px (x, y) && (d < 14 * 14 || d > 16 * 16)) e++; e += px (x, y) != px (y, x); } ok (!e, "circle radius");
    c (2, 0x0803, 0x1111); c (2, 0x0801, 0x5555); c (1, 0xC800);                           /* PAINT up to the edge */
    for (e = 0, x = 0; x < 64; x++) for (y = 0; y < 64; y++) { int d = (x - 20) * (x - 20) + (y - 20) * (y - 20); if (d < 14 * 14 && px (x, y) != 5) e++; if (d > 16 * 16 && px (x, y)) e++; } ok (!e, "paint E=0"); if (ac > 1) show (40, 38);
    c (2, 0x0803, 0x5555); c (2, 0x0801, 0x3333); c (1, 0xC900); ok (cnt (5) == 0 && cnt (3) > 500 && px (20, 35) == 1, "paint E=1");
    start (); c (3, 0x8000, 12, 4); c (5, 0xB000, 12, 10, 6, 10);                         /* AARC, manual page 254: quarter circle radius 6, counterclockwise */
    ok (px (12, 4) && px (18, 10) && px (12, 16) && !px (7, 6), "arc counterclockwise"); if (ac > 1) show (24, 20);
    start (); c (3, 0x8000, 12, 4); c (5, 0xB100, 12, 10, 6, 10); ok (px (12, 4) && !px (18, 10) && px (7, 7), "arc clockwise");
    start (); c (3, 0x8000, 5, 5); c (3, 0x9000, 15, 12); ok (cnt (1) == 2 * (10 + 7), "ARCT"); c (3, 0x9400, 3, 3); ok (px (8, 8) && px (5, 5), "RRCT");
    start (); c (3, 0x8000, 5, 5); c (8, 0xA000, 3, 20, 5, 20, 20, 5, 20); e = cnt (1); ok (e == 60, "APLG closes"); start (); c (3, 0x8000, 5, 5); c (8, 0xA400, 3, 15, 0, 0, 15, -15, 0); ok (cnt (1) == 60 && px (5, 12), "RPLG");
    start (); c (3, 0x8000, 2, 3); c (3, 0xC000, 11, 9); ok (cnt (1) == 70, "AFRCT"); c (1, 0x0C12); c (1, 0x0C13); ok (acrtc_rd (&a, 1) == 2 && acrtc_rd (&a, 1) == 10, "CP after AFRCT");
    /* pattern F, turned */
    for (i = 0; i < 8; i++) { static const uint16 F[7] = { 1, 1, 1, 15, 1, 1, 31 }; int k; start (); c (2, 0x1800, 7); for (k = 0; k < 7; k++) c (1, F[k]); c (2, 0x0807, 0x6040); c (3, 0x8000, 25, 15); c (2, 0xD008 | (i << 8), 0x0604); if (!(i & 1)) ok (cnt (1) == 14, "PTN turned"); if (ac > 1 && i < 3) show (40, 25); }
    /* copies */
    start (); c (3, 0x8000, 2, 2); c (3, 0xC000, 9, 5); c (2, 0x0801, 0x7777); c (3, 0x8000, 2, 2); c (3, 0x8800, 9, 2);
    c (3, 0x8000, 20, 20); c (5, 0xE000, 2, 2, 7, 3); ok (px (20, 20) == 7 && px (26, 20) == 7 && px (20, 21) == 1 && px (27, 23) == 1 && !px (28, 20) && !px (20, 24), "AGCPY");
    c (3, 0x8000, 40, 20); c (5, 0xE400, 2, 2, 7, 3); ok (px (40, 20) == 7 && px (40, 26) == 7 && px (41, 20) == 1 && !px (44, 20), "AGCPY turned");
    c (3, 0x8000, 9, 40); c (5, 0xE200, 2, 2, 7, 3); ok (px (9, 40) == 7 && px (3, 40) == 7 && px (2, 41) == 1, "AGCPY mirrored"); if (ac > 1) show (50, 46);
    /* words */
    start (); c (2, 0x080C, 0x4000); c (2, 0x080D, 0x0100); c (2, 0x4800, 0x1234); c (2, 0x4800, 0x5678); c (2, 0x080D, 0x0100); c (1, 0x4400); c (1, 0x4400); ok (fb[16] == 0x1234 && acrtc_rd (&a, 1) == 0x1234 && acrtc_rd (&a, 1) == 0x5678, "WT, RD");
    c (2, 0x0804, 0x0FF0); c (2, 0x080D, 0x0100); c (2, 0x4C03, 0xFFFF); ok (fb[16] == 0x1DC4, "MOD exclusive or with mask");
    c (2, 0x080D, 0x0400); c (4, 0x5800, 0x9999, 3, -2); ok (fb[64] == 0x9999 && fb[67] == 0x9999 && fb[96] == 0x9999 && !fb[68] && !fb[112] && !fb[48], "CLR");
    c (2, 0x080D, 0x1000); c (5, 0x6100, 0, 0x0400, 3, -2); ok (fb[256] == 0x9999 && fb[256 + 35] == 0x9999 && !fb[260] && !fb[256 + 48], "CPY");
    c (2, 0x080D, 0x0400); c (3, 0x2400, 1, 0); ok (acrtc_rd (&a, 1) == 0x9999 && acrtc_rd (&a, 1) == 0x9999 && (acrtc_rd (&a, 0) & ACS_CED), "DRD"); c (3, 0x2800, 1, 0); c (2, 0xAAAA, 0xBBBB); ok (fb[64] == 0xAAAA && fb[65] == 0xBBBB, "DWT");
    /* operation, colour, area modes */
    start (); c (3, 0xC000, 9, 0); for (i = 0; i < 8; i++) { static const int want[8] = { 6, 7, 0, 7, 6, 1, 6, 1 }; c (3, 0x8000, 0, i); c (2, 0x0801, 0x1111); c (3, 0xC000, 3, i); c (2, 0x0801, 0x6666); c (2, 0x0802, 0x1111); c (3, 0x8000, 0, i); c (3, 0xC000 | i, 3, i); ok (px (1, i) == want[i], "operation mode"); }
    start (); c (3, 0x1800, 1, 0x5555); c (3, 0x8000, 0, 0); c (3, 0xC000, 7, 0); c (3, 0x8000, 0, 1); c (3, 0xC008, 7, 1); c (3, 0x8000, 0, 2); c (3, 0xC010, 7, 2); ok (px (0, 0) == 1 && px (1, 0) == 2 && px (0, 1) == 1 && !px (1, 1) && !px (0, 2) && px (1, 2) == 2, "colour modes");
    start (); c (2, 0x0808, 5); c (2, 0x0809, 5); c (2, 0x080A, 8); c (2, 0x080B, 8); c (3, 0xC040, 20, 20); ok (cnt (1) == 16 && !(acrtc_rd (&a, 0) & ACS_ARD), "area mode 2"); c (3, 0x8000, 0, 0); c (3, 0xC0C0, 20, 20); ok (cnt (1) == 441, "area mode 6");
    c (3, 0x8000, 6, 6); c (3, 0x8820, 30, 6); ok (acrtc_rd (&a, 0) & ACS_ARD, "area mode 1 stops"); c (1, 0xFFF); c (1, 0x3000); ok (acrtc_rd (&a, 0) & ACS_CER, "undefined command");
    printf ("%d checks, %d failed\n", n, bad); return bad; }
