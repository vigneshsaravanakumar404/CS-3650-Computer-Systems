#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "exec.h"

// Apply any "> file" in argv to this process, and cut it out of argv.
void set_up_redirection(char **argv) {
  for (int i = 0; argv[i] != NULL; i++) {
    if (strcmp(argv[i], ">") == 0) {
      // create the file, or empty it if it already exists
      int fd = open(argv[i + 1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
      dup2(fd, STDOUT_FILENO);
      close(fd);
      // the command's own arguments end here
      argv[i] = NULL;
      return;
    }
  }
}

void exec_command(char **argv) {
  set_up_redirection(argv);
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
