#include "memoryManager.h"

// Set memory map limit
#define MEMORY_MAP_LIMIT 50

// Memory map array in virtual address
const unsigned int* MEMORY_MAP_LENGTH_LOCATION = (unsigned int*)0xC0005FFB;
const unsigned int* MEMORY_MAP_LOCATION = (unsigned int*)0xC0006000;

// Virtual to physical address conversion macro
#define V2P(addr) ((unsigned int)(addr) - 0xC0000000)
#define P2V(addr) ((unsigned int)(addr) + 0xC0000000)

// Struct to store every entry in the memory map
struct MemoryMapEntry
{
    unsigned long long baseAddress;
    unsigned long long length;
    unsigned int type;
    unsigned int extendedAttributes;
} __attribute__((packed));


// Keep track of the current memory map
static struct MemoryMapEntry memoryMap[MEMORY_MAP_LIMIT];

// Used for the memory available
#define PAGE_SIZE 4096
#define MAXIMUM_MEMORY_PAGES (1024 * 1024)

// Keep track of what memory is available
static unsigned char memoryAvailable[MAXIMUM_MEMORY_PAGES / 8 + 1];

/* printMemoryMap:
 * Prints the memory map, this will help with debugging
 * */
static void printMemoryMap()
{
    unsigned int length = *MEMORY_MAP_LENGTH_LOCATION;
    unsigned int i = 0;
    for(i = 0; i < length; i++)
    {
        struct MemoryMapEntry current = memoryMap[i];

        logDebug("Index: %d", i);
        logDebug("Base: %d", current.baseAddress);
        logDebug("Length: %d", current.length);
        logDebug("Type: %d", current.type);
    }
}

/* sortMemoryMap:
 * Sorts the memory map according to the base address
 * */
static void sortMemoryMap()
{
    unsigned int length = *MEMORY_MAP_LENGTH_LOCATION;
    unsigned int i = 0, j = 0;

    // Bubble sort the memory map
    for(i = 0; i < length - 1; i++)
    {
        for(j = 0; j < length - i - 1; j++)
        {
            if(memoryMap[j].baseAddress > memoryMap[j + 1].baseAddress)
            {
                struct MemoryMapEntry temp = memoryMap[j];
                memoryMap[j] = memoryMap[j + 1];
                memoryMap[j + 1] = temp;
            }
        }
    }
}

/* processMemoryMap
 * Processes the memory map and removes duplicates
 * */
static void processMemoryMap()
{
    unsigned int length = *MEMORY_MAP_LENGTH_LOCATION;
    unsigned int i = 0;

    // Correct type for everything
    for(i = 0; i < length; i++)
    {
        if(memoryMap[i].type != 1)
        {
            // Everything invalid counts as 2
            memoryMap[i].type = 2;
        }
    }

    // Overlapping entries
    for(i = 0; i < length - 1; i++)
    {
        unsigned int next = memoryMap[i].baseAddress + memoryMap[i].length;

        // Overlapping entries
        if(next > memoryMap[i + 1].baseAddress)
        {
            // Check which one of the entries is more restrictive
            if(memoryMap[i].type < memoryMap[i + 1].type)
            {
                // Set the whole region as restrictive
                memoryMap[i].length = memoryMap[i + 1].baseAddress - memoryMap[i].baseAddress;
            }
            else
            {
                memoryMap[i + 1].baseAddress = next;
            }
        }
    }
}

/* initializeMemoryMap:
 * Initializes the memory map
 * */
static void initializeMemoryMap()
{
    unsigned int length = *MEMORY_MAP_LENGTH_LOCATION;

    memcpy((void*)memoryMap, (void*)MEMORY_MAP_LOCATION, sizeof(struct MemoryMapEntry) * length);

    // Sort the current memory map
    sortMemoryMap();
    logDebug("Sorted memory map");

    // Process the memory map
    processMemoryMap();
    logDebug("Fully processed memory map");
}



/* initializeMemoryAvailable:
 * Updates the memoryAvailable array to the PC specs
 *
 * @param kernel_physical_end The address that marks the end of the kernel
 * */
