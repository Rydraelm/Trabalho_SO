## Comandos `uname` e `free` (Responsável: Alicia)

### Arquivos Modificados e Criados
* `kernel/types.h`: definição das estruturas compartilhadas `struct utsname` e `struct sysinfo`.
* `kernel/kalloc.c` e `kernel/defs.h`: implementação e exposição de `kfreemem()` (percorre `kmem.freelist` protegida por `kmem.lock`) e `ktotalmem()` (`PHYSTOP - PGROUNDUP(end)`).
* `kernel/sysproc.c`: implementação dos tratadores `sys_uname` e `sys_sysinfo` com validação e cópia segura para o espaço de usuário via `copyout()`.
* `user/uname.c` e `user/free.c`: utilitários de espaço de usuário com tratamento de flags e mensagens de erro.
* `user/test_uf.c`: suíte de testes automatizados (ponteiros inválidos, alocação/liberação física e concorrência).

---

### Interfaces de Sistema e Estruturas Compartilhadas

#### `int uname(struct utsname *buf)`
* **Interface:** Compatível com a chamada `uname` do Linux.
* **Estrutura (`kernel/types.h`):**
  ```c
  #define UTSNAME_LEN 65

  struct utsname {
    char sysname[UTSNAME_LEN];   // "xv6"
    char nodename[UTSNAME_LEN];  // "xv6-riscv"
    char release[UTSNAME_LEN];   // "6.1810"
    char version[UTSNAME_LEN];   // "xv6-riscv SMP"
    char machine[UTSNAME_LEN];   // "riscv64"
  };
