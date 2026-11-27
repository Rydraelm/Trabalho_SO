# Extensão do xv6-RISC-V: `uname`, `free`, `ps` e `strace`

Documentação técnica e guia de reprodução do trabalho prático de **IM868 — Sistemas Operacionais (UFRRJ)**.

## 1. Identificação e Commit-Base

- **Discentes:**
  - Pedro Lopes Guerra (20220022755) — `strace`, integração e consolidação
  - Bruna Luísa Costa Reis dos Santos (20230026856) — `ps`
  - Alicia Silva Nascimento (20230003851) — `uname` e `free`
- **Docente:** Marcelo Panaro de Moraes Zamith
- **Repositório:** `https://github.com/Rydraelm/Trabalho_SO`
- **Branch de entrega:** `entrega` (código original preservado na branch `riscv`)
- **Base utilizada:** `mit-pdos/xv6-riscv`
- **Commit-base:** `f780d7850765d74cbdcd1fff4b822d8829f7c9bd`
- **Verificação no commit-base:** Nenhum dos quatro comandos (`uname`, `free`, `ps`, `strace`) nem as chamadas ao sistema `uname`, `sysinfo`, `getprocs` e `trace` existiam na base original; os quatro programas aparecem como arquivos novos no `git diff` contra `riscv` e as syscalls foram adicionadas ao final de `kernel/syscall.h`.

---

## 2. Ambiente e Compilação Limpa

- **Sistema operacional:** Ubuntu 24.04 (WSL2)
- **Compilador cruzado:** `riscv64-linux-gnu-gcc (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0`
- **Emulador:** `QEMU emulator version 8.2.2 (Debian 1:8.2.2+ds-0ubuntu1.18)` (3 CPUs e 128 MiB de RAM)

Para clonar, compilar do zero e executar no QEMU:

```bash
git clone [https://github.com/Rydraelm/Trabalho_SO.git](https://github.com/Rydraelm/Trabalho_SO.git)
cd Trabalho_SO
git checkout entrega
make clean
make qemu
```

*(Para encerrar o QEMU, pressione `Ctrl+A` seguido de `X`.)*

---

## 3. Arquivos Criados e Modificados

| Arquivo | Status | Descrição |
|---|---|---|
| `Makefile` | Modificado | Inclui `_uname`, `_free`, `_ps`, `_strace`, `_test_uf`, `_test_ps`, `_stracetest` e `_straceiso` em `UPROGS` |
| `kernel/syscall.h` | Modificado | Numeração de `SYS_uname` (23), `SYS_sysinfo` (24), `SYS_getprocs` (25) e `SYS_trace` (26) |
| `kernel/syscall.c` | Modificado | Registro das novas syscalls em `syscalls[]`, tabela `syscallnames[]` e impressão de rastro em `syscall()` |
| `kernel/sysproc.c` | Modificado | Tratadores `sys_uname`, `sys_sysinfo`, `sys_getprocs` e `sys_trace` |
| `kernel/types.h` | Modificado | Definição de `UTSNAME_LEN`, `struct utsname` e `struct sysinfo` |
| `kernel/pinfo.h` | Criado | Definição de `struct pinfo` compartilhada entre kernel e espaço de usuário |
| `kernel/kalloc.c` | Modificado | Funções `ktotalmem()` e `kfreemem()` sincronizadas com `kmem.lock` |
| `kernel/defs.h` | Modificado | Protótipos de `kfreemem()`, `ktotalmem()` e `procinfo()` |
| `kernel/proc.h` | Modificado | Campo `int tracemask` em `struct proc` |
| `kernel/proc.c` | Modificado | `procinfo()` para `ps`; inicialização de `tracemask` em `allocproc` e herança em `kfork` |
| `user/user.h` | Modificado | Protótipos de espaço de usuário das quatro novas syscalls |
| `user/usys.pl` | Modificado | Geração dos stubs em assembly (`ecall`) para as quatro novas syscalls |
| `user/uname.c` | Criado | Utilitário `uname` |
| `user/free.c` | Criado | Utilitário `free` |
| `user/ps.c` | Criado | Utilitário `ps` |
| `user/strace.c` | Criado | Utilitário `strace` |
| `user/test_uf.c` | Criado | Suíte de testes de `uname` e `free`/`sysinfo` |
| `user/test_ps.c` | Criado | Suíte de testes de `ps`/`getprocs` |
| `user/stracetest.c` | Criado | Teste de `trace(-1)` e substituição de máscara (`trace(1 << 30)`) |
| `user/straceiso.c` | Criado | Teste de isolamento concorrente de máscaras entre processos filhos |
| `README-TRABALHO.md` | Criado | Guia técnico e de reprodução do trabalho |
| `USO-LLM.md` | Criado | Declaração de uso de modelos de linguagem por integrante |

---

## 4. Interfaces Implementadas e Simplificações frente ao Linux

### Proteção de memória compartilhada
Nenhum tratador desreferencia ponteiros de usuário diretamente. Os dados são montados em estruturas locais do kernel e copiados com `copyout(p->pagetable, p->sz, addr, src, len)` (assinatura de cinco argumentos nesta base do xv6). Em caso de erro, a syscall retorna `-1` sem derrubar o sistema.

