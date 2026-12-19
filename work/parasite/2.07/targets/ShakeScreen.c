void ShakeScreen(int intensity) {
  int original_value = *(int*)0xc9b14;
  int adjusted_intensity = intensity * *(int*)0xba5c4;
  *(int*)0xc9b14 = *(int*)0xdafa4;

  int result = 0;
  int counter = 0;

  while (counter <= 0x27) {
    delay(0x32);
    if ((counter & 1) == 0) {
      /* unresolved external at 0x2384 */
      __asm__ __volatile__(
        "push 0\n\t"
        "push %0\n\t"
        "push 0\n\t"
        "push 0\n\t"
        "call 0x2384\n\t"
        "add esp, 10"
        :
        : "r" (result)
      );
    } else {
      /* unresolved external at 0x2384 */
      __asm__ __volatile__(
        "push 0\n\t"
        "push %0\n\t"
        "push %1\n\t"
        "push 0\n\t"
        "call 0x2384\n\t"
        "add esp, 10"
        :
        : "r" (result), "r" (adjusted_intensity)
      );
    }
    counter++;
  }

  /* unresolved external at 0x2384 */
  __asm__ __volatile__(
    "push 0\n\t"
    "push %0\n\t"
    "push 0\n\t"
    "push 0\n\t"
    "call 0x2384\n\t"
    "add esp, 10"
    :
    : "r" (result)
  );

  /* unresolved external at 0x3cc5c */
  __asm__ __volatile__(
    "push %0\n\t"
    "call 0x3cc5c\n\t"
    "add esp, 4"
    :
    : "r" (result)
  );

  *(int*)0xc9b14 = original_value;
}
