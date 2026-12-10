#include "logos.h"

// Dining philosophers! Imagine five philosophers who all eat at a table with forks
// on their left and right. The forks are resources R0 through R4. The ith philosopher
// takes fork i (his left-hand fork), waits, then takes fork i+1 (his right-hand fork).
// Everyone gras their left fork at the start, so we deadlock in a 5-task cycle on 
// the first round.
#define PHILOSOPHERS 5

int main() {
  int pid = getpid();
  ResourceClaim claims[] = {{pid, 1}, {(pid+1) % PHILOSOPHERS, 1}};

  for (;;) {
    int code = acquire_all(claims, 2, 10);
    if (code < 0) {
      sleep(30 + pid * 7);
      continue;
    }

    printf("T%d completed a round!\n", pid);
    sleep(30);
    release_all();
    sleep(30 + pid * 7);
  }

  return 0;
}
