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
    size_t reserved_size, block_size, offset;
    t_header *block_header;
    if (size > MAX_SIZE || size == 0)
        return NULL;
    reserved_size = (size + ALIGNMENT - 1) & ~(ALIGNMENT - 1);
    block_size = HEADER_SPACE + reserved_size;
    offset = 0;
    while (offset < used)
    {
        t_header *header = (t_header *)&heap.bytes[offset];
        if (header->is_free && header->block_size >= block_size)
        {
            header->is_free = 0;
            size_t leftover = header->block_size - block_size;
            if (leftover >= HEADER_SPACE + ALIGNMENT)
            {
                t_header *next_header = (t_header *)(&heap.bytes[offset + block_size]);
                next_header->block_size = leftover;
                next_header->is_free = 1;
                header->block_size = block_size;
            }
            return &heap.bytes[offset + HEADER_SPACE];
        }
        offset += header->block_size;
    }
    if (block_size > (MAX_SIZE - used))
        return (NULL);
    block_header = (t_header *)&heap.bytes[used];
    block_header->block_size = block_size;
    block_header->is_free = 0;
    p_start = &heap.bytes[used + HEADER_SPACE];
    used += block_size;
    return p_start;
}

void collam_free(void *p_start)
{
    t_header *header;
    if (!p_start)
        return;
    header = (t_header *)((unsigned char *)p_start - HEADER_SPACE);
    if (header->is_free)
    {
        // TODO: handle double free case
        return ;
    }
    header->is_free = 1;
    size_t offset = (unsigned char *)header - heap.bytes;
    if (offset + header->block_size >= used)
        return ;
    t_header *next_header = (t_header *)(&heap.bytes[offset + header->block_size]);
    if (next_header->is_free)
        header->block_size += next_header->block_size;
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
    // heap.bytes          s0
    // |                   |
    // | header space .... | user data ....
    assert((uintptr_t)s0 == (uintptr_t)(heap.bytes + HEADER_SPACE));

    char *s1 = collam(30);
    assert((uintptr_t)s1 % ALIGNMENT == 0);
    // walking back HEADER_SPACE and casting it to t_header *
    // must allow us to read the t_header struct members
    t_header *s1_header = (t_header *)(s1 - HEADER_SPACE);
    assert(s1_header->is_free == 0);

    char *s2 = collam(32);
    assert((uintptr_t)s2 % ALIGNMENT == 0);

    size_t diff_s2_s1 = s2 - s1;
    // must be at least HEADER_SPACE + 30 bytes
    assert(diff_s2_s1 >= HEADER_SPACE + 30);
    // must still be aligned
    assert(diff_s2_s1 % ALIGNMENT == 0);
    // must be less than 30 + ALIGNMENT + HEADER_SPACE
    assert(diff_s2_s1 - HEADER_SPACE - 30 < ALIGNMENT);
    // s2 - s1 must give us the value s1's header's block_size
    // header              s1               header              s2
    // |                   |                |                   |
    // | header space .... | user data .... | header space .... | user data ....
    // |<----------- block_size ----------->|
    //                     |<------------ s2 - s1 ------------->|
    assert(s1_header->block_size == diff_s2_s1);

    char *s3 = collam(MAX_SIZE + 1);
    assert(s3 == NULL);

    char *s4 = collam(SIZE_MAX);
    assert(s4 == NULL);

    // collam_free check
    char *s5 = collam(30);
    t_header *s5_header = (t_header *)(s5 - HEADER_SPACE);
    size_t s5_block_size = s5_header->block_size;
    collam_free(s5);
    assert(s5_header->block_size == s5_block_size);
    assert(s5_header->is_free == 1);

    collam_free(NULL);

    char *s6 = collam(30);
    // calling collam after collam_free
    // must detect that s5 was freed and use its space
    assert(s6 == s5);
    // now s5_header->is_free should be 0, since s6 is using this space
    assert(s5_header->is_free == 0);

    // test splitting
    char *big = collam(128);
    t_header *big_header = (t_header *)(big - HEADER_SPACE);
    size_t big_block_size = big_header->block_size;
    collam_free(big);
    assert(big_header->is_free == 1);

    char *small = collam(30);
    t_header *small_header = (t_header *)(small - HEADER_SPACE);
    assert(small == big);

    t_header *leftover_header = (t_header *)((unsigned char *)small_header + small_header->block_size);
    assert(small_header->is_free == 0);
    assert(leftover_header->is_free == 1);
    assert(small_header->block_size + leftover_header->block_size == big_block_size);

    // merge and fragmentation test
    char *first = collam(30);
    char *second = collam(30);
    size_t first_block_size = ((t_header *)(first - HEADER_SPACE))->block_size;
    size_t second_block_size = ((t_header *)(second - HEADER_SPACE))->block_size;
    collam_free(second);
    collam_free(first);
    assert(((t_header *)(first - HEADER_SPACE))->block_size == first_block_size + second_block_size);

    // test heap full edge-case
    while (collam(30))
        ;
    collam_free(s6);
    char *s7 = collam(30);
    // s7 must have the same address as s6
    assert(s7 == s6);
    return 0;

}
