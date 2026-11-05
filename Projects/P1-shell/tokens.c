/**
 * A tokenizer for a simple command line shell language.
 *
 * Tokens:
 * ( ) < > ; |         special single-character tokens
 * "some text"         quoted strings (special characters lose their meaning)
 * ls, foo_bar         words: sequences of non-special characters
 *
 * Whitespace (space, tab, newline) separates tokens but is not a token itself.
 */
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "tokens.h"

/** Is the given character whitespace? */
static int is_whitespace(char ch) {
  return ch == ' ' || ch == '\t' || ch == '\n';
}

/** Is the given character a single-character special token? */
static int is_special(char ch) {
  return ch != '\0' && strchr("()<>;|", ch) != NULL;
}

/** Does the given character end a word? */
static int ends_word(char ch) {
  return ch == '\0' || ch == '"' || is_whitespace(ch) || is_special(ch);
}

/**
 * Read a word from the input into the output buffer.
 * Returns the number of input characters consumed.
 */
static int read_word(const char *input, char *output) {
  int i = 0;
  while (!ends_word(input[i])) {
    output[i] = input[i];
    ++i;
  }
  output[i] = '\0';

  return i;
}

/**
 * Read a quoted string from the input into the output buffer, without the
 * surrounding quotes. The input must start at the opening quote. An
 * unterminated string runs to the end of the line.
 * Returns the number of input characters consumed, including the quotes.
 */
static int read_string(const char *input, char *output) {
  assert(input[0] == '"');

  int i = 1; // skip the opening quote
  while (input[i] != '\0' && input[i] != '"' && input[i] != '\n') {
    output[i - 1] = input[i];
    ++i;
  }
  output[i - 1] = '\0';

  if (input[i] == '"') {
    ++i; // skip the closing quote
  }

  return i;
}

/**
 * Split the given line into tokens. The caller is responsible for deleting
 * the returned vector.
 */
vect_t *tokenize(const char *input) {
  assert(input != NULL);

  vect_t *tokens = vect_new();
  // no token can be longer than the input itself
  char *buf = malloc(strlen(input) + 1);
  assert(buf != NULL);

  int i = 0;
  while (input[i] != '\0') {
    if (is_whitespace(input[i])) {
      ++i;
    } else if (is_special(input[i])) {
      buf[0] = input[i];
      buf[1] = '\0';
      vect_add(tokens, buf);
      ++i;
    } else if (input[i] == '"') {
      i += read_string(&input[i], buf);
      vect_add(tokens, buf);
    } else {
      i += read_word(&input[i], buf);
      vect_add(tokens, buf);
    }
  }

  free(buf);
  return tokens;
}
