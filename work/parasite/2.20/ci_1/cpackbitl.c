void cpackbitl(unsigned char *line, int size, FILE * outfile) {
  int cnt = 0;              // bytes encoded

  while( cnt < size ) {
    int i = cnt;
    int j = i + 1;
    int jmax = i + 126;
    if (jmax >= size)
      jmax = size - 1;

    if (i == size - 1) {    //................last byte alone
      fputc(0, outfile);
      fputc(line[i], outfile);
      cnt++;

    }
    else if (line[i] == line[j])  { //....run
      while ((j < jmax) && (line[j] == line[j + 1]))
        j++;

      fputc(i - j, outfile);
      fputc(line[i], outfile);
      cnt += j - i + 1;

    }
    else {                  //.............................sequence
      while ((j < jmax) && (line[j] != line[j + 1]))
        j++;

      fputc(j - i, outfile);
      fwrite(line + i, j - i + 1, 1, outfile);
      cnt += j - i + 1;

    }
  } // end while
}
