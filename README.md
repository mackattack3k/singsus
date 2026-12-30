# Singalong

Synced lyrics on a Volvo Sensus head unit with software 3.2, for whatever plays over CarPlay. Unofficial, not by Volvo or Apple.

**Now it is only a test app.** It shows what the unit knows about the song: title, artist, album and time. No lyrics yet, and no internet.
**Not tried in a car.** Unofficial software can damage the head unit. You use it at your own risk.

## How it works

The iPhone tells the unit what plays, whichever app plays it. The unit's own `NEventWatcher.exe` keeps that at a fixed place in its memory.
Singalong reads it ten times a second (`src/watcher.c`, `src/playing.c`). It only reads, and only after it has checked that the program is
the build those places are known for. On other software it says so and does nothing.

## Try it in the car

1. `../senstream/.venv/bin/python build.py car CA` makes `build/car`. Each build needs higher letters than the last one installed.
   Senstream rides on the same part number (0.4.0 is BE), so its letters count too.
2. Put the VBF on a USB stick, and make a folder `Singalong` on the stick for the logs.
3. Install it with Homebrew: Repositories, Install from USB.
4. Connect the iPhone with CarPlay, play a song, and open Singalong. Tap it for the full screen.
5. Check: title and artist right? Does the time follow the phone? Then pause, wind, skip, and try another music app.
6. Leave the stick in for ten seconds. `view-NNNN.log` on it has the times. No titles are in it.

## Test

    python3 tests/run.py                                        the reading and the clock, on this computer
    ../senstream/.venv/bin/python build.py package              the app folder for the unit
    ../senstream/.venv/bin/python tests/emulate.py              the real ARM program with a made-up unit around it

## Plan

- Lyrics from LRCLIB, one or two big lines while driving
- Android Auto. Its data is in another program, `AndroidAuto.exe`, and not worked out
- Apple Music and YouTube Music: should work over CarPlay as they are, to be checked in the car
