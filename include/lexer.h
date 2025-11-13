#ifndef LEXER_H
#define LEXER_H

#include "token.h"

typedef struct {
  const char *source;
  int current;
  int line;
  int column;
  int length;
} Lexer;

Lexer *lexer_create(const char *source);
void lexer_destroy(Lexer *lexer);
Token *lexer_next_token(Lexer *lexer);

#endif
