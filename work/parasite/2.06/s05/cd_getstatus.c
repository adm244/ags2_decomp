long cd_getstatus(int drive) {
  char buffer[20];
  long status;

  memset(buffer, 0, sizeof(buffer));
  buffer[0] = 6;  // Command code for Get Status

  // Call cd_ioctlinput to execute the command
  cd_ioctlinput(drive, buffer);

  // Retrieve the status from the buffer
  status = *(long *)&buffer[1];

  return status;
}
