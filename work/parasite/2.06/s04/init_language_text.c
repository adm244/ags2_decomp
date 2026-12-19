void init_language_text(char *default_lang) {
  char *env_lang;
  char filename[20];
  FILE *file;
  int lang_index;

  // Get environment language or use default
  env_lang = getenv("LANGUAGE");
  if (env_lang == 0)
    env_lang = default_lang;
  if (env_lang == 0)
    env_lang = "notinitialized";

  // Construct filename
  sprintf(filename, "aclang%s.dat", env_lang);

  // Attempt to open file
  file = clibfopen("notinitialized", "rb");
  if (file == 0) {
    // Language not found, check for 'en'
    lang_index = index(env_lang, "en");
    if (lang_index == 0) {
      printf("Language not supported: %s\n", env_lang);
      exit(9);
    }
    if (strcmp(env_lang, "notinitialized") == 0) {
      strcpy(env_lang, "en");
      goto retry_open;
    }
    printf("Using default language: %s\n", env_lang);
    getch();
    env_lang = "notinitialized";
    goto retry_open;
  }

  // Close file and return
  fclose(file);

retry_open:
  sprintf(filename, "aclang%s.dat", env_lang);
  file = clibfopen("notinitialized", "rb");
  if (file == 0) {
    printf("Fatal: Cannot open language file: %s\n", filename);
    exit(9);
  }
  fclose(file);
}
