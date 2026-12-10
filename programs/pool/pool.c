#include "logos.h"

// Pool deadlock: R0 is a pool of 3 units. Three 
int main() {
  int pid = getpid();

  for (;;) {
    if (ERRHANDLING == ERRHANDLENONE) {
      acquire(0, 1);
      sleep(10);
      acquire(0, 1);
    } else if (ERRHANDLING == ERRHANDLEEXIT) {
      eacquire(0, 1);
      sleep(10);
      eacquire(0, 1);
    } else if (ERRHANDLING == ERRHANDLEMBAK) {
      mbacquire(0, 1);
      sleep(10);
      mbacquire(0, 1);
    } else if (ERRHANDLING == ERRHANDLESBAK) {
      ResourceClaim claims[] = {{0, 1}, {0, 1}};
      sbacquire(claims, 2);
    }

    printf("T%d completed a round!\n", pid);

    sleep(20);
    release_all();
  }

  return 0;
}
