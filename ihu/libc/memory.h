/* memory.h for the IHU build, which only third_party/h264bsd asks for: its memory comes from the unit's heap, zeroed. */
#ifndef ST_MEMORY_H
#define ST_MEMORY_H
#include <string.h>
void *ihu_alloc(size_t n);
void ihu_free(void *p);
#define malloc ihu_alloc
#define free ihu_free
#endif
