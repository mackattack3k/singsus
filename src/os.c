/* os.c - core/os.h on the unit: memory, threads, files, and the way to the internet.
 *
 * The unit lets no app online by itself. Before a connection: a rule in its firewall for exactly the port needed (firewall.c), and
 * the server's address registered with its network framework (permit.cpp), given back when there has been no connection for a while.
 * What the connection itself needs was found out by aaayd (Android Auto+, Homebrew): a socket that is bound to nothing. */
#include "unit.h"
#include "os.h"

extern wchar_t g_base[260];

u32 os_ticks(void) { return GetTickCount(); }
void os_sleep(u32 ms) { Sleep(ms); }
void *os_alloc(size_t n) { return ihu_alloc(n); }
void os_free(void *p) { ihu_free(p); }
void os_log(const char *f, ...)
{
  char t[600];
  va_list ap;
  va_start(ap, f);
  fmt_v(t, sizeof t, f, ap);
  va_end(ap);
  LOG("%s", t);
}
static lock locks[LOCKS];
void os_start(void) { for (int i = 0; i < LOCKS; i++) lock_init(&locks[i]); }
void os_lock(int l) { lock_in(&locks[l]); }
void os_unlock(int l) { lock_out(&locks[l]); }

typedef struct { void (*fn)(void *); void *arg; } job;
static DWORD run(void *p)
{
  job j = *(job *)p;
  ihu_free(p);
  touch_stack(20);                                     /* BearSSL's arithmetic has large frames */
  j.fn(j.arg);
  return 0;
}
void os_thread(const char *name, void (*fn)(void *), void *arg)
{
  job *j = ihu_alloc(sizeof *j);
  if (!j) return;
  j->fn = fn; j->arg = arg;
  thread_start(name, run, j, 256 * 1024, 251);
}

void os_random(u8 *p, u32 n)
{
  static u32 more;
  if (CeGenRandom(n, p)) return;
  LOGE("[os] the unit has no random numbers to give");
  for (u32 i = 0; i < n; i++) { more = more * 1103515245u + GetTickCount() + 12345; p[i] = (u8)(more >> 16); }
}
void os_date(u32 *days, u32 *secs)
{
  WORD t[8] = { 0 };
  GetSystemTime(t);                                    /* year, month, day of the week, day, hour, minute, second */
  u32 y = t[0], m = t[1], d = t[3];
  if (m <= 2) { y--; m += 12; }
  *days = 365 * y + y / 4 - y / 100 + y / 400 + (153 * (m - 3) + 2) / 5 + d - 1 + 60;      /* as days since the year 0 */
  *secs = t[4] * 3600u + t[5] * 60u + t[6];
}

