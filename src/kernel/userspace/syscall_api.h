#ifndef SYSCALL_API_H
#define SYSCALL_API_H

#include "../file_system/helper.h"

// System call numbers (must match with syscall.h)
#define SYS_WRITE       1
#define SYS_READ        2
#define SYS_OPEN        3
#define SYS_CLOSE       4
#define SYS_CREATE      5
#define SYS_DELETE      6
#define SYS_GETKEY      7
#define SYS_EXEC        8
#define SYS_EXIT        9
#define SYS_TIME        10
#define SYS_MKDIR       11
#define SYS_READDIR     12
#define SYS_GETINFO     13

// Device IDs for write/read
#define STDOUT          1  // Console (framebuffer)
#define STDERR          1  // Same as stdout for now
#define SERIAL          2  // Serial port
#define STDIN           1  // Keyboard

// File type constants
#define FILE_TYPE       0
#define DIR_TYPE        1

// Directory entry structure (must match with syscall.h)
typedef struct {
    char name[256];
    uint32_t size;
    uint8_t attributes;
} DirEntry_t;

// Syscall invocation function
static inline int syscall(int num, int arg1, int arg2, int arg3, int arg4) {
    int ret;
    __asm__ volatile(
        "int $0x80"
        : "=a" (ret)
        : "a" (num), "b" (arg1), "c" (arg2), "d" (arg3), "S" (arg4)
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

// Get system time
static inline uint32_t time(void) {
    return syscall(SYS_TIME, 0, 0, 0, 0);
}

// Create a directory
static inline int mkdir(const char* path) {
    return syscall(SYS_MKDIR, (int)path, 0, 0, 0);
}

// Read directory entries
static inline int readdir(const char* path, DirEntry_t* entries, int count) {
    return syscall(SYS_READDIR, (int)path, (int)entries, count, 0);
}

// Get system information
static inline int getinfo(int info_type, void* buf, int bufsize) {
    return syscall(SYS_GETINFO, info_type, (int)buf, bufsize, 0);
}

// Convenience print function
static inline int printf(const char* format, ...) {
    return write(STDOUT, format, strlen(format));
}

#endif // SYSCALL_API_H
