#ifndef PAGING_H
#define PAGING_H

#include "../logger.h"
#include "../file_system/helper.h"
#include "memoryManager.h"

// External paging functions
// Functions with descriptions defined in paging.s
extern void __attribute__((cdecl)) enable_paging(void);
extern void __attribute__((cdecl)) load_page_directory(unsigned int pageDirectoryAddress);
extern void __attribute__((cdecl)) invalidate_tlb(void);

/* pagingInitialize:
 * Initialize the paging mechanism
 *
 * */
void pagingInitialize();

// void pagingMap(unsigned int virtualAddress, unsigned int physicalAddress, unsigned int flags);
// void pagingUnmap(unsigned int virtualAddress);

unsigned int pagingGetPhysicalAddress(unsigned int virtualAddress);

// void invalidatePage(unsigned int virtualAddress);

void* allocateUser();
void* allocateKernel();

void free_page(unsigned int);

#endif
