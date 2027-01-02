#include "lyrics.h"

#define NEAR 3                                         /* seconds that another recording's length may differ */

static int stamp(const char *p, u32 *ms)               /* "[01:23.45]": how long it is; 0: none */
{
  u32 min = 0, sec = 0, part = 0, unit = 100;
  int i = 1, n = 0;
  if (*p != '[') return 0;
  for (; p[i] >= '0' && p[i] <= '9' && n < 3; i++, n++) min = min * 10 + (u32)(p[i] - '0');
  if (!n || p[i++] != ':') return 0;
  for (n = 0; p[i] >= '0' && p[i] <= '9' && n < 2; i++, n++) sec = sec * 10 + (u32)(p[i] - '0');
  if (!n) return 0;
  if (p[i] == '.' || p[i] == ':') for (i++; p[i] >= '0' && p[i] <= '9'; i++, unit /= 10) part += unit * (u32)(p[i] - '0');
  if (p[i] != ']') return 0;
  *ms = (min * 60 + sec) * 1000 + part;
  return i + 1;
}

int lyrics_read(lyrics *l, const char *p)
{
  u32 used = 0;
  int waiting = 0;                                     /* stamps in a row share their words */
  l->count = 0;
  while (*p) {
    u32 ms;
    int n = stamp(p, &ms);
    if (!n) { p++; continue; }                         /* "[ar:...]" and the like */
    p += n;
    if (l->count == LINES_MOST) break;
    l->line[l->count].ms = ms; l->count++; waiting++;
    if (stamp(p, &ms)) continue;
    while (*p == ' ') p++;
    u32 from = used;
    while (*p && *p != '\n' && *p != '\r' && !stamp(p, &ms) && used < sizeof l->text - 1) l->text[used++] = *p++;
    while (used > from && l->text[used - 1] == ' ') used--;
    l->text[used++] = 0;
    for (; waiting; waiting--) l->line[l->count - waiting].at = from;
    if (used >= sizeof l->text - 1) break;
  }
  l->count -= waiting;
  for (int i = 1; i < l->count; i++)                   /* shared words come out of order */
    for (int k = i; k && l->line[k].ms < l->line[k - 1].ms; k--) { u32 a = l->line[k].ms, b = l->line[k].at; l->line[k] = l->line[k - 1]; l->line[k - 1].ms = a; l->line[k - 1].at = b; }
  return l->count;
}

int lyrics_at(const lyrics *l, int ms)
{
  int i = -1;
  while (i + 1 < l->count && (int)l->line[i + 1].ms <= ms) i++;
  return i;
}

void lyrics_plain(char *out, int cap, const char *t, int artist)
{
  static const char *const TITLE[] = { " (", " [", " - ", " feat. ", " ft. " }, *const ARTIST[] = { ", ", " & ", " feat. ", " ft. ", ";", " / " };
  const char *const *cut = artist ? ARTIST : TITLE;
  int n = artist ? sizeof ARTIST / sizeof *ARTIST : sizeof TITLE / sizeof *TITLE, end = cap - 1;
  for (int i = 0; i < n; i++) { int at = str_find(t, cut[i]); if (at > 0 && at < end) end = at; }
  str_copy(out, end + 1, t);
}

static int add(char *q, int n, int cap, const char *name, const char *v)
{
  if (!v[0]) return n;
  n += fmt(q + n, cap - n, "%c%s=", str_find(q, "?") < 0 ? '?' : '&', name);
  for (; *v && n < cap - 4; v++) {
    int c = (u8)*v;
    if ((c >= '0' && c <= '9') || ((c | 32) >= 'a' && (c | 32) <= 'z')) { q[n++] = (char)c; q[n] = 0; } else n += fmt(q + n, cap - n, "%%%02x", (u32)c);
  }
  return n;
}

static int take(lyrics *l, jv one, char *room, u32 n)
{
  if (json_true(json_key(one, "instrumental"))) return LYRICS_INSTRUMENTAL;
  json_str(json_key(one, "syncedLyrics"), room, (int)n);
  return lyrics_read(l, room) ? LYRICS_FOUND : LYRICS_MISSING;
}

int lyrics_fetch(lyrics *l, http *h, const server *s, const track *t)
{
  enum { Q = 3500, ROOM = 65536 };
  char *q = os_alloc(Q), *room = os_alloc(ROOM), *title = os_alloc(300), *artist = os_alloc(300);
  int found = LYRICS_OFFLINE, status = 0, n, seconds = (int)((t->length + 500) / 1000);
  u32 size;
  u8 *a = 0;
  if (!q || !room || !title || !artist) goto end;
  /* the very recording */
  n = fmt(q, Q, "/api/get");
  n = add(q, n, Q, "track_name", t->title); n = add(q, n, Q, "artist_name", t->artist); n = add(q, n, Q, "album_name", t->album);
  if (seconds) fmt(q + n, Q - n, "&duration=%d", seconds);
  a = http_all(h, s, "GET", q, "", 0, 1u << 20, &size, &status);
  if (a) found = take(l, json((char *)a, size), room, ROOM);
  else if (status == 404 || status == 400) found = LYRICS_MISSING;
  os_free(a); a = 0;
  if (found != LYRICS_MISSING) goto end;
  /* else any recording of the song that is as long */
  lyrics_plain(title, 300, t->title, 0); lyrics_plain(artist, 300, t->artist, 1);
  n = fmt(q, Q, "/api/search");
  n = add(q, n, Q, "track_name", title); add(q, n, Q, "artist_name", artist);
  a = http_all(h, s, "GET", q, "", 0, 1u << 20, &size, &status);
  if (!a) { if (status != 404 && status != 400) found = LYRICS_OFFLINE; goto end; }
  jv list = json((char *)a, size), one = { 0, 0 }, best = { 0, 0 };
  int least = NEAR + 1;
  while (json_next(list, &one)) {
    jv words = json_key(one, "syncedLyrics");
    int off = json_int(json_key(one, "duration"), 0) - seconds;
    if (!words.p || *words.p != '"' || words.end - words.p < 12) continue;
    if (off < 0) off = -off;
    if (!seconds) off = 0;
    if (off < least) { least = off; best = one; }
  }
  if (best.p) found = take(l, best, room, ROOM);
end:
  os_free(a); os_free(q); os_free(room); os_free(title); os_free(artist);
  return found;
}
