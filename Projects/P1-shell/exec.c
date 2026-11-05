#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#include "exec.h"

void exec_command(char **argv) {
  execvp(argv[0], argv);
  // execvp only returns if it failed
  printf("%s: command not found\n", argv[0]);
  exit(1);
}

void run_command(char **argv) {
  // flush first so the child doesn't print our buffered output again
  fflush(stdout);
  pid_t pid = fork();
  if (pid == 0) {
    exec_command(argv);
  }
  waitpid(pid, NULL, 0);
}
