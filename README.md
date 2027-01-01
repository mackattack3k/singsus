# Singalong

Synced lyrics on a Volvo Sensus head unit with software 3.2, for the song that plays. Unofficial, not by Volvo, Apple, Google or Spotify.

**Works in a car with CarPlay (0.2.0). Android Auto is not tried in a car yet.** Unofficial software can damage the head unit. You use it at your own risk.

| Plays in | Title and artist | Time in the song |
|---|---|---|
| CarPlay, any app on the phone | from the unit | from the unit |
| Android Auto, any app on the phone | from the unit | counted from when the title changes. The unit does not keep it |
| Senstream, a version with `src/share.h` | from Senstream | from Senstream |
| Radio | not yet | not yet |

## How it works

The phone tells the unit what plays. The unit's own `NEventWatcher.exe` (CarPlay) and `AndroidAuto.exe` keep that in their memory.
Singalong reads it ten times a second (`src/watcher.c`, `src/playing.c`). It only reads, and only after it has checked that the program is
the build those places are known for. On other software it says so and reads nothing.

The lyrics come from [LRCLIB](https://lrclib.net) (`src/lyrics.c`). It is sent the title, artist, album and length of each song, and nothing about you or the car.
If the car has no internet it tries again, at most once a minute.

In full screen, -1 and +1 move the lyrics by a line, until the next song.

## Try it in the car

1. `../senstream/.venv/bin/python build.py car CB` makes `build/car`. Each build needs higher letters than the last one installed.
   Senstream rides on the same part number, so its letters count too.
2. Put the VBF on a USB stick, and make a folder `Singalong` on the stick for the logs.
3. Install it with Homebrew: Repositories, Install from USB. Then the stick can come out: the logs stay in the car.
4. Play a song and open Singalong. Tap it for the full screen.
5. Afterwards put the stick in and open Singalong for ten seconds. The logs of the last runs land on it. No titles are in them.

**Radio, to find where its text is:** make a folder `radio` inside `Singalong` on the stick. Play a station that shows the song, open Singalong,
write down what the car shows, and wait two minutes. `radio1.bin` and `radio2.bin` are then a copy of the radio program's memory. Do not publish them.

## Test

    python3 tests/run.py                                        the reading, the clock and the lyrics, on this computer
    ../senstream/.venv/bin/python build.py package              the app folder for the unit
    ../senstream/.venv/bin/python tests/emulate.py              the real ARM program with a made-up unit around it

## Plan

- Radio: find its text, then split it into artist and title
- Bluetooth and USB music
