void* memmove(void* dest, const void* src, size_t n) {
    char* d = (char*)dest;
    const char* s = (const char*)src;
    
    if (n == 0) return dest;
    
    __asm__ __volatile__(
        "cld\n\t"
        "cmp %0, %1\n\t"
        "jb 1f\n\t"
        "std\n\t"
        "add %2, %1\n\t"
        "add %2, %0\n\t"
        "dec %1\n\t"
        "dec %0\n\t"
        "rep movsb\n\t"
        "cld\n\t"
        "jmp 2f\n"
        "1:\n\t"
        "rep movsb\n"
        "2:\n\t"
        : "+D"(d), "+S"(s), "+c"(n)
        :
        : "flags"
    );
    
    return dest;
}
