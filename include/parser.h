#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "lexer.h"

typedef struct {
  Lexer *lexer;
  Token *current;
  Token *previous;
  char *script_dir; // Directory of executed script
  char *interpreter_dir; // Interpreter directory
} Parser;

Parser *parser_create(Lexer *lexer);
Parser *parser_create_with_paths(Lexer *lexer, const char *script_dir,
                                 const char *interpreter_dir);
void parser_destroy(Parser *parser);
ASTNode *parser_parse(Parser *parser);

#endif
