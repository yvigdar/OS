#include "paging.h"

// Page size
#define PAGE_SIZE 4096
#define PAGE_ALIGN __attribute__((aligned(PAGE_SIZE)))

// Paging configurations
#define PAGE_PRESENT 1
#define PAGE_WRITE 2
#define PAGE_USER 4
#define PAGE_WRITETHROUGH 8
#define PAGE_NOCACHE 16
#define PAGE_ACCESSED 32
#define PAGE_DIRTY 64
#define PAGE_1MB 128
#define PAGE_GLOBAL 256

// Entry counts
#define PD_ENTRIES 1024
#define KERNEL_MAX_PAGES 256
#define PT_ENTRIES 1024

// Page directory and table entry types
typedef unsigned int PageDirectoryEntry;
typedef unsigned int PageTableEntry;

// Kernel page directory
static PageDirectoryEntry pageDirectory[PD_ENTRIES] PAGE_ALIGN;

// Array of page tables (one for each directory entry)
static PageTableEntry pageTables[KERNEL_MAX_PAGES][PT_ENTRIES] PAGE_ALIGN;


void pagingInitialize(unsigned int kernel_physical_end)
{
    unsigned int i, j;
    unsigned int kernelAligned = kernel_physical_end;

    // Initialize page tables and directories
    memset(pageDirectory, 0, sizeof(pageDirectory));
    memset(pageTables, 0, sizeof(pageTables));

    if(kernelAligned % PAGE_SIZE) // Check if it needs alignment
    {
        kernelAligned = kernelAligned & ~(PAGE_SIZE - 1) + PAGE_SIZE; // Align the kernel to 4096
    }

    /* Initialize page directory entries */
    for(i = PD_ENTRIES - KERNEL_MAX_PAGES; i < PD_ENTRIES; i++)
    {
        pageDirectory[i] = ((unsigned int)&pageTables[i - KERNEL_MAX_PAGES * 3] - 0xC0000000) | PAGE_PRESENT | PAGE_WRITE;
    }

    // Map kernel pages from virtual to physical addresses
    for(i = 0; i < KERNEL_MAX_PAGES; i++)
    {
        for (j = 0; j < PT_ENTRIES; j++)
        {
            unsigned int pageAddress = (i * PT_ENTRIES + j) * PAGE_SIZE;
            if (pageAddress >= kernel_physical_end)
            {
                break;
            }

            pageTables[i][j] = pageAddress | PAGE_PRESENT | PAGE_WRITE;
        }
    }
    

    logDebug("Initialized page directory");
    
    // Load page table
    load_page_directory((unsigned int)&(pageDirectory[0]) - 0xC0000000);
    logDebug("Loaded page directory");

    // Enable paging
    //enable_paging();
    //logDebug("Enabled paging");
}


unsigned int pagingGetPhysicalAddress(unsigned int virtualAddress)
{
    unsigned int pdIndex = virtualAddress >> 22;
    unsigned int ptIndex = (virtualAddress >> 12) & 0x3FF;
    unsigned int offset = virtualAddress & 0xFFF;
    
    // Check if page directory entry is present
    if (!(pageDirectory[pdIndex] & PAGE_PRESENT))
    {
        return 0;
    }
    
    // Get page table
    unsigned int* pt = (unsigned int*)(pageDirectory[pdIndex] & ~0xFFF);
    
    // Check if page table entry is present
    if (!(pt[ptIndex] & PAGE_PRESENT))
    {
        return 0;
    }
    
    /* Return physical address */
    return (pt[ptIndex] & ~0xFFF) | offset;
}

void* allocateKernel()
{
    unsigned int i, j;
    unsigned int allPages = KERNEL_MAX_PAGES * PT_ENTRIES;
    
    // Loop through all the kernel page tables
    for (i = 0; i < KERNEL_MAX_PAGES; i++)
    {
        for (j = 0; j < PT_ENTRIES; j++)
        {
            if (!(pageTables[i][j] & PAGE_PRESENT)) // Check if page is free
            {
                unsigned int physicalPage = (unsigned int)memoryAllocate(); // Allocate a physical page
                if (!physicalPage)
                {
                    logDebug("No free physical memory for kernel allocation");
                    return 0;
                }

                pageTables[i][j] = physicalPage | PAGE_PRESENT | PAGE_WRITE; // Mark as used

                unsigned int virtualAddress = (i * PT_ENTRIES + j) * PAGE_SIZE;
                
                return (void*)virtualAddress; // Return virtual address
            }
        }
    }

    return 0; // No free space found
}

void* allocateUser()
{
    unsigned int i, j;

    for (i = 0; i < (PD_ENTRIES - KERNEL_MAX_PAGES); i++)
    {
        if (!(pageDirectory[i] & PAGE_PRESENT)) // Check if page directory entry is present
        {
            unsigned int newMemoryPage = (unsigned int)memoryAllocate();
            if(!newMemoryPage)
            {
                logDebug("No free physical memory for user allocation");
                return 0;
            }
            pageDirectory[i] = newMemoryPage | PAGE_PRESENT | PAGE_WRITE | PAGE_USER;
            memset((void*)(pageDirectory[i] & ~0xFFF), 0, PAGE_SIZE); // Clear the new page table
        }

        PageTableEntry* userPageTable = (PageTableEntry*)(pageDirectory[i] & ~0xFFF);

        for (j = 0; j < PT_ENTRIES; j++)
        {
            if (!(userPageTable[j] & PAGE_PRESENT)) // Check if page is free
            {
                unsigned int physicalPage = (unsigned int)memoryAllocate(); // Allocate a physical page
                if (!physicalPage)
                {
                    logDebug("No free physical memory for user allocation");
                    return 0;
                }

                userPageTable[j] = physicalPage | PAGE_PRESENT | PAGE_WRITE | PAGE_USER;

                unsigned int virtualAddress = (i * PT_ENTRIES + j) * PAGE_SIZE;
                logDebug("User page allocated at VA: %x -> PA: %x", virtualAddress, physicalPage);

                return (void*)virtualAddress; // Return virtual address
            }
        }
    }
    return 0; // No free space found
}


void free_page(unsigned int addr)
{
    memoryFree((void*)pagingGetPhysicalAddress(addr));
}
