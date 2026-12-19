#include <stdio.h>
#include <stddef.h>
#define CROOM_NOFUNCTIONS
#include <seer.h>
#include "wgt2allg.h"
#include "acroom.h"
#include "acruntim.h"
int main(){
 printf("sizeof(GameState)=%zx\n", sizeof(GameState));
 printf("inv_order=%zx cur_music_number=%zx\n", offsetof(GameState,inv_order), offsetof(GameState,cur_music_number));
 return 0;
}
