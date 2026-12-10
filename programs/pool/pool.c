#include "logos.h"

// Pool deadlock: R0 is a pool of 3 units. Three 
int main() {
  int pid = getpid();
  ResourceClaim claims[] = {{0, 1}, {0, 1}};

  for (;;) {
    int code = acquire_all(claims, 2, 10);
    if (code < 0) {
      sleep(20);
      continue;
    }

    printf("T%d completed a round!\n", pid);
    sleep(20);
    release_all();
  }

  return 0;
}
