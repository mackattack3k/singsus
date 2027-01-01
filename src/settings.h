/* settings.h - what the user has chosen, kept in data\\settings.txt */
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
enum { SIZE_SMALL, SIZE_NORMAL, SIZE_BIG, SIZES };
typedef struct {
  int hide;                                            /* 1: the title and artist are hidden, to guess the song */
  int parked;                                          /* 1: the lyrics only show while the car is parked */
  int size;                                            /* of the lyrics, one of SIZE_ */
} settings;
extern settings g_settings;                            /* only for the window's thread */
void settings_load(void);                              /* at the start, after os_start */
void settings_hide(void);                              /* the other way around */
void settings_parked(void);
void settings_size(int by);                            /* -1 smaller, 1 bigger */
#ifdef __cplusplus
}
#endif
