#ifndef _PINFO_H_
#define _PINFO_H_

// Process information structure, shared between kernel and user space.
// Used by the getprocs syscall to return process data to the ps command.
struct pinfo {
  int pid;      // Process ID
  int ppid;     // Parent process ID (0 if no parent)
  int state;    // Process state (matches enum procstate in proc.h)
  uint64 sz;    // Size of process memory (bytes)
  char name[16]; // Process name
};

#endif
