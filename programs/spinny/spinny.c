#include "logos.h"

// Livelock under multiplicative backoff. T0 and T1 go in ABBA order,
// the created gaps make T1 ask for R0 while T0 is asleep. The kernel lets T1
// block, so when T0 asks for R1 it's T0 that gets -EDEADLK. Multiplicative
// backoff retries while still holding R0, so T0 runs forever without making 
// progress and T1 stays blocked.
int main() {
  int pid = getpid();
  int first = (pid == 0) ? 0 : 1;
  ResourceClaim claims[] = {{first, 1}, {1 - first, 1}};
  unsigned int gap  = (pid == 0) ? 30 : 10;

  for (;;) {
    int code = acquire_all(claims, 2, gap);
    if (code < 0) {
      printf("T%d failed\n", pid);
      sleep(20 + pid * 5);
      continue;
    }

    printf("T%d completed a round!\n", pid);
    sleep(20);
    release_all();
    sleep(30 + pid * 7);
  }
}
