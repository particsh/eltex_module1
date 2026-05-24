#include "header.h"

int main(int argc, char* argv[]){
    if (argc == 1){
        printf("Необходимо ip отправителя, порт отправителя, ip получателя, порт получателя для работы приложения\n");
    } else if(argc > 5){
        printf("Принимается только 4 параметра\n");
    } else{
        cycle(argv[1], argv[2], argv[3], argv[4]);
    }
    return 0;
}