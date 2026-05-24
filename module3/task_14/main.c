#include "header.h"

int main(int argc, char* argv[]){
    if (argc == 1){
        printf("Необходимо устройство для прослушиванияn, порт для прослушивания");
    } else if(argc > 3){
        printf("Принимается только 2 параметра\n");
    } else{
        cycle(argv[1], argv[2]);
    }
    return 0;
}