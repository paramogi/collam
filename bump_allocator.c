#include <assert.h>
#include <stddef.h>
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
    size_t size_and_flag;
    size_t prev_block_size;
} t_header;

#define ALIGNMENT (offsetof(t_alignment_probe, aligned))
#define HEADER_SPACE ((sizeof(t_header) + ALIGNMENT - 1) & ~(ALIGNMENT - 1))
#define FREE_BIT ((size_t)1)

static union {
    unsigned char bytes[MAX_SIZE];
    t_alignment aligned;
} heap;

static size_t used;
static size_t last_block_size;

static size_t get_size(const t_header *header) {
    return header->size_and_flag & ~FREE_BIT;
}

static int is_free(const t_header *header) {
    return header->size_and_flag & FREE_BIT;
}

static size_t get_prev_block_size(const t_header *header) {
    return header->prev_block_size;
}

static void set_size(t_header *header, size_t size) {
    header->size_and_flag = size | is_free(header);
}

static void set_free(t_header *header) { header->size_and_flag |= FREE_BIT; }

static void set_used(t_header *header) { header->size_and_flag &= ~FREE_BIT; }

static void set_prev_block_size(t_header *header, size_t block_size) {
    header->prev_block_size = block_size;
}

void *collam(size_t size) {
    unsigned char *p_start;
    size_t reserved_size, block_size, offset;
    t_header *block_header;
    if (size > MAX_SIZE || size == 0)
        return NULL;
    reserved_size = (size + ALIGNMENT - 1) & ~(ALIGNMENT - 1);
    block_size = HEADER_SPACE + reserved_size;
    offset = 0;
    while (offset < used) {
        t_header *header = (t_header *)&heap.bytes[offset];
        if (is_free(header) && get_size(header) >= block_size) {
            set_used(header);
            size_t leftover = get_size(header) - block_size;
            if (leftover >= HEADER_SPACE + ALIGNMENT) {
                t_header *next_header =
                    (t_header *)(&heap.bytes[offset + block_size]);
                set_size(next_header, leftover);
                set_free(next_header);
                set_size(header, block_size);
                set_prev_block_size(next_header, get_size(header));
                size_t after_offset = offset + block_size + leftover;
                if (after_offset < used) {
                    t_header *after_header =
                        (t_header *)&heap.bytes[after_offset];
                    set_prev_block_size(after_header, leftover);
                } else {
                    last_block_size = leftover;
                }
            }
            return &heap.bytes[offset + HEADER_SPACE];
        }
        offset += get_size(header);
    }
    if (block_size > (MAX_SIZE - used))
        return (NULL);
    block_header = (t_header *)&heap.bytes[used];
    set_size(block_header, block_size);
    set_used(block_header);
    set_prev_block_size(block_header, last_block_size);
    last_block_size = block_size;
    p_start = &heap.bytes[used + HEADER_SPACE];
    used += block_size;
    return p_start;
}

void collam_free(void *p_start) {
    t_header *header;
    if (!p_start)
        return;
    header = (t_header *)((unsigned char *)p_start - HEADER_SPACE);
    if (is_free(header)) {
        // TODO: handle double free case
        return;
    }
    set_free(header);
    size_t offset = (unsigned char *)header - heap.bytes;
    if (offset + get_size(header) < used) {
        t_header *next_header =
            (t_header *)(&heap.bytes[offset + get_size(header)]);
        if (is_free(next_header)) {
            set_size(header, get_size(header) + get_size(next_header));
            size_t after_offset = offset + get_size(header);
            if (after_offset < used) {
                t_header *after_header = (t_header *)&heap.bytes[after_offset];
                set_prev_block_size(after_header, get_size(header));
            } else {
                last_block_size = get_size(header);
            }
        }
    }
    if (offset != 0) {
        size_t prev_block_offset = offset - get_prev_block_size(header);
        t_header *prev_header = (t_header *)&heap.bytes[prev_block_offset];
        if (is_free(prev_header)) {
            set_size(prev_header, get_size(prev_header) + get_size(header));
            size_t after_offset = prev_block_offset + get_size(prev_header);
            if (after_offset < used) {
                t_header *after_header = (t_header *)&heap.bytes[after_offset];
                set_prev_block_size(after_header, get_size(prev_header));
            } else {
                last_block_size = get_size(prev_header);
            }
        }
    }
}

int main(void) {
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
    assert(is_free(s1_header) == 0);

    t_header *s0_header = (t_header *)(s0 - HEADER_SPACE);
    assert(get_prev_block_size(s1_header) == get_size(s0_header));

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
    assert(get_size(s1_header) == diff_s2_s1);

    char *s3 = collam(MAX_SIZE + 1);
    assert(s3 == NULL);

    char *s4 = collam(SIZE_MAX);
    assert(s4 == NULL);

    // collam_free check
    char *s5 = collam(30);
    t_header *s5_header = (t_header *)(s5 - HEADER_SPACE);
    size_t s5_block_size = get_size(s5_header);
    collam_free(s5);
    assert(get_size(s5_header) == s5_block_size);
    assert(is_free(s5_header) == 1);

    collam_free(NULL);

    char *s6 = collam(30);
    // calling collam after collam_free
    // must detect that s5 was freed and use its space
    assert(s6 == s5);
    // now s5_header->is_free should be 0, since s6 is using this space
    assert(is_free(s5_header) == 0);

    // test splitting
    char *big = collam(128);
    t_header *big_header = (t_header *)(big - HEADER_SPACE);
    size_t big_block_size = get_size(big_header);
    collam_free(big);
    assert(is_free(big_header) == 1);

    char *small = collam(30);
    t_header *small_header = (t_header *)(small - HEADER_SPACE);
    assert(small == big);

    t_header *leftover_header =
        (t_header *)((unsigned char *)small_header + get_size(small_header));
    assert(is_free(small_header) == 0);
    assert(is_free(leftover_header) == 1);
    assert(get_size(small_header) + get_size(leftover_header) ==
           big_block_size);
    assert(get_prev_block_size(leftover_header) == get_size(small_header));

    // merge and fragmentation test
    char *first = collam(30);
    char *second = collam(30);
    char *third = collam(30);
    t_header *third_header = (t_header *)(third - HEADER_SPACE);
    size_t first_block_size = get_size((t_header *)(first - HEADER_SPACE));
    size_t second_block_size = get_size((t_header *)(second - HEADER_SPACE));
    collam_free(second);
    collam_free(first);
    assert(get_prev_block_size(third_header) ==
           first_block_size + second_block_size);
    assert(get_size((t_header *)(first - HEADER_SPACE)) ==
           first_block_size + second_block_size);

    char *back_first = collam(128);
    char *back_second = collam(128);
    char *back_third = collam(128);
    t_header *back_first_header = (t_header *)(back_first - HEADER_SPACE);
    t_header *back_second_header = (t_header *)(back_second - HEADER_SPACE);
    t_header *back_third_header = (t_header *)(back_third - HEADER_SPACE);
    size_t back_first_block_size = get_size(back_first_header);
    size_t back_second_block_size = get_size(back_second_header);
    collam_free(back_first);
    collam_free(back_second);
    assert(get_size(back_first_header) ==
           back_first_block_size + back_second_block_size);
    assert(get_prev_block_size(back_third_header) ==
           back_first_block_size + back_second_block_size);

    // test heap full edge-case
    while (collam(30))
        ;
    collam_free(s6);
    char *s7 = collam(30);
    // s7 must have the same address as s6
    assert(s7 == s6);

    return 0;
}
