/* log.c - the log. From Android Auto+ (aaayd), trimmed. A line goes into memory and a thread takes it to the disk five times a second, so
 * writing one costs no time where it is written. Every run has a file of its own in data\logs; whenever a USB stick with a folder
 * "Singalong" is in, all of them are brought up to date on it.
 * The same lines go to \HDD3\homebrew\logs\Singalong\view.log, the folder all apps share (applog.h). Any app can read that one and it
 * may be sent away, so nothing private belongs into a line: no title, server, user or token. */
#include "unit.h"
#include "../ihu/thread.h"
#include "../ihu/applog.h"

#define ROOM (512 * 1024u)
#define FILE_MOST (6u * 1024 * 1024)                   /* then only what matters, and nothing after twice that */
#define RUNS 12
const wchar_t *g_data;
static lock lk;
static char *mem;
static volatile u32 put_at, on_disk;
static u32 got_at, lost, written;
static wchar_t dir[300], file[340], pattern[340];
static int stem;                                       /* letters before the number in the names of our files */
static HANDLE out = INVALID_HANDLE_VALUE;
static int started;
static HANDLE wake;

void log_line(int level, const char *f, ...)
{
  char t[1100];
  u32 now = GetTickCount();
  va_list ap;
  if (!started) return;
  int n = fmt(t, sizeof t, "%5d.%03d %s ", now / 1000, now % 1000, level == LOG_ERROR ? "ERROR" : level == LOG_INFO ? "     " : "    .");
  va_start(ap, f);
  n += fmt_v(t + n, (int)sizeof t - n - 2, f, ap);
  va_end(ap);
  t[n] = 0;
  lock_in(&lk);
  if ((level != LOG_DETAIL || written < FILE_MOST) && written < 2 * FILE_MOST) {
    t[n++] = '\r'; t[n++] = '\n';
    if (ROOM - (put_at - got_at) < (u32)n) lost++;
    else for (int i = 0; i < n; i++) mem[(put_at + (u32)i) % ROOM] = t[i];
    if (ROOM - (put_at - got_at) >= (u32)n) put_at += (u32)n;
  }
  lock_out(&lk);
}

void log_flush(void)
{
  if (!started || !wake) return;
  u32 to = put_at, t = GetTickCount();
  SetEvent(wake);
  while ((int)(on_disk - to) < 0 && GetTickCount() - t < 500) Sleep(5);
}

static void to_disk(void)
{
  static char piece[16384];
  for (;;) {
    u32 n, l, upto;
    lock_in(&lk);
    n = put_at - got_at;
    if (n > sizeof piece) n = sizeof piece;
    for (u32 i = 0; i < n; i++) piece[i] = mem[(got_at + i) % ROOM];
    while (n && piece[n - 1] != '\n') n--;              /* whole lines: the shared log may go on in a new file after any piece */
    got_at += n; upto = got_at;
    l = lost; lost = 0;
    lock_out(&lk);
    DWORD put;
    if (l) { char t[80]; int k = fmt(t, sizeof t, "ERROR [log] %u lines lost here: too many at once\r\n", l); WriteFile(out, t, (DWORD)k, &put, 0); applog_write(t, (unsigned)k); }
    if (!n) return;
    applog_write(piece, n);
    if (out != INVALID_HANDLE_VALUE) { WriteFile(out, piece, n, &put, 0); FlushFileBuffers(out); }
    written += n;
    on_disk = upto;
  }
}

/* makes `to` the same as `from`, which only ever grows: what is missing is added */
static int bring(const wchar_t *from, const wchar_t *to)
{
  static BYTE b[32768];
  DWORD n, put, at;
  int ok = 1;
  HANDLE a = CreateFileW(from, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
  if (a == INVALID_HANDLE_VALUE) return 0;
  HANDLE c = CreateFileW(to, GENERIC_WRITE, 0, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
  if (c == INVALID_HANDLE_VALUE) { CloseHandle(a); return 0; }
  at = GetFileSize(c, 0);
  if (at > GetFileSize(a, 0)) { CloseHandle(c); c = CreateFileW(to, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0); at = 0; }
  if (c == INVALID_HANDLE_VALUE) { CloseHandle(a); return 0; }
  if (at < GetFileSize(a, 0)) {
    SetFilePointer(a, (LONG)at, 0, FILE_BEGIN);
    SetFilePointer(c, (LONG)at, 0, FILE_BEGIN);
    while (ok && ReadFile(a, b, sizeof b, &n, 0) && n) ok = WriteFile(c, b, n, &put, 0) && put == n;
    FlushFileBuffers(c);
  }
  CloseHandle(c);
  CloseHandle(a);
  return ok;
}

static void sticks(void)
{
  static int before;
  wchar_t to[340], from[340];
  WIN32_FIND_DATAW s, r;
  int any = 0;
  HANDLE h = FindFirstFileW(L"\\UH*", &s);
  if (h != INVALID_HANDLE_VALUE) {
    do {
      if (!(s.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
      wsprintfW(to, L"\\%s\\%s", s.cFileName, APP_FOLDER);
      if (!ihu_file_exists(to)) continue;              /* only where the user has made the folder */
      HANDLE k = FindFirstFileW(pattern, &r);
      if (k == INVALID_HANDLE_VALUE) continue;
      do {
        wsprintfW(from, L"%s\\%s", dir, r.cFileName);
        wsprintfW(to, L"\\%s\\%s\\%s", s.cFileName, APP_FOLDER, r.cFileName);
        if (bring(from, to)) any = 1;
      } while (FindNextFileW(k, &r));
      FindClose(k);
    } while (FindNextFileW(h, &s));
    FindClose(h);
  }
  if (any && !before) LOG("[stick] the logs are on it");
  before = any;
}

/* a crash: written straight to the file, as there may be no later. The addresses are counted from ihu_main, whose place is in the log. */
static LONG on_crash(void **info)
{
  static int count;
  static char t[900];
  const DWORD *r = info[0], *c = info[1];              /* EXCEPTION_RECORD; CONTEXT: flags, r0 to r12, sp, lr, pc, psr */
  DWORD put;
  if (count++ > 5 || out == INVALID_HANDLE_VALUE) return 0;
  int n = fmt(t, sizeof t, "\r\nERROR [crash] code %x at %x, address %x %x\r\n", r[0], r[3], r[4] ? r[5] : 0, r[4] > 1 ? r[6] : 0);
  for (int i = 1; i <= 17; i++) n += fmt(t + n, (int)sizeof t - n, "%s=%x ", i == 14 ? "sp" : i == 15 ? "lr" : i == 16 ? "pc" : i == 17 ? "psr" : i > 10 ? "r1+" : "r", c[i]);
  n += fmt(t + n, (int)sizeof t - n, "\r\nthis program's ihu_main is at %x; stack:", (u32)ihu_main);
  if (c[14] && !(c[14] & 3)) for (int i = 0; i < 24 && ((c[14] + 4u * (u32)i) & 0xFFF || !i); i++) n += fmt(t + n, (int)sizeof t - n, " %x", ((const DWORD *)c[14])[i]);
  n += fmt(t + n, (int)sizeof t - n, "\r\n");
  WriteFile(out, t, (DWORD)n, &put, 0);
  FlushFileBuffers(out);
  applog_write(t, (unsigned)n);
  return 0;                                            /* EXCEPTION_CONTINUE_SEARCH */
}

static DWORD log_thread(void *unused)
{
  (void)unused;
  touch_stack(6);
  for (u32 looked = GetTickCount() - 3000; ; ) {
    to_disk();
    if (GetTickCount() - looked >= 5000) { looked = GetTickCount(); sticks(); }
    WaitForSingleObject(wake, 200);
  }
  return 0;
}

static int number_of(const wchar_t *name)              /* "service-0012.log" -> 12 */
{
  int n = 0;
  for (int i = stem; i < stem + 4; i++) { if (name[i] < '0' || name[i] > '9') return -1; n = n * 10 + name[i] - '0'; }
  return n;
}

void log_start(const wchar_t *program)
{
  WIN32_FIND_DATAW r;
  int last = 0;
  stem = (int)ihu_wcslen(program) + 1;
  lock_init(&lk);
  mem = ihu_alloc(ROOM);
  wsprintfW(dir, L"%slogs", g_data);
  CreateDirectoryW(dir, 0);
  wsprintfW(pattern, L"%s\\%s-*", dir, program);
  for (int pass = 0; pass < 2; pass++) {
    HANDLE h = FindFirstFileW(pattern, &r);
    if (h == INVALID_HANDLE_VALUE) break;
    do {
      int n = number_of(r.cFileName);
      if (n > last) last = n;
      if (pass && n >= 0 && n <= last - RUNS) { wsprintfW(file, L"%s\\%s", dir, r.cFileName); DeleteFileW(file); }
    } while (FindNextFileW(h, &r));
    FindClose(h);
  }
  last = last % 9999 + 1;
  wsprintfW(file, L"%s\\%s-%04d.log", dir, program, last);
  out = CreateFileW(file, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
  started = mem != 0;
  applog_start(L"\\HDD3", APP_FOLDER, program);
  ihu_log_also = applog_write;
  HANDLE core = LoadLibraryW(L"coredll.dll");
  void *(*fast)(void *, const void *, size_t) = core ? GetProcAddressW(core, L"memcpy") : 0;
  void *(*handler)(DWORD, void *) = core ? GetProcAddressW(core, L"AddVectoredExceptionHandler") : 0;
  if (fast) copy_fast = fast;
  if (handler) handler(1, on_crash);
  WORD t[8] = { 0 };
  GetLocalTime(t);
  LOG("[log] run %d, %04d-%02d-%02d %02d:%02d:%02d by the unit's clock; the numbers in front are seconds since the unit started", last, t[0], t[1], t[3], t[4], t[5], t[6]);
}
void log_run(void) { wake = CreateEventW(0, 0, 0, 0); thread_start("log", log_thread, 0, 0, 251); }

/* ---- small things that need the log ---- */
__attribute__((noinline)) void touch_stack(int pages)
{
  char page[3800];
  page[0] = page[3799] = (char)pages;
  __asm__ volatile("" : : "r"(page) : "memory");       /* or the compiler keeps only the two bytes */
  if (pages > 1) touch_stack(pages - 1);
  __asm__ volatile("" : : "r"(page) : "memory");       /* not a tail call */
}

void *(*copy_fast)(void *, const void *, size_t) = memcpy;

HANDLE thread_start(const char *name, DWORD (*fn)(void *), void *arg, DWORD stack, int priority)
{
  DWORD id = 0;
  HANDLE th = ihu_thread(stack, fn, arg, stack ? 0x10000 /* STACK_SIZE_PARAM_IS_A_RESERVATION */ : 0, &id);
  if (!th) { LOGE("[thread] %s cannot be started, error %u", name, GetLastError()); return 0; }
  static int (*set)(HANDLE, int);
  if (!set) { HANDLE core = LoadLibraryW(L"coredll.dll"); if (core) set = GetProcAddressW(core, L"CeSetThreadPriority"); }
  int ok = priority != 251 && set ? set(th, priority) : 1;
  LOGD("[thread] %s: %x, priority %d%s", name, id, priority, ok ? "" : " refused");
  return th;
}

HANDLE dll_load(const char *name)
{
  wchar_t w[80];
  int i = 0;
  for (; name[i] && i < 79; i++) w[i] = (wchar_t)name[i];
  w[i] = 0;
  HANDLE h = LoadLibraryW(w);
  if (h) LOGD("[dll] %s loaded", name); else LOGE("[dll] %s cannot be loaded, error %u", name, GetLastError());
  return h;
}

void *dll_function(HANDLE dll, const char *name)
{
  wchar_t w[220];
  int i = 0;
  if (!dll) return 0;
  for (; name[i] && i < 219; i++) w[i] = (wchar_t)name[i];
  w[i] = 0;
  void *p = GetProcAddressW(dll, w);
  if (!p) LOGE("[dll] there is no %s", name);
  return p;
}
