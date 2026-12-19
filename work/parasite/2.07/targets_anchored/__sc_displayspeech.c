void __sc_displayspeech(int chid, char *texx)
{
  if ((chid < 0) | (chid >= game.numcharacters))
  {
    push 0xf675
    call 0xd4ac ;; quit("!DisplaySpeech: invalid character specified")
  }
  push chid
  push 1
  push texx
  call 0xeeec ;; DisplaySpeech(texx, 1, chid)
  add esp, 0xc
  leave
  ret
}
