#ifndef MEMORY_MANAGER_H 
#define MEMORY_MANAGER_H

#include "../logger.h"
#include "../file_system/helper.h"


/* memoryInitialize:
 * Function that will initalize the memory manager
 * */
void memoryInitialize();


/* memoryFreePage:
 * Frees a wanted page from the memoryAvailable array
 *
 * @param index The index of the wanted page to free
 * */
void memoryFreePage(unsigned int index);


/* memoryFree:
 * Frees a wanted ptr from the memoryAvailable array
 *
 * @param ptr A pointer to the allocated memory
 * */
void memoryFree(void* ptr);


/* memoryAllocate
 * Allocates memory
 *
 * @return Pointer to the physical address of the allocated memory
 * */
void* memoryAllocate();

#endif
