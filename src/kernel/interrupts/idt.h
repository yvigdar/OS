#ifndef IDT_H
#define IDT_H

#include "idtLoader.h"
#include "pic.h"
#include "../logger.h"

#define IDT_SIZE 256

// Struct that will store an entry in the IDT
typedef struct
{
    unsigned short offsetLow;
    unsigned short segmentSelector;
    unsigned char zero;
    unsigned char flags;
    unsigned short offsetHigh;
} __attribute__((packed)) IDTEntry;

// Struct that will contain the data for when we load the IDT
struct IDTR
{
    unsigned short limit;   // IDT Size
    IDTEntry* base;         // Address of the IDT
} __attribute__((packed));

/* idtSetEntry:
 * Function that will set an interrupt in the IDT with some default config options
 *
 * @param num The interrupt number you want to modify
 * @param offset The offset of the function from the code segment
 * @return The created IDT entry
 * */
void idtSetEntry(unsigned int num, unsigned int offset);

/* idtInitialize:
 * Initialize the IDT with all the interrupts and load it into the CPU
 * */
void idtInitialize();

/* Interrupt functions */
extern void __attribute__((cdecl)) interruptHandler0();
extern void __attribute__((cdecl)) interruptHandler1();
extern void __attribute__((cdecl)) interruptHandler2();
extern void __attribute__((cdecl)) interruptHandler3();
extern void __attribute__((cdecl)) interruptHandler4();
extern void __attribute__((cdecl)) interruptHandler5();
extern void __attribute__((cdecl)) interruptHandler6();
extern void __attribute__((cdecl)) interruptHandler7();
extern void __attribute__((cdecl)) interruptHandler8();
extern void __attribute__((cdecl)) interruptHandler9();
extern void __attribute__((cdecl)) interruptHandler10();
extern void __attribute__((cdecl)) interruptHandler11();
extern void __attribute__((cdecl)) interruptHandler12();
extern void __attribute__((cdecl)) interruptHandler13();
extern void __attribute__((cdecl)) interruptHandler14();
extern void __attribute__((cdecl)) interruptHandler15();
extern void __attribute__((cdecl)) interruptHandler16();
extern void __attribute__((cdecl)) interruptHandler17();
extern void __attribute__((cdecl)) interruptHandler18();
extern void __attribute__((cdecl)) interruptHandler19();
extern void __attribute__((cdecl)) interruptHandler20();
extern void __attribute__((cdecl)) interruptHandler21();
extern void __attribute__((cdecl)) interruptHandler22();
extern void __attribute__((cdecl)) interruptHandler23();
extern void __attribute__((cdecl)) interruptHandler24();
extern void __attribute__((cdecl)) interruptHandler25();
extern void __attribute__((cdecl)) interruptHandler26();
extern void __attribute__((cdecl)) interruptHandler27();
extern void __attribute__((cdecl)) interruptHandler28();
extern void __attribute__((cdecl)) interruptHandler29();
extern void __attribute__((cdecl)) interruptHandler30();
extern void __attribute__((cdecl)) interruptHandler31();
extern void __attribute__((cdecl)) interruptHandler32();
extern void __attribute__((cdecl)) interruptHandler33();
extern void __attribute__((cdecl)) interruptHandler34();
extern void __attribute__((cdecl)) interruptHandler35();
extern void __attribute__((cdecl)) interruptHandler36();
extern void __attribute__((cdecl)) interruptHandler37();
extern void __attribute__((cdecl)) interruptHandler38();
extern void __attribute__((cdecl)) interruptHandler39();
extern void __attribute__((cdecl)) interruptHandler40();
extern void __attribute__((cdecl)) interruptHandler41();
extern void __attribute__((cdecl)) interruptHandler42();
extern void __attribute__((cdecl)) interruptHandler43();
extern void __attribute__((cdecl)) interruptHandler44();
extern void __attribute__((cdecl)) interruptHandler45();
extern void __attribute__((cdecl)) interruptHandler46();
extern void __attribute__((cdecl)) interruptHandler47();
extern void __attribute__((cdecl)) interruptHandler128();

#endif

