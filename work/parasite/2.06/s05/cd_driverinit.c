void cd_driverinit(int drive_number) {
  // Set a global flag (likely indicating CD driver initialization)
  ((char *)0xcf77a)[0] = 0xd;

  // Call cd_sendrequest with drive_number and a fixed address (likely a command code)
  cd_sendrequest(drive_number, *((int *)0xcf778));
}
