int clibfilesize(int handle) {
  if (game.options[32] != ' ') {
    return -1;
  }

  int file_offset = game.file_handles[handle];
  int current_offset = 0;

  while (current_offset < game.max_file_handles) {
    _bcopy((char *)&game.file_data[file_offset], (char *)&game.buffer, game.file_sizes[handle]);
    if (game.buffer != 0) {
      return game.file_sizes[handle];
    }
    current_offset++;
    file_offset += game.file_sizes[handle];
  }

  return -1;
}
