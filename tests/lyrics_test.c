/* src/lyrics.c against the made-up LRCLIB in tests/run.py. argv: the server, the project folder */
#include <stdio.h>
#include <string.h>
#include "../src/lyrics.h"
void host_folders(const char *project, const char *data);
static int bad;
#define IS(a, b) do { long x = (long)(a), y = (long)(b); if (x != y) { printf("FAIL line %d: %s is %ld, not %ld\n", __LINE__, #a, x, y); bad = 1; } } while (0)
#define TEXT(a, b) do { if (strcmp(a, b)) { printf("FAIL line %d: \"%s\", not \"%s\"\n", __LINE__, a, b); bad = 1; } } while (0)
int main(int n, char **v)
{
  static lyrics l;
  static char big[60000];
  char t[100];
  server s;
  (void)n;
  host_folders(v[2], ".");
  IS(lyrics_read(&l, "[ar:Someone]\n[00:01.50] One\n[00:03.00]\n[01:02.345]Two [live]\r\n"), 3);
  IS(l.line[0].ms, 1500); IS(l.line[2].ms, 62345);
  TEXT(l.text + l.line[0].at, "One"); TEXT(l.text + l.line[1].at, ""); TEXT(l.text + l.line[2].at, "Two [live]");
  IS(lyrics_at(&l, 0), -1); IS(lyrics_at(&l, -3750), -1); IS(lyrics_at(&l, 1500), 0); IS(lyrics_at(&l, 5000), 1); IS(lyrics_at(&l, 9000000), 2);
  IS(lyrics_read(&l, "[00:10.00][00:30.00]Chorus\n[00:20.00]Verse"), 3); TEXT(l.text + l.line[1].at, "Verse"); TEXT(l.text + l.line[2].at, "Chorus");
  IS(lyrics_read(&l, "no stamps [x] [1:] [00:aa]"), 0); IS(lyrics_read(&l, ""), 0); IS(lyrics_read(&l, "[00:01.00]"), 1);
  for (int i = 0, o = 0; i < 900; i++) o += snprintf(big + o, sizeof big - (size_t)o, "[%02d:%02d.00]a line that is a good deal longer than most\n", i / 60, i % 60);
  IS(lyrics_read(&l, big), LINES_MOST);
  lyrics_plain(t, 100, "Song (feat. X) - Remastered 2011", 0); TEXT(t, "Song"); lyrics_plain(t, 100, "A, B & C", 1); TEXT(t, "A"); lyrics_plain(t, 100, "(Intro)", 0); TEXT(t, "(Intro)");

  IS(server_parse(&s, v[1]), 1);
  http *h = http_new(0);
  track a = { "Sång på \"svenska\" & mer", "Någon", "Albumet", 200400 };
  IS(lyrics_fetch(&l, h, &s, &a), LYRICS_FOUND); IS(l.count, 2); TEXT(l.text + l.line[0].at, "Första raden"); TEXT(l.text + l.line[1].at, "Andra \"raden\"");
  track b = { "Known - Remastered 2011", "First, Second", "Other", 180000 };
  IS(lyrics_fetch(&l, h, &s, &b), LYRICS_FOUND); TEXT(l.text + l.line[0].at, "the right length");
  track c = { "Nobody knows it", "X", "", 0 }; IS(lyrics_fetch(&l, h, &s, &c), LYRICS_MISSING);
  track d = { "Instrumental", "X", "", 100000 }; IS(lyrics_fetch(&l, h, &s, &d), LYRICS_INSTRUMENTAL);
  track e = { "Broken", "X", "", 100000 }; IS(lyrics_fetch(&l, h, &s, &e), LYRICS_OFFLINE);
  server_parse(&s, "http://127.0.0.1:1"); IS(lyrics_fetch(&l, h, &s, &a), LYRICS_OFFLINE);
  if (!bad) puts("ok lyrics");
  return bad;
}
