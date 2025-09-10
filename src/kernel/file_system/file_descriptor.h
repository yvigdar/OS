#ifndef FILE_DESCRIPTOR_H
#define FILE_DESCRIPTOR_H

#include "FAT32.h"
#include "../string.h"
#include "../memory.h"
#include "../types.h"
#include "../logger.h"

// File access modes
#define FILE_MODE_READ   0x01
#define FILE_MODE_WRITE  0x02
#define FILE_MODE_APPEND 0x04
#define FILE_MODE_CREATE 0x08

// File seek origins
#define FILE_SEEK_SET 0
#define FILE_SEEK_CUR 1
#define FILE_SEEK_END 2

// Maximum number of open files
#define MAX_OPEN_FILES 16

// File descriptor structure
typedef struct {
    BOOL in_use;                 // Whether this descriptor is in use
    char path[MAX_PATH];         // Full path to the file
    uint32_t mode;               // Access mode
    uint32_t position;           // Current position in the file
    uint32_t size;               // Current size of the file
    uint32_t first_cluster;      // First cluster of the file
    uint32_t current_cluster;    // Current cluster being accessed
    uint32_t cluster_position;   // Position within the current cluster
    uint32_t parent_cluster;     // Cluster containing the directory entry
    uint32_t entry_offset;       // Offset of directory entry within parent cluster
    FileSystem* fs;              // Reference to the filesystem
} FileDescriptor;

// Function declarations
int fd_open(FileSystem* fs, const char* path, uint32_t mode);
int fd_close(int fd);
int fd_read(int fd, void* buffer, size_t count);
int fd_write(int fd, const void* buffer, size_t count);
int fd_seek(int fd, int32_t offset, int origin);
int fd_tell(int fd);
int fd_flush(int fd);
void fd_init_system(FileSystem* fs);
void fd_cleanup_system(void);

// Helper functions
int fd_file_size(int fd);
BOOL fd_file_exists(FileSystem* fs, const char* path);
int fd_remove(FileSystem* fs, const char* path);
int fd_rename(FileSystem* fs, const char* old_path, const char* new_name);

#endif
