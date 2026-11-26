#include "kernel/types.h"
#include "kernel/pinfo.h"
#include "user/user.h"

// State names matching enum procstate in kernel/proc.h:
// UNUSED=0, USED=1, SLEEPING=2, RUNNABLE=3, RUNNING=4, ZOMBIE=5
static char *states[] = {
    "unused", "used", "sleep", "runble", "run", "zombie",
};

int
main(int argc, char *argv[])
{
  struct pinfo procs[64]; // NPROC = 64
  int n;

  n = getprocs(procs, 64);
  if (n < 0) {
    printf("ps: getprocs failed\n");
    exit(1);
  }

  printf("PID\tPPID\tSTATE\tSIZE\tNAME\n");
  for (int i = 0; i < n; i++) {
    char *st;
    if (procs[i].state >= 0 && procs[i].state <= 5)
      st = states[procs[i].state];
    else
      st = "???";
    printf("%d\t%d\t%s\t%ld\t%s\n", procs[i].pid, procs[i].ppid, st,
           procs[i].sz, procs[i].name);
  }

  exit(0);
}
