void LoseInventory(int item) {
  if ((item < 0) | (item >= 100)) {
    quit("!LoseInventory: invalid inventory number");
  }

  if (play.inv_order[item] > 0) {
    play.inv_order[item]--;
  }

  if (item == game.options[52] && play.inv_order[item] <= 0) {
    game.options[52] = -1;
  }

  update_invorder();
}
