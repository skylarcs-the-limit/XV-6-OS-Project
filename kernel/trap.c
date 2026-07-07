#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"

struct spinlock tickslock;
uint ticks;

void global_priority_boost(void); // Forward declaration of global priority boost function

extern char trampoline[], uservec[];

// in kernelvec.S, calls kerneltrap().
void kernelvec();

extern int devintr();

void
trapinit(void)
{
  initlock(&tickslock, "time");
}

// set up to take exceptions and traps while in the kernel.
void
trapinithart(void)
{
  w_stvec((uint64)kernelvec);
}

//
// handle an interrupt, exception, or system call from user space.
// called from, and returns to, trampoline.S
// return value is user satp for trampoline.S to switch to.
//
uint64
usertrap(void)
{
  int which_dev = 0;

  if((r_sstatus() & SSTATUS_SPP) != 0)
    panic("usertrap: not from user mode");

  // send interrupts and exceptions to kerneltrap(),
  // since we're now in the kernel.
  w_stvec((uint64)kernelvec);  //DOC: kernelvec

  struct proc *p = myproc();
  
  // save user program counter.
  p->trapframe->epc = r_sepc();
  
  if(r_scause() == 8){
    // system call

    if(killed(p))
      kexit(-1);

    // sepc points to the ecall instruction,
    // but we want to return to the next instruction.
    p->trapframe->epc += 4;

    // an interrupt will change sepc, scause, and sstatus,
    // so enable only now that we're done with those registers.
    intr_on();

    syscall();
  } else if((which_dev = devintr()) != 0){
    // ok
  } else if (r_scause() == 13 || r_scause() == 15) {
    uint64 va = PGROUNDDOWN(r_stval());
    pte_t *pte = walk(p->pagetable, va, 0);
    char *mem;

    if (pte && !(*pte & PTE_V) && (*pte & PTE_S)) {
        // --- SWAP-IN PATH ---
        int slot = (int)((*pte) >> 10);
        uint flags = (*pte) & 0x3FF;

        mem = kalloc();
        if (mem == 0) {
            mem = (char*)evict_page();
            if (mem == 0) { p->killed = 1; goto fault_end; }
        }

        swap_read(slot, mem);
        swap_free(slot);

        *pte = PA2PTE(mem) | (flags & ~PTE_S) | PTE_V;
        sfence_vma();

        frame_register((uint64)mem, p, va);
        p->pages_swapped_in++;
        p->resident_pages++;
        p->page_faults++;

    } else {
        // --- NORMAL PAGE FAULT (lazy alloc) PATH ---
        
        // FIX 1: Only check if it exceeds heap boundary
        if (va >= p->sz) {
            p->killed = 1;
            goto fault_end; // FIX 2: Never return -1
        }

        mem = kalloc();
        if (mem == 0) {
            uint64 free_pa = evict_page();
            if (free_pa == 0) { p->killed = 1; goto fault_end; }
            mem = (char*)free_pa;
            memset(mem, 0, PGSIZE);
        }

        if (mappages(p->pagetable, va, PGSIZE, (uint64)mem, PTE_W|PTE_R|PTE_U) < 0) {
            kfree(mem);
            p->killed = 1;
            goto fault_end;
        }

        frame_register((uint64)mem, p, va);
        p->page_faults++;
        p->resident_pages++;
    }
    
  fault_end:
    ; // Let the handler finish naturally so satp is safely returned
  } else {
    printf("usertrap(): unexpected scause 0x%lx pid=%d\n", r_scause(), p->pid);
    printf("            sepc=0x%lx stval=0x%lx\n", r_sepc(), r_stval());
    setkilled(p);
  }

  if(killed(p))
    kexit(-1);

  // give up the CPU if this is a timer interrupt.
  // PA2 Addition : We don't yield on every tick, but we do want to update the process's tick counts and check for preemption.
  if(which_dev == 2){

    struct proc *p = myproc(); // Get the current process
    if (p) {

      // Acquire process lock to safely update tick counts
      acquire(&p->lock);

      p->ticks_in_current_slice++; // Increment ticks in current time slice
      p->ticks[p->queue_level]++; // Increment total ticks consumed at current queue level

      int time_slice_quanta[] = {2, 4, 8, 16}; // Time slice quanta for each queue level

      // Check if the process has consumed its entire time slice
      if (p->ticks_in_current_slice >= time_slice_quanta[p->queue_level]) {

        // Calculate Delta S and Delta T
        int delta_S = p->syscallcounter - p->syscall_count_snapshot; // Syscalls made since last scheduled
        int delta_T = p->ticks_in_current_slice; // Ticks consumed in current slice

        // Syscall Aware Demotion Rule: If Delta S >= Delta T, keep the process at the same priority level
        if (delta_S < delta_T) {
          // Demote the process to the next lower priority queue, if not already at the lowest
          if (p->queue_level < 3) {
            p->queue_level++;
          }
        }

        // Else the process is interactive and should not be demoted, so we keep it at the same priority level

        // Release process lock before yielding
        release(&p->lock);
        yield(); // Yield to allow scheduler to run other processes

      } else {

        // Release process lock if not yielding yet
        release(&p->lock);

      }

    }

  }

  prepare_return();

  // the user page table to switch to, for trampoline.S
  uint64 satp = MAKE_SATP(p->pagetable);

  // return to trampoline.S; satp value in a0.
  return satp;
}

