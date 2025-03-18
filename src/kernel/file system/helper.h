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
void* memset(void* dest, int c, size_t count) {
    unsigned char* ptr = (unsigned char*)dest;
    while (count-- > 0) {
        *ptr++ = (unsigned char)c;
    }
    return dest;
}

void* memcpy(void* dest, const void* src, size_t count) {
    unsigned char* d = (unsigned char*)dest;
    const unsigned char* s = (const unsigned char*)src;
    while (count-- > 0) {
        *d++ = *s++;
    }
    return dest;
}

/* String functions */
size_t strlen(const char* str) {
    const char* s = str;
    while (*s) {
        s++;
    }
    return s - str;
}

char* strcpy(char* dest, const char* src) {
    char* d = dest;
    while ((*d++ = *src++));
    return dest;
}

char* strncpy(char* dest, const char* src, size_t count) {
    char* d = dest;
    while (count > 0 && (*d++ = *src++)) {
        count--;
    }
    while (count-- > 0) {
        *d++ = '\0';
    }
    return dest;
}

int strcmp(const char* str1, const char* str2) {
    while (*str1 && (*str1 == *str2)) {
        str1++;
        str2++;
    }
    return *(unsigned char*)str1 - *(unsigned char*)str2;
}

int _stricmp(const char* str1, const char* str2) {
    unsigned char c1, c2;
    do {
        c1 = *str1++;
        c2 = *str2++;
        /* Convert to lowercase */
        if (c1 >= 'A' && c1 <= 'Z') c1 += 32;
        if (c2 >= 'A' && c2 <= 'Z') c2 += 32;
    } while (c1 && c1 == c2);
    
    return c1 - c2;
}

char* strrchr(const char* str, int c) {
    const char* found = 0;
    while (*str) {
        if (*str == (char)c) {
            found = str;
        }
        str++;
    }
    return (char*)found;
}

char* strchr(const char* str, int c) {
    while (*str && *str != (char)c) {
        str++;
    }
    return (*str == (char)c) ? (char*)str : 0;
}

char* strpbrk(const char* str, const char* charSet) {
    while (*str) {
        const char* c = charSet;
        while (*c) {
            if (*str == *c++) {
                return (char*)str;
            }
        }
        str++;
    }
    return 0;
}

/* Tokenization state */
static char* _strtok_next = 0;

char* strtok(char* str, const char* delim) {
    char* token;

    if (str) {
        _strtok_next = str;
    } else if (!_strtok_next) {
        return 0;
    }

    /* Skip leading delimiters */
    while (*_strtok_next && strchr(delim, *_strtok_next)) {
        _strtok_next++;
    }

    if (!*_strtok_next) {
        return 0;
    }

    /* Find the end of the token */
    token = _strtok_next;
    while (*_strtok_next && !strchr(delim, *_strtok_next)) {
        _strtok_next++;
    }

    if (*_strtok_next) {
        *_strtok_next = '\0';
        _strtok_next++;
    }

    return token;
}

/* Character functions */
int toupper(int c) {
    if (c >= 'a' && c <= 'z') {
        return c - 32;
    }
    return c;
}

int tolower(int c) {
    if (c >= 'A' && c <= 'Z') {
        return c + 32;
    }
    return c;
}

int strfind(const char* str, unsigned int len, char character)
{
    for(unsigned int i = 0; i < len; i++)
    {
        if(str[i] == character)
        {
            return i;
        }
    }

    return CHAR_NOT_FOUND;
}

unsigned char intToString(int num, char *str, int bufferSize)
{
    // Early check for buffer size of at least 1 for null terminator
    if (bufferSize < 2) return 0;

    // Handle special case of zero
    if (num == 0)
    {
        str[0] = '0';
        str[1] = '\0';
        return 1;
    }

    int pos = 0;
    int isNegative = 0;

    // Handle negative numbers
    if (num < 0)
    {
        isNegative = 1;
        num = -num;
        str[pos++] = '-';
    }

    // Find position of first digit
    int temp = num;
    while (temp > 0)
    {
        pos++;
        temp /= 10;
    }

    // Make sure there is enough space
    if(pos >= bufferSize || (isNegative && pos + 1 >= bufferSize)) return 0;


    // Add null terminator
    str[pos] = '\0';
    pos--;

    // Fill in digits from right to left
    while (num > 0)
    {
        str[pos--] = (num % 10) + '0';
        num /= 10;
    }

    return 1;
}

#endif
