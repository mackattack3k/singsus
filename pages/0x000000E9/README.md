# Singsus

**Synced lyrics** for the song that plays over CarPlay, from any music app on the phone.

![Full screen](../../docs/screenshots/full.png)
![On the home screen](../../docs/screenshots/small.png)
![Settings](../../docs/screenshots/settings.png)

## Getting started

1. Connect the phone and play a song
2. Open Singsus, and tap it for the full screen
3. At the wrong line? The **arrows** move the lyrics a line, until the next song
4. Lyrics a bit ahead of the song? Press **+** under Delay. Behind? Press **-**. With CarPlay it is remembered for that song

## Settings

- **Hide the title and artist**, to guess the song from the lyrics. Tap where the title is to see the answer
- **Only while parked**: no lyrics while the car moves. Off from the start
- **Size of the lyrics**: small, normal or big
- **Delay for all songs**: if the lyrics are always a bit ahead or behind

## If no lyrics show

- **No synced lyrics for this song**: it is not in LRCLIB, or only without times. Anyone can add lyrics to it
- **The lyrics cannot be fetched**: the car has no internet, or LRCLIB does not answer. It tries again by itself
- **Play a song over CarPlay**: Singsus sees no song. It can not see radio, Bluetooth or USB music

## Good to know

- The car needs internet to fetch the lyrics, once for each song
- The lyrics come from LRCLIB, a free and open library
- LRCLIB is sent the title, artist, album and length of each song. Nothing about you or the car
- **Android Auto** is in it too, but is not tried in a car yet. The car does not keep the time of the song there, so start it from the beginning

> [!NOTE]
> It is for the IHU 3.2, and tried in one car so far. On other software it says so and reads nothing.

> [!WARNING]
> Unofficial software can permanently damage the head unit. You use it at your own risk.

---

By mackattack3k, under the GPL 3.0. Not made or endorsed by Volvo, Apple, Google, Spotify or LRCLIB. The screenshots were made on a computer.