//
// set up trapframe and control registers for a return to user space
//
void
prepare_return(void)
{
  struct proc *p = myproc();

  // we're about to switch the destination of traps from
  // kerneltrap() to usertrap(). because a trap from kernel
  // code to usertrap would be a disaster, turn off interrupts.
  intr_off();

  // send syscalls, interrupts, and exceptions to uservec in trampoline.S
  uint64 trampoline_uservec = TRAMPOLINE + (uservec - trampoline);
  w_stvec(trampoline_uservec);

  // set up trapframe values that uservec will need when
  // the process next traps into the kernel.
  p->trapframe->kernel_satp = r_satp();         // kernel page table
  p->trapframe->kernel_sp = p->kstack + PGSIZE; // process's kernel stack
  p->trapframe->kernel_trap = (uint64)usertrap;
  p->trapframe->kernel_hartid = r_tp();         // hartid for cpuid()

  // set up the registers that trampoline.S's sret will use
  // to get to user space.
  
  // set S Previous Privilege mode to User.
  unsigned long x = r_sstatus();
  x &= ~SSTATUS_SPP; // clear SPP to 0 for user mode
  x |= SSTATUS_SPIE; // enable interrupts in user mode
  w_sstatus(x);

  // set S Exception Program Counter to the saved user pc.
  w_sepc(p->trapframe->epc);
}

// interrupts and exceptions from kernel code go here via kernelvec,
// on whatever the current kernel stack is.
void 
kerneltrap()
{
  int which_dev = 0;
  uint64 sepc = r_sepc();
  uint64 sstatus = r_sstatus();
  uint64 scause = r_scause();
  
  if((sstatus & SSTATUS_SPP) == 0)
    panic("kerneltrap: not from supervisor mode");
  if(intr_get() != 0)
    panic("kerneltrap: interrupts enabled");

  if((which_dev = devintr()) == 0){
    // interrupt or trap from an unknown source
    printf("scause=0x%lx sepc=0x%lx stval=0x%lx\n", scause, r_sepc(), r_stval());
    panic("kerneltrap");
  }

  // give up the CPU if this is a timer interrupt.
  // PA2 Addition : We don't yield on every tick, but we do want to update the process's tick counts and check for preemption.
  if(which_dev == 2 && myproc() != 0){

    struct proc *p = myproc(); // Get the current process
    if (p) {

      // Acquire process lock to safely update tick counts
      acquire(&p->lock);

      p->ticks_in_current_slice++; // Increment ticks in current time slice
      p->ticks[p->queue_level]++; // Increment total ticks consumed at current queue level

      int time_slice_quanta[] = {2, 4, 8, 16}; // Time slice quanta for each queue level

      // Check if the process has consumed its entire time slice
      if (p->ticks_in_current_slice >= time_slice_quanta[p->queue_level]) {

        // Calculate Delta S and Delta T
        int delta_S = p->syscallcounter - p->syscall_count_snapshot; // Syscalls made since last scheduled
        int delta_T = p->ticks_in_current_slice; // Ticks consumed in current slice

        // Syscall Aware Demotion Rule: If Delta S >= Delta T, keep the process at the same priority level
        if (delta_S < delta_T) {
          // Demote the process to the next lower priority queue, if not already at the lowest
          if (p->queue_level < 3) {
            p->queue_level++;
          }
        }

        // Else the process is interactive and should not be demoted, so we keep it at the same priority level

        // Release process lock before yielding
        release(&p->lock);
        yield(); // Yield to allow scheduler to run other processes

      } else {

        // Release process lock if not yielding yet
        release(&p->lock);

      }

    }

  }

  // the yield() may have caused some traps to occur,
  // so restore trap registers for use by kernelvec.S's sepc instruction.
  w_sepc(sepc);
  w_sstatus(sstatus);
}

void
clockintr()
{

  int boost_trigger = 0;

  if(cpuid() == 0){
    acquire(&tickslock);
    ticks++;
    wakeup(&ticks);

    // Check if it's time for a global priority boost
    if (ticks % 128 == 0) {
      boost_trigger = 1; // Set flag to trigger global boost outside of lock
    }

    release(&tickslock);

    // Trigger boost outside of tickslock to avoid holding the lock during potentially long operation
    if (boost_trigger) {
      global_priority_boost(); // Boost all processes to highest priority every 128 ticks
    }
    
  }

  // ask for the next timer interrupt. this also clears
  // the interrupt request. 1000000 is about a tenth
  // of a second.
  w_stimecmp(r_time() + 1000000);
}

// check if it's an external interrupt or software interrupt,
// and handle it.
// returns 2 if timer interrupt,
// 1 if other device,
// 0 if not recognized.
int
devintr()
{
  uint64 scause = r_scause();

  if(scause == 0x8000000000000009L){
    // this is a supervisor external interrupt, via PLIC.

    // irq indicates which device interrupted.
    int irq = plic_claim();

    if(irq == UART0_IRQ){
      uartintr();
    } else if(irq == VIRTIO0_IRQ){
      virtio_disk_intr();
    } else if(irq){
      printf("unexpected interrupt irq=%d\n", irq);
    }

    // the PLIC allows each device to raise at most one
    // interrupt at a time; tell the PLIC the device is
    // now allowed to interrupt again.
    if(irq)
      plic_complete(irq);

    return 1;
  } else if(scause == 0x8000000000000005L){
    // timer interrupt.
    clockintr();
    return 2;
  } else {
    return 0;
  }
}

