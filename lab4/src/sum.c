#include "sum.h"

// считаем сумму элементов массива на участке [begin, end)
int Sum(const struct SumArgs *args) {
  int sum = 0;
  for (int i = args->begin; i < args->end; i++) {
    sum += args->array[i];
  }
  return sum;
}
