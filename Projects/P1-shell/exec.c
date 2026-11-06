#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "exec.h"

// Open path with the given flags and use it as file descriptor target.
void redirect(char *path, int flags, int target) {
  int fd = open(path, flags, 0644);
  if (fd < 0) {
    printf("%s: cannot open file\n", path);
    exit(1);
  }
  dup2(fd, target);
  close(fd);
}

// Apply any "< file" and "> file" in argv to this process, and cut them
// out of argv.
void set_up_redirection(char **argv) {
  for (int i = 0; argv[i] != NULL; i++) {
    if (strcmp(argv[i], "<") == 0) {
      redirect(argv[i + 1], O_RDONLY, STDIN_FILENO);
      // the command's own arguments end here
      argv[i] = NULL;
    } else if (strcmp(argv[i], ">") == 0) {
      // create the file, or empty it if it already exists
      redirect(argv[i + 1], O_WRONLY | O_CREAT | O_TRUNC, STDOUT_FILENO);
      argv[i] = NULL;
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
