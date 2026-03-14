#include <fs/elf.h>
#include <types.h>
#include <string.h>

bool elf_verify(void *buffer)
{
    if (!buffer)
        return false;

    struct elf_ehdr_prefix *ehdr = (struct elf_ehdr_prefix *)buffer;
    if (ehdr->e_ident[EI_MAG0] != '\x7f' || ehdr->e_ident[EI_MAG1] != 'E' || 
        ehdr->e_ident[EI_MAG2] != 'L' || ehdr->e_ident[EI_MAG3] != 'F')
        return false;
    
    if (ehdr->e_ident[EI_CLASS] != ELFDATA2LSB)
        return false;
    
    if (ehdr->e_ident[EI_VERSION] != EV_CURRENT)
        return false;
    
    if (ehdr->e_machine != EM_X86_64)
        return false;

    if (ehdr->e_type != ET_EXEC && ehdr->e_type != ET_DYN)
        return false;

    if (ehdr->e_ident[EI_CLASS] == ELFCLASS64) {
        struct elf64_ehdr *ehdr64 = (struct elf64_ehdr *)buffer;
        if (ehdr64->e_phoff == 0 || ehdr64->e_phnum == 0 || ehdr64->e_entry == 0)
            return false;

        if (ehdr64->e_phentsize != sizeof(struct elf64_phdr))
            return false;

        for (int i = 0; i < ehdr64->e_phnum; i++) {
            if (phdr64[i].p_type != PT_LOAD)
                continue;

            if (phdr64[i].p_paddr == 0)
                return false;

            if (phdr64[i].p_memsz < phdr64[i].p_filesz)
                return false;
        }
    } else if (ehdr->e_ident[EI_CLASS] == ELFCLASS32) {
        struct elf32_ehdr *ehdr32 = (struct elf32_ehdr *)buffer;
        if (ehdr32->e_phoff == 0 || ehdr32->e_phnum == 0 || ehdr32->e_entry == 0)
            return false;

        if (ehdr32->e_phentsize != sizeof(struct elf32_phdr))
            return false;

        struct elf32_phdr *phdr32 = (struct elf32_phdr *)((u8)buffer + ehdr32->e_phoff);
        for (int i = 0; i < ehdr32->e_phnum; i++) {
            if (phdr32[i].p_type != PT_LOAD)
                continue;

            if (phdr32[i].p_paddr == 0)
                return false;

            if (phdr32[i].p_memsz < phdr32[i].p_filesz)
                return false;
        }
    } else
        return false;

    return true;
}

int elf_load(void *buffer, void **entry)
{
    if (!elf_verify(buffer) || !entry)
        return ERROR_INVALID_PARAM;

    struct elf_ehdr_prefix *ehdr = (struct elf_ehdr_prefix *)buffer;

    if (ehdr->e_ident[EI_CLASS] == ELFCLASS64) {
        struct elf64_ehdr *ehdr64 = (struct elf64_ehdr *)buffer;
        struct elf64_phdr *phdr64 = (struct elf64_phdr *)((u8)buffer + ehdr64->e_phoff);
        for (int i = 0; i < ehdr64->e_phnum; i++) {
            if (phdr64[i].p_type != PT_LOAD)
                continue;
            memcpy((void *)phdr64[i].p_paddr, (u8 *)buffer + phdr64[i].p_offset);
            memset((u8 *)phdr64[i].p_paddr + phdr64[i].p_filesz, 0, phdr64[i].p_memsz - phdr64[i].p_filesz);
        }
        *entry = ehdr64->e_entry;
    } else if (ehdr->e_ident[EI_CLASS] == ELFCLASS32) {
        struct elf32_ehdr *ehdr32 = (struct elf32_ehdr *)buffer;
        struct elf64_phdr *phdr32 = (struct elf32_phdr *)((u8)buffer + ehdr32->e_phoff);
        for (int i = 0; i < ehdr32->e_phnum; i++) {
            if (phdr32[i].p_type != PT_LOAD)
                continue;
            memcpy((void *)phdr32[i].p_paddr, (u8 *)buffer + phdr32[i].p_offset);
            memset((u8 *)phdr32[i].p_paddr + phdr32[i].p_filesz, 0, phdr32[i].p_memsz - phdr32[i].p_filesz);
        }
        *entry = ehdr32->e_entry;
    }

    return 0;
}