#pragma once
#include "playing.h"
#ifdef __cplusplus
extern "C"
#endif
void watcher_tell(playing *p);                         /* a copy, from any thread */
