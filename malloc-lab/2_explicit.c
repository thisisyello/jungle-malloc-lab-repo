#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>
#include <string.h>

#include "mm.h"
#include "memlib.h"

team_t team = {
    "7조",
    "이태우",
    "dlfodn3617@naver.com",
    /* Second member's full name (leave blank if none) */
    "",
    /* Second member's email address (leave blank if none) */
    ""
};
#define ALIGNMENT 8
#define ALIGN(size) (((size) + (ALIGNMENT - 1)) & ~0x7)
#define SIZE_T_SIZE (ALIGN(sizeof(size_t)))

// -------------------- 낸내내낸내낸낸낸내내내내내내낸 --------------------
#define WSIZE 4
#define DSIZE 8
#define CHUNCKSIZE (1<<12)

#define MAX(x, y) ((x) > (y)? (x) : (y))

#define PACK(size, alloc) ((size) | (alloc))

#define GET(p) (*(unsigned int *) (p))
#define PUT(p, val) (*(unsigned int *) (p) = (val))

#define GET_SIZE(p) (GET(p) & ~0x7)
#define GET_ALLOC(p) (GET(p) & 0x1)

#define HDRP(bp) ((char *)(bp) - WSIZE)
#define FTRP(bp) ((char *)(bp) + GET_SIZE(HDRP(bp)) - DSIZE)

#define NEXT_BLKP(bp) ((char *)(bp) + GET_SIZE(((char *)(bp) - WSIZE)))
#define PREV_BLKP(bp) ((char *)(bp) - GET_SIZE(((char *)(bp) - DSIZE)))

// ---------- 추가함둥 ----------
#define PTRSIZE (sizeof(void *))
#define MINBLK (MAX(2 * DSIZE, (int)(2 * PTRSIZE + 2 * WSIZE)))
#define PRED(bp) (*(void **)(bp))
#define SUCC(bp) (*(void **)((char *)(bp) + PTRSIZE))
// ---------------------------------------------------------------


static char *heap_listp;
static char *free_listp;
static void *extend_heap(size_t words);

static void insert_free_block(void *bp) {
    PRED(bp) = NULL;
    SUCC(bp) = free_listp;
    if (free_listp != NULL) {
        PRED(free_listp) = bp;
    }
    free_listp = bp;
}

static void remove_free_block(void *bp) {
    void *predecessor = PRED(bp);
    void *successor = SUCC(bp);

    if (predecessor) {
        SUCC(predecessor) = successor;
    } else {
        free_listp = successor;
    }

    if (successor) {
        PRED(successor) = predecessor;
    }

    PRED(bp) = SUCC(bp) = NULL;
}

 
int mm_init(void) {
    if((heap_listp = mem_sbrk(4 * WSIZE)) == (void *) -1) {
        return -1;
    }

    PUT(heap_listp, 0);
    PUT(heap_listp + (1 * WSIZE), PACK(DSIZE, 1));
    PUT(heap_listp + (2 * WSIZE), PACK(DSIZE, 1));
    PUT(heap_listp + (3 * WSIZE), PACK(0, 1));
    heap_listp += (2 * WSIZE);

    free_listp = NULL;

    if (extend_heap(CHUNCKSIZE/WSIZE) == NULL) {
        return -1;
    }
    return 0;
}

static void *coalesce(void *bp);

