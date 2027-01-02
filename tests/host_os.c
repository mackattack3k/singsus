/* host_os.c - core/os.h on a Mac, for tools/preview.py and the tests. Files are under $JELLY_DATA and the project folder. */
#include "../src/os.h"
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

static pthread_mutex_t locks[LOCKS] = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER };
static const char *root, *data;
void host_folders(const char *project, const char *d) { root = strdup(project); data = strdup(d); signal(SIGPIPE, SIG_IGN); }
u32 os_ticks(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (u32)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
void os_sleep(u32 ms) { usleep(ms * 1000); }
void *os_alloc(size_t n) { return calloc(1, n); }
void os_free(void *p) { free(p); }
void os_log(const char *f, ...) { char t[1000]; va_list ap; va_start(ap, f); fmt_v(t, sizeof t, f, ap); va_end(ap); fprintf(stderr, "%s\n", t); }
typedef struct { void (*fn)(void *); void *arg; } job;
static int jobs;                                       /* threads that are not done */
static void *run(void *p) { job j = *(job *)p; free(p); j.fn(j.arg); __atomic_sub_fetch(&jobs, 1, __ATOMIC_SEQ_CST); return 0; }
void host_done(void) { while (__atomic_load_n(&jobs, __ATOMIC_SEQ_CST)) usleep(1000); }
void os_thread(const char *name, void (*fn)(void *), void *arg) { pthread_t t; job *j = malloc(sizeof *j); (void)name; j->fn = fn; j->arg = arg; __atomic_add_fetch(&jobs, 1, __ATOMIC_SEQ_CST); pthread_create(&t, 0, run, j); pthread_detach(t); }
void os_lock(int l) { pthread_mutex_lock(&locks[l]); }
void os_unlock(int l) { pthread_mutex_unlock(&locks[l]); }
void os_random(u8 *p, u32 n) { arc4random_buf(p, n); }
void os_date(u32 *days, u32 *secs) { time_t t = time(0); *days = (u32)(t / 86400 + 719528); *secs = (u32)(t % 86400); }
static void where(char *to, size_t cap, const char *name) { snprintf(to, cap, "%s/%s", strncmp(name, "content/", 8) ? data : root, name); }
u8 *os_load(const char *name, u32 *n)
{
  char p[1000];
  where(p, sizeof p, name);
  FILE *f = fopen(p, "rb");
  *n = 0;
  if (!f) return 0;
  fseek(f, 0, SEEK_END);
  long size = ftell(f);
  rewind(f);
  u8 *b = calloc(1, (size_t)size + 1);
  *n = (u32)fread(b, 1, (size_t)size, f);
  fclose(f);
  return b;
}
int os_save(const char *name, const void *b, u32 n)
{
  char p[1000];
  where(p, sizeof p, name);
  FILE *f = fopen(p, "wb");
  if (!f) return 0;
  int ok = fwrite(b, 1, n, f) == n;
  return !fclose(f) && ok;
}
int os_connect(const char *host, int port, const char *url, const volatile int *stop, char *why, int cap)
{
  struct addrinfo want = { .ai_family = AF_INET, .ai_socktype = SOCK_STREAM }, *a;
  char p[8];
  (void)url; (void)stop;
  snprintf(p, sizeof p, "%d", port);
  if (getaddrinfo(host, p, &want, &a)) { str_copy(why, cap, "The server's name is not known."); return -1; }
  int s = socket(AF_INET, SOCK_STREAM, 0), e = connect(s, a->ai_addr, a->ai_addrlen);
  freeaddrinfo(a);
  if (e) { close(s); str_copy(why, cap, "The server cannot be reached."); return -1; }
  return s;
}
int os_send(int s, const u8 *p, u32 n) { while (n) { ssize_t r = send(s, p, n, 0); if (r <= 0) return -1; p += r; n -= (u32)r; } return 0; }
int os_recv(int s, u8 *p, u32 n, u32 ms)
{
  struct pollfd f = { s, POLLIN, 0 };
  int r = poll(&f, 1, (int)ms);
  if (r == 0) return -2;
  if (r < 0) return errno == EINTR ? -2 : -1;
  ssize_t k = recv(s, p, n, 0);
  return k < 0 ? -1 : (int)k;
}
void os_close(int s) { close(s); }
