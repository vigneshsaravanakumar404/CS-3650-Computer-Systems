#include <stdio.h>
#include <string.h>

#include "exec.h"
#include "tokens.h"
#include "vect.h"

// The longest command line the shell accepts, not counting the newline.
const int MAX_LINE = 255;

// Run the command on one line of input. Returns 0 if the shell should exit.
int process_line(const char *line) {
  vect_t *tokens = tokenize(line);
  int n = vect_size(tokens);
  int keep_going = 1;

  if (n > 0) {
    // execvp wants a NULL-terminated array of strings
    char *argv[n + 1];
    for (int i = 0; i < n; i++) {
      argv[i] = (char *) vect_get(tokens, i);
    }
    argv[n] = NULL;

    if (strcmp(argv[0], "exit") == 0) {
      keep_going = 0;
    } else {
      run_command(argv);
    }
  }

  vect_delete(tokens);
  return keep_going;
}

// Read and run commands until the user types exit or input ends.
int main(int argc, char **argv) {
  // room for the newline and the terminating '\0'
  char line[MAX_LINE + 2];

  printf("Welcome to mini-shell.\n");
  while (1) {
    printf("shell $ ");
    if (fgets(line, MAX_LINE + 2, stdin) == NULL) {
      break;
    }
    if (!process_line(line)) {
      break;
    }
  }
  printf("Bye bye.\n");
  return 0;
}
