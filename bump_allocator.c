#include <stddef.h>

#include "collam.h"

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

// helper funcs

static t_header *header_at(size_t offset) {
    return (t_header *)(&heap.bytes[offset]);
}

static t_header *header_of(void *ptr) {
    return (t_header *)((unsigned char *)ptr - HEADER_SPACE);
}

static void update_next_block_prev_size(size_t offset) {
    size_t current_size = get_size(header_at(offset));
    size_t after_offset = offset + current_size;
    if (after_offset < used) {
        t_header *after_header = header_at(after_offset);
        set_prev_block_size(after_header, current_size);
    } else {
        last_block_size = current_size;
    }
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
        t_header *header = header_at(offset);
        if (is_free(header) && get_size(header) >= block_size) {
            set_used(header);
            size_t leftover = get_size(header) - block_size;
            if (leftover >= HEADER_SPACE + ALIGNMENT) {
                t_header *next_header = header_at(offset + block_size);
                set_size(next_header, leftover);
                set_free(next_header);
                set_size(header, block_size);
                set_prev_block_size(next_header, get_size(header));
                update_next_block_prev_size(offset + block_size);
            }
            return &heap.bytes[offset + HEADER_SPACE];
        }
        offset += get_size(header);
    }
    if (block_size > (MAX_SIZE - used))
        return (NULL);
    block_header = header_at(used);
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
    header = header_of(p_start);
    if (is_free(header)) {
        // TODO: handle double free case
        return;
    }
    set_free(header);
    size_t offset = (unsigned char *)header - heap.bytes;
    if (offset + get_size(header) < used) {
        t_header *next_header = header_at(offset + get_size(header));
        if (is_free(next_header)) {
            set_size(header, get_size(header) + get_size(next_header));
            update_next_block_prev_size(offset);
        }
    }
    if (offset != 0) {
        size_t prev_block_offset = offset - get_prev_block_size(header);
        t_header *prev_header = header_at(prev_block_offset);
        if (is_free(prev_header)) {
            set_size(prev_header, get_size(prev_header) + get_size(header));
            update_next_block_prev_size(prev_block_offset);
        }
    }
}
