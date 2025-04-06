#include "heap.h"

/* Define alignment type to force blocks to align on worst-case boundary */
typedef long Align;

/* Block header structure */
union header {
    struct {
        union header *ptr;  /* Next block if on free list */
        unsigned int size;  /* Size of this block in units */
    } s;
    Align x;  /* Force alignment of blocks */
};

typedef union header Header;

/* Minimum allocation units to request from the system */
#define NALLOC 1024

/* Base of empty list to get started */
static Header base;

/* Start of free list */
static Header *freep = NULL;

/* Flag to indicate if heap is initialized */
static int heapInitialized = 0;

/**
 * Request more memory from the system
 *
 * @param nu Number of Header units to allocate
 * @return Pointer to the new block, or NULL if allocation fails
 */
static Header *morecore(unsigned int nu)
{
    void *vp;
    Header *up;

    logDebug("morecore: Start");

    /* Get one page */
    vp = allocateKernel();
    if (vp == NULL) {
        logDebug("morecore: allocateKernel failed");
        return NULL;
    }

    /* Set up header */
    up = (Header *)vp;
    up->s.size = 4096 / sizeof(Header);

    /* Add directly to free list instead of using kfree */
    up->s.ptr = freep->s.ptr;
    freep->s.ptr = up;

    logDebug("morecore: Added to free list directly");
    return freep;
}

/**
 * Initialize the heap management system
 */
void heapInitialize()
{
    if (heapInitialized)
        return;

    /* Initialize the base of the free list */
    base.s.ptr = &base;
    base.s.size = 0;
    freep = &base;

    logDebug("Heap management initialized");
    heapInitialized = 1;
    logInfo("heap initialized");
}

/**
 * Allocates memory of the specified size
 *
 * @param nbytes Size of the memory block to allocate in bytes
 * @return Pointer to the allocated memory, or NULL if allocation fails
 */
void *malloc(unsigned int nbytes)
{
    Header *p, *prevp;
    unsigned int nunits;

    /* Handle zero-sized allocation */
    if (nbytes == 0)
        return NULL;

    /* Initialize heap if necessary */
    if (!heapInitialized)
        heapInitialize();

    /* Calculate size in Header units (rounded up) plus one for the header itself */
    nunits = (nbytes + sizeof(Header) - 1) / sizeof(Header) + 1;
    /* Debug output */
    logDebug("malloc: Requesting memory");

    /* Handle empty free list case */
    if ((prevp = freep) == NULL) {
        base.s.ptr = freep = prevp = &base;
        base.s.size = 0;
    }
    /* Search the free list */
    for (p = prevp->s.ptr; ; prevp = p, p = p->s.ptr) {
        /* Found a block big enough */
        if (p->s.size >= nunits) {
            /* Exactly the right size */
            if (p->s.size == nunits) {
                prevp->s.ptr = p->s.ptr;
            } else {
                /* Allocate from the end of the block */
                p->s.size -= nunits;
                p += p->s.size;
                p->s.size = nunits;
            }

            freep = prevp;
            return (void *)(p + 1);  /* Return pointer to usable space */
        }

        /* Wrapped around the free list, need to get more memory */
        if (p == freep) {
            if ((p = morecore(nunits)) == NULL) {
                logDebug("malloc: Failed to allocate memory");
                return NULL;  /* None left */
            }
        }
    }
}

/**
 * Frees previously allocated memory
 *
 * @param ap Pointer to the memory block to free
 */
void kfree(void *ap)
{
    Header *bp, *p;

    /* Invalid pointer check */
    if (ap == NULL) {
        logDebug("kfree: NULL pointer");
        return;
    }

    /* Point to block header */
    bp = (Header *)ap - 1;

    /* Validate size */
    if (bp->s.size == 0) {
        logDebug("kfree: Invalid block size");
        return;
    }

    /* Initialize heap if necessary */
    if (!heapInitialized)
        heapInitialize();

    /* Find where block goes in the free list */
    for (p = freep; !(bp > p && bp < p->s.ptr); p = p->s.ptr) {
        /* Handle cases where block is at start or end of arena */
        if (p >= p->s.ptr && (bp > p || bp < p->s.ptr))
            break;
    }

    /* Join with upper adjacent block if possible */
    if (bp + bp->s.size == p->s.ptr) {
        bp->s.size += p->s.ptr->s.size;
        bp->s.ptr = p->s.ptr->s.ptr;
    } else {
        bp->s.ptr = p->s.ptr;
    }

    /* Join with lower adjacent block if possible */
    if (p + p->s.size == bp) {
        p->s.size += bp->s.size;
        p->s.ptr = bp->s.ptr;
    } else {
        p->s.ptr = bp;
    }

    /* Reset free list pointer */
    freep = p;
}

/**
 * Allocates memory for an array of n elements of size 'size' and initializes memory to zero
 *
 * @param n Number of elements
 * @param size Size of each element in bytes
 * @return Pointer to the allocated memory, or NULL if allocation fails
 */
void *calloc(unsigned int n, unsigned int size)
{
    unsigned int nbytes;
    void *p;

    /* Overflow check - ensure n * size doesn't overflow */
    if (size != 0 && n > ~0U / size) {
        logDebug("calloc: Integer overflow in size calculation");
        return NULL;
    }

    nbytes = n * size;

    /* Allocate memory */
    p = malloc(nbytes);
    if (p == NULL)
        return NULL;

    /* Zero the memory */
    memset(p, 0, nbytes);

    return p;
}

/**
 * Adds a static or external memory block to the free list
 *
 * @param p Pointer to the memory block
 * @param n Size of the memory block in bytes
 * @return 0 on success, non-zero on failure
 */
int bfree(void *p, unsigned int n)
{
    Header *bp;

    /* Check for valid input */
    if (p == NULL || n < sizeof(Header))
        return -1;

    /* Ensure heap is initialized */
    if (!heapInitialized)
        heapInitialize();

    /* Calculate block size in Header units */
    unsigned int nunits = n / sizeof(Header);

    /* Set up header */
    bp = (Header *)p;
    bp->s.size = nunits;

    /* Add to free list */
    kfree((void *)(bp + 1));

    return 0;
}
