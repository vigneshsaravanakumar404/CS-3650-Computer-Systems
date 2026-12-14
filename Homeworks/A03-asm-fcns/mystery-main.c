/* Complete the C version of the driver program for mystery. This C code does
 * not need to compile. */

#include <stdio.h>
#include <stdlib.h>

extern long crunch(long, long);

int main(int argc, char *argv[]) {
  // Check for exactly two arguments
  if (argc != 3) {
    puts("Two arguments required.");
    return 1;
  }

  // Convert arguments from strings to long integers
  long a = atol(argv[1]);
  long b = atol(argv[2]);

  // Call crunch with both arguments
  long res = crunch(a, b);

  // Print result string based on crunch return value
  if (res < 0) {
    puts("hat");
  } else if (res == 0) {
    puts("tea");
  } else {
    puts("beer");
  }

  // Return success
  return 0;
}
