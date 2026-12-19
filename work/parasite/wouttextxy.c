void wouttextxy(int xx, int yy, int fontx, char *texx) {
  int aa = 0;
  if (play.disabled_user_interface >= yy) {
    while (aa < strlen(texx)) {
      xx += wputc(xx, yy, fontx, texx[aa]);
      aa++;
    }
  }
}
