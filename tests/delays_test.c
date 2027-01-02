/* src/delays.c and src/settings.c, with files in the folder that is argv[1]. Run by tests/run.py */
#include <stdio.h>
#include "../src/delays.h"
#include "../src/settings.h"
#include "../src/os.h"
void host_folders(const char *project, const char *data);
static int bad;
#define IS(a, b) do { long x = (long)(a), y = (long)(b); if (x != y) { printf("FAIL line %d: %s is %ld, not %ld\n", __LINE__, #a, x, y); bad = 1; } } while (0)
static const char *name(int i) { static char t[20]; fmt(t, sizeof t, "Song %d", i); return t; }
static int saved(const char *file, u32 size) { for (int i = 0; i < 200; i++, os_sleep(10)) { u32 n; u8 *p = os_load(file, &n); os_free(p); if (p && n == size) return 1; } return 0; }
static int kept(int ms) { for (int i = 0; i < 200; i++, os_sleep(10)) { u32 n; int *p = (int *)os_load("delays.bin", &n), ok = p && n == 8 && p[1] == ms; os_free(p); if (ok) return 1; } return 0; }      /* the only one in the file */
int main(int n, char **v)
{
  (void)n;
  host_folders(".", v[1]);
  delays_load(); IS(delay_of("Sång", "Någon"), 0);                                                   /* no file yet */
  delay_keep("Sång", "Någon", 1500); IS(delay_of("Sång", "Någon"), 1500); IS(kept(1500), 1);
  IS(delay_of("Sång", "En annan"), 0); IS(delay_of("Sån", "gNågon"), 0);                             /* the same letters, another song */
  delay_keep("Sång", "Någon", -500); IS(delay_of("Sång", "Någon"), -500); IS(kept(-500), 1);
  delays_load(); IS(delay_of("Sång", "Någon"), -500);
  delay_keep("Sång", "Någon", 0); IS(delay_of("Sång", "Någon"), 0); IS(saved("delays.bin", 0), 1);    /* back to none: forgotten */
  for (int i = 0; i < DELAYS_MOST; i++) delay_keep(name(i), "A", 500 + i);
  delay_keep(name(0), "A", 1000); delay_keep("New", "A", 2000);                                      /* full: 0 is new again, so 1 goes */
  IS(delay_of(name(0), "A"), 1000); IS(delay_of(name(1), "A"), 0); IS(delay_of(name(2), "A"), 502); IS(delay_of("New", "A"), 2000);
  os_sleep(300); IS(saved("delays.bin", 8 * DELAYS_MOST), 1); delays_load(); IS(delay_of("New", "A"), 2000); IS(delay_of(name(2), "A"), 502);
  IS(delay_step(0, 1), 500); IS(delay_step(-500, 1), 0); IS(delay_step(DELAY_MOST, 1), DELAY_MOST); IS(delay_step(-DELAY_MOST, -1), -DELAY_MOST);

  static const struct { const char *file; int delay, size; } OLD[] = { { "hide=1\npark=0\nsize=2\n", 0, 2 }, { "size=0\nlate=-1500\n", -1500, 0 }, { "late=99999999999\n", DELAY_MOST, 1 }, { "late=", 0, 1 }, { "late=x", 0, 1 } };
  for (int i = 0; i < 5; i++) { os_save("settings.txt", OLD[i].file, (u32)strlen(OLD[i].file)); settings_load(); IS(g_settings.delay, OLD[i].delay); IS(g_settings.size, OLD[i].size); }
  settings_delay(-1); IS(g_settings.delay, -500); IS(saved("settings.txt", 31), 1); g_settings.delay = 0; settings_load(); IS(g_settings.delay, -500);
  if (!bad) puts("ok delays");
  return bad;
}
