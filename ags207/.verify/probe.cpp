#include <stdio.h>
#include <stddef.h>
#define CROOM_NOFUNCTIONS
#include "../../ags206/src/wgt2allg.h"
#include "../../ags206/src/acroom.h"
#include "../../ags206/src/acruntim.h"
int main(){
 printf("GameStruct=%x Ori=%x GameState=%x\n", sizeof(GameStruct), sizeof(OriGameStruct), sizeof(GameState));
 printf("iface=%x numiface=%x numcharacters=%x chars=%x playercharacter=%x invinfo=%x msg=%x\n",
  (unsigned)offsetof(GameStruct,iface), (unsigned)offsetof(GameStruct,numiface),
  (unsigned)offsetof(GameStruct,numcharacters), (unsigned)offsetof(GameStruct,chars),
  (unsigned)offsetof(GameStruct,playercharacter), (unsigned)offsetof(GameStruct,invinfo),
  (unsigned)offsetof(GameStruct,messages));
 printf("GUIMain=%x InterfaceElement=%x\n", sizeof(InterfaceElement), 0);
 return 0;
}
