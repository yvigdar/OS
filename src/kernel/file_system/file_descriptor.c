#include "file_descriptor.h"

// Global array of file descriptors
static FileDescriptor file_descriptors[MAX_OPEN_FILES];
static FileSystem* fs_instance;

// Initialize the file descriptor system
void fd_init_system(FileSystem* fs) {
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        file_descriptors[i].in_use = 0;
    }
    fs_instance = fs;
}

// Clean up the file descriptor system
void fd_cleanup_system(void) {
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (file_descriptors[i].mode) {
            fd_close(i);
        }
    }
}

// Find a free file descriptor slot
static int find_free_fd() {
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (file_descriptors[i].mode == 0) {
            return i;
        }
    }
    return -1; // No free descriptors
}

// Move to a specific cluster and position within a file
static BOOL fd_seek_to_position(FileDescriptor* fd, uint32_t position) {
    if (position > fd->size && !(fd->mode & (FILE_MODE_WRITE | FILE_MODE_APPEND))) {
        return FALSE;
    }

    uint32_t cluster_size = fd->fs->boot_sector_cache.sectors_per_cluster * SECTOR_SIZE;
    uint32_t target_cluster_index = position / cluster_size;

    // If we're seeking to exactly the end of the file and it's a write operation,
    // we may need to allocate a new cluster
    if (position == fd->size && position > 0 && position % cluster_size == 0 &&
        (fd->mode & (FILE_MODE_WRITE | FILE_MODE_APPEND))) {
        // We're at exactly the end of a cluster
        uint32_t last_cluster = fd->first_cluster;
    uint32_t cluster_count = 0;

    // Find the last cluster
    while (last_cluster < EOC_MARKER && cluster_count < target_cluster_index) {
        last_cluster = get_next_cluster(fd->fs, last_cluster);
        cluster_count++;
    }

    if (last_cluster < EOC_MARKER) {
        // We found the last cluster, check if it's the final one we need
        if (cluster_count == target_cluster_index) {
            fd->current_cluster = last_cluster;
            fd->cluster_position = position % cluster_size;
            return TRUE;
        }
    }

    // We need to allocate a new cluster
    return FALSE;
        }

        // Handle empty files specially
        if (fd->first_cluster == 0) {
            if (position == 0) {
                fd->current_cluster = 0;
                fd->cluster_position = 0;
                return TRUE;
            }
            return FALSE;
        }

        // Start from the first cluster
        fd->current_cluster = fd->first_cluster;
        uint32_t current_cluster_index = 0;

        // Navigate to the target cluster
        while (current_cluster_index < target_cluster_index) {
            uint32_t next_cluster = get_next_cluster(fd->fs, fd->current_cluster);
            if (next_cluster >= EOC_MARKER) {
                // End of cluster chain reached before target position
                if (fd->mode & (FILE_MODE_WRITE | FILE_MODE_APPEND)) {
                    // For write operations, we'll allocate a new cluster when needed
                    return FALSE;
                } else {
                    // For read operations, we can't go beyond the end of file
                    return FALSE;
                }
            }
            fd->current_cluster = next_cluster;
            current_cluster_index++;
        }

        fd->cluster_position = position % cluster_size;
        return TRUE;
}

