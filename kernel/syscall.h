// System call numbers
#define SYS_fork    1
#define SYS_exit    2
#define SYS_wait    3
#define SYS_pipe    4
#define SYS_read    5
#define SYS_kill    6
#define SYS_exec    7
#define SYS_fstat   8
#define SYS_chdir   9
#define SYS_dup    10
#define SYS_getpid 11
#define SYS_sbrk   12
#define SYS_pause  13
#define SYS_uptime 14
#define SYS_open   15
#define SYS_write  16
#define SYS_mknod  17
#define SYS_unlink 18
#define SYS_link   19
#define SYS_mkdir  20
#define SYS_close  21
// New system calls
#define SYS_hello  22               // Test system call - prints hello message
#define SYS_getpid2 23              // Alternative getpid implementation
#define SYS_getppid  24             // Get parent process ID
#define SYS_getnumchild 25          // Get number of alive child processes
#define SYS_getsyscount 26          // Get system call count for current process
#define SYS_getchildsyscount 27     // Get system call count for a child process
#define SYS_getlevel 28             // Get current MLFQ queue level for a process
#define SYS_getmlfqinfo 29          // Get MLFQ scheduling information for a process
#define SYS_getvmstats 30           // Get virtual memory statistics for a process
#define SYS_setdisksched 31 // Adjust number based on your existing PA1/PA2 syscalls
#define SYS_getdiskinfo 32 // Or whatever your next available number is