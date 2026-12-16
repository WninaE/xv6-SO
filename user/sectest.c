// Entregable 4A: pruebas de seguridad y proteccion.
// Llama a meminfo() y getprocs() con parametros incorrectos, direcciones
// invalidas y buferes insuficientes. Ninguna llamada debe colgar ni
// reiniciar el sistema: el nucleo debe responder -1 (o copiar solo lo
// que cabe) y el proceso debe seguir ejecutandose.
#include "kernel/types.h"
#include "kernel/meminfo.h"
#include "user/user.h"

static int fallas = 0;

static void
check(char *desc, int obtenido, int esperado)
{
  int ok = (obtenido == esperado);
  if (!ok)
    fallas++;
  printf("  %s -> %d (esperado %d) %s\n", desc, obtenido, esperado,
         ok ? "OK" : "FALLA");
}

int
main(void)
{
  struct procinfo uno[1];
  struct procinfo muchos[64];
  struct meminfo m;
  char *fin = sbrk(0);
  int n;

  printf("\n=== meminfo() ===\n");
  check("puntero nulo", meminfo(0), -1);
  check("direccion del nucleo 0x80000000", meminfo((struct meminfo *)0x80000000L), -1);
  check("direccion fuera del proceso", meminfo((struct meminfo *)(fin + 4096 * 8)), -1);
  check("cruza el final del proceso", meminfo((struct meminfo *)(fin - 8)), -1);
  check("puntero valido", meminfo(&m), 0);

  printf("\n=== getprocs() ===\n");
  check("puntero nulo", getprocs(0, 10), -1);
  check("max negativo", getprocs(muchos, -5), -1);
  check("direccion del nucleo 0x80000000", getprocs((struct procinfo *)0x80000000L, 10), -1);
  check("direccion fuera del proceso", getprocs((struct procinfo *)(fin + 4096 * 8), 10), -1);
  check("max = 0 (no copia nada)", getprocs(muchos, 0), 0);
  check("bufer de 1 elemento (copia solo 1)", getprocs(uno, 1), 1);
  n = getprocs(muchos, 1000);  // max mayor que NPROC: se limita a NPROC
  check("max = 1000 (se limita a NPROC)", n > 0 && n <= 64, 1);

  printf("\n=== fileinfo / open ===\n");
  check("open de archivo inexistente", open("no_existe.txt", 0), -1);

  printf("\nsectest: %s (%d fallas). El sistema sigue funcionando.\n",
         fallas == 0 ? "TODO OK" : "HAY FALLAS", fallas);
  exit(fallas != 0);
}
