void DisplayMessage(int msnum) {
  char buffer[0x160]; // Local buffer for message storage

  if (msnum >= 500) {
    int index = msnum - 500;
    if (game.messages[index] == NULL) {
      quit("!DisplayGlobalMessage: message does not exist");
    }
    strcpy(buffer, game.messages[index]);
    if (play.messagetime > 0) {
      /* unresolved external at 0x11dcc */(play.messagetime, 1, buffer);
    } else {
      Display(buffer);
    }
    play.messagetime = 0;
    return;
  }

  if (msnum >= thisroom.nummes) {
    quit("!DisplayMessage: Invalid message number to display");
  }

  int repeatloop = 1;
  while (repeatloop) {
    buffer[0] = 0;
    /* unresolved external at 0x12dbc */(buffer, thisroom.message[msnum]);
    if (thisroom.msgi[msnum].displayas > 0) {
      /* unresolved external at 0x12dbc */(buffer, thisroom.message[msnum]);
      if (thisroom.msgi[msnum].flags & 2) {
        play.messagetime = thisroom.msgi[msnum].displayas - 1;
      } else {
        Display(buffer);
      }
    } else {
      Display(buffer);
    }

    if (thisroom.msgi[msnum].flags & 1) {
      msnum++;
      repeatloop = 1;
    } else {
      repeatloop = 0;
    }
  }
}
