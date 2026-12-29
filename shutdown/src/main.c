#include <signal.h>

int main(int argc, char *argv[]){
    kill(1, SIGUSR1);
    return 0;
}