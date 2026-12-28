#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <linux/reboot.h>
#include <sys/reboot.h>
#include <sys/mount.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <errno.h>
#include <fcntl.h>
#include <termios.h>
#include <stdlib.h>

#include "intrinsics.h"

#define BUFFER_SIZE 1024

const char promptStart[] = "demax# "; 
const char promptEnd[] = " > ";

const char flush[] = "\033[2J\033[H";

char cwd[BUFFER_SIZE];
char cmdBuffer[BUFFER_SIZE];

typedef struct{
    const char* name;
    int (*function)(int, char*[]);
} CmdPair;

const CmdPair intrinsics[] = {
    {"cd",  change_dir},
    {"pwd",  print_working_directory},
};

void writePrompt(){
    write(STDOUT_FILENO, promptStart, sizeof(promptStart));
    
    memset(cwd, 0, BUFFER_SIZE);
    if(!getcwd(cwd, BUFFER_SIZE)){
        perror("cwd error");
    }
    write(STDOUT_FILENO, cwd, strlen(cwd));

    write(STDOUT_FILENO, promptEnd, sizeof(promptEnd));
}

int executeIntrinsics(int argc, char *argv[]){
    if(argv[0] != 0){
        for(int i = 0; i < (sizeof(intrinsics) / sizeof(CmdPair)); i++){
            if(strcmp(argv[0], intrinsics[i].name) == 0){
                intrinsics[i].function(argc, argv);
                return 1;
            }
        }
    }
    return 0;
}

void cmdExecute(char *cmd){
    int argc = 0;
    char *cmd_cpy = strdup(cmd);
    char *token = strtok(cmd_cpy, " \n");
    while(token != NULL){
        argc++;
        token = strtok(NULL, " \n");
    }
    if(argc == 0) return;
    char **argv = malloc(sizeof(char*) * (argc + 1));
    argv[argc] = NULL;
    free(cmd_cpy);
    token = strtok(cmd, " \n");
    int i = 0;
    while(token != NULL){
        argv[i++] = token;
        token = strtok(NULL, " \n");
    }

    if(executeIntrinsics(argc, argv) == 1) {        
        free(argv);
        return;
    }

    if(fork() == 0){
        if(execvp(argv[0], argv) == -1){
            perror("dsh");
            _exit(127);
        }
    }
    siginfo_t info;
    waitid(P_ALL, 0, &info, WEXITED);
}   

int main(void){
    // write(STDOUT_FILENO, flush, sizeof(flush));

    volatile int state = true;
    while(state){
        memset(cmdBuffer, 0, BUFFER_SIZE);
        writePrompt();
        read(STDIN_FILENO, cmdBuffer, BUFFER_SIZE);
        cmdExecute(cmdBuffer);
    }

}