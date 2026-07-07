#include "user/user.h"
int 
main(void){
    int numchild = getnumchild();
    printf("getnumchild: %d\n", numchild);
    exit(0);
}