#include <stdio.h>
#include <string.h>

#include "exec.h"
#include "tokens.h"
#include "vect.h"

// The longest command line the shell accepts, not counting the newline.
const int MAX_LINE = 255;

// Run one NULL-terminated command. Returns 0 if the shell should exit.
int run_one(char **argv) {
  if (argv[0] == NULL) {
    return 1;
  }
  if (strcmp(argv[0], "exit") == 0) {
    return 0;
  }
  run_command(argv);
  return 1;
}

// Run the commands on one line of input, split on ";", in order.
// Returns 0 if the shell should exit.
int process_line(const char *line) {
  vect_t *tokens = tokenize(line);
  int n = vect_size(tokens);
  // execvp wants a NULL-terminated array of strings
  char *argv[n + 1];
  int argc = 0;
  int keep_going = 1;

  for (int i = 0; i <= n && keep_going; i++) {
    if (i == n || strcmp(vect_get(tokens, i), ";") == 0) {
      argv[argc] = NULL;
      keep_going = run_one(argv);
      argc = 0;
    } else {
      argv[argc] = (char *) vect_get(tokens, i);
      argc++;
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
