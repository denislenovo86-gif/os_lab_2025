#include <ctype.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>

#include <getopt.h>

#include "find_min_max.h"
#include "utils.h"

// массив pid дочерних процессов, чтобы можно было убить их по таймауту
static pid_t *child_pids = NULL;
static int global_pnum = 0;

// обработчик сигнала SIGALRM: отправляет SIGKILL всем дочерним процессам
void KillChildren(int signum) {
  (void)signum;
  printf("Timeout expired! Sending SIGKILL to child processes...\n");
  for (int i = 0; i < global_pnum; i++) {
    if (child_pids[i] > 0) {
      kill(child_pids[i], SIGKILL);
    }
  }
}

int main(int argc, char **argv) {
  int seed = -1;
  int array_size = -1;
  int pnum = -1;
  int timeout = -1;
  bool with_files = false;

  while (true) {
    int current_optind = optind ? optind : 1;
    (void)current_optind;

    static struct option options[] = {{"seed", required_argument, 0, 0},
                                      {"array_size", required_argument, 0, 0},
                                      {"pnum", required_argument, 0, 0},
                                      {"by_files", no_argument, 0, 'f'},
                                      {"timeout", required_argument, 0, 0},
                                      {0, 0, 0, 0}};

    int option_index = 0;
    int c = getopt_long(argc, argv, "f", options, &option_index);

    if (c == -1) break;

    switch (c) {
      case 0:
        switch (option_index) {
          case 0:
            seed = atoi(optarg);
            if (seed <= 0) {
              printf("seed is a positive number\n");
              return 1;
            }
            break;
          case 1:
            array_size = atoi(optarg);
            if (array_size <= 0) {
              printf("array_size is a positive number\n");
              return 1;
            }
            break;
          case 2:
            pnum = atoi(optarg);
            if (pnum <= 0) {
              printf("pnum is a positive number\n");
              return 1;
            }
            break;
          case 3:
            with_files = true;
            break;
          case 4:
            // считываем необязательный параметр --timeout
            timeout = atoi(optarg);
            if (timeout <= 0) {
              printf("timeout is a positive number\n");
              return 1;
            }
            break;

          default:
            printf("Index %d is out of options\n", option_index);
        }
        break;
      case 'f':
        with_files = true;
        break;

      case '?':
        break;

      default:
        printf("getopt returned character code 0%o?\n", c);
    }
  }

  if (optind < argc) {
    printf("Has at least one no option argument\n");
    return 1;
  }

  if (seed == -1 || array_size == -1 || pnum == -1) {
    printf("Usage: %s --seed \"num\" --array_size \"num\" --pnum \"num\" [--timeout \"num\"] [--by_files]\n",
           argv[0]);
    return 1;
  }

  int *array = malloc(sizeof(int) * array_size);
  GenerateArray(array, array_size, seed);
  int active_child_processes = 0;

  child_pids = calloc(pnum, sizeof(pid_t));
  global_pnum = pnum;

  int (*pipes)[2] = NULL;
  if (!with_files) {
    pipes = malloc(sizeof(int[2]) * pnum);
    for (int i = 0; i < pnum; i++) {
      if (pipe(pipes[i]) == -1) {
        printf("Pipe failed!\n");
        return 1;
      }
    }
  }

  struct timeval start_time;
  gettimeofday(&start_time, NULL);

  // если задан таймаут, ставим обработчик на SIGALRM и запускаем таймер alarm
  if (timeout > 0) {
    signal(SIGALRM, KillChildren);
    alarm(timeout);
  }

  int step = array_size / pnum;

  for (int i = 0; i < pnum; i++) {
    pid_t child_pid = fork();
    if (child_pid >= 0) {
      active_child_processes += 1;
      if (child_pid == 0) {
        unsigned int begin = i * step;
        unsigned int end = (i == pnum - 1) ? (unsigned int)array_size : (unsigned int)((i + 1) * step);

        struct MinMax local_min_max = GetMinMax(array, begin, end);

        if (with_files) {
          char filename[64];
          snprintf(filename, sizeof(filename), "min_max_%d.txt", i);
          FILE *fp = fopen(filename, "w");
          if (fp == NULL) {
            printf("Failed to open file %s for writing\n", filename);
            free(array);
            free(child_pids);
            return 1;
          }
          fprintf(fp, "%d %d\n", local_min_max.min, local_min_max.max);
          fclose(fp);
        } else {
          close(pipes[i][0]);
          write(pipes[i][1], &local_min_max, sizeof(struct MinMax));
          close(pipes[i][1]);
          free(pipes);
        }
        free(array);
        free(child_pids);
        return 0;
      } else {
        // сохраняем pid дочернего процесса в родителе
        child_pids[i] = child_pid;
        if (!with_files) {
          close(pipes[i][1]);
        }
      }

    } else {
      printf("Fork failed!\n");
      return 1;
    }
  }

  // неблокирующее ожидание дочерних процессов через WNOHANG
  while (active_child_processes > 0) {
    int status = 0;
    pid_t finished_pid = waitpid(-1, &status, WNOHANG);
    if (finished_pid > 0) {
      for (int i = 0; i < pnum; i++) {
        if (child_pids[i] == finished_pid) {
          child_pids[i] = 0;
          break;
        }
      }
      active_child_processes -= 1;
    } else if (finished_pid == 0) {
      usleep(1000);
    } else {
      break;
    }
  }

  // отключаем таймер, если все процессы уже завершились
  if (timeout > 0) {
    alarm(0);
  }

  struct MinMax min_max;
  min_max.min = INT_MAX;
  min_max.max = INT_MIN;

  for (int i = 0; i < pnum; i++) {
    int min = INT_MAX;
    int max = INT_MIN;

    if (with_files) {
      char filename[64];
      snprintf(filename, sizeof(filename), "min_max_%d.txt", i);
      FILE *fp = fopen(filename, "r");
      if (fp != NULL) {
        if (fscanf(fp, "%d %d", &min, &max) == 2) {
          if (min < min_max.min) min_max.min = min;
          if (max > min_max.max) min_max.max = max;
        }
        fclose(fp);
        remove(filename);
      }
    } else {
      struct MinMax local_min_max;
      ssize_t bytes_read = read(pipes[i][0], &local_min_max, sizeof(struct MinMax));
      close(pipes[i][0]);
      if (bytes_read == sizeof(struct MinMax)) {
        min = local_min_max.min;
        max = local_min_max.max;
        if (min < min_max.min) min_max.min = min;
        if (max > min_max.max) min_max.max = max;
      }
    }
  }

  if (!with_files) {
    free(pipes);
  }
  free(child_pids);

  struct timeval finish_time;
  gettimeofday(&finish_time, NULL);

  double elapsed_time = (finish_time.tv_sec - start_time.tv_sec) * 1000.0;
  elapsed_time += (finish_time.tv_usec - start_time.tv_usec) / 1000.0;

  free(array);

  printf("Min: %d\n", min_max.min);
  printf("Max: %d\n", min_max.max);
  printf("Elapsed time: %fms\n", elapsed_time);
  fflush(NULL);
  return 0;
}