static void initializeMemoryAvailable(unsigned int kernel_physical_end)
{
    unsigned int length = *MEMORY_MAP_LENGTH_LOCATION;
    unsigned int i = 0, j = 0;

    // Set everything to used
    memset(memoryAvailable, 0, sizeof(memoryAvailable));

    // Set all the free memory regions using the memory map
    for(i = 0; i < length; i++)
    {
        // Skip if it does not free the memory
        if(memoryMap[i].type != 1)
        {
            continue;
        }

        // Calculate the amount of pages needed
        unsigned int pages = (unsigned int)memoryMap[i].length / PAGE_SIZE;
        unsigned int base = (unsigned int)memoryMap[i].baseAddress;

        // Make sure the base aligns with the pages
        if(base % PAGE_SIZE)
        {
            base = base & ~0xFFF; // Align the base
            base += PAGE_SIZE; // Make sure to not use restricted addresses
        }

        unsigned int basePageIndex = base / PAGE_SIZE; // Calculate the index of the base, in the page indexes

        // Free the pages in the memory
        for(j = 0; j < pages; j++)
        {
            memoryFreePage(basePageIndex + j);
        }
    }

    logDebug("Set free regions in memory manager");

    // Set kernel pages as used
    unsigned int kernelPages = kernel_physical_end / PAGE_SIZE + 1;

    for(i = 0; i < kernelPages; i++)
    {
        memoryAvailable[i / 8] &= ~(1 << (i % 8)); // Set as used
    }

    // Reserve lower memory (0-1MB) as used
    for(i = 0; i < 256; i++) { // 256 pages = 1MB
        memoryAvailable[i / 8] &= ~(1 << (i % 8)); // Set as used
    }

    // Reserve bootloader page tables
    memoryAvailable[0x9000 / PAGE_SIZE / 8] &= ~(1 << ((0x9000 / PAGE_SIZE) % 8));
    memoryAvailable[0x10000 / PAGE_SIZE / 8] &= ~(1 << ((0x10000 / PAGE_SIZE) % 8));
    memoryAvailable[0x11000 / PAGE_SIZE / 8] &= ~(1 << ((0x11000 / PAGE_SIZE) % 8));

    logDebug("Set kernel as used pages in the memory manager");
}


void memoryFreePage(unsigned int index)
{
    unsigned int arrayIndex = index / 8; // Find the index of this page in the memoryAvailable array
    unsigned int bitIndex = index % 8;  // Find the specific bit within the byte

    // Mark the page as free by setting the bit to 1
    memoryAvailable[arrayIndex] |= (1 << bitIndex);
}

void memoryFree(void* ptr)
{
    // Convert virtual to physical for page calculation
    unsigned int phys = (unsigned int)ptr;
    if(phys >= 0xC0000000) {
        phys = V2P(phys);
    }
    memoryFreePage(phys / PAGE_SIZE);
}


void* memoryAllocate()
{
    unsigned int i = 0, j = 0;
    unsigned int allMemory = MAXIMUM_MEMORY_PAGES / 8 + 1;

    for(i = 0; i < allMemory; i++)
    {
        if(!memoryAvailable[i]) // If there is no free page in this byte
        {
            continue;
        }

        for(j = 0; j < 8; j++)
        {
            if(memoryAvailable[i] & (1 << j)) // If this bit is 1, its free
            {
                memoryAvailable[i] &= ~(1 << j); // Mark as used
                return (void*)((i * 8 + j) * PAGE_SIZE); // Return physical address
            }
        }
    }
    return 0;
}

void memoryInitialize(unsigned int kernel_physical_end)
{
    // Log the memory information
    logDebug("Memory Map Length: %d", *MEMORY_MAP_LENGTH_LOCATION);
    logDebug("Kernel Physical End: 0x%d", kernel_physical_end);

    // Initializing memory map
    initializeMemoryMap();

    // After initializing the memory map we can use it to
    // update our used memory array
    initializeMemoryAvailable(kernel_physical_end);

    logDebug("Memory manager initialized");
}
