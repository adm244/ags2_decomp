void dump_selector(int fd, unsigned int sel) {
  unsigned int base, limit;

  __write(fd, &sel, 2);
  _write(fd, ": sel=", 6);
  itox(sel);

  if (sel == 0) {
    _write(fd, "  invalid", 9);
    goto end;
  }

  if (__dpmi_get_segment_base_address(sel, &base) != 0) {
    _write(fd, "  base=", 7);
    itox(base);
    limit = __dpmi_get_segment_limit(sel);
    _write(fd, "  limit=", 8);
    itox(limit);
  } else {
    _write(fd, "  invalid", 9);
  }

end:
  _write(fd, "\n", 2);
}
