#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "kernel/param.h"
#include "kernel/stat.h"
#include "user/user.h"

#define FACTOR     6364136223846793005
#define INCREMENT  1442695040888963407
#define CHUNK_SIZE 4096

static uint64 item;

uint64
next_item()
{
  item = FACTOR * item + INCREMENT;
  return item;
}

void
fill_buf(char *buf, int size)
{
  uint64 *p = (uint64 *)buf;
  int count = size / sizeof(uint64);
  for (int i = 0; i < count; ++i) {
    p[i] = next_item();
  }
  int rem = size % sizeof(uint64);
  if (rem > 0) {
    uint64 last = next_item();
    memmove(buf + count * sizeof(uint64), &last, rem);
  }
}

// Возврат номера первого несовпавшего байта или -1, если равны
int
cmp_bufs(char *buf1, char *buf2, int size)
{
  for (int i = 0; i < size; ++i) {
    if (buf1[i] != buf2[i])
      return i;
  }
  return -1;
}

int
main(int argc, char *argv[])
{
  if (argc != 5) {
    fprintf(2, "Usage: lftest <mode> <filename> <size> <seed>\n");
    exit(1);
  }

  int size = atoi(argv[3]);
  if (size <= 0) {
    fprintf(2, "Size must be greater than zero\n");
    exit(1);
  }
  item = atoi(argv[4]);

  if (strcmp(argv[1], "create") == 0) {
    int fd = open(argv[2], O_CREATE | O_WRONLY);
    if (fd < 0) {
      fprintf(2, "Cannot create file\n");
      exit(1);
    }

    char *buf = malloc(CHUNK_SIZE);
    if (buf == 0) {
      fprintf(2, "Cannot allocate memory\n");
      close(fd);
      exit(1);
    }

    while (size > 0) {
      int to_write = CHUNK_SIZE;
      if (size < CHUNK_SIZE)
        to_write -= CHUNK_SIZE - size;
      int not_dynamic_to_write = to_write;
      fill_buf(buf, to_write);
      while (to_write > 0) {
        int written =
          write(fd, buf + (not_dynamic_to_write - to_write), to_write);
        to_write -= written;
        size -= written;
      }
    }

    free(buf);
    close(fd);
    fprintf(1, "File successfully created\n");
    exit(0);
  } else if (strcmp(argv[1], "verify") == 0) {
    int fd = open(argv[2], O_RDONLY);
    if (fd < 0) {
      fprintf(2, "Cannot open file\n");
      exit(1);
    }

    struct stat st;
    if (fstat(fd, &st) < 0) {
      fprintf(2, "Cannot get filestat\n");
      exit(1);
    }
    if (st.size != size) {
      fprintf(2, "Incorrect size of file\n");
      exit(1);
    }

    char *buf = malloc(CHUNK_SIZE);
    if (buf == 0) {
      fprintf(2, "Cannot allocate memory\n");
      close(fd);
      exit(1);
    }
    char *probe_buf = malloc(CHUNK_SIZE);
    if (probe_buf == 0) {
      fprintf(2, "Cannot allocate memory\n");
      free(buf);
      close(fd);
      exit(1);
    }

    while (size > 0) {
      int to_read = CHUNK_SIZE;
      if (size < CHUNK_SIZE)
        to_read -= CHUNK_SIZE - size;
      int not_dynamic_to_read = to_read;
      fill_buf(probe_buf, to_read);
      while (to_read > 0) {
        int readed = read(fd, buf + (not_dynamic_to_read - to_read), to_read);
        to_read -= readed;
        size -= readed;
      }
      int i;
      if ((i = cmp_bufs(probe_buf, buf, not_dynamic_to_read)) != -1) {
        free(probe_buf);
        free(buf);
        close(fd);
        fprintf(1, "File incorrect. First incorrect byte - %d\n",
                atoi(argv[3]) - size - not_dynamic_to_read + i);
        exit(0);
      }
    }

    free(probe_buf);
    free(buf);
    close(fd);
    fprintf(1, "File correct\n");
    exit(0);
  } else {
    fprintf(2, "Mode must be 'create' or 'verify'\n");
    exit(1);
  }
}