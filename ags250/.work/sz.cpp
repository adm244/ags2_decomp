#define CROOM_NOFUNCTIONS
#define WGT2ALLEGRO_NOFUNCTIONS
#include <stdio.h>
#include "wgt2allg.h"
#include "acroom.h"
#include "acruntim.h"
int main(){
  printf("EventBlock=%u InterfaceElement=%u InventoryItemInfo=%u MouseCursor=%u CharacterInfo=%u GameState=%u GameStruct=%u\n", (unsigned)sizeof(EventBlock),(unsigned)sizeof(InterfaceElement),(unsigned)sizeof(InventoryItemInfo),(unsigned)sizeof(MouseCursor),(unsigned)sizeof(CharacterInfo),(unsigned)sizeof(GameState),(unsigned)sizeof(GameStruct));
  return 0;
}