unsigned long _go32_dpmi_lock_code(unsigned long segment, unsigned long offset) {
  unsigned long base_addr;
  unsigned long linear_addr;
  unsigned long region_info[3];

  // Get the base address of the segment
  __asm__ __volatile__ (
    "pushl %%eax\n\t"
    "mov %%cs, %%ax\n\t"
    "cwde\n\t"
    "pushl %%eax\n\t"
    "call *%%edx\n\t"
    "add $8, %%esp\n\t"
    : "=a"(base_addr)
    : "d"(__dpmi_get_segment_base_address)
    : "memory"
  );

  if (base_addr == 0xFFFFFFFF) {
    return 0xFFFFFFFF;
  }

  // Prepare region info for locking
  region_info[0] = 0; // size (0 means lock the entire segment)
  region_info[1] = 0; // flags (0 for read/write)
  region_info[2] = base_addr + offset; // linear address

  // Lock the linear region
  __asm__ __volatile__ (
    "pushl %%ebx\n\t"
    "call *%%edx\n\t"
    : "=a"(base_addr)
    : "d"(__dpmi_lock_linear_region), "b"(region_info)
    : "memory"
  );

  if (base_addr == 0xFFFFFFFF) {
    return 0xFFFFFFFF;
  }

  return 0;
}
