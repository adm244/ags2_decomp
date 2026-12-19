void _gettextinfo(struct text_info *ti)
{
  char cursor_x, cursor_y;

  ti->attribute = 1;
  ti->normattr = 1;
  ti->currmode = getvideomode();
  ti->screenheight = ScreenRows();
  ti->screenwidth = ScreenCols();
  ti->curx = ScreenGetCursor(&cursor_y, &cursor_x);
  ti->cury = cursor_y + 1;
  ti->curx = cursor_x + 1;
  ti->attribute = get_screenattrib();
}
