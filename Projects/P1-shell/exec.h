#ifndef _EXEC_H
#define _EXEC_H

/**
 * Run the program named by argv[0] in a child process and wait for it to
 * finish. argv must be NULL-terminated. Prints "[cmd]: command not found"
 * if the program cannot be run.
 */
void run_command(char **argv);

#endif
