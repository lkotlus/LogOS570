#include "logos.h"

// Pool deadlock: R0 is a pool of 3 units. Three 
int main() {
  int pid = getpid();

  // Infinite deadlock backoff loop
  ResourceClaim claims[] = {{0, 1}, {0, 1}};
  sbacquire(claims, 2);

  printf("T%d: got 2 units\n", pid);
  sleep(10);
  release_all();
  return 0;
}
