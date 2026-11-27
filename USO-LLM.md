# Declaração de Uso de Modelos de Linguagem (LLMs)

## 1. Visão Geral

Utilizamos modelos de linguagem (**Anthropic Claude** e **Google Gemini**) como apoio ao estudo do xv6-RISC-V, geração de rascunhos de código e testes, depuração, revisão crítica contra o código-fonte real e estruturação da documentação final.

Adaptamos todas as sugestões obtidas às especificidades do commit-base utilizado (`f780d7850765d74cbdcd1fff4b822d8829f7c9bd` — como `kfork`, `printk` e `copyout` de cinco argumentos), integramos o código na branch `entrega` e validamos tudo no QEMU por meio de recompilação limpa, suítes dedicadas e execução integral de `usertests` (`ALL TESTS PASSED`).

---

## 2. Declaração Detalhada por Integrante

### 2.1 Alicia Silva Nascimento — Comandos `uname` e `free`

1. **Ferramenta que utilizei:** Google Gemini (modelo Gemini).
2. **Onde utilizei:**
   - No estudo da arquitetura do xv6-RISC-V (paginação Sv39, `copyout`, `kalloc` e *spinlocks*), como apoio na implementação, na criação de testes reproduzíveis e na revisão de depuração.
   - **Arquivos e funções afetados:** `kernel/types.h` (`struct utsname`, `struct sysinfo`), `kernel/kalloc.c` (`kfreemem`, `ktotalmem`), `kernel/defs.h`, `kernel/sysproc.c` (`sys_uname`, `sys_sysinfo`), `user/uname.c`, `user/free.c` e `user/test_uf.c`.
3. **Como utilizei (decisões que aceitei e adaptei):**
   - **Implementação no kernel:** solicitei orientação para calcular a memória física livre e total no alocador do xv6 e transferir estruturas para o espaço de usuário sem desreferenciar ponteiros diretamente; adotei o uso de `acquire(&kmem.lock)`/`release(&kmem.lock)` em `kfreemem()` e o retorno `-1` quando `copyout()` falha.
   - **Programas de usuário:** utilizei o modelo para estruturar o tratamento de argumentos (`-asnrvm` no `uname` e `-b`/`-k`/`-m` no `free`) e a suíte `user/test_uf.c` (ponteiros inválidos, alocação com `sbrk` e concorrência com `fork`).
4. **Verificação no código-base, erros que identifiquei e correções que realizei:**
   - **Assinatura de `copyout`:** a sugestão inicial considerava a assinatura clássica de 4 argumentos. Ao inspecionar `kernel/vm.c` e `kernel/defs.h`, identifiquei que esta base exige **5 argumentos** (`copyout(pagetable, psz, dstva, src, len)` devido ao suporte a *lazy allocation*) e corrigi o código antes da compilação.
   - **Formatação do `printf` no xv6:** o `printf` nativo do xv6 não suporta especificadores de largura como `%10lu`, imprimindo o formato literal na primeira execução de `free`. Corrigi `user/free.c` implementando a rotina própria `print_padded` para conversão de `uint64` e alinhamento de colunas.
   - **Liberação de tabelas de páginas no teste de memória:** na primeira versão do teste, constatei diferença de 8 KiB após `sbrk` negativo porque o xv6 mantém páginas de tabelas intermediárias alocadas até o encerramento e coleta do processo. Ajustei o teste para alocar em um processo filho (`fork`/`exit`/`wait`), validando a devolução integral das páginas de dados e de tabelas (`130124 KiB` livres antes e depois).
   - **Validação:** validei as alterações com compilação limpa e execução de `test_uf` e `usertests -q` (`ALL TESTS PASSED`) no QEMU; posteriormente, revalidamos tudo na versão integrada com `usertests` completo.

---

### 2.2 Bruna Luísa Costa Reis dos Santos — Comando `ps`

1. **Ferramenta que utilizei:** Claude (Anthropic).
2. **Onde utilizei:**
   - Como apoio ao estudo da tabela de processos (`proc[]`) e à implementação da chamada `getprocs` e do comando `ps`.
   - **Arquivos e funções afetados:** `kernel/pinfo.h` (`struct pinfo`), `kernel/proc.c` (`procinfo`), `kernel/sysproc.c` (`sys_getprocs`), `kernel/defs.h` e `user/ps.c`.
