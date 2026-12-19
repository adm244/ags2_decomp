void restore_backup_line()
{
  puttext(mesboxy[bkpnum-1],
          mesboxx[bkpnum-1],
          mesboxx[bkpnum-1] + mesboxw[bkpnum-1],
          mesboxy[bkpnum-1] + mesboxh[bkpnum-1] + 1,
          backup[bkpnum-1]);
  free(backup[bkpnum-1]);
  bkpnum--;
}
