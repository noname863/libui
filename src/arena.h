#pragma once
#include <stddef.h>
#include <stdbool.h>
/* Underlying allocator is malloc, just for portability sake */
/* Ideally you would want library which would ask from operating system virtual pages directly*/
typedef struct
{
    /*
    Node format:
    first 8 bytes is pointer to the node.
    */
    void* last_node;
    void* bump_ptr;
    size_t node_size;
} MemArena;

bool init_default_arena(MemArena* arena);
void* allocate_on_arena_log2_align(MemArena* arena, size_t size, int log2_alignment);
void* allocate_on_arena(MemArena* arena, size_t size);

void cleanup_arena(MemArena* arena);

/* 2 MiB */
#define DEFAULT_NODE_SIZE 2097152