3. **Verificação e integração:**
   - Não mantive registro separado de eventuais erros pontuais durante a implementação inicial.
   - Na etapa de integração e validação final do grupo, inspecionamos e testamos o código em conjunto com a suíte `user/test_ps.c`, `Ctrl+P` (`procdump`), sub-shells e `usertests` completo. Durante essa revisão técnica, identificamos e documentamos como limitações conhecidas no relatório a leitura de `p->parent->pid` sem `wait_lock` (apesar do comentário original em `kernel/proc.c`) e a ausência de `memset` na `struct pinfo` local em `procinfo()`.

---

### 2.3 Pedro Lopes Guerra — Comando `strace`, Integração e Consolidação da Entrega

1. **Ferramentas que utilizei:** Claude (Anthropic) e Google Gemini.
2. **Onde utilizei:**
   - **Claude:** utilizei como apoio na concepção, geração de rascunhos e depuração da syscall `trace` e dos utilitários `user/strace.c`, `user/stracetest.c` e `user/straceiso.c`, além da revisão técnica crítica do código e do relatório e da redação da estrutura principal do relatório técnico em PDF.
   - **Google Gemini:** utilizei para geração assistida da suíte `user/test_ps.c`, apoio na integração das branches no Git (`entrega`), checagem do código-fonte contra o relatório, ajustes finais no PDF e consolidação dos arquivos `README-TRABALHO.md` e `USO-LLM.md`.
   - **Arquivos afetados:** `kernel/proc.h`, `kernel/proc.c`, `kernel/syscall.h`, `kernel/syscall.c`, `kernel/sysproc.c`, `user/strace.c`, `user/stracetest.c`, `user/straceiso.c`, `user/test_ps.c`, `Makefile`, `README-TRABALHO.md`, `USO-LLM.md` e relatório em PDF.
3. **Erros que identifiquei, adaptações e correções após conferência no código-fonte:**
   - **Incompatibilidade `printf` vs. `printk` no kernel:** durante a implementação do `strace`, sugestões baseadas em versões anteriores do xv6 usavam `printf` dentro de `kernel/syscall.c`, causando erro até eu substituir por `printk` (nome adotado nesta versão do kernel para diferenciar do `printf` de usuário). Também fiz ajustes manuais pontuais de digitação e localização de declarações entre arquivos do projeto.
   - **Adaptação à base do repositório:** ajustei referências antigas para `kfork` e `copyout` de cinco argumentos.
   - **Revisão cruzada entre LLMs e conferência direta no código-fonte para o relatório final:**
     1. **Sincronização em `procinfo()` (`kernel/proc.c`):** descartei a justificativa incorreta presente no comentário do código de que `p->parent->pid` nunca mudaria (uma vez que `freeproc()` zera `p->pid` e o slot pode ser reaproveitado) e documentei a leitura sem `wait_lock` como limitação assumida.
     2. **Ciclo de liberação de tabelas de página (`kernel/proc.c`):** corrigi a imprecisão de rascunho que atribuía o `freewalk()` ao `exit()`, registrando corretamente que a liberação ocorre no `wait()` via `kwait()`, `freeproc()` e `proc_freepagetable()`.
     3. **Endereços de topo do espaço virtual (`kernel/riscv.h` e `kernel/memlayout.h`):** verifiquei `MAXVA = (1L << (9 + 9 + 9 + 12 - 1))` (`0x4000000000`) e esclareci que `0x3ffffff000` corresponde ao `TRAMPOLINE` (e não ao `TRAPFRAME`, em `0x3fffffe000`), apesar do rótulo impresso pelos testes.
     4. **Verificações de `copyout` (`kernel/vm.c`):** conferi a função linha a linha para explicar exatamente qual guarda rejeita cada endereço de teste (`(*pte & PTE_W) == 0` para `NULL` no segmento `.text`, e `walkaddr`/`vmfault` para `KERNBASE` e `TRAMPOLINE` sem `PTE_U`).
     5. **Comportamento do `pr.lock` em `printk`:** refinei a explicação para distinguir a serialização entre chamadas de `printk` no kernel da intercalação com `write()` do espaço de usuário observada na saída real do `straceiso`.
4. **Validação:** validei o conjunto com recompilação limpa (`make clean && make qemu`) na branch `entrega`, execução de todos os comandos interativos, das quatro suítes (`test_uf`, `test_ps`, `stracetest`, `straceiso`) e de `usertests` completo (`ALL TESTS PASSED`).
