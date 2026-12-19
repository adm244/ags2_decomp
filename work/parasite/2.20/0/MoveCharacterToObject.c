void MoveCharacterToObject(int chaa, int obbj) {
  int x, y;
  
  // Calculate object's position
  x = *(int *)((obbj << 5) + 0xcf76c + 4) + 6;
  y = *(int *)((obbj << 5) + 0xcf76c) + 5;
  
  // Call walk_character
  walk_character(chaa, x, y, 0, 0);
  
  // Prepare pointer to game.chars[chaa].walking
  int *walking_ptr = (int *)((chaa * 4 + chaa << 6) + 0xb5264 + 0x3c);
  
  // Call do_main_cycle
  do_main_cycle(2, (int)walking_ptr);
}
