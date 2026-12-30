/* cc -DCODE_SUM=... : the memory of NEventWatcher.exe is made up here. Run by tests/run.py */
#include <stdio.h>
#include <string.h>
#include "../src/playing.h"
static u8 code[CODE_SIZE], state[STATE_SIZE], texts[TEXTS_SIZE + 0x100];
static int broken, tearing, bad;
static u8 auto_mem[4096];                              /* at 0x500000 */
static u32 manager;
static int auto_rd(u32 at, void *to, u32 n)
{
  if (at == AUTO_CODE) { memset(to, 0, n); return 1; }
  if (at == AUTO_MANAGER) { memcpy(to, &manager, 4); return 1; }
  if (at < 0x500000 || at + n > 0x500000 + sizeof auto_mem) return 0;
  memcpy(to, auto_mem + (at - 0x500000), n);
  return 1;
}
static void put(u32 at, u32 v) { memcpy(auto_mem + at, &v, 4); }
static void say(int which, u32 at, const char *s) { put(0x10 + 8 * (u32)which + 4, 0x500000 + at); utf16_of((u16 *)(auto_mem + at + 12), 300, s); }
static int rd(u32 at, void *to, u32 n)
{
  if (broken) return 0;
  if (at == AT_CODE) memcpy(to, code, n);
  else if (at == AT_STATE) { memcpy(to, state, n); if (tearing) state[0x10]++; }
  else if (at == AT_TEXTS) memcpy(to, texts, n);
  else return 0;
  return 1;
}
static void set(int at, u32 v) { memcpy(state + at, &v, 4); }
static void text(int i, const char *s) { strcpy((char *)texts + i * TEXT_SIZE, s); }
#define IS(a, b) do { long x = (long)(a), y = (long)(b); if (x != y) { printf("FAIL line %d: %s is %ld, not %ld\n", __LINE__, #a, x, y); bad = 1; } } while (0)
int main(void)
{
  static playing p;
  u16 w[20];
  IS(playing_known(rd), WATCH_OK);
  code[5] = 1; IS(playing_known(rd), WATCH_OTHER_BUILD); code[5] = 0;
  broken = 1; IS(playing_known(rd), WATCH_NO_READ); IS(playing_read(&p, rd, 0), -1); broken = 0;

  text(TEXT_TITLE, "Sång"); text(TEXT_ARTIST, "Någon"); set(0x0C, 200000); set(0x10, 5000); set(0x350, 1);
  IS(playing_read(&p, rd, 1000), 15); IS(str_eq(p.text[TEXT_TITLE], "Sång"), 1); IS(str_eq(p.text[TEXT_ARTIST], "Någon"), 1);
  IS(playing_ms(&p, 1000), 5000); IS(playing_ms(&p, 3500), 7500);
  IS(playing_read(&p, rd, 1100), 0);
  set(0x10, 8000); IS(playing_read(&p, rd, 4000), 4); IS(playing_ms(&p, 4000), 8000); IS(p.longest, 3000);
  set(0x350, 2); IS(playing_read(&p, rd, 5000), 2); IS(playing_ms(&p, 5000), 9000); IS(playing_ms(&p, 60000), 9000);      /* paused: stands still */
  set(0x350, 1); IS(playing_read(&p, rd, 60000), 2); IS(playing_ms(&p, 61000), 10000);                                    /* and goes on */
  IS(playing_read(&p, rd, 60100), 0);                                                                                     /* the old number is no news */
  set(0x10, 90000); IS(playing_read(&p, rd, 62000), 4); IS(playing_ms(&p, 62000), 90000);                                 /* wound */
  IS(playing_ms(&p, 62000 + 500000), 200000);                                                                             /* never past the end */
  text(TEXT_TITLE, "Next"); set(0x10, 0); IS(playing_read(&p, rd, 70000), 5); IS(playing_ms(&p, 70500), 500);
  tearing = 1; IS(playing_read(&p, rd, 71000), 0); tearing = 0;
  memset(texts, 'a', sizeof texts); playing_read(&p, rd, 72000); IS(strlen(p.text[0]), TEXT_SIZE - 1);                     /* no end anywhere */

  IS(utf16_of(w, 20, "aå日😀"), 5); IS(w[1], 0xE5); IS(w[2], 0x65E5); IS(w[3], 0xD83D); IS(w[4], 0xDE00);
  IS(utf16_of(w, 20, "\xC3"), 1); IS(w[0], 0xFFFD); IS(utf16_of(w, 20, "\xFFz"), 2); IS(w[1], 'z');
  IS(utf16_of(w, 5, "abcdefgh"), 3);
  static playing a;
  IS(auto_known(auto_rd), WATCH_OK); IS(auto_read(&a, auto_rd, 0), 0);                                                    /* no phone */
  manager = 0x500000; IS(auto_read(&a, auto_rd, 0), 0);                                                                   /* a phone, no song */
  put(4, 2); say(0, 0x100, "Någon"); say(1, 0x200, "日本 😀"); say(2, 0x300, "Skiva");
  IS(auto_read(&a, auto_rd, 1000), 7); IS(str_eq(a.text[TEXT_TITLE], "日本 😀"), 1); IS(str_eq(a.text[TEXT_ARTIST], "Någon"), 1); IS(str_eq(a.text[TEXT_ALBUM], "Skiva"), 1);
  IS(playing_ms(&a, 4000), 3000); put(4, 3); IS(auto_read(&a, auto_rd, 5000), 2); IS(playing_ms(&a, 90000), 4000);
  put(4, 2); IS(auto_read(&a, auto_rd, 90000), 2); IS(playing_ms(&a, 91000), 5000);
  say(1, 0x200, "Next"); IS(auto_read(&a, auto_rd, 95000), 5); IS(playing_ms(&a, 95500), 500);
  memset(auto_mem + 0xFE0, 1, 32); put(0x1C, 0x500000 + 0xFE0 - 12); auto_read(&a, auto_rd, 96000); IS(str_eq(a.text[TEXT_TITLE], "Next"), 1);              /* runs out of what can be read */
  manager = 0x900000; IS(auto_read(&a, auto_rd, 97000), 0);                                                              /* given back */
  if (!bad) puts("ok");
  return bad;
}
