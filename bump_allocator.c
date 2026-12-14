#include <stddef.h>
#include <assert.h>
#include <stdint.h>

// 1024 * 1024
#define MAX_SIZE (1024 * 1024)

static unsigned char heap[MAX_SIZE];
static size_t used;

void *midalloc(size_t size)
{
    unsigned char *p_start;
    if (size > (MAX_SIZE - used))
        return NULL;
    p_start = &heap[used];
    used += size;
    return p_start;
}

int main(void)
{
    char *s1 = midalloc(30);
    char *s2 = midalloc(30);
    assert((s1 + 30) == s2);

    char *s3 = midalloc(MAX_SIZE + 1);
    char *s4 = midalloc(SIZE_MAX);
    assert(s3 == NULL);
    assert(s4 == NULL);

    return 0;
}
