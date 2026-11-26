#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int r1, r2, r3;

  printf("=== Teste 1: Ponteiros invalidos em uname() ===\n");
  r1 = uname((struct utsname *)0);
  r2 = uname((struct utsname *)0x80000000L);
  r3 = uname((struct utsname *)0x3ffffff000L);
  printf("uname(NULL)       = %d (esperado: -1)\n", r1);
  printf("uname(0x80000000) = %d (esperado: -1)\n", r2);
  printf("uname(TRAPFRAME)  = %d (esperado: -1)\n", r3);

  if (r1 != -1 || r2 != -1 || r3 != -1) {
    printf("FALHA: uname aceitou ponteiro invalido!\n");
    exit(1);
  }

  printf("\n=== Teste 2: Ponteiros invalidos em sysinfo() ===\n");
  r1 = sysinfo((struct sysinfo *)0);
  r2 = sysinfo((struct sysinfo *)0x80000000L);
  r3 = sysinfo((struct sysinfo *)0x3ffffff000L);
  printf("sysinfo(NULL)       = %d (esperado: -1)\n", r1);
  printf("sysinfo(0x80000000) = %d (esperado: -1)\n", r2);
  printf("sysinfo(TRAPFRAME)  = %d (esperado: -1)\n", r3);

  if (r1 != -1 || r2 != -1 || r3 != -1) {
    printf("FALHA: sysinfo aceitou ponteiro invalido!\n");
    exit(1);
  }

  printf("\n=== Teste 3: Alocacao e liberacao real de memoria ===\n");
  struct sysinfo s_antes, s_durante, s_depois;
  uint64 bytes_alocar = 4 * 1024 * 1024; // 4 MiB (1024 paginas)

  sysinfo(&s_antes);
  printf("Antes   -> livre: %lu KiB\n", s_antes.freeram / 1024);

  int pid = fork();
  if (pid < 0) {
    printf("FALHA: fork falhou\n");
    exit(1);
  }

  if (pid == 0) {
    char *mem = sbrk(bytes_alocar);
    if (mem == SBRK_ERROR)
      exit(1);

    for (uint64 i = 0; i < bytes_alocar; i += 4096)
      mem[i] = 1;

    sysinfo(&s_durante);
    printf("Durante -> livre: %lu KiB (queda total de %lu KiB)\n",
           s_durante.freeram / 1024,
           (s_antes.freeram - s_durante.freeram) / 1024);

    if (s_durante.freeram >= s_antes.freeram)
      exit(1);

    exit(0);
  }

  int status = 0;
  wait(&status);
  if (status != 0) {
    printf("FALHA: processo filho falhou na alocacao!\n");
    exit(1);
  }

  sysinfo(&s_depois);
  printf("Depois  -> livre: %lu KiB\n", s_depois.freeram / 1024);

  if (s_depois.freeram != s_antes.freeram) {
    printf("FALHA: memoria livre nao voltou ao valor inicial!\n");
    exit(1);
  }

  printf("\n=== Teste 4: Concorrencia em kmem.freelist (4 processos) ===\n");
  int nprocs = 4;
  for (int w = 0; w < nprocs; w++) {
    int cpid = fork();
    if (cpid < 0) {
      printf("FALHA: fork concorrente falhou\n");
      exit(1);
    }
    if (cpid == 0) {
      struct sysinfo local_info;
      for (int iter = 0; iter < 15; iter++) {
        char *p = sbrk(64 * 1024); // aloca 64 KiB (16 paginas)
        if (p != SBRK_ERROR) {
          p[0] = (char)w;
          p[60 * 1024] = (char)iter;
          sysinfo(&local_info); // percorre kmem.freelist sob disputa
          sbrk(-(64 * 1024));
        }
      }
      exit(0);
    }
  }

  // Processo pai tambem consulta sysinfo em paralelo enquanto filhos disputam kmem.lock
  for (int k = 0; k < 30; k++) {
    struct sysinfo parent_info;
    if (sysinfo(&parent_info) < 0 || parent_info.freeram > parent_info.totalram) {
      printf("FALHA: leitura inconsistente durante concorrencia!\n");
      exit(1);
    }
  }

  for (int w = 0; w < nprocs; w++) {
    wait(0);
  }

  sysinfo(&s_depois);
  printf("Pos-concorrencia -> livre: %lu KiB (inicial: %lu KiB)\n",
         s_depois.freeram / 1024, s_antes.freeram / 1024);

  if (s_depois.freeram != s_antes.freeram) {
    printf("FALHA: inconsistencia na freelist apos concorrencia!\n");
    exit(1);
  }

  printf("\nTODOS OS TESTES (1 a 4) PASSARAM!\n");
  exit(0);
}