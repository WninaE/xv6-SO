// Entregable 2: programa de prueba cpuwork
// Crea NCHILDREN procesos hijos con fork() que ejecutan la misma carga
// intensiva de CPU. Mientras los hijos se ejecutan, el padre consulta
// periodicamente getprocs() y guarda el ultimo valor visto de cada hijo.
// Al final muestra los despachos de cada hijo y los ticks totales (uptime).
//
// Uso: cpuwork [millones_de_iteraciones]   (por defecto 1000)
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define NCHILDREN 3
#define MAXPROCS  64

static char *
estado_nombre(int estado)
{
  switch (estado) {
  case 0: return "UNUSED";
  case 1: return "USED";
  case 2: return "SLEEPING";
  case 3: return "RUNNABLE";
  case 4: return "RUNNING";
  case 5: return "ZOMBIE";
  default: return "?";
  }
}

static struct procinfo procesos[MAXPROCS];

// Actualiza 'res' con la informacion actual de los hijos.
// Devuelve cuantos hijos siguen vivos (no ZOMBIE).
static int
muestrear(int *pids, struct procinfo *res)
{
  int n, j, k, vivos = 0;

  n = getprocs(procesos, MAXPROCS);
  for (j = 0; j < n; j++)
    for (k = 0; k < NCHILDREN; k++)
      if (procesos[j].pid == pids[k]) {
        res[k] = procesos[j];
        if (procesos[j].state != 5)
          vivos++;
      }
  return vivos;
}

static void
imprimir(char *titulo, int *pids, struct procinfo *res)
{
  int k;
  printf("\n%s\n", titulo);
  printf("PID\tNOMBRE\t\tESTADO\t\tDESPACHOS\n");
  for (k = 0; k < NCHILDREN; k++)
    printf("%d\t%s\t\t%s\t%d\n", pids[k], res[k].name,
           estado_nombre(res[k].state), res[k].dispatches);
}

int
main(int argc, char *argv[])
{
  int pids[NCHILDREN];
  struct procinfo res[NCHILDREN];
  uint64 iter = 1000;
  int inicio, fin, i;

  if (argc > 1)
    iter = atoi(argv[1]);
  if (iter == 0) {
    fprintf(2, "uso: cpuwork [millones_de_iteraciones > 0]\n");
    exit(1);
  }
  iter *= 1000000;

  memset(res, 0, sizeof(res));
  inicio = uptime();

  for (i = 0; i < NCHILDREN; i++) {
    pids[i] = fork();
    if (pids[i] < 0) {
      fprintf(2, "cpuwork: fork fallo\n");
      exit(1);
    }
    if (pids[i] == 0) {
      // Carga de trabajo identica para todos los hijos (solo CPU).
      volatile uint64 x = 1;
      uint64 j;
      for (j = 0; j < iter; j++)
        x = x * 1664525 + 1013904223;
      exit(0);
    }
  }

  // Esperar un momento y tomar una foto con los hijos en ejecucion.
  pause(5);
  muestrear(pids, res);
  imprimir("HIJOS EN EJECUCION (a los 5 ticks)", pids, res);

  // Seguir muestreando (sin consumir CPU: pause) hasta que terminen.
  // Un hijo en ZOMBIE conserva su contador final de despachos.
  while (muestrear(pids, res) > 0)
    pause(1);

  for (i = 0; i < NCHILDREN; i++)
    wait(0);
  fin = uptime();

  imprimir("RESULTADO FINAL", pids, res);
  printf("\nTicks transcurridos: %d\n", fin - inicio);
  exit(0);
}
