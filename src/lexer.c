#include "../include/lexer.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int is_keyword(const char *str) {
  const char *keywords[] = {
      "fnc",    "use",     "uselib", "if",      "else",   "while",  "for",
      "return", "var",     "true",   "false",   "struct", "class",  "try",
      "catch",  "finally", "throw",  "private", "public", "static", "export",
      "async",  "await",   "spawn",  "mutex",   "lock",   NULL};

  for (int i = 0; keywords[i]; i++) {
    if (strcmp(str, keywords[i]) == 0) {
      return 1;
    }
  }
  return 0;
}

static RzTokenType keyword_to_token(const char *str) {
  if (strcmp(str, "fnc") == 0)
    return TOKEN_FNC;
  if (strcmp(str, "use") == 0)
    return TOKEN_USE;
  if (strcmp(str, "uselib") == 0)
    return TOKEN_USELIB;
  if (strcmp(str, "if") == 0)
    return TOKEN_IF;
  if (strcmp(str, "else") == 0)
    return TOKEN_ELSE;
  if (strcmp(str, "while") == 0)
    return TOKEN_WHILE;
  if (strcmp(str, "for") == 0)
    return TOKEN_FOR;
  if (strcmp(str, "return") == 0)
    return TOKEN_RETURN;
  if (strcmp(str, "var") == 0)
    return TOKEN_VAR;
  if (strcmp(str, "true") == 0)
    return TOKEN_TRUE;
  if (strcmp(str, "false") == 0)
    return TOKEN_FALSE;
  if (strcmp(str, "struct") == 0)
    return TOKEN_STRUCT;
  if (strcmp(str, "class") == 0)
    return TOKEN_CLASS;
  if (strcmp(str, "try") == 0)
    return TOKEN_TRY;
  if (strcmp(str, "catch") == 0)
    return TOKEN_CATCH;
  if (strcmp(str, "finally") == 0)
    return TOKEN_FINALLY;
  if (strcmp(str, "throw") == 0)
    return TOKEN_THROW;
  if (strcmp(str, "private") == 0)
    return TOKEN_PRIVATE;
  if (strcmp(str, "public") == 0)
    return TOKEN_PUBLIC;
  if (strcmp(str, "static") == 0)
    return TOKEN_STATIC;
  if (strcmp(str, "export") == 0)
    return TOKEN_EXPORT;
  if (strcmp(str, "async") == 0)
    return TOKEN_ASYNC;
  if (strcmp(str, "await") == 0)
    return TOKEN_AWAIT;
  if (strcmp(str, "spawn") == 0)
    return TOKEN_SPAWN;
  if (strcmp(str, "mutex") == 0)
    return TOKEN_MUTEX;
  if (strcmp(str, "lock") == 0)
    return TOKEN_LOCK;
  return TOKEN_IDENTIFIER;
}

static char lexer_peek(Lexer *lexer) {
  if (lexer->current >= lexer->length) {
    return '\0';
  }
  return lexer->source[lexer->current];
}

static char lexer_advance(Lexer *lexer) {
  if (lexer->current >= lexer->length) {
    return '\0';
  }
  char c = lexer->source[lexer->current++];
  if (c == '\n') {
    lexer->line++;
    lexer->column = 1;
  } else {
    lexer->column++;
  }
  return c;
}

static void lexer_skip_whitespace(Lexer *lexer) {
  while (lexer->current < lexer->length) {
    char c = lexer_peek(lexer);
    if (c == ' ' || c == '\t' || c == '\r') {
      lexer_advance(lexer);
    } else if (c == '\n') {
      lexer_advance(lexer);
    } else {
      break;
    }
  }
}

static void lexer_skip_comment(Lexer *lexer) {
  if (lexer_peek(lexer) == '/' && lexer->current + 1 < lexer->length &&
      lexer->source[lexer->current + 1] == '/') {
    while (lexer->current < lexer->length && lexer_peek(lexer) != '\n') {
      lexer_advance(lexer);
    }
  }
}

