#ifndef STRING_H
#define STRING_H

#include "types.h"

#define CHAR_NOT_FOUND -1


/* strlen:
 * Returns the size of the string
 *
 * @param str The string you want to check
 * @return Length of the string
 * */
unsigned int strlen(const char* str);


/* strfind:
 * Returns the next instance of the char given
 *
 * @param str The string to check
 * @param len The length of the string
 * @param character The character to search for
 * @return The index of the instance of the character
 * */
int strfind(const char* str, unsigned int len, char character);

/* intToString:
 * Converts an int to a string
 *
 * @param num The number to convert
 * @param buffer The buffer to store the result
 * @param bufferSize The size of the buffer
 * @return returns 1 if successful 0 if not
 * */
unsigned char intToString(int num, char* buffer, int bufferSize);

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

#endif
