#include "arena.h"

#include <stdlib.h>

static bool allocate_node(MemArena* arena, size_t node_size)
{
    arena->last_node = malloc(node_size);
    if (!arena->last_node)
    {
        return false;
    }
    *(void**)arena->last_node = arena->last_node;
    arena->bump_ptr = (char*)arena->last_node + 8;

    return true;
}

bool init_default_arena(MemArena* arena)
{
    arena->node_size = DEFAULT_NODE_SIZE;
    arena->last_node = NULL;
    return allocate_node(arena, DEFAULT_NODE_SIZE);
}

static void* log2_align(void* ptr, int log2align)
{
    size_t aligned_ptr = (size_t)ptr;
    const size_t align = (1 << log2align);
    const size_t mask = (align - 1);
    if ((size_t)aligned_ptr & mask)
    {
        aligned_ptr = ((size_t)aligned_ptr & mask) + align;
    }
    /* else, it is already aligned */

    return (void*)aligned_ptr;
}

/*
if there is a guarantee that allocation of new node is not nessesary,
bump_allocate is used to increase bump pointer and return allocated ptr
*/
static void* bump_allocate(MemArena* arena, size_t size, int log2_alignment)
{
    void* res_ptr = log2_align(arena->bump_ptr, log2_alignment);
    arena->bump_ptr = res_ptr + size;
    return res_ptr;
}

/* returns null on allocation failure */
void* allocate_on_arena_log2_align(MemArena* arena, size_t size, int log2_alignment)
{
    if (size + log2_alignment > arena->node_size)
    {
        return allocate_node(arena, size + log2_alignment) ?
            bump_allocate(arena, size, log2_alignment) :
            NULL;
    }
    
    /* align bump ptr*/ 
    void* aligned_bump = log2_align(arena->bump_ptr, log2_alignment);

    void* last_ptr = (char*)arena->last_node + arena->node_size;
    if ((size_t)aligned_bump + size > (size_t)last_ptr)
    {
        return allocate_node(arena, arena->node_size) ?
            bump_allocate(arena, size, log2_alignment) :
            NULL;
    }
    else
    {
        return bump_allocate(arena, size, log2_alignment);
    }
}

/* returns null on allocation failure */
void* allocate_on_arena(MemArena* arena, size_t size)
{
    /* real alignment is 16, which is 1 << 4 */
    return allocate_on_arena_log2_align(arena, size, 4);
}

void cleanup_arena(MemArena *arena)
{
    void* ptr = arena->last_node;
    while (ptr)
    {
        void* next_ptr = *(void**)ptr;
        free(ptr);
        ptr = next_ptr;
    }

    arena->last_node = NULL;
}

