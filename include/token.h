#ifndef TOKEN_H
#define TOKEN_H

// Use RzTokenType to avoid conflict with Windows TokenType enum
// Windows defines TokenType in winnt.h as an enum member (_TOKEN_INFORMATION_CLASS::TokenType)
typedef enum RzTokenType {
  // Keywords
  TOKEN_FNC,
  TOKEN_USE,
  TOKEN_USELIB,
  TOKEN_IF,
  TOKEN_ELSE,
  TOKEN_WHILE,
  TOKEN_FOR,
  TOKEN_RETURN,
  TOKEN_VAR,
  TOKEN_TRUE,
  TOKEN_FALSE,
  TOKEN_STRUCT,
  TOKEN_CLASS,
  TOKEN_TRY,
  TOKEN_CATCH,
  TOKEN_FINALLY,
  TOKEN_THROW,
  TOKEN_PRIVATE,
  TOKEN_PUBLIC,
  TOKEN_STATIC,
  TOKEN_EXPORT,
  TOKEN_ASYNC,
  TOKEN_AWAIT,
  TOKEN_SPAWN,
  TOKEN_MUTEX,
  TOKEN_LOCK,

  // Operators
  TOKEN_PLUS,
  TOKEN_MINUS,
  TOKEN_MULTIPLY,
  TOKEN_DIVIDE,
  TOKEN_MODULO,
  TOKEN_ASSIGN,
  TOKEN_EQUAL,
  TOKEN_NOT_EQUAL,
  TOKEN_LESS,
  TOKEN_LESS_EQUAL,
  TOKEN_GREATER,
  TOKEN_GREATER_EQUAL,
  TOKEN_AND,
  TOKEN_OR,
  TOKEN_NOT,

  // Delimiters
  TOKEN_LPAREN,
  TOKEN_RPAREN,
  TOKEN_LBRACE,
  TOKEN_RBRACE,
  TOKEN_LBRACKET,
  TOKEN_RBRACKET,
  TOKEN_COMMA,
  TOKEN_SEMICOLON,
  TOKEN_DOT,
  TOKEN_COLON,

  // Literals
  TOKEN_NUMBER,
  TOKEN_STRING,
  TOKEN_FSTRING,
  TOKEN_IDENTIFIER,

  // Special
  TOKEN_EOF,
  TOKEN_ERROR
} RzTokenType;

typedef struct {
  RzTokenType type;
  char *value;
  int line;
  int column;
} Token;

Token *token_create(RzTokenType type, const char *value, int line, int column);
void token_destroy(Token *token);

#endif
