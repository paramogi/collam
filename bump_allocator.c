#include <stddef.h>
#include <assert.h>
#include <stdint.h>

// 1024 * 1024
#define MAX_SIZE (1024 * 1024)

typedef union {
    long double ld;
    long long ll;
    void *vp;
    void (*func)(char);
} t_alignment;

typedef struct {
    char leading_byte;
    t_alignment aligned;
} t_alignment_probe;

#define ALIGNMENT (offsetof(t_alignment_probe, aligned))

static unsigned char heap[MAX_SIZE];
static size_t used;

void *collam(size_t size)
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
    char *s1 = collam(30);
    char *s2 = collam(30);
    assert((s1 + 30) == s2);

    char *s3 = collam(MAX_SIZE + 1);
    char *s4 = collam(SIZE_MAX);
    assert(s3 == NULL);
    assert(s4 == NULL);

    assert(ALIGNMENT == 16);

    return 0;
}