Nos testes de ponteiro inválido (`test_uf` e `test_ps`), os três endereços testados são bloqueados em `copyout` (`kernel/vm.c`) por verificações distintas:
- `0` (`NULL`): aponta para a página inicial de código (`.text`) mapeada sem permissão de escrita, barrado por `(*pte & PTE_W) == 0`.
- `0x80000000` (`KERNBASE`): não mapeado na tabela do usuário e acima de `p->sz`, barrado por `walkaddr()` e `vmfault()`.
- `0x3ffffff000` (`TRAMPOLINE = MAXVA - PGSIZE`, com `MAXVA = (1L << (9 + 9 + 9 + 12 - 1)) = 0x4000000000` em `kernel/riscv.h`): mapeado sem `PTE_U`, barrado por `walkaddr()` e `vmfault()`. *(Observação: a saída textual dos testes rotula `0x3ffffff000` como `TRAPFRAME`, embora `TRAPFRAME` fique em `0x3fffffe000`.)*

---

### 4.1 `uname` — `int uname(struct utsname *buf)` (nº 23 — Linux, adaptada)
- **Responsável:** Alicia Silva Nascimento.
- **Estrutura (`kernel/types.h`):**
  ```c
  #define UTSNAME_LEN 65

  struct utsname {
    char sysname[UTSNAME_LEN];   // "xv6"
    char nodename[UTSNAME_LEN];  // "xv6-riscv"
    char release[UTSNAME_LEN];   // "6.1810"
    char version[UTSNAME_LEN];   // "xv6-riscv SMP"
    char machine[UTSNAME_LEN];   // "riscv64"
  };
  ```
- **Contrato e uso:** `sys_uname` preenche uma `struct utsname` local com `safestrcpy` e copia via `copyout`; retorna `0` em sucesso ou `-1` se `buf` for inválido. Uso: `uname [-asnrvm]` (padrão `-s`; aceita opções agrupadas; rejeita opção inválida ou operando extra em `stderr` com status `1`).
- **Simplificações frente ao Linux:** metadados estáticos em tempo de compilação, sem `domainname` (`_GNU_SOURCE`) nem `sethostname`, e saída sempre na ordem fixa `s, n, r, v, m`.

---

### 4.2 `free` — `int sysinfo(struct sysinfo *info)` (nº 24 — Linux, adaptada)
- **Responsável:** Alicia Silva Nascimento.
- **Estrutura (`kernel/types.h`):**
  ```c
  struct sysinfo {
    uint64 totalram; // Memória física utilizável total (em bytes)
    uint64 freeram;  // Memória física livre (em bytes)
    uint64 mem_unit; // Unidade base (1 byte)
  };
  ```
- **Contrato e uso:** `ktotalmem()` retorna `PHYSTOP - PGROUNDUP(end)` (`134070272` bytes / `130928` KiB) e `kfreemem()` percorre `kmem.freelist` sob `kmem.lock`, liberando o lock antes do `copyout`. Retorna `0` em sucesso ou `-1` se `info` for inválido. Uso: `free [-b | -k | -m]` (padrão `-k`, em KiB; calcula `used = total - free` e alinha a saída com `print_padded`).
- **Simplificações frente ao Linux:** no Linux, `free` lê `/proc/meminfo` e `sysinfo(2)` expõe swap, buffers, cache, carga e contagem de processos; aqui há apenas memória física total e livre.

---

### 4.3 `ps` — `int getprocs(struct pinfo *buf, int max)` (nº 25 — Didática)
- **Responsável:** Bruna Luísa Costa Reis dos Santos.
- **Estrutura (`kernel/pinfo.h`):**
  ```c
  struct pinfo {
    int pid;       // Process ID
    int ppid;      // Parent process ID (0 if no parent)
    int state;     // Process state (matches enum procstate in proc.h)
    uint64 sz;     // Size of process memory (bytes)
    char name[16]; // Process name
  };
  ```
- **Contrato e uso:** `sys_getprocs` rejeita `max <= 0` retornando `-1` e chama `procinfo()` em `kernel/proc.c`, que percorre `proc[]`, adquire `p->lock` por entrada, pula slots `UNUSED`, preenche uma `struct pinfo` local e libera `p->lock` antes de chamar `copyout`. Retorna a quantidade copiada ou `-1` em erro. Uso: `ps` (consulta até 64 entradas, igual a `NPROC`, e imprime `PID`, `PPID`, `STATE`, `SIZE` e `NAME`).
- **Simplificações frente ao Linux:** no Linux, `ps` lê o sistema de arquivos virtual `/proc` e suporta filtros, UID e TTY; no xv6, `getprocs` é uma interface didática sem opções de linha de comando.

---

