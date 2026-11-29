// [TOPIC 3: COW] Test program: copy-on-write fork vs the original fork.
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define PG 4096

int
main(int argc, char *argv[])
{
  // ---------- Part 1: fork a process that uses most of memory ----------
  // xv6 has 128 MB of RAM. The parent uses 72 MB, so the original fork
  // would need another 72 MB and must fail. Copy-on-write only needs
  // page tables, so it succeeds.
  int npages = (72 * 1024 * 1024) / PG;
  printf("== Part 1: fork a process that uses 72 MB (xv6 has 128 MB) ==\n");
  char *mem = sbrk(npages * PG);
  if (mem == SBRK_ERROR) {
    printf("sbrk failed\n");
    exit(1);
  }
  for (int i = 0; i < npages; i++)
    mem[i * PG] = 'P';
  printf("parent allocated and touched %d pages\n", npages);

  int pid = fork();
  if (pid < 0) {
    printf("fork FAILED: no memory to copy %d pages\n", npages);
    printf("(expected with the original eager-copy fork)\n");
  } else if (pid == 0) {
    int w = npages / 2;
    for (int i = 0; i < w; i++)
      mem[i * PG] = 'C'; // each first write copies one page
    printf("[child] fork succeeded; wrote %d pages (copied on write)\n", w);
    exit(0);
  } else {
    wait(0);
    int bad = 0;
    for (int i = 0; i < npages; i++)
      if (mem[i * PG] != 'P')
        bad++;
    if (bad)
      printf("FAIL: %d of the child's writes leaked into the parent\n", bad);
    else
      printf("OK: parent memory unchanged (processes still isolated)\n");
  }
  sbrk(-npages * PG);

  // ---------- Part 2: how long does fork take? ----------
  int big = 2000, nforks = 20;
  printf("\n== Part 2: %d forks of a %d-page (8 MB) process ==\n", nforks, big);
  mem = sbrk(big * PG);
  if (mem == SBRK_ERROR) {
    printf("sbrk failed\n");
    exit(1);
  }
  for (int i = 0; i < big; i++)
    mem[i * PG] = 'x';

  int t0 = uptime();
  for (int k = 0; k < nforks; k++) {
    pid = fork();
    if (pid < 0) {
      printf("fork failed at %d\n", k);
      break;
    }
    if (pid == 0)
      exit(0);
    wait(0);
  }
  printf("%d forks took %d ticks\n", nforks, uptime() - t0);
  exit(0);
}