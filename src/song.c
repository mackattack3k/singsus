/* song.c - picks the source and gets the lyrics.
 *
 *   NEventWatcher.exe, AndroidAuto.exe -> watcher.c -> now_playing() -> [lyrics thread]: LRCLIB -> have
 *
 * The one that plays wins. If both or none do, it stays with the one it had. */
#include "unit.h"
#include "song.h"
#include "watcher.h"
#include "settings.h"
#include "delays.h"

#define EARLY 250u                                     /* ms: a line is shown before it is sung */
static lock lk;
static lyrics have, fresh;                             /* have: with the lock. fresh: the lyrics thread's own */
static track have_for, want;                           /* want: the song that plays, as the lyrics thread knows it */
static int have_state;
static int shift[FROMS], delay[FROMS];                 /* ms, from song_shift and song_delay, of the song that now_playing saw last. Each source has its own, as its time is not that of another */
static volatile int stop;                              /* another song has begun: what is being fetched is not wanted */

/* ---- what plays. With the lock ---- */
static int same(const track *a, const track *b) { return str_eq(a->title, b->title) && str_eq(a->artist, b->artist); }

static void now_playing(song *s, track *t)
{
  static playing p[2];
  static track timed;                                  /* what shift and delay are for */
  static int last;
  u32 now = GetTickCount();
  int there[FROMS] = { 0 }, on[FROMS] = { 0 }, count = 0, one = 0;
  for (int i = 0; i < 2; i++) {
    watcher_tell(i, &p[i]);
    there[FROM_CARPLAY + i] = p[i].watch == WATCH_OK && p[i].text[TEXT_TITLE][0];
    on[FROM_CARPLAY + i] = there[FROM_CARPLAY + i] && p[i].status == 1;
  }
  for (int i = 1; i < FROMS; i++) if (on[i]) { count++; one = i; }
  if (count == 1 || (count && !on[last])) last = one;
  if (!there[last]) { last = FROM_NOTHING; for (int i = 1; i < FROMS && !last; i++) if (there[i]) last = i; }
  s->from = last; s->on = on[last]; s->counted = last == FROM_AUTO; s->at = 0;
  memset(t, 0, sizeof *t);
  if (last) {
    const playing *q = &p[last - FROM_CARPLAY];
    str_copy(t->title, sizeof t->title, q->text[TEXT_TITLE]); str_copy(t->artist, sizeof t->artist, q->text[TEXT_ARTIST]); str_copy(t->album, sizeof t->album, q->text[TEXT_ALBUM]);
    t->length = q->length; s->at = playing_ms(q, now);
  }
  s->length = t->length;
  if (!same(t, &timed)) {
    timed = *t;
    memset(shift, 0, sizeof shift); memset(delay, 0, sizeof delay);
    delay[FROM_CARPLAY] = t->title[0] ? delay_of(t->title, t->artist) : 0;      /* the others count the time, so what was right once is not right again */
  }
  s->delay = delay[last];
}

static int sung(const song *s) { return (int)s->at + (int)EARLY + shift[s->from] - delay[s->from] - g_settings.delay; }      /* below 0: a delay, and the song has just begun */

void song_shift(int lines)
{
  static song s;
  static track t;
  lock_in(&lk);
  now_playing(&s, &t);
  if (have_state == LYRICS_FOUND && same(&t, &have_for)) {
    int i = lyrics_at(&have, sung(&s)) + lines;
    if (i >= 0 && i < have.count) shift[s.from] += (int)have.line[i].ms - sung(&s);
  }
  lock_out(&lk);
}

void song_delay(int by)
{
  static song s;
  static track t;
  lock_in(&lk);
  now_playing(&s, &t);
  if (t.title[0]) { int *d = &delay[s.from]; *d = delay_step(*d, by); if (!s.counted) delay_keep(t.title, t.artist, *d); }
  lock_out(&lk);
}

void song_tell(song *s)
{
  static track t;
  lock_in(&lk);
  now_playing(s, &t);
  str_copy(s->title, sizeof s->title, t.title); str_copy(s->artist, sizeof s->artist, t.artist);
  s->lyrics = !t.title[0] ? LYRICS_NONE : same(&t, &have_for) ? have_state : LYRICS_ASKING;
  int i = s->lyrics == LYRICS_FOUND ? lyrics_at(&have, sung(s)) : 0;
  for (int k = 0; k < 4; k++) {
    int n = i - 1 + k;
    str_copy(s->line[k], sizeof s->line[k], s->lyrics == LYRICS_FOUND && n >= 0 && n < have.count ? have.text + have.line[n].at : "");
  }
  lock_out(&lk);
}

/* ---- the lyrics ---- */
static track seen;
static void watch_song(void *unused)                   /* gives up a request as soon as another song begins */
{
  static song s;
  (void)unused;
  for (;; Sleep(200)) {
    lock_in(&lk);
    now_playing(&s, &seen);
    if (!same(&seen, &want)) stop = 1;
    lock_out(&lk);
  }
}
static void fetcher(void *unused)
{
  static const char *const SAY[] = { "", "", "found", "none for this song", "instrumental", "LRCLIB cannot be reached" };
  static song s;
  static track t;
  server at;
  u32 since = GetTickCount(), again = 0, wait = 0;
  int state = LYRICS_NONE;
  (void)unused;
  server_parse(&at, LYRICS_SERVER);
  http *h = http_new(&stop);
  if (!h) return;
  for (;; Sleep(200)) {
    u32 now = GetTickCount();
    lock_in(&lk);
    now_playing(&s, &t);
    int new_one = !same(&t, &want);
    if (new_one) { want = t; stop = 0; }
    want.length = t.length; str_copy(want.album, sizeof want.album, t.album);
    lock_out(&lk);
    if (new_one) { since = now; again = now; wait = 0; state = t.title[0] ? LYRICS_ASKING : LYRICS_NONE; if (s.from) LOG("[song] another one, from %s", s.from == FROM_CARPLAY ? "CarPlay" : "Android Auto"); }
    if (state != LYRICS_ASKING && state != LYRICS_OFFLINE) continue;
    /* the title, the artist and the length may come one after the other */
    if (now - since < 1000 || (!t.length && now - since < 4000) || now - again < wait || !s.on) continue;
    int got = lyrics_fetch(&fresh, h, &at, &t);
    if (stop) continue;
    state = got; again = GetTickCount(); wait = wait ? (wait < 60000 ? wait * 2 : wait) : 5000;
    LOG("[song] lyrics: %s, %d lines", SAY[got], got == LYRICS_FOUND ? fresh.count : 0);
    lock_in(&lk);
    if (got == LYRICS_FOUND) have = fresh;
    have_for = t; have_state = got;
    lock_out(&lk);
  }
}

void song_start(void)
{
  lock_init(&lk);
  os_thread("song", watch_song, 0);
  os_thread("lyrics", fetcher, 0);
}

void *qvi(const char *name)
{
  static HANDLE dll;
  static int tried;
  if (!tried) { tried = 1; dll = dll_load("QtVictoriaIF.dll"); }
  return dll_function(dll, name);
}
