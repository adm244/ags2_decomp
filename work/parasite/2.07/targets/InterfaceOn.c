void InterfaceOn(int ifn)
{
  int index;
  
  // Check if ifn is out of bounds
  if ((ifn < 1) | (ifn > game.numgui))
  {
    quit("!InterfaceOn: invalid GUI specified");
  }
  
  // Calculate index
  index = ifn - 1;
  
  // Calculate offset
  int offset = (index * 32) + index;
  
  // Turn on the interface
  game.iface[offset].on = 1;
  
  // Check popup type
  if (game.iface[offset].popup == 2)
  {
    game.game_paused++;
  }
}
