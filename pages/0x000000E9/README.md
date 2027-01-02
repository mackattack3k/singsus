# Singsus

**Synced lyrics** for the song that plays over CarPlay, from any music app on the phone.

![Full screen](../../docs/screenshots/full.png)
![On the home screen](../../docs/screenshots/small.png)
![Settings](../../docs/screenshots/settings.png)

## Getting started

1. Connect the phone and play a song
2. Open Singsus, and tap it for the full screen
3. Lyrics ahead of the song? Press **-1**. Behind? Press **+1**. It moves them by a line, until the next song

## Settings

- **Hide the title and artist**, to guess the song from the lyrics. Tap where the title is to see the answer
- **Only while parked**: no lyrics while the car moves. Off from the start
- **Size of the lyrics**: small, normal or big

## If no lyrics show

- **No synced lyrics for this song**: it is not in LRCLIB, or only without times. Anyone can add lyrics to it
- **The lyrics cannot be fetched**: the car has no internet, or LRCLIB does not answer. It tries again by itself
- **Play a song in the car**: Singsus sees no song. What is not CarPlay or Android Auto needs both a title and an artist

## Good to know

- The car needs internet to fetch the lyrics, once for each song
- The lyrics come from LRCLIB, a free and open library
- LRCLIB is sent the title, artist, album and length of each song. Nothing about you or the car
- **Android Auto** is in it too, but is not tried in a car yet. The car does not keep the time of the song there, so start it from the beginning
- **Other apps, Bluetooth, USB and radio** may work too, if the car shows the title and the artist. This is not tried in a car yet. Start the song from the beginning here too

> [!NOTE]
> It is for the IHU 3.2, and tried in one car so far. On other software it says so and reads nothing.

> [!WARNING]
> Unofficial software can permanently damage the head unit. You use it at your own risk.

---

By mackattack3k, under the GPL 3.0. Not made or endorsed by Volvo, Apple, Google, Spotify or LRCLIB. The screenshots were made on a computer.
