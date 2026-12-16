#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define NCHILDREN 3

int
main(void)
{
    int pids[NCHILDREN];
    struct procinfo procesos[64];
    struct procinfo resultados[NCHILDREN];

    int inicio, fin;
    int cantidad;
    int i, j;

    inicio = uptime();

    // Crear tres procesos hijos
    for (i = 0; i < NCHILDREN; i++) {
        pids[i] = fork();

        if (pids[i] < 0) {
            printf("Error al crear proceso hijo\n");
            exit(1);
        }

        if (pids[i] == 0) {
            volatile uint trabajo = 1;

            for (j = 0; j < 10000000; j++) {
                trabajo = trabajo * 1664525 + 1013904223;
            }

            exit(0);
        }
    }

    // Consultar los contadores mientras los hijos existen
    for (i = 0; i < 30; i++) {
        cantidad = getprocs(procesos, 64);

        if (cantidad >= 0) {
            for (j = 0; j < cantidad; j++) {
                int k;

                for (k = 0; k < NCHILDREN; k++) {
                    if (procesos[j].pid == pids[k]) {
                        resultados[k] = procesos[j];
                    }
                }
            }
        }

        sleep(1);
    }

    // Esperar a que terminen los tres hijos
    for (i = 0; i < NCHILDREN; i++) {
        wait(0);
    }

    fin = uptime();

    printf("\nRESULTADOS DE CPUWORK\n");
    printf("PID\tNOMBRE\t\tESTADO\t\tDESPACHOS\n");

    for (i = 0; i < NCHILDREN; i++) {
        printf("%d\t%s\t\t%d\t\t%d\n",
               resultados[i].pid,
               resultados[i].name,
               resultados[i].state,
               resultados[i].dispatches);
    }

    printf("\nTicks transcurridos: %d\n", fin - inicio);

    exit(0);
}