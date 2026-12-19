void wbutt(int x1, int y1, int x2, int y2, int color) {
  extern int C247C;
  extern unsigned char C2470;
  
  C2470 = 254;
  wbutt_helper1(C247C, x1, y1, x2, y2, C2470);
  C2470 = 253;
  wbutt_helper2(C247C, x1 - 1, y1 - 1, y2 + 1, C2470);
  wbutt_helper3(C247C, x1 - 1, y1 - 1, x1 - 1, y2 + 1, C2470);
  C2470 = 255;
  wbutt_helper2(C247C, x1 - 1, y2 + 1, y1 + 1, C2470);
  wbutt_helper3(C247C, x1 - 1, y2 + 1, y1 - 1, y2 + 1, C2470);
}
