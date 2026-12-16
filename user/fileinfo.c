#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fs.h"
#include "user/user.h"
#include "kernel/fcntl.h"

char* tipo_archivo(short type) {
  switch(type) {
    case T_FILE:   return "Archivo regular";
    case T_DIR:    return "Directorio";
    case T_DEVICE: return "Dispositivo";
    default:       return "Desconocido";
  }
}

int main(int argc, char *argv[]) {
  int fd;
  struct stat st;

  // Validación de parámetros (Entregable 4A)
  if(argc != 2){
    fprintf(2, "Uso: fileinfo <nombre_archivo>\n");
    exit(1);
  }

  // Intentar abrir el archivo en modo solo lectura
  if((fd = open(argv[1], O_RDONLY)) < 0){
    fprintf(2, "fileinfo: error al abrir '%s' (no existe o sin acceso)\n", argv[1]);
    exit(1);
  }

  // Obtener metadatos desde el inodo
  if(fstat(fd, &st) < 0){
    fprintf(2, "fileinfo: no se pudo obtener stat de '%s'\n", argv[1]);
    close(fd);
    exit(1);
  }

  // Cálculo de bloques redondeando hacia arriba: ceil(size / BSIZE)
  uint64 bloques_est = (st.size + BSIZE - 1) / BSIZE;

  printf("Archivo          : %s\n", argv[1]);
  printf("Tipo             : %s\n", tipo_archivo(st.type));
  printf("Inodo            : %d\n", st.ino);
  printf("Tamano           : %d bytes\n", (int)st.size);
  printf("Enlaces          : %d\n", st.nlink);
  printf("Tamano de bloque : %d bytes\n", BSIZE);
  printf("Bloques de datos : %d (estimado)\n", (int)bloques_est);

  close(fd);
  exit(0);
}

