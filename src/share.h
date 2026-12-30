/* share.h - the song that plays, for other apps on the unit: a named piece of memory, never a file. Singalong shows the lyrics with it
 * and has a copy of this file. Who changes the layout changes the name. */
#pragma once
#define SHARE_NAME L"SENSTREAM_SONG_1"
#define SHARE_BEAT_MS 2000u                            /* a beat older than that: Senstream is gone */
enum { SHARE_NOTHING, SHARE_PLAYING, SHARE_PAUSED };   /* PAUSED: also while it loads */
typedef struct {
  unsigned seq;                                        /* odd while it is being written */
  unsigned beat;                                       /* GetTickCount() of the last look, which is also when `at` was true */
  unsigned state, at, length;                          /* ms */
  char title[100], artist[100], album[100];            /* UTF-8, ended with a 0 */
} share_block;
