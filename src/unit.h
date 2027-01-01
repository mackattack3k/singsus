/* unit.h - what the files that talk to the unit share. Trimmed from Senstream's. */
#pragma once
#include <ihu/ihu.h>
#include "util.h"
#ifdef __cplusplus
extern "C" {
#endif
#define APP_FOLDER L"Singsus"                        /* on a USB stick, and in the log folder all apps share */

/* ---- log.c ---- */
enum { LOG_ERROR, LOG_INFO, LOG_DETAIL };
void log_start(const wchar_t *program);
void log_run(void);                                    /* the thread that writes it, and copies all logs to a USB stick */
void log_flush(void);
void log_line(int level, const char *f, ...);          /* from any thread, never waits for the disk */
#define LOGE(...) log_line(LOG_ERROR, __VA_ARGS__)
#define LOG(...) log_line(LOG_INFO, __VA_ARGS__)
#define LOGD(...) log_line(LOG_DETAIL, __VA_ARGS__)
extern const wchar_t *g_data;                          /* "...\0x000000E9\data\" */

typedef struct { int cs[8]; } lock;                    /* CRITICAL_SECTION */
#define lock_init(l) InitializeCriticalSection(l)
#define lock_in(l) EnterCriticalSection(l)
#define lock_out(l) LeaveCriticalSection(l)
HANDLE thread_start(const char *name, DWORD (*fn)(void *), void *arg, DWORD stack, int priority);     /* 251: normal; smaller is more urgent */
void *dll_function(HANDLE dll, const char *name);      /* with a line in the log if it is not there */
HANDLE dll_load(const char *name);
extern void *(*copy_fast)(void *, const void *, size_t);
void touch_stack(int pages);

/* ---- os.c, firewall.c, permit.cpp: the way to the internet ---- */
void os_start(void);
void net_start(void);
int firewall_permit(int protocol, int port);           /* outgoing, 6 TCP or 17 UDP, to this port; 0: the rule is in force */
int permit_ask(const char *url);                       /* "https://host:port/"; "" gives it back. Never on the window's thread */
void *qvi(const char *name);                           /* a function of QtVictoriaIF.dll */

/* ---- watcher.c, song.c ---- */
void watcher_start(void);
void song_start(void);
void car_start(void);                                  /* car.c */
extern volatile int car_moving;                        /* 1: the car restricts the driver. 0 also before the car has said anything */
void dump_start(void);                                 /* dump.c, after watcher_start */
DWORD watcher_find(const char *program);               /* its process; 0: it does not run */
int watcher_peek(DWORD process, u32 at, void *to, u32 n);
#ifdef __cplusplus
}
#endif
