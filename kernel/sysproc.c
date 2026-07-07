#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"
#include "stat.h"

struct vmstats {
    int page_faults;
    int pages_evicted;
    int pages_swapped_in;
    int pages_swapped_out;
    int resident_pages;
};
uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0;  // not reached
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
  //printf("SBRK: n=%d t=%d\n", n, t);
  t = 0;
  addr = myproc()->sz;

  if(t == SBRK_EAGER || n < 0) {
    if(growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if(addr + n < addr)
      return -1;
    if(addr + n > TRAPFRAME)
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
  if(n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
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

// Hello system call - prints a hello message from kernel
uint64
sys_hello(void)
{
  printf("Hello from the kernel!\n");
  return 0;
}

// Alternative implementation to get current process ID
uint64
sys_getpid2(void)
{
  return myproc()->pid;
}

// System call wrapper for getppid - returns parent process ID
uint64
sys_getppid(void)
{
  return getppid();
}

// System call wrapper for getnumchild - returns number of alive children
uint64
sys_getnumchild(void)
{
  return getnumchild();
}

// System call for getsyscount - returns syscall count for current process
uint64
sys_getsyscount(void)
{
  return myproc()->syscallcounter;
}

// System call wrapper for getchildsyscount - returns syscall count for a child process
uint64
sys_getchildsyscount(void)
{
  int pid;
  argint(0, &pid);  // Get PID argument from user space

  return getchildsyscount(pid);
}

// System call for getlevel - returns current MLFQ level of calling process
uint64
sys_getlevel(void)
{
  struct proc *p = myproc();
  int curr_level;

  // Acquire process lock to safely read queue level
  acquire(&p->lock);
  curr_level = p->queue_level; // Read current queue level
  release(&p->lock);

  return curr_level;
}

// System call wrapper for getmlfqinfo - Retrieves detailed scheduling statistics of the process with the given PID
uint64
sys_getmlfqinfo(void)
{
  int pid; // PID of the process to query
  uint64 struct_ptr; // Pointer to user-space struct to fill with MLFQ info

  argint(0, &pid);  // Get PID argument from user space
  argaddr(1, &struct_ptr);  // Get pointer to user-space struct

  return getmlfqinfo(pid, struct_ptr);
}

uint64 sys_getvmstats(void) {
    int pid;
    uint64 st_ptr;
    struct proc *p;
    struct vmstats temp_stats;
    int found = 0;

    argint(0, &pid);
    argaddr(1, &st_ptr);

    for (p = proc; p < &proc[NPROC]; p++) {
        acquire(&p->lock);
        if (p->pid == pid && p->state != UNUSED) {
            temp_stats.page_faults = p->page_faults;
            temp_stats.pages_evicted = p->pages_evicted;
            temp_stats.pages_swapped_in = p->pages_swapped_in;
            temp_stats.pages_swapped_out = p->pages_swapped_out;
            temp_stats.resident_pages = p->resident_pages;
            found = 1;
            release(&p->lock);
            break;
        }
        release(&p->lock);
    }

    if (!found) return -1; // -1 if PID invalid [cite: 110]

    struct proc *curr = myproc();
    if (copyout(curr->pagetable, st_ptr, (char *)&temp_stats, sizeof(temp_stats)) < 0) {
        return -1;
    }
    
    return 0; // 0 on success [cite: 109]
}

uint64
sys_getdiskinfo(void)
{
  int pid;
  uint64 st_ptr; // user pointer to struct diskinfo

argint(0, &pid);
argaddr(1, &st_ptr);

  extern struct proc proc[]; // Access the global proc array
  struct proc *p;
  struct diskinfo di;
  int found = 0;
  
  for(p = proc; p < &proc[NPROC]; p++){
    acquire(&p->lock);
    if(p->pid == pid && p->state != UNUSED){
      di.disk_reads = p->disk_reads;
      di.disk_writes = p->disk_writes;
      di.total_disk_latency = p->total_disk_latency;
      di.disk_requests = p->disk_requests;
      found = 1;
      release(&p->lock);
      break;
    }
    release(&p->lock);
  }
  
  if(!found) return -1;
  
  // Safely copy the struct to user space
  if(copyout(myproc()->pagetable, st_ptr, (char *)&di, sizeof(di)) < 0)
    return -1;
    
  return 0;
}