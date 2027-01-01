/* sim_sound.h: common sound support for all simulators

   Copyright (c) 2026, Ulli (vaxorcist)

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

   11-Nov-26    Ulli    Floppy disk drives (SND_FLOPPY): motor, head load and
                        unload, step clicks, rotational position from time;
                        repeated one-shots in the mixer
   08-Nov-26    Ulli    Cartridge streamers (SND_STREAMER, TK50): buffer,
                        streaming and repositioning, serpentine tracks;
                        realtime clock sim_sound_rt_us ()
   07-Nov-26    Ulli    Tape transports (SND_REEL), realtime timers shared
                        with the spindles, playback rate with glides,
                        delayed and time-limited voices
   03-Nov-26    Ulli    Spindles: common spin-up/spin-down support for
                        removable-media disk drives; realistic durations
   03-Nov-26    Ulli    Run hooks for devices; power on restores unit loops
   02-Nov-26    Ulli    Phase B: unit loops, optional samples, throttle default
   02-Nov-26    Ulli    First version (phase A: core, mixer, system sounds)

   Overview
   --------
   sim_sound provides sound output that any simulator and any device can use.
   The audio output is implemented with the SDL2 audio subsystem.  When a
   simulator is built without SDL2 (USE_SIM_SOUND not defined), or when the
   host has no usable audio device, every playback request is silently
   ignored; all other functions (the SET/SHOW SOUND commands, the "realism
   mode" flag, the power state) still work, so a configuration script
   behaves the same on every host.

   Sound classes
   -------------
   - System sounds (group SYSTEM): a "starting" one-shot, a "running" loop
     and a "stopping" one-shot, e.g. the power relay and blower of a
     VAX-11/750.  The system is powered on by the first RUN or BOOT command
     and powered off by EXIT/QUIT or by SET SOUND POWER=OFF.  Returning to
     the sim> prompt (HALT, ^E, breakpoints, STEP, EXPECT matches) does not
     change the power state, just as halting a real CPU does not switch off
     its fans.
   - Unit loops (groups DISK/TAPE): one loop per unit (e.g. a spinning
     spindle); started and stopped by device code.  The audio thread keeps
     playing them while the simulator sits at the sim> prompt.
   - Events (group EVENT or the device's group): fire-and-forget one-shots
     such as a seek.  Playing an event only queues a request and never
     blocks the simulation.
   - Timed voices: a voice can start after a delay, fade out after a given
     lifetime and change its playback rate (pitch and speed) in a glide.
     The audio thread times them by itself, so they stay correct while the
     simulator sits at the sim> prompt (e.g. a tape rewinding: the reel
     whine rises and falls as the tape moves from one reel to the other).

   Realism mode
   ------------
   SET REALISM ENABLED switches on the realism mode (see sim_sound_enabled()),
   independent of whether audio output is actually available.  Devices use
   it to select realistic timing and operator behavior (OFFLINE/ONLINE).
   Because this changes device behavior, SET REALISM ENABLED/DISABLED is
   rejected while any disk or tape unit is attached.  A simulator can also
   register a realistic CPU speed (sim_sound_set_throttle ()); it is set
   with SET THROTTLE when sound is enabled, unless the user has already set
   a throttle himself, and removed again when sound is disabled.

   Mixing
   ------
   All voices are summed in floating point with fixed headroom (-6 dB); a
   soft limiter on the master bus only acts near full scale, so overlapping
   sounds never clip hard.  Identical loops can be started at a random
   position (SND_F_RANDPHASE) so that N of them add up with sqrt(N) like
   independent real machines instead of coherently with N.
*/

#ifndef SIM_SOUND_H_
#define SIM_SOUND_H_     0

#include "sim_defs.h"

