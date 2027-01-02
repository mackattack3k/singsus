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
/* HMIManager.exe: the object at 0x37F216C, its variables and their texts behind it */
static u8 car_mem[8192];                               /* at 0x37F2000 */
static int car_reads, car_gone, car_next;                  /* car_next: the next song comes at that read */
static void car_say(const char *source, const char *artist, const char *album, const char *title);
static int car_rd(u32 at, void *to, u32 n)
{
  car_reads++;
  if (car_next && !--car_next) car_say("Senstream", "Other", "", "After");
  if (car_gone) return 0;
  if (at == CAR_CODE) { memset(to, 0, n); return 1; }
  if (at < 0x37F2000 || at + n > 0x37F2000 + sizeof car_mem) return 0;
  memcpy(to, car_mem + (at - 0x37F2000), n);
  return 1;
}
static void car_put(u32 at, u32 v) { memcpy(car_mem + at, &v, 4); }
static void car_text(u32 at, const char *s) { memset(car_mem + at, 0, 200); utf16_of((u16 *)(car_mem + at + 12), 90, s); }
static void car_say(const char *source, const char *artist, const char *album, const char *title)
{
  const char *t[4] = { source, artist, album, title };
  for (u32 i = 0; i < 4; i++) car_text(0x1000 + 256 * i, t[i]);
}
static void car_make(void)
{
  car_put(0x100, CAR_CODE);                            /* the same number, but not the object */
  car_put(0x16C, CAR_CODE); car_put(0x174, 0x37F2F00); car_text(0xF00, "DIM_SoundArea"); car_put(0x16C + 0x48, 0x37F2400);
  for (u32 i = 0; i < 4; i++) { car_put(0x400 + 24 * i + 4, 0x37F2418 + 24 * i); car_put(0x400 + 24 * i + 16, 0x37F2600 + 40 * i); car_put(0x600 + 40 * i + 16, 0x37F216C); car_put(0x600 + 40 * i + 24, 0x37F3000 + 256 * i); }
}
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
  static playing c;
  u32 now = 0;
  IS(car_known(car_rd), WATCH_OK);
  for (; now < 2000; now += 100) IS(car_read(&c, car_rd, now), 0);                                                         /* the object is not there yet */
  car_make(); car_say("FM-radio", "", "", "87.5 MHz"); car_reads = 0;
  IS(car_read(&c, car_rd, now), 0); IS(car_reads, 0);                                                                      /* not at once again */
  for (now += 10000; now < 14000; now += 100) car_read(&c, car_rd, now);
  IS(c.text[TEXT_TITLE][0], 0); IS(c.status, 0);                                                                           /* a station is not a song */
  car_say("Senstream", "Någon", "Skiva", "Sång"); IS(car_read(&c, car_rd, 20000), 7);
  IS(str_eq(c.text[TEXT_TITLE], "Sång"), 1); IS(str_eq(c.text[TEXT_ARTIST], "Någon"), 1); IS(str_eq(c.text[TEXT_ALBUM], "Skiva"), 1); IS(playing_ms(&c, 23000), 3000);
  IS(car_read(&c, car_rd, 23000), 0);
  car_say("Senstream", "Någon", "Skiva", "Next"); IS(car_read(&c, car_rd, 30000), 5); IS(playing_ms(&c, 30500), 500);
  car_put(0x600 + 16, 0); car_say("x", "x", "x", "x"); IS(car_read(&c, car_rd, 31000), 0); IS(str_eq(c.text[TEXT_TITLE], "Next"), 1); car_put(0x600 + 16, 0x37F216C);      /* a variable of another object */
  car_say("", "", "", ""); IS(car_read(&c, car_rd, 32000), 7); IS(c.status, 0);                                            /* nothing plays */
  car_put(0x16C, 0); IS(car_read(&c, car_rd, 33000), 0); car_put(0x16C, CAR_CODE); car_say("Senstream", "Någon", "", "Back");
  for (now = 33100; now < 35000; now += 100) car_read(&c, car_rd, now);
  IS(str_eq(c.text[TEXT_TITLE], "Back"), 1);                                                                               /* gone, and found again */
  car_gone = 1; IS(car_read(&c, car_rd, 40000), -1); car_gone = 0;                                                         /* the program has ended */
  for (now = 41000; now < 43000; now += 100) car_read(&c, car_rd, now);
  car_say("CarPlay", "Någon", "", "Same"); car_read(&c, car_rd, 43000); IS(playing_ms(&c, 45000), 2000);
  car_say("USB", "Någon", "", "Same"); car_read(&c, car_rd, 45000); IS(playing_ms(&c, 45500), 500); IS(c.status, 1);          /* the same song from another source begins again */
  now = 46000;
  for (int i = 1; i < 40; i++) {                                                                                           /* another song while it reads: never half of each */
    car_say("Senstream", "Någon", "", "Before"); car_read(&c, car_rd, now += 100); car_next = i; car_read(&c, car_rd, now += 100); car_next = 0;
    IS(str_eq(c.text[TEXT_TITLE], "After"), str_eq(c.text[TEXT_ARTIST], "Other"));
  }
  car_put(0x16C, 0); car_read(&c, car_rd, 50000);                                                                          /* and if it begins at the very end of a page */
  car_put(0xFFC, CAR_CODE); car_put(0x1004, 0x37F2F00); car_put(0xFFC + 0x48, 0x37F2400);
  for (u32 i = 0; i < 4; i++) { car_put(0x600 + 40 * i + 16, 0x37F2FFC); car_put(0x600 + 40 * i + 24, 0x37F3100 + 256 * i); }
  car_text(0x1100, "Senstream"); car_text(0x1200, "Någon"); car_text(0x1300, ""); car_text(0x1400, "Edge");
  for (now = 70000; now < 72000; now += 100) car_read(&c, car_rd, now);
  IS(str_eq(c.text[TEXT_TITLE], "Edge"), 1);
  car_put(0xFFC, 0); for (int i = 0; i < 3; i++) car_read(&c, car_rd, now += 100);
  IS(c.text[TEXT_TITLE][0], 0); IS(c.status, 0);                                                                           /* the object is gone: so is the song */
  if (!bad) puts("ok");
  return bad;
}