// Open a file and return a file descriptor
int fd_open(FileSystem* fs, const char* path, uint32_t mode) {
    // Find a free file descriptor
    int fd_index = find_free_fd();
    if (fd_index < 0) {
        return -1; // No free descriptors
    }

    FileDescriptor* fd = &file_descriptors[fd_index];
    DirEntry entry;
    uint32_t parent_cluster;
    uint32_t entry_offset;
    BOOL file_exists = find_directory_entry(fs, path, &entry, &parent_cluster, &entry_offset);

    // Handle file creation if needed
    if (!file_exists) {
        if (!(mode & FILE_MODE_CREATE)) {
            return -1; // File doesn't exist and not in create mode
        }

        // Parse the path to get directory and filename
        char directory[MAX_PATH];
        char filename[MAX_FILENAME];
        if (!parse_path(path, directory, filename)) {
            return -1;
        }

        // Create the file
        if (!create_file(fs, directory, filename)) {
            return -1;
        }

        // Now the file exists, get its entry
        if (!find_directory_entry(fs, path, &entry, &parent_cluster, &entry_offset)) {
            return -1;
        }
    }

    // Check if it's a directory
    if (entry.attributes & 0x10) {
        return -1; // Cannot open directories as files
    }

    // Initialize the file descriptor
    fd->in_use = 1;
    strcpy(fd->path, path);
    fd->mode = mode;
    fd->position = (mode & FILE_MODE_APPEND) ? entry.file_size : 0;
    fd->size = entry.file_size;
    fd->first_cluster = ((uint32_t)entry.first_cluster_high << 16) | entry.first_cluster_low;
    fd->fs = fs;
    fd->parent_cluster = parent_cluster;
    fd->entry_offset = entry_offset;

    // If the file is empty but we're going to write to it, allocate the first cluster
    if (fd->first_cluster == 0 && (mode & (FILE_MODE_WRITE | FILE_MODE_APPEND))) {
        fd->first_cluster = allocate_cluster(fs);
        if (fd->first_cluster == 0) {
            fd->in_use = 0;
            return -1;
        }

        // Update the directory entry
        char buffer[SECTOR_SIZE];
        uint32_t sector = cluster_to_sector(fs, parent_cluster) + (entry_offset / SECTOR_SIZE);
        uint32_t offset = entry_offset % SECTOR_SIZE;
        read_sector(fs, sector, buffer);

        DirEntry* dir_entry = (DirEntry*)(buffer + offset);
        dir_entry->first_cluster_high = fd->first_cluster >> 16;
        dir_entry->first_cluster_low = fd->first_cluster & 0xFFFF;
        write_sector(fs, sector, buffer);
    }

    fd->current_cluster = fd->first_cluster;
    fd->cluster_position = 0;

    // Position at the end for append mode
    if (mode & FILE_MODE_APPEND) {
        fd_seek_to_position(fd, fd->size);
    }
    return fd_index;
}

// Close a file descriptor
int fd_close(int fd) {
    if (fd < 0 || fd >= MAX_OPEN_FILES || !file_descriptors[fd].mode) {
        return -1;
    }

    // Flush any pending changes
    fd_flush(fd);

    // Mark as no longer in use
    file_descriptors[fd].in_use = 0;
    return 0;
}

// Get file size
int fd_file_size(int fd) {
    if (fd < 0 || fd >= MAX_OPEN_FILES || !file_descriptors[fd].mode) {
        return -1;
    }

    return file_descriptors[fd].size;
}

// Check if a file exists
BOOL fd_file_exists(FileSystem* fs, const char* path) {
    DirEntry entry;
    uint32_t parent_cluster;
    uint32_t entry_offset;

    return find_directory_entry(fs, path, &entry, &parent_cluster, &entry_offset);
}

// Remove a file
int fd_remove(FileSystem* fs, const char* path) {
    // Check if file is currently open by any descriptor
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (file_descriptors[i].in_use && strcmp(file_descriptors[i].path, path) == 0) {
            return -1; // Cannot remove an open file
        }
    }

    return delete_file(fs, path) ? 0 : -1;
}

// Rename a file
int fd_rename(FileSystem* fs, const char* old_path, const char* new_name) {
    // Check if file is currently open by any descriptor
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (file_descriptors[i].in_use && strcmp(file_descriptors[i].path, old_path) == 0) {
            return -1; // Cannot rename an open file
        }
    }

    return rename_file(fs, old_path, new_name) ? 0 : -1;
}

// Read from a file
int fd_read(int fd, void* buffer, size_t count) {
    if (fd < 0 || fd >= MAX_OPEN_FILES || !file_descriptors[fd].mode) {
        return -1;
    }

    FileDescriptor* file = &file_descriptors[fd];

    // Check if file is opened for reading
    if (!(file->mode & FILE_MODE_READ)) {
        return -1;
    }

    // Adjust count if it would read past the end of file
    if (file->position + count > file->size) {
        count = file->size - file->position;
    }
    if (count == 0) {
        return 0; // Nothing to read
    }

    // Seek to the current position if needed
    if (!fd_seek_to_position(file, file->position)) {
        return -1;
    }

    uint8_t* buf_ptr = (uint8_t*)buffer;
    size_t bytes_read = 0;
    uint32_t cluster_size = file->fs->boot_sector_cache.sectors_per_cluster * SECTOR_SIZE;
    char sector_buffer[SECTOR_SIZE];

    while (bytes_read < count) {
        // Calculate current sector
        uint32_t current_sector = cluster_to_sector(file->fs, file->current_cluster) +
        (file->cluster_position / SECTOR_SIZE);
        uint32_t sector_offset = file->cluster_position % SECTOR_SIZE;

        // Read the sector
        read_sector(file->fs, current_sector, sector_buffer);

        // Determine how many bytes to copy from this sector
        uint32_t bytes_to_copy = SECTOR_SIZE - sector_offset;
        if (bytes_to_copy > (count - bytes_read)) {
            bytes_to_copy = count - bytes_read;
        }

        // Copy data from sector buffer to user buffer
        memcpy(buf_ptr, sector_buffer + sector_offset, bytes_to_copy);

        buf_ptr += bytes_to_copy;
        bytes_read += bytes_to_copy;
        file->position += bytes_to_copy;
        file->cluster_position += bytes_to_copy;

        // Check if we need to move to the next cluster
        if (file->cluster_position >= cluster_size && bytes_read < count) {
            file->current_cluster = get_next_cluster(file->fs, file->current_cluster);
            if (file->current_cluster >= EOC_MARKER) {
                break; // End of cluster chain
            }
            file->cluster_position = 0;
        }
    }

    return bytes_read;
}

