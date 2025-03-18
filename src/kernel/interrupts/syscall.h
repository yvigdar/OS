#ifndef SYSCALL_H
#define SYSCALL_H

#include "pic.h"
#include "idt.h"
#include "../drivers/framebuffer.h"
#include "../drivers/serialPort.h"
#include "../drivers/keyboard.h"
#include "../logger.h"
#include "../file_system/FAT32.h"
#include "../file_system/file_descriptor.h"
#include "../paging/user_heap.h"

// System call numbers
#define SYS_WRITE       1  // Write to output device or file
#define SYS_READ        2  // Read from input device or file
#define SYS_OPEN        3  // Open a file
#define SYS_CLOSE       4  // Close a file
#define SYS_CREATE      5  // Create a file or directory
#define SYS_DELETE      6  // Delete a file
#define SYS_GETKEY      7  // Get keyboard input
#define SYS_EXEC        8  // Execute a program
#define SYS_EXIT        9  // Exit curr*ent program
#define SYS_TIME        10 // Get system time
#define SYS_SEEK        11 // Seek within a file
#define SYS_TELL        12 // Get current position in file
#define SYS_STAT        13 // Get file information
#define SYS_GETINFO     14 // Get system info
#define SYS_RENAME      15 // Rename a file
#define SYS_MALLOC      16 // Allocate memory
#define SYS_FREE        17 // Free allocated memory
#define SYS_CALLOC      18 // Allocate and zero memory
#define SYS_READLINE    19 // Read a line of input until newline

// Output device IDs for write system call
#define DEV_CONSOLE     1  // Console/framebuffer
#define DEV_SERIAL      2  // Serial port (COM1)

// Input device IDs for read system call
#define DEV_KEYBOARD    1  // Keyboard

// File type constants for create syscall
#define FILE_TYPE       0  // Regular file
#define DIR_TYPE        1  // Directory

// File info struct for stat syscall
typedef struct {
    uint32_t size;       // Size of the file
    uint8_t attributes;  // File attributes
    uint32_t cluster;    // First cluster of the file
} FileStat;

// Directory entry for readdir
typedef struct {
    char name[MAX_FILENAME];
    uint32_t size;
    uint8_t attributes;
} DirEntry_t;

// System call handler prototypes
void syscallInitialize(void);
int syscallHandler(int syscall_number, int arg1, int arg2, int arg3, int arg4);

// System call functions
int sys_write(int fd, const char* buffer, int length);
int sys_read(int fd, char* buffer, int length);
int sys_open(const char* path, int mode);
int sys_close(int fd);
int sys_create(const char* path, int type);
int sys_delete(const char* path);
int sys_getkey(void);
int sys_exec(const char* path, char* args[]);
void sys_exit(int status);
uint32_t sys_time(void);
int sys_seek(int fd, int32_t offset, int origin);
int sys_tell(int fd);
int sys_stat(const char* path, FileStat* stat);
int sys_getinfo(int info_type, void* buffer, int bufsize);
int sys_rename(const char* old_path, const char* new_name);
void* sys_malloc(unsigned int size);
void sys_free(void* ptr);
void* sys_calloc(unsigned int num, unsigned int size);
int sys_readline(char* buffer, int max_length);

#endif // SYSCALL_H
