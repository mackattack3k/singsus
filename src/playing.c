#include "playing.h"

static int known(read_fn rd, u32 at, u32 sum)
{
  u8 c[CODE_SIZE];
  u32 h = 2166136261u;
  if (!rd(at, c, sizeof c)) return WATCH_NO_READ;
  for (u32 i = 0; i < sizeof c; i++) h = (h ^ c[i]) * 16777619u;
  return h == sum ? WATCH_OK : WATCH_OTHER_BUILD;
}
int playing_known(read_fn rd) { return known(rd, AT_CODE, CODE_SUM); }
int auto_known(read_fn rd) { return known(rd, AUTO_CODE, AUTO_SUM); }

static u32 word(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }

int playing_read(playing *p, read_fn rd, u32 now)
{
  static u8 state[2][STATE_SIZE];
  static char texts[2][TEXTS_SIZE];
  int news = 0;
  /* the unit may be writing at this moment: it counts only if it is the same twice */
  for (int i = 0; i < 2; i++) if (!rd(AT_STATE, state[i], STATE_SIZE) || !rd(AT_TEXTS, texts[i], TEXTS_SIZE)) return -1;
  if (memcmp(state[0], state[1], STATE_SIZE) || memcmp(texts[0], texts[1], TEXTS_SIZE)) return 0;

  for (int i = 0; i < 5; i++) {
    char *t = texts[0] + (u32)i * TEXT_SIZE;
    t[TEXT_SIZE - 1] = 0;
    if (!str_eq(t, p->text[i])) { str_copy(p->text[i], TEXT_SIZE, t); news |= 1; }
  }
  char *app = (char *)state[0] + 0x40;
  app[TEXT_SIZE - 1] = 0;
  if (!str_eq(app, p->app)) { str_copy(p->app, TEXT_SIZE, app); news |= 1; }

  static u32 last;                                     /* elapsed as the unit has it: p->elapsed may have been moved on below */
  u32 length = word(state[0] + 0x0C), elapsed = word(state[0] + 0x10), status = word(state[0] + 0x350);
  if (length != p->length) { p->length = length; news |= 8; }
  if (status != p->status) {
    if (elapsed == last) { p->elapsed = playing_ms(p, now); p->told_at = now; }      /* goes on from where it was */
    p->status = status; news |= 2;
  }
  if (elapsed != last || !p->updates) {
    if (p->updates && p->status == 1 && now - p->told_at > p->longest) p->longest = now - p->told_at;
    last = p->elapsed = elapsed; p->told_at = now; p->updates++; news |= 4;
  }
  return news;
}

/* one of the unit's strings. It may be given back while we read, so what cannot be read is "nothing new" and not an error */
static int letters(read_fn rd, u32 at, char *to)
{
  u16 w[LETTERS_MOST + 1];
  u32 got = 0, o = 0;
  to[0] = 0;
  if (!at) return 1;
  while (got < LETTERS_MOST) {                         /* a few at a time: what is behind a short text may not be readable */
    if (!rd(at + 12 + got * 2, w + got, 16)) return 0;
    for (int i = 0; i < 8; i++) if (!w[got + (u32)i]) { got += (u32)i; goto whole; }
    got += 8;
  }
whole:
  for (u32 i = 0; i < got; i++) {
    u32 c = w[i];
    if (c >> 10 == 0x36 && i + 1 < got && w[i + 1] >> 10 == 0x37) c = 0x10000 + ((c & 1023) << 10) + (w[++i] & 1023);
    if (c < 0x80) to[o++] = (char)c;
    else if (c < 0x800) { to[o++] = (char)(0xC0 | c >> 6); to[o++] = (char)(0x80 | (c & 63)); }
    else if (c < 0x10000) { to[o++] = (char)(0xE0 | c >> 12); to[o++] = (char)(0x80 | (c >> 6 & 63)); to[o++] = (char)(0x80 | (c & 63)); }
    else { to[o++] = (char)(0xF0 | c >> 18); to[o++] = (char)(0x80 | (c >> 12 & 63)); to[o++] = (char)(0x80 | (c >> 6 & 63)); to[o++] = (char)(0x80 | (c & 63)); }
  }
  to[o] = 0;
  return 1;
}

int auto_read(playing *p, read_fn rd, u32 now)
{
  static const u8 WHICH[3] = { TEXT_ARTIST, TEXT_TITLE, TEXT_ALBUM };      /* their order there */
  static char t[3][TEXT_SIZE], again[TEXT_SIZE];
  u32 at, m[10];
  int news = 0;
  if (!rd(AUTO_MANAGER, &at, 4)) return -1;
  if (!at) return 0;                                   /* no phone yet */
  if (!rd(at, m, sizeof m)) return 0;
  for (int i = 0; i < 3; i++) if (!letters(rd, m[4 + 2 * i + 1], t[i]) || !letters(rd, m[4 + 2 * i + 1], again) || !str_eq(t[i], again)) return 0;
  u32 status = m[1] == 2 ? 1 : m[1] == 3 ? 2 : 0;      /* there 1 is stopped, 2 playing, 3 paused */
  int other = !str_eq(t[1], p->text[TEXT_TITLE]) || !str_eq(t[0], p->text[TEXT_ARTIST]);
  if (other) { p->elapsed = 0; p->told_at = now; p->updates++; news |= 4; }
  for (int i = 0; i < 3; i++) if (!str_eq(t[i], p->text[WHICH[i]])) { str_copy(p->text[WHICH[i]], TEXT_SIZE, t[i]); news |= 1; }
  if (status != p->status) { if (!other) { p->elapsed = playing_ms(p, now); p->told_at = now; } p->status = status; news |= 2; }
  return news;
}

u32 playing_ms(const playing *p, u32 now)
{
  u32 ms = p->elapsed + (p->status == 1 ? now - p->told_at : 0);
  return p->length && ms > p->length ? p->length : ms;
}

int utf16_of(u16 *out, int cap, const char *s)
{
  int o = 0;
  while (*s && o < cap - 2) {
    u32 c = (u8)*s++, more = c < 0x80 ? 0 : c >= 0xF0 && c < 0xF5 ? 3 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xC2 && c < 0xE0 ? 1 : 9;
    if (more == 9) { out[o++] = 0xFFFD; continue; }
    if (more) c &= 0x3Fu >> more;
    for (; more; more--) { if (((u8)*s & 0xC0) != 0x80) { c = 0xFFFD; break; } c = c << 6 | ((u8)*s++ & 0x3F); }
    if (c >= 0x10000) { c -= 0x10000; out[o++] = (u16)(0xD800 + (c >> 10)); out[o++] = (u16)(0xDC00 + (c & 0x3FF)); }
    else out[o++] = (u16)c;
  }
  out[o] = 0;
  return o;
}
