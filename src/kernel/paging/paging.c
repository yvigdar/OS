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
#define KERNEL_VIRT_BASE 0xC0000000
#define KERNEL_MAX_PAGES 256
#define PT_ENTRIES 1024

// Virtual to physical address conversion
#define V2P(addr) ((unsigned int)(addr) - KERNEL_VIRT_BASE)
#define P2V(addr) ((unsigned int)(addr) + KERNEL_VIRT_BASE)

// Page directory and table entry types
typedef unsigned int PageDirectoryEntry;
typedef unsigned int PageTableEntry;

// Get the current page directory from bootloader
static PageDirectoryEntry* bootPageDirectory = (PageDirectoryEntry*)0x9000;

// Kernel page directory (will be allocated)
static PageDirectoryEntry* pageDirectory;

// Array of page tables (one for each directory entry)
static PageTableEntry* pageTables[KERNEL_MAX_PAGES];

void pagingInitialize(unsigned int kernel_physical_end)
{
    unsigned int i, j;
    unsigned int kernelAligned = kernel_physical_end;

    // Print some debug info
    logDebug("Initializing paging system");

    // Make sure kernel_physical_end is page-aligned
    if(kernelAligned % PAGE_SIZE) {
        kernelAligned = (kernelAligned & ~(PAGE_SIZE - 1)) + PAGE_SIZE;
    }

    // More reliable approach to debugging with simple messages:
    logDebug("Kernel physical end");
    logDebug("Kernel aligned end");

    // Use the existing page directory from bootloader
    // We've already got paging enabled, we just need to extend it
    pageDirectory = (PageDirectoryEntry*)P2V((unsigned int)bootPageDirectory);

    logDebug("Using bootloader page directory");

    // Calculate how many pages the kernel is using
    unsigned int kernelPages = (kernelAligned / PAGE_SIZE);
    logDebug("Kernel pages counted");

    // Allocate page tables for kernel space as needed
    for(i = 0; i < KERNEL_MAX_PAGES; i++) {
        // Check if we need this page table
        unsigned int pdIndex = (KERNEL_VIRT_BASE >> 22) + i;

        // Skip if this directory entry is already set up
        if(pageDirectory[pdIndex] & PAGE_PRESENT) {
            // Get the existing page table
            pageTables[i] = (PageTableEntry*)P2V(pageDirectory[pdIndex] & ~0xFFF);
            continue;
        }

        // Allocate a new page table (physical memory)
        void* newTable = memoryAllocate();
        if(!newTable) {
            logDebug("Failed to allocate page table");
            break;
        }

        // Clear the new page table
        memset((void*)P2V((unsigned int)newTable), 0, PAGE_SIZE);

        // Set up the page directory entry
        pageDirectory[pdIndex] = ((unsigned int)newTable) | PAGE_PRESENT | PAGE_WRITE;

        // Store the virtual address of the page table
        pageTables[i] = (PageTableEntry*)P2V((unsigned int)newTable);
    }

    logDebug("Initialized paging structure");
}

unsigned int pagingGetPhysicalAddress(unsigned int virtualAddress)
{
    unsigned int pdIndex = virtualAddress >> 22;
    unsigned int ptIndex = (virtualAddress >> 12) & 0x3FF;
    unsigned int offset = virtualAddress & 0xFFF;

    // Ensure page directory is valid
    if(!pageDirectory) return 0;

    // Check if page directory entry is present
    if(!(pageDirectory[pdIndex] & PAGE_PRESENT)) {
        return 0;
    }

    // Get page table (convert from physical to virtual)
    PageTableEntry* pt = (PageTableEntry*)P2V(pageDirectory[pdIndex] & ~0xFFF);

    // Check if page table entry is present
    if(!(pt[ptIndex] & PAGE_PRESENT)) {
        return 0;
    }

    // Return physical address
    return (pt[ptIndex] & ~0xFFF) | offset;
}

void* allocateKernel()
{
    unsigned int i, j;

    // Loop through kernel page tables
    for(i = 0; i < KERNEL_MAX_PAGES; i++) {
        if(!pageTables[i]) continue;

        for(j = 0; j < PT_ENTRIES; j++) {
            if(!(pageTables[i][j] & PAGE_PRESENT)) {
                // Found a free entry
                void* physPage = memoryAllocate();
                if(!physPage) {
                    logDebug("Failed to allocate physical memory for kernel");
                    return 0;
                }

                // Mark page as present and writable
                pageTables[i][j] = ((unsigned int)physPage) | PAGE_PRESENT | PAGE_WRITE;

                // Calculate virtual address
                unsigned int virtAddr = KERNEL_VIRT_BASE + (i * PT_ENTRIES + j) * PAGE_SIZE;

                // Clear the page
                memset((void*)virtAddr, 0, PAGE_SIZE);

                // Return virtual address
                return (void*)virtAddr;
            }
        }
    }

    logDebug("No free kernel pages available");
    return 0;
}

void* allocateUser()
{
    unsigned int i, j;

    // Loop through user page directories (below kernel space)
    for(i = 0; i < (KERNEL_VIRT_BASE >> 22); i++) {
        // If page directory entry is not present, create it
        if(!(pageDirectory[i] & PAGE_PRESENT)) {
            // Allocate a new page table
            void* newTable = memoryAllocate();
            if(!newTable) {
                logDebug("Failed to allocate page table for user space");
                return 0;
            }

            // Clear the new page table
            memset((void*)P2V((unsigned int)newTable), 0, PAGE_SIZE);

            // Set the page directory entry
            pageDirectory[i] = ((unsigned int)newTable) | PAGE_PRESENT | PAGE_WRITE | PAGE_USER;
        }

        // Get page table (convert physical to virtual)
        PageTableEntry* pt = (PageTableEntry*)P2V(pageDirectory[i] & ~0xFFF);

        // Find free page in table
        for(j = 0; j < PT_ENTRIES; j++) {
            if(!(pt[j] & PAGE_PRESENT)) {
                // Found a free entry
                void* physPage = memoryAllocate();
                if(!physPage) {
                    logDebug("Failed to allocate physical memory for user");
                    return 0;
                }

                // Mark page as present, writable, and user-accessible
                pt[j] = ((unsigned int)physPage) | PAGE_PRESENT | PAGE_WRITE | PAGE_USER;

                // Calculate virtual address
                unsigned int virtAddr = (i * PT_ENTRIES + j) * PAGE_SIZE;

                // Clear the page (need to map it temporarily to kernel space to access)
                // One approach is to use an existing temporary mapping
                unsigned int tempVirt = P2V((unsigned int)physPage);
                memset((void*)tempVirt, 0, PAGE_SIZE);

                logDebug("User page allocated");

                // Return virtual address
                return (void*)virtAddr;
            }
        }
    }

    logDebug("No free user pages available");
    return 0;
}

void free(unsigned int addr)
{
    unsigned int physAddr = pagingGetPhysicalAddress(addr);
    if(physAddr) {
        // Unmap from page table
        unsigned int pdIndex = addr >> 22;
        unsigned int ptIndex = (addr >> 12) & 0x3FF;

        // Get page table
        PageTableEntry* pt = (PageTableEntry*)P2V(pageDirectory[pdIndex] & ~0xFFF);

        // Mark as not present
        pt[ptIndex] = 0;

        // Invalidate TLB entry
        invalidate_tlb();

        // Free the physical memory
        memoryFree((void*)physAddr);

        logDebug("Freed page");
    } else {
        logDebug("Attempted to free non-mapped address");
    }
}

