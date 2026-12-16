#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

#define TOTAL_BYTES (64 * 1024) // 64 KiB = 65536 bytes

void probar_buffer(int buf_size) {
  char buf[1024]; // Búfer máximo necesario (1024 bytes)
  int fd;
  int bytes_procesados;
  int llamadas_write = 0;
  int llamadas_read = 0;
  int t_inicio, t_fin, ticks_write, ticks_read;

  // Llenar el búfer con datos de prueba
  for(int i = 0; i < buf_size; i++) {
    buf[i] = 'A' + (i % 26);
  }

  // --- FASE DE ESCRITURA ---
  unlink("io_temp.bin"); // Asegurar que no exista previamente
  fd = open("io_temp.bin", O_CREATE | O_WRONLY);
  if(fd < 0) {
    fprintf(2, "iotest: error al crear archivo temporal\n");
    exit(1);
  }

  t_inicio = uptime();
  bytes_procesados = 0;
  while(bytes_procesados < TOTAL_BYTES) {
    int n = write(fd, buf, buf_size);
    if(n != buf_size) {
      fprintf(2, "iotest: error de escritura en byte %d\n", bytes_procesados);
      close(fd);
      exit(1);
    }
    bytes_procesados += n;
    llamadas_write++;
  }
  close(fd);
  t_fin = uptime();
  ticks_write = t_fin - t_inicio;

  // --- FASE DE LECTURA ---
  fd = open("io_temp.bin", O_RDONLY);
  if(fd < 0) {
    fprintf(2, "iotest: error al abrir archivo para lectura\n");
    exit(1);
  }

  t_inicio = uptime();
  bytes_procesados = 0;
  while(bytes_procesados < TOTAL_BYTES) {
    int n = read(fd, buf, buf_size);
    if(n <= 0) {
      break;
    }
    bytes_procesados += n;
    llamadas_read++;
  }
  close(fd);
  t_fin = uptime();
  ticks_read = t_fin - t_inicio;

  // Limpiar archivo temporal
  unlink("io_temp.bin");

  // Imprimir resultados de esta prueba
  printf("Buffer: %d B | Llamadas W/R: %d / %d | Ticks Write: %d | Ticks Read: %d\n",
         buf_size, llamadas_write, llamadas_read, ticks_write, ticks_read);
}

int main(int argc, char *argv[]) {
  printf("=== PRUEBA DE RENDIMIENTO E/S (64 KiB = %d bytes) ===\n", TOTAL_BYTES);
  
  probar_buffer(1);
  probar_buffer(128);
  probar_buffer(1024);

  printf("=== PRUEBA FINALIZADA ===\n");
  exit(0);
}
