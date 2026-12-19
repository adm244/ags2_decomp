void draw_text_centre(int yy, char *txt)
{
  int len;
  
  len = strlen(txt);
  gotoxy(40 - (len >> 1), yy);
  cprintf(txt);
}
