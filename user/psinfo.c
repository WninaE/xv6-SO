#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"


char *
estado_nombre(int estado)
{
    switch (estado) {
    case 0: return "UNUSED";
    case 1: return "USED";
    case 2: return "SLEEPING";
    case 3: return "RUNNABLE";
    case 4: return "RUNNING";
    case 5: return "ZOMBIE";
    default: return "DESCONOCIDO";
    }
}


int
main(void)
{
    struct procinfo procesos[64];
    int cantidad;

    cantidad = getprocs(procesos, 64);

    if (cantidad < 0) {
        printf("Error al obtener informacion de procesos\n");
        exit(1);
    }

    printf("PID\tNOMBRE\t\tESTADO\t\tDESPACHOS\n");

    for (int i = 0; i < cantidad; i++) {
        printf("%d\t%s\t\t%s\t\t%d\n",
            procesos[i].pid,
            procesos[i].name,
            estado_nombre(procesos[i].state),
            procesos[i].dispatches);
    }

    exit(0);
}

