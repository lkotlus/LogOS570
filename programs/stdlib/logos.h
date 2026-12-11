#ifndef LOGOS_H
#define LOGOS_H

#include <stdarg.h>
#include <stddef.h>

#define EDEADLK 10
#define ERRHANDLENONE 0
#define ERRHANDLEEXIT 1
#define ERRHANDLEMBAK 2
#define ERRHANDLESBAK 3

#define ERRHANDLING ERRHANDLEMBAK

typedef struct {
  int id;
  int count;
} ResourceClaim;

// Syscalls (stdlib/syscalls.asm)
void print(const char* str);
int sleep(unsigned int ticks);  // 100 ticks = 1 second, sleep(0) yields
int getpid();
int acquire(int id, int count);                                           // No error handling
int eacquire(int id, int count);                                          // Exit if the first attempt fails
int mbacquire(int id, int count);                                         // Multiplicative backoff
int sbacquire(const ResourceClaim claim[], int len);                      // Surrender + backoff
int acquire_all(const ResourceClaim claims[], int len, unsigned int gap); // Handle what to do
int release(int id, int count);                                           // 0 or -error
int release_all();                                                        // give back every unit of every resource

// Mutex shorthand
static inline int lock(int id) { return acquire(id, 1); }
static inline int unlock(int id) { return release(id, 1); }

// Library (stdlib/logos.c)
void printf(const char* fmt, ...);  // %d %u %x %s %c %%
void spin(unsigned int iterations);  // Busy-wait without giving up the CPU
void* memset(void* ptr, int c, size_t size);
void* memcpy(void* dest, const void* src, size_t len);
void exit(int status) __attribute__((noreturn)); // Releases all locks

#endif
