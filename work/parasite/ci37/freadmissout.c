int freadmissout(void *arg1, void *arg2) {
  _al_file_fread(arg1, 2, 5, arg2);
  _al_file_fread((char*)arg1 + 14, 2, 120, arg2);
  *(short*)((char*)arg1 + 12) = 0;
  *(short*)((char*)arg1 + 10) = 0;
}
