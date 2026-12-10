#include "logos.h"

// Dining philosophers! Imagine five philosophers who all eat at a table with forks
// on their left and right. The forks are resources R0 through R4. The ith philosopher
// takes fork i (his left-hand fork), waits, then takes fork i+1 (his right-hand fork).
// Everyone gras their left fork at the start, so we deadlock in a 5-task cycle on 
// the first round.
#define PHILOSOPHERS 5

int main() {
  int pid = getpid();
  int left = pid;
  int right = (pid + 1) % PHILOSOPHERS;

  for (;;) {
    if (ERRHANDLING == ERRHANDLENONE) {
      acquire(left, 1);
      sleep(10);
      acquire(right, 1);
    } else if (ERRHANDLING == ERRHANDLEEXIT) {
      eacquire(left, 1);
      sleep(10);
      eacquire(right, 1);
    } else if (ERRHANDLING == ERRHANDLEMBAK) {
      mbacquire(left, 1);
      sleep(10);
      mbacquire(right, 1);
    } else if (ERRHANDLING == ERRHANDLESBAK) {
      ResourceClaim claims[] = {{left, 1}, {right, 1}};
      sbacquire(claims, 2);
    }

    printf("T%d completed a round!\n", pid);
    sleep(30);
    release_all();
    sleep(30 + pid * 7);
  }

  return 0;
}
