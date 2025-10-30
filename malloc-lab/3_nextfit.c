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
    "dlxodn@dlxodn.edu",
    "",
    ""
};

#define ALIGNMENT 8
#define ALIGN(size) (((size) + (ALIGNMENT-1)) & ~0x7)
#define SIZE_T_SIZE (ALIGN(sizeof(size_t)))

// -------------------- 낸내내낸내낸낸낸내내내내내내낸 --------------------
#define WSIZE 4
#define DSIZE 8
// #define CHUNKSIZE (1<<12)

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
static void *rover;

static void *extend_heap(size_t words);
static void *coalesce(void *bp);
static void insert_free_block(void *bp);
static void remove_free_block(void *bp);
static void *find_fit(size_t asize);
static void place(void *bp, size_t asize);

int mm_init(void) {
    if ((heap_listp = mem_sbrk(4 * WSIZE)) == (void *) - 1) return -1;

    PUT(heap_listp, 0); // 패딩
    PUT(heap_listp + (1 * WSIZE), PACK(DSIZE, 1)); // 프롤로그 헤더
    PUT(heap_listp + (2 * WSIZE), PACK(DSIZE, 1)); // 프롤로그 푸터
    PUT(heap_listp + (3 * WSIZE), PACK(0, 1)); // 에필로그 헤더

    heap_listp += (2 * WSIZE); // 페이로드
    free_listp = NULL; // 가용블록

    // if (extend_heap(CHUNKSIZE/WSIZE) == NULL) return -1;
    rover = NULL; // 순회 기준!

    return 0;
}

static void *extend_heap(size_t words) {
    char *bp; // 새로 생길 가용 블록의 bp
    size_t size; // 실제 확장 크기(짝수 워드로 맞춤)

    size = (words % 2) ? (words + 1) * WSIZE : words * WSIZE; // 8B 정렬 위해 확장
    // 힙 확장 실패 시 NULL 반환
    if ((long)(bp = mem_sbrk(size)) == -1) {
        return NULL;
    }

    PUT (HDRP(bp), PACK(size, 0)); // 새 가용 블록의 헤더(크기=size, alloc=0)
    PUT (FTRP(bp), PACK(size, 0)); // 새 가용 블록의 푸터(동일)
    PUT (HDRP(NEXT_BLKP(bp)), PACK(0, 1)); // 새 에필로그 헤더로 갱신(크기0, alloc=1)

    return coalesce(bp);
}

static void insert_free_block(void *bp) {
    PRED(bp) = NULL;
    SUCC(bp) = free_listp;
    if (free_listp) {
        PRED(free_listp) = bp;
    }

    if (!rover) rover = bp;

    free_listp = bp;
}
static void remove_free_block(void *bp) {
    void *pred = PRED(bp);
    void *succ = SUCC(bp);

    if (pred) SUCC(pred) = succ;
    else free_listp = succ;

    if (succ) PRED(succ) = pred;

    if (rover == bp) {
        rover = succ ? succ : free_listp;
    }

    PRED(bp) = SUCC(bp) = NULL;
}

void *mm_malloc(size_t size) {
    if (size == 0) return NULL;

    size_t asize = MAX(ALIGN(size + DSIZE), MINBLK);

    void *bp = find_fit(asize);
    if (bp != NULL) {
        place(bp, asize);
        return bp;
    }

    size_t words = (asize + (WSIZE - 1)) / WSIZE;
    bp = extend_heap(words);
    if (bp == NULL) return NULL;

    place(bp, asize);
    return bp;
}

static void *find_fit(size_t asize) {
    void *bp;

    if (!free_listp) return NULL;
    if (rover == NULL) rover = free_listp;

    void *start = rover;

    for (bp = start; bp != NULL; bp = SUCC(bp)) {
        if (GET_SIZE(HDRP(bp)) >= asize) {
            return bp;
        }
    }
    for (bp = free_listp; bp != start; bp = SUCC(bp)) {
        if (GET_SIZE(HDRP(bp)) >= asize) {
            return bp;
        }
    }

    return NULL;
}
static void place(void *bp, size_t asize) {
    size_t csize = GET_SIZE(HDRP(bp));
    void *succ_before = SUCC(bp);

    remove_free_block(bp);

    if (csize - asize >= MINBLK) {
        PUT(HDRP(bp), PACK(asize, 1));
        PUT(FTRP(bp), PACK(asize, 1));

        void *nbp = NEXT_BLKP(bp);
        PUT(HDRP(nbp), PACK(csize - asize, 0));
        PUT(FTRP(nbp), PACK(csize - asize, 0));
        insert_free_block(nbp);

        rover = nbp;
    } else {
        PUT(HDRP(bp), PACK(csize, 1));
        PUT(FTRP(bp), PACK(csize, 1));

        rover = succ_before ? succ_before : free_listp;
    }
}

