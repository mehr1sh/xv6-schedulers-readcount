#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int main(void) {
  int initial_count, final_count;
  int fd;
  char buf[100];

  printf("=== Testing getreadcount() System Call ===\n");
  initial_count = getreadcount();
  printf("Initial read count: %d\n", initial_count);

  fd = open("testfile.txt", O_CREATE | O_RDWR);
  if (fd < 0) {
    printf("ERROR: Could not create test file\n");
    exit(1);
  }

  write(fd, "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX", 100);
  close(fd);

  fd = open("testfile.txt", 0);
  if (fd < 0) {
    printf("ERROR: Could not open test file\n");
    exit(1);
  }

  int bytes_read = read(fd, buf, 100);
  printf("Read %d bytes from file\n", bytes_read);
  close(fd);

  final_count = getreadcount();
  printf("Final read count: %d\n", final_count);
  printf("Increase in read count: %d\n", final_count - initial_count);

  if (final_count > initial_count)
    printf("SUCCESS: getreadcount() is working correctly!\n");
  else
    printf("ERROR: getreadcount() may not be working properly\n");

  unlink("testfile.txt");
  exit(0);
}
