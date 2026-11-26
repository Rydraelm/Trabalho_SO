struct sysinfo {
  uint64 totalmem;  // bytes gerenciados pelo alocador
  uint64 freemem;   // bytes livres (paginas na lista livre * PGSIZE)
};