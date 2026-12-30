#include "playing.h"

int playing_known(read_fn rd)
{
  u8 c[CODE_SIZE];
  u32 h = 2166136261u;
  if (!rd(AT_CODE, c, sizeof c)) return WATCH_NO_READ;
  for (u32 i = 0; i < sizeof c; i++) h = (h ^ c[i]) * 16777619u;
  return h == CODE_SUM ? WATCH_OK : WATCH_OTHER_BUILD;
}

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
