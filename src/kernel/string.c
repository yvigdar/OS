#include "string.h"


unsigned int strlen(const char* str)
{
    unsigned int i = 0;

    // Loop until \0
    while(str[i++] != '\0')
    {}

    return i - 1;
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
