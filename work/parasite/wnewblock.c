int wnewblock(int p1, int p2, int p3, int p4) {
  int v1, v2;
  v1 = (p3 - p1) + 1;
  v2 = (p4 - p2) + 1;
  if (v1 <= 0)
    v1 = 1;
  if (v2 <= 0)
    v2 = 1;
  
  void *res = wnewblock_internal(v1, v2);
  // ... rest of matching decompilation
}
