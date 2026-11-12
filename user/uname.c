#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  printf("uname: ainda nao implementado (ret=%d)\n", uname(0));
  exit(0);
}