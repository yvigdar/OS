#include "cmd.h"

// Main function
int run() {
    char cmd_buffer[CMD_BUFFER_SIZE];
    char* argv[ARG_MAX];
    int argc;
    int running = 1;

    printf("Simple Command Shell\n");
    printf("Type 'help' for available commands\n\n");

    while (running) {
        // Print prompt
        printf(PROMPT);

        // Read command
        int len = readline(cmd_buffer, CMD_BUFFER_SIZE - 1);
        if (len <= 0) {
            continue;
        }
        // Parse command
        parse_command(cmd_buffer, argv, &argc);
        // Skip if empty command
        if (argc == 0) {
            continue;
        }

        // Handle built-in commands
        if (strcmp(argv[0], "exit") == 0) {
            running = 0;
        } else if (strcmp(argv[0], "help") == 0) {
            cmd_help(argc, argv);
        }  else if (strcmp(argv[0], "cat") == 0) {
            cmd_cat(argc, argv);
        } else if (strcmp(argv[0], "mkdir") == 0) {
            cmd_mkdir(argc, argv);
        } else if (strcmp(argv[0], "touch") == 0) {
            cmd_touch(argc, argv);
        } else if (strcmp(argv[0], "rm") == 0) {
            cmd_rm(argc, argv);
        } else if (strcmp(argv[0], "info") == 0) {
            cmd_info(argc, argv);
        } else if (strcmp(argv[0], "echo") == 0) {
            cmd_echo(argc, argv);
        } else if (strcmp(argv[0], "clear") == 0) {
            cmd_clear(argc, argv);
        } else {
            // Try to execute as a program
            int ret = exec(argv[0], argv);
            if (ret < 0) {
                printf("Unknown command: ");
                printf(argv[0]);
                printf("\nType 'help' for available commands\n");
            } else {
                printf("Program exited with code: %d\n", ret);
            }
        }
    }

    printf("Exiting shell...\n");
    return 0;
}

// Parse command into arguments
void parse_command(char* cmd, char* argv[], int* argc) {
    *argc = 0;
    char* token = strtok(cmd, " \t\n");

    while (token != NULL && *argc < ARG_MAX - 1) {
        argv[(*argc)++] = token;
        token = strtok(NULL, " \t\n");
    }

    argv[*argc] = NULL;  // NULL terminate the argument list
}

// Display help information
int cmd_help(int argc, char* argv[]) {
    printf("Available commands:\n");
    printf("  help              - Display this help message\n");
    printf("  cat <file>        - Display file contents\n");
    printf("  mkdir <dir>       - Create a directory\n");
    printf("  touch <file>      - Create an empty file\n");
    printf("  rm <file/dir>     - Remove a file or directory\n");
    printf("  info              - Display system information\n");
    printf("  echo <text>       - Display text\n");
    printf("  clear             - Clear the screen\n");
    printf("  exit              - Exit the shell\n");
    return 0;
}

// Display file contents
int cmd_cat(int argc, char* argv[]) {
    if (argc < 2) {
        print_error("Usage: cat <file>\n");
        return -1;
    }

    const char* filename = argv[1];
    int fd = open(filename, O_READ);
    if (fd < 0) {
        print_error("Failed to open file\n");
        return -1;
    }

    // Get file size with stat
    FileStat_api stat_buf;
    if (stat(filename, &stat_buf) < 0) {
        print_error("Failed to get file information\n");
        close(fd);
        return -1;
    }

    // Use static buffer instead of malloc
    static char buffer[MAX_FILE_SIZE];

    // Check if file is too large for our static buffer
    if (stat_buf.size >= MAX_FILE_SIZE) {
        print_error("File too large to display\n");
        close(fd);
        return -1;
    }

    // Read file contents
    int bytes_read = read(fd, buffer, stat_buf.size);
    close(fd);

    if (bytes_read < 0) {
        print_error("Failed to read file\n");
        return -1;
    }

    // Null-terminate and print
    buffer[bytes_read] = '\0';
    printf("\n");
    printf(buffer);
    return 0;
}

// Create a directory
int cmd_mkdir(int argc, char* argv[]) {
    if (argc < 2) {
        print_error("Usage: mkdir <directory>\n");
        return -1;
    }

    if (create(argv[1], DIR_TYPE) < 0) {
        print_error("Failed to create directory\n");
        return -1;
    }

    return 0;
}

// Create an empty file
int cmd_touch(int argc, char* argv[]) {
    if (argc < 2) {
        print_error("Usage: touch <file>\n");
        return -1;
    }

    if (create(argv[1], FILE_TYPE) < 0) {
        print_error("Failed to create file\n");
        return -1;
    }

    return 0;
}

// Remove a file or directory
int cmd_rm(int argc, char* argv[]) {
    if (argc < 2) {
        print_error("Usage: rm <file/directory>\n");
        return -1;
    }

    if (delete(argv[1]) < 0) {
        print_error("Failed to delete file or directory\n");
        return -1;
    }

    return 0;
}

// Display system information
int cmd_info(int argc, char* argv[]) {
    char sysname[32];
    uint32_t free_mem;
    char buffer[1024];
    // Get system name
    if (getinfo(1, sysname, sizeof(sysname)) > 0) {
        printf(sysname);
        printf("\n");
    } else {
        printf("System: Unknown\n");
    }

    // Get free memory
    if (getinfo(2, &free_mem, sizeof(free_mem)) > 0) {
        intToString(free_mem, buffer, 1024);
        printf(buffer);
        printf("\n");
    } else {
        printf("Free memory: Unknown\n");
    }

    return 0;
}

// Echo text to console
int cmd_echo(int argc, char* argv[]) {
    for (int i = 1; i < argc; i++) {
        printf(argv[i]);
        if (i < argc - 1) {
            printf(" ");
        }
    }
    printf("\n");
    return 0;
}

// Clear the screen
int cmd_clear(int argc, char* argv[]) {
    clear();
    return 0;
}

// Print error message
void print_error(const char* msg) {
    printf(msg);
}

