/* JA2 PPC: the Mac build's allocator, C's malloc family (port only; from
 * RA2 PPC's Platform/mac_alloc.cpp by the same author, docs/plan.md m3.4).
 *
 * Retro68's malloc (libretro/malloc.c) is one NewPtr per block, and the
 * Memory Manager places a non-relocatable block by walking the heap from
 * its bottom: with many small blocks alive, every further block costs a
 * walk over all of them. In RA2 PPC a map load fell from ~110 s to 14 s
 * with this allocator alone (PowerBook G3, 2026-11-29). JA2 allocates the
 * same way through MemMan.c (MemAlloc → malloc): item and text tables at
 * startup, and from Phase 4 the tactical map's tiles, structures and
 * levels. The x86 game ran on the Windows heap, which has no such cost.
 *
 * Blocks up to 1 KB come from free lists per 16-byte size class, carved
 * from 256 KB chunks that are never returned; larger ones are a NewPtr
 * each (few enough that the heap walk stays short). Each block has an
 * 8-byte header (size class or byte size, and a tag), so the user part
 * stays 8-byte aligned. A pointer without the tag (a NewPtr someone hands
 * to free) goes to DisposePtr. Not interrupt safe, like NewPtr: the Sound
 * Manager callbacks and the Time Manager task never allocate. Defining
 * every function of libretro's malloc.o keeps that object out of the link.
 * Mac build only; the host build (tools/host_run.sh) keeps glibc's. */

#if defined(macintosh)

#include <errno.h>
#include <reent.h>
#include <stddef.h>
#include <string.h>
#include <MacMemory.h>

#define POOL_GRAIN 16
#define POOL_CLASSES 64 /* 16 .. 1024 bytes */
#define POOL_HEADER 8
#define POOL_CHUNK 0x40000

/* Upper 16 bits of the header's second word; the lower 16 bits hold the
   size class (0: a NewPtr block whose byte size is in the first word). */
#define POOL_TAG 0x4A320000UL

typedef struct {
    unsigned long size; /* class: its capacity; NewPtr: requested size */
    unsigned long tag;
} PoolHeader;

typedef union PoolFree {
    union PoolFree *next;
    double align;
} PoolFree;

static PoolFree *gFreeList[POOL_CLASSES + 1];
static unsigned char *gChunk;
static size_t gChunkLeft;

static void *FromChunk(size_t size)
{
    void *block;

    if (gChunkLeft < size) {
        /* The rest of the old chunk is lost (at most 1 KB per chunk). */
        gChunk = (unsigned char *)NewPtr(POOL_CHUNK);
        if (gChunk == NULL) {
            gChunkLeft = 0;
            return NULL;
        }
        gChunkLeft = POOL_CHUNK;
    }
    block = gChunk;
    gChunk += size;
    gChunkLeft -= size;
    return block;
}

static void *PoolAlloc(size_t size)
{
    size_t kind = (size + POOL_GRAIN - 1) / POOL_GRAIN;
    unsigned char *block;
    PoolHeader *header;

    if (kind == 0)
        kind = 1;
    if (kind > POOL_CLASSES) {
        if (size > 0x7FFFFFF0UL)
            return NULL;
        block = (unsigned char *)NewPtr((Size)(size + POOL_HEADER));
        kind = 0;
    } else if (gFreeList[kind] != NULL) {
        block = (unsigned char *)gFreeList[kind];
        gFreeList[kind] = gFreeList[kind]->next;
    } else {
        block = (unsigned char *)FromChunk(kind * POOL_GRAIN + POOL_HEADER);
    }
    if (block == NULL)
        return NULL;
    header = (PoolHeader *)block;
    header->size = kind ? (unsigned long)(kind * POOL_GRAIN) : (unsigned long)size;
    header->tag = POOL_TAG | (unsigned long)kind;
    return block + POOL_HEADER;
}

static PoolHeader *HeaderOf(void *pointer)
{
    PoolHeader *header = (PoolHeader *)((unsigned char *)pointer - POOL_HEADER);

    if ((header->tag & 0xFFFF0000UL) != POOL_TAG || (header->tag & 0xFFFFUL) > POOL_CLASSES)
        return NULL;
    return header;
}

static void PoolFreeBlock(void *pointer)
{
    PoolHeader *header;
    size_t kind;
    PoolFree *node;

    if (pointer == NULL)
        return;
    header = HeaderOf(pointer);
    if (header == NULL) {
        DisposePtr((Ptr)pointer);
        return;
    }
    kind = header->tag & 0xFFFFUL;
    header->tag = 0;
    if (kind == 0) {
        DisposePtr((Ptr)header);
        return;
    }
    node = (PoolFree *)header;
    node->next = gFreeList[kind];
    gFreeList[kind] = node;
}

static void *PoolRealloc(void *pointer, size_t size)
{
    PoolHeader *header;
    size_t old;
    void *fresh;

    if (pointer == NULL)
        return PoolAlloc(size);
    if (size == 0) {
        PoolFreeBlock(pointer);
        return NULL;
    }
    header = HeaderOf(pointer);
    old = header ? header->size : (size_t)GetPtrSize((Ptr)pointer);
    if (header != NULL && (header->tag & 0xFFFFUL) != 0 && size <= old)
        return pointer;
    fresh = PoolAlloc(size);
    if (fresh == NULL)
        return NULL;
    memcpy(fresh, pointer, size < old ? size : old);
    PoolFreeBlock(pointer);
    return fresh;
}

void *_malloc_r(struct _reent *reent, size_t size)
{
    void *p = PoolAlloc(size);

    if (p == NULL)
        reent->_errno = ENOMEM;
    return p;
}

void *_calloc_r(struct _reent *reent, size_t count, size_t size)
{
    size_t total = count * size;
    void *p;

    if (size != 0 && total / size != count) {
        reent->_errno = ENOMEM;
        return NULL;
    }
    p = PoolAlloc(total);
    if (p == NULL)
        reent->_errno = ENOMEM;
    else
        memset(p, 0, total);
    return p;
}

void _free_r(struct _reent *reent, void *pointer)
{
    (void)reent;
    PoolFreeBlock(pointer);
}

void *_realloc_r(struct _reent *reent, void *pointer, size_t size)
{
    void *p = PoolRealloc(pointer, size);

    if (p == NULL && size != 0)
        reent->_errno = ENOMEM;
    return p;
}

void *malloc(size_t size)
{
    return _malloc_r(_REENT, size);
}

void free(void *pointer)
{
    PoolFreeBlock(pointer);
}

void *realloc(void *pointer, size_t size)
{
    return _realloc_r(_REENT, pointer, size);
}

void *calloc(size_t count, size_t size)
{
    return _calloc_r(_REENT, count, size);
}

/* libretro's: the alignment is ignored (8 bytes; nothing asks for more). */
void *memalign(size_t alignment, size_t size)
{
    (void)alignment;
    return malloc(size);
}

void referenceMyMalloc(void)
{
}

#endif
