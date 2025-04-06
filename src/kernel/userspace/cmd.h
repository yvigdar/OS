#ifndef CMD_H
#define CMD_H

#include "syscall_api.h"
#include "../string.h"
// Constants
#define CMD_BUFFER_SIZE 256
#define MAX_FILE_SIZE 4096
#define ARG_MAX 16
#define PROMPT "cmd> "

// Function prototypes
int run();
void parse_command(char* cmd, char* argv[], int* argc);
int cmd_help(int argc, char* argv[]);
int cmd_cat(int argc, char* argv[]);
int cmd_mkdir(int argc, char* argv[]);
int cmd_touch(int argc, char* argv[]);
int cmd_rm(int argc, char* argv[]);
int cmd_info(int argc, char* argv[]);
int cmd_echo(int argc, char* argv[]);
int cmd_clear(int argc, char* argv[]);
void print_error(const char* msg);

#endif // CMD_H
