#include <errno.h>
#include <getopt.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include "modulo.h"

struct Server {
  char ip[255];
  int port;
};

// данные для потока, работающего со своим сервером
struct ClientJob {
  struct Server target;
  uint64_t begin;
  uint64_t end;
  uint64_t mod;
  uint64_t part_ans;
};

bool ConvertStringToUI64(const char *str, uint64_t *val) {
  char *end = NULL;
  errno = 0;
  unsigned long long i = strtoull(str, &end, 10);
  if (errno == ERANGE) {
    fprintf(stderr, "Out of uint64_t range: %s\n", str);
    return false;
  }

  if (errno != 0)
    return false;

  *val = i;
  return true;
}

// отдельный поток подключается к серверу по TCP, отправляет задание и ждет ответ
void *RunServerRequest(void *arg) {
  struct ClientJob *job = (struct ClientJob *)arg;
  job->part_ans = 1;

  struct hostent *hostname = gethostbyname(job->target.ip);
  if (hostname == NULL) {
    fprintf(stderr, "gethostbyname failed with %s\n", job->target.ip);
    exit(1);
  }

  struct sockaddr_in server;
  server.sin_family = AF_INET;
  server.sin_port = htons(job->target.port);
  server.sin_addr.s_addr = *((unsigned long *)hostname->h_addr);

  int sck = socket(AF_INET, SOCK_STREAM, 0);
  if (sck < 0) {
    fprintf(stderr, "Socket creation failed!\n");
    exit(1);
  }

  if (connect(sck, (struct sockaddr *)&server, sizeof(server)) < 0) {
    fprintf(stderr, "Connection failed (%s:%d)\n", job->target.ip, job->target.port);
    close(sck);
    exit(1);
  }

  // упаковываем границы [begin, end] и модуль mod в буфер из трех uint64_t
  char task[sizeof(uint64_t) * 3];
  memcpy(task, &job->begin, sizeof(uint64_t));
  memcpy(task + sizeof(uint64_t), &job->end, sizeof(uint64_t));
  memcpy(task + 2 * sizeof(uint64_t), &job->mod, sizeof(uint64_t));

  if (send(sck, task, sizeof(task), 0) < 0) {
    fprintf(stderr, "Send failed\n");
    close(sck);
    exit(1);
  }

  char response[sizeof(uint64_t)];
  if (recv(sck, response, sizeof(response), 0) < 0) {
    fprintf(stderr, "Recieve failed\n");
    close(sck);
    exit(1);
  }

  memcpy(&job->part_ans, response, sizeof(uint64_t));
  close(sck);
  return NULL;
}

int main(int argc, char **argv) {
  uint64_t k = -1;
  uint64_t mod = -1;
  // буфер 255 символов, т.к. максимальная длина имени файла в ФС Linux равна 255 байтам (NAME_MAX)
  char servers[255] = {'\0'};

  while (true) {
    static struct option options[] = {{"k", required_argument, 0, 0},
                                      {"mod", required_argument, 0, 0},
                                      {"servers", required_argument, 0, 0},
                                      {0, 0, 0, 0}};

    int option_index = 0;
    int c = getopt_long(argc, argv, "", options, &option_index);

    if (c == -1)
      break;

    switch (c) {
    case 0: {
      switch (option_index) {
      case 0:
        if (!ConvertStringToUI64(optarg, &k) || k == 0) {
          fprintf(stderr, "k must be a positive number\n");
          return 1;
        }
        break;
      case 1:
        if (!ConvertStringToUI64(optarg, &mod) || mod == 0) {
          fprintf(stderr, "mod must be a positive number\n");
          return 1;
        }
        break;
      case 2:
        snprintf(servers, sizeof(servers), "%s", optarg);
        break;
      default:
        printf("Index %d is out of options\n", option_index);
      }
    } break;

    case '?':
      printf("Arguments error\n");
      break;
    default:
      fprintf(stderr, "getopt returned character code 0%o?\n", c);
    }
  }

  if (k == (uint64_t)-1 || mod == (uint64_t)-1 || !strlen(servers)) {
    fprintf(stderr, "Using: %s --k 1000 --mod 5 --servers /path/to/file\n",
            argv[0]);
    return 1;
  }

  // считываем адреса серверов в формате ip:port из указанного файла
  FILE *f = fopen(servers, "r");
  if (!f) {
    fprintf(stderr, "Failed to open file %s\n", servers);
    return 1;
  }

  unsigned int servers_num = 0;
  unsigned int max_servers = 8;
  struct Server *to = malloc(sizeof(struct Server) * max_servers);
  char buf[256];

  while (fgets(buf, sizeof(buf), f) != NULL) {
    char host[255];
    int port = 0;
    if (sscanf(buf, "%254[^:]:%d", host, &port) == 2) {
      if (servers_num == max_servers) {
        max_servers *= 2;
        to = realloc(to, sizeof(struct Server) * max_servers);
      }
      snprintf(to[servers_num].ip, sizeof(to[servers_num].ip), "%s", host);
      to[servers_num].port = port;
      servers_num++;
    }
  }
  fclose(f);

  if (servers_num == 0) {
    fprintf(stderr, "Servers list is empty\n");
    free(to);
    return 1;
  }

  if (servers_num > k) {
    servers_num = (unsigned int)k;
  }

  // запускаем обращение ко всем серверам параллельно в отдельных потоках
  pthread_t *threads = malloc(sizeof(pthread_t) * servers_num);
  struct ClientJob *jobs = malloc(sizeof(struct ClientJob) * servers_num);
  uint64_t chunk = k / servers_num;

  for (unsigned int i = 0; i < servers_num; i++) {
    jobs[i].target = to[i];
    jobs[i].begin = i * chunk + 1;
    jobs[i].end = (i == servers_num - 1) ? k : (i + 1) * chunk;
    jobs[i].mod = mod;
    jobs[i].part_ans = 1;

    if (pthread_create(&threads[i], NULL, RunServerRequest, &jobs[i]) != 0) {
      fprintf(stderr, "pthread_create error\n");
      return 1;
    }
  }

  // дожидаемся ответов от всех серверов и объединяем частичные произведения
  uint64_t final_ans = 1 % mod;
  for (unsigned int i = 0; i < servers_num; i++) {
    pthread_join(threads[i], NULL);
    printf("Partial from %s:%d -> %llu\n",
           jobs[i].target.ip, jobs[i].target.port,
           (unsigned long long)jobs[i].part_ans);
    final_ans = MultModulo(final_ans, jobs[i].part_ans, mod);
  }

  printf("answer: %llu\n", (unsigned long long)final_ans);

  free(threads);
  free(jobs);
  free(to);

  return 0;
}