static Token *lexer_read_string(Lexer *lexer) {
  int start_line = lexer->line;
  int start_column = lexer->column;
  lexer_advance(lexer); // skip opening quote

  char *buffer = (char *)malloc(256);
  int buffer_size = 256;
  int length = 0;

  while (lexer->current < lexer->length && lexer_peek(lexer) != '"') {
    if (lexer_peek(lexer) == '\\') {
      lexer_advance(lexer);
      char c = lexer_peek(lexer);
      switch (c) {
      case 'n':
        buffer[length++] = '\n';
        break;
      case 't':
        buffer[length++] = '\t';
        break;
      case '\\':
        buffer[length++] = '\\';
        break;
      case '"':
        buffer[length++] = '"';
        break;
      default:
        buffer[length++] = c;
        break;
      }
      lexer_advance(lexer);
    } else {
      if (length >= buffer_size - 1) {
        buffer_size *= 2;
        buffer = (char *)realloc(buffer, buffer_size);
      }
      buffer[length++] = lexer_advance(lexer);
    }
  }

  if (lexer->current >= lexer->length) {
    free(buffer);
    return token_create(TOKEN_ERROR, "Unterminated string", start_line,
                        start_column);
  }

  lexer_advance(lexer); // skip closing quote
  buffer[length] = '\0';

  Token *token = token_create(TOKEN_STRING, buffer, start_line, start_column);
  free(buffer);
  return token;
}

// Read f-string (f"text {var} more text")
static Token *lexer_read_fstring(Lexer *lexer) {
  int start_line = lexer->line;
  int start_column = lexer->column;
  lexer_advance(lexer); // skip 'f'
  lexer_advance(lexer); // skip opening quote

  char *buffer = (char *)malloc(256);
  int buffer_size = 256;
  int length = 0;

  while (lexer->current < lexer->length && lexer_peek(lexer) != '"') {
    if (lexer_peek(lexer) == '\\') {
      lexer_advance(lexer);
      char c = lexer_peek(lexer);
      switch (c) {
      case 'n':
        buffer[length++] = '\n';
        break;
      case 't':
        buffer[length++] = '\t';
        break;
      case '\\':
        buffer[length++] = '\\';
        break;
      case '"':
        buffer[length++] = '"';
        break;
      case '{':
        buffer[length++] = '{';
        break;
      case '}':
        buffer[length++] = '}';
        break;
      default:
        buffer[length++] = c;
        break;
      }
      lexer_advance(lexer);
    } else {
      if (length >= buffer_size - 1) {
        buffer_size *= 2;
        buffer = (char *)realloc(buffer, buffer_size);
      }
      buffer[length++] = lexer_advance(lexer);
    }
  }

  if (lexer->current >= lexer->length) {
    free(buffer);
    return token_create(TOKEN_ERROR, "Unterminated f-string", start_line,
                        start_column);
  }

  lexer_advance(lexer); // skip closing quote
  buffer[length] = '\0';

  Token *token = token_create(TOKEN_FSTRING, buffer, start_line, start_column);
  free(buffer);
  return token;
}

static Token *lexer_read_number(Lexer *lexer) {
  int start_line = lexer->line;
  int start_column = lexer->column;

  char *buffer = (char *)malloc(64);
  int length = 0;

  while (lexer->current < lexer->length &&
         (isdigit(lexer_peek(lexer)) || lexer_peek(lexer) == '.')) {
    buffer[length++] = lexer_advance(lexer);
  }
  buffer[length] = '\0';

  Token *token = token_create(TOKEN_NUMBER, buffer, start_line, start_column);
  free(buffer);
  return token;
}

static Token *lexer_read_identifier(Lexer *lexer) {
  int start_line = lexer->line;
  int start_column = lexer->column;

  char *buffer = (char *)malloc(64);
  int length = 0;

  while (lexer->current < lexer->length &&
         (isalnum(lexer_peek(lexer)) || lexer_peek(lexer) == '_')) {
    buffer[length++] = lexer_advance(lexer);
  }
  buffer[length] = '\0';

  RzTokenType type =
      is_keyword(buffer) ? keyword_to_token(buffer) : TOKEN_IDENTIFIER;
  Token *token = token_create(type, buffer, start_line, start_column);
  free(buffer);
  return token;
}

Lexer *lexer_create(const char *source) {
  Lexer *lexer = (Lexer *)malloc(sizeof(Lexer));
  lexer->source = source;
  lexer->current = 0;
  lexer->line = 1;
  lexer->column = 1;
  lexer->length = strlen(source);
  return lexer;
}

void lexer_destroy(Lexer *lexer) {
  if (lexer) {
    free(lexer);
  }
}

