/* watcher.c - looks into NEventWatcher.exe, AndroidAuto.exe and HMIManager.exe ten times a second (playing.h), one after the other. Only reads. The log gets lengths and times, never a title:
 * other apps can read it. */
#include "unit.h"
#include "watcher.h"

typedef struct { DWORD size, usage, id, heap, module, threads, parent; LONG priority; DWORD flags; wchar_t name[260]; DWORD base, key; } process;      /* PROCESSENTRY32 of Windows CE */
static HANDLE (*snapshot)(DWORD what, DWORD id);
static int (*snapshot_end)(HANDLE);
static int (*first)(HANDLE, process *), (*next)(HANDLE, process *);
static int (*peek)(DWORD id, const void *at, void *to, DWORD n, DWORD *got);
static DWORD target;                                   /* the program that is read now */
static lock lk;
static volatile int ready;                             /* toolhelp.dll is there */
typedef struct { const char *program, *name; int (*known)(read_fn); int (*read)(playing *, read_fn, u32); DWORD id; int before; u32 looked; playing own, shown; } source;
#define SOURCES 3
static source all[SOURCES] = { { "NEventWatcher.exe", "CarPlay", playing_known, playing_read, 0, -1, 0, { 0 }, { 0 } }, { "AndroidAuto.exe", "Android Auto", auto_known, auto_read, 0, -1, 0, { 0 }, { 0 } },
                                      { "HMIManager.exe", "the car", car_known, car_read, 0, -1, 0, { 0 }, { 0 } } };

static int rd(u32 at, void *to, u32 n) { DWORD got = 0; return peek(target, (const void *)(size_t)at, to, n, &got) && got == n; }

static int same(const wchar_t *a, const char *b)
{
  int i = 0;
  for (; b[i]; i++) if ((a[i] | 32) != (b[i] | 32)) return 0;
  return !a[i];
}

static lock list_lock;
static DWORD find(const char *name)                    /* with list_lock */
{
  static process p;
  DWORD id = 0;
  HANDLE s = snapshot(2 | 0x40000000, 0);              /* TH32CS_SNAPPROCESS, SNAPNOHEAPS */
  if (s == INVALID_HANDLE_VALUE || !s) { LOGE("[watcher] no list of programs, error %u", GetLastError()); return 0; }
  p.size = sizeof p;
  for (int ok = first(s, &p); ok; ok = next(s, &p)) { if (same(p.name, name)) id = p.id; p.size = sizeof p; }
  snapshot_end(s);
  return id;
}

DWORD watcher_find(const char *program)
{
  while (!__atomic_load_n(&ready, __ATOMIC_ACQUIRE)) Sleep(100);
  lock_in(&list_lock);
  DWORD id = find(program);
  lock_out(&list_lock);
  return id;
}
int watcher_peek(DWORD id, u32 at, void *to, u32 n) { DWORD got = 0; return peek(id, (const void *)(size_t)at, to, n, &got) && got == n; }

static void state(source *s, int w)
{
  static const char *const SAY[] = { "looking", "its program is not running", "its program is another build: nothing is read", "its memory cannot be read", "found, reading" };
  if (w != s->before) LOG("[watcher] %s: %s", s->name, SAY[w]);
  s->before = w;
  lock_in(&lk); s->shown.watch = w; lock_out(&lk);
}

static void look(source *s)
{
  u32 now = GetTickCount();
  if (s->before != WATCH_OK) {
    if (s->before == WATCH_OTHER_BUILD || (s->before >= 0 && now - s->looked < 5000)) return;
    s->looked = now;
    target = s->id = watcher_find(s->program);
    state(s, target ? s->known(rd) : WATCH_NO_PROCESS);
    if (s->before != WATCH_OK) return;
  }
  playing *p = &s->own;
  u32 before = p->told_at, was = p->elapsed;
  target = s->id;
  int news = s->read(p, rd, now);
  if (news < 0) { state(s, WATCH_NO_READ); s->looked = now; return; }
  if (!news) return;
  if (news & 1) LOG("[%s] texts, bytes: title %u artist %u album %u genre %u composer %u app %u", s->name, (u32)strlen(p->text[TEXT_TITLE]), (u32)strlen(p->text[TEXT_ARTIST]),
                    (u32)strlen(p->text[TEXT_ALBUM]), (u32)strlen(p->text[TEXT_GENRE]), (u32)strlen(p->text[TEXT_COMPOSER]), (u32)strlen(p->app));
  if (news & 2) LOG("[%s] status %u", s->name, p->status);
  if (news & 8) LOG("[%s] length %u ms", s->name, p->length);
  if (news & 4) LOG("[%s] elapsed %u ms, it was %u, %u ms ago", s->name, p->elapsed, was, now - before);
  lock_in(&lk); p->watch = WATCH_OK; s->shown = *p; lock_out(&lk);
}

static DWORD watch(void *unused)
{
  (void)unused;
  touch_stack(4);
  HANDLE d = dll_load("toolhelp.dll");
  snapshot = dll_function(d, "CreateToolhelp32Snapshot"); snapshot_end = dll_function(d, "CloseToolhelp32Snapshot");
  first = dll_function(d, "Process32First"); next = dll_function(d, "Process32Next"); peek = dll_function(d, "Toolhelp32ReadProcessMemory");
  if (!snapshot || !snapshot_end || !first || !next || !peek) { for (int i = 0; i < SOURCES; i++) state(&all[i], WATCH_NO_READ); return 0; }
  __atomic_store_n(&ready, 1, __ATOMIC_RELEASE);
  for (;; Sleep(100)) for (int i = 0; i < SOURCES; i++) look(&all[i]);
}

void watcher_start(void) { lock_init(&lk); lock_init(&list_lock); thread_start("watcher", watch, 0, 0, 251); }
void watcher_tell(int which, playing *p) { lock_in(&lk); *p = all[which].shown; lock_out(&lk); }