// Write to a file
int fd_write(int fd, const void* buffer, size_t count) {
    if (fd < 0 || fd >= MAX_OPEN_FILES || !file_descriptors[fd].mode) {
        return -1;
    }

    FileDescriptor* file = &file_descriptors[fd];

    // Check if file is opened for writing
    if (!(file->mode & (FILE_MODE_WRITE | FILE_MODE_APPEND))) {
        return -1;
    }

    if (count == 0) {
        return 0; // Nothing to write
    }

    // Special case: empty file
    if (file->first_cluster == 0) {
        file->first_cluster = allocate_cluster(file->fs);
        if (file->first_cluster == 0) {
            return -1; // Failed to allocate cluster
        }
        file->current_cluster = file->first_cluster;
        file->cluster_position = 0;

        // Update the directory entry with the new first cluster
        char buffer[SECTOR_SIZE];
        uint32_t sector = cluster_to_sector(file->fs, file->parent_cluster) + (file->entry_offset / SECTOR_SIZE);
        uint32_t offset = file->entry_offset % SECTOR_SIZE;
        read_sector(file->fs, sector, buffer);

        DirEntry* dir_entry = (DirEntry*)(buffer + offset);
        dir_entry->first_cluster_high = file->first_cluster >> 16;
        dir_entry->first_cluster_low = file->first_cluster & 0xFFFF;
        write_sector(file->fs, sector, buffer);
    }

    // Try to seek to the current position
    if (!fd_seek_to_position(file, file->position)) {
        // Position is beyond current clusters, need to extend file
        uint32_t cluster_size = file->fs->boot_sector_cache.sectors_per_cluster * SECTOR_SIZE;
        uint32_t last_cluster = file->first_cluster;

        // Find the last cluster in the chain
        uint32_t next_cluster;
        while ((next_cluster = get_next_cluster(file->fs, last_cluster)) < EOC_MARKER) {
            last_cluster = next_cluster;
        }

        // Calculate positions
        uint32_t current_size = file->size;
        uint32_t current_position = (current_size / cluster_size) * cluster_size;

        // Fill from current size to position with zeros if needed
        if (file->position > current_size) {
            // We need to zero-fill from current_size to position
            char zero_buffer[SECTOR_SIZE] = {0};

            // Set file position to current size
            uint32_t saved_position = file->position;
            file->position = current_size;
            file->current_cluster = last_cluster;
            file->cluster_position = current_size % cluster_size;

            // Write zeros until we reach the desired position
            while (file->position < saved_position) {
                uint32_t bytes_to_write = saved_position - file->position;
                if (bytes_to_write > SECTOR_SIZE) bytes_to_write = SECTOR_SIZE;

                int result = fd_write(fd, zero_buffer, bytes_to_write);
                if (result <= 0) return -1;
            }

            // Now we should be at the right position
        } else {
            // Just need to allocate clusters to reach the position
            file->current_cluster = last_cluster;
            file->cluster_position = current_size % cluster_size;
        }
    }

    const uint8_t* buf_ptr = (const uint8_t*)buffer;
    size_t bytes_written = 0;
    uint32_t cluster_size = file->fs->boot_sector_cache.sectors_per_cluster * SECTOR_SIZE;
    char sector_buffer[SECTOR_SIZE];

    while (bytes_written < count) {
        // Calculate current sector
        uint32_t current_sector = cluster_to_sector(file->fs, file->current_cluster) +
        (file->cluster_position / SECTOR_SIZE);
        uint32_t sector_offset = file->cluster_position % SECTOR_SIZE;

        // Read existing sector content if not writing a full sector
        if (sector_offset > 0 || (count - bytes_written) < (SECTOR_SIZE - sector_offset)) {
            read_sector(file->fs, current_sector, sector_buffer);
        } else {
            memset(sector_buffer, 0, SECTOR_SIZE);
        }

        // Determine how many bytes to copy to this sector
        uint32_t bytes_to_copy = SECTOR_SIZE - sector_offset;
        if (bytes_to_copy > (count - bytes_written)) {
            bytes_to_copy = count - bytes_written;
        }

        // Copy data from user buffer to sector buffer
        memcpy(sector_buffer + sector_offset, buf_ptr, bytes_to_copy);

        // Write the sector back
        write_sector(file->fs, current_sector, sector_buffer);

        buf_ptr += bytes_to_copy;
        bytes_written += bytes_to_copy;
        file->position += bytes_to_copy;
        file->cluster_position += bytes_to_copy;

        // Update file size if necessary
        if (file->position > file->size) {
            file->size = file->position;
        }

        // Check if we need to move to the next cluster
        if (file->cluster_position >= cluster_size && bytes_written < count) {
            uint32_t next_cluster = get_next_cluster(file->fs, file->current_cluster);
            if (next_cluster >= EOC_MARKER) {
                // Allocate a new cluster
                next_cluster = allocate_cluster(file->fs);
                if (next_cluster == 0) {
                    // Update directory entry with new file size before returning
                    fd_flush(fd);
                    return bytes_written;
                }
                set_next_cluster(file->fs, file->current_cluster, next_cluster);
            }
            file->current_cluster = next_cluster;
            file->cluster_position = 0;
        }
    }

    // Update the directory entry periodically during large writes
    if (bytes_written > 0 && (file->position % (cluster_size * 4) < bytes_written)) {
        fd_flush(fd);
    }

    return bytes_written;
}

