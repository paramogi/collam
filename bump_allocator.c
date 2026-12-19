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

typedef struct {
    size_t block_size;
    int is_free;
} t_header;

#define ALIGNMENT (offsetof(t_alignment_probe, aligned))
#define HEADER_SPACE ((sizeof(t_header) + ALIGNMENT - 1) & ~(ALIGNMENT - 1))

static union {
    unsigned char bytes[MAX_SIZE];
    t_alignment aligned;
} heap;

static size_t used;

void *collam(size_t size)
{
    unsigned char *p_start;
    size_t reserved_size, block_size;
    if (size > (MAX_SIZE - used) || size == 0)
        return NULL;
    reserved_size = (size + ALIGNMENT - 1) & ~(ALIGNMENT - 1);
    block_size = HEADER_SPACE + reserved_size;
    if (block_size > (MAX_SIZE - used))
        return (NULL);
    p_start = &heap.bytes[used + HEADER_SPACE];
    used += block_size;
    return p_start;
}

int main(void)
{
    assert(MAX_SIZE % ALIGNMENT == 0);
    assert((ALIGNMENT & (ALIGNMENT - 1)) == 0);
    assert(HEADER_SPACE % ALIGNMENT == 0);
    assert(HEADER_SPACE >= sizeof(t_header));

    assert((uintptr_t)&heap % ALIGNMENT == 0);

    char *s0 = collam(1);
    assert((uintptr_t)s0 % ALIGNMENT == 0);

    char *s1 = collam(30);
    assert((uintptr_t)s1 % ALIGNMENT == 0);

    char *s2 = collam(32);
    assert((uintptr_t)s2 % ALIGNMENT == 0);

    size_t diff_s2_s1 = s2 - s1;
    // must be at least HEADER_SPACE + 30 bytes
    assert(diff_s2_s1 >= HEADER_SPACE + 30);
    // must still be aligned
    assert(diff_s2_s1 % ALIGNMENT == 0);
    // must be less than 30 + ALIGNMENT + HEADER_SPACE
    assert(diff_s2_s1 - HEADER_SPACE - 30 < ALIGNMENT);

    char *s3 = collam(MAX_SIZE + 1);
    assert(s3 == NULL);

    char *s4 = collam(SIZE_MAX);
    assert(s4 == NULL);

    return 0;
}
