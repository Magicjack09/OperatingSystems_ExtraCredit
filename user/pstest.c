// [TOPIC 1: waitx] Test program.
// Three children behave differently; waitx() shows how long each one
// ran (rtime) and how long it was alive but not running (wtime).
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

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
  char *kind[3] = {"sleeper (I/O-like)", "CPU-bound", "mixed"};
  int pids[3];

  printf("pstest: parent pid %d creating 3 children\n", getpid());
  for (int i = 0; i < 3; i++) {
    int pid = fork();
    if (pid < 0) {
      printf("fork failed\n");
      exit(1);
    }
    if (pid == 0) {
      if (i == 0) {
        pause(30); // mostly sleeping (pause = sleep in this xv6 version)
      } else if (i == 1) {
        spin(30); // computing the whole time
      } else {
        pause(10); // a bit of both
        spin(15);
      }
      exit(10 + i);
    }
    pids[i] = pid;
    printf("  child %d = pid %d, %s\n", i, pid, kind[i]);
  }

  printf("\nreaping children with waitx():\n");
  for (int k = 0; k < 3; k++) {
    int status, rt, wt;
    int pid = waitx(&status, &rt, &wt);
    for (int i = 0; i < 3; i++)
      if (pids[i] == pid)
        printf("  pid %d (%s): exit=%d  rtime=%d  wtime=%d ticks\n", pid,
               kind[i], status, rt, wt);
  }
  printf("(wtime = time alive but not running: sleeping + waiting for CPU)\n");
  exit(0);
}