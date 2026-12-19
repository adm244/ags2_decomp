void SetSoundVolume(int volume) {
  int eax, edx, cl;

  eax = volume;
  eax = (eax >> 0x1f);
  if ((volume > 0xFF) | (eax != 0)) {
    quit("!SetSoundVolume: invalid volume - must be from 0-255");
  }

  /* unresolved external at 0x4a4ac */
  ((void (*)(int, int))(void*)0x4a4ac)(volume, -1);
}
