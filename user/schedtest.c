// [TOPIC 2: FCFS] Test program: compare Round Robin vs FCFS
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define MAXP 8

// Burn CPU time: 'units' rounds of a busy loop.
static void
spin(int units)
{
  for (int u = 0; u < units; u++)
    for (volatile int i = 0; i < 10000000; i++)
      ;
}

int
main(int argc, char *argv[])
{
  int burst[MAXP] = {24, 3, 3};
  int n = 3, mult = 1, a = 1;
  int pids[MAXP];

  if (a < argc && argv[a][0] == 'x') {
    mult = atoi(argv[a] + 1);
    if (mult < 1)
      mult = 1;
    a++;
  }
  if (a < argc) {
    n = 0;
    for (; a < argc && n < MAXP; a++)
      burst[n++] = atoi(argv[a]);
  }

  printf("schedtest: %d processes, bursts (units):", n);
  for (int i = 0; i < n; i++)
    printf(" P%d=%d", i + 1, burst[i]);
  printf("\n");

  int start = uptime();
  for (int i = 0; i < n; i++) {
    int pid = fork();
    if (pid < 0) {
      printf("fork failed\n");
      exit(1);
    }
    if (pid == 0) {
      spin(burst[i] * mult);
      printf("  P%d finished at tick %d\n", i + 1, uptime() - start);
      exit(0);
    }
    pids[i] = pid;
  }

  int rt[MAXP], wt[MAXP];
  for (int i = 0; i < MAXP; i++)
    rt[i] = wt[i] = 0;
  for (int k = 0; k < n; k++) {
    int r, w;
    int pid = waitx(0, &r, &w);
    for (int i = 0; i < n; i++)
      if (pids[i] == pid) {
        rt[i] = r;
        wt[i] = w;
      }
  }

  printf("\nmeasured (ticks):\n");
  int sum_w = 0, sum_t = 0;
  for (int i = 0; i < n; i++) {
    printf("  P%d: burst(run)=%d  waiting=%d  turnaround=%d\n", i + 1, rt[i],
           wt[i], rt[i] + wt[i]);
    sum_w += wt[i];
    sum_t += rt[i] + wt[i];
  }
  printf("  AVERAGE waiting=%d  turnaround=%d  (total elapsed %d ticks)\n",
         sum_w / n, sum_t / n, uptime() - start);

  // Textbook FCFS prediction in burst units: each process waits for the
  // bursts of everyone that arrived before it.
  printf("\ntextbook FCFS prediction (units):\n");
  int before = 0, sum_tw = 0;
  for (int i = 0; i < n; i++) {
    printf("  P%d waits %d\n", i + 1, before);
    sum_tw += before;
    before += burst[i];
  }
  printf("  AVERAGE waiting = %d/%d = %d units\n", sum_tw, n, sum_tw / n);
  exit(0);
}