Token *lexer_next_token(Lexer *lexer) {
  lexer_skip_whitespace(lexer);
  lexer_skip_comment(lexer);
  lexer_skip_whitespace(lexer);

  if (lexer->current >= lexer->length) {
    return token_create(TOKEN_EOF, NULL, lexer->line, lexer->column);
  }

  int start_line = lexer->line;
  int start_column = lexer->column;
  char c = lexer_advance(lexer);

  switch (c) {
  case '+':
    return token_create(TOKEN_PLUS, "+", start_line, start_column);
  case '-':
    return token_create(TOKEN_MINUS, "-", start_line, start_column);
  case '*':
    return token_create(TOKEN_MULTIPLY, "*", start_line, start_column);
  case '/':
    // Check if this is not the start of a comment
    if (lexer_peek(lexer) == '/') {
      // This is a comment, skip until end of line
      while (lexer->current < lexer->length && lexer_peek(lexer) != '\n') {
        lexer_advance(lexer);
      }
      // Return to beginning of function to get next token
      return lexer_next_token(lexer);
    }
    return token_create(TOKEN_DIVIDE, "/", start_line, start_column);
  case '%':
    return token_create(TOKEN_MODULO, "%", start_line, start_column);
  case '(':
    return token_create(TOKEN_LPAREN, "(", start_line, start_column);
  case ')':
    return token_create(TOKEN_RPAREN, ")", start_line, start_column);
  case '{':
    return token_create(TOKEN_LBRACE, "{", start_line, start_column);
  case '}':
    return token_create(TOKEN_RBRACE, "}", start_line, start_column);
  case '[':
    return token_create(TOKEN_LBRACKET, "[", start_line, start_column);
  case ']':
    return token_create(TOKEN_RBRACKET, "]", start_line, start_column);
  case ',':
    return token_create(TOKEN_COMMA, ",", start_line, start_column);
  case ';':
    return token_create(TOKEN_SEMICOLON, ";", start_line, start_column);
  case '.':
    return token_create(TOKEN_DOT, ".", start_line, start_column);
  case ':':
    return token_create(TOKEN_COLON, ":", start_line, start_column);
  case '=':
    if (lexer_peek(lexer) == '=') {
      lexer_advance(lexer);
      return token_create(TOKEN_EQUAL, "==", start_line, start_column);
    }
    return token_create(TOKEN_ASSIGN, "=", start_line, start_column);
  case '!':
    if (lexer_peek(lexer) == '=') {
      lexer_advance(lexer);
      return token_create(TOKEN_NOT_EQUAL, "!=", start_line, start_column);
    }
    return token_create(TOKEN_NOT, "!", start_line, start_column);
  case '<':
    if (lexer_peek(lexer) == '=') {
      lexer_advance(lexer);
      return token_create(TOKEN_LESS_EQUAL, "<=", start_line, start_column);
    }
    return token_create(TOKEN_LESS, "<", start_line, start_column);
  case '>':
    if (lexer_peek(lexer) == '=') {
      lexer_advance(lexer);
      return token_create(TOKEN_GREATER_EQUAL, ">=", start_line, start_column);
    }
    return token_create(TOKEN_GREATER, ">", start_line, start_column);
  case '&':
    if (lexer_peek(lexer) == '&') {
      lexer_advance(lexer);
      return token_create(TOKEN_AND, "&&", start_line, start_column);
    }
    return token_create(TOKEN_ERROR, "Unexpected character", start_line,
                        start_column);
  case '|':
    if (lexer_peek(lexer) == '|') {
      lexer_advance(lexer);
      return token_create(TOKEN_OR, "||", start_line, start_column);
    }
    return token_create(TOKEN_ERROR, "Unexpected character", start_line,
                        start_column);
  case 'f':
  case 'F': {
    // Check if this is not an f-string (f"...")
    if (lexer_peek(lexer) == '"') {
      lexer->current--; // go back to 'f'
      lexer->column--;
      return lexer_read_fstring(lexer);
    }
    // Else this is a regular identifier
    lexer->current--;
    lexer->column--;
    return lexer_read_identifier(lexer);
  }
  case '"': {
    lexer->current--; // go back to quote
    lexer->column--;
    return lexer_read_string(lexer);
  }
  default:
    if (isdigit(c)) {
      lexer->current--;
      lexer->column--;
      return lexer_read_number(lexer);
    } else if (isalpha(c) || c == '_') {
      lexer->current--;
      lexer->column--;
      return lexer_read_identifier(lexer);
    }
    return token_create(TOKEN_ERROR, "Unexpected character", start_line,
                        start_column);
  }
}
