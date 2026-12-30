/* song.h - the song that plays now, whichever source it comes from, and its lyrics */
#pragma once
#include "lyrics.h"
#ifdef __cplusplus
extern "C" {
#endif
enum { FROM_NOTHING, FROM_CARPLAY, FROM_SENSTREAM };
typedef struct {
  int from, on;                                        /* on: it is playing, not paused */
  u32 at, length;                                      /* ms, now */
  char title[300], artist[300];
  int lyrics;                                          /* one of LYRICS_ */
  char line[4][400];                                   /* the one before, the one that is sung, and two more */
} song;
void song_tell(song *s);                               /* from any thread */
#ifdef __cplusplus
}
#endif
