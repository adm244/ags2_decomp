void post_script_cleanup() {
  if (sc_error_no) {
    quit(sc_error_msg);
  }
  if (request_invscreen) {
    invscreen();
    request_invscreen = 0;
  }
  if (request_newroom >= 0) {
    new_room(request_newroom, playerchar);
    request_newroom = -1;
  }
  if (request_func[0] != 0) {
    if (request_func[0] == 'u') {
      run_text_script_2iparam(gameinst, request_func, request_param1, request_param2);
    } else {
      run_text_script(gameinst, request_func);
    }
  }
  inside_script--;
  if (request_dialog >= 0) {
    int dlgnum = request_dialog;
    request_dialog = -1;
    do_conversation(dlgnum);
  }
  if (request_restoregame) {
    request_restoregame--;
    restore_game_dialog();
  }
}
