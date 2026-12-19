void MoveObject(int objj, int xx, int yy, int spp) {
  // Push arguments in reverse order (cdecl calling convention)
  push(0);  // 5th argument (hardcoded 0)
  push(spp);
  push(yy);
  push(xx);
  push(objj);
  
  // Call the unresolved external function at 0x27280
  call(0x27280);  // /* unresolved external at 0x27280 */
  
  // Clean up the stack (20 bytes for 5 arguments)
  add(esp, 0x14);
  
  // Return from the function
  leave();
  ret();
}
