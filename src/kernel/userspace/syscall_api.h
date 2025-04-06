#ifndef SYSCALL_API_H
#define SYSCALL_API_H

#include "../string.h"
#include "../memory.h"
#include "../types.h"

// System call numbers (matching syscall.h)
#define SYS_WRITE       1  // Write to output device or file
#define SYS_READ        2  // Read from input device or file
#define SYS_OPEN        3  // Open a file
#define SYS_CLOSE       4  // Close a file
#define SYS_CREATE      5  // Create a file or directory
#define SYS_DELETE      6  // Delete a file
#define SYS_GETKEY      7  // Get keyboard input
#define SYS_EXEC        8  // Execute a program
#define SYS_EXIT        9  // Exit current program
#define SYS_SEEK        10 // Seek within a file
#define SYS_TELL        11 // Get current position in file
#define SYS_STAT        12 // Get file information
#define SYS_GETINFO     13 // Get system info
#define SYS_RENAME      14 // Rename a file
#define SYS_MALLOC      15 // Allocate memory
#define SYS_FREE        16 // Free allocated memory
#define SYS_CALLOC      17 // Allocate and zero memory
#define SYS_READLINE    18 // Read a line of input until newline
#define SYS_CLEAR       19 //clear screen

// Device IDs for write/read
#define STDOUT          16  // Console (framebuffer)
#define STDERR          16  // Same as stdout for now
#define SERIAL          17  // Serial port
#define STDIN           1  // Keyboard

// File type constants
#define FILE_TYPE       0  // Regular file
#define DIR_TYPE        1  // Directory

// File open modes
#define O_READ          0x01  // Open for reading
#define O_WRITE         0x02  // Open for writing
#define O_APPEND        0x04  // Append to file
#define O_CREATE        0x08  // Create if not exists

// Seek origins
#define SEEK_SET        0    // Beginning of file
#define SEEK_CUR        1    // Current position
#define SEEK_END        2    // End of file

// File info struct for stat syscall
typedef struct {
    uint32_t size;       // Size of the file
    uint8_t attributes;  // File attributes
    uint32_t cluster;    // First cluster of the file
} FileStat_api;

// Directory entry structure (matching syscall.h)
typedef struct {
    char name[256];     // MAX_FILENAME from kernel
    uint32_t size;
    uint8_t attributes;
} DirEntry_t_api;

// Syscall invocation function
static inline int syscall(int num, int arg1, int arg2, int arg3, int arg4) {
    int ret;
    __asm__ volatile(
        "int $0x80"
        : "=b" (ret)
        : "a" (arg4), "b" (arg1), "c" (arg2), "d" (arg3), "S" (num)
        : "memory"
    );

    return ret;
}

// User-level API functions

// Write data to a device or file
static inline int write(int fd, const void* buf, size_t count) {
    return syscall(SYS_WRITE, fd, (int)buf, count, 0);
}

// Read data from a device or file
static inline int read(int fd, void* buf, size_t count) {
    return syscall(SYS_READ, fd, (int)buf, count, 0);
}

// Open a file and return file descriptor
static inline int open(const char* path, int mode) {
    return syscall(SYS_OPEN, (int)path, mode, 0, 0);
}

// Close a file descriptor
static inline int close(int fd) {
    return syscall(SYS_CLOSE, fd, 0, 0, 0);
}

// Create a file or directory
static inline int create(const char* path, int type) {
    return syscall(SYS_CREATE, (int)path, type, 0, 0);
}

// Delete a file or directory
static inline int delete(const char* path) {
    return syscall(SYS_DELETE, (int)path, 0, 0, 0);
}

// Get keyboard input (returns scan code in low byte, ASCII in high byte)
static inline int getkey(void) {
    return syscall(SYS_GETKEY, 0, 0, 0, 0);
}

// Execute a program
static inline int exec(const char* path, char* argv[]) {
    return syscall(SYS_EXEC, (int)path, (int)argv, 0, 0);
}

// Exit current program
static inline void exit(int status) {
    syscall(SYS_EXIT, status, 0, 0, 0);
    // Should not return
    while(1) {}
}

// Seek within a file
static inline int seek(int fd, int32_t offset, int origin) {
    return syscall(SYS_SEEK, fd, offset, origin, 0);
}

// Get current position in a file
static inline int tell(int fd) {
    return syscall(SYS_TELL, fd, 0, 0, 0);
}

// Get file information
static inline int stat(const char* path, FileStat_api* stat_buf) {
    return syscall(SYS_STAT, (int)path, (int)stat_buf, 0, 0);
}

// Get system information
static inline int getinfo(int info_type, void* buf, int bufsize) {
    return syscall(SYS_GETINFO, info_type, (int)buf, bufsize, 0);
}

// Rename a file
static inline int rename(const char* old_path, const char* new_name) {
    return syscall(SYS_RENAME, (int)old_path, (int)new_name, 0, 0);
}

// Allocate memory
static inline void* malloc_api(unsigned int size) {
    return (void*)syscall(SYS_MALLOC, size, 0, 0, 0);
}

// Free allocated memory
static inline void free_api(void* ptr) {
    syscall(SYS_FREE, (int)ptr, 0, 0, 0);
}

// Allocate and zero memory
static inline void* calloc_api(unsigned int num, unsigned int size) {
    return (void*)syscall(SYS_CALLOC, num, size, 0, 0);
}

// Read a line of input
static inline int readline(char* buffer, int max_length) {
    return syscall(SYS_READLINE, (int)buffer, max_length, 0, 0);
}

// Convenience print function
static inline int printf(const char* format, ...) {
    return write(STDOUT, format, strlen(format));
}

static inline int clear() {
    return syscall(SYS_CLEAR, 0, 0, 0, 0);
}

#endif // SYSCALL_API_H
