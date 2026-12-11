#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

// два ресурса (мьютекса), которые потоки будут захватывать в разном порядке
pthread_mutex_t lock_a = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t lock_b = PTHREAD_MUTEX_INITIALIZER;

void *worker_first(void *arg) {
  (void)arg;
  // первый поток берет lock_a, а затем пытается взять lock_b
  pthread_mutex_lock(&lock_a);
  printf("[Поток 1] Захватил lock_a\n");

  sleep(1);

  printf("[Поток 1] Пытается захватить lock_b...\n");
  pthread_mutex_lock(&lock_b);
  printf("[Поток 1] Захватил lock_b\n");

  pthread_mutex_unlock(&lock_b);
  pthread_mutex_unlock(&lock_a);
  return NULL;
}

void *worker_second(void *arg) {
  (void)arg;
  // второй поток берет lock_b, а затем ждет lock_a -> взаимная блокировка (deadlock)
  pthread_mutex_lock(&lock_b);
  printf("[Поток 2] Захватил lock_b\n");

  sleep(1);

  printf("[Поток 2] Пытается захватить lock_a...\n");
  pthread_mutex_lock(&lock_a);
  printf("[Поток 2] Захватил lock_a\n");

  pthread_mutex_unlock(&lock_a);
  pthread_mutex_unlock(&lock_b);
  return NULL;
}

int main(void) {
  pthread_t t1, t2;

  pthread_create(&t1, NULL, worker_first, NULL);
  pthread_create(&t2, NULL, worker_second, NULL);

  pthread_join(t1, NULL);
  pthread_join(t2, NULL);

  return 0;
}
