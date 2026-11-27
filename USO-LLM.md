# Declaração de Uso de Modelos de Linguagem (LLMs)

## 1. Visão Geral

O grupo utilizou modelos de linguagem (**Anthropic Claude** e **Google Gemini**) como apoio ao estudo do xv6-RISC-V, geração de rascunhos de código e testes, depuração, revisão crítica contra o código-fonte real e estruturação da documentação final.

Todas as sugestões obtidas foram adaptadas às especificidades do commit-base utilizado (`f780d7850765d74cbdcd1fff4b822d8829f7c9bd` — como `kfork`, `printk` e `copyout` de cinco argumentos), integradas na branch `entrega` e validadas no QEMU por meio de recompilação limpa, suítes dedicadas e execução integral de `usertests` (`ALL TESTS PASSED`).

---

## 2. Declaração Detalhada por Integrante

### 2.1 Alicia Silva Nascimento — Comandos `uname` e `free`

1. **Ferramenta utilizada:** Google Gemini (modelo Gemini).
2. **Onde foi utilizada:**
   - Estudo da arquitetura do xv6-RISC-V (paginação Sv39, `copyout`, `kalloc` e *spinlocks*), apoio na implementação, criação de testes reproduzíveis e revisão de depuração.
   - **Arquivos e funções afetados:** `kernel/types.h` (`struct utsname`, `struct sysinfo`), `kernel/kalloc.c` (`kfreemem`, `ktotalmem`), `kernel/defs.h`, `kernel/sysproc.c` (`sys_uname`, `sys_sysinfo`), `user/uname.c`, `user/free.c` e `user/test_uf.c`.
3. **Como foi utilizada (decisões aceitas e adaptadas):**
   - **Implementação no kernel:** orientação para calcular a memória física livre e total no alocador do xv6 e transferir estruturas para o espaço de usuário sem desreferenciar ponteiros diretamente; adotou-se o uso de `acquire(&kmem.lock)`/`release(&kmem.lock)` em `kfreemem()` e retorno `-1` quando `copyout()` falha.
   - **Programas de usuário:** estruturação do tratamento de argumentos (`-asnrvm` no `uname` e `-b`/`-k`/`-m` no `free`) e da suíte `user/test_uf.c` (ponteiros inválidos, alocação com `sbrk` e concorrência com `fork`).
4. **Verificação no código-base, erros identificados e correções realizadas:**
   - **Assinatura de `copyout`:** a sugestão inicial considerava a assinatura clássica de 4 argumentos. Ao inspecionar `kernel/vm.c` e `kernel/defs.h`, identificou-se que esta base exige **5 argumentos** (`copyout(pagetable, psz, dstva, src, len)` devido ao suporte a *lazy allocation*), sendo o código corrigido antes da compilação.
   - **Formatação do `printf` no xv6:** o `printf` nativo do xv6 não suporta especificadores de largura como `%10lu`, imprimindo o formato literal na primeira execução de `free`. O programa `user/free.c` foi corrigido com a rotina própria `print_padded` para conversão de `uint64` e alinhamento de colunas.
   - **Liberação de tabelas de páginas no teste de memória:** na primeira versão do teste, constatou-se diferença de 8 KiB após `sbrk` negativo porque o xv6 mantém páginas de tabelas intermediárias alocadas até o encerramento e coleta do processo. O teste foi ajustado para alocar em um processo filho (`fork`/`exit`/`wait`), validando a devolução integral das páginas de dados e de tabelas (`130124 KiB` livres antes e depois).
   - **Validação:** compilação limpa e execução de `test_uf` e `usertests -q` (`ALL TESTS PASSED`) no QEMU, posteriormente revalidados na versão integrada com `usertests` completo.

---

### 2.2 Bruna Luísa Costa Reis dos Santos — Comando `ps`

1. **Ferramenta utilizada:** Claude (Anthropic).
2. **Onde foi utilizada:**
   - Apoio ao estudo da tabela de processos (`proc[]`) e à implementação da chamada `getprocs` e do comando `ps`.
   - **Arquivos e funções afetados:** `kernel/pinfo.h` (`struct pinfo`), `kernel/proc.c` (`procinfo`), `kernel/sysproc.c` (`sys_getprocs`), `kernel/defs.h` e `user/ps.c`.
