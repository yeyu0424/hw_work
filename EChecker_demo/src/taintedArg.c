#include <stdlib.h>
#include <string.h>

int taintedarg_1(int len){
    char dest[10];
    memset(dest, 1, len);
    return 0;
}
