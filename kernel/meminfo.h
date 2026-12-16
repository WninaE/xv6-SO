// Entregable 1: estructura que el nucleo llena en la llamada
// al sistema meminfo() y copia al espacio de usuario.
// La comparten kernel/sysproc.c y los programas de user/.
struct meminfo {
  uint64 pagesize;   // tamano de pagina / marco (PGSIZE)
  uint64 freepages;  // marcos en la lista libre de kalloc.c
  uint64 freebytes;  // memoria fisica libre en bytes
  uint64 procsize;   // tamano del espacio virtual del proceso (p->sz)
};
