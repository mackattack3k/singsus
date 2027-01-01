# Singsus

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
Singsus reads it ten times a second (`src/watcher.c`, `src/playing.c`). It only reads, and only after it has checked that the program is
the build those places are known for. On other software it says so and reads nothing.

The lyrics come from [LRCLIB](https://lrclib.net) (`src/lyrics.c`). It is sent the title, artist, album and length of each song, and nothing about you or the car.
If the car has no internet it tries again, at most once a minute.

In full screen, -1 and +1 move the lyrics by a line, until the next song.

## How to install

You need a Sensus **IHU 3.2** with [Homebrew](https://github.com/aaayd/SPAppstore).

1. Put the `.vbf` of the newest release under [Releases](https://github.com/mackattack3k/singsus/releases) on a USB stick.
2. In the car, open Homebrew, then **Repositories**, **Install from USB**, and pick Singsus.
3. Play a song and open Singsus. Tap it for the full screen.

Once this repository is public, Homebrew can also fetch it: **Repositories**, **Add repository**, `mackattack3k/singsus@homebrew`.

## Logs

Make a folder `Singsus` on a USB stick, put it in and open Singsus for ten seconds. The logs of the last runs land on it, also of those
without the stick. No titles are in them.

**Radio, to find where its text is:** make a folder `radio` inside `Singsus` on the stick. Play a station that shows the song, open Singsus,
write down what the car shows, and wait two minutes. `radio1.bin` and `radio2.bin` are then a copy of the radio program's memory. Do not publish them.

## Test

    python3 -m venv .venv && .venv/bin/pip install -r requirements.txt      once; also needs cc and ar
    .venv/bin/python tests/run.py                                           the reading, the clock and the lyrics, on this computer
    .venv/bin/python tests/release_test.py                                  the next version, and the page in Homebrew
    .venv/bin/python build.py package                                       the app folder for the unit
    .venv/bin/python tests/emulate.py                                       the real ARM program with a made-up unit around it

`build.py car CC` makes `build/car`, a VBF for a USB stick. Each build needs higher letters than the last one installed. Senstream rides on
the same part number, so its letters may count too. Releases have those that follow from `Version`: CC for 3, CD for 4.

GitHub does not have the unit's own code, so the emulator there only checks that the app refuses to read another build. To check the
reading too, set `WATCHER_CODE` and `AUTO_CODE` to files with the 64 bytes that `src/playing.h` names.

## Changes and releases

Every change is an issue with a pull request linked to it, titled as a conventional commit (`feat: ...`, `fix: ...`) and squashed. GitHub builds and tests each one.
Pull requests leave the version in `app.conf` alone.

After each merge, a pull request `chore: release X.Y.Z` is opened or updated (`tools/release.py`): `feat` raises the minor number, `fix` and
`perf` the patch. Its checks publish the car file as a release candidate, `vX.Y.Z-rc.N`, to try first. When it is merged, the package that
was tested is published under Releases, with a checksum. It is opened as a GitHub App: the variable `RELEASE_APP_CLIENT_ID` and the
secret `RELEASE_APP_KEY`.

While the repository is private it stops there. When it is public, the release is also added to `spappstore.json`, the list that Homebrew
reads: on the branch `homebrew`, and on `main`, where Discover looks, by a pull request of its own.

Singsus's page in Homebrew is `pages/0x000000E9`, with the pictures in `docs/screenshots` (`tools/preview.py`).

## Plan

- Radio: find its text, then split it into artist and title
- Bluetooth and USB music
