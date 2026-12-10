#include "logos.h"

// Even PIDs lock R0 then R1, odd PIDs lock R1 then R0. Sleep lets each task
// take the first lock before either ask for the second, so we deadlock on the
// first round every time.
int main() {
  int pid = getpid();
  int first = (pid % 2 == 0) ? 0 : 1;
  int second = 1 - first;

  for (;;) {
    // Infinite deadlock backoff loop (can't change because ABBA is timing dependent)
    for (;;) {
      if (lock(first) == 0) {
        sleep(20);
        if (lock(second) == 0) {
          break;
        }
      }
      release_all(); sleep(10 + pid * 5);
    }

    printf("T%d completed a round!\n", pid);

    release_all();
  }
}

// If you change your mind, I'll be first in line
