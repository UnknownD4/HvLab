org 0x7c00
[bits 16]
start:
    cli
    ; Flat DS and ES (can differ sometimes between BIOSes)
    xor ax, ax
    mov ds, ax
    mov es, ax
    call load_memory_map

    ; INT 13h Extensions: Read Sectors (AH=42h)
    mov [boot_drive], dl
    mov si, disk_address_packet
    mov dl, [boot_drive]
    mov ah, 0x42
    int 0x13
    jc .error
    jmp STAGE2_SEGMENT:STAGE2_OFFSET
    
    .error:
        mov si, disk_err_msg
        call print
        jmp $

load_memory_map:
    push eax
    push ebx
    push ecx
    push edx
    push edi
    push ebp

    xor ebp, ebp ; Entry count
    xor ebx, ebx ; Continuation
    mov di, MEMORY_MAP_ADDRESS + 4
    
    .loop:
        mov edx, 0x534D4150 ; E820 MAGIC
        mov ecx, 24 ; Entry length
        mov dword [es:di + 20], 1 ; Enable the ACPI 3.x valid entry
        mov eax, 0xe820
        int 0x15   
        jc .end
        
        mov edx, 0x534D4150 ; Some BIOSes' implementations will modify EDX
        cmp eax, edx
        jne .error

        jcxz .skip

        inc ebp
        add di, 24
    
    .skip:
        test ebx, ebx
        jne .loop

    .end:
        mov [MEMORY_MAP_ADDRESS], bp
        pop ebp
        pop edi
        pop edx
        pop ecx
        pop ebx
        pop eax
        ret

    .error:   
        mov si, load_memory_map_err_msg
        call print
        jmp $     

print:
    lodsb        ; load si pointed value to al, increment si
    cmp al, 0x00
    je .end
    mov ah, 0x0e ; print character service
    int 0x10     ; screen interrupts
    jmp print
    .end:
        ret

disk_address_packet:
    .size:       db 0x10
    .reserved:   db 0x00
    .no_sectors: dw STAGE2_NO_SECTORS
    .offset:     dw STAGE2_OFFSET
    .segment:    dw STAGE2_SEGMENT
    .lba_low:    dd STAGE2_LBA
    .lba_high:   dd 0x00

boot_drive: db 0x00

disk_err_msg: db "STAGE 1: Disk read error (AH=42h)!", 0
load_memory_map_err_msg: db "STAGE 1: Load memory map error (AX=E820h)!", 0

STAGE2_SEGMENT equ 0x0000
STAGE2_OFFSET  equ 0x7e00
STAGE2_LBA equ 0x01 ; second sector (after the boot sector)
STAGE2_NO_SECTORS equ 0x02

MEMORY_MAP_ADDRESS equ 0x5000


times 510 - ($ - $$) db 0
dw 0xaa55
