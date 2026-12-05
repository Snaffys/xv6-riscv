#include "kernel/types.h"
#include "user/user.h"

#define PAGE_SIZE 4096
#define HEAP_SIZE (3 * PAGE_SIZE)
#define PAGE_ACCESSED (1 << 6)
#define PAGE_DIRTY    (1 << 7)

static volatile int global_value = 10;

int
main(void)
{
  pgprint();

  volatile int stack_value = 20;
  volatile int stack_array[4] = {1, 2, 3, 4};

  volatile char *heap_array = sbrk(HEAP_SIZE);
  if (heap_array == (char *)-1) {
    fprintf(2, "pagetest: could not allocate heap memory\n");
    exit(1);
  }

  pgprint();

  for (int offset = 0; offset < HEAP_SIZE; offset += PAGE_SIZE)
    printf("heap_array[%d]: %p\n", offset, (void *)&heap_array[offset]);

  // Сбросить флаги A и D на страницах с тестовыми данными.
  const int flags = (1 << 6) | (1 << 7);
  if (pgclear((void *)&global_value, sizeof global_value, flags) < 0 ||
      pgclear((void *)&stack_value, sizeof stack_value, flags) < 0 ||
      pgclear((void *)&stack_array[0], sizeof stack_array, flags) < 0 ||
      pgclear((void *)heap_array, HEAP_SIZE, flags) < 0) {
    fprintf(2, "pagetest: could not clear page flags\n");
    exit(1);
  }

  pgprint();

  // Прочитать данные для последующей проверки флага A.
  (void)global_value;
  (void)stack_value;
  (void)stack_array[0];

  for (int offset = 0; offset < HEAP_SIZE; offset += PAGE_SIZE)
    (void)heap_array[offset];

  pgprint();
  // Проверить флаг A у страниц, из которых прочитали данные.
  if (pgcheck((void *)&global_value, sizeof global_value, PAGE_ACCESSED) != 1 ||
      pgcheck((void *)&stack_value, sizeof stack_value, PAGE_ACCESSED) != 1 ||
      pgcheck((void *)&stack_array[0], sizeof stack_array[0], PAGE_ACCESSED) != 1) {
    fprintf(2, "pagetest: expected A on pages with global and stack data\n");
    exit(1);
  }

  for (int offset = 0; offset < HEAP_SIZE; offset += PAGE_SIZE) {
    if (pgcheck((void *)&heap_array[offset], 1, PAGE_ACCESSED) != 1) {
      fprintf(2, "pagetest: expected A at heap offset %d\n", offset);
      exit(1);
    }
  }

  global_value = 11;
  stack_value = 21;
  stack_array[0] = 2;

  for (int offset = 0; offset < HEAP_SIZE; offset += PAGE_SIZE)
    heap_array[offset] = 1;

  pgprint();
  // Проверить флаг D у страниц, в которые записали данные.
  if (pgcheck((void *)&global_value, sizeof global_value, PAGE_DIRTY) != 1 ||
      pgcheck((void *)&stack_value, sizeof stack_value, PAGE_DIRTY) != 1 ||
      pgcheck((void *)&stack_array[0], sizeof stack_array[0], PAGE_DIRTY) != 1) {
    fprintf(2, "pagetest: expected D on pages with global and stack data\n");
    exit(1);
  }

  for (int offset = 0; offset < HEAP_SIZE; offset += PAGE_SIZE) {
    if (pgcheck((void *)&heap_array[offset], 1, PAGE_DIRTY) != 1) {
      fprintf(2, "pagetest: expected D at heap offset %d\n", offset);
      exit(1);
    }
  }

  if (sbrk(-HEAP_SIZE) == (char *)-1) {
    fprintf(2, "pagetest: could not release heap memory\n");
    exit(1);
  }

  pgprint();

  exit(0);
}
