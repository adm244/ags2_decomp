void SetLabelText(int gui_number, int control_number, char *text) {
  int v4;
  int v5;
  int v6;
  int v7;

  // Call unresolved external at 0xa326c
  v4 = unresolved@0xa326c(text);
  if (v4 > 0xbe) {
    quit("SetLabelText: text too long");
  }

  // Check if gui_number is valid
  if ((gui_number >> 31) | (gui_number <= *(int *)0xc8644)) {
    quit("SetLabelText: invalid GUI number");
  }

  // Calculate offset for control validation
  v5 = gui_number + gui_number + gui_number;
  v6 = v5 << 5;
  v7 = (v6 + gui_number) * 4;

  // Check if control_number is valid
  if ((control_number >> 31) | (control_number <= *(int *)(0xc99d8 + v7 + 0x3c))) {
    quit("SetLabelTexT: invalid object number");
  }

  // Check if control is a label
  if (*(short *)(*(int *)(0xc99d8 + v7) + (control_number << 2) + 0x10c) != 2) {
    quit("SetLabelText: specified control is not a label");
  }

  // Store text pointer
  v4 = *(int *)(*(int *)(0xc99d8 + v7) + (control_number << 2) + 0x94);
  *(int *)((char *)&v4 + 0x20) = text;

  // Call unresolved external at 0xa363c
  unresolved@0xa363c(v4 + 0x20, text);
}
