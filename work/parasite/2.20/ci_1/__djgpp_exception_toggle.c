void __djgpp_exception_toggle() {
  unsigned long ebx = 0;
  unsigned long esi = 0x1254e4;
  unsigned long temp[2];

  while (ebx <= 0x11) {
    __dpmi_get_processor_exception_handler_vector(ebx, &temp);
    if (ebx == 0x2 && (0x13a261 & 0x2)) {
      __dpmi_set_processor_exception_handler_vector(ebx, temp);
    }
    *(unsigned long *)esi = temp[0];
    *(unsigned long *)(esi + 4) = temp[1];
    esi += 8;
    ebx++;
  }

  __dpmi_get_protected_mode_interrupt_vector(0x75, &temp);
  __dpmi_set_protected_mode_interrupt_vector(0x75, 0x12557c);
  *(unsigned long *)0x12557c = temp[0];
  *(unsigned long *)0x125580 = temp[1];

  __dpmi_get_protected_mode_interrupt_vector(0x9, &temp);
  __dpmi_set_protected_mode_interrupt_vector(0x9, 0x125574);
  *(unsigned long *)0x125574 = temp[0];
  *(unsigned long *)0x125578 = temp[1];

  if (0x10bfe6) {
    __dpmi_set_real_mode_interrupt_vector(0x10bf88, 0x125584);
    __dpmi_free_real_mode_callback(0x125588);
    0x10bfe6 = 0;
  } else {
    __dpmi_get_real_mode_interrupt_vector(0x10bf88, &temp);
    __dpmi_allocate_real_mode_callback(0x125588, 0x12558c, 0x94068);
    __dpmi_set_real_mode_interrupt_vector(0x10bf88, 0x125588);
    0x10bfe6 = 1;
  }
}
