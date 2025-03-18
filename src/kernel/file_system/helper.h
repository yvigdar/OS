#ifndef HELPER_H
#define HELPER_H

#define CHAR_NOT_FOUND -1
/* Type definitions */
#define NULL ((void*)0)
#define true (!0)
#define false 0
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef unsigned long size_t;
typedef int int32_t;
/* Boolean type */
typedef enum {
    FALSE = 0,
    TRUE = 1
} BOOL;

/* Memory functions */
void* memset(void* dest, int c, size_t count);
void* memcpy(void* dest, const void* src, size_t count);

/* String functions */
size_t strlen(const char* str);
char* strcpy(char* dest, const char* src);
char* strncpy(char* dest, const char* src, size_t count);
int strcmp(const char* str1, const char* str2);
int _stricmp(const char* str1, const char* str2);
char* strrchr(const char* str, int c);
char* strchr(const char* str, int c);
char* strpbrk(const char* str, const char* charSet);
char* strtok(char* str, const char* delim);

/* Character functions */
int toupper(int c);
int tolower(int c);

/* Additional functions */
int strfind(const char* str, unsigned int len, char character);
unsigned char intToString(int num, char *str, int bufferSize);

#endif
