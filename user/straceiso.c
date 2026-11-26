#include "kernel/types.h"
#include "kernel/syscall.h"
#include "user/user.h"

#define N 20

int
main(void)
{
  int pa, pb;

  pa = fork();
  if(pa < 0){
    printf("fork falhou\n");
    exit(1);
  }
  if(pa == 0){
    // filho A: rastreia so getpid
    trace(1 << SYS_getpid);
    for(int i = 0; i < N; i++){
      getpid();   // deve aparecer no rastro
      uptime();   // nao deve aparecer
    }
    exit(0);
  }

  pb = fork();
  if(pb < 0){
    printf("fork falhou\n");
    exit(1);
  }
  if(pb == 0){
    // filho B: rastreia so uptime
    trace(1 << SYS_uptime);
    for(int i = 0; i < N; i++){
      uptime();   // deve aparecer no rastro
      getpid();   // nao deve aparecer
    }
    exit(0);
  }

  printf("filho A = %d, filho B = %d\n", pa, pb);
  wait(0);
  wait(0);
  exit(0);
}