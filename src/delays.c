#include "delays.h"
#include "os.h"

#define FILE_NAME "delays.bin"
typedef struct { u32 song; int ms; } entry;
static entry list[DELAYS_MOST];                        /* the newest last. With LOCK_UI */
static int count;

static u32 number_of(const char *title, const char *artist)
{
  u32 h = 2166136261u;
  for (; *title; title++) h = (h ^ (u8)*title) * 16777619u;
  h *= 16777619u;                                      /* a zero in between */
  for (; *artist; artist++) h = (h ^ (u8)*artist) * 16777619u;
  return h;
}
static int place_of(u32 song) { for (int i = 0; i < count; i++) if (list[i].song == song) return i; return -1; }

int delay_step(int ms, int by)
{
  ms += by * DELAY_STEP;
  return ms > DELAY_MOST ? DELAY_MOST : ms < -DELAY_MOST ? -DELAY_MOST : ms;
}

void delays_load(void)
{
  u32 n;
  u8 *p = os_load(FILE_NAME, &n);
  if (!p) return;
  n /= sizeof(entry);
  os_lock(LOCK_UI);
  count = n > DELAYS_MOST ? DELAYS_MOST : (int)n;
  memcpy(list, p, (u32)count * sizeof(entry));
  for (int i = 0; i < count; i++) list[i].ms = delay_step(list[i].ms, 0);
  os_unlock(LOCK_UI);
  os_free(p);
}

int delay_of(const char *title, const char *artist)
{
  os_lock(LOCK_UI);
  int i = place_of(number_of(title, artist)), ms = i < 0 ? 0 : list[i].ms;
  os_unlock(LOCK_UI);
  return ms;
}

static void save(void *unused)
{
  static entry copy[DELAYS_MOST];                      /* with LOCK_JOBS: one at a time, and each writes what is there by then */
  (void)unused;
  os_lock(LOCK_JOBS);
  os_lock(LOCK_UI);
  int n = count;
  memcpy(copy, list, sizeof copy);
  os_unlock(LOCK_UI);
  if (!os_save(FILE_NAME, copy, (u32)n * sizeof(entry))) os_log("[delays] cannot be saved");
  os_unlock(LOCK_JOBS);
}

void delay_keep(const char *title, const char *artist, int ms)
{
  entry e = { number_of(title, artist), ms };
  os_lock(LOCK_UI);
  int i = place_of(e.song);
  if (i < 0 && ms && count == DELAYS_MOST) i = 0;
  if (i >= 0) { count--; for (; i < count; i++) list[i] = list[i + 1]; }
  if (ms) list[count++] = e;
  os_unlock(LOCK_UI);
  os_thread("delays", save, 0);
}
