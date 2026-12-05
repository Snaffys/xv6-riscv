#include "kernel/types.h"
#include "user/user.h"

#define PAGE_SIZE 4096
#define HEAP_SIZE (3 * PAGE_SIZE)

static volatile int global_value = 10;

int
main(void)
{
  volatile int stack_value = 20;
  volatile int stack_array[4] = {1, 2, 3, 4};

  printf("global_value:   %p\n", (void *)&global_value);
  printf("stack_value:    %p\n", (void *)&stack_value);
  printf("stack_array[0]: %p\n", (void *)&stack_array[0]);

  volatile char *heap_array = sbrk(HEAP_SIZE);
  if (heap_array == (char *)-1) {
    fprintf(2, "pagetest: could not allocate heap memory\n");
    exit(1);
  }

  for (int offset = 0; offset < HEAP_SIZE; offset += PAGE_SIZE)
    printf("heap_array[%d]: %p\n", offset, (void *)&heap_array[offset]);

  int sum = global_value + stack_value + stack_array[0];
  for (int offset = 0; offset < HEAP_SIZE; offset += PAGE_SIZE)
    sum += heap_array[offset];
  printf("sum after reads: %d\n", sum); // Expected: 31.

  // Print the page table after reads when the system call is available.

  global_value = 11;
  stack_value = 21;
  stack_array[0] = 2;

  for (int offset = 0; offset < HEAP_SIZE; offset += PAGE_SIZE)
    heap_array[offset] = 1;

  // Print the page table after writes when the system call is available.

  if (sbrk(-HEAP_SIZE) == (char *)-1) {
    fprintf(2, "pagetest: could not release heap memory\n");
    exit(1);
  }

  exit(0);
}
