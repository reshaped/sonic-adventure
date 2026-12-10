/* what AICAflow includes malloc.h for, which the SDK has no header of */
#ifndef AICAFLOW_SHINOBI_MALLOC_H
#define AICAFLOW_SHINOBI_MALLOC_H
#include <stdlib.h>

void *memalign(size_t alignment, size_t size);

#endif
