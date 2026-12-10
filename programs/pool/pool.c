#include "logos.h"

// Pool deadlock: R0 is a pool of 3 units. Three 
int main() {
  int pid = getpid();

  for (;;) {
    if (ERRHANDLING == ERRHANDLENONE) {
      acquire(0, 2);
    } else if (ERRHANDLING == ERRHANDLEEXIT) {
      eacquire(0, 2);
    } else if (ERRHANDLING == ERRHANDLEMBAK) {
      mbacquire(0, 2);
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
