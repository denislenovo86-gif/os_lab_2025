#include <getopt.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

// структура аргументов для каждого потока
struct FactorialTask {
  uint64_t from;
  uint64_t to;
  uint64_t mod;
  uint64_t *shared_res;
  pthread_mutex_t *lock;
};

void * calc_part(void *arg) {
  struct FactorialTask *task = (struct FactorialTask *)arg;
  uint64_t part = 1;

  // сначала перемножаем свой отрезок чисел локально без блокировок
  for (uint64_t x = task->from; x <= task->to; x++) {
    part = (part * (x % task->mod)) % task->mod;
  }

  // синхронизируем запись в общий результат через мьютекс
  pthread_mutex_lock(task->lock);
  *(task->shared_res) = (*(task->shared_res) * part) % task->mod;
  pthread_mutex_unlock(task->lock);

  return NULL;
}

int main(int argc, char **argv) {
  long long k = -1;
  int pnum = -1;
  long long mod = -1;

  static struct option long_opts[] = {
      {"k", required_argument, 0, 'k'},
      {"pnum", required_argument, 0, 'p'},
      {"mod", required_argument, 0, 'm'},
      {0, 0, 0, 0}};

  // разбираем аргументы -k, --pnum и --mod
  int opt;
  int opt_idx = 0;
  while ((opt = getopt_long(argc, argv, "k:p:m:", long_opts, &opt_idx)) != -1) {
    switch (opt) {
      case 'k':
        k = atoll(optarg);
        break;
      case 'p':
        pnum = atoi(optarg);
        break;
      case 'm':
        mod = atoll(optarg);
        break;
      default:
        printf("Usage: %s -k <num> --pnum=<num> --mod=<num>\n", argv[0]);
        return 1;
    }
  }

  if (k < 0 || pnum <= 0 || mod <= 0) {
    printf("Usage: %s -k <num> --pnum=<num> --mod=<num>\n", argv[0]);
    return 1;
  }

  uint64_t result = 1 % (uint64_t)mod;
  if (k <= 1) {
    printf("Result (%lld! mod %lld) = %llu\n", k, mod, (unsigned long long)result);
    return 0;
  }

  if (pnum > k) {
    pnum = (int)k;
  }

  pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
  pthread_t *threads = malloc(sizeof(pthread_t) * pnum);
  struct FactorialTask *tasks = malloc(sizeof(struct FactorialTask) * pnum);

  uint64_t chunk = (uint64_t)k / (uint64_t)pnum;

  // делим числа от 1 до k между потоками
  for (int i = 0; i < pnum; i++) {
    tasks[i].from = (uint64_t)i * chunk + 1;
    tasks[i].to = (i == pnum - 1) ? (uint64_t)k : (uint64_t)(i + 1) * chunk;
    tasks[i].mod = (uint64_t)mod;
    tasks[i].shared_res = &result;
    tasks[i].lock = &mutex;

    if (pthread_create(&threads[i], NULL, calc_part, &tasks[i]) != 0) {
      perror("pthread_create");
      free(threads);
      free(tasks);
      return 1;
    }
  }

  // дожидаемся завершения всех потоков
  for (int i = 0; i < pnum; i++) {
    pthread_join(threads[i], NULL);
  }

  printf("Result (%lld! mod %lld) = %llu\n", k, mod, (unsigned long long)result);

  pthread_mutex_destroy(&mutex);
  free(threads);
  free(tasks);
  return 0;
}
