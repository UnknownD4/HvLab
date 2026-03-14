// Minimal hypervisor stub (placeholder).
// Build and integration strategy depends on your design:
//
// Option A: Treat this as a separate stage and load it from disk.
// Option B: Convert to a blob and embed into the UEFI image.
//
// For now, this is just a "hlt loop" stub.
void hv_entry(void) 
{
    volatile char *vram = (volatile char *)0xB8000;
    const char *msg = "Hello from C in long mode!";
    int i = 0;

    while (msg[i]) {
        vram[i * 2]     = msg[i];   // char
        vram[i * 2 + 1] = 0x0F;     // attribute
        i++;
    }

    for (;;)
        ;   // hang
}