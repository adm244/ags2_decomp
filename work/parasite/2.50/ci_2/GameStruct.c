void GameStruct(int *value) {
  int local_value;

  local_value = *value;
  GameStruct(&local_value);
  *value = local_value;
}
