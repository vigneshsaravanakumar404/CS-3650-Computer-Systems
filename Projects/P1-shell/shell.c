#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "exec.h"
#include "tokens.h"
#include "vect.h"

// The longest command line the shell accepts, not counting the newline.
#define MAX_LINE 255

int process_line(const char *line);

// Built-in cd: change the shell's working directory to argv[1].
void change_directory(char **argv) {
  if (argv[1] == NULL || chdir(argv[1]) != 0) {
    printf("cd: cannot change directory\n");
  }
}

// Built-in help: explain the built-in commands.
void print_help() {
  printf("Built-in commands:\n");
  printf("  exit           exit the shell\n");
  printf("  cd <path>      change the current directory to path\n");
  printf("  source <file>  run each line of file as a command\n");
  printf("  prev           print and run the previous command line again\n");
  printf("  help           show this message\n");
}

// Built-in source: run each line of the named file as a command line.
// Returns 0 if the shell should exit.
int run_source(char **argv) {
  if (argv[1] == NULL) {
    printf("source: expected a file name\n");
    return 1;
  }

  FILE *file = fopen(argv[1], "r");
  if (file == NULL) {
    printf("%s: cannot open file\n", argv[1]);
    return 1;
  }

  char line[MAX_LINE + 2];
  int keep_going = 1;

  while (keep_going && fgets(line, MAX_LINE + 2, file) != NULL) {
    line[strcspn(line, "\n")] = '\0';
    keep_going = process_line(line);
  }

  fclose(file);
  return keep_going;
}

// Run one NULL-terminated command. Built-ins run in the shell itself.
// Returns 0 if the shell should exit.
int run_one(char **argv) {
  if (argv[0] == NULL) {
    return 1;
  }
  if (strcmp(argv[0], "exit") == 0) {
    return 0;
  }
  if (strcmp(argv[0], "cd") == 0) {
    change_directory(argv);
  } else if (strcmp(argv[0], "help") == 0) {
    print_help();
  } else if (strcmp(argv[0], "source") == 0) {
    return run_source(argv);
  } else {
    run_command(argv);
  }
  return 1;
}

// Run the tokens in toks[start .. end) as one pipeline, split on "|".
// Returns 0 if the shell should exit.
int run_segment(char **toks, int start, int end) {
  int len = end - start;
  // a private copy, so cutting the "|" tokens cannot disturb the caller
  char *argv[len + 1];
  char **stages[len / 2 + 1];
  int n_stages = 0;
  int from = 0;

  for (int i = 0; i < len; i++) {
    argv[i] = toks[start + i];
  }
  argv[len] = NULL;

  for (int i = 0; i <= len; i++) {
    if (i == len || strcmp(argv[i], "|") == 0) {
      if (i == from) {
        printf("syntax error near '|'\n");
        return 1;
      }
      stages[n_stages] = &argv[from];
      n_stages++;
      if (i < len) {
        argv[i] = NULL;
      }
      from = i + 1;
    }
  }

  // built-ins must run in the shell itself, so cd can work
  if (n_stages == 1) {
    return run_one(stages[0]);
  }
  run_pipeline(stages, n_stages);
  return 1;
}

// Run the commands on one line of input, split on ";", in order.
// Returns 0 if the shell should exit.
int process_line(const char *line) {
  vect_t *tokens = tokenize(line);
  int n = vect_size(tokens);
  char *toks[n + 1];
  int keep_going = 1;
  int start = 0;

  for (int i = 0; i < n; i++) {
    toks[i] = (char *) vect_get(tokens, i);
  }
  toks[n] = NULL;

  for (int i = 0; i <= n && keep_going; i++) {
    if (i == n || strcmp(toks[i], ";") == 0) {
      if (i > start) {
        keep_going = run_segment(toks, start, i);
      }
      start = i + 1;
    }
  }

  vect_delete(tokens);
  return keep_going;
}

// Is this line just the prev command?
int is_prev(const char *line) {
  vect_t *tokens = tokenize(line);
  int result = vect_size(tokens) == 1 && strcmp(vect_get(tokens, 0), "prev") == 0;
  vect_delete(tokens);
  return result;
}

// Read and run commands until the user types exit or input ends.
int main(int argc, char **argv) {
  // room for the newline and the terminating '\0'
  char line[MAX_LINE + 2];
  // the last command line, which prev runs again
  char prev_line[MAX_LINE + 2];
  prev_line[0] = '\0';
  int keep_going = 1;

  printf("Welcome to mini-shell.\n");
  while (keep_going) {
    printf("shell $ ");
    if (fgets(line, MAX_LINE + 2, stdin) == NULL) {
      break;
    }
    line[strcspn(line, "\n")] = '\0';

    if (is_prev(line)) {
      // prev does not become the new previous line
      printf("%s\n", prev_line);
      keep_going = process_line(prev_line);
    } else {
      keep_going = process_line(line);
      strcpy(prev_line, line);
    }
  }
  printf("Bye bye.\n");
  return 0;
}
