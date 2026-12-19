int wgettextheight(int font, int text) {
  int height = 0;
  int index = 0;

  while (1) {
    int temp = text;
    temp += 0xf;
    int *ptr = (int *)temp;
    temp = *ptr;
    temp += text;
    ptr = (int *)temp;
    int char_code = font + index;
    char_code = *(unsigned char *)char_code;
    char_code *= 2;
    char_code = *(short *)(ptr + char_code);
    text += char_code;
    ptr = (int *)text;
    char_code = *(short *)(ptr + 2);
    if (height >= char_code) {
      break;
    }
    height = char_code;
    index++;
  }

  height *= *(int *)0xb54ac;
  return height;
}