static void *extend_heap(size_t words) {
    char *bp;
    size_t size;

    size = (words % 2) ? (words + 1) * WSIZE : words * WSIZE;
    if ((long)(bp = mem_sbrk(size)) == -1) {
        return NULL;
    }

    PUT (HDRP(bp), PACK(size, 0));
    PUT (FTRP(bp), PACK(size, 0));
    PUT (HDRP(NEXT_BLKP(bp)), PACK(0, 1));

    return coalesce(bp);
}
static void *coalesce(void *bp) {
    size_t size = GET_SIZE(HDRP(bp));
	size_t prev_alloc = GET_ALLOC(FTRP(PREV_BLKP(bp)));
	size_t next_alloc = GET_ALLOC(HDRP(NEXT_BLKP(bp)));

    // ---------- case 1 둘 다 말록 ----------
	if (prev_alloc && next_alloc) {
        insert_free_block(bp);
		return bp;
    // ---------- case 2 다음 프리 ----------
	} else if (prev_alloc && !next_alloc) {
        remove_free_block(NEXT_BLKP(bp));
		size += GET_SIZE(HDRP(NEXT_BLKP(bp)));
		PUT(HDRP(bp), PACK(size, 0));
		PUT(FTRP(bp), PACK(size,0));
        insert_free_block(bp);
    // ---------- case 3 이전 프리 ----------
	} else if (!prev_alloc && next_alloc) {
        remove_free_block(PREV_BLKP(bp));
		size += GET_SIZE(HDRP(PREV_BLKP(bp)));
		PUT(FTRP(bp), PACK(size, 0));
		PUT(HDRP(PREV_BLKP(bp)), PACK(size, 0));
		bp = PREV_BLKP(bp);
        insert_free_block(bp);
    // ---------- case 4 둘 다 프리 ----------
	} else {
        remove_free_block(NEXT_BLKP(bp));
        remove_free_block(PREV_BLKP(bp));
		size += GET_SIZE(HDRP(PREV_BLKP(bp))) + GET_SIZE(FTRP(NEXT_BLKP(bp)));
		PUT(HDRP(PREV_BLKP(bp)), PACK(size, 0));
		PUT(FTRP(NEXT_BLKP(bp)), PACK(size, 0));
		bp = PREV_BLKP(bp);
        insert_free_block(bp);
	}
	return bp;
}

static void *find_fit(size_t asize);
static void place(void *bp, size_t asize);

void *mm_malloc(size_t size) {
    size_t asize;
    size_t extendsize;
    char *bp;

    if (size == 0) {
        return NULL;
    }

    if (size <= DSIZE) {
        asize = 2 * DSIZE;
    } else {
        asize = DSIZE * ((size + (DSIZE) + (DSIZE - 1)) / DSIZE);
    }

    if ((bp = find_fit(asize)) != NULL) {
        place(bp, asize);
        return bp;
    }

    extendsize = MAX(asize, CHUNCKSIZE);
    if((bp = extend_heap(extendsize/WSIZE)) == NULL) {
        return NULL;
    }
    place(bp, asize);
    return bp;
}

static void *find_fit(size_t asize) {
    void *bp;
    for (bp = free_listp; bp != NULL; bp = SUCC(bp)) {
        if (GET_SIZE(HDRP(bp)) >= asize) {
            return bp;
        }
    }
    return NULL;
}

static void place(void *bp, size_t asize) {
    size_t csize = GET_SIZE(HDRP(bp));
    remove_free_block(bp);

    if ((csize - asize) >= MINBLK) {
        PUT(HDRP(bp), PACK(asize, 1));
        PUT(FTRP(bp), PACK(asize, 1));

        void *nbp = NEXT_BLKP(bp);
        PUT(HDRP(nbp), PACK(csize - asize, 0));
        PUT(FTRP(nbp), PACK(csize - asize, 0));
        insert_free_block(nbp);
    } else {
        PUT(HDRP(bp), PACK(csize, 1));
        PUT(FTRP(bp), PACK(csize, 1));
    }
}

void mm_free(void *ptr)
{
    size_t size = GET_SIZE(HDRP(ptr));

    PUT(HDRP(ptr), PACK(size, 0));
    PUT(FTRP(ptr), PACK(size, 0));
    coalesce(ptr);
}

void *mm_realloc(void *ptr, size_t size)
{
    void *oldptr = ptr;
    void *newptr;
    size_t copySize;

    newptr = mm_malloc(size);
    if (newptr == NULL)
        return NULL;

    copySize = *(size_t *)((char *)oldptr - SIZE_T_SIZE);
    if (size < copySize)
        copySize = size;
    memcpy(newptr, oldptr, copySize);
    mm_free(oldptr);
    return newptr;
}