/* lyrics.h - synced lyrics from LRCLIB. Plain C, runs on a Mac too. */
#pragma once
#include "http.h"
typedef struct { char title[300], artist[300], album[300]; u32 length; } track;      /* length in ms, 0: not known */
enum { LYRICS_NONE, LYRICS_ASKING, LYRICS_FOUND, LYRICS_MISSING, LYRICS_INSTRUMENTAL, LYRICS_OFFLINE };
#define LINES_MOST 500
typedef struct { int count; struct { u32 ms, at; } line[LINES_MOST]; char text[32768]; } lyrics;      /* at: where in text it begins */

int lyrics_read(lyrics *l, const char *lrc);           /* "[01:23.45]words [01:25.00]words"; the number of lines */
int lyrics_at(const lyrics *l, int ms);                /* the line that is sung then, -1: before the first. ms may be below 0 */
void lyrics_plain(char *out, int cap, const char *title, int artist);      /* without "(feat. X)", " - Remastered 2011", and of artists the first */
int lyrics_fetch(lyrics *l, http *h, const server *s, const track *t);      /* one of LYRICS_, from FOUND on */
