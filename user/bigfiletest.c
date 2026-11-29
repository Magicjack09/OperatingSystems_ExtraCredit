// [TOPIC 4: BIGFILE]
#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define BLK 1024

static char buf[BLK];

int
main(int argc, char *argv[])
{
  int target = 5000;
  if (argc > 1)
    target = atoi(argv[1]);

  unlink("big.file");
  int fd = open("big.file", O_CREATE | O_WRONLY);
  if (fd < 0) {
    printf("bigfiletest: cannot create big.file\n");
    exit(1);
  }

  printf("writing up to %d blocks (one dot = 100 blocks)\n", target);
  int t0 = uptime();
  int blocks = 0;
  while (blocks < target) {
    *(int *)buf = blocks; // tag each block with its number
    if (write(fd, buf, BLK) != BLK)
      break;
    blocks++;
    if (blocks % 100 == 0)
      printf(".");
  }
  printf("\nwrote %d blocks in %d ticks\n", blocks, uptime() - t0);
  if (blocks < target)
    printf("write failed at block %d -> that is the maximum file size (MAXFILE)\n",
           blocks);
  close(fd);

  struct stat st;
  if (stat("big.file", &st) == 0)
    printf("file size: %d bytes\n", (int)st.size);

  // read back and verify every block has the right number in it
  fd = open("big.file", O_RDONLY);
  int bad = 0;
  for (int i = 0; i < blocks; i++) {
    if (read(fd, buf, BLK) != BLK || *(int *)buf != i)
      bad++;
  }
  close(fd);
  printf("verify: %d blocks checked, %d errors\n", blocks, bad);

  unlink("big.file");
  printf("big.file removed (itrunc freed its blocks)\n");
  exit(0);
}