org 0x7e00
[bits 16]
start:
    cli
    mov [boot_drive], dl
    call load_kernel

    lgdt [gdt_32_descriptor]

    mov eax, cr0
    or eax, 0x01 ; Enable PE-bit in CR0 to switch to protected mode
    mov cr0, eax

    in al, 0x92
    or al, 0x02 ; Enable A20 line
    out 0x92, al

    mov ax, DATA_32_SEGMENT
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    jmp CODE_32_SEGMENT:protected_mode ; Far jump to set CS

load_kernel:
    push eax
    push esi
    push edi
    
    mov si, disk_address_packet
    mov dl, [boot_drive]
    mov ah, 0x42
    int 0x13
    jc .error
    
    pop edi
    pop esi
    pop eax
    ret

    .error:
        mov si, disk_err_msg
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

[bits 32]
protected_mode:
    call move_kernel
    call init_long_mode

move_kernel:
    push esi
    push edi
    push ecx

    mov esi, KERNE_TMP_ADDRESS
    mov edi, KERNEL_ADDRESS
    mov ecx, KERNEL_NO_SECTORS * 512
    rep movsb

    pop ecx
    pop edi
    pop esi
    ret

init_long_mode:
    ; Setup paging
    mov eax, cr0
    and eax, (1 << 31) - 1 ; Clear the 31th bit PG-bit
    mov cr0, eax

    ; Setup page tables
    mov edi, 0x1000 ; dest
    mov cr3, edi
    xor eax, eax    ; value
    mov ecx, 4096   ; count
    rep stosd

    ; PML4T - 0x1000
    ; PDPT - 0x2000
    ; PDT - 0x3000
    ; PT - 0x4000
    ; 3 - (present, readable, writable)
    mov edi, cr3
    mov dword [edi], 0x2003
    add edi, 0x1000
    mov dword [edi], 0x3003
    add edi, 0x1000
    mov dword [edi], 0x4003
    add edi, 0x1000

    ; Identity map the first 2MB
    mov ebx, 0x3
    mov ecx, 512
    .set_pte:
        mov dword [edi], ebx
        add ebx, 0x1000
        add edi, 0x8
        loop .set_pte

    ; Enable PAE-paging bit in CR4
    mov eax, cr4
    or eax, 1 << 5
    mov cr4, eax

    ; EFER MSR
    mov ecx, 0xc0000080
    rdmsr
    or eax, 1 << 8 ; Set the Long-Mode bit
    wrmsr

    ; Enable PG-paging in CR0 (now we're on extended paging mode)
    mov eax, cr0
    or eax, 1 << 31
    mov cr0, eax

    ; Initilize segment registers
    lgdt [gdt_64_descriptor]
    mov ax, DATA_SEGMENT
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    jmp CODE_SEGMENT:long_mode ; Far jump to set CS

[bits 64]
extern kmain

long_mode:
    mov rbp, 0x9C00
    mov rsp, rbp
    jmp KERNEL_ADDRESS
    jmp $


gdt_64:
    .null:
        dq 0x00

    .code:
        dw 0x00       ; limit
        dw 0x00       ; base (0-15)
        db 0x00       ; base (16-23)
        db 0b10011010 ; (present, ring 0, code segment, executable, can't be executed by lower rings, readable, cpu)
        db 0b10100000 ; (limit is multiplied by 0x1000, not 32-bit, long-mode, reserved, limit value)
        db 0x00       ; base (24-31)

    .data:
        dw 0x00       ; limit
        dw 0x00       ; base (0-15)
        db 0x00       ; base (16-23)
        db 0b10010010 ; (present, ring 0, data segment, not executable, grows up, writable, cpu)
        db 0b10000000 ; (limit is multiplied by 0x1000, not 32-bit, not long-mode, reserved, limit value)
        db 0x00       ; base (24-31)

gdt_64_descriptor:
    dw ($ - gdt_64 - 1) ; gdt size
    dd gdt_64

CODE_SEGMENT equ gdt_64.code - gdt_64
DATA_SEGMENT equ gdt_64.data - gdt_64

gdt_32:
    .null:
        dd 0x00
        dd 0x00

    .code:
        dw 0xffff     ; limit
        dw 0x00       ; base (0-15)
        db 0x00       ; base (16-23)
        db 0b10011010 ; (present, ring 0, code segment, executable, can't be executed by lower rings, readable, cpu)
        db 0b11001111 ; (limit is multiplied by 0x1000, 32-bit, not long-mode, reserved, limit value)
        db 0x00       ; base (24-31)

    .data:
        dw 0xffff     ; limit
        dw 0x00       ; base (0-15)
        db 0x00       ; base (16-23)
        db 0b10010010 ; (present, ring 0, data segment, not executable, grows up, writable, cpu)
        db 0b11001111 ; (limit is multiplied by 0x1000, 32-bit, not long-mode, reserved, limit value)
        db 0x00       ; base (24-31)

gdt_32_descriptor:
    dw ($ - gdt_32 - 1) ; gdt size
    dd gdt_32

CODE_32_SEGMENT equ gdt_32.code - gdt_32
DATA_32_SEGMENT equ gdt_32.data - gdt_32

disk_address_packet:
    .size:       db 0x10
    .reserved:   db 0x00
    .no_sectors: dw KERNEL_NO_SECTORS
    .offset:     dw KERNE_TMP_ADDRESS
    .segment:    dw KERNEL_SEGMENT
    .lba_low:    dd KERNEL_LBA
    .lba_high:   dd 0x00

boot_drive: db 0x00

disk_err_msg: db "Disk read error (AH=42h)!", 0

KERNEL_SEGMENT equ 0x0000
KERNEL_ADDRESS equ 0x100000
KERNE_TMP_ADDRESS equ 0x1000
KERNEL_LBA equ 0x03
KERNEL_NO_SECTORS equ 0x02


msg: db "Welcome to the PoC-OS! We are in Real-Mode!", 0