#ifdef  __cplusplus
extern "C" {
#endif

/* Mixer groups.  Every voice belongs to one group; each group has its own
   volume and mute switch in addition to the master volume. */

#define SND_GRP_SYSTEM  0                       /* system sounds (fans, power) */
#define SND_GRP_DISK    1                       /* disk spindles and seeks */
#define SND_GRP_TAPE    2                       /* tape drives */
#define SND_GRP_EVENT   3                       /* other events */
#define SND_GRP_COUNT   4                       /* number of groups */

/* Playback flags for sim_sound_play () */

#define SND_F_LOOP      0x0001                  /* loop the sample endlessly */
#define SND_F_RANDPHASE 0x0002                  /* start a loop at a random position */

/* Glide curves for sim_sound_glide () */

#define SND_GLIDE_LINEAR 0                      /* the rate changes linearly */
#define SND_GLIDE_REEL   1                      /* 1/rate^2 changes linearly: a tape reel at
                                                   constant tape speed (its radius^2 changes
                                                   linearly, its rotation rate is ~ 1/radius) */

/* A loaded, converted sample (opaque to callers) */

typedef struct SND_SAMPLE SND_SAMPLE;

/* A playing voice is identified by a handle; 0 means "no voice".
   Handles are never reused during the life of the simulator. */

typedef int32 SND_HANDLE;

/* SCP commands: SET SOUND ... and SHOW SOUND (registered in scp.c) */

t_stat sim_sound_set (int32 flag, CONST char *cptr);
t_stat sim_sound_show (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, CONST char *cptr);
t_stat sim_realism_set (int32 flag, CONST char *cptr);      /* SET REALISM ENABLED|DISABLED */
t_stat sim_realism_show (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, CONST char *cptr);

/* Simulator defaults: the sound directory name (e.g. "vax750") and the
   file names of the system sounds.  Called once by a simulator during its
   initialization; any name may be NULL.  The files are searched as
   described in sim_sound_find_file () when sound is enabled. */

void sim_sound_set_system (const char *dir, const char *starting,
                           const char *running, const char *stopping);

/* Default sounds, used when a device or simulator has no sound of its own
   (per file: an own file always wins).  The default directories are
   searched like every sound directory (SET SOUND PATH, SIMH_SOUND_PATH,
   <exe>/sound, ./sound):
     SND_DEFAULT_DISK   seek sounds seek-s.wav, seek-m.wav, seek-l.wav
                        (used by sim_sound_seek_load ()); no default
                        spindle sounds
     SND_DEFAULT_TAPE   tape transport sounds load.wav, unload.wav,
                        rewind_start.wav, rewind.wav, rewind_stop.wav,
                        start.wav, motion.wav, stop.wav (the synthetic
                        TS11 sounds; used by sim_reel_set_type ())
     SND_DEFAULT_CPU    system sounds starting.wav, running.wav,
                        stopping.wav, only for a simulator that calls
                        sim_sound_use_default_cpu () (opt-in) during its
                        initialization
   SHOW SOUND lists the defaults in use. */

#define SND_DEFAULT_DISK        "default_disk"
#define SND_DEFAULT_TAPE        "default_tape"
#define SND_DEFAULT_CPU         "default_cpu"

void sim_sound_use_default_cpu (void);

/* Simulator default for the realistic CPU speed in the realism mode, as a
   SET THROTTLE argument (e.g. "300K"); NULL or "" for none. */

void sim_sound_set_throttle (const char *spec);

/* State queries */

t_bool sim_sound_enabled (void);                /* SET REALISM ENABLED: realism mode is on */
t_bool sim_sound_available (void);              /* audio output is actually open */
t_bool sim_sound_powered (void);                /* system power is on */

/* Hooks called by SCP */

void sim_sound_power_on (void);                 /* RUN or BOOT command */
void sim_sound_power_off (t_bool wait);         /* power off, optionally wait for the stopping sound */
void sim_sound_exit (void);                     /* simulator exit: power off and close audio */
void sim_sound_run_state (t_bool running);      /* instruction execution starts/stops */

/* Run hooks: a device can register a function that is called whenever
   instruction execution starts (running = TRUE, just before the first
   instruction, after any RUN/BOOT reset) or stops (running = FALSE, back
   at the sim> prompt, including STEP and breakpoints).  Used for things
   that go on in real time while the simulator is stopped, such as a disk
   spindle spinning up.  Registering the same function twice is harmless. */

void sim_sound_register_run_hook (void (*fn)(t_bool running));

/* Configuration checks: SET REALISM ENABLED calls every registered function
   before it switches the realism mode on; a function returns SCPE_OK, or
   prints why the configuration cannot run in the realism mode and returns
   an error, which refuses SET REALISM ENABLED (e.g. the RQ: RC25 drives
   only as pairs on a KLESI).  Each function is called twice: first with
   apply FALSE for all of them, where it must not change anything (a dry
   run: only the refusal is printed), then, if none refused, with apply
   TRUE, where it may adjust the configuration and say so (e.g. the RQ
   disables RD54 units on an SDI controller).  So a refusal by one device
   leaves every device as it was.  Registering the same function twice is
   harmless. */

void sim_sound_register_enable_check (t_stat (*fn) (t_bool apply));

/* Warning at BOOT if the unit to boot from cannot be read: nothing is
   attached, or (realism mode) the drive is not running or the tape is not
   loaded.  Many boot programs, e.g. VMB for the RP, HK and RL disks, wait
   for the drive without a message.  The boot goes on: the drive can be
   made ready meanwhile.

   sim_sound_register_boot_check ()  a device's function that returns NULL
       if the unit is ready, else what is wrong as the rest of a sentence
       that begins with the unit's name (written into buf).  Registering
       the same device twice is harmless.
   sim_spindle_boot_check ()         this text for a drive with a spindle
   sim_boot_unit_check ()            called by the BOOT commands */

void sim_sound_register_boot_check (DEVICE *dptr, const char *(*fn) (UNIT *uptr, char *buf, size_t size));
void sim_boot_unit_check (DEVICE *dptr, UNIT *uptr);

/* Storage devices that are neither DEV_DISK nor DEV_TAPE (e.g. the VAX
   8600 console RL02, which does not use sim_disk): their attached units
   keep SET REALISM ENABLED/DISABLED from changing the timing under them, as
   the units of disk and tape devices do.  Registering the same device
   twice is harmless. */

void sim_sound_register_storage (DEVICE *dptr);

/* Sample and voice API for devices.

   sim_sound_load ()     loads and converts a WAV file (cached by file name).
                         Call it while configuring (e.g. on SET or ATTACH),
                         never in the I/O path: it reads a file.  Returns
                         NULL (and warns once) if the file is not found or
                         sound output is not available.
   sim_sound_play ()     starts playing a sample in a group with a gain
                         (1.0 = as recorded).  Only queues a request; safe
                         to call from any thread.  Returns 0 for a NULL
                         sample or when sound output is not available.
   sim_sound_stop ()     stops a voice, fading it out over fade_ms
                         milliseconds (0 = a short click-free fade).
   sim_sound_duration () length of a sample in seconds (0.0 for NULL).
   sim_sound_play_rate () like sim_sound_play (), at a playback rate (1.0 =
                         as recorded, 2.0 = an octave higher and twice as
                         fast), fading in over fade_ms.
   sim_sound_play_timed () also with a delay before the start and a
                         lifetime (seconds, 0 = none) after which the voice
                         fades out over fade_ms.  The audio thread does the
                         timing, so it goes on at the sim> prompt.
   sim_sound_glide ()    changes the playback rate of a voice to rate over
                         secs seconds along a curve (SND_GLIDE_xxx).
   sim_sound_extend ()   gives a voice a new lifetime of secs from now (0:
                         none).
*/

SND_SAMPLE *sim_sound_load (const char *dir, const char *file);
SND_SAMPLE *sim_sound_load_optional (const char *dir, const char *file);
SND_HANDLE sim_sound_play (SND_SAMPLE *smp, int32 group, double gain, uint32 flags);
void sim_sound_stop (SND_HANDLE handle, uint32 fade_ms);
double sim_sound_duration (const SND_SAMPLE *smp);
SND_HANDLE sim_sound_play_rate (SND_SAMPLE *smp, int32 group, double gain, uint32 flags,
                                double rate, uint32 fade_ms);
SND_HANDLE sim_sound_play_timed (SND_SAMPLE *smp, int32 group, double gain, uint32 flags,
                                 double rate, double delay_s, double life_s, uint32 fade_ms);
void sim_sound_glide (SND_HANDLE handle, double rate, double secs, int32 curve);
void sim_sound_extend (SND_HANDLE handle, double secs);

/* Unit loops: the sound of a unit that runs continuously, e.g. a disk
   spindle, made of three optional samples: a start one-shot (spin-up), a
   loop (running) and a stop one-shot (spin-down).  Missing samples are
   simply skipped, so a device can call these functions whether or not
   such sounds exist.

   sim_sound_unit_load ()   loads the three samples (quietly: none of them
                            is required).  Call it on ATTACH or similar.
   sim_sound_unit_start ()  plays the start sample followed seamlessly by
                            the loop; the loop starts at a random position
                            so that several identical units sound like
                            independent machines (sqrt(N) growth).
   sim_sound_unit_stop ()   fades the loop out and plays the stop sample.
*/

typedef struct {
    SND_SAMPLE *start;                          /* start one-shot (or NULL) */
    SND_SAMPLE *run;                            /* loop (or NULL) */
    SND_SAMPLE *stop;                           /* stop one-shot (or NULL) */
    SND_HANDLE handle;                          /* playing start/loop voice */
    t_bool active;                              /* unit started (between start and stop) */
    t_bool silenced;                            /* silenced by power off, restored by power on */
    int32 group;                                /* group and gain of the last start */
    double gain;
    } SND_UNITLOOP;

void sim_sound_unit_load (SND_UNITLOOP *ul, const char *dir, const char *start,
                          const char *run, const char *stop);
void sim_sound_unit_start (SND_UNITLOOP *ul, int32 group, double gain);
void sim_sound_unit_stop (SND_UNITLOOP *ul, int32 group, double gain);

/* Realistic durations.  In the realism mode devices schedule realistic
   times given in microseconds.  sim_activate_after () is not used for
   that: it goes through the timer calibration, which during a throttled
   boot can tie an event to a much later timer tick.  These functions
   convert at the throttle's target rate when a throttle is set as xK or
   xM (the realism mode sets one), else at the current rate estimate. */

double sim_sound_inst_per_us (void);
void sim_sound_activate_us (UNIT *uptr, double usecs);

/* Realtime timers: a realistic duration that is simulated time while the
   CPU runs (the guest always sees the full time) and wall time while the
   simulator is stopped at the sim> prompt.  Each timer has its own timer
   unit (internal devices INT-<kind>, INT-<kind>2, ...; no fixed limit),
   which device resets, controller clears and the emptied event queue of
   RUN/BOOT do not affect: at the prompt the remaining time is kept in the
   structure and scheduled again when execution resumes.  When the time is
   over, done () is called (at the prompt: when the timer is next looked
   at with sim_sound_timer_busy (), or when execution resumes); it may
   start the timer again.

   sim_sound_timer_init ()    once per timer; kind names its internal
                              device ("SPINDLE", "REEL"); FALSE if out of
                              memory.  Later calls do nothing.
   sim_sound_timer_start ()   time usecs from now (restarts a busy timer).
   sim_sound_timer_cancel ()  stop timing, without calling done ().
   sim_sound_timer_busy ()    still timing? (at the prompt it first takes
                              the wall time into account)
   sim_sound_timer_left_s ()  seconds left. */

typedef struct SND_TIMER {
    UNIT *unit;                                 /* own timer unit (NULL: not initialized) */
    void (*done) (struct SND_TIMER *t);         /* the time is over */
    void *ctx;                                  /* owner (e.g. the spindle) */
    t_bool busy;                                /* timing */
    t_bool paused;                              /* at the prompt: the time is kept in left_us */
    double left_us;                             /* ... time left */
    uint32 ref_ms;                              /* ... at this wall clock time */
    } SND_TIMER;

/* Realtime clock: microseconds that advance with the simulated time while
   the CPU runs and with the wall time while the simulator is stopped at
   the sim> prompt (the time base of the cartridge streamers). */

double sim_sound_rt_us (void);

t_bool sim_sound_timer_init (SND_TIMER *t, const char *kind, void (*done) (SND_TIMER *t), void *ctx);
void sim_sound_timer_start (SND_TIMER *t, double usecs);
void sim_sound_timer_cancel (SND_TIMER *t);
t_bool sim_sound_timer_busy (SND_TIMER *t);
double sim_sound_timer_left_s (SND_TIMER *t);

/* Spindles: the drive RUN/STOP button of removable-media disk drives.

   A SND_SPINDLE per drive is stopped, spinning up, ready or spinning
   down.  The device tells it about the RUN/STOP button and asks for its
   state; it calls back the device when the drive is up to speed and when
   it is at rest.

   - Normal mode (sound disabled): start and stop take effect at once and
     the callbacks are made at once.
   - Realism mode: the spin-up takes *spinup_ms and the spin-down
     *spindown_ms (the device's registers), timed by a realtime timer
     (SND_TIMER, internal devices INT-SPINDLE, INT-SPINDLE2, ...): while
     the CPU runs this is simulated time, so the guest always sees the
     full time; while the simulator is stopped at the sim> prompt it goes
     on in wall time.  The spindle sounds (prefix_spinup.wav, prefix_running.wav,
     prefix_spindown.wav) play if they exist.

   sim_spindle_init ()   once per drive (e.g. in the device reset); later
                         calls do nothing.
   sim_spindle_load ()   load the optional spindle sounds (on ATTACH).
   sim_spindle_start ()  RUN: spin up (also from spinning down).
   sim_spindle_stop ()   STOP: spin down (also from spinning up).
   sim_spindle_off ()    the pack is gone (DETACH): stopped at once, no
                         callback; the spin-down sound plays if it turned.
   sim_spindle_ready ()  stopped -> ready at once without sound or callback
                         (normal-mode ATTACH, which spins up at once).
   sim_spindle_state ()  SND_SPIN_xxx; at the prompt it first takes the
                         wall time into account (and may call back).
   sim_spindle_wait ()   at the prompt: wait, with messages, until the
                         drive is ready or at rest; the WRU character
                         (Ctrl-E) or Ctrl-C ends the wait early (the drive
                         goes on; a DO script ends there).
   sim_spindle_show ()   "offline", "spinning up, n s left", "online", ... */

#define SND_SPIN_STOPPED 0                      /* at rest (offline) */
#define SND_SPIN_UP      1                      /* spinning up */
#define SND_SPIN_READY   2                      /* up to speed (online) */
#define SND_SPIN_DOWN    3                      /* spinning down */

typedef struct SND_SPINDLE {
    UNIT *uptr;                                 /* drive unit (NULL: not initialized) */
    int32 *spinup_ms;                           /* device register: spin-up time */
    int32 *spindown_ms;                         /* device register: spin-down time */
    void (*on_ready) (UNIT *uptr);              /* up to speed (may be NULL) */
    void (*on_stopped) (UNIT *uptr);            /* at rest (may be NULL) */
    int32 group;                                /* sound group and gain */
    double gain;
    int32 state;                                /* SND_SPIN_xxx */
    SND_TIMER tmr;                              /* spin-up/spin-down timer */
    SND_UNITLOOP sound;                         /* spindle sounds */
    } SND_SPINDLE;

void sim_spindle_init (SND_SPINDLE *sp, UNIT *uptr, int32 *spinup_ms, int32 *spindown_ms,
                       void (*on_ready) (UNIT *uptr), void (*on_stopped) (UNIT *uptr),
                       int32 group, double gain);
void sim_spindle_load (SND_SPINDLE *sp, const char *dir, const char *prefix);
void sim_spindle_start (SND_SPINDLE *sp);
void sim_spindle_stop (SND_SPINDLE *sp);
void sim_spindle_off (SND_SPINDLE *sp);
void sim_spindle_ready (SND_SPINDLE *sp);
int32 sim_spindle_state (SND_SPINDLE *sp);
void sim_spindle_wait (SND_SPINDLE *sp);
t_stat sim_spindle_show (FILE *st, SND_SPINDLE *sp);
const char *sim_spindle_boot_check (SND_SPINDLE *sp, char *buf, size_t size);

/* Tape transports (reel-to-reel 9-track drives): the operator panel
   (load, rewind, unload, on-line), the physical tape position and the
   timing of tape motion, and the transport sounds.

   The device keeps the controller semantics; the SND_REEL keeps the
   transport.  A transport type (SND_REEL_TYPE, a constant table in the
   device) gives the speeds, gaps, start/stop and load/unload times.

   Physical position: inches from the BOT marker, counted from the
   records the device moves over (bytes / bpi + the interrecord gap; a
   tape mark; an erase).  It gives the rewind time, the reel radii (the
   pitch of the reel motors) and the physical end of tape: the EOT marker
   is REEL_EOT_FT before the end of the tape, the BOT marker
   REEL_LEADER_FT after its start, so a reel of L feet has L - 41 feet
   between the markers.

   States: no reel -> mounted (not loaded) -> loading -> ready (loaded,
   at rest) <-> moving / rewinding; ready or rewinding -> unloading ->
   mounted.  The device is called back (on_done) when a load, a motion,
   a rewind or an unload is over.

   - Normal mode (sound disabled): everything takes effect at once (the
     callbacks are made at once); the position is still counted.
   - Realism mode: the times are realistic; long actions (load, rewind,
     unload) go on in wall time at the prompt (realtime timer, internal
     devices INT-REEL, ...).

   Sounds: <dir>/<prefix>_<name>.wav, else default_tape/<name>.wav, for
   the names load, unload, rewind_start, rewind (a loop of a reel motor,
   played once per reel with a pitch glide that follows the reel's
   rotation rate), rewind_stop, start, motion (a loop while the tape
   moves at read/write speed), stop.

   sim_reel_init ()       once per transport.
   sim_reel_set_type ()   the transport type; loads the sounds.
   sim_reel_mount ()      ATTACH: the reel is mounted; normal mode: also
                          loaded at once (at BOT).
   sim_reel_remove ()     DETACH: everything stops, no reel.
   sim_reel_load ()       LOAD button: thread the tape and go to BOT.
   sim_reel_rewind ()     rewind to BOT (button or command).
   sim_reel_unload ()     rewind and unload onto the supply reel.
   sim_reel_abort ()      stop what is going on (subsystem initialize),
                          without callback; the position is where the
                          tape got to.
   sim_reel_motion_begin (), sim_reel_record (), sim_reel_tapemark (),
   sim_reel_erase (), sim_reel_motion_end ():
                          (sim_reel_erase: a length of tape moved without
                          records, e.g. an erase or blank tape; negative:
                          in reverse)
                          a guest motion command: count the records the
                          device moves over, then start the motion;
                          motion_end returns the time in microseconds
                          (0: done at once, no callback; normal mode).
   sim_reel_past_eot ()   at or beyond the EOT marker.
   sim_reel_past_end ()   the physical end of the tape is reached.
   sim_reel_state (), sim_reel_wait (), sim_reel_show (): state (at the
                          prompt the wall time is taken into account),
                          waiting with messages at the prompt, display. */

#define SND_REEL_NOREEL     0                   /* no reel mounted */
#define SND_REEL_MOUNTED    1                   /* reel mounted, tape not loaded */
#define SND_REEL_LOADING    2                   /* load sequence */
#define SND_REEL_READY      3                   /* loaded, tape at rest */
#define SND_REEL_MOVING     4                   /* guest motion command */
#define SND_REEL_REWINDING  5                   /* rewinding to BOT */
#define SND_REEL_UNLOADING  6                   /* rewinding and unloading */

#define SND_REEL_DONE_LOAD   1                  /* on_done (): what is over */
#define SND_REEL_DONE_MOTION 2
#define SND_REEL_DONE_REWIND 3
#define SND_REEL_DONE_UNLOAD 4

#define SND_REEL_NSMP       8                   /* number of transport sounds */

#define REEL_LEADER_FT      16                  /* tape start to the BOT marker */
#define REEL_EOT_FT         25                  /* EOT marker to the tape end */

typedef struct {
    const char *name;                           /* "TS11" */
    const char *dir;                            /* sound directory, e.g. "ts11" */
    const char *prefix;                         /* sound file prefix, e.g. "ts11" */
    double ips;                                 /* read/write speed (in/s) */
    double rewind_ips[3];                       /* rewind speed with 600, 1200, 2400 ft reels */
    double bpi;                                 /* recording density */
    double gap_in;                              /* interrecord gap */
    double tm_in;                               /* tape mark with its gap */
    double start_ms;                            /* start time (start/stop motion) */
    double stop_ms;                             /* stop time */
    double ramp_in;                             /* tape moved during a start plus a stop */
    double access_ms;                           /* streaming drive: access from rest; 0: the
                                                   tape starts and stops for every record */
    double rewind_extra_ms;                     /* ramps, BOT overshoot and creep back */
    double erase_in;                            /* one erase */
    double clean_in;                            /* clean: forward and back again */
    int32 load_ms;                              /* default LOADTIME */
    int32 unload_ms;                            /* default UNLOADTIME (from BOT) */
    } SND_REEL_TYPE;

typedef struct SND_REEL {
    UNIT *uptr;                                 /* tape unit (NULL: not initialized) */
    const SND_REEL_TYPE *type;                  /* transport type */
    int32 *load_ms;                             /* device registers: LOADTIME */
    int32 *unload_ms;                           /*  UNLOADTIME */
    int32 *reel_ft;                             /*  reel length 600/1200/2400 */
    void (*on_done) (UNIT *uptr, int32 what);   /* a load/motion/rewind/unload is over */
    int32 group;                                /* sound group and gain */
    double gain;
    int32 state;                                /* SND_REEL_xxx */
    uint32 pos;                                 /* position from the BOT marker, 1/10000 in
                                                   (a register for SAVE/RESTORE) */
    double rew_from_in;                         /* rewinding: position at the start */
    double rew_ips;                             /*  ... speed */
    double rew_us;                              /*  ... time of the rewind part */
    double tot_us;                              /*  ... time of the whole action */
    double mot_us;                              /* motion being counted: time */
    double mot_in;                              /*  ... distance (+ forward, - reverse) */
    int32 mot_items;                            /*  ... records and tape marks */
    t_bool mot_rev;                             /*  ... direction of the last item */
    t_bool streaming;                           /* streaming drive: the tape still moves */
    t_bool stream_rev;                          /*  ... in this direction */
    SND_TIMER tmr;                              /* load/motion/rewind/unload timer */
    SND_TIMER coast;                            /* streaming: the tape coasts through a gap */
    SND_SAMPLE *smp[SND_REEL_NSMP];             /* the transport sounds */
    SND_HANDLE h[SND_REEL_NSMP + 1];            /* voices in use (one more: second reel) */
    } SND_REEL;

void sim_reel_init (SND_REEL *r, UNIT *uptr, int32 *load_ms, int32 *unload_ms, int32 *reel_ft,
                    void (*on_done) (UNIT *uptr, int32 what), int32 group, double gain);
void sim_reel_set_type (SND_REEL *r, const SND_REEL_TYPE *type);
void sim_reel_mount (SND_REEL *r);
void sim_reel_remove (SND_REEL *r);
t_stat sim_reel_load (SND_REEL *r);
t_stat sim_reel_rewind (SND_REEL *r);
t_stat sim_reel_unload (SND_REEL *r);
void sim_reel_abort (SND_REEL *r);
void sim_reel_motion_begin (SND_REEL *r);
void sim_reel_record (SND_REEL *r, uint32 bytes, t_bool reverse);
void sim_reel_tapemark (SND_REEL *r, t_bool reverse);
void sim_reel_erase (SND_REEL *r, double inches);
double sim_reel_motion_end (SND_REEL *r);
double sim_reel_pos_in (SND_REEL *r);
void sim_reel_set_bot (SND_REEL *r);
t_bool sim_reel_past_eot (SND_REEL *r);
t_bool sim_reel_past_end (SND_REEL *r);
int32 sim_reel_state (SND_REEL *r);
void sim_reel_wait (SND_REEL *r);
t_stat sim_reel_show (FILE *st, SND_REEL *r);

/* Cartridge streamers (TK50; prepared for the TK70): a single-reel
   cartridge whose tape is threaded onto a take-up reel in the drive,
   recorded serpentine (track after track, alternately forward and in
   reverse), streaming at one speed with a buffer between the host and the
   tape.

   Streaming and repositioning: reading, the drive reads ahead into the
   buffer at the tape's data rate until the buffer is full, then stops and
   repositions (backs up behind the last block); it starts again (and
   first runs up to speed over the backed-up distance) when the host has
   emptied half of the buffer, or at once when the host waits for data.
   Writing, the host fills the buffer (a write ends at once while there is
   room); the drive starts when the buffer is half full (or on a flush),
   streams it onto the tape and stops and repositions when it runs empty.
   A host that keeps up keeps the tape streaming; a slower one gives the
   typical stream - stop - reverse - start cycle (one cycle of a full 32 KB
   buffer: about 3 s on a TK50).

   Time base: sim_sound_rt_us ().  The model is evaluated lazily when the
   host acts; it may be dated into the future (e.g. a write that has to
   wait for a flush); the sounds of the predicted timeline are queued with
   delays and lifetimes and requeued when the host changes the timeline.

   Positions: the logical position is the amount of tape (in inches along
   all tracks) behind the host's data; the physical position (distance
   from BOT on the tape) follows from the serpentine layout.  EOT is at the
   end of the last track.  Spacing and rewinding move along the physical
   tape (no fast search: a far file may take minutes).

   States: no cartridge (not attached) -> inserted (handle down, not
   loaded) -> loading (Load/Unload button in; a random time between the
   load limits, plus the calibration of a new cartridge) -> ready ->
   unloading (button out or the host's unload: rewind, then unload) ->
   inserted.  Normal mode (sound disabled): loaded at once, no timing.

   Sounds: <dir>/<prefix>_<name>.wav, names load, calibrate (loop),
   unload, start, forward (loop), stop, rstart, reverse (loop), rstop;
   missing ones from default_tape (start, motion, stop, load, unload).

   sim_strm_init () ... sim_strm_set_type (): once; the type loads sounds.
   sim_strm_insert ()      ATTACH (new: the file was empty).
   sim_strm_remove ()      DETACH.
   sim_strm_load ()        Load/Unload button in.
   sim_strm_unload ()      button out, or the host's unload.
   sim_strm_read (), sim_strm_write (), sim_strm_tapemark ():
                           a record of n bytes; return the microseconds
                           until the command can end (0: at once).
   sim_strm_space ()       move by n bytes (negative: reverse; a position
                           command, a reverse read); microseconds.
   sim_strm_rewind ()      rewind to BOT; microseconds.
   sim_strm_flush ()       write the buffer out; microseconds.
   sim_strm_loaded (), sim_strm_past_eot (), sim_strm_state (),
   sim_strm_wait (), sim_strm_show (): queries, prompt waiting, display. */

#define SND_STRM_NOCART     0                   /* states */
#define SND_STRM_INSERTED   1
#define SND_STRM_LOADING    2
#define SND_STRM_READY      3
#define SND_STRM_UNLOADING  4

#define SND_STRM_DONE_LOAD   1                  /* on_done (): what is over */
#define SND_STRM_DONE_UNLOAD 2

#define SND_STRM_NSMP       9                   /* number of sounds */
#define SND_STRM_NSEG       24                  /* queued sound segments */

typedef struct {
    const char *name;                           /* "TK50" */
    const char *dir;                            /* sound directory "tk50" */
    const char *prefix;                         /* sound file prefix "tk50" */
    double ips;                                 /* tape speed (in/s) */
    double rewind_ips;                          /* rewind speed */
    double rate;                                /* data rate (bytes/s) */
    double bytes_per_in;                        /* formatted bytes per inch of a track */
    int32 tracks;                               /* serpentine tracks */
    double track_in;                            /* usable length of a track (in) */
    double tape_in;                             /* tape length (in) */
    double start_s;                             /* start (to speed) */
    double stop_s;                              /* stop */
    double stop_in;                             /* stop distance */
    double tm_bytes;                            /* a tape mark, as data */
    double hub_r;                               /* take-up reel: hub radius (in) */
    double tape_t;                              /*  tape thickness in the pack (in) */
    double ref_r;                               /*  radius at which the loops were made */
    int32 load_min_ms, load_max_ms;             /* default registers */
    int32 cal_ms, unload_ms;
    int32 buffer, backup_in, repos_ms;
    } SND_STRM_TYPE;

typedef struct {                                /* device registers (int32 each) */
    int32 buffer;                               /* BUFFER: bytes */
    int32 backup_in;                            /* BACKUP: reposition distance (in) */
    int32 repos_ms;                             /* REPOS: stop, reverse, stop (ms) */
    int32 load_min_ms;                          /* LOADMIN, LOADMAX: load time limits */
    int32 load_max_ms;
    int32 cal_ms;                               /* CALTIME: calibration of a new cartridge */
    int32 unload_ms;                            /* UNLOADTIME: unload after the rewind */
    } SND_STRM_REGS;

typedef struct {                                /* a queued sound segment */
    int32 kind;                                 /* sound index, -1: free */
    double at;                                  /* start (rt us) */
    double end;                                 /* end of a loop (rt us) */
    SND_HANDLE h;
    } SND_STRM_SEG;

typedef struct SND_STREAMER {
    UNIT *uptr;                                 /* unit (NULL: not initialized) */
    const SND_STRM_TYPE *type;
    SND_STRM_REGS *regs;
    void (*on_done) (UNIT *uptr, int32 what);
    int32 group;
    double gain;
    int32 state;                                /* SND_STRM_xxx */
    t_bool newcart;                             /* the cartridge is new (empty file) */
    double act_end;                             /* load/unload: end (rt us) */
    int32 mode;                                 /* motion: idle, start, stream, repos, move */
    int32 dir;                                  /* buffer: 0 none, 1 read-ahead, 2 write */
    t_bool backed;                              /* repositioned: run up before data */
    t_bool flush;                               /* write the buffer out */
    t_bool mv_rev;                              /* move: in reverse */
    t_bool mv_rewind;                           /* move: a rewind */
    double mv_from;                             /* move: physical start (in) */
    double mv_lfrom;                            /* move: logical start (in) */
    double mv_t0;                               /* move: start (rt us) */
    double lpos;                                /* logical position (in along the tracks) */
    double bufc;                                /* bytes in the buffer */
    double need;                                /* bytes a waiting command needs */
    double t;                                   /* the model is computed up to t (rt us) */
    double pend;                                /* end of a start/repos/move phase */
    uint32 pos_mil;                             /* lpos in 1/1000 in (register, SAVE) */
    SND_TIMER tmr;                              /* load/unload */
    SND_SAMPLE *smp[SND_STRM_NSMP];
    SND_HANDLE hact;                            /* load/unload/calibrate voices */
    SND_HANDLE hcal;
    SND_STRM_SEG seg[SND_STRM_NSEG];            /* queued motion sounds */
    } SND_STREAMER;

void sim_strm_init (SND_STREAMER *s, UNIT *uptr, SND_STRM_REGS *regs,
                    void (*on_done) (UNIT *uptr, int32 what), int32 group, double gain);
void sim_strm_set_type (SND_STREAMER *s, const SND_STRM_TYPE *type);
void sim_strm_set_defaults (SND_STRM_REGS *regs, const SND_STRM_TYPE *type);
void sim_strm_insert (SND_STREAMER *s, t_bool newcart);
void sim_strm_remove (SND_STREAMER *s);
t_stat sim_strm_load (SND_STREAMER *s);
t_stat sim_strm_unload (SND_STREAMER *s);
double sim_strm_read (SND_STREAMER *s, double bytes);
double sim_strm_write (SND_STREAMER *s, double bytes);
double sim_strm_tapemark (SND_STREAMER *s);
double sim_strm_space (SND_STREAMER *s, double bytes);
double sim_strm_rewind (SND_STREAMER *s);
double sim_strm_flush (SND_STREAMER *s);
t_bool sim_strm_loaded (SND_STREAMER *s);
t_bool sim_strm_past_eot (SND_STREAMER *s);
int32 sim_strm_state (SND_STREAMER *s);
void sim_strm_wait (SND_STREAMER *s);
t_stat sim_strm_show (FILE *st, SND_STREAMER *s);

/* Seek sounds: three samples (prefix-s.wav, prefix-m.wav, prefix-l.wav
   in dir, else seek-s/m/l.wav in SND_DEFAULT_DISK) for short, medium and
   long seeks.  sim_sound_seek () picks one by the
   distance and the device's limits (cylinders): up to s_lim short, up to
   m_lim medium, else long; distance 0 plays nothing unless forced long
   (a recalibrate).  Only in the realism mode. */

void sim_sound_seek_load (SND_SAMPLE *smp[3], const char *dir, const char *prefix);
int32 sim_sound_seek (SND_SAMPLE *smp[3], int32 dist, int32 s_lim, int32 m_lim,
                      t_bool force_long, int32 group, double gain);

/* Floppy disk drives: the drive mechanics (spindle motor, head load
   solenoid, stepper) for the timing and the sounds of a floppy drive.

   The device keeps the controller semantics; a SND_FLOPPY per drive keeps
   the mechanics.  A drive type (SND_FLP_TYPE; the standard ones are
   sim_flp_rx01, sim_flp_rx02, ...) gives speed, geometry and times; the
   adjustable times are device registers (SND_FLP_REGS, defaults from the
   type with sim_floppy_set_defaults ()).

   Motor:
   - SND_FLP_MOTOR_AC: an AC motor wired to the power line (RX01, RX02:
     no motor-on signal, H771 power supply): it runs while the system
     power is on (sim_sound power on/off), with or without a diskette.
   - SND_FLP_MOTOR_CTRL: a DC motor switched on by the controller and off
     after an idle time (RX50; later RX33, RX18): the device calls
     sim_floppy_motor () before a command (it returns the time until the
     motor is at speed) and sim_floppy_end () after it (which also restarts
     the motor-off timer, motoroff_ms).
   Shared mechanics: the two diskettes of an RX50 turn on one spindle motor
   and their heads sit on one carriage (sim_floppy_share ()): motor state,
   motor sounds and head position belong to the first drive of the pair;
   each diskette keeps its door, head load solenoid and rotational phase.
   Head: the head load solenoid loads the head at the first command and
   unloads it after hdunload_ms without a new command (the device calls
   sim_floppy_end () at the end of every command); the device unloads
   the other drive's head when it selects a drive, if the controller has
   one head load line.  Stepper: step_us per track, settle_us after a
   step (a head load needs hdload_us; the longer of the two counts).
   Rotation: the angular position of the diskette follows the realtime
   clock (sim_sound_rt_us: simulated time while the CPU runs, wall time at
   the prompt), with a random phase per inserted diskette, so a sector
   comes round at a definite time and the guest's interleave has its
   real effect.  Sectors are evenly spaced, the first after the index.

   Sounds (group DISK): <dir>/<prefix>_<name>.wav, else (a type with an
   alias, the RX01) <alias>/<alias>_<name>.wav of the drive with the same
   mechanics, else default_floppy/<name>.wav, for the names motor_start, motor (loop),
   motor_stop, disk (loop: a diskette turning in its jacket), head (loop:
   the head pad on the turning diskette), head_load, head_unload, step
   (one click per track), door_close (ATTACH), door_open (DETACH).

   Everything here is for the realism mode only: in the normal mode the
   device keeps its old timing and does not call these functions (those
   that it calls do nothing).

   sim_floppy_init ()      once per drive (device reset); registers the
                           drive, so that SET REALISM ENABLED/DISABLED is
                           refused while a diskette is attached.
   sim_floppy_set_defaults () register defaults from the type.
   sim_floppy_insert ()    ATTACH: diskette in, door closed.
   sim_floppy_remove ()    DETACH: door opened, diskette out.
   sim_floppy_seek ()      move the head to track (step clicks) and, with
                           load, load the head: returns the microseconds
                           until the head is settled on the track.
   sim_floppy_rotate ()    microseconds from now until nsect sectors
                           starting at sector index (0-based) have passed
                           under the head, the head being ready after_us
                           from now.
   sim_floppy_rev_us ()    one revolution in microseconds.
   sim_floppy_end ()       a command ends end_us from now: (re)start the
                           head unload timer.
   sim_floppy_unload ()    unload the head now (another drive selected).
   sim_floppy_steps ()     play n step clicks, one every period_us after
                           delay_us, without moving the head (a sweep).
   sim_floppy_track ()     current head position.
   sim_floppy_show ()      "diskette in, head loaded, track 12, motor
                           running".
   sim_floppy_share ()     the drive shares the motor and the carriage of
                           another (NULL: its own).
   sim_floppy_motor ()     CTRL motor: switch it on (or keep it on);
                           returns the microseconds until it is at speed.
   sim_floppy_motor_off () CTRL motor: switch it off now. */

#define SND_FLP_MOTOR_AC    0                   /* runs while the power is on */
#define SND_FLP_MOTOR_CTRL  1                   /* switched by the controller */

typedef struct {
    const char *name;                           /* "RX02" */
    const char *prefix;                         /* sound directory and file prefix "rx02" */
    double rpm;                                 /* rotation speed */
    int32 tracks;                               /* tracks per side */
    int32 sectors;                              /* sectors per track */
    int32 motor;                                /* SND_FLP_MOTOR_xxx */
    int32 powerup_steps;                        /* power on: the heads step in and back */
    int32 step_us;                              /* register defaults: step time per track */
    int32 settle_us;                            /* ... settle after steps */
    int32 hdload_us;                            /* ... head load (0: no solenoid) */
    int32 hdunload_ms;                          /* ... head unloaded after this idle time */
    int32 motorup_ms;                           /* ... motor run-up */
    int32 motoroff_ms;                          /* ... CTRL: idle time before the motor stops */
    const char *alias;                          /* NULL, or the prefix of a drive with the same
                                                   mechanics whose sounds come before the
                                                   defaults ("rx02" for the RX01) */
    } SND_FLP_TYPE;

typedef struct {                                /* device registers (int32 each) */
    int32 step_us;
    int32 settle_us;
    int32 hdload_us;
    int32 hdunload_ms;
    int32 motorup_ms;
    int32 motoroff_ms;
    } SND_FLP_REGS;

#define SND_FLP_NSMP        10                  /* sounds per drive */

typedef struct SND_FLOPPY {
    UNIT *uptr;                                 /* drive unit (NULL: not initialized) */
    const SND_FLP_TYPE *type;                   /* drive type */
    SND_FLP_REGS *regs;                         /* device registers */
    int32 group;                                /* sound group and gain */
    double gain;
    t_bool inserted;                            /* a diskette is in, door closed */
    t_bool head_loaded;                         /* head load solenoid on */
    int32 track;                                /* head position */
    double phase_us;                            /* rotational phase of the diskette */
    SND_TIMER unload_tmr;                       /* head unload after an idle time */
    t_bool loaded;                              /* sounds loaded */
    SND_SAMPLE *smp[SND_FLP_NSMP];              /* the sounds */
    SND_HANDLE motor_h;                         /* playing motor, disk and head loops */
    SND_HANDLE disk_h;
    SND_HANDLE head_h;
    struct SND_FLOPPY *mech;                    /* shares this drive's motor and carriage
                                                   (NULL: its own) */
    t_bool motor_on;                            /* CTRL motor switched on */
    double motor_ready_rt;                      /* ... at speed at this realtime clock (us) */
    SND_TIMER motor_tmr;                        /* ... switched off after an idle time */
    } SND_FLOPPY;

extern const SND_FLP_TYPE sim_flp_rx01;         /* RX01 (8", single density) */
extern const SND_FLP_TYPE sim_flp_rx02;         /* RX02 (8", single and double density) */
extern const SND_FLP_TYPE sim_flp_rx50;         /* RX50 (5.25", two diskettes, one motor) */

void sim_floppy_init (SND_FLOPPY *f, UNIT *uptr, const SND_FLP_TYPE *type, SND_FLP_REGS *regs,
                      int32 group, double gain);
void sim_floppy_set_defaults (SND_FLP_REGS *regs, const SND_FLP_TYPE *type);
void sim_floppy_insert (SND_FLOPPY *f);
void sim_floppy_remove (SND_FLOPPY *f);
double sim_floppy_seek (SND_FLOPPY *f, int32 track, t_bool load);
double sim_floppy_rotate (SND_FLOPPY *f, double after_us, int32 sector, int32 nsect);
double sim_floppy_rev_us (SND_FLOPPY *f);
void sim_floppy_end (SND_FLOPPY *f, double end_us);
void sim_floppy_unload (SND_FLOPPY *f);
void sim_floppy_steps (SND_FLOPPY *f, int32 n, double period_us, double delay_us);
int32 sim_floppy_track (SND_FLOPPY *f);
t_stat sim_floppy_show (FILE *st, SND_FLOPPY *f);
void sim_floppy_share (SND_FLOPPY *f, SND_FLOPPY *mech);
double sim_floppy_motor (SND_FLOPPY *f);
void sim_floppy_motor_off (SND_FLOPPY *f);

/* TU58 DECtape II cartridge drives (SND_TU58)

   A block-addressed tape: 512 blocks of 512 bytes on two tracks of 1024
   records of 128 bytes (TU58 DECtape II User's Guide EK-0TU58-UG-004).
   The record slots of a track alternate between two halves of 512
   records (1:2 interleave, inferred from the User's Guide figure 1-4):
   slot = 2 * (r % 512) + r / 512 for record r of the track, so the four
   records of a block lie two slots apart and blocks 0-127 (track 0),
   128-255 (track 0, the slots between), 256-383 and 384-511 (track 1)
   each run once over the whole tape.  Both tracks are read forward; the
   head has both tracks (track selection is electronic).

   The tape moves at 60 in/s to search and at 30 in/s to read or write
   (24 kbit/s, 42.7 ms per record); a slot is 1600 in / 1024 = 1.5625 in
   (52 ms at 30 in/s).  The model keeps the tape position of each drive
   (shared by both tracks: one tape).  Reaching a record: if the tape is
   already moving forward at read speed and the record is close ahead,
   the drive just reads it when it comes; otherwise it searches at 60
   in/s (forward or back, with a turnaround) to a run-up distance before
   the record and reads it at 30 in/s.  The tape stops at the end of each
   command (sim_tu58_stop).  Start/turnaround times and the run-up are
   device registers (provisional: not published).  With these the full
   length takes about 28 s (published maximum access 28 s) and a random
   access about 9 s (published average 9.3 s).

   Sounds (group TAPE): <dir>/<prefix>_<name>.wav for start, search
   (loop), read (loop), reverse (turnaround), stop, insert, remove; a
   missing one is taken from default_tape (start, motion (search at twice
   the rate), motion, stop, stop, load, unload).

   sim_tu58_init ()        once per drive (device reset).
   sim_tu58_insert ()      ATTACH: cartridge in (the tape at BOT).
   sim_tu58_remove ()      DETACH: cartridge out (a motion stops).
   sim_tu58_record_us ()   microseconds from now until record rec (0-2047,
                           the special address mode numbering: block * 4
                           + record of the block) has passed the head
                           (read or written); plays the motion sounds.
   sim_tu58_position_us () microseconds from now until the tape stands
                           at the start of record rec (Position command).
   sim_tu58_records_us ()  microseconds from now until n consecutive
                           records from rec have passed the head, starting
                           after_us from now (write/verify: read back).
   sim_tu58_stop ()        the command ends: the tape stops.
   sim_tu58_show ()        "cartridge in, block 12 (track 0), stopped". */

typedef struct {                                /* device registers (int32 each) */
    int32 start_ms;                             /* tape start (acceleration) */
    int32 turn_ms;                              /* reversal of the direction */
    int32 runup_hin;                            /* run-up before a record, 1/100 in */
    } SND_TU58_REGS;

typedef struct SND_TU58 {
    UNIT *uptr;                                 /* drive unit (NULL: not initialized) */
    SND_TU58_REGS *regs;                        /* device registers */
    int32 group;
    double gain;
    t_bool loaded;                              /* cartridge in */
    double pos_in;                              /* tape position under the head, in */
    double t_pos;                               /* sim_sound_rt_us () at pos_in */
    t_bool moving;                              /* moving forward at read speed */
    int32 last_rec;                             /* last record passed (-1: none) */
    SND_SAMPLE *smp[7];                         /* start, search, read, reverse, stop,
                                                   insert, remove */
    double search_rate;                         /* playback rate of the search sound */
    SND_HANDLE h_read;                          /* the read loop while moving */
    } SND_TU58;

#define SND_TU58_RECORDS        2048            /* per cartridge */
#define SND_TU58_REC_US         42700.8         /* 1024 bits at 41.7 us */

void sim_tu58_init (SND_TU58 *t, UNIT *uptr, SND_TU58_REGS *regs, int32 group, double gain);
void sim_tu58_set_defaults (SND_TU58_REGS *regs);
void sim_tu58_load (SND_TU58 *t, const char *dir, const char *prefix);
void sim_tu58_insert (SND_TU58 *t);
void sim_tu58_remove (SND_TU58 *t);
double sim_tu58_record_us (SND_TU58 *t, int32 rec);
double sim_tu58_position_us (SND_TU58 *t, int32 rec);
double sim_tu58_records_us (SND_TU58 *t, int32 rec, int32 n, double after_us);
void sim_tu58_stop (SND_TU58 *t, double after_us);
t_stat sim_tu58_show (FILE *st, SND_TU58 *t);

#ifdef  __cplusplus
}
#endif

#endif /* SIM_SOUND_H_ */
