# Singsus, synced lyrics for the car

The lyrics of the song that plays, line by line as it is sung, on Volvo Sensus head units with software 3.2. It works with CarPlay and any
music app on the phone, for example Spotify or Apple Music. It is an app of its own and changes nothing in the car's system.

> [!CAUTION]
> **Installing unofficial software can permanently damage your car's head unit.** This software is provided as is, with no warranty. You use it entirely at your own risk, and the authors accept no responsibility for any damage.
>
> **It is only for the IHU 3.2**, and tried in one car so far.
>
> Apps have full access to the head unit. Only install apps from people you trust.

> [!IMPORTANT]
> **This project is not affiliated with Volvo, Apple, Google, Spotify or LRCLIB in any way.** No Volvo files or firmware are included or will be provided.

## Screenshots

Made on a Mac with the app's own screen (`tools/preview.py`). The song is Amazing Grace, which is too old for copyright.

| Full screen | On the home screen |
|---|---|
| <img src="docs/screenshots/full.png" width="360" alt="The title at the top, the line to sing now in big letters, and buttons to move the lyrics"> | <img src="docs/screenshots/small.png" width="360" alt="The line to sing now and the next one"> |

| Settings |
|---|
| <img src="docs/screenshots/settings.png" width="360" alt="Hide the title and artist, only while parked, and the size of the lyrics"> |

## What it works with

| Plays in | Lyrics | Tried in a car |
|---|---|---|
| CarPlay, any music app | yes, they follow the song | yes |
| Android Auto, any music app | yes, if you start the song from the beginning. If not, move them with the buttons | not yet |
| Another app in the car, Bluetooth, USB | maybe: if the car shows both the title and the artist in the driver display. Start the song from the beginning here too | not yet |
| Radio | the same, if the station sends the title and the artist | not yet |

## How to install

You need:

- A Sensus head unit with **IHU 3.2**
- [Homebrew](https://github.com/aaayd/SPAppstore) on it. Its page tells how to install it
- Internet in the car, to fetch the lyrics

**Through Homebrew:** in the car, open Homebrew, then **Repositories**, **Discover**, and add Singsus. If it is not listed there, choose
**Add repository** instead and type `mackattack3k/singsus@homebrew`.
Singsus is then on the **Apps** tab: tap **Install**.

**From a USB stick:**

1. Download the `.vbf` of the newest release under [Releases](https://github.com/mackattack3k/singsus/releases).
2. Put it on a USB stick that is formatted as FAT32. Not in a folder.
3. In the car, open Homebrew, then **Repositories**, **Install from USB**, and pick Singsus.
4. Take the stick out. Singsus is among the apps in the car.

**To update**, install the newer version the same way. It goes over the old one. Through Homebrew it comes as an **Update** on the **Apps** tab.

## How to use it

1. Connect the phone and play a song.
2. Open Singsus. The small view shows the line to sing now and the next one.
3. Tap it for the full screen.
4. If the lyrics are ahead of the song, press **-1**. If they are behind, press **+1**. It moves them by a line, until the next song.

**Settings**, in the full screen:

- **Hide the title and artist**, to guess the song from the lyrics. Tap where the title is to see the answer. The next song is hidden again
- **Only while parked**: no lyrics while the car moves. Off from the start. The car only tells when this changes, so if you open Singsus while driving the
  lyrics may show until the next time it does
- **Size of the lyrics**: small, normal or big. With big, only the line to sing now and the next one show

## If no lyrics show

| It says | What it means |
|---|---|
| Play a song in the car | Singsus sees no song. Over CarPlay and Android Auto it sees every song, from others only what has both a title and an artist |
| No synced lyrics for this song | The song is not in [LRCLIB](https://lrclib.net), or only without times. Anyone can add lyrics to it |
| Instrumental | LRCLIB says that nobody sings in it |
| The lyrics cannot be fetched... | The car has no internet, or LRCLIB does not answer. It tries again by itself |

The small grey text in the full screen says if Singsus can read CarPlay, Android Auto and the car's own menus (Car) in your car. If it says "other software", your unit
has another version than the one Singsus knows, and it reads nothing.

### Logs

Make a folder `Singsus` on a USB stick, put it in and open Singsus for ten seconds. The logs of the last runs land on it, also of those
without the stick. No titles are in them.

**Radio, to find where its text is:** make a folder `radio` inside `Singsus` on the stick. Play a station that shows the song, open Singsus,
write down what the car shows, and wait two minutes. `radio1.bin` and `radio2.bin` are then a copy of the radio program's memory. Do not publish them.

## How it works

The phone tells the unit what plays. The unit's own `NEventWatcher.exe` (CarPlay) and `AndroidAuto.exe` keep that in their memory.
Singsus reads it ten times a second (`src/watcher.c`, `src/playing.c`). It only reads, and only after it has checked that the program is
the build those places are known for. On other software it says so and reads nothing.

The lyrics come from [LRCLIB](https://lrclib.net) (`src/lyrics.c`). It is sent the title, artist, album and length of each song, and nothing about you or the car.
If the car has no internet it tries again, at most once a minute.

For everything else there is `HMIManager.exe`, which draws the menus. It keeps the source, artist, album and title that it sends to the driver display,
whatever has the car's sound. It is used when neither phone program plays. This was found with an emulator and a test app, and is not tried in a car.

Android Auto gives the unit the time in the song, but the unit does not keep it, and `HMIManager.exe` has no time at all. So there it is counted from when the title changes.

## Test

    python3 -m venv .venv && .venv/bin/pip install -r requirements.txt      once; also needs cc and ar
    .venv/bin/python tests/run.py                                           the reading, the clock and the lyrics, on this computer
    .venv/bin/python tests/release_test.py                                  the next version, and the page in Homebrew
    .venv/bin/python build.py package                                       the app folder for the unit
    .venv/bin/python tests/screen_test.py                                   taps through the screen; needs PySide6-Essentials, so not on GitHub
    .venv/bin/python tests/emulate.py                                       the real ARM program with a made-up unit around it

`build.py car CC` makes `build/car`, a VBF for a USB stick. Each build needs higher letters than the last one installed. Other apps
have the same part number, so their letters may count too. Releases have those that follow from `Version`: CC for 3, CD for 4.

The emulator has made-up code with the same checksum as the unit's, as the real one is not ours to keep here. With `other` after it, it checks
that the app reads nothing on a unit with other software.

## Changes and releases

Every change is an issue with a pull request linked to it, titled as a conventional commit (`feat: ...`, `fix: ...`) and squashed. GitHub builds and tests each one.
Pull requests leave the version in `app.conf` alone.

After each merge, a pull request `chore: release X.Y.Z` is opened or updated (`tools/release.py`): `feat` raises the minor number, `fix` and
`perf` the patch. Its checks publish the car file as a release candidate, `vX.Y.Z-rc.N`, to try first. When it is merged, the package that
was tested is published under Releases, with a checksum. It is opened as a GitHub App: the variable `RELEASE_APP_CLIENT_ID` and the
secret `RELEASE_APP_KEY`.

The release is then added to `spappstore.json`, the list that Homebrew
reads: on the branch `homebrew`, and on `main`, where Discover looks, by a pull request of its own.

Singsus's page in Homebrew is `pages/0x000000E9`, with the pictures in `docs/screenshots` (`tools/preview.py`).

## Plan

- Radio: find its text, then split it into artist and title
- Bluetooth and USB music
