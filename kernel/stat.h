#define T_DIR     1   // Directory
#define T_FILE    2   // File
#define T_DEVICE  3   // Device

struct stat {
  int dev;     // File system's disk device
  uint ino;    // Inode number
  short type;  // Type of file
  short nlink; // Number of links to file
  uint64 size; // Size of file in bytes
};

struct vmstats {
    int page_faults;
    int pages_evicted;
    int pages_swapped_in;
    int pages_swapped_out;
    int resident_pages;
};

struct diskinfo {
  uint disk_reads;
  uint disk_writes;
  uint total_disk_latency;
  uint disk_requests;
};