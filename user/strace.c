#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if(argc < 3){
    fprintf(2, "uso: strace mascara comando [args]\n");
    exit(1);
  }
  if(trace(atoi(argv[1])) < 0){
    fprintf(2, "strace: trace falhou\n");
    exit(1);
  }
  exec(argv[2], &argv[2]);
  fprintf(2, "strace: exec %s falhou\n", argv[2]);
  exit(1);
}