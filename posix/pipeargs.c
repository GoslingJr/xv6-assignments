#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int
write_all(int fd, const char *data, size_t count)
{
  while (count > 0) {
    ssize_t written = write(fd, data, count);
    if (written < 0 && errno == EINTR)
      continue;
    if (written < 0)
      return -1;
    if (written == 0) {
      errno = EIO;
      return -1;
    }
    data += written;
    count -= (size_t)written;
  }
  return 0;
}

static int
send_args(int fd, int argc, char *argv[])
{
  for (int i = 1; i < argc; i++) {
    if (write_all(fd, argv[i], strlen(argv[i])) < 0 ||
        write_all(fd, "\n", 1) < 0) {
      perror("write to pipe");
      return EXIT_FAILURE;
    }
  }
  return EXIT_SUCCESS;
}

static int
copy_to_stdout(int fd)
{
  char buffer[4096];
  for (;;) {
    ssize_t count = read(fd, buffer, sizeof(buffer));
    if (count < 0 && errno == EINTR)
      continue;
    if (count < 0) {
      perror("read from pipe");
      return EXIT_FAILURE;
    }
    if (count == 0)
      return EXIT_SUCCESS;
    if (write_all(STDOUT_FILENO, buffer, (size_t)count) < 0) {
      perror("write to stdout");
      return EXIT_FAILURE;
    }
  }
}

int
main(int argc, char *argv[])
{
  // Report a closed reader as a write error in either process.
  struct sigaction action = {0};
  action.sa_handler = SIG_IGN;
  if (sigemptyset(&action.sa_mask) < 0 || sigaction(SIGPIPE, &action, NULL) < 0) {
    perror("set SIGPIPE disposition");
    return EXIT_FAILURE;
  }

  int pipefd[2];
  if (pipe(pipefd) < 0) {
    perror("pipe");
    return EXIT_FAILURE;
  }

  pid_t child = fork();
  if (child < 0) {
    perror("fork");
    return EXIT_FAILURE;
  }
  if (child == 0) {
    if (close(pipefd[1]) < 0) {
      perror("close child's write end");
      _exit(EXIT_FAILURE);
    }
    int result = copy_to_stdout(pipefd[0]);
    if (close(pipefd[0]) < 0) {
      perror("close child's read end");
      result = EXIT_FAILURE;
    }
    _exit(result);
  }

  int result = EXIT_FAILURE;
  if (close(pipefd[0]) < 0)
    perror("close parent's read end");
  else
    result = send_args(pipefd[1], argc, argv);
  if (close(pipefd[1]) < 0) {
    perror("close parent's write end");
    return EXIT_FAILURE;
  }

  int status;
  pid_t waited;
  do {
    waited = waitpid(child, &status, 0);
  } while (waited < 0 && errno == EINTR);
  if (waited < 0) {
    perror("waitpid");
    return EXIT_FAILURE;
  }
  if (!WIFEXITED(status) || WEXITSTATUS(status) != EXIT_SUCCESS)
    return EXIT_FAILURE;
  return result;
}
