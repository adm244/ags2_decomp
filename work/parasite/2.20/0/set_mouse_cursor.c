void set_mouse_cursor(int cursor_id) {
  int offset;
  int* cursor_data;
  short hotspot_y;
  short hotspot_x;

  // Calculate offset into cursor data array
  offset = cursor_id * 3 + cursor_id * cursor_id;
  cursor_data = (int*)0xb2c28;
  cursor_data = (int*)((char*)cursor_data + offset * 8 + 0x2544);

  // Set cursor graphics pointer
  *(int*)0xf867c = *(cursor_data);

  // Calculate hotspot coordinates
  offset = cursor_id * 3 + cursor_id * cursor_id;
  hotspot_y = *(short*)((char*)cursor_data + offset * 8 + 0x254A);
  offset = cursor_id * 3 + cursor_id * cursor_id;
  hotspot_x = *(short*)((char*)cursor_data + offset * 8 + 0x2548);

  // Set cursor hotspot
  msethotspot(hotspot_x, hotspot_y);

  // Update global cursor state
  *(int*)0xc5b20 = cursor_id;
  *(int*)0xc0330 = 0;
  *(int*)0xc0334 = 0;
}
