typedef unsigned int uint;
typedef unsigned short ushort;
typedef unsigned char uchar;

typedef unsigned char uint8;
typedef unsigned short uint16;
typedef unsigned int uint32;
typedef unsigned long uint64;

typedef uint64 pde_t;

#define UTSNAME_LEN 65

struct utsname {
  char sysname[UTSNAME_LEN];
  char nodename[UTSNAME_LEN];
  char release[UTSNAME_LEN];
  char version[UTSNAME_LEN];
  char machine[UTSNAME_LEN];
};

struct sysinfo {
  uint64 totalram; // Memória física utilizável total (em bytes)
  uint64 freeram;  // Memória física livre (em bytes)
  uint64 mem_unit; // Unidade base (1 byte)
};