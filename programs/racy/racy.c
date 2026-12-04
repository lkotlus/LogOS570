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
    for (;;) {
      if (lock(first) == 0) {
        spin(WINDOW);
        if (lock(second) == 0) {
          break;
        }
      }
      avoided++;
      backoff(1 + pid);
    }

    spin(WORK);
    unlock(second);
    unlock(first);

    if (round % 50 == 0) {
      printf("T%d: %u rounds, %u deadlocks avoided\n", pid, round, avoided);
    }
  }
}

// Honey I'm still free, take a chance on me
