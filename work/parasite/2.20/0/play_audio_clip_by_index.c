void play_audio_clip_by_index(int indx)
{
  if (indx >= 1000) {
    /* unresolved external at 0x17a2c */
    return;
  }
  if ((play.debug_mode & 0x10) != 0) return;
  if (indx < 0) {
    if (some_global != 0) {
      /* unresolved external at 0x5494c */
    }
    some_global = 0;
    return;
  }
  char sndnam[20];
  /* unresolved external at 0x94fb8 */  /* sprintf(sndnam,"sound%d.wav",indx); */
  /* unresolved external at 0x6c3c */   /* sndfil = pack_fopen(sndnam,"rb"); */
  int sndfil = 0;
  if (sndfil == 0) {
    /* unresolved external at 0x94fb8 */  /* sprintf(sndnam,"sound%d.voc",indx); */
    /* unresolved external at 0x6c3c */   /* sndfil = pack_fopen(sndnam,"rb"); */
  }
  if (sndfil != 0) {
    /* unresolved external at 0x5494c */  /* pack_fclose(sndfil); */
  }
  /* unresolved external at ??? */      /* play_sound(sndnam); */
}
