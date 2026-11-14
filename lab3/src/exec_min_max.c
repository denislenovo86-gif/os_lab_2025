#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char **argv) {
  if (argc != 3) {
    printf("Usage: %s seed arraysize\n", argv[0]);
    return 1;
  }

  // создаем дочерний процесс
  pid_t pid = fork();
  if (pid < 0) {
    perror("fork failed");
    return 1;
  } else if (pid == 0) {
    // в дочернем процессе запускаем sequential_min_max через execl
    execl("./sequential_min_max", "./sequential_min_max", argv[1], argv[2], NULL);
    perror("exec failed");
    exit(1);
  } else {
    // родитель ждет пока дочерний процесс отработает
    int status;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status)) {
      return WEXITSTATUS(status);
    }
  }

  return 0;
}
