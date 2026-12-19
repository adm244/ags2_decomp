int mouseisinarea(int *area)
{
  int mouse_x = *(int *)0xced00;
  int mouse_y = *(int *)0xd24c8;
  int area_x = area[0];
  int area_y = area[1];
  int area_width = area[2];
  int area_height = area[3];

  if (area_y != mouse_y) {
    return 0;
  }

  int x_in_range = (area_x < mouse_x) & (area_x + area_width > mouse_x);
  int y_in_range = (area_y < mouse_y) & (area_y + area_height > mouse_y);

  if (x_in_range & y_in_range) {
    return 1;
  } else {
    return 0;
  }
}
