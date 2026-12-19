void GameStruct(int *arg) {
  int *ebx;

  ebx = arg;
  GameStruct(ebx);
  return *ebx;
}
