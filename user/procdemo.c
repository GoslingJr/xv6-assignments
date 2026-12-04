#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int kill_child = argc == 2 && strcmp(argv[1], "kill") == 0;
  if (argc != 1 && !kill_child) {
    fprintf(2, "Usage: procdemo [kill]\n");
    exit(1);
  }

  int pid = fork();
  if (pid < 0) {
    fprintf(2, "fork failed\n");
    exit(1);
  }

  if (pid == 0) {
    pause(100);
    exit(1);
  }

  printf("Parent PID: %d, child PID: %d\n", getpid(), pid);

  int result = 0;
  if (kill_child && kill(pid) < 0) {
    fprintf(2, "kill failed for child %d\n", pid);
    result = 1;
  }

  int status;
  int finished_pid = wait(&status);
  if (finished_pid < 0) {
    fprintf(2, "wait failed\n");
    exit(1);
  }

  printf("Child %d exited with status %d\n", finished_pid, status);
  exit(result);
}
