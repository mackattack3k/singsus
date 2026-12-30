/* dump.c - for finding out where the radio keeps its text. Only if a USB stick has a folder \\UH*\\Singalong\\radio: the memory of Radio.exe is
 * copied there, twice, a minute apart. Each piece is its address and 4096 bytes. It only reads, and nothing goes anywhere else. */
#include "unit.h"
#include "watcher.h"

#define FIRST 0x10000u
#define LAST 0x4000000u
#define MOST (24u << 20)
#define PIECE 4096u

static int folder(wchar_t *w)                          /* the sticks are \\UH1, \\UH10 and so on */
{
  for (int i = 0; i < 100; i++) { wsprintfW(w, L"\\UH%d\\Singalong\\radio", i); DWORD a = GetFileAttributesW(w); if (a != 0xFFFFFFFFu && a & 0x10) return 1; }
  return 0;
}
static DWORD dump(void *unused)
{
  static struct { u32 at; u8 b[PIECE]; } piece;
  static wchar_t dir[60], path[100];
  (void)unused;
  while (!folder(dir)) Sleep(3000);
  for (int n = 1; n <= 2; n++) {
    u32 kept = 0;
    DWORD id = watcher_find("Radio.exe"), put;
    wsprintfW(path, L"%s\\radio%d.bin", dir, n);
    HANDLE f = id ? CreateFileW(path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0) : INVALID_HANDLE_VALUE;
    LOG("[dump] Radio.exe is %x, the file is %s", id, f == INVALID_HANDLE_VALUE ? "not there" : "open");
    if (f == INVALID_HANDLE_VALUE) return 0;
    for (u32 at = FIRST; at < LAST && kept < MOST; at += PIECE) {
      if (!(at & 0xFFFFF)) Sleep(10);                  /* the car has other things to do */
      if (!watcher_peek(id, at, piece.b, PIECE)) continue;
      piece.at = at;
      if (!WriteFile(f, &piece, sizeof piece, &put, 0) || put != sizeof piece) { LOG("[dump] the stick is full or gone"); break; }
      kept += PIECE;
    }
    FlushFileBuffers(f); CloseHandle(f);
    LOG("[dump] %d of 2 is written, %u kB", n, kept / 1024);
    if (n == 1) Sleep(60000);
  }
  return 0;
}
void dump_start(void) { thread_start("dump", dump, 0, 0, 252); }
