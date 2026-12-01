# open-simh-extended/tests/help_audit/README.txt - v1, 2026-12-01

HELP/SHOW audit of the PDP-11 and VAX simulators (docs/HELP_SHOW_audit.md).

Files
  audit_dump.c   linked into a throw-away build of a simulator; with
                 SIM_AUDIT_DUMP=<file> it writes every device's SET/SHOW table
                 (MTAB), help/attach help/description presence, debug flags
                 and registers as JSON lines and exits before main().
  build.sh       builds /tmp/audit/bin/<sim> with -O0 and audit_dump.c.
  audit_run.py   per simulator: dump the tables, run the simulator once per
                 device (HELP dev, HELP dev SET/SHOW/ATTACH, SHOW dev, SHOW dev
                 <item>), compare; writes /tmp/audit/out/<sim>.json and the
                 raw output /tmp/audit/out/<sim>/<dev>.txt.
  aggregate.py   merges all simulators into /tmp/audit/summary.txt.
  summary.txt    the merged result of 2026-12-01 (before the hand review:
                 it still holds the false hits that the audit document lists
                 as removed).

Run (about 15 minutes on two cores)
  mkdir -p /tmp/audit
  ./build.sh pdp11 vax microvax1 rtvax1000 microvax2 microvax2000 \
     microvax3100 microvax3100e microvax3100m80 infoserver100 \
     infoserver150vxt infoserver1000 vaxstation3100m30 vaxstation3100m38 \
     vaxstation3100m76 vaxstation4000m60 vaxstation4000vlc \
     vax730 vax750 vax780 vax8200 vax8600
  for s in pdp11 vax ... vax8600; do python3 -I audit_run.py $s; done
  python3 -I aggregate.py

Finding kinds in summary.txt
  help_set_missing          SET item not listed by HELP dev SET
  help_show_missing         SHOW item not listed by HELP dev SHOW
  set_no_help_text          HELP dev SET line without a description
  set_show_name_differ      SET and SHOW name of one item differ
  setting_hidden_from_show  setting shown only by a named SHOW (MTAB_NMO)
  set_value_not_showable    value setting with no SHOW item of that name
  show_no_line_end          named SHOW output without a line end
  multiline_in_plain_show   line break inside an item of the plain SHOW
  no_device_help, no_attach_help, no_description
  not_in_device_help        SET name never mentioned by HELP dev
  debug_no_desc, reg_no_desc
  audit_note                device could not be enabled (SHOW items skipped)