### 4.4 `strace` — `int trace(int mask)` (nº 26 — Didática)
- **Responsável:** Pedro Lopes Guerra.
- **Contrato e uso:** grava `mask` em `myproc()->tracemask` (substituindo a máscara anterior) e retorna `0`. O bit `N` ativa o rastreio da syscall `N`. `tracemask` é zerado em `allocproc`, copiado do pai para o filho em `kfork` e preservado através de `exec`. Em `syscall()` (`kernel/syscall.c`), `SYS_exit` é impresso antes da execução (`PID: syscall exit -> ?`), pois não retorna ao despachante; demais chamadas imprimem `PID: syscall NOME -> RETORNO` via `printk`. Uso: `strace <mascara> <comando> [args]`.
- **Simplificações frente ao Linux:** no Linux, `strace` usa `ptrace(2)` com processo rastreador externo, decodificação de argumentos e anexação por PID; aqui o rastreio ocorre no próprio processo e seus descendentes, sem argumentos decodificados e sem anexação externa.

---

## 5. Exemplos de Uso, Testes e Regressão

No shell do xv6 (`$`):

### Testes interativos
```sh
uname
uname -a
uname -sr
uname -z
uname foo

free
free -b
free -m
free -x
free -b -m

ps
# Pressionar Ctrl+P para comparar com procdump
sh
ps
# Pressionar Ctrl+D para sair do sub-shell e rodar ps novamente

echo teste de leitura > t.txt
strace 32 cat t.txt
strace 0 cat t.txt
strace 65536 echo oi
strace 4 echo oi
strace 8388608 uname
strace 16777216 free
strace 33554432 ps
strace 2147483647 uname
strace 65536 sh
```

### Suítes automatizadas e resultados esperados
- `test_uf`: valida ponteiros inválidos em `uname()` e `sysinfo()` (esperado `-1`), alocação de 4 MiB em processo filho com devolução integral após `wait()` via `freeproc`/`proc_freepagetable` (`130124 KiB` antes, queda de `4148 KiB` durante, `130124 KiB` depois) e concorrência em `kmem.freelist` com 4 processos. Resultado esperado: `TODOS OS TESTES (1 a 4) PASSARAM!`.
- `test_ps`: valida `max <= 0` (`-1`), ponteiros inválidos (`-1`), limite de buffer com sentinela (`max = 1` e `max = 2`), detecção/remoção de filho em `fork`/`exit`/`wait` e consultas paralelas concorrentes em `proc[]`. Resultado esperado: todos os 5 testes concluídos com `OK` / `-1` conforme esperado.
- `stracetest`: valida `trace(-1)` (ativa todos os bits) seguido de `trace(1 << 30)` (substitui a máscara anterior sem acumular).
- `straceiso`: valida isolamento concorrente entre dois filhos com máscaras distintas (filho A rastreando `getpid` e filho B rastreando `uptime`, com 20 linhas cada e sem cruzamento de chamadas entre PIDs).

### Regressão do sistema original
```sh
usertests
```
A suíte completa (`usertests`, incluindo os testes lentos `bigdir`, `manywrites`, `badwrite`, `execout`, `diskfull` e `outofinodes`) concluiu com `ALL TESTS PASSED`. As mensagens `usertrap(): unexpected scause` em `kernmem`, `MAXVAplus`, `stacktest`, `nowrite`, `sbrkbugs` e `lazy_unmap` são esperadas por esses testes e todos encerram com `OK`.

---

## 6. Limitações Conhecidas

- **`uname`:** metadados fixos em tempo de compilação; `sys_uname` não executa `memset(&u, 0, sizeof(u))` antes de `safestrcpy`, de modo que bytes posteriores ao terminador `'\0'` em cada campo provêm da pilha do kernel.
- **`free`:** `kfreemem()` percorre toda a `kmem.freelist` em tempo $O(N)$ (~32 mil nós) mantendo `kmem.lock` retido, bloqueando `kalloc`/`kfree` nas demais CPUs durante a leitura; os valores refletem um instantâneo; `free -m` usa divisão inteira (valores abaixo de 1 MiB truncam para `0`).
- **`ps`:** `procinfo()` lê `p->parent->pid` sob `p->lock` sem adquirir `wait_lock`, o que em tese pode produzir um PPID momentaneamente incorreto durante uma corrida com `reparent()`/`freeproc()` (alternativa: adquirir `wait_lock` antes de `p->lock`); a `struct pinfo` local não é zerada com `memset` (4 bytes de alinhamento antes de `sz` e fim de `name`); `user/ps.c` usa tamanho fixo 64 (`NPROC`) e não aceita filtros nem exibe UID/TTY.
- **`strace`:** a máscara de 32 bits (`int`) alcança syscalls até o índice 30; o kernel não valida máscaras negativas nem bits sem syscall; `user/strace.c` usa `atoi()`, que reconhece apenas dígitos (entradas negativas ou não numéricas viram `0` na linha de comando, exigindo chamada direta a `trace(-1)` como em `stracetest`); a saída não decodifica argumentos nem exibe código de saída do `exit`; embora `printk` serialize chamadas do kernel entre si via `pr.lock`, a saída pode se misturar com chamadas `write()` do espaço de usuário; não há suporte a anexação a PID externo.