3. **Observações sobre verificação e integração:**
   - Não houve registro separado de erros específicos relatados durante a implementação inicial pela integrante.
   - Na etapa de integração e validação final do grupo, o código foi inspecionado e testado em conjunto com a suíte `user/test_ps.c`, `Ctrl+P` (`procdump`), sub-shells e `usertests` completo. Durante essa revisão técnica, foram identificadas e documentadas como limitações conhecidas no relatório a leitura de `p->parent->pid` sem `wait_lock` (apesar do comentário original em `kernel/proc.c`) e a ausência de `memset` na `struct pinfo` local em `procinfo()`.

---

### 2.3 Pedro Lopes Guerra — Comando `strace`, Integração e Consolidação da Entrega

1. **Ferramentas utilizadas:** Claude (Anthropic) e Google Gemini.
2. **Onde foram utilizadas:**
   - **Claude:** apoio na concepção, geração de rascunhos e depuração da syscall `trace` e dos utilitários `user/strace.c`, `user/stracetest.c` e `user/straceiso.c`; revisão técnica crítica do código e do relatório; redação da estrutura principal do relatório técnico em PDF.
   - **Google Gemini:** geração assistida da suíte `user/test_ps.c`, apoio na integração das branches no Git (`entrega`), checagem de código-fonte contra o relatório, ajustes finais no PDF e consolidação dos arquivos `README-TRABALHO.md` e `USO-LLM.md`.
   - **Arquivos afetados:** `kernel/proc.h`, `kernel/proc.c`, `kernel/syscall.h`, `kernel/syscall.c`, `kernel/sysproc.c`, `user/strace.c`, `user/stracetest.c`, `user/straceiso.c`, `user/test_ps.c`, `Makefile`, `README-TRABALHO.md`, `USO-LLM.md` e relatório em PDF.
3. **Erros identificados, adaptações e correções após conferência no código-fonte:**
   - **Incompatibilidade `printf` vs. `printk` no kernel:** durante a implementação de `strace`, sugestões baseadas em versões anteriores do xv6 usavam `printf` dentro de `kernel/syscall.c`, causando erro até a substituição por `printk` (nome adotado nesta versão do kernel para diferenciar do `printf` de usuário). Também houve ajustes manuais pontuais de digitação e localização de declarações entre arquivos do projeto.
   - **Adaptação à base do repositório:** ajuste de referências antigas para `kfork` e `copyout` de cinco argumentos.
   - **Revisão cruzada entre LLMs e conferência direta no código-fonte para o relatório final:**
     1. **Sincronização em `procinfo()` (`kernel/proc.c`):** descartada a justificativa incorreta presente no comentário do código de que `p->parent->pid` nunca mudaria (uma vez que `freeproc()` zera `p->pid` e o slot pode ser reaproveitado), documentando a leitura sem `wait_lock` como limitação assumida.
     2. **Ciclo de liberação de tabelas de página (`kernel/proc.c`):** corrigida a imprecisão de rascunho que atribuía o `freewalk()` ao `exit()`, registrando corretamente que a liberação ocorre no `wait()` via `kwait()`, `freeproc()` e `proc_freepagetable()`.
     3. **Endereços de topo do espaço virtual (`kernel/riscv.h` e `kernel/memlayout.h`):** verificado `MAXVA = (1L << (9 + 9 + 9 + 12 - 1))` (`0x4000000000`) e esclarecido que `0x3ffffff000` corresponde ao `TRAMPOLINE` (e não ao `TRAPFRAME`, em `0x3fffffe000`), apesar do rótulo impresso pelos testes.
     4. **Verificações de `copyout` (`kernel/vm.c`):** conferida a função linha a linha para explicar exatamente qual guarda rejeita cada endereço de teste (`(*pte & PTE_W) == 0` para `NULL` no segmento `.text`, e `walkaddr`/`vmfault` para `KERNBASE` e `TRAMPOLINE` sem `PTE_U`).
     5. **Comportamento do `pr.lock` em `printk`:** refinada a explicação para distinguir a serialização entre chamadas de `printk` no kernel da intercalação com `write()` do espaço de usuário observada na saída real do `straceiso`.
4. **Validação:** recompilação limpa (`make clean && make qemu`) na branch `entrega`, execução de todos os comandos interativos, das quatro suítes (`test_uf`, `test_ps`, `stracetest`, `straceiso`) e de `usertests` completo (`ALL TESTS PASSED`).
