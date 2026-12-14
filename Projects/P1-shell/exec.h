#ifndef _EXEC_H
#define _EXEC_H

/**
 * Replace the current process with the program named by argv[0]. Call this
 * in a child process. argv must be NULL-terminated. Never returns: if the
 * program cannot be run, prints "[cmd]: command not found" and exits.
 */
void exec_command(char **argv);

/**
 * Run the program named by argv[0] in a child process and wait for it to
 * finish. argv must be NULL-terminated.
 */
void run_command(char **argv);

/**
 * Run stages[0] | stages[1] | ... | stages[n - 1]. Each stage is its own
 * NULL-terminated argv. Waits for every stage to finish.
 */
void run_pipeline(char **stages[], int n);

#endif
