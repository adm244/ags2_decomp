void _go32_dpmi_allocate_iret_wrapper_with_stack(unsigned long segment, unsigned long size, void *data) {
  unsigned long *wrapper;
  unsigned long segment_base;
  unsigned long result;
  unsigned long lock_result;

  if ((size == 0) | (size >= 0x1ff)) {
    if (size != 0) {
      if (size == 0) {
        if (ds:0x10bb88 >= 0x1ff) {
          return 0x8015;
        }
      }
    }
    return 0x8015;
  }

  wrapper = (unsigned long *)malloc(0x54);
  if (wrapper == NULL) {
    return 0x8015;
  }

  segment_base = __dpmi_get_segment_base_address(segment);
  if (segment_base == 0xffffffff) {
    free(wrapper);
    return 0x8015;
  }

  memset(wrapper, 0, 0xc);
  wrapper[0] = segment_base;
  wrapper[1] = 0x54;

  lock_result = __dpmi_lock_linear_region(wrapper, 0xc, 0);
  if (lock_result == 0xffffffff) {
    free(wrapper);
    return 0x8015;
  }

  if (size == 0) {
    size = ds:0x10bb88;
    data = malloc(size);
    if (data == NULL) {
      free(wrapper);
      return 0x8015;
    }

    segment_base = __dpmi_get_segment_base_address(segment);
    if (segment_base == 0xffffffff) {
      free(wrapper);
      free(data);
      return 0x8015;
    }

    memset(data, 0, 0xc);
    wrapper[2] = segment_base + (unsigned long)data;
    wrapper[3] = size;

    lock_result = __dpmi_lock_linear_region(wrapper, 0xc, 0);
    if (lock_result == 0xffffffff) {
      free(wrapper);
      free(data);
      return 0x8015;
    }

    ((unsigned long *)data)[0] = 1;
  } else {
    ((unsigned long *)data)[0] = 0;
  }

  ((unsigned long *)data)[1] = 0;
  ((unsigned long *)data)[2] = 0;

  memcpy(wrapper, (void *)0x10bb24, 0x14);
  wrapper[0x53 / 4] = ((char *)0x10bb77)[0];
  wrapper[9 / 4] = ((unsigned short *)0x93fa8)[0];
  wrapper[0xf / 4] = (unsigned long)(&((unsigned long *)data)[2]);
  wrapper[0x15 / 4] = (unsigned long)(&((unsigned long *)data)[1]);
  wrapper[0x1e / 4] = (unsigned long)(&((unsigned long *)data)[1]);
  wrapper[0x2a / 4] = (unsigned long)data + size;

  data = (void *)((unsigned long *)data + 4);
  wrapper[0x3a / 4] = (unsigned long)data - (unsigned long)wrapper - 0x42;
  wrapper[0x46 / 4] = 0;

  ((unsigned long **)data)[0] = wrapper;
  ((unsigned short **)data)[1] = (unsigned short *)__seg__;

  return 0;
}
