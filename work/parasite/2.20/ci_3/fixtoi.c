int fixtoi(int value)
{
  int sign_bit = value & 0x8000;
  int upper_word = (value >> 16) + (sign_bit >> 15);
  return upper_word;
}
