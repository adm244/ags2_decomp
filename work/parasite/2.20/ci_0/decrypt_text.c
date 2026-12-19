void decrypt_text(char* toenc) {
  int adx = 0;
  while (1) {
    toenc[0] -= passwencstring[adx];
    if (toenc[0] == 0)
      break;
    adx++;
    toenc++;
    if (adx > 10)
      adx = 0;
  }
}
