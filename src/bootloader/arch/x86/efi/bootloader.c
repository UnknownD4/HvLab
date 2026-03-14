/** @file
  bootloader - minimal UEFI bootloader built with EDK II.

  This source intentionally relies on edk2-provided headers and libraries.
**/
#include <Uefi.h>
#include <Library/UefiApplicationEntryPoint.h>
#include <Library/UefiLib.h>

// Tiny COM1 serial write (works well with QEMU -serial ...)
STATIC
VOID
SerialOut (
  IN UINT8 Byte
  )
{
#if defined(__x86_64__) || defined(__i386__)
  __asm__ __volatile__ (
    "outb %0, %1"
    :
    : "a"(Byte), "Nd"((UINT16)0x3F8)
  );
#else
  (VOID)Byte;
#endif
}

STATIC
VOID
SerialWriteAscii (
  IN CONST CHAR8 *Str
  )
{
  if (Str == NULL) {
    return;
  }
  while (*Str) {
    SerialOut((UINT8)*Str++);
  }
}

EFI_STATUS
EFIAPI
UefiMain (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  (VOID)ImageHandle;
  (VOID)SystemTable;

  Print(L"HVDEV: Hello from bootloader (EDK II build)\\r\\n");
  SerialWriteAscii("HVDEV: Hello on COM1\\r\\n");

  return EFI_SUCCESS;
}