static void place_of(wchar_t *w, const char *name)
{
  wchar_t n[80];
  int i = 0;
  for (; name[i] && i < 79; i++) n[i] = name[i] == '/' ? L'\\' : (wchar_t)name[i];
  n[i] = 0;
  if (!str_find(name, "content/")) wsprintfW(w, L"%sapp\\%s", g_base, n); else wsprintfW(w, L"%s%s", g_data, n);
}
u8 *os_load(const char *name, u32 *n)
{
  wchar_t w[360];
  DWORD size = 0;
  place_of(w, name);
  u8 *p = ihu_read_file(w, &size);
  *n = p ? size : 0;
  return p;
}
int os_save(const char *name, const void *p, u32 n)    /* first beside it, so that a car that is switched off does not leave half a file */
{
  wchar_t w[360], fresh[370];
  DWORD put = 0;
  place_of(w, name);
  wsprintfW(fresh, L"%s.new", w);
  HANDLE f = CreateFileW(fresh, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
  if (f == INVALID_HANDLE_VALUE) return 0;
  int ok = WriteFile(f, p, n, &put, 0) && put == n;
  FlushFileBuffers(f);
  CloseHandle(f);
  if (!ok) return 0;
  DeleteFileW(w);
  return MoveFileW(fresh, w) != 0;
}

/* ---- the network ---- */
#define NONE 0xFFFFFFFFu
#define FIONBIO 0x8004667Eu
typedef struct { u32 count, s[64]; } set;
typedef struct { WORD family, port; u32 ip; u32 zero[2]; } address;
typedef struct { char *name, **aliases; short type, length; char **list; } host_entry;
static struct {
  int ok;
  int (*startup)(WORD, void *), (*error)(void);
  u32 (*socket)(int, int, int);
  int (*connect)(u32, const void *, int), (*send)(u32, const void *, int, int), (*recv)(u32, void *, int, int), (*close)(u32);
  int (*select)(int, set *, set *, set *, const long *), (*ioctl)(u32, long, u32 *), (*get_option)(u32, int, int, void *, int *);
  host_entry *(*lookup)(const char *);
} n;
static int load(void)
{
  static u8 data[1024];
  static volatile int state;
  int none = 0;
  if (!__atomic_compare_exchange_n(&state, &none, 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) { while (state != 2) Sleep(20); return n.ok; }
  HANDLE w = dll_load("ws2.dll");
  n.startup = dll_function(w, "WSAStartup"); n.error = dll_function(w, "WSAGetLastError"); n.socket = dll_function(w, "socket"); n.connect = dll_function(w, "connect");
  n.send = dll_function(w, "send"); n.recv = dll_function(w, "recv"); n.close = dll_function(w, "closesocket"); n.select = dll_function(w, "select");
  n.ioctl = dll_function(w, "ioctlsocket"); n.get_option = dll_function(w, "getsockopt"); n.lookup = dll_function(w, "gethostbyname");
  if (n.startup && n.error && n.socket && n.connect && n.send && n.recv && n.close && n.select && n.ioctl && n.get_option && n.lookup) {
    int e = n.startup(0x0202, data);
    LOG("[net] the network is ready: %d (0 is good)", e);
    n.ok = !e;
  }
  __atomic_store_n(&state, 2, __ATOMIC_RELEASE);
  return n.ok;
}
static const char *words(int e)
{
  return e == 10013 ? "The car is blocking the connection." : e == 10060 || e == -2 ? "We're unable to connect to the server right now. Please ensure it is running and try again." : e == 10061 ? "The server refused the connection. Please check the port."
       : e == 10050 || e == 10051 || e == 10065 ? "The car has no internet connection." : e == 11001 || e == 11004 ? "The server could not be found. Please check the address and the car's internet connection."
       : e == 11002 ? "The server could not be found. Please check the car's internet connection." : "The connection failed. Please try again.";
}

static int number_address(const char *t, u32 *ip)      /* "1.2.3.4", in the order of the network */
{
  u32 out = 0;
  for (int i = 0; i < 4; i++) {
    u32 v = 0; int d = 0;
    for (; *t >= '0' && *t <= '9' && d < 4; t++, d++) v = v * 10 + (u32)(*t - '0');
    if (!d || d > 3 || v > 255 || *t != (i < 3 ? '.' : 0)) return 0;
    if (i < 3) t++;
    out |= v << 8 * i;
  }
  *ip = out;
  return 1;
}
/* a name is looked up on a thread of its own: without a connection the unit may take minutes over it. Whoever is last frees the memory */
typedef struct { char host[128]; u32 ip[6]; int count, e; volatile int left; } lookup;
static void look(void *p)
{
  lookup *l = p;
  host_entry *h = n.lookup(l->host);
  if (!h || h->length != 4 || !h->list) { l->e = n.error(); if (!l->e) l->e = 11001; }
  else while (l->count < 6 && h->list[l->count]) { memcpy(&l->ip[l->count], h->list[l->count], 4); l->count++; }
  if (__atomic_add_fetch(&l->left, 1, __ATOMIC_ACQ_REL) == 2) ihu_free(l);
}
static int find(const char *host, u32 *ip, const volatile int *stop, int *e)
{
  int count = 0;
  *e = -2;
  if (number_address(host, ip)) return 1;
  lookup *l = ihu_alloc(sizeof *l);
  if (!l) return 0;
  str_copy(l->host, sizeof l->host, host);
  os_thread("name", look, l);
  for (u32 t = GetTickCount(); GetTickCount() - t < 15000 && !(stop && *stop); Sleep(20))
    if (__atomic_load_n(&l->left, __ATOMIC_ACQUIRE)) { count = l->count; *e = l->e; memcpy(ip, l->ip, sizeof l->ip); break; }
  if (__atomic_add_fetch(&l->left, 1, __ATOMIC_ACQ_REL) == 2) ihu_free(l);
  return count;
}

/* ---- leave to go there ---- */
static volatile int users;
static volatile u32 quiet;
static char leave_for[180];
static lock leave_lock;
static void ask_leave(const char *url, int port)
{
  lock_in(&leave_lock);
  firewall_permit(17, 53);                             /* names */
  firewall_permit(6, port);
  if (!str_eq(leave_for, url)) { if (permit_ask(url)) str_copy(leave_for, sizeof leave_for, url); }      /* refused: tried all the same, the firewall's rule may be enough */
  lock_out(&leave_lock);
}
void net_start(void) { lock_init(&leave_lock); }
static void leave_later(void *unused)                  /* the framework serves one at a time: it is not kept while nothing uses it */
{
  (void)unused;
  for (;;) {
    Sleep(1000);
    if (users || !leave_for[0] || GetTickCount() - quiet < 8000) continue;
    lock_in(&leave_lock);
    if (!users && leave_for[0]) { permit_ask(""); leave_for[0] = 0; }
    lock_out(&leave_lock);
  }
}

static int wait_for(u32 s, int write, u32 ms)          /* 1 ready, 0 nothing yet, -1 broken */
{
  set a = { 1, { s } }, bad = { 1, { s } };
  long t[2] = { (long)(ms / 1000), (long)(ms % 1000 * 1000) };
  int r = n.select(0, write ? 0 : &a, write ? &a : 0, &bad, t);
  if (r <= 0) return r;
  return a.count ? 1 : -1;
}
int os_connect(const char *host, int port, const char *url, const volatile int *stop, char *why, int cap)
{
  static volatile int once;
  u32 ip[6];
  int e = 0;
  if (!load()) { str_copy(why, cap, "The car's network is not available."); return -1; }
  if (!__atomic_exchange_n(&once, 1, __ATOMIC_ACQ_REL)) os_thread("leave", leave_later, 0);
  __atomic_add_fetch(&users, 1, __ATOMIC_ACQ_REL);
  ask_leave(url, port);
  int count = find(host, ip, stop, &e);
  for (int i = 0; i < count && !(stop && *stop); i++) {
    address a = { 2, (WORD)((port & 255) << 8 | port >> 8), ip[i], { 0, 0 } };
    u32 s = n.socket(2, 1, 6), on = 1, off = 0;
    if (s == NONE) { e = n.error(); continue; }
    n.ioctl(s, (long)FIONBIO, &on);
    e = n.connect(s, &a, sizeof a) ? n.error() : 0;
    if (e == 10035) {
      int r = 0;
      for (u32 t = GetTickCount(); !r && GetTickCount() - t < 12000 && !(stop && *stop); ) r = wait_for(s, 1, 200);
      e = r > 0 ? 0 : -2;
      if (r < 0) { int size = sizeof e; if (n.get_option(s, 0xFFFF, 0x1007, &e, &size) || !e) e = 10061; }
    }
    if (!e) { n.ioctl(s, (long)FIONBIO, &off); LOG("[net] connected, port %d", port); return (int)s; }
    n.close(s);
    LOG("[net] address %d of %d: error %d", i + 1, count, e);
  }
  if (!count) LOG("[net] the name is not found: error %d", e);
  quiet = GetTickCount();
  __atomic_sub_fetch(&users, 1, __ATOMIC_ACQ_REL);
  str_copy(why, cap, words(e));
  return -1;
}
int os_send(int s, const u8 *p, u32 left)
{
  while (left) { int r = n.send((u32)s, p, (int)(left > 16384 ? 16384 : left), 0); if (r <= 0) return -1; p += r; left -= (u32)r; }
  return 0;
}
int os_recv(int s, u8 *p, u32 most, u32 ms)
{
  int r = wait_for((u32)s, 0, ms);
  if (!r) return -2;
  if (r < 0) return -1;
  r = n.recv((u32)s, p, (int)most, 0);
  return r < 0 ? -1 : r;
}
void os_close(int s) { n.close((u32)s); quiet = GetTickCount(); __atomic_sub_fetch(&users, 1, __ATOMIC_ACQ_REL); }
