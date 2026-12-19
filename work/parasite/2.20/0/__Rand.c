int __Rand(int upto) {
    int result;
    __asm__ __volatile__(
        "inc    DWORD PTR [ebp+0x8]\n\t"
        "call   0x962a8\n\t"  // unresolved external at 0x962a8
        "mov    DWORD PTR [ebp-0x4],eax\n\t"
        "mov    eax,DWORD PTR [ebp-0x4]\n\t"
        "cdq\n\t"
        "idiv   DWORD PTR [ebp+0x8]\n\t"
        "mov    ecx,edx\n\t"
        "mov    eax,ecx\n"
        : "=a"(result)
        : "a"(upto)
        : "ecx", "edx", "memory"
    );
    return result;
}
