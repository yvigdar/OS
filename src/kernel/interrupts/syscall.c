#include "syscall.h"

// Define syscall interrupt number
#define SYSCALL_INTERRUPT 0x80

// Static file system reference for file operations
static FileSystem* fs = NULL;

// Function to set up the syscall interrupt and initialize the system
void syscallInitialize(void)
{
    // The syscall interrupt (0x80) is already registered in idt.c
    // Initialize heap
    heapInitialize();
	
    // Initialize file system if it hasn't been done already
    if (!fs) {
        fs = initialize_filesystem(TRUE);  // Use physical disk
        if (!fs) {
            logError("Failed to initialize filesystem for syscalls");
        } else {
            // Initialize file descriptor system
            fd_init_system(fs);
            logDebug("Filesystem initialized for syscalls");
        }
    }
    
    logDebug("Syscall interface initialized");
}

// Main syscall handler that dispatches to the appropriate function
int syscallHandler(int syscall_number, int arg1, int arg2, int arg3, int arg4)
{
    switch (syscall_number) {
        case SYS_WRITE:
            return sys_write(arg1, (const char*)arg2, arg3);
            
        case SYS_READ:
            return sys_read(arg1, (char*)arg2, arg3);
            
        case SYS_OPEN:
            return sys_open((const char*)arg1, arg2);
            
        case SYS_CLOSE:
            return sys_close(arg1);
            
        case SYS_CREATE:
            return sys_create((const char*)arg1, arg2);
            
        case SYS_DELETE:
            return sys_delete((const char*)arg1);
            
        case SYS_GETKEY:
            return sys_getkey();
            
        case SYS_EXEC:
            return sys_exec((const char*)arg1, (char**)arg2);
            
        case SYS_EXIT:
            sys_exit(arg1);
            return 0;  // Will never return
            
        case SYS_TIME:
            return sys_time();
            
        case SYS_SEEK:
            return sys_seek(arg1, arg2, arg3);
            
        case SYS_TELL:
            return sys_tell(arg1);
            
        case SYS_STAT:
            return sys_stat((const char*)arg1, (FileStat*)arg2);
            
        case SYS_GETINFO:
            return sys_getinfo(arg1, (void*)arg2, arg3);
            
        case SYS_RENAME:
            return sys_rename((const char*)arg1, (const char*)arg2);
			
        case SYS_MALLOC:
			return (int)sys_malloc(arg1);
    
		case SYS_FREE:
			sys_free((void*)arg1);
			return 0;
    
		case SYS_CALLOC:
			return (int)sys_calloc(arg1, arg2);    
			
        default:
            logError("Unknown syscall number: %d", syscall_number);
            return -1;
    }
}

// Implementation of write syscall
int sys_write(int fd, const char* buffer, int length)
{
    if (!buffer || length <= 0) {
        return -1;
    }
    
    switch (fd) {
        case DEV_CONSOLE:
            fbPrintLen(buffer, length);
            return length;
            
        case DEV_SERIAL:
            serialPrintLen(SERIAL_COM1, buffer, length);
            return length;
            
        default:
            // Handle file writes using file descriptors
            return fd_write(fd, buffer, length);
    }
}

// Implementation of read syscall
int sys_read(int fd, char* buffer, int length)
{
    if (!buffer || length <= 0) {
        return -1;
    }
    
    switch (fd) {
        case DEV_KEYBOARD: {
            // Read a single character from keyboard
            int i = 0;
            KeyEvent event;
            
            // Wait for keyboard event with ASCII value
            while (i < length) {
                if (keyboardGetEvent(&event) && event.ascii && !event.released) {
                    buffer[i++] = event.ascii;
                }
            }
            return i;
        }
            
        default:
            // Handle file reads using file descriptors
            return fd_read(fd, buffer, length);
    }
}

// Implementation of open syscall
int sys_open(const char* path, int mode)
{
    if (!path || !fs) {
        return -1;
    }
    
    // Map the mode flags if necessary
    uint32_t fd_mode = 0;
    
    if (mode & 0x01) fd_mode |= FILE_MODE_READ;
    if (mode & 0x02) fd_mode |= FILE_MODE_WRITE;
    if (mode & 0x04) fd_mode |= FILE_MODE_APPEND;
    if (mode & 0x08) fd_mode |= FILE_MODE_CREATE;
    
    return fd_open(fs, path, fd_mode);
}

// Implementation of close syscall
int sys_close(int fd)
{
    return fd_close(fd);
}

// Implementation of create syscall
int sys_create(const char* path, int type)
{
    if (!path || !fs) {
        return -1;
    }
    
    char directory[MAX_PATH];
    char filename[MAX_FILENAME];
    
    if (!parse_path(path, directory, filename)) {
        return -1;
    }
    
    if (type == FILE_TYPE) {
        // Create a file
        return create_file(fs, directory, filename) ? 0 : -1;
    } else if (type == DIR_TYPE) {
        // Create a directory
        return create_directory(fs, directory, filename) ? 0 : -1;
    }
    
    return -1;
}

