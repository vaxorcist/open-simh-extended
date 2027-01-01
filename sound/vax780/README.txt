VAX-11/780 sounds (sound/vax780)
================================

The system sounds of the vax780 simulator (VAX-11/780 and VAX-11/785): the
three blowers of the machine.  They are used when sound is enabled (SET
REALISM ENABLED; see HELP SET SOUND).

File          Content                                       Use
------------  --------------------------------------------  ---------
starting.wav  three power relays close, the blowers start   STARTING
running.wav   three blowers running (17.07 s, seamless)     RUNNING
stopping.wav  the relays open, the blowers run down         STOPPING

All files are mono, 16 bit, 44100 Hz WAV.

These are not recordings of a VAX-11/780.  They are made from Ulli's
(vaxorcist) recordings of the one blower of his VAX-11/750
(sound/default_cpu) by make_three_blowers.py (directory tools of the branch
notes).  Three similar, but slightly different blowers are added:

Blower  Speed   Level  Tone               Phase  Switches on  Switches off
------  ------  -----  -----------------  -----  -----------  ------------
1       1.000   1.00   as recorded        0.00   at once      at once
2       0.979   0.92   -0.7 dB/octave     0.37   15 ms later  10 ms later
3       1.017   0.86   +0.6 dB/octave     0.71   25 ms later  15 ms later

The different speeds make the blowers beat slowly against each other.  The
phase is the position in the loop (1 = 17.07 s).  The delays are short,
because three almost identical relays are powered at the same time.

Files of the same names in a directory of SET SOUND PATH (or
SIMH_SOUND_PATH) win over these, and SET SOUND STARTING=, RUNNING= and
STOPPING= name other files.

License
-------
Copyright (c) 2026, Ulli (vaxorcist)

Permission is hereby granted, free of charge, to any person obtaining a
copy of these sound files (the "Software"), to deal in the Software
without restriction, including without limitation the rights to use,
copy, modify, merge, publish, distribute, sublicense, and/or sell copies
of the Software, and to permit persons to whom the Software is furnished
to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included
in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
THE AUTHOR BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

Except as contained in this notice, the name of the author shall not be
used in advertising or otherwise to promote the sale, use or other
dealings in this Software without prior written authorization from the
author.
