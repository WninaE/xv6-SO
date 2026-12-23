# xv6-SO: extensiones de xv6 (RISC-V) para Sistemas Operativos

Proyecto de la Unidad 02 de **Sistemas Operativos** (UNJBG, 2026-II). Se
modifica el núcleo y el espacio de usuario de **xv6-riscv** (MIT) para
observar cómo el sistema administra la memoria, los procesos, los archivos y
la entrada/salida, y para validar los parámetros que llegan del usuario al
núcleo.

## Integrantes

| Integrante | Responsabilidad principal |
|---|---|
| _Raul Farid Banchello Pino Rojas_ | Entregable 1: memoria (`meminfo`, `memtest`) |
| _Hugo Antonio Ordoño Quispe_ | Entregable 2: procesos (`psinfo`, `cpuwork`) |
| _William Andre Nina Estuco_ | Entregable 3: archivos y E/S (`fileinfo`, `iotest`) |


El Entregable 4 (seguridad, `sectest` y comparación xv6 vs. Linux) se trabajó
entre todos.

## Versión base de xv6

- Repositorio original: <https://github.com/mit-pdos/xv6-riscv>
- Enlace del video : <https://youtu.be/taIRRmCZHVc>
- Rama `riscv`, commit base: **`fa2ddcb7ca87a77af579380a6eafd5aff163b44f`**

Se conservan el archivo `LICENSE` y el `README` originales del MIT, con sus
avisos de autoría.

## Requisitos de software

- Ubuntu 24.04 LTS (nativo, máquina virtual o WSL 2)
- Compilador cruzado `gcc-riscv64-linux-gnu` y `binutils-riscv64-linux-gnu`
- QEMU 7.2 o superior (`qemu-system-misc`)
- `git`, `make`, `gdb-multiarch` (opcional, para depurar)

```sh
sudo apt update
sudo apt install git build-essential gdb-multiarch qemu-system-misc \
                 gcc-riscv64-linux-gnu binutils-riscv64-linux-gnu bc
```

## Compilación y ejecución

```sh
git clone <URL-de-este-repositorio>
cd xv6-SO
make qemu            # compila y arranca xv6 (3 CPU por defecto)
make qemu CPUS=1     # un procesador virtual
make qemu CPUS=3     # tres procesadores virtuales
make clean           # borra binarios y fs.img
```

Para salir de QEMU: `Ctrl + A` y luego `X`.

## Cambios realizados

### Núcleo (`kernel/`)

| Archivo | Cambio |
|---|---|
| `meminfo.h` | Nueva `struct meminfo` (tamaño de página, marcos libres, bytes libres, tamaño del proceso). |
| `kalloc.c` | `kfreepages()`: cuenta los marcos de la lista libre bajo `kmem.lock`. |
| `proc.h` | Campo `dispatches` en `struct proc` y `struct procinfo` para el usuario. |
| `proc.c` | `dispatches` se pone a 0 en `allocproc()`/`freeproc()` y se incrementa en `scheduler()` cada vez que el proceso pasa a `RUNNING`. Nueva `kgetprocs()`. |
| `sysproc.c` | Llamadas `sys_meminfo()` y `sys_getprocs()`, con validación de parámetros y `copyout()`. |
| `syscall.h`, `syscall.c` | Números `SYS_meminfo` (23) y `SYS_getprocs` (24) y su registro en la tabla. |
| `defs.h` | Prototipos de `kfreepages()` y `kgetprocs()`. |
| `fcntl.h`, `sysfile.c` | Bandera `O_APPEND`: `open()` coloca el desplazamiento al final del archivo. |

### Espacio de usuario (`user/`)

| Programa | Entregable | Descripción |
|---|---|---|
| `meminfo` | 1 | Muestra tamaño de página, marcos libres, memoria libre y memoria del proceso. |
| `memtest` | 1 | Pide memoria con `sbrk()`, escribe en cada página, la libera y compara; incluye `sbrklazy` y pruebas de punteros inválidos. |
| `psinfo` | 2 | Lista PID, nombre, estado y número de despachos de cada proceso. |
| `cpuwork` | 2 | Crea 3 hijos con carga de CPU idéntica y mide despachos y ticks. |
| `fileinfo` | 3 | Muestra nombre, tipo, inodo, tamaño, enlaces, tamaño de bloque y bloques estimados de un archivo. |
| `iotest` | 3 | Escribe y lee 64 KiB con búferes de 1, 128 y 1024 bytes; cuenta llamadas y ticks. |
| `sectest` | 4A | Llama a `meminfo()` y `getprocs()` con parámetros inválidos y verifica que el núcleo responde -1 sin caerse. |
| `sh.c` | 3 | `>>` ahora abre con `O_APPEND` y agrega al final del archivo (en xv6 original sobrescribía desde el inicio). |

## Ejemplos de uso

```text
$ meminfo

INFORMACION DE MEMORIA
Tamano de pagina     : 4096 bytes
Marcos libres        : 32532
Memoria fisica libre : 130128 KiB
Memoria del proceso  : 16384 bytes
```

```text
$ psinfo
PID	NOMBRE		ESTADO		DESPACHOS
1	init		SLEEPING		35
2	sh		SLEEPING		16
5	psinfo		RUNNING		6
```

```text
$ cpuwork            # carga por defecto: 1000 millones de iteraciones por hijo
$ cpuwork 300        # carga más ligera
$ cpuwork &          # en segundo plano, para ejecutar psinfo mientras corre
$ psinfo
```

```text
$ echo Sistema Operativos > datos.txt
$ fileinfo datos.txt
Archivo          : datos.txt
Tipo             : Archivo regular
Inodo            : 31
Tamano           : 19 bytes
Enlaces          : 1
Tamano de bloque : 1024 bytes
Bloques de datos : 1 (estimado)
$ echo Unidad II >> datos.txt
$ fileinfo datos.txt          # Tamano: 29 bytes
$ ln datos.txt copia.txt
$ fileinfo copia.txt          # mismo inodo, Enlaces: 2
$ rm copia.txt
$ fileinfo datos.txt          # Enlaces: 1
$ fileinfo noexiste
fileinfo: error al abrir 'noexiste' (no existe o sin acceso)
```

```text
$ iotest     # la prueba de 1 byte tarda varios minutos en QEMU
$ memtest
$ sectest
```

## Resultados de referencia

Medidos en QEMU sin aceleración por hardware; los valores cambian según la
máquina.

| Prueba | 1 CPU | 3 CPU |
|---|---|---|
| `cpuwork` (ticks totales) | 89 | 32 |
| `cpuwork` (despachos por hijo) | 29 a 32 | 31 a 32 |

| `iotest` búfer | Llamadas write/read | Ticks escritura | Ticks lectura |
|---|---|---|---|
| 1 B | 65536 / 65536 | 2927 | 79 |
| 128 B | 512 / 512 | 30 | 1 |
| 1024 B | 64 / 64 | 5 | 1 |

## Licencia

xv6 es software del MIT distribuido bajo la licencia incluida en `LICENSE`.
Las modificaciones de este repositorio se distribuyen bajo la misma licencia.
