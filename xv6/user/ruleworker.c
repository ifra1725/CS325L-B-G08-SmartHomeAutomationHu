#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  int during = getrulecount();
  printf("During worker = %d\n", during);
  // Send the observed count to the parent via wait().
  exit(during);
}
