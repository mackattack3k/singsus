/* watcher.c - looks into NEventWatcher.exe ten times a second (playing.h). Only reads. The log gets lengths and times, never a title:
 * other apps can read it. */
#include "unit.h"
#include "watcher.h"

typedef struct { DWORD size, usage, id, heap, module, threads, parent; LONG priority; DWORD flags; wchar_t name[260]; DWORD base, key; } process;      /* PROCESSENTRY32 of Windows CE */
static HANDLE (*snapshot)(DWORD what, DWORD id);
static int (*snapshot_end)(HANDLE);
static int (*first)(HANDLE, process *), (*next)(HANDLE, process *);
static int (*peek)(DWORD id, const void *at, void *to, DWORD n, DWORD *got);
static DWORD target;
static lock lk;
static playing shown;

static int rd(u32 at, void *to, u32 n) { DWORD got = 0; return peek(target, (const void *)(size_t)at, to, n, &got) && got == n; }

static int same(const wchar_t *a, const char *b)
{
  int i = 0;
  for (; b[i]; i++) if ((a[i] | 32) != (b[i] | 32)) return 0;
  return !a[i];
}

static DWORD find(int tell)
{
  static process p;
  DWORD id = 0;
  HANDLE s = snapshot(2 | 0x40000000, 0);              /* TH32CS_SNAPPROCESS, SNAPNOHEAPS */
  if (s == INVALID_HANDLE_VALUE || !s) { LOGE("[watcher] no list of programs, error %u", GetLastError()); return 0; }
  p.size = sizeof p;
  for (int ok = first(s, &p); ok; ok = next(s, &p)) {
    if (tell) LOG("[watcher] program %x %S", p.id, p.name);
    if (same(p.name, "NEventWatcher.exe")) id = p.id;
    p.size = sizeof p;
  }
  snapshot_end(s);
  return id;
}

static void state(int w)
{
  static const char *const SAY[] = { "looking", "NEventWatcher.exe is not running", "NEventWatcher.exe is another build: nothing is read", "its memory cannot be read", "found, reading" };
  static int before = -1;
  if (w != before) LOG("[watcher] %s", SAY[w]);
  before = w;
  lock_in(&lk); shown.watch = w; lock_out(&lk);
}

static DWORD watch(void *unused)
{
  static playing p;
  int tell = 1;
  (void)unused;
  touch_stack(4);
  HANDLE d = dll_load("toolhelp.dll");
  snapshot = dll_function(d, "CreateToolhelp32Snapshot"); snapshot_end = dll_function(d, "CloseToolhelp32Snapshot");
  first = dll_function(d, "Process32First"); next = dll_function(d, "Process32Next"); peek = dll_function(d, "Toolhelp32ReadProcessMemory");
  if (!snapshot || !snapshot_end || !first || !next || !peek) { state(WATCH_NO_READ); return 0; }
  for (;; Sleep(5000)) {
    target = find(tell); tell = 0;
    if (!target) { state(WATCH_NO_PROCESS); continue; }
    int w = playing_known(rd);
    state(w);
    if (w == WATCH_OTHER_BUILD) return 0;
    if (w != WATCH_OK) continue;
    for (;; Sleep(100)) {
      u32 now = GetTickCount(), before = p.told_at, was = p.elapsed;
      int news = playing_read(&p, rd, now);
      if (news < 0) { state(WATCH_NO_READ); break; }
      if (!news) continue;
      if (news & 1) LOG("[playing] texts, bytes: title %u artist %u album %u genre %u composer %u app %u", (u32)strlen(p.text[TEXT_TITLE]), (u32)strlen(p.text[TEXT_ARTIST]),
                        (u32)strlen(p.text[TEXT_ALBUM]), (u32)strlen(p.text[TEXT_GENRE]), (u32)strlen(p.text[TEXT_COMPOSER]), (u32)strlen(p.app));
      if (news & 2) LOG("[playing] status %u", p.status);
      if (news & 8) LOG("[playing] length %u ms", p.length);
      if (news & 4) LOG("[playing] elapsed %u ms, it was %u, %u ms ago", p.elapsed, was, now - before);
      lock_in(&lk); p.watch = WATCH_OK; shown = p; lock_out(&lk);
    }
  }
}

void watcher_start(void) { lock_init(&lk); thread_start("watcher", watch, 0, 0, 251); }
void watcher_tell(playing *p) { lock_in(&lk); *p = shown; lock_out(&lk); }
