#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "exec.h"

// Leave a child process without flushing or closing the stdio streams the
// shell still owns: closing them would rewind a file source is reading.
void child_exit(int status) {
  fflush(stdout);
  _exit(status);
}

// Open path with the given flags and use it as file descriptor target.
void redirect(char *path, int flags, int target) {
  int fd = open(path, flags, 0644);
  if (fd < 0) {
    printf("%s: cannot open file\n", path);
    child_exit(1);
  }
  dup2(fd, target);
  close(fd);
}

// Apply any "< file" and "> file" in argv to this process, and cut them
// out of argv.
void set_up_redirection(char **argv) {
  for (int i = 0; argv[i] != NULL; i++) {
    if (strcmp(argv[i], "<") == 0 || strcmp(argv[i], ">") == 0) {
      if (argv[i + 1] == NULL) {
        printf("%s: missing file name\n", argv[i]);
        child_exit(1);
      }
      if (strcmp(argv[i], "<") == 0) {
        redirect(argv[i + 1], O_RDONLY, STDIN_FILENO);
      } else {
        // create the file, or empty it if it already exists
        redirect(argv[i + 1], O_WRONLY | O_CREAT | O_TRUNC, STDOUT_FILENO);
      }
      // the command's own arguments end here
      argv[i] = NULL;
    }
  }
}

void exec_command(char **argv) {
  set_up_redirection(argv);
  if (argv[0] == NULL) {
    child_exit(1);
  }
  execvp(argv[0], argv);
  // execvp only returns if it failed
  printf("%s: command not found\n", argv[0]);
  child_exit(1);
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

// Run stages[0] | ... | stages[n - 1] and wait for all of them.
void run_pipeline(char **stages[], int n) {
  pid_t pids[n];
  int in_fd = STDIN_FILENO;

  fflush(stdout);

  for (int i = 0; i < n; i++) {
    int fds[2];
    int piped = i < n - 1;
    if (piped) {
      pipe(fds);
    }

    pids[i] = fork();
    if (pids[i] == 0) {
      if (in_fd != STDIN_FILENO) {
        dup2(in_fd, STDIN_FILENO);
        close(in_fd);
      }
      if (piped) {
        close(fds[0]);
        dup2(fds[1], STDOUT_FILENO);
        close(fds[1]);
      }
      exec_command(stages[i]);
    }

    if (in_fd != STDIN_FILENO) {
      close(in_fd);
    }
    if (piped) {
      // the reader only sees EOF once every write end is closed
      close(fds[1]);
      in_fd = fds[0];
    }
  }

  for (int i = 0; i < n; i++) {
    waitpid(pids[i], NULL, 0);
  }
}
