#include "../include/token.h"
#include <stdlib.h>
#include <string.h>

Token *token_create(RzTokenType type, const char *value, int line, int column) {
  Token *token = (Token *)malloc(sizeof(Token));
  token->type = type;
  token->line = line;
  token->column = column;

  if (value) {
    token->value = (char *)malloc(strlen(value) + 1);
    strcpy(token->value, value);
  } else {
    token->value = NULL;
  }

  return token;
}

void token_destroy(Token *token) {
  if (token) {
    if (token->value) {
      free(token->value);
    }
    free(token);
  }
}
