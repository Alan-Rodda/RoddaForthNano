The included test uses the supplied ISP image and its main.map.
From this tests folder run
    npm install --no-save avr8js@0.21.0
    node check.cjs
For verbose transcripts set VERBOSE=1 in the environment.
For optional build verification install AVRA 1.4.2 and run
    python rebuild.py /path/to/m328Pdef.inc
A compatible include is in the Debian avra package under usr/share/avra.

AVR8js runs the AVR instructions. The harness supplies serial register
hooks, reset causes and a simple Flash model for unimplemented SPM.
It checks STK500v1 sync/signature, application programming and readback
via Optiboot, the reset path, native Flash execution, 96-page exhaustion,
address guards, absence of the gate, verification failure, missing last
page, CRC recovery, an empty RAM dictionary after SAVE and user erase.
It does not emulate electrical timing, USB, physical fuses, lock protection,
brownout, RWW stalls, watchdog timing or endurance. Do not infer a physical
hardware verification from these tests.
