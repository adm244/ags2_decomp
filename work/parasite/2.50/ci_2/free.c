void free_memory(void *ptr) {
  __asm__ __volatile__(
    "push   ebp\n\t"
    "mov    ebp,esp\n\t"
    "push   ebx\n\t"
    "mov    ecx,DWORD PTR [ebp+0x8]\n\t"
    "test   ecx,ecx\n\t"
    "je     1f\n\t"
    "lea    ebx,[ecx-0x4]\n\t"
    "cmp    BYTE PTR [ecx-0x4],0xef\n\t"
    "jne    1f\n\t"
    "movzx  edx,BYTE PTR [ecx-0x3]\n\t"
    "mov    eax,DWORD PTR [edx*4+0x21ff4c]\n\t"
    "mov    DWORD PTR [ecx-0x4],eax\n\t"
    "mov    DWORD PTR [edx*4+0x21ff4c],ebx\n\t"
    "1:\n\t"
    "mov    ebx,DWORD PTR [ebp-0x4]\n\t"
    "leave\n\t"
    "ret\n\t"
    :
    : "c" (ptr)
    : "eax", "ebx", "ecx", "edx", "memory"
  );
}