// Seek within a file
int fd_seek(int fd, int32_t offset, int origin) {
    if (fd < 0 || fd >= MAX_OPEN_FILES || !file_descriptors[fd].mode) {
        return -1;
    }

    FileDescriptor* file = &file_descriptors[fd];
    uint32_t new_position;

    // Calculate new position based on origin
    switch (origin) {
        case FILE_SEEK_SET:
            if (offset < 0) {
                return -1;  // Cannot seek before start of file
            }
            new_position = offset;
            break;
        case FILE_SEEK_CUR:
            if (offset < 0 && (uint32_t)(-offset) > file->position) {
                return -1;  // Cannot seek before start of file
            }
            new_position = file->position + offset;
            break;
        case FILE_SEEK_END:
            if (offset < 0 && (uint32_t)(-offset) > file->size) {
                return -1;  // Cannot seek before start of file
            }
            new_position = file->size + offset;
            break;
        default:
            return -1;
    }

    // Don't allow negative positions
    if (new_position > file->size && !(file->mode & (FILE_MODE_WRITE | FILE_MODE_APPEND))) {
        // For read-only files, we can't seek past the end
        return -1;
    }

    // Set the new position
    file->position = new_position;

    return 0;
}

// Get current position in the file
int fd_tell(int fd) {
    if (fd < 0 || fd >= MAX_OPEN_FILES || !file_descriptors[fd].mode) {
        return -1;
    }

    return file_descriptors[fd].position;
}

// Flush file changes to disk
int fd_flush(int fd) {
    if (fd < 0 || fd >= MAX_OPEN_FILES || !file_descriptors[fd].mode) {
        return -1;
    }

    FileDescriptor* file = &file_descriptors[fd];

    // Update directory entry with new file size and first cluster
    char buffer[SECTOR_SIZE];
    uint32_t sector = cluster_to_sector(file->fs, file->parent_cluster) + (file->entry_offset / SECTOR_SIZE);
    uint32_t offset = file->entry_offset % SECTOR_SIZE;

    read_sector(file->fs, sector, buffer);

    DirEntry* dir_entry = (DirEntry*)(buffer + offset);
    dir_entry->first_cluster_high = file->first_cluster >> 16;
    dir_entry->first_cluster_low = file->first_cluster & 0xFFFF;
    dir_entry->file_size = file->size;

    write_sector(file->fs, sector, buffer);

    return 0;
}
