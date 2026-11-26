#include "kernel/types.h"
#include "user/user.h"

static void
print_padded(uint64 val, int width)
{
  char buf[24];
  int i = 0;

  if (val == 0) {
    buf[i++] = '0';
  } else {
    while (val > 0) {
      buf[i++] = '0' + (val % 10);
      val /= 10;
    }
  }

  for (int pad = i; pad < width; pad++)
    printf(" ");

  while (i > 0)
    printf("%c", buf[--i]);
}

int
main(int argc, char *argv[])
{
  struct sysinfo info;
  uint64 unit = 1024; // KiB por padrao (igual ao free do Linux)
  char *label = "KiB";

  if (argc > 2) {
    fprintf(2, "Uso: free [-b | -k | -m]\n");
    exit(1);
  }

  if (argc == 2) {
    if (strcmp(argv[1], "-b") == 0) {
      unit = 1;
      label = "B";
    } else if (strcmp(argv[1], "-k") == 0) {
      unit = 1024;
      label = "KiB";
    } else if (strcmp(argv[1], "-m") == 0) {
      unit = 1024 * 1024;
      label = "MiB";
    } else {
      fprintf(2, "free: opcao invalida '%s'\n", argv[1]);
      fprintf(2, "Uso: free [-b | -k | -m]\n");
      exit(1);
    }
  }

  if (sysinfo(&info) < 0) {
    fprintf(2, "free: falha na chamada de sistema\n");
    exit(1);
  }

  uint64 total = (info.totalram * info.mem_unit) / unit;
  uint64 avail = (info.freeram * info.mem_unit) / unit;
  uint64 used = total - avail;

  printf("               total        used        free  (%s)\n", label);
  printf("Mem:      ");
  print_padded(total, 10);
  printf("  ");
  print_padded(used, 10);
  printf("  ");
  print_padded(avail, 10);
  printf("\n");

  exit(0);
}