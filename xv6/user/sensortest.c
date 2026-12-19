#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  (void)argc;
  (void)argv;

  int before = getsensorticks();
  printf("sensortest: initial sensor ticks = %d\n", before);

  pause(10);

  int after = getsensorticks();
  printf("sensortest: updated sensor ticks = %d (delta = +%d)\n",
         after, after - before);

  if (after > before) {
    printf("sensortest: PASS\n");
  } else {
    printf("sensortest: FAIL\n");
  }

  exit(0);
}
