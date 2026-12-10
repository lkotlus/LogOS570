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

  for (;;) {
    if (ERRHANDLING == ERRHANDLENONE) {
      acquire(first, 1);
      sleep(10);
      acquire(second, 1);
    } else if (ERRHANDLING == ERRHANDLEEXIT) {
      eacquire(first, 1);
      sleep(10);
      eacquire(second, 1);
    } else if (ERRHANDLING == ERRHANDLEMBAK) {
      mbacquire(first, 1);
      sleep(10);
      mbacquire(second, 1);
    } else if (ERRHANDLING == ERRHANDLESBAK) {
      ResourceClaim claims[] = {{first, 1}, {second, 1}};
      sbacquire(claims, 2);
    }

    printf("T%d completed a round!\n", pid);
    spin(WORK);
    release_all();
  }
}

// Honey I'm still free, take a chance on me
