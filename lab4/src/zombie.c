#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
  pid_t child_pid = fork();

  if (child_pid < 0) {
    perror("fork failed");
    return 1;
  } else if (child_pid == 0) {
    printf("[Child] PID = %d started and immediately exiting to become a zombie...\n", getpid());
    exit(0);
  } else {
    printf("[Parent] PID = %d created child PID = %d.\n", getpid(), child_pid);
    sleep(1);

    printf("\n--- Process status BEFORE wait() (child is a ZOMBIE 'Z' / <defunct>) ---\n");
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "ps -o pid,ppid,stat,cmd -p %d,%d", getpid(), child_pid);
    system(cmd);

    int status;
    waitpid(child_pid, &status, 0);
    printf("\n[Parent] Called waitpid() for child PID = %d. Zombie process cleaned up!\n", child_pid);

    printf("\n--- Process status AFTER wait() (zombie is gone) ---\n");
    system(cmd);
  }

  return 0;
}
