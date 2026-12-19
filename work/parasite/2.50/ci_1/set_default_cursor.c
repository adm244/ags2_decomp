void set_default_cursor() {
  push eax;
  mov eax, ds:0x1d20a0;
  push eax;
  call 0x3ddb4; /* unresolved external at 0x3ddb4 */
  add esp, 4;
  leave;
  ret;
}
