void SetMusicMasterVolume(int volume) {
  if ((volume < 0) | (volume > 100)) {
    quit("!SetSoundVolume: invalid volume - must be from 0-100");
  }
  volume += 0x3c;
  *(int *)0xcc0b0 = volume;
  /* unresolved external at 0x12e48 */
}
