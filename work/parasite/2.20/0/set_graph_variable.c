void set_graph_variable(int indx, int val) {
  if (indx > 0x63) {
    play.globalvars[indx - 0x64] = val;
  } else {
    int* flagstates = (int*)0xbff74;
    flagstates[indx] = val;
  }
}
