#include <types.h>
#include <ctype.h>

int memcmp(const void *s1, const void *s2, size_t n)
{
    const u8 *p1 = (const u8 *)s1;
    const u8 *p2 = (const u8 *)s2;

    for (; n--; p1++, p2++) {
        if (*p1 != *p2)
            return *p1 - *p2;
    }

    return 0;
}

void *memcpy(void *dest, const void *src, size_t n)
{
    u8 *d = (u8 *)dest;
    const u8 *s = (const u8 *)src;

    while (n--)
        *d++ = *s++;

    return dest;
}

void *memset(void *dest, int c, size_t n)
{
    u8 *d = (u8 *)dest;

    while (n--)
        *d++ = c;

    return dest;
}

int strcmp(const char *s1, const char *s2)
{
    while (*s1 && *s1 == *s2)
        s1++, s2++;

    return (u8)*s1 - (u8)*s2;
}

int strncmp(const char *s1, const char *s2, size_t n)
{
    if (!n)
        return 0;

    while (--n && *s1 && *s1 == *s2)
        s1++, s2++;

    return (u8)*s1 - (u8)*s2;
}

int strcasecmp(const char *s1, const char *s2)
{
    while (*s1 && tolower(*s1) == tolower(*s2))
        s1++, s2++;

    return tolower((u8)*s1) - tolower((u8)*s2);
}

int strncasecmp(const char *s1, const char *s2, size_t n)
{
    if (!n)
        return 0;

    while (--n && *s1 && tolower((u8)*s1) == tolower((u8)*s2))
        s1++, s2++;

    return tolower((u8)*s1) - tolower((u8)*s2);
}

size_t strlen(const char *s)
{
    const char *p = s;

    while (*p)
        p++;

    return p - s;
}

size_t strnlen(const char *s, size_t n)
{
    const char *p = s;

    while (n-- && *p)
        p++;

    return p - s;
}

char *strcpy(char *dest, const char *src)
{
    char *d = dest;

    while ((*d++ = *src++))
        ;

    return dest;
}

char *strncpy(char *dest, const char *src, size_t n)
{
    char *d = dest;

    while (n && (*d++ = *src++))
        n--;

    while (n--)
        *d++ = '\0';

    return dest;
}

char *strstr(const char *haystack, const char *needle)
{
    if (!*needle)
        return (char *)haystack;

    for (; *haystack; haystack++) {
        const char *a = haystack;
        const char *b = needle;
        
        while (*b && *a == *b)
            a++, b++;

        if (!*b)
            return (char *)haystack;
    }

    return NULL;
}

char *strnstr(const char *haystack, const char *needle, size_t n)
{
    if (!*needle)
        return (char *)haystack;

    for (; n && *haystack; n--, haystack++) {
        const char *a = haystack;
        const char *b = needle;
        size_t c = n;
        
        while (c-- && *b && *a == *b)
            a++, b++;

        if (!*b)
            return (char *)haystack;
    }

    return NULL;
}

char *strcasestr(const char *haystack, const char *needle)
{
    if (!*needle)
        return (char *)haystack;

    for (; *haystack; haystack++) {
        const char *a = haystack;
        const char *b = needle;
        
        while (*b && tolower(*a) == tolower(*b))
            a++, b++;

        if (!*b)
            return (char *)haystack;
    }

    return NULL;
}

char *strncasestr(const char *haystack, const char *needle, size_t n)
{
    if (!*needle)
        return (char *)haystack;

    for (; n && *haystack; n--, haystack++) {
        const char *a = haystack;
        const char *b = needle;
        size_t c = n;
        
        while (c-- && *b && tolower(*a) == tolower(*b))
            a++, b++;

        if (!*b)
            return (char *)haystack;
    }

    return NULL;
}