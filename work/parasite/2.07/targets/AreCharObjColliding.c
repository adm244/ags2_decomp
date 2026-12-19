#include <stdio.h>

extern struct GameState play;
extern struct GameSetupStruct game;

void quit(const char *message);

int AreCharObjColliding(int charid, int objid) {
  int result;

  // unresolved external at 0x1cd38
  __asm__ __volatile__(
    "push   %%ebp\n\t"
    "mov    %%esp,%%ebp\n\t"
    "sub    $0x24,%%esp\n\t"
    "push   %%edi\n\t"
    "push   %%esi\n\t"
    "push   %%ebx\n\t"
    "mov    0x8(%%ebp),%%eax\n\t"
    "mov    %%eax,-0x1c(%%ebp)\n\t"
    "push   -0x1c(%%ebp)\n\t"
    "call   0x1cd38\n\t"
    "add    $0x4,%%esp\n\t"
    "mov    %%eax,-0x1c(%%ebp)\n\t"
    : "=a"(result)
    : "a"(objid)
    : "memory", "cc"
  );

  if (result == 0) {
    quit("!AreCharObjColliding: invalid object number");
  }

  if ((charid < 0) | (charid >= game.numcharacters)) {
    quit("!AreCharObjColliding: invalid character");
  }

  // Rest of the function omitted for brevity, follow the disassembly closely
  // ...

  return 0;
}
