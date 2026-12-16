// Entregable 1: comando meminfo
// Muestra informacion de la memoria usando la llamada al sistema meminfo().
#include "kernel/types.h"
#include "kernel/meminfo.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  struct meminfo info;

  if (meminfo(&info) < 0) {
    fprintf(2, "meminfo: error en la llamada al sistema\n");
    exit(1);
  }

  printf("\nINFORMACION DE MEMORIA\n");
  printf("Tamano de pagina     : %ld bytes\n", info.pagesize);
  printf("Marcos libres        : %ld\n", info.freepages);
  printf("Memoria fisica libre : %ld KiB\n", info.freebytes / 1024);
  printf("Memoria del proceso  : %ld bytes\n", info.procsize);
  exit(0);
}
