#include "logos.h"

// Pool deadlock: R0 is a pool of 3 units. Three 
int main() {
  int pid = getpid();

  // Infinite deadlock backoff loop
  for (;;) {
    if (acquire(0, 1) == 0) {
      printf("T%d: holding 1 unit of R0, wants 1 more\n", pid);
      sleep(20);
      if (acquire(0, 1) == 0) {
        break;
      }
    }
    printf("T%d: would deadlock, backing off\n", pid);
    backoff(10 + pid * 5);
  }

  printf("T%d: got 2 units\n", pid);
  sleep(10);
  release(0, 2);
  return 0;
}
