/* open-simh-extended/tests/help_audit/audit_dump.c - v1 (HELP/SHOW audit helper, not part of the simulators)

   Linked into a throw-away audit build of each simulator.  When the
   environment variable SIM_AUDIT_DUMP names a file, a constructor writes
   the static description of every device in sim_devices[] to that file
   as one JSON object per line and the program exits before main() runs.
   Without the variable it does nothing, so the audit binary also works
   as a normal simulator for the runtime HELP/SHOW checks.

   Per device: name, numunits, flags, DEV_DISABLE/DEV_DIS state, presence
   of the help/attach_help/description routines, debug flags (with or
   without descriptions), registers lacking a description, and every
   MTAB entry with mask, match, pstring, mstring, presence of the valid
   and disp routines and the help string. */

#include "sim_defs.h"
#include <stdlib.h>

extern DEVICE *sim_devices[];

/* Write a C string as a JSON string literal (null -> JSON null) */
static void jstr (FILE *f, const char *s)
{
if (s == NULL) {
    fputs ("null", f);
    return;
    }
fputc ('"', f);
for (; *s; s++) {
    unsigned char c = (unsigned char)*s;
    if ((c == '"') || (c == '\\'))
        fprintf (f, "\\%c", c);
    else if (c < 0x20)
        fprintf (f, "\\u%04x", c);
    else
        fputc (c, f);
    }
fputc ('"', f);
}

__attribute__((constructor))
static void audit_dump (void)
{
const char *fn = getenv ("SIM_AUDIT_DUMP");
FILE *f;
int i;
DEVICE *d;

if (fn == NULL)
    return;
f = fopen (fn, "w");
if (f == NULL)
    exit (2);
for (i = 0; (d = sim_devices[i]) != NULL; i++) {
    MTAB *m;
    DEBTAB *dep;
    REG *r;
    uint32 u, att = 0, udis = 0, ndeb = 0, ndebdesc = 0, nreg = 0, nregnodesc = 0;

    for (u = 0; u < d->numunits; u++) {                 /* unit summary */
        if (d->units[u].flags & UNIT_ATTABLE)
            att++;
        if (d->units[u].flags & UNIT_DIS)
            udis++;
        }
    for (dep = d->debflags; dep && dep->name; dep++) {  /* debug flags */
        ndeb++;
        if (dep->desc && dep->desc[0])
            ndebdesc++;
        }
    for (r = d->registers; r && r->name; r++) {         /* registers */
        nreg++;
        if (!(r->desc && r->desc[0]))
            nregnodesc++;
        }
    fputs ("{\"dev\":", f);
    jstr (f, d->name);
    fprintf (f, ",\"numunits\":%u,\"flags\":%u,\"disable\":%d,\"dis\":%d"
                ",\"type\":%u,\"help\":%d,\"attach_help\":%d,\"description\":%d"
                ",\"attach\":%d,\"attable_units\":%u,\"dis_units\":%u"
                ",\"unit0_disable\":%d,\"ndeb\":%u,\"ndebdesc\":%u"
                ",\"nreg\":%u,\"nregnodesc\":%u,\"mtab\":[",
             d->numunits, d->flags, (d->flags & DEV_DISABLE) != 0,
             (d->flags & DEV_DIS) != 0, DEV_TYPE(d), d->help != NULL,
             d->attach_help != NULL, d->description != NULL,
             d->attach != NULL, att, udis,
             d->units ? ((d->units[0].flags & UNIT_DISABLE) != 0) : 0,
             ndeb, ndebdesc, nreg, nregnodesc);
    for (m = d->modifiers; m && m->mask; m++) {         /* MTAB entries */
        if (m != d->modifiers)
            fputc (',', f);
        fprintf (f, "{\"mask\":%u,\"match\":%u,\"valid\":%d,\"disp\":%d,\"p\":",
                 m->mask, m->match, m->valid != NULL, m->disp != NULL);
        jstr (f, m->pstring);
        fputs (",\"m\":", f);
        jstr (f, m->mstring);
        fputs (",\"h\":", f);
        jstr (f, m->help);
        fputc ('}', f);
        }
    fputs ("]}\n", f);
    }
fclose (f);
exit (0);
}
