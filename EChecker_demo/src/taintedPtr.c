#include <stdlib.h>

int taintedptr_1(int n){
    int* array = (int*)malloc(sizeof(int)*5);
    *(array + n) = 1;
    free(array);
    return 0;
}
