#include "kernel/types.h"
#include "kernel/sysinfo.h"
#include "user/user.h"

#define MB (1024 * 1024)

static int falhas = 0;

static void
check(int ok, char *msg)
{
  printf("%s: %s\n", ok ? "OK" : "FAIL", msg);
  if (!ok)
    falhas++;
}

static uint64
livre(void)
{
  struct sysinfo si;

  if (sysinfo(&si) < 0) {
    printf("FAIL: sysinfo retornou -1\n");
    exit(1);
  }
  return si.freemem;
}

int
main(void)
{
  struct sysinfo si;
  uint64 antes, depois, final;
  uint64 base, apos, d;
  int ok, st;

  // 1. contrato basico
  check(sysinfo(&si) == 0, "sysinfo retorna 0");
  check(si.freemem > 0 && si.freemem < si.totalmem, "0 < livre < total");
  check(si.totalmem % 4096 == 0 && si.freemem % 4096 == 0,
        "valores em multiplos de pagina");

  // 2. efeito: alocar e liberar memoria muda a memoria livre
  antes = livre();
  if (sbrk(4 * MB) == (char *)-1) {
    printf("FAIL: sbrk falhou\n");
    exit(1);
  }
  depois = livre();
  sbrk(-4 * MB);
  final = livre();
  printf("livre antes=%d KB, depois=%d KB, final=%d KB\n",
         (int)(antes / 1024), (int)(depois / 1024), (int)(final / 1024));
  check(antes > depois && antes - depois >= 4 * MB,
        "sbrk(4MB) reduz a memoria livre em pelo menos 4MB");
  check(final > depois && final - depois >= 4 * MB,
        "sbrk(-4MB) devolve pelo menos 4MB");

  // 3. enderecos invalidos: o kernel deve devolver -1 sem travar
  check(sysinfo((struct sysinfo *)0) == -1, "endereco 0 rejeitado");
  check(sysinfo((struct sysinfo *)0x80000000UL) == -1,
        "endereco acima do tamanho do processo rejeitado");
  check(sysinfo((struct sysinfo *)0xffffffffffffffffUL) == -1,
        "endereco acima de MAXVA rejeitado");
  check(sysinfo(&si) == 0, "kernel continua respondendo depois dos erros");

// 4. concorrencia: varios processos alocando e consultando ao mesmo tempo
  base = livre();
  for (int i = 0; i < 4; i++) {
    if (fork() == 0) {
      for (int j = 0; j < 50; j++) {
        if (sbrk(64 * 1024) == (char *)-1)
          exit(1);
        uint64 f = livre();
        sbrk(-64 * 1024);
        if (f == 0 || f >= si.totalmem)
          exit(1);
      }
      exit(0);
    }
  }
  ok = 1;
  for (int i = 0; i < 4; i++) {
    wait(&st);
    if (st != 0)
      ok = 0;
  }
  apos = livre();
  d = base > apos ? base - apos : apos - base;
  printf("livre antes=%d KB, depois=%d KB\n", (int)(base / 1024),
         (int)(apos / 1024));
  check(ok, "4 processos alocando e consultando em paralelo sem erro");
  check(d <= 16 * 1024, "nenhuma pagina vazou depois dos 4 processos");

// 5. limite: esgotar a memoria num filho e consultar
  if (fork() == 0) {
    int n = 0;
    while (sbrk(MB) != (char *)-1)
      n++;
    uint64 f = livre();
    printf("alocou %d MB, restaram %d KB\n", n, (int)(f / 1024));
    exit(f < MB ? 0 : 1);
  }
  wait(&st);
  check(st == 0, "com a memoria esgotada, livre < 1MB e sysinfo funciona");
  apos = livre();
  d = base > apos ? base - apos : apos - base;
  check(d <= 16 * 1024, "memoria devolvida depois que o filho encerrou");

  exit(falhas  ? 1 : 0);
}
