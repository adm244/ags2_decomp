void cd_resumemusic(int music_num)
{
  *(unsigned char *)0xcf77a = 0x88;
  cd_sendrequest(music_num, 0xcf778);
}
