/* settings.c - what the user has chosen. Saved on a thread of its own, as the window must not wait for the disk. */
#include "settings.h"
#include "os.h"

#define FILE_NAME "settings.txt"
settings g_settings = { 0, 0, SIZE_NORMAL };

static int number(const char *t, const char *name, int most, int otherwise)
{
  int at = str_find(t, name);
  if (at < 0) return otherwise;
  int v = t[at + 5] - '0';                         /* each name has five letters */
  return v >= 0 && v <= most ? v : otherwise;
}
void settings_load(void)
{
  char t[100];
  u32 n;
  u8 *p = os_load(FILE_NAME, &n);
  if (!p) return;
  if (n > sizeof t - 1) n = sizeof t - 1;
  for (u32 i = 0; i < n; i++) t[i] = (char)p[i];
  t[n] = 0;
  os_free(p);
  g_settings.hide = number(t, "hide=", 1, 0);
  g_settings.parked = number(t, "park=", 1, 0);
  g_settings.size = number(t, "size=", SIZES - 1, SIZE_NORMAL);
}
static void save(void *unused)
{
  char t[100];
  (void)unused;
  os_lock(LOCK_JOBS);                                  /* one at a time, and each writes what is chosen by then */
  int n = fmt(t, sizeof t, "hide=%d\npark=%d\nsize=%d\n", g_settings.hide, g_settings.parked, g_settings.size);
  if (!os_save(FILE_NAME, t, (u32)n)) os_log("[settings] cannot be saved");
  os_unlock(LOCK_JOBS);
}
void settings_hide(void) { g_settings.hide = !g_settings.hide; os_thread("settings", save, 0); }
void settings_parked(void) { g_settings.parked = !g_settings.parked; os_thread("settings", save, 0); }
void settings_size(int by)
{
  int s = g_settings.size + by;
  if (s < 0 || s >= SIZES) return;
  g_settings.size = s;
  os_thread("settings", save, 0);
}
