#include <stddef.h>
#include <assert.h>
#include <stdint.h>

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
    size_t reserved_size;
    if (size > (MAX_SIZE - used) || size == 0)
        return NULL;
    reserved_size = (size + (ALIGNMENT - 1)) & ~(ALIGNMENT - 1);
    p_start = &heap[used];
    used += reserved_size;
    return p_start;
}

int main(void)
{
    assert(MAX_SIZE % ALIGNMENT == 0);
    assert(ALIGNMENT == 0x10);
    assert((ALIGNMENT & (ALIGNMENT - 1)) == 0);

    char *s0 = collam(1);
    assert((uintptr_t)s0 % 0x10 == 0);

    char *s1 = collam(30);
    assert((uintptr_t)s1 % 0x10 == 0);

    char *s2 = collam(32);
    assert((uintptr_t)s2 % 0x10 == 0);
    assert((s2 - s1) == 0x20);

    char *s3 = collam(MAX_SIZE + 1);
    assert(s3 == NULL);

    char *s4 = collam(SIZE_MAX);
    assert(s4 == NULL);

    return 0;
}
