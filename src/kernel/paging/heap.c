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
    
    /* Get at least NALLOC units */
    if (nu < NALLOC)
        nu = NALLOC;
    
    /* Allocate memory from the paging system */
    vp = allocateKernel();
    if (vp == NULL)
        return NULL;
    
    /* Set up header */
    up = (Header *)vp;
    up->s.size = nu;
    
    /* Add to the free list */
    free((void *)(up + 1));
    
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
    
    /* Initialize heap if necessary */
    if (!heapInitialized)
        heapInitialize();
    
    /* Calculate size in Header units (rounded up) plus one for the header itself */
    nunits = (nbytes + sizeof(Header) - 1) / sizeof(Header) + 1;
    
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
            if ((p = morecore(nunits)) == NULL)
                return NULL;  /* None left */
        }
    }
}

/**
 * Frees previously allocated memory
 * 
 * @param ap Pointer to the memory block to free
 */
void free(void *ap)
{
    Header *bp, *p;
    
    /* Invalid pointer check */
    if (ap == NULL)
        return;
    
    /* Point to block header */
    bp = (Header *)ap - 1;
    
    /* Validate size */
    if (bp->s.size == 0) {
        logDebug("Free: Invalid block size");
        return;
    }
    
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
    unsigned int nbytes = n * size;
    void *p;
    
    /* Overflow check */
    if (size != 0 && nbytes / size != n) {
        logDebug("Calloc: Integer overflow in size calculation");
        return NULL;
    }
    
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
    free((void *)(bp + 1));
    
    return 0;
}