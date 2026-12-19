void SetLabelText(int gui_id, int obj_id, char *text) {
  int length;
  int offset;
  int *gui_data;
  int *obj_data;

  length = strlen(text);
  if (length > 0xBE) {
    quit("SetLabelText: text too long");
  }

  if ((gui_id < 0) | (gui_id >= *(int *)0xc8644)) {
    quit("SetLabelText: invalid GUI number");
  }

  if ((obj_id < 0) | (obj_id >= *(int *)0xc99d8)) {
    quit("SetLabelTexT: invalid object number");
  }

  offset = (gui_id * 3) + (gui_id * gui_id * 4);
  gui_data = (int *)0xc99d8;
  if (*(int *)((int)(gui_data + offset) + 0x3c) <= obj_id) {
    quit("SetLabelText: invalid object number");
  }

  offset = (gui_id * 3) + (gui_id * gui_id * 4);
  obj_data = (int *)((int)(gui_data + offset) + 0x10c);
  if ((*(int *)((int)(obj_data + (obj_id * 4)) + 0x10c) >> 0x10) != 2) {
    quit("SetLabelText: specified control is not a label");
  }

  offset = (gui_id * 3) + (gui_id * gui_id * 4);
  obj_data = (int *)((int)(gui_data + offset) + 0x94);
  strcpy((char *)obj_data[obj_id] + 0x20, text);
}
