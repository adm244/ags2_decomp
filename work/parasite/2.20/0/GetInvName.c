void GetInvName(int indx, char *buff) {
  if ((indx < 0) | (indx >= game.numinvitems)) {
    push 0x17935
    call 0xfb30 /* unresolved external at 0xfb30 */
  }
  push 0xffffffff
  push indx
  call 0x54768 /* unresolved external at 0x54768 */
}
