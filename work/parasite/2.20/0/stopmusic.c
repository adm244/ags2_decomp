void stopmusic(void) {
  /* set current music number to -1 */
  play.cur_music_number = -1;

  /* libamp handling */
  if (*(int *)0xc0348 != 0) {
    *(int *)0xc0348 = 0;
    ((void (*)())0x2c4f4)();               /* unload_amp */
  }

  /* wav sample handling */
  if (*(void **)0xc03a8 != 0) {
    ((void (*)(void *))0x5494c)(*(void **)0xc03a8);  /* destroy_sample */
    *(void **)0xc03a8 = 0;
    *(int *)0xc03ac = -1;
  }

  /* MOD player handling */
  if (*(int *)0xbff48 != 0) {
    int playing = ((int (*)())0x890c0)();          /* is_mod_playing */
    if (playing != 0) {
      ((void (*)())0x89044)();                     /* stop_mod */
      if (*(void **)0xc0314 != 0) {
        ((void (*)(void *))0x88a34)(*(void **)0xc0314); /* destroy_mod */
        *(void **)0xc0314 = 0;
      }
    }
  }
}
