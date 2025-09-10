#ifndef MEMORY_H
#define MEMORY_H


/* memset:
 * Will set a certain block of memory to any wanted value
 *
 * @param ptr The initiale pointer that the funciton will set
 * @param value The value to set everything
 * @param num The amount of times to set
 * @return Pointer to the start
 * */
void* memset(void* ptr, int value, unsigned int num);

/* memcpy:
 * Copies value from the source to the destination
 *
 * @param dest The destination to paste the values
 * @param src The source to take from
 * @param num The amount of bytes to copy
 * @return Pointer to the start
 * */
void* memcpy(void* dest, const void* src, unsigned int num);

#endif
