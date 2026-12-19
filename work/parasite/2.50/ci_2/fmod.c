double fmod(double x, double y) {
  __asm__ __volatile__(
    "fld    QWORD PTR [esp+0x4]\n\t"
    "fld    QWORD PTR [esp+0xc]\n\t"
    "ftst\n\t"
    "fnstsw ax\n\t"
    "fxch   st(1)\n\t"
    "sahf\n\t"
    "jne    1f\n\t"
    "fstp   st(0)\n\t"
    "jmp    2f\n"
    "1:\n\t"
    "fprem\n\t"
    "fnstsw ax\n\t"
    "sahf\n\t"
    "jp     1b\n\t"
    "fstp   st(1)\n"
    "2:"
  );
}
