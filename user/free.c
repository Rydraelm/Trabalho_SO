#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  printf("free: ainda nao implementado (ret=%d)\n", sysinfo(0));
  exit(0);
}