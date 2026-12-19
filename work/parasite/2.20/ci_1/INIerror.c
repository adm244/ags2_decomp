void INIerror(int errnum) {
  const char *errors[8] = {
    "No sections in file",
    "Need ']' to end section line",
    "Missing '=' in definition",
    "Unexpected EOF",
    "Parse Error",
    "Disk full",
    "Temporary file error",
    "Out of memory"
  };
  char buffer[32];
  sprintf(buffer, "\n\nINI_Lib (E1%02d): %s\n", errnum + 50, errors[errnum]);
  printf(buffer);
  exit(10);
}