void mm_free(void *ptr) {
    size_t size = GET_SIZE(HDRP(ptr));

    PUT(HDRP(ptr), PACK(size, 0));
    PUT(FTRP(ptr), PACK(size, 0));
    coalesce(ptr);
}
static void *coalesce(void *bp) {
    size_t prev_alloc = GET_ALLOC(FTRP(PREV_BLKP(bp)));
    size_t next_alloc = GET_ALLOC(HDRP(NEXT_BLKP(bp)));
    size_t size = GET_SIZE(HDRP(bp));

    if (prev_alloc && next_alloc) {
        insert_free_block(bp);

        if (!rover) rover = bp;

        return bp;
    } else if (prev_alloc && !next_alloc) {
        void *nb = NEXT_BLKP(bp);
        remove_free_block(nb);

        size += GET_SIZE(HDRP(nb));

        PUT(HDRP(bp), PACK(size, 0));
        PUT(FTRP(bp), PACK(size, 0));

        if (rover == nb) rover = bp;
        insert_free_block(bp);

        return bp;
    } else if (!prev_alloc && next_alloc) {
        void *pb = PREV_BLKP(bp);
        remove_free_block(pb);

        size += GET_SIZE(HDRP(pb));

        PUT(FTRP(bp), PACK(size, 0));
        PUT(HDRP(pb), PACK(size, 0));

        if (rover == pb) rover = pb;
        bp = pb;
        insert_free_block(bp);

        return bp;
    } else {
        void *pb = PREV_BLKP(bp);
        void *nb = NEXT_BLKP(bp);

        remove_free_block(pb);
        remove_free_block(nb);

        size += GET_SIZE(HDRP(pb)) + GET_SIZE(HDRP(nb));
        PUT(HDRP(pb), PACK(size, 0));
        PUT(FTRP(nb), PACK(size, 0));

        if (rover == pb || rover == nb) rover = pb;
        bp = pb;

        insert_free_block(bp);
        return bp;
    }
}

void *mm_realloc(void *ptr, size_t size) {
    if (ptr == NULL) return mm_malloc(size);

    if (size == 0) {
        mm_free(ptr);

        return NULL;
    }

    size_t new_asize = MAX(ALIGN(size + DSIZE), MINBLK);

    size_t oldsize     = GET_SIZE(HDRP(ptr));
    size_t old_payload = oldsize - DSIZE;

    if (new_asize <= oldsize) {
        size_t remain = oldsize - new_asize;

        if (remain >= MINBLK) {
            PUT(HDRP(ptr), PACK(new_asize, 1));
            PUT(FTRP(ptr), PACK(new_asize, 1));

            void *nbp = NEXT_BLKP(ptr);

            PUT(HDRP(nbp), PACK(remain, 0));
            PUT(FTRP(nbp), PACK(remain, 0));
            coalesce(nbp);
        }
        return ptr;
    }

    void *next = NEXT_BLKP(ptr);
    size_t next_alloc = GET_ALLOC(HDRP(next));

    if (!next_alloc) {
        size_t next_size = GET_SIZE(HDRP(next));

        if (oldsize + next_size >= new_asize) {
            remove_free_block(next);
            size_t merged = oldsize + next_size;

            PUT(HDRP(ptr), PACK(merged, 1));
            PUT(FTRP(ptr), PACK(merged, 1));

            return ptr;
        }
    }
    if (GET_SIZE(HDRP(next)) == 0) {
        size_t need = new_asize - oldsize;
        size_t words = (need + (WSIZE - 1)) / WSIZE;

        if (extend_heap(words) != NULL) {
            next = NEXT_BLKP(ptr);

            if (!GET_ALLOC(HDRP(next))) {
                size_t next_size2 = GET_SIZE(HDRP(next));

                if (oldsize + next_size2 >= new_asize) {
                    remove_free_block(next);
                    size_t merged2 = oldsize + next_size2;

                    PUT(HDRP(ptr), PACK(merged2, 1));
                    PUT(FTRP(ptr), PACK(merged2, 1));

                    return ptr;
                }
            }
        }
    }

    void *newptr = mm_malloc(size);
    if (newptr == NULL) return NULL;

    size_t copySize = (size < old_payload) ? size : old_payload;

    memcpy(newptr, ptr, copySize);
    mm_free(ptr);

    return newptr;
}