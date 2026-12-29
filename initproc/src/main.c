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

#define INPUT_BUFFER_SIZE 1024

const char shell[] = "/bin/dsh";
const char msg[] = "Welcome to demax Linux!!\n";
const char error[] = "Error: wtf bro\n";
const char reboot_cmd[] = "reboot";
const char shutdown_cmd[] = "shutdown";

void systemReboot(){
    sync();
    reboot(LINUX_REBOOT_CMD_RESTART);
}

void systemShutdown(){
    sync();
    reboot(LINUX_REBOOT_CMD_POWER_OFF);
}

static volatile sig_atomic_t got_sigint = 0;
static volatile sig_atomic_t got_sigusr1 = 0;

void signal_handler(int num){
    switch(num){
        case SIGINT:
            got_sigint = 1;
            break;
        case SIGUSR1:
            got_sigusr1 = 1;
            break ;
        default:
            break;
    }
}

void mountVFilesystem(const char *fstype, const char *target, unsigned long flags, const char *data){
    errno = 0;
    if(mkdir(target, 0755) && errno != EEXIST) {
        write(STDERR_FILENO, target, strlen(target));
        perror(" mount virtual filesystem: mkdir");
        return;
    }
    errno = 0;
    if(mount(fstype, target, fstype, flags, data) && errno != EBUSY && errno != EEXIST) {
        write(STDERR_FILENO, target, strlen(target));
        perror(" mount virtual filesystem: mount");
    }
}

void mountFilesystems(){
    mountVFilesystem("proc", "/proc", MS_NOSUID | MS_NODEV | MS_NOEXEC, NULL);
    mountVFilesystem("sysfs", "/sys", MS_NOSUID | MS_NODEV | MS_NOEXEC, NULL);
    mountVFilesystem("devtmpfs", "/dev", MS_NOSUID, "mode=0755");
    mountVFilesystem("tmpfs", "/tmp", MS_NOSUID | MS_NODEV, "mode=1777");
}

void rebindStdio(){
    int fd = open("/dev/tty0", O_RDWR);
    if(fd == -1){
        perror("opening /dev/tty0");
        return;
    }

    dup2(fd, STDIN_FILENO);
    dup2(fd, STDOUT_FILENO);
    dup2(fd, STDERR_FILENO);

    if(fd > STDERR_FILENO){
        close(fd);
    }
}

pid_t spawnShell(){
    pid_t pid = fork();
    if(pid != 0){
        return pid;
    }
    setsid();

    int fd = open("/dev/console", O_RDWR);
    ioctl(fd, TIOCSCTTY, 0);
    dup2(fd, STDIN_FILENO);
    dup2(fd, STDOUT_FILENO);
    dup2(fd, STDERR_FILENO);
    if(fd > STDERR_FILENO){
        close(fd);
    }

    static char * const argv[] = {
        shell,
        (char*)0
    };
    static char * const envp[] = {
        "PATH=/bin",
        "HOME=/",
        "TERM=linux",
        (char*)0
    };

    execve(shell, argv, envp);
    write(STDERR_FILENO, shell, sizeof(shell));
    write(STDERR_FILENO, "execution failed\n", strlen("execution failed\n"));
    _exit(127);
}

int main(void){
    write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    
    static struct sigaction action;
    action.sa_handler = signal_handler;
    sigemptyset(&action.sa_mask);
    sigaddset(&action.sa_mask, SIGINT);
    sigaddset(&action.sa_mask, SIGUSR1);
    sigaction(SIGINT, &action, NULL);
    sigaction(SIGUSR1, &action, NULL);

    mountFilesystems();
    rebindStdio();
    pid_t shellPid = spawnShell();

    for(volatile int i = 0; i == 0;){
        int status = 0;
        if(got_sigint) {
            got_sigint = 0;
            systemReboot();
        }
        if(got_sigusr1) {
            got_sigusr1 = 0;
            systemShutdown();
        }
        long reaped = wait4(-1, &status, 0, 0);
        if (reaped == shellPid) {
            write(STDERR_FILENO, "init: /bin/sh exited, respawning...\n", strlen("init: /bin/sh exited, respawning...\n"));
            shellPid = spawnShell();
        }
        if (reaped < 0) {
            if (errno == EINTR)
                continue;
            if (errno == ECHILD) {
                pause();
                continue;
            }
            continue;
        }
    }
}