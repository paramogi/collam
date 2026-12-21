#ifndef COLLAM_H
#define COLLAM_H

#include <stddef.h>

void *collam(size_t size);
void collam_free(void *p_start);

#endif // COLLAM_H
