void my_function(int index, int value) {
  int local_var_1 = 0x110;
  int local_var_2 = index;
  int local_var_3 = 0x7fffffff;

  int local_buffer[8];  // Assuming the buffer size based on the stack adjustment

  /* unresolved external at 0x132528 */
  unresolved@0x132528(&local_buffer, value, &local_var_3);

  char* result = (char*)local_buffer;
  play.globalscriptvars[index] = 0;
  return (int)result;
}
