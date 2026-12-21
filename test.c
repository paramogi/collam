#include <assert.h>
#include <stdint.h>

#include "bump_allocator.c"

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
    t_header *s1_header = header_of(s1);
    assert(is_free(s1_header) == 0);

    t_header *s0_header = header_of(s0);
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
    t_header *s5_header = header_of(s5);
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
    t_header *big_header = header_of(big);
    size_t big_block_size = get_size(big_header);
    collam_free(big);
    assert(is_free(big_header) == 1);

    char *small = collam(30);
    t_header *small_header = header_of(small);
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
    t_header *third_header = header_of(third);
    size_t first_block_size = get_size(header_of(first));
    size_t second_block_size = get_size(header_of(second));
    collam_free(second);
    collam_free(first);
    assert(get_prev_block_size(third_header) ==
           first_block_size + second_block_size);
    assert(get_size(header_of(first)) == first_block_size + second_block_size);

    char *back_first = collam(128);
    char *back_second = collam(128);
    char *back_third = collam(128);
    t_header *back_first_header = header_of(back_first);
    t_header *back_second_header = header_of(back_second);
    t_header *back_third_header = header_of(back_third);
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
