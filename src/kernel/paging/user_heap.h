#ifndef USER_HEAP_H
#define USER_HEAP_H

#include "paging.h"
#include "../logger.h"
#include "../memory.h"
#include "../types.h"

/**
 * Initializes the heap management system
 */
void userHeapInitialize();

/**
 * Allocates memory of the specified size
 *
 * @param nbytes Size of the memory block to allocate in bytes
 * @return Pointer to the allocated memory, or NULL if allocation fails
 */
void* umalloc(unsigned int nbytes);

/**
 * Frees previously allocated memory
 *
 * @param ap Pointer to the memory block to free
 */
void ufree(void* ap);

/**
 * Allocates memory for an array of n elements of size 'size' and initializes memory to zero
 *
 * @param n Number of elements
 * @param size Size of each element in bytes
 * @return Pointer to the allocated memory, or NULL if allocation fails
 */
void* ucalloc(unsigned int n, unsigned int size);

/**
 * Adds a static or external memory block to the free list
 *
 * @param p Pointer to the memory block
 * @param n Size of the memory block in bytes
 * @return 0 on success, non-zero on failure
 */
int ubfree(void* p, unsigned int n);

#endif /* HEAP_H */
