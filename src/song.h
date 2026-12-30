/* song.h - the song that plays now, whichever source it comes from, and its lyrics */
#pragma once
#include "lyrics.h"
#ifdef __cplusplus
extern "C" {
#endif
enum { FROM_NOTHING, FROM_CARPLAY, FROM_AUTO, FROM_SENSTREAM, FROMS };
typedef struct {
  int from, counted;                                   /* counted: the source tells no time, it is counted since the title came */
  int on;                                              /* on: it is playing, not paused */
  u32 at, length;                                      /* ms, now */
  char title[300], artist[300];
  int lyrics;                                          /* one of LYRICS_ */
  char line[4][400];                                   /* the one before, the one that is sung, and two more */
} song;
void song_shift(int lines);                            /* the lyrics are behind (1) or ahead (-1) by a line. Until the next song */
void song_tell(song *s);                               /* from any thread */
#ifdef __cplusplus
}
#endif
