#ifndef IDT_LOADER_H
#define IDT_LOADER_H

struct IDTR;

// Function that will load the IDT. Defined in idtLoader.s
extern void __attribute__((cdecl)) loadIDT(struct IDTR* idt);


#endif
