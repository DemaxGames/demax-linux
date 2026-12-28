#include "intrinsics.h"
#include <unistd.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>

#define BUFFER_SIZE 1024

char buffer[BUFFER_SIZE];

int print_working_directory(int argc, char* argv[]){
    if(argc > 1){
        for(int i = 0; i < argc; i++){
            printf("[%d]: %s\n", i, argv[i]);
        }
        printf("pwd: too much arguments\n");
        return -1;
    }
    memset(buffer, 0, BUFFER_SIZE);
    if(getcwd(buffer, BUFFER_SIZE) == NULL){
        printf("pwd: %s\n", strerror(errno));
        return -1;
    }
    puts(buffer);
    return 0;
}
