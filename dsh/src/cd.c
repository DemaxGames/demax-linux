#include "intrinsics.h"
#include <unistd.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>

int change_dir(int argc, char* argv[]){
    if(argc < 2){
        printf("cd: Too few arguments\n");
        return -1;
    }
    if(argc > 2){
        printf("cd: Too much arguments\n");
        return -1;
    }
    if(chdir(argv[1])){
        printf("cd: %s: %s\n", argv[1], strerror(errno));
        return -1;
    }
    return 0;
}
