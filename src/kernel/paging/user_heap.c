#include "user_heap.h"

/* Define alignment type to force blocks to align on worst-case boundary */
typedef long Align;

/* Block header structure */
union user_header {
    struct {
        union user_header *ptr;  /* Next block if on free list */
        unsigned int size;       /* Size of this block in units */
    } s;
    Align x;  /* Force alignment of blocks */
};

typedef union user_header UHeader;

/* Minimum allocation units to request from the system */
#define NALLOC 1024

/* Base of empty list to get started */
static UHeader user_base;

/* Start of free list */
static UHeader *user_freep = NULL;

/* Flag to indicate if user heap is initialized */
static int userHeapInitialized = 0;

/* User memory region (For better protection, this would be mapped at a specific virtual address) */
#define USER_HEAP_START 0x30000000  /* Example address - should be configurable */
#define USER_MAX_PAGES 1024         /* Maximum pages allocated to user heap */

/**
 * Request more memory from the system for user space
 * 
 * @param nu Number of UHeader units to allocate
 * @return Pointer to the new block, or NULL if allocation fails
 */
static UHeader *user_morecore(unsigned int nu)
{
    void *vp;
    UHeader *up;
    UHeader *result = NULL;
    
    /* Get at least NALLOC units */
    if (nu < NALLOC)
        nu = NALLOC;
    
    /* Calculate how many pages we need */
    unsigned int bytes_per_unit = sizeof(UHeader);
    unsigned int bytes_needed = nu * bytes_per_unit;
    unsigned int page_size = 4096;  /* Standard page size */
    unsigned int pages_needed = (bytes_needed + page_size - 1) / page_size;
    
    /* Allocate a contiguous block to hold all pages */
    for (unsigned int i = 0; i < pages_needed; i++) {
        vp = allocateUser();
        if (vp == NULL) {
            
            /* If we've allocated some pages but not all, we should still use what we got */
            if (result != NULL) {
                return user_freep;
            }
            return NULL;
        }
        
        /* Set up header for this page */
        up = (UHeader *)vp;
        
        /* 
         * Calculate how many units fit in this page.
         * For the first page, we'll return this header to the caller.
         */
        unsigned int units_in_page = page_size / bytes_per_unit;
        
        /* Remember the first page's header */
        if (i == 0) {
            result = up;
            up->s.size = units_in_page;
        }
        
        /* Add this page to the free list */
        ufree((void *)(up + 1));
        
        /* Update the remaining units needed */
        if (nu <= units_in_page) {
            /* We've satisfied the request */
            break;
        }
        nu -= units_in_page;
    }
    
    return user_freep;
}

/**
 * Initialize the user heap management system
 */
void userHeapInitialize() 
{
    if (userHeapInitialized)
        return;
    
    /* Initialize the base of the free list */
    user_base.s.ptr = &user_base;
    user_base.s.size = 0;
    user_freep = &user_base;
    
    logDebug("User heap management initialized");
    userHeapInitialized = 1;
}

/**
 * Allocates memory of the specified size in user space
 * 
 * @param nbytes Size of the memory block to allocate in bytes
 * @return Pointer to the allocated memory, or NULL if allocation fails
 */
void *umalloc(unsigned int nbytes)
{
    UHeader *p, *prevp;
    unsigned int nunits;
    
    /* Initialize heap if necessary */
    if (!userHeapInitialized)
        userHeapInitialize();
    
    /* Calculate size in UHeader units (rounded up) plus one for the header itself */
    nunits = (nbytes + sizeof(UHeader) - 1) / sizeof(UHeader) + 1;
    
    /* Handle empty free list case */
    if ((prevp = user_freep) == NULL) {
        user_base.s.ptr = user_freep = prevp = &user_base;
        user_base.s.size = 0;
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
            
            user_freep = prevp;
            return (void *)(p + 1);  /* Return pointer to usable space */
        }
        
        /* Wrapped around the free list, need to get more memory */
        if (p == user_freep) {
            if ((p = user_morecore(nunits)) == NULL)
                return NULL;  /* None left */
        }
    }
}

/**
 * Frees previously allocated user space memory
 * 
 * @param ap Pointer to the memory block to free
 */
void ufree(void *ap)
{
    UHeader *bp, *p;
    
    /* Invalid pointer check */
    if (ap == NULL)
        return;
    
    /* Point to block header */
    bp = (UHeader *)ap - 1;
    
    /* Validate size */
    if (bp->s.size == 0) {
        logDebug("User free: Invalid block size");
        return;
    }
    
    /* Find where block goes in the free list */
    for (p = user_freep; !(bp > p && bp < p->s.ptr); p = p->s.ptr) {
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
    user_freep = p;
}

/**
 * Allocates memory for an array of n elements of size 'size' in user space
 * and initializes memory to zero
 * 
 * @param n Number of elements
 * @param size Size of each element in bytes
 * @return Pointer to the allocated memory, or NULL if allocation fails
 */
void *ucalloc(unsigned int n, unsigned int size)
{
    unsigned int nbytes = n * size;
    void *p;
    
    /* Overflow check */
    if (size != 0 && nbytes / size != n) {
        logDebug("User calloc: Integer overflow in size calculation");
        return NULL;
    }
    
    /* Allocate memory */
    p = umalloc(nbytes);
    if (p == NULL)
        return NULL;
    
    /* Zero the memory */
    memset(p, 0, nbytes);
    
    return p;
}

/**
 * Adds a static or external memory block to the user space free list
 * 
 * @param p Pointer to the memory block
 * @param n Size of the memory block in bytes
 * @return 0 on success, non-zero on failure
 */
int ubfree(void *p, unsigned int n)
{
    UHeader *bp;
    
    /* Check for valid input */
    if (p == NULL || n < sizeof(UHeader))
        return -1;
    
    /* Ensure heap is initialized */
    if (!userHeapInitialized)
        userHeapInitialize();
    
    /* Calculate block size in UHeader units */
    unsigned int nunits = n / sizeof(UHeader);
    
    /* Set up header */
    bp = (UHeader *)p;
    bp->s.size = nunits;
    
    /* Add to free list */
    ufree((void *)(bp + 1));
    
    return 0;
}
