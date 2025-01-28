#ifndef STRING_H
#define STRING_H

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

#endif
