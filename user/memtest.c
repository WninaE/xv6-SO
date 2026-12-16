// Entregable 1: programa de prueba memtest
// 1) estado inicial, 2) pide memoria con sbrk(), 3) escribe en cada pagina,
// 4) vuelve a consultar, 5) libera y comprueba que los marcos vuelven.
// Ademas: prueba con sbrklazy (reserva sin usar) y pruebas de
// parametros invalidos para la llamada al sistema (Entregable 4A).
#include "kernel/types.h"
#include "kernel/meminfo.h"
#include "user/user.h"

#define NPAGES 100   // paginas a solicitar

static void
mostrar(char *etapa, struct meminfo *m)
{
  printf("%s: marcos libres=%ld  libre=%ld KiB  proceso=%ld bytes\n",
         etapa, m->freepages, m->freebytes / 1024, m->procsize);
}

static void
consultar(char *etapa, struct meminfo *m)
{
  if (meminfo(m) < 0) {
    fprintf(2, "memtest: meminfo fallo\n");
    exit(1);
  }
  mostrar(etapa, m);
}

int
main(int argc, char *argv[])
{
  struct meminfo m0, m1, m2, m3, m4, m5;
  int pg;
  char *mem;
  int i, ok;

  // 1. Estado inicial. El tamano de pagina lo tomamos del propio nucleo.
  printf("\n=== memtest: %d paginas ===\n", NPAGES);
  consultar("1) inicial", &m0);
  pg = m0.pagesize;

  // 2. Solicitar memoria (sbrk reserva y asigna marcos de inmediato)
  mem = sbrk(NPAGES * pg);
  if (mem == SBRK_ERROR) {
    fprintf(2, "memtest: sbrk fallo\n");
    exit(1);
  }
  consultar("2) tras sbrk", &m1);

  // 3. Escribir en cada pagina y verificar
  for (i = 0; i < NPAGES; i++)
    mem[i * pg] = (char)i;
  ok = 1;
  for (i = 0; i < NPAGES; i++)
    if (mem[i * pg] != (char)i)
      ok = 0;
  printf("   escritura en %d paginas: %s\n", NPAGES, ok ? "OK" : "ERROR");

  // 4. Consultar de nuevo
  consultar("4) tras escribir", &m2);

  // 5. Liberar la memoria
  if (sbrk(-NPAGES * pg) == SBRK_ERROR) {
    fprintf(2, "memtest: sbrk negativo fallo\n");
    exit(1);
  }
  consultar("5) tras liberar", &m3);

  printf("\n   Marcos usados por sbrk   : %ld\n", m0.freepages - m1.freepages);
  printf("   Marcos recuperados       : %ld\n", m3.freepages - m2.freepages);
  printf("   Diferencia final vs inicio: %ld\n", m0.freepages - m3.freepages);

  // Extra: asignacion perezosa (sbrklazy). Crece p->sz, pero los marcos
  // solo se asignan cuando se toca cada pagina (fallo de pagina).
  printf("\n=== asignacion perezosa (sbrklazy) ===\n");
  mem = sbrklazy(NPAGES * pg);
  if (mem == SBRK_ERROR) {
    fprintf(2, "memtest: sbrklazy fallo\n");
    exit(1);
  }
  consultar("a) tras sbrklazy", &m4);
  for (i = 0; i < NPAGES / 2; i++)
    mem[i * pg] = 1;   // solo tocamos la mitad
  consultar("b) tocando la mitad", &m5);
  printf("   Marcos usados al reservar: %ld\n", m3.freepages - m4.freepages);
  printf("   Marcos usados al tocar   : %ld\n", m4.freepages - m5.freepages);
  sbrk(-NPAGES * pg);

  // Extra: un hijo pide memoria y termina; al hacer wait() el padre
  // comprueba que el nucleo devolvio todos los marcos del hijo.
  printf("\n=== proceso hijo ===\n");
  consultar("antes de fork", &m0);
  if (fork() == 0) {
    char *p = sbrk(NPAGES * pg);
    for (i = 0; i < NPAGES; i++)
      p[i * pg] = 1;
    consultar("hijo con memoria", &m1);
    exit(0);
  }
  wait(0);
  consultar("despues de wait", &m2);

  // Entregable 4A: parametros invalidos. Ninguno debe colgar el sistema.
  printf("\n=== validacion de parametros ===\n");
  printf("   puntero nulo (0)         : %d (esperado -1)\n",
         meminfo((struct meminfo *)0));
  printf("   direccion del nucleo     : %d (esperado -1)\n",
         meminfo((struct meminfo *)0x80000000L));
  printf("   fuera del proceso        : %d (esperado -1)\n",
         meminfo((struct meminfo *)(sbrk(0) + 8 * pg)));
  printf("   en el codigo (solo lect.): %d (esperado -1)\n",
         meminfo((struct meminfo *)main));
  printf("   cruza el final (sz - 8)  : %d (esperado -1)\n",
         meminfo((struct meminfo *)(sbrk(0) - 8)));
  printf("   puntero valido           : %d (esperado 0)\n", meminfo(&m0));

  printf("\nmemtest: fin\n");
  exit(0);
}
