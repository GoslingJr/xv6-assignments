#include "kernel/types.h"
#include "user/user.h"

static int
parse_int(const char *text, int *result)
{
  int negative = *text == '-';
  if (negative || *text == '+')
    text++;
  if (*text == '\0')
    return -1;

  long value = 0;
  long limit = negative ? 2147483648L : 2147483647L;
  for (; *text; text++) {
    if (*text < '0' || *text > '9')
      return -1;
    value = value * 10 + (*text - '0');
    if (value > limit)
      return -1;
  }
  *result = negative ? -value : value;
  return 0;
}

int
main(int argc, char *argv[])
{
  int left, right;
  if (argc != 3 || parse_int(argv[1], &left) < 0 ||
      parse_int(argv[2], &right) < 0) {
    fprintf(2, "usage: add INT INT (signed 32-bit operands)\n");
    exit(1);
  }

  long sum = add(left, right);
  uint64 magnitude = sum < 0 ? -sum : sum;
  printf("sum: %s%lu\n", sum < 0 ? "-" : "", magnitude);
  exit(0);
}
