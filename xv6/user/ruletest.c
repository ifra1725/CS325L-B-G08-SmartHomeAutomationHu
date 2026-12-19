#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  int before = getrulecount();
  printf("Before worker = %d\n", before);
  int pid = fork();
  if (pid < 0) {
    printf("FAIL - fork\n");
    exit(1);
  }
  if (pid == 0) {
    char *args[] = { "ruleworker", 0 };
    exec(args[0], args);
    printf("FAIL - exec ruleworker\n");
    exit(-1);
  }

  int during = -1;
  if (wait(&during) != pid) {
    printf("FAIL - wait\n");
    exit(1);
  }
  int after = getrulecount();
  printf("After worker = %d\n", after);
  if (before < 0 || during != before + 1 || after != before) {
    printf("FAIL - unexpected count\n");
    exit(1);
  }
  printf("PASS - getrulecount\n");
  exit(0);
}
