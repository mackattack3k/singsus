/* delays.h - the delay of each song that has one, kept in data\delays.bin. Other apps can read that, so it has a number for each song and no titles. */
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
#define DELAYS_MOST 500                                /* then the one that was set the longest ago goes */
#define DELAY_STEP 500                                 /* ms */
#define DELAY_MOST 10000                               /* ms, either way */
void delays_load(void);                                /* at the start, after os_start */
int delay_of(const char *title, const char *artist);   /* ms; 0 if it has none */
void delay_keep(const char *title, const char *artist, int ms);      /* 0: forgotten. Saved on a thread of its own */
int delay_step(int ms, int by);                        /* by steps, and not past the most */
#ifdef __cplusplus
}
#endif
