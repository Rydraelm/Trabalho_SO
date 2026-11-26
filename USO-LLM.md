## Declaração de Uso de LLM — Comandos `uname` e `free`

1. **Ferramenta e Integrante:**
   * **Ferramenta:** Google Gemini (modelo Gemini).
   * **Integrante:** Alicia.

2. **Onde foi utilizada:**
   * Estudo da arquitetura do xv6-RISC-V (paginação Sv39, `copyout`, `kalloc` e *spinlocks*), apoio na implementação, criação de testes reproduzíveis e revisão de depuração.
   * **Arquivos e funções afetados:** `kernel/types.h` (`struct utsname`, `struct sysinfo`), `kernel/kalloc.c` (`kfreemem`, `ktotalmem`), `kernel/defs.h`, `kernel/sysproc.c` (`sys_uname`, `sys_sysinfo`), `user/uname.c`, `user/free.c` e `user/test_uf.c`.

3. **Como foi utilizada (objetivos, decisões aceitas e adaptadas):**
   * **Implementação no kernel:** Solicitou-se orientação para calcular a memória física livre e total no alocador do xv6 e transferir estruturas para o usuário sem desreferenciar ponteiros diretamente. Aceitou-se o uso de `acquire(&kmem.lock)`/`release(&kmem.lock)` em `kfreemem()` e o retorno de erro `-1` quando `copyout()` falha.
   * **Programas de usuário:** Utilizou-se o modelo para estruturar o tratamento de argumentos (`-asnrvm` no `uname` e `-b`/`-k`/`-m` no `free`) e a suíte de validação `user/test_uf.c` (testes de ponteiros inválidos, alocação com `sbrk` e concorrência com `fork`).

4. **Verificação no código-base, erros identificados e correções realizadas:**
   * **Assinatura de `copyout`:** A primeira sugestão considerava a assinatura padrão do xv6 com 4 argumentos. Ao inspecionar `kernel/vm.c` e `kernel/defs.h` do repositório do trabalho, identificou-se que esta versão exige **5 argumentos** (`copyout(pagetable, psz, dstva, src, len)` devido ao suporte a *lazy allocation*), sendo o código corrigido antes da compilação.
   * **Formatação do `printf` no xv6:** O `printf` nativo do xv6 não suporta especificadores de largura como `%10lu`, imprimindo o formato literal na primeira execução de `free`. O código de `user/free.c` foi corrigido com uma rotina própria (`print_padded`) para conversão de `uint64` e alinhamento de colunas.
   * **Comportamento de tabelas de páginas no teste de liberação:** Na primeira versão do teste de memória, constatou-se diferença de 8 KiB após `sbrk` negativo porque o xv6 mantém páginas de tabelas intermediárias alocadas até o encerramento do processo. O teste foi ajustado para executar a alocação em um processo filho (`fork`/`exit`), validando a devolução integral das páginas de dados e de tabelas de páginas (`130124 KiB` livres antes e depois).
   * **Validação geral:** Todas as alterações foram verificadas via compilação limpa e execução completa de `usertests -q` (`ALL TESTS PASSED`) e `test_uf` no QEMU.
