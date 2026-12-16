#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"
#include "meminfo.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0; // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if (t == SBRK_EAGER || n < 0) {
    if (growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if (addr + n < addr)
      return -1;
    if (addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if (n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while (ticks - ticks0 < n) {
    if (killed(myproc())) {
      release(&tickslock);
      return -1;
    }
    sleep_prepare(&ticks);
    release(&tickslock);
    sleep();
    acquire(&tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}


uint64
sys_getprocs(void)
{
  uint64 addr;
  int max;

  argaddr(0, &addr);
  argint(1, &max);

  return kgetprocs(addr, max);
}
// Entregable 1 (y 4A): int meminfo(struct meminfo *info)
// Llena una struct meminfo con datos del nucleo y la copia a la
// direccion de usuario 'info'. Devuelve 0 si todo va bien y -1 si
// el puntero no es valido.
uint64
sys_meminfo(void)
{
  uint64 uaddr;           // direccion de usuario (no se usa directamente)
  struct meminfo info;    // copia local, vive en la pila del nucleo
  struct proc *p = myproc();

  argaddr(0, &uaddr);

  // Validacion de parametros (Entregable 4A):
  // puntero nulo o que no cabe dentro del espacio del proceso.
  if (uaddr == 0)
    return -1;
  if (uaddr >= p->sz || uaddr + sizeof(info) > p->sz ||
      uaddr + sizeof(info) < uaddr)  // desbordamiento
    return -1;

  info.pagesize  = PGSIZE;
  info.freepages = kfreepages();
  info.freebytes = info.freepages * PGSIZE;
  info.procsize  = p->sz;

  // Nunca escribimos en 'uaddr' directamente: copyout() recorre la
  // tabla de paginas del proceso y falla (-1) si la pagina no esta
  // mapeada o no es escribible por el usuario.
  if (copyout(p->pagetable, p->sz, uaddr, (char *)&info, sizeof(info)) < 0)
    return -1;
  return 0;
}
