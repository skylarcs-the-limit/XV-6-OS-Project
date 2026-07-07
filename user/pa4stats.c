#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int main(int argc, char *argv[]) {
    if(argc < 2) {
        printf("Usage: pa4stats [pid]\n");
        exit(1);
    }

    int pid = atoi(argv[1]);
    struct diskinfo di;
    
    if(getdiskinfo(pid, &di) < 0) {
        printf("Error: Could not retrieve disk info for PID %d\n", pid);
        exit(1);
    }

    printf("\n=== PA4 Disk Statistics for PID %d ===\n", pid);
    printf("Total Disk Reads     : %d\n", di.disk_reads);
    printf("Total Disk Writes    : %d\n", di.disk_writes);
    
    uint avg_latency = 0;
    if(di.disk_requests > 0) {
        avg_latency = di.total_disk_latency / di.disk_requests;
    }
    
    printf("Total Disk Requests  : %d\n", di.disk_requests);
    printf("Average Disk Latency : %d\n", avg_latency);
    printf("======================================\n\n");
    
    exit(0);
}