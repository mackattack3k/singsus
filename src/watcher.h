#pragma once
#include "playing.h"
#ifdef __cplusplus
extern "C"
#endif
void watcher_tell(int which, playing *p);              /* 0: CarPlay, 1: Android Auto, 2: whatever has the car's sound. A copy, from any thread */
