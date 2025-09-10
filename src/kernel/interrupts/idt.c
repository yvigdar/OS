#include "idt.h"

// Some default values
static const unsigned char DEFAULT_FLAGS = 0x8E;

// The IDT itself
static IDTEntry idt[IDT_SIZE];

void idtSetEntry(unsigned int num, unsigned int offset)
{
    idt[num].offsetLow = offset & 0xFFFF;
    idt[num].segmentSelector = 0x08;
    idt[num].zero = 0;
    idt[num].flags = DEFAULT_FLAGS;
    idt[num].offsetHigh = (offset >> 16) & 0xFFFF;
}

void idtInitialize()
{
    logDebug("IDT initialization called");

    // Set the IDT
    struct IDTR idtr;
    idtr.limit = sizeof(IDTEntry) * IDT_SIZE - 1;
    idtr.base = (IDTEntry*)idt;
    
    idtSetEntry(0, (unsigned int)interruptHandler0);
    idtSetEntry(1, (unsigned int)interruptHandler1);
    idtSetEntry(2, (unsigned int)interruptHandler2);
    idtSetEntry(3, (unsigned int)interruptHandler3);
    idtSetEntry(4, (unsigned int)interruptHandler4);
    idtSetEntry(5, (unsigned int)interruptHandler5);
    idtSetEntry(6, (unsigned int)interruptHandler6);
    idtSetEntry(7, (unsigned int)interruptHandler7);
    idtSetEntry(8, (unsigned int)interruptHandler8);
    idtSetEntry(9, (unsigned int)interruptHandler9);
    idtSetEntry(10, (unsigned int)interruptHandler10);
    idtSetEntry(11, (unsigned int)interruptHandler11);
    idtSetEntry(12, (unsigned int)interruptHandler12);
    idtSetEntry(13, (unsigned int)interruptHandler13);
    idtSetEntry(14, (unsigned int)interruptHandler14);
    idtSetEntry(15, (unsigned int)interruptHandler15);
    idtSetEntry(16, (unsigned int)interruptHandler16);
    idtSetEntry(17, (unsigned int)interruptHandler17);
    idtSetEntry(18, (unsigned int)interruptHandler18);
    idtSetEntry(19, (unsigned int)interruptHandler19);
    idtSetEntry(20, (unsigned int)interruptHandler20);
    idtSetEntry(21, (unsigned int)interruptHandler21);
    idtSetEntry(22, (unsigned int)interruptHandler22);
    idtSetEntry(23, (unsigned int)interruptHandler23);
    idtSetEntry(24, (unsigned int)interruptHandler24);
    idtSetEntry(25, (unsigned int)interruptHandler25);
    idtSetEntry(26, (unsigned int)interruptHandler26);
    idtSetEntry(27, (unsigned int)interruptHandler27);
    idtSetEntry(28, (unsigned int)interruptHandler28);
    idtSetEntry(29, (unsigned int)interruptHandler29);
    idtSetEntry(30, (unsigned int)interruptHandler30);
    idtSetEntry(31, (unsigned int)interruptHandler31);
    idtSetEntry(32, (unsigned int)interruptHandler32);
    idtSetEntry(33, (unsigned int)interruptHandler33);
    idtSetEntry(34, (unsigned int)interruptHandler34);
    idtSetEntry(35, (unsigned int)interruptHandler35);
    idtSetEntry(36, (unsigned int)interruptHandler36);
    idtSetEntry(37, (unsigned int)interruptHandler37);
    idtSetEntry(38, (unsigned int)interruptHandler38);
    idtSetEntry(39, (unsigned int)interruptHandler39);
    idtSetEntry(40, (unsigned int)interruptHandler40); 
    idtSetEntry(41, (unsigned int)interruptHandler41);
    idtSetEntry(42, (unsigned int)interruptHandler42);
    idtSetEntry(43, (unsigned int)interruptHandler43);
    idtSetEntry(44, (unsigned int)interruptHandler44);
    idtSetEntry(45, (unsigned int)interruptHandler45);
    idtSetEntry(46, (unsigned int)interruptHandler46);
    idtSetEntry(47, (unsigned int)interruptHandler47);
    idtSetEntry(128, (unsigned int)interruptHandler128);

    logDebug("IDT values set");

    // Load the IDT
    loadIDT(&idtr);

    logDebug("Loaded IDT");


    // Initialize the PIC
    picInitialize();

    logDebug("PIC Initialized");
    
    // Set up PIC masks
    pic1SetMasks(0xFD);
    pic2SetMasks(0xFF);
}

