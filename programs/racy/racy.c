#include "logos.h"

// An ABBA alternative: opposite lock orders without the sleep. So we only have deadlock
// when a timer tick lands inside the defined WINDOW and the other task takes its first lock.
// We run perfectly fine for a random amount of time, and then freeze. As the window grows
// larger relative to work, we deadlock sooner.
#define WINDOW 2000
#define WORK 20000

int main() {
  int pid = getpid();
  int first = (pid % 2 == 0) ? 0 : 1;
  int second = 1 - first;
  unsigned int avoided = 0;

  for (unsigned int round = 1;; round++) {
    // Infinite deadlock backoff loop
    ResourceClaim claims[] = {{first, 1}, {second, 1}};
    sbacquire(claims, 2);

    spin(WORK);
    release_all();

    if (round % 50 == 0) {
      printf("T%d: %u rounds, %u deadlocks avoided\n", pid, round, avoided);
    }
  }
}

// Honey I'm still free, take a chance on me
