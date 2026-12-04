#include "kernel/types.h"
#include "user/user.h"

static int
write_all(int fd, const char *data, int count)
{
  while (count > 0) {
    int written = write(fd, data, count);
    if (written <= 0)
      return -1;
    data += written;
    count -= written;
  }
  return 0;
}

static void
run_wc(int read_fd, int write_fd)
{
  if (close(write_fd) < 0) {
    fprintf(2, "pipewc: cannot close the child's write end\n");
    exit(1);
  }
  if (read_fd != 0) {
    if (close(0) < 0 || dup(read_fd) != 0) {
      fprintf(2, "pipewc: cannot redirect standard input\n");
      exit(1);
    }
    if (close(read_fd) < 0) {
      fprintf(2, "pipewc: cannot close the duplicated read end\n");
      exit(1);
    }
  }

  char *args[] = {"/wc", 0};
  exec(args[0], args);
  fprintf(2, "pipewc: cannot run /wc\n");
  exit(1);
}

static int
send_args(int fd, int argc, char *argv[])
{
  for (int i = 1; i < argc; i++) {
    if (write_all(fd, argv[i], strlen(argv[i])) < 0 ||
        write_all(fd, "\n", 1) < 0)
      return -1;
  }
  return 0;
}

int
main(int argc, char *argv[])
{
  int pipefd[2];
  if (pipe(pipefd) < 0) {
    fprintf(2, "pipewc: pipe failed\n");
    exit(1);
  }

  int child = fork();
  if (child < 0) {
    fprintf(2, "pipewc: fork failed\n");
    exit(1);
  }
  if (child == 0)
    run_wc(pipefd[0], pipefd[1]);

  int failed = 0;
  if (close(pipefd[0]) < 0) {
    fprintf(2, "pipewc: cannot close the parent's read end\n");
    failed = 1;
  } else if (send_args(pipefd[1], argc, argv) < 0) {
    fprintf(2, "pipewc: write to pipe failed\n");
    failed = 1;
  }
  if (close(pipefd[1]) < 0) {
    fprintf(2, "pipewc: cannot close the parent's write end\n");
    failed = 1;
  }

  int status;
  if (wait(&status) != child) {
    fprintf(2, "pipewc: wait failed\n");
    exit(1);
  }
  exit(failed ? 1 : status);
}
