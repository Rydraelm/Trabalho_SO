#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  struct utsname u;
  int show_s = 0, show_n = 0, show_r = 0, show_v = 0, show_m = 0;

  if (argc == 1) {
    show_s = 1;
  } else {
    for (int i = 1; i < argc; i++) {
      if (argv[i][0] != '-' || argv[i][1] == '\0') {
        fprintf(2, "uname: operando extra '%s'\n", argv[i]);
        exit(1);
      }
      for (int j = 1; argv[i][j] != '\0'; j++) {
        switch (argv[i][j]) {
        case 'a':
          show_s = show_n = show_r = show_v = show_m = 1;
          break;
        case 's':
          show_s = 1;
          break;
        case 'n':
          show_n = 1;
          break;
        case 'r':
          show_r = 1;
          break;
        case 'v':
          show_v = 1;
          break;
        case 'm':
          show_m = 1;
          break;
        default:
          fprintf(2, "uname: opcao invalida -- '%c'\n", argv[i][j]);
          fprintf(2, "Uso: uname [-asnrvm]\n");
          exit(1);
        }
      }
    }
  }

  if (uname(&u) < 0) {
    fprintf(2, "uname: falha na chamada de sistema\n");
    exit(1);
  }

  int first = 1;
  if (show_s) {
    printf("%s", u.sysname);
    first = 0;
  }
  if (show_n) {
    printf("%s%s", first ? "" : " ", u.nodename);
    first = 0;
  }
  if (show_r) {
    printf("%s%s", first ? "" : " ", u.release);
    first = 0;
  }
  if (show_v) {
    printf("%s%s", first ? "" : " ", u.version);
    first = 0;
  }
  if (show_m) {
    printf("%s%s", first ? "" : " ", u.machine);
  }
  printf("\n");

  exit(0);
}