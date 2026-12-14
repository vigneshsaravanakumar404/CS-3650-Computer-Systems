/* Equivalent of: sort < many_words.txt | tail > sorted_tail.txt */

#include <stdio.h>
#include <stdlib.h>

#include <fcntl.h>
#include <unistd.h>

int main(int argc, char **argv) {
  int pipe_fds[2];

  if (pipe(pipe_fds) == -1) {
    perror("Error - pipe failed");
    exit(1);
  }

  int read_fd = pipe_fds[0];
  int write_fd = pipe_fds[1];

  pid_t child_pid = fork();

  if (child_pid == -1) {
    perror("Error - fork failed");
    exit(1);
  }

  if (child_pid == 0) { // in child: run sort
    close(read_fd);

    // replace stdin with many_words.txt
    close(0);
    if (open("many_words.txt", O_RDONLY) == -1) {
      perror("Error opening many_words.txt");
      exit(1);
    }

    // replace stdout with the write end of the pipe
    close(1);
    dup(write_fd);
    close(write_fd);

    execlp("sort", "sort", NULL);
    perror("Error - execlp sort failed");
    exit(1);
  }

  // in parent: run tail
  close(write_fd); // otherwise tail never sees EOF

  // replace stdin with the read end of the pipe
  close(0);
  dup(read_fd);
  close(read_fd);

  // replace stdout with sorted_tail.txt
  close(1);
  if (open("sorted_tail.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644) == -1) {
    perror("Error opening sorted_tail.txt");
    exit(1);
  }

  execlp("tail", "tail", NULL);
  perror("Error - execlp tail failed");
  exit(1);
}
