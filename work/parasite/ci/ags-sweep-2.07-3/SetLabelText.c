void SetLabelText(int gui_id, int obj_id, char *text) {
  int text_len;
  int gui_index;
  int obj_index;
  int control_type;
  int text_ptr;

  text_len = strlen(text);
  if (text_len > 0xBE) {
    quit("SetLabelText: text too long");
  }

  if ((gui_id < 0) | (gui_id >= *(int *)0xc8644)) {
    quit("SetLabelText: invalid GUI number");
  }

  if ((obj_id < 0) | (obj_id >= *(int *)0xc99d8)) {
    quit("SetLabelText: invalid object number");
  }

  gui_index = gui_id * 4 * 32 + gui_id;
  obj_index = obj_id * 4;
  control_type = *(int *)(*(int *)0xc99d8 + gui_index + 0x10C + obj_index);
  if ((control_type >> 16) != 2) {
    quit("SetLabelText: specified control is not a label");
  }

  text_ptr = *(int *)(*(int *)0xc99d8 + gui_index + 0x94 + obj_index);
  strcpy((char *)(text_ptr + 0x20), text);
}