// Implementation of delete syscall
int sys_delete(const char* path)
{
    if (!path || !fs) {
        return -1;
    }
    
    return fd_remove(fs, path);
}

// Implementation of getkey syscall
int sys_getkey(void)
{
    KeyEvent event;
    
    // Wait for a key event
    while (1) {
        if (keyboardGetEvent(&event) && !event.released) {
            return event.scanCode | (event.ascii << 8);
        }
    }
}

// Implementation of exec syscall (simplified)
int sys_exec(const char* path, char* args[])
{
    // This would be a complex implementation requiring process management
    // For now, just log that exec was called
    logDebug("sys_exec called for: %s", path);
    return -1;  // Not implemented
}

// Implementation of exit syscall (simplified)
void sys_exit(int status)
{
    // This would clean up process resources
    logDebug("sys_exit called with status: %d", status);
    // In a real implementation, this might switch to another process
    // For now, just return
}

// Implementation of time syscall (simplified)
uint32_t sys_time(void)
{
    // Placeholder for real time implementation
    static uint32_t time_counter = 0;
    return time_counter++;
}

// Implementation of seek syscall
int sys_seek(int fd, int32_t offset, int origin)
{
    return fd_seek(fd, offset, origin);
}

// Implementation of tell syscall
int sys_tell(int fd)
{
    return fd_tell(fd);
}

// Implementation of stat syscall
int sys_stat(const char* path, FileStat* stat)
{
    if (!path || !stat || !fs) {
        return -1;
    }
    
    DirEntry entry;
    uint32_t parent_cluster;
    uint32_t entry_offset;
    
    if (!find_directory_entry(fs, path, &entry, &parent_cluster, &entry_offset)) {
        return -1;
    }
    
    stat->size = entry.file_size;
    stat->attributes = entry.attributes;
    stat->cluster = ((uint32_t)entry.first_cluster_high << 16) | entry.first_cluster_low;
    
    return 0;
}

// Implementation of getinfo syscall
int sys_getinfo(int info_type, void* buffer, int bufsize)
{
    // Simple system information retrieval
    if (!buffer || bufsize <= 0) {
        return -1;
    }
    
    switch (info_type) {
        case 1:  // System name
            if (bufsize >= 9) {
                const char* sysname = "MyOS v0.1";
                memcpy(buffer, sysname, 9);
                return 9;
            }
            break;
            
        case 2:  // Free memory (placeholder)
            if (bufsize >= 4) {
                uint32_t free_mem = 1024 * 1024;  // 1MB free (placeholder)
                memcpy(buffer, &free_mem, 4);
                return 4;
            }
            break;
    }
    
    return -1;
}

// Implementation of rename syscall
int sys_rename(const char* old_path, const char* new_name)
{
    if (!old_path || !new_name || !fs) {
        return -1;
    }
    
    return fd_rename(fs, old_path, new_name);
}

void* sys_malloc(unsigned int size)
{
    return umalloc(size);
}

void sys_free(void* ptr)
{
    ufree(ptr);
}

void* sys_calloc(unsigned int num, unsigned int size)
{
    return ucalloc(num, size);
}

int sys_readline(char* buffer, int max_length)
{
    if (!buffer || max_length <= 1) {
        return -1;
    }
    
    int i = 0;
    KeyEvent event;
    char ch;
    BOOL done = FALSE;
    
    // Clear the buffer
    buffer[0] = '\0';
    
    while (!done && i < max_length - 1) {  // Leave space for null terminator
        // Wait for a keypress
        while (!keyboardGetEvent(&event) || event.released) {
        }
        
        // Get the ASCII character
        ch = event.ascii;
        
        if (ch) {
            // Handle special characters
            switch (ch) {
                case '\r':
                case '\n':
                    // End of line
                    buffer[i] = '\0';
                    
                    // Echo a newline
                    sys_write(DEV_CONSOLE, "\n", 1);
                    
                    done = TRUE;
                    break;
                    
                case '\b':
                    // Backspace
                    if (i > 0) {
                        i--;
                        // Echo backspace (move cursor back, print space, move cursor back again)
                        sys_write(DEV_CONSOLE, "\b \b", 3);
                    }
                    break;
                    
                default:
                    // Regular character
                    if (i < max_length - 1) {
                        buffer[i++] = ch;
                        // Echo the character
                        sys_write(DEV_CONSOLE, &ch, 1);
                    }
                    break;
            }
        }
    }
    
    // Ensure null termination
    buffer[i] = '\0';
    
    return i;  // Return the number of characters read
}