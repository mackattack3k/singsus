/* playing.h - what plays, as the unit's own programs keep it. Plain C, runs on a Mac too. */
#pragma once
#include "util.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Places in NEventWatcher.exe of an IHU 3.2. It is loaded at 0x10000 and never moves. The unit writes there what the iPhone sends (iAP2
 * NowPlayingUpdate), whichever app on the phone plays. They hold for that one build only: CODE is a piece of the function that does the
 * writing, and nothing is read before its checksum is right. */
#define AT_CODE 0x2BD87Cu
#define CODE_SIZE 64u
#ifndef CODE_SUM
#define CODE_SUM 0xF0389C4Au
#endif
#define AT_STATE 0x7A95C0u
#define STATE_SIZE 0x370u
#define AT_TEXTS 0x7A9960u
#define TEXT_SIZE 0x2FEu                               /* room for each of the five texts, UTF-8 */
#define TEXTS_SIZE (5 * TEXT_SIZE)

enum { TEXT_GENRE, TEXT_TITLE, TEXT_ALBUM, TEXT_ARTIST, TEXT_COMPOSER };      /* their order there. Read out of the code, not seen in a car yet */
enum { WATCH_LOOKING, WATCH_NO_PROCESS, WATCH_OTHER_BUILD, WATCH_NO_READ, WATCH_OK };

typedef struct {
  int watch;                                           /* one of WATCH_ */
  char text[5][TEXT_SIZE];
  char app[TEXT_SIZE];                                 /* the app on the phone, if it is told */
  u32 status;                                          /* 0 stopped, 1 playing, 2 paused, 3 and 4 winding */
  u32 length, elapsed;                                 /* ms, as told */
  u32 told_at, updates, longest;                       /* when elapsed last changed (GetTickCount), how often, and the longest wait in between while playing */
} playing;

typedef int (*read_fn)(u32 at, void *to, u32 n);       /* from the memory of NEventWatcher.exe; 0: it failed */
/* Places in AndroidAuto.exe of the same software, also loaded at 0x10000. A pointer to its manager: the play state, and three texts of the
 * unit's NString: a table and a pointer, with the UTF-16 text 12 bytes behind that. How far the song has come is told by the phone, but the unit does
 * not keep it: the time is counted here, from when the title changed. */
#define AUTO_CODE 0x3BFC0u
#ifndef AUTO_SUM
#define AUTO_SUM 0x57F67D1Eu
#endif
#define AUTO_MANAGER 0x1AB054u
#define LETTERS_MOST 200                               /* of each text */
int auto_known(read_fn rd);
int auto_read(playing *p, read_fn rd, u32 now);        /* as playing_read */

/* HMIManager.exe of the same software, also at 0x10000, draws the menus. Whatever has the car's sound, it keeps five texts for the driver display:
 * source, artist, album, title, picture. They are variables of an object that is called DIM_SoundArea. No fixed place points at it, so it is looked for
 * in the part of the memory where it is made when the unit starts. It begins with CAR_CODE, the table of its class, which no other object has. */
#define CAR_CODE 0x203F5ACu
#ifndef CAR_SUM
#define CAR_SUM 0x8A303A4Eu
#endif
#define CAR_FROM 0x3000000u
#define CAR_TO 0x4000000u
int car_known(read_fn rd);
int car_read(playing *p, read_fn rd, u32 now);         /* as auto_read. Only what has both a title and an artist is a song: a radio station is not */

int playing_known(read_fn rd);                         /* WATCH_OK, WATCH_OTHER_BUILD or WATCH_NO_READ */
int playing_read(playing *p, read_fn rd, u32 now);     /* 0: nothing new. Else bits: 1 texts, 2 status, 4 elapsed, 8 length; -1: could not be read */
u32 playing_ms(const playing *p, u32 now);             /* where in the song it is now: as told, and the time since then */
int utf16_of(u16 *out, int cap, const char *s);        /* returns the length; what is broken becomes U+FFFD */
#ifdef __cplusplus
}
#endif
