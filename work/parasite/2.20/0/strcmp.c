int strcmp(const char *s1, const char *s2) {
  __asm__ __volatile__(
    "push   ebp\n\t"
    "mov    ebp,esp\n\t"
    "mov    edx,DWORD PTR [ebp+0x8]\n\t"
    "mov    ecx,DWORD PTR [ebp+0xc]\n\t"
    "jmp    0f\n\t"
    ".p2align 2,,3\n\t"
    "0:\n\t"
    "test   al,al\n\t"
    "jne    1f\n\t"
    "xor    eax,eax\n\t"
    "leave\n\t"
    "ret\n\t"
    "1:\n\t"
    "inc    edx\n\t"
    "inc    ecx\n\t"
    "mov    al,BYTE PTR [edx]\n\t"
    "cmp    BYTE PTR [ecx],al\n\t"
    "je     -0x9\n\t"
    "movzx  edx,BYTE PTR [edx]\n\t"
    "movzx  eax,BYTE PTR [ecx]\n\t"
    "sub    edx,eax\n\t"
    "mov    eax,edx\n\t"
    "leave\n\t"
    "ret"
    : "=a"(eax)
    : "c"(s1), "d"(s2)
    : "cc", "memory"
  );
}
