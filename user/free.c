#include "kernel/types.h"
#include "kernel/sysinfo.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  struct sysinfo info;

  if (sysinfo(&info) < 0) {
    fprintf(2, "free: sysinfo falhou\n");
    exit(1);
  }
  printf("total: %d KB\n", (int)(info.totalmem / 1024));
  printf("usado: %d KB\n", (int)((info.totalmem - info.freemem) / 1024));
  printf("livre: %d KB\n", (int)(info.freemem / 1024));
  exit(0);
}