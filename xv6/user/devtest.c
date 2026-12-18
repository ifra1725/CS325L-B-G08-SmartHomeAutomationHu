#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  (void)argc;
  (void)argv;

  const char *tasks[3] = {
    "Living Room Light -> ON",
    "Smart Fan -> ON",
    "Air Conditioner -> ON"
  };

  int before = getdevcount();
  printf("devtest: initial kernel device-task count = %d\n", before);

  for (int i = 0; i < 3; i++) {
    int pid = fork();
    if (pid < 0) {
      printf("devtest: fork failed at task %d\n", i);
      exit(1);
    }
    if (pid == 0) {
      printf("devtest: child PID %d executing device task [%s]\n", getpid(), tasks[i]);
      exit(0);
    }
  }

  for (int i = 0; i < 3; i++) {
    wait(0);
  }

  int after = getdevcount();
  printf("devtest: updated kernel device-task count = %d (delta = +%d)\n",
         after, after - before);

  if (after >= before + 3) {
    printf("devtest: PASS\n");
  } else {
    printf("devtest: FAIL\n");
  }

  exit(0);
}
