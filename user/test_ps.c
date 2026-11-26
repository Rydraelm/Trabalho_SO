#include "kernel/types.h"
#include "kernel/pinfo.h"
#include "user/user.h"

#define MAX_PROCS 64
#define SENTINEL  0x12345678

static struct pinfo procs[MAX_PROCS];

static int
find_pid(int n, int pid)
{
  for (int i = 0; i < n; i++) {
    if (procs[i].pid == pid)
      return i;
  }
  return -1;
}

static int
test_invalid_max(void)
{
  int r1, r2, r3;
  int ok = 1;

  printf("=== Teste 1: Argumentos invalidos (max <= 0) ===\n");
  r1 = getprocs(procs, 0);
  r2 = getprocs(procs, -1);
  r3 = getprocs(procs, -100);

  printf("getprocs(buf, 0)    = %d (esperado: -1)\n", r1);
  printf("getprocs(buf, -1)   = %d (esperado: -1)\n", r2);
  printf("getprocs(buf, -100) = %d (esperado: -1)\n\n", r3);

  if (r1 != -1 || r2 != -1 || r3 != -1)
    ok = 0;
  return ok;
}

static int
test_invalid_ptrs(void)
{
  int r1, r2, r3;
  int ok = 1;

  printf("=== Teste 2: Ponteiros invalidos em getprocs() ===\n");
  r1 = getprocs((struct pinfo *)0, MAX_PROCS);
  r2 = getprocs((struct pinfo *)(uint64)0x80000000UL, MAX_PROCS);
  r3 = getprocs((struct pinfo *)(uint64)0x3ffffff000UL, MAX_PROCS);

  printf("getprocs(NULL)       = %d (esperado: -1)\n", r1);
  printf("getprocs(0x80000000) = %d (esperado: -1)\n", r2);
  printf("getprocs(TRAPFRAME)  = %d (esperado: -1)\n\n", r3);

  if (r1 != -1 || r2 != -1 || r3 != -1)
    ok = 0;
  return ok;
}

static int
test_buffer_limit(void)
{
  int r1, r2;
  int ok = 1;

  printf("=== Teste 3: Limite de capacidade do buffer (max = 1 e 2) ===\n");
  procs[1].pid = SENTINEL;
  r1 = getprocs(procs, 1);

  if (r1 != 1 || procs[1].pid != SENTINEL) {
    printf("FALHA: max=1 retornou %d, sentinela=0x%x (esperado: 1 e 0x%x)\n",
           r1, procs[1].pid, SENTINEL);
    ok = 0;
  } else {
    printf("getprocs(buf, 1) = %d e sentinela intacta (OK)\n", r1);
  }

  r2 = getprocs(procs, 2);
  if (r2 != 2) {
    printf("FALHA: max=2 retornou %d (esperado: 2)\n", r2);
    ok = 0;
  } else {
    printf("getprocs(buf, 2) = %d (OK)\n", r2);
  }

  printf("\n");
  return ok;
}

static int
test_lifecycle(void)
{
  int p[2];
  int mypid = getpid();
  int cpid, n, idx;
  int ok = 1;

  printf("=== Teste 4: Criacao, hierarquia (PPID) e encerramento ===\n");
  if (pipe(p) < 0) {
    printf("FALHA: pipe() falhou\n\n");
    return 0;
  }

  cpid = fork();
  if (cpid < 0) {
    printf("FALHA: fork() falhou\n\n");
    close(p[0]);
    close(p[1]);
    return 0;
  }

  if (cpid == 0) {
    char c;
    close(p[1]);
    // Aguarda sinal do pai para manter o processo ativo na tabela
    read(p[0], &c, 1);
    close(p[0]);
    exit(0);
  }

  close(p[0]);

  n = getprocs(procs, MAX_PROCS);
  if (n < 4) {
    printf("FALHA: getprocs() retornou %d com filho ativo\n", n);
    ok = 0;
  } else {
    idx = find_pid(n, cpid);
    if (idx < 0) {
      printf("FALHA: filho PID %d nao encontrado na tabela\n", cpid);
      ok = 0;
    } else if (procs[idx].ppid != mypid) {
      printf("FALHA: PPID do filho=%d (esperado: %d)\n",
             procs[idx].ppid, mypid);
      ok = 0;
    } else if (procs[idx].sz == 0 || (procs[idx].sz % 4096) != 0) {
      printf("FALHA: tamanho invalido no filho (sz=%d)\n",
             (int)procs[idx].sz);
      ok = 0;
    } else {
      printf("Filho ativo detectado: PID=%d, PPID=%d, SIZE=%d (OK)\n",
             procs[idx].pid, procs[idx].ppid, (int)procs[idx].sz);
    }
  }

  // Libera o filho e aguarda encerramento completo
  if (write(p[1], "x", 1) != 1)
    ok = 0;
  close(p[1]);
  wait(0);

  n = getprocs(procs, MAX_PROCS);
  if (n < 3) {
    printf("FALHA: getprocs() apos wait retornou %d\n", n);
    ok = 0;
  } else if (find_pid(n, cpid) >= 0) {
    printf("FALHA: filho PID %d ainda aparece apos exit/wait\n", cpid);
    ok = 0;
  } else {
    printf("Filho PID %d removido da tabela apos exit/wait (OK)\n", cpid);
  }

  printf("\n");
  return ok;
}

static int
test_concurrency(void)
{
  int nprocs = 4;
  int pids[4];
  int mypid = getpid();
  int ok = 1;

  printf("=== Teste 5: Concorrencia em proc[] (4 processos + fork/exit) ===\n");

  for (int i = 0; i < nprocs; i++) {
    int pid = fork();
    if (pid < 0) {
      printf("FALHA: fork() %d falhou\n", i);
      return 0;
    }
    if (pid == 0) {
      int me = getpid();
      for (int j = 0; j < 20; j++) {
        int gpid = fork();
        if (gpid == 0)
          exit(0);
        int n = getprocs(procs, MAX_PROCS);
        if (n < 3 || find_pid(n, me) < 0)
          exit(1);
        if (gpid > 0)
          wait(0);
      }
      exit(0);
    }
    pids[i] = pid;
  }

  // Pai consulta continuamente enquanto os filhos alteram a tabela de processos
  for (int j = 0; j < 30; j++) {
    int n = getprocs(procs, MAX_PROCS);
    if (n < 3 || find_pid(n, mypid) < 0) {
      printf("FALHA: consulta paralela do pai falhou na iteracao %d (ret=%d)\n",
             j, n);
      ok = 0;
      break;
    }
  }

  for (int i = 0; i < nprocs; i++) {
    int st = -1;
    wait(&st);
    if (st != 0) {
      printf("FALHA: filho %d encerrou com erro (status=%d)\n", pids[i], st);
      ok = 0;
    }
  }

  if (ok)
    printf("Consultas paralelas e mutacoes concorrentes concluidas sem falhas (OK)\n");
  printf("\n");
  return ok;
}

int
main(void)
{
  int ok = 1;

  if (!test_invalid_max())
    ok = 0;
  if (!test_invalid_ptrs())
    ok = 0;
  if (!test_buffer_limit())
    ok = 0;
  if (!test_lifecycle())
    ok = 0;
  if (!test_concurrency())
    ok = 0;

  if (ok) {
    printf("TODOS OS TESTES DO PS (1 a 5) PASSARAM!\n");
    exit(0);
  } else {
    printf("ALGUM TESTE DO PS FALHOU!\n");
    exit(1);
  }
}