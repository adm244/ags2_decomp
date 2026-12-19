void setevent(int evtyp, int ev1, int ev2, int ev3) {
  int index = play.event_index;
  
  // Calculate the offset for the event data
  int offset = (index * 4) + index;
  
  // Store the event type and parameters
  *(int *)((char *)&game.events + offset * 4) = evtyp;
  *(int *)((char *)&game.events + offset * 4 + 4) = ev1;
  *(int *)((char *)&game.events + offset * 4 + 8) = ev2;
  *(int *)((char *)&game.events + offset * 4 + 12) = ev3;
  *(int *)((char *)&game.events + offset * 4 + 16) = game.current_time;
  
  // Increment the event index
  play.event_index++;
  
  // Check if the number of events exceeds the limit
  if (play.event_index > 14) {
    push 0x1327e;
    call 0x1d6d8; /* unresolved external at 0x1d6d8 */
    add esp, 4;
  }
}
