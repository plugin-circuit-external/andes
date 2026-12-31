# Andes

A WCLAP port of [Andes](https://github.com/artfwo/andes) by Artem Popov (GPL-3.0-or-later, commit 1fae551 of the branch master, whose sources
are those of version 0.2, the latest release). It is not an official build.

Build: `scripts/build-port.sh ../andes` in `circuit-forge`. The original has a Projucer file, `wclap/CMakeLists.txt` stands for it here. The
submodule JUCE isn't needed.

The original calls itself "still in early stages of development".

## What was changed

- The oscillator (`Source/Noise.cpp`) stays finite. With much warping it reaches places below -1 or above 65535, where the original's table index
  wraps but the distance to it doesn't: infinity, or numbers that aren't any. Everything else sounds the same to the bit.
- The output is limited to +39.9 dBFS. With full persistence and warping single samples reach several hundred, about one in a million over 10.
- "Randomize" makes the new gradients beside those that play, which change between two blocks. The original writes over them while they play.
- "Randomize" reaches the engine and tells the host that there is something to save.
- A saved session has the values as they are. The original's could be some milliseconds old.
- A session with a value that isn't a number gets the default for it.
- A reset by the host ends the notes at once.
- The voices look up the parameters by name once, not for every sample.
- `ANDES_HEADLESS` leaves out the editor in the module. The keys that sound come to the page's keyboard from the module.
- The editor writes with DejaVu Sans, the original with the system's font. The names under the knobs get 4 pixels more height, or they would lose the lower
  ends of letters.
- JUCE 8.0.18 in place of 5.3.2. The host shows a parameter's value (0.005 for the attack in seconds) instead of its position from 0 to 1.

## As in the original

- The 100 programs all are "Default" and do nothing, so they aren't offered.
- The seed can't be typed in.
- The parameters are called "env1att" and so on, without units.
- A note that takes over the voice of another one starts without a fade.

## What works

Tested in Chromium, WebKit and Firefox:

- Notes from the host, from the screen's keyboard and from the computer's keys, which are all released, also when the window loses the focus.
- All knobs, "Randomize" with and without audio running, and sessions, which come back with the same waveform.

The oscillator gives the same samples as the original wherever the original's are finite.

16 octaves at high sample rates need much computing time for each voice.

## Not tested

The page in a native host, and touch.
