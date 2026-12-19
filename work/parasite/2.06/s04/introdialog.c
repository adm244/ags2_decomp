int introdialog()
{
  int handl;
  int lbl;
  int btn1;
  int btn2;
  int btn3;

  handl = /* unresolved external at 0x1c304 */(0x5a, 0x46, 0x96, 0x3c);
  lbl = /* unresolved external at 0x1c934 */(3, 0x5d, 0x48, 0x96, 0x0, /* unresolved external at 0x1f264 */(0x12c));
  btn1 = /* unresolved external at 0x1c934 */(0x201, 0x5d, 0x5c, 0x3c, 0xa, /* unresolved external at 0x1f264 */(0x12d));
  btn2 = /* unresolved external at 0x1c934 */(0x101, 0x5d, 0x69, 0x3c, 0xa, /* unresolved external at 0x1f264 */(0x12e));
  btn3 = /* unresolved external at 0x1c934 */(1, 0x5d, 0x77, 0x64, 0xa, /* unresolved external at 0x1f264 */(0x12f));

  play.smes.code = 0;

  do {
    CSCIWaitMessage(&play.smes);
  } while (play.smes.code != 1);

  CSCIDeleteControl(btn2);
  CSCIDeleteControl(btn3);
  CSCIDeleteControl(btn1);
  CSCIDeleteControl(lbl);
  CSCIEraseWindow(handl);

  if (play.smes.id == btn1)
    return 0;
  else if (play.smes.id == btn2)
    return 1;

  return 2;
}
