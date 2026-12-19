void mainloop() {
  int pixel_value;

  // Set initial flags and events
  game.options[0] = 1;
  game.options[1] = 0;
  setevent(1, 1, -1024);
  setevent(2, 2, 0, 2);

  // Check game state and set event if necessary
  if ((game.options[2] > 0) | (game.options[2] != 3)) {
    setevent(2, 2, 0, 2);
  }

  // Get pixel value and set event
  pixel_value = getpixel(game.options[3], game.options[4]);
  setevent(2, 1, pixel_value, 0);

  // Unresolved external call
  /* unresolved external at 0xa398 */

  // Update game state and draw background
  game.options[0] = 2;
  if (!(game.options[5] & 8)) {
    if (game.options[6] == 0) {
      update_stuff();
    }
  }
  game.options[0] = 3;
  draw_screen_background();

  // Handle unresolved external calls and update screen
  if (game.options[7] != 0) {
    /* unresolved external at 0x23c50 */
    if (pixel_value >= 0) {
      game.options[7] = 0;
    } else {
      /* unresolved external at 0x2455c */
    }
  }
  game.options[0] = 4;
  update_screen();
  game.options[0] = 5;
  update_screen();
  game.options[0] = 6;

  // Set events based on game state
  if (game.options[2] > 0) {
    setevent(3, 0, 0, 0);
    if (game.options[2] == 2) {
      setevent(2, 2, 0, 2);
    } else if (game.options[2] != 3) {
      setevent(2, 2, 0, 2);
    }
  }
  game.options[2] = 0;

  // Process events and update music
  processallevents(game.options[8]);
  game.options[8] = 0;
  game.options[0] = 7;
  poll_mp3();

  // Handle background animation and wait counter
  if (play.bg_anim_delay > 0) {
    play.bg_anim_delay--;
  } else {
    if (play.bg_frame_locked == 0) {
      play.bg_anim_delay = game.options[9];
      play.bg_frame++;
      if (play.bg_frame > game.options[10]) {
        play.bg_frame = 0;
      }
    }
  }
  game.options[11]++;
  if (play.wait_counter > 0) {
    play.wait_counter--;
  }

  // Update timer and handle game loop
  wtimer(gettime(), gettime());
  if (pixel_value > 100) {
    game.options[12] = game.options[11] - game.options[13];
    game.options[13] = game.options[11];
  }

  // Loop until game is quit
  while (game.options[14] == 0) {
    // Loop body is empty, as per the disassembly
  }
}
