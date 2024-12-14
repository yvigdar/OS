
// Kernel main
void kmain()
{
    // Testing print
    volatile unsigned char *video_memory = (volatile unsigned char*)0xb8000;
    const char* hello = "Hello from C!\0";

    video_memory[0] = hello[1];
    video_memory[1] = 0x0F;

    for(int i = 0; hello[i] != 0; i++)
    {
        video_memory[i * 2] = hello[i];        // Character
        video_memory[i * 2 + 1] = 0x0F;        // Light gray on black
    }
}