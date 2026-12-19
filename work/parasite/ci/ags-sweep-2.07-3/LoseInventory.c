void LoseInventory(int item) {
  if ((item < 0) | (item > 99)) {
    quit("!LoseInventory: invalid inventory number");
  }

  if (play.inv_order[item] > 0) {
    play.inv_order[item]--;
  }

  if (item == play.usedinv && play.inv_order[item] <= 0) {
    play.usedinv = -1;
  }

  update_invorder();
}
