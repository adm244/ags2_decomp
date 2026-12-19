void _npxsetup(char *path) {
  char *env;
  char full_path[512];
  int has_fpu = 0;

  __asm__("pushl %%ebp\n\t"
          "movl %%esp, %%ebp\n\t"
          "subl $0x204, %%esp");

  __asm__("pushl %%esi\n\t"
          "pushl %%ebx");

  __asm__("movl 0x8(%%ebp), %%esi");

  env = getenv("387");
  if (env != NULL) {
    if (env[0] == 'n') {
      has_fpu = 0;
      goto check_quiet;
    }
  }

  __dpmi_set_coprocessor_emulation(1);
  has_fpu = _detect_80387();

check_quiet:
  if (env != NULL) {
    if (env[0] == 'q') {
      if (has_fpu == 0) {
        _write(2, "No ", 3);
        _write(2, "387", 3);
      }
    }
  }

  if (has_fpu == 0) {
    __dpmi_set_coprocessor_emulation(3);
    if (eax != 0) {
      _write(2, "Failed to set coprocessor emulation", 39);
      _write(2, "Error loading EMU387", 47);
      goto exit;
    }

    env = getenv("EMU387");
    if (env == NULL) {
      char *p = full_path;
      while (*path) {
        *p++ = *path++;
        if (*path == '/' || *path == '\\') {
          path++;
        }
      }
      *p = '\0';
      strcat(full_path, "emu387.dxe");
      env = full_path;
    }

    eax = _dxe_load(env);
    *(int *)0x21e008 = eax;
    if (eax != 0) {
      signal(0x12d, "FPU emulation failed");
    }
  }

exit:
  __asm__("leal -0x20c(%%ebp), %%esp\n\t"
          "popl %%ebx\n\t"
          "popl %%esi\n\t"
          "leave\n\t"
          "ret");
}
