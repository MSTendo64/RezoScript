#include "../include/parser.h"
#include "../include/colors.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if PLATFORM_WINDOWS
#include <direct.h>
#include <io.h>
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#endif

static void parser_advance(Parser *parser) {
  parser->previous = parser->current;
  parser->current = lexer_next_token(parser->lexer);
}

static int parser_check(Parser *parser, RzTokenType type) {
  return parser->current && parser->current->type == type;
}

static int parser_match(Parser *parser, RzTokenType type) {
  if (parser_check(parser, type)) {
    parser_advance(parser);
    return 1;
  }
  return 0;
}

static ASTNode *parser_expression(Parser *parser);
static ASTNode *parser_statement(Parser *parser);
static ASTNode *parser_await(Parser *parser);
static AccessModifier parser_modifiers(Parser *parser);

static ASTNode *parser_primary(Parser *parser) {
  if (parser_match(parser, TOKEN_NUMBER)) {
    ASTNode *node = ast_node_create(AST_NUMBER, parser->previous);
    const char *token_value = parser->previous ? parser->previous->value : NULL;
    if (token_value) {
      // Manual parsing (strtod/atof seem to have issues in this environment)
      double result = 0.0;
      int i = 0;
      int sign = 1;
      if (token_value[i] == '-') {
        sign = -1;
        i++;
      } else if (token_value[i] == '+') {
        i++;
      }
      while (token_value[i] >= '0' && token_value[i] <= '9') {
        result = result * 10.0 + (token_value[i] - '0');
        i++;
      }
      if (token_value[i] == '.') {
        i++;
        double fraction = 0.1;
        while (token_value[i] >= '0' && token_value[i] <= '9') {
          result += (token_value[i] - '0') * fraction;
          fraction *= 0.1;
          i++;
        }
      }
      result *= sign;
      node->literal.number_value = result;
    } else {
      node->literal.number_value = 0.0;
    }
    return node;
  }

  if (parser_match(parser, TOKEN_FSTRING)) {
    ASTNode *node = ast_node_create(AST_FSTRING, parser->previous);
    node->literal.string_value =
        (char *)malloc(strlen(parser->previous->value) + 1);
    strcpy(node->literal.string_value, parser->previous->value);
    return node;
  }
  if (parser_match(parser, TOKEN_STRING)) {
    ASTNode *node = ast_node_create(AST_STRING, parser->previous);
    node->literal.string_value =
        (char *)malloc(strlen(parser->previous->value) + 1);
    strcpy(node->literal.string_value, parser->previous->value);
    return node;
  }

  if (parser_match(parser, TOKEN_TRUE)) {
    ASTNode *node = ast_node_create(AST_NUMBER, parser->previous);
    node->literal.number_value = 1.0;
    return node;
  }

  if (parser_match(parser, TOKEN_FALSE)) {
    ASTNode *node = ast_node_create(AST_NUMBER, parser->previous);
    node->literal.number_value = 0.0;
    return node;
  }

  if (parser_match(parser, TOKEN_IDENTIFIER)) {
    // Check if this is a struct instance: Point { x: 10, y: 20 }
    if (parser_check(parser, TOKEN_LBRACE)) {
      ASTNode *node = ast_node_create(AST_STRUCT_INSTANCE, parser->previous);
      node->struct_instance.struct_name =
          (char *)malloc(strlen(parser->previous->value) + 1);
      strcpy(node->struct_instance.struct_name, parser->previous->value);

      parser_advance(parser); // consume '{'

      node->struct_instance.field_names = NULL;
      node->struct_instance.field_values = NULL;
      node->struct_instance.field_count = 0;

      if (!parser_check(parser, TOKEN_RBRACE)) {
        do {
          if (!parser_match(parser, TOKEN_IDENTIFIER)) {
            return NULL;
          }
          char *field_name =
              (char *)malloc(strlen(parser->previous->value) + 1);
          strcpy(field_name, parser->previous->value);

          ASTNode *field_value = NULL;
          if (parser_match(parser, TOKEN_ASSIGN)) {
            // Field with value: x = 10
            field_value = parser_expression(parser);
          }
          // If no assignment, field_value remains NULL (default value)

          char **new_fields = (char **)realloc(
              node->struct_instance.field_names,
              sizeof(char *) * (node->struct_instance.field_count + 1));
          node->struct_instance.field_names = new_fields;
          ASTNode **new_values = (ASTNode **)realloc(
              node->struct_instance.field_values,
              sizeof(ASTNode *) * (node->struct_instance.field_count + 1));
          node->struct_instance.field_values = new_values;
          node->struct_instance.field_names[node->struct_instance.field_count] =
              field_name;
          node->struct_instance
              .field_values[node->struct_instance.field_count] = field_value;
          node->struct_instance.field_count++;
        } while (parser_match(parser, TOKEN_COMMA));
      }

      if (!parser_match(parser, TOKEN_RBRACE)) {
        return NULL;
      }
      return node;
    }

    // Regular identifier
    ASTNode *node = ast_node_create(AST_IDENTIFIER, parser->previous);
    node->literal.identifier_value =
        (char *)malloc(strlen(parser->previous->value) + 1);
    strcpy(node->literal.identifier_value, parser->previous->value);
    return node;
  }

  if (parser_match(parser, TOKEN_LPAREN)) {
    ASTNode *expr = parser_expression(parser);
    if (!parser_match(parser, TOKEN_RPAREN)) {
      // Error: expected ')'
      return NULL;
    }
    return expr;
  }

  // Hashmap literal: {key: value, key2: value2}
  // Check if this is a hashmap or struct instance
  // Hashmap has syntax {key: value}, struct has syntax StructName {
  // field = value } If after { comes identifier, then '=', then this is struct
  // (already processed above) If after { comes string/identifier, then ':', then
  // this is hashmap
  if (parser_match(parser, TOKEN_LBRACE)) {
    Token *lbrace_token = parser->previous;

    // Check next token
    if (parser_check(parser, TOKEN_RBRACE)) {
      // Empty hashmap: {}
      parser_advance(parser); // consume '}'
      ASTNode *node = ast_node_create(AST_HASHMAP_LITERAL, lbrace_token);
      node->hashmap_literal.keys = NULL;
      node->hashmap_literal.values = NULL;
      node->hashmap_literal.pair_count = 0;
      return node;
    }

    // Try to parse as hashmap: {key: value}
    // If after { comes string/identifier, then ':', then this is hashmap
    if (parser->current && (parser->current->type == TOKEN_STRING ||
                            parser->current->type == TOKEN_IDENTIFIER)) {
      // Save current position for possible rollback
      Token *saved_current = parser->current;
      Token *saved_previous = parser->previous;

      // Skip key to check next token
      parser_advance(parser);
      // Check next token
      if (parser_check(parser, TOKEN_COLON)) {
        // This is hashmap: {key: value}
        // DO NOT rollback! Use already read key from parser->previous

        ASTNode *node = ast_node_create(AST_HASHMAP_LITERAL, lbrace_token);
        node->hashmap_literal.keys = NULL;
        node->hashmap_literal.values = NULL;
        node->hashmap_literal.pair_count = 0;

        if (!parser_check(parser, TOKEN_RBRACE)) {
          do {
            // First key already read (in parser->previous after first parser_advance)
            // For subsequent keys need to read again
            char *key = NULL;
            
            // If this is first iteration, key is already in parser->previous
            if (node->hashmap_literal.pair_count == 0) {
              // First key already read
              key = (char *)malloc(strlen(parser->previous->value) + 1);
              strcpy(key, parser->previous->value);
            } else {
              // Read next key
              if (parser_match(parser, TOKEN_STRING)) {
                key = (char *)malloc(strlen(parser->previous->value) + 1);
                strcpy(key, parser->previous->value);
              } else if (parser_match(parser, TOKEN_IDENTIFIER)) {
                key = (char *)malloc(strlen(parser->previous->value) + 1);
                strcpy(key, parser->previous->value);
              } else {
                // Error: key expected
                ast_node_destroy(node);
                return NULL;
              }
            }

            // Expect ':'
            if (!parser_match(parser, TOKEN_COLON)) {
              // Error: ':' expected
              free(key);
              ast_node_destroy(node);
              return NULL;
            }

            // Value - parse expression
            ASTNode *value = parser_expression(parser);
            if (!value) {
              // If parser_expression returned NULL, this is a parsing error
              free(key);
              ast_node_destroy(node);
              return NULL;
            }

            // Add key-value pair
            char **new_keys = (char **)realloc(
                node->hashmap_literal.keys,
                sizeof(char *) * (node->hashmap_literal.pair_count + 1));
            node->hashmap_literal.keys = new_keys;
            ASTNode **new_values = (ASTNode **)realloc(
                node->hashmap_literal.values,
                sizeof(ASTNode *) * (node->hashmap_literal.pair_count + 1));
            node->hashmap_literal.values = new_values;
            node->hashmap_literal.keys[node->hashmap_literal.pair_count] = key;
            node->hashmap_literal.values[node->hashmap_literal.pair_count] =
                value;
            node->hashmap_literal.pair_count++;
          } while (parser_match(parser, TOKEN_COMMA));
        }

        if (!parser_match(parser, TOKEN_RBRACE)) {
          // Error: expected '}'
          ast_node_destroy(node);
          return NULL;
        }
        return node;
      } else {
        // Not hashmap, return to saved position
        parser->current = saved_current;
        parser->previous = saved_previous;
        // Return NULL, as this is not hashmap and not struct (struct is processed above)
        return NULL;
      }
    }
    
    // If after { does not come string/identifier, this is not hashmap
    // Return NULL, as this is not hashmap and not struct (struct is processed above)
    return NULL;
  }

  // Array literal: [1, 2, 3]
  if (parser_match(parser, TOKEN_LBRACKET)) {
    ASTNode *node = ast_node_create(AST_ARRAY_LITERAL, parser->previous);
    node->array_literal.elements = NULL;
    node->array_literal.element_count = 0;

    if (!parser_check(parser, TOKEN_RBRACKET)) {
      do {
        ASTNode **new_elements = (ASTNode **)realloc(
            node->array_literal.elements,
            sizeof(ASTNode *) * (node->array_literal.element_count + 1));
        node->array_literal.elements = new_elements;
        node->array_literal.elements[node->array_literal.element_count++] =
            parser_expression(parser);
      } while (parser_match(parser, TOKEN_COMMA));
    }

    if (!parser_match(parser, TOKEN_RBRACKET)) {
      // Error: expected ']'
      ast_node_destroy(node);
      return NULL;
    }
    return node;
  }

  return NULL;
}

// Helper function to build full name from member access (recursive)
static void build_member_name(ASTNode *node, char *buffer, size_t buffer_size) {
  if (!node || !buffer || buffer_size == 0) {
    if (buffer && buffer_size > 0) {
      buffer[0] = '\0';
    }
    return;
  }
  
  if (node->type == AST_IDENTIFIER && node->literal.identifier_value) {
    strncpy(buffer, node->literal.identifier_value, buffer_size - 1);
    buffer[buffer_size - 1] = '\0';
  } else if (node->type == AST_MEMBER_ACCESS) {
    // Recursively build name for nested member access
    build_member_name(node->member_access.object, buffer, buffer_size);
    size_t len = strlen(buffer);
    if (len < buffer_size - 1 && node->member_access.member_name) {
      buffer[len] = '.';
      buffer[len + 1] = '\0';
      strncat(buffer, node->member_access.member_name, buffer_size - len - 2);
    }
  } else {
    // Unknown node type, ensure buffer is empty
    if (buffer_size > 0) {
      buffer[0] = '\0';
    }
  }
}

static ASTNode *parser_call(Parser *parser) {
  ASTNode *expr = parser_primary(parser);
  
  if (!expr) {
    return NULL;
  }

  while (1) {
    if (parser_match(parser, TOKEN_LPAREN)) {
      ASTNode *call = ast_node_create(AST_CALL, parser->previous);

      if (expr->type == AST_IDENTIFIER) {
        if (expr->literal.identifier_value) {
          call->call.name =
              (char *)malloc(strlen(expr->literal.identifier_value) + 1);
          strcpy(call->call.name, expr->literal.identifier_value);
        } else {
          call->call.name = NULL;
        }
      } else if (expr->type == AST_MEMBER_ACCESS) {
        // For member access like std.println or this.engine.start, we need to extract the name
        // Build full name recursively for nested member access
        char *full_name = (char *)malloc(512);
        full_name[0] = '\0';
        
        // Build the full path including the final member name
        build_member_name(expr->member_access.object, full_name, 512);
        size_t len = strlen(full_name);
        if (len > 0 && len < 511) {
          full_name[len] = '.';
          full_name[len + 1] = '\0';
          strncat(full_name, expr->member_access.member_name, 511 - len);
        } else {
          // Fallback: just use the member name
          strncpy(full_name, expr->member_access.member_name, 511);
          full_name[511] = '\0';
        }
        
        call->call.name = full_name;
      } else {
        call->call.name = NULL;
      }

      call->call.args = NULL;
      call->call.arg_count = 0;

      if (!parser_check(parser, TOKEN_RPAREN)) {
        do {
          ASTNode **new_args = (ASTNode **)realloc(
              call->call.args, sizeof(ASTNode *) * (call->call.arg_count + 1));
          call->call.args = new_args;
          call->call.args[call->call.arg_count++] = parser_expression(parser);
        } while (parser_match(parser, TOKEN_COMMA));
      }

      if (!parser_match(parser, TOKEN_RPAREN)) {
        // Error: expected ')'
        return NULL;
      }

      ast_node_destroy(expr);
      expr = call;
    } else if (parser_match(parser, TOKEN_LBRACKET)) {
      // Array access: arr[0] or Hashmap access: map[key]
      // Determine type by expr type
      ASTNode *access = NULL;
      if (expr->type == AST_IDENTIFIER || expr->type == AST_ARRAY_ACCESS ||
          expr->type == AST_MEMBER_ACCESS || expr->type == AST_HASHMAP_ACCESS) {
        // Can be either array or hashmap - create universal node
        // Type will be determined at runtime
        access = ast_node_create(AST_ARRAY_ACCESS, parser->previous);
        access->array_access.array = expr;
        access->array_access.index = parser_expression(parser);
      } else {
        access = ast_node_create(AST_ARRAY_ACCESS, parser->previous);
        access->array_access.array = expr;
        access->array_access.index = parser_expression(parser);
      }
      if (!parser_match(parser, TOKEN_RBRACKET)) {
        // Error: expected ']'
        ast_node_destroy(access);
        return NULL;
      }
      expr = access;
      // Continue loop to handle possible chained access or method call
    } else if (parser_match(parser, TOKEN_DOT)) {
      // Member access (for structs and std library)
      if (!parser_match(parser, TOKEN_IDENTIFIER)) {
        return NULL;
      }

      // Check if this is a struct member access, hashmap access, or std library
      // call For structs and hashmap, create AST_MEMBER_ACCESS For std library,
      // create combined identifier
      if (expr->type == AST_IDENTIFIER || expr->type == AST_MEMBER_ACCESS ||
          expr->type == AST_ARRAY_ACCESS || expr->type == AST_STRUCT_INSTANCE ||
          expr->type == AST_HASHMAP_ACCESS) {
        // Could be struct member access or hashmap key access
        ASTNode *member = ast_node_create(AST_MEMBER_ACCESS, parser->previous);
        member->member_access.object = expr;
        member->member_access.member_name =
            (char *)malloc(strlen(parser->previous->value) + 1);
        strcpy(member->member_access.member_name, parser->previous->value);
        expr = member;
      } else {
        // Fallback to std library style (combined identifier)
        char *full_name = (char *)malloc(256);
        const char *base_name = NULL;
        if (expr->type == AST_IDENTIFIER) {
          base_name = expr->literal.identifier_value;
        } else if (expr->type == AST_CALL) {
          base_name = expr->call.name;
        }

        if (base_name) {
          sprintf(full_name, "%s.%s", base_name, parser->previous->value);
        } else {
          sprintf(full_name, "%s", parser->previous->value);
        }

        ast_node_destroy(expr);
        ASTNode *new_id = ast_node_create(AST_IDENTIFIER, parser->previous);
        new_id->literal.identifier_value = full_name;
        expr = new_id;
      }
      // Continue loop to handle possible function call
    } else {
      break;
    }
  }

  return expr;
}

static ASTNode *parser_await(Parser *parser) {
  if (parser_match(parser, TOKEN_AWAIT)) {
    ASTNode *node = ast_node_create(AST_AWAIT, parser->previous);
    node->await_stmt.expression = parser_await(parser);
    return node;
  }
  return parser_call(parser);
}

static ASTNode *parser_unary(Parser *parser) {
  if (parser_match(parser, TOKEN_NOT) || parser_match(parser, TOKEN_MINUS)) {
    ASTNode *node = ast_node_create(AST_UNARY_OP, parser->previous);
    node->unary.op = parser->previous->type;
    node->unary.operand = parser_unary(parser);
    return node;
  }
  return parser_await(parser);
}

static ASTNode *parser_multiplicative(Parser *parser) {
  ASTNode *expr = parser_unary(parser);

  while (parser_match(parser, TOKEN_MULTIPLY) ||
         parser_match(parser, TOKEN_DIVIDE) ||
         parser_match(parser, TOKEN_MODULO)) {
    ASTNode *node = ast_node_create(AST_BINARY_OP, parser->previous);
    node->binary.op = parser->previous->type;
    node->binary.left = expr;
    node->binary.right = parser_unary(parser);
    expr = node;
  }

  return expr;
}

static ASTNode *parser_additive(Parser *parser) {
  ASTNode *expr = parser_multiplicative(parser);

  while (parser_match(parser, TOKEN_PLUS) ||
         parser_match(parser, TOKEN_MINUS)) {
    ASTNode *node = ast_node_create(AST_BINARY_OP, parser->previous);
    node->binary.op = parser->previous->type;
    node->binary.left = expr;
    node->binary.right = parser_multiplicative(parser);
    expr = node;
  }

  return expr;
}

static ASTNode *parser_comparison(Parser *parser) {
  ASTNode *expr = parser_additive(parser);

  while (parser_match(parser, TOKEN_GREATER) ||
         parser_match(parser, TOKEN_GREATER_EQUAL) ||
         parser_match(parser, TOKEN_LESS) ||
         parser_match(parser, TOKEN_LESS_EQUAL)) {
    ASTNode *node = ast_node_create(AST_BINARY_OP, parser->previous);
    node->binary.op = parser->previous->type;
    node->binary.left = expr;
    node->binary.right = parser_additive(parser);
    expr = node;
  }

  return expr;
}

static ASTNode *parser_equality(Parser *parser) {
  ASTNode *expr = parser_comparison(parser);

  while (parser_match(parser, TOKEN_EQUAL) ||
         parser_match(parser, TOKEN_NOT_EQUAL)) {
    ASTNode *node = ast_node_create(AST_BINARY_OP, parser->previous);
    node->binary.op = parser->previous->type;
    node->binary.left = expr;
    node->binary.right = parser_comparison(parser);
    expr = node;
  }

  return expr;
}

static ASTNode *parser_and(Parser *parser) {
  ASTNode *expr = parser_equality(parser);

  while (parser_match(parser, TOKEN_AND)) {
    ASTNode *node = ast_node_create(AST_BINARY_OP, parser->previous);
    node->binary.op = parser->previous->type;
    node->binary.left = expr;
    node->binary.right = parser_equality(parser);
    expr = node;
  }

  return expr;
}

static ASTNode *parser_or(Parser *parser) {
  ASTNode *expr = parser_and(parser);

  while (parser_match(parser, TOKEN_OR)) {
    ASTNode *node = ast_node_create(AST_BINARY_OP, parser->previous);
    node->binary.op = parser->previous->type;
    node->binary.left = expr;
    node->binary.right = parser_and(parser);
    expr = node;
  }

  return expr;
}

static ASTNode *parser_expression(Parser *parser) { return parser_or(parser); }

static ASTNode *parser_block(Parser *parser) {
  ASTNode *block = ast_node_create(AST_BLOCK, parser->current);
  block->block.statements = NULL;
  block->block.statement_count = 0;

  while (!parser_check(parser, TOKEN_RBRACE) &&
         !parser_check(parser, TOKEN_EOF)) {
    ASTNode *stmt = parser_statement(parser);
    if (stmt) {
      ASTNode **new_stmts = (ASTNode **)realloc(
          block->block.statements,
          sizeof(ASTNode *) * (block->block.statement_count + 1));
      block->block.statements = new_stmts;
      block->block.statements[block->block.statement_count++] = stmt;
    }
  }

  parser_match(parser, TOKEN_RBRACE);
  return block;
}

static AccessModifier parser_modifiers(Parser *parser) {
  AccessModifier modifiers = MODIFIER_NONE;
  int found_any = 0;
  while (1) {
    if (parser_match(parser, TOKEN_PRIVATE)) {
      modifiers |= MODIFIER_PRIVATE;
      found_any = 1;
    } else if (parser_match(parser, TOKEN_PUBLIC)) {
      modifiers |= MODIFIER_PUBLIC;
      found_any = 1;
    } else if (parser_match(parser, TOKEN_STATIC)) {
      modifiers |= MODIFIER_STATIC;
      found_any = 1;
    } else if (parser_match(parser, TOKEN_EXPORT)) {
      modifiers |= MODIFIER_EXPORT;
      found_any = 1;
    } else {
      break;
    }
  }
  // If modifiers not specified, default to public
  if (!found_any) {
    modifiers = MODIFIER_PUBLIC;
  }
  return modifiers;
}

static ASTNode *parser_statement(Parser *parser) {
  // Use statements are processed in parse_with_includes, not here

  // Check modifiers before var (if they exist)
  AccessModifier var_mods = MODIFIER_PUBLIC;
  if (parser_check(parser, TOKEN_PRIVATE) ||
      parser_check(parser, TOKEN_PUBLIC) ||
      parser_check(parser, TOKEN_STATIC) ||
      parser_check(parser, TOKEN_EXPORT)) {
    var_mods = parser_modifiers(parser);
  }

  if (parser_match(parser, TOKEN_VAR)) {
    ASTNode *node = ast_node_create(AST_VAR_DECL, parser->previous);
    node->var_decl.modifiers = var_mods;

    if (!parser_match(parser, TOKEN_IDENTIFIER)) {
      return NULL;
    }
    node->var_decl.name = (char *)malloc(strlen(parser->previous->value) + 1);
    strcpy(node->var_decl.name, parser->previous->value);

    if (parser_match(parser, TOKEN_ASSIGN)) {
      node->var_decl.value = parser_expression(parser);
    } else {
      node->var_decl.value = NULL;
    }

    if (parser_match(parser, TOKEN_SEMICOLON)) {
      // Optional semicolon
    }
    return node;
  }

  if (parser_match(parser, TOKEN_IF)) {
    ASTNode *node = ast_node_create(AST_IF, parser->previous);
    if (!parser_match(parser, TOKEN_LPAREN)) {
      return NULL;
    }
    node->if_stmt.condition = parser_expression(parser);
    if (!parser_match(parser, TOKEN_RPAREN)) {
      return NULL;
    }
    node->if_stmt.then_branch = parser_statement(parser);
    if (parser_match(parser, TOKEN_ELSE)) {
      node->if_stmt.else_branch = parser_statement(parser);
    } else {
      node->if_stmt.else_branch = NULL;
    }
    return node;
  }

  if (parser_match(parser, TOKEN_WHILE)) {
    ASTNode *node = ast_node_create(AST_WHILE, parser->previous);
    if (!parser_match(parser, TOKEN_LPAREN)) {
      return NULL;
    }
    node->while_stmt.condition = parser_expression(parser);
    if (!parser_match(parser, TOKEN_RPAREN)) {
      return NULL;
    }
    node->while_stmt.body = parser_statement(parser);
    return node;
  }

  if (parser_match(parser, TOKEN_FOR)) {
    ASTNode *node = ast_node_create(AST_FOR, parser->previous);
    if (!parser_match(parser, TOKEN_LPAREN)) {
      return NULL;
    }

    if (parser_match(parser, TOKEN_SEMICOLON)) {
      node->for_stmt.init = NULL;
    } else {
      node->for_stmt.init = parser_statement(parser);
    }

    if (parser_match(parser, TOKEN_SEMICOLON)) {
      node->for_stmt.condition = NULL;
    } else {
      node->for_stmt.condition = parser_expression(parser);
      parser_match(parser, TOKEN_SEMICOLON);
    }

    if (parser_check(parser, TOKEN_RPAREN)) {
      node->for_stmt.increment = NULL;
    } else {
      // Increment can be either an expression or an assignment statement
      // Try to parse as statement first (for assignments like j = j + 1)
      ASTNode *expr = parser_expression(parser);
      if (parser_match(parser, TOKEN_ASSIGN)) {
        if (expr->type == AST_IDENTIFIER) {
          ASTNode *assign = ast_node_create(AST_ASSIGN, parser->previous);
          assign->assign.name =
              (char *)malloc(strlen(expr->literal.identifier_value) + 1);
          strcpy(assign->assign.name, expr->literal.identifier_value);
          assign->assign.value = parser_expression(parser);
          ast_node_destroy(expr);
          node->for_stmt.increment = assign;
        } else {
          // Not an assignment, treat as expression
          node->for_stmt.increment = expr;
        }
      } else {
        // Just an expression
        node->for_stmt.increment = expr;
      }
    }

    if (!parser_match(parser, TOKEN_RPAREN)) {
      return NULL;
    }
    node->for_stmt.body = parser_statement(parser);
    return node;
  }

  if (parser_match(parser, TOKEN_RETURN)) {
    ASTNode *node = ast_node_create(AST_RETURN, parser->previous);
    if (!parser_check(parser, TOKEN_SEMICOLON)) {
      node->return_stmt.value = parser_expression(parser);
    } else {
      node->return_stmt.value = NULL;
    }
    if (parser_match(parser, TOKEN_SEMICOLON)) {
      // Optional semicolon
    }
    return node;
  }

  // Try-catch-finally
  if (parser_match(parser, TOKEN_TRY)) {
    ASTNode *node = ast_node_create(AST_TRY, parser->previous);
    node->try_stmt.try_block = parser_statement(parser);
    node->try_stmt.catch_block = NULL;
    node->try_stmt.catch_var_name = NULL;
    node->try_stmt.finally_block = NULL;

    if (parser_match(parser, TOKEN_CATCH)) {
      if (parser_match(parser, TOKEN_LPAREN)) {
        if (parser_match(parser, TOKEN_IDENTIFIER)) {
          node->try_stmt.catch_var_name =
              (char *)malloc(strlen(parser->previous->value) + 1);
          strcpy(node->try_stmt.catch_var_name, parser->previous->value);
        }
        if (!parser_match(parser, TOKEN_RPAREN)) {
          return NULL;
        }
      }
      node->try_stmt.catch_block = parser_statement(parser);
    }

    if (parser_match(parser, TOKEN_FINALLY)) {
      node->try_stmt.finally_block = parser_statement(parser);
    }

    return node;
  }

  // Throw
  if (parser_match(parser, TOKEN_THROW)) {
    ASTNode *node = ast_node_create(AST_THROW, parser->previous);
    // Throw can be with message: throw "message"
    // or with expression: throw exceptionValue
    // or simply throw (rethrow current exception)
    if (parser_check(parser, TOKEN_SEMICOLON) ||
        parser_check(parser, TOKEN_RBRACE) || parser_check(parser, TOKEN_EOF)) {
      // Simply throw without expression - rethrow current exception
      node->throw_stmt.exception = NULL;
      node->throw_stmt.exception_type = NULL;
    } else {
      // Has expression
      node->throw_stmt.exception = parser_expression(parser);
      node->throw_stmt.exception_type = NULL;
    }
    if (parser_match(parser, TOKEN_SEMICOLON)) {
      // Optional semicolon
    }
    return node;
  }

  // Spawn - thread creation: spawn functionCall()
  if (parser_match(parser, TOKEN_SPAWN)) {
    ASTNode *node = ast_node_create(AST_SPAWN, parser->previous);
    // Parse function call
    ASTNode *call = parser_expression(parser);
    if (call && call->type == AST_CALL) {
      node->spawn_stmt.function_call = call;
    } else {
      // Error: spawn must call a function
      ast_node_destroy(call);
      ast_node_destroy(node);
      return NULL;
    }
    if (parser_match(parser, TOKEN_SEMICOLON)) {
      // Optional semicolon
    }
    return node;
  }

  if (parser_match(parser, TOKEN_LBRACE)) {
    return parser_block(parser);
  }

  // Expression statement
  ASTNode *expr = parser_expression(parser);
  if (parser_match(parser, TOKEN_ASSIGN)) {
    if (expr->type == AST_IDENTIFIER) {
      ASTNode *assign = ast_node_create(AST_ASSIGN, parser->previous);
      assign->assign.name =
          (char *)malloc(strlen(expr->literal.identifier_value) + 1);
      strcpy(assign->assign.name, expr->literal.identifier_value);
      assign->assign.value = parser_expression(parser);
      ast_node_destroy(expr);
      if (parser_match(parser, TOKEN_SEMICOLON)) {
        // Optional semicolon
      }
      return assign;
    } else if (expr->type == AST_MEMBER_ACCESS) {
      // Member access assignment: this.x = value or obj.field = value
      ASTNode *assign = ast_node_create(AST_ASSIGN, parser->previous);
      // Extract member name from member access
      assign->assign.name =
          (char *)malloc(strlen(expr->member_access.member_name) + 1);
      strcpy(assign->assign.name, expr->member_access.member_name);
      assign->assign.value = parser_expression(parser);
      // Store the object expression for member access handling
      assign->assign.array_access = expr; // Reuse array_access field for member access
      if (parser_match(parser, TOKEN_SEMICOLON)) {
        // Optional semicolon
      }
      return assign;
    } else if (expr->type == AST_ARRAY_ACCESS) {
      // Array element assignment: arr[0] = value
      ASTNode *assign = ast_node_create(AST_ASSIGN, parser->previous);
      assign->assign.name = NULL;         // No variable name for array access
      assign->assign.array_access = expr; // Store the array access node
      assign->assign.value = parser_expression(parser);
      if (parser_match(parser, TOKEN_SEMICOLON)) {
        // Optional semicolon
      }
      return assign;
    }
  }
  if (parser_match(parser, TOKEN_SEMICOLON)) {
    // Optional semicolon
  }
  return expr;
}

static ASTNode *parser_declaration(Parser *parser) {
  // Struct declaration: struct Point { x, y }
  if (parser_match(parser, TOKEN_STRUCT)) {
    ASTNode *node = ast_node_create(AST_STRUCT_DECL, parser->previous);
    if (!parser_match(parser, TOKEN_IDENTIFIER)) {
      return NULL;
    }
    node->struct_decl.name =
        (char *)malloc(strlen(parser->previous->value) + 1);
    strcpy(node->struct_decl.name, parser->previous->value);

    if (!parser_match(parser, TOKEN_LBRACE)) {
      return NULL;
    }

    node->struct_decl.field_names = NULL;
    node->struct_decl.field_count = 0;

    if (!parser_check(parser, TOKEN_RBRACE)) {
      do {
        if (!parser_match(parser, TOKEN_IDENTIFIER)) {
          return NULL;
        }
        char **new_fields = (char **)realloc(
            node->struct_decl.field_names,
            sizeof(char *) * (node->struct_decl.field_count + 1));
        node->struct_decl.field_names = new_fields;
        node->struct_decl.field_names[node->struct_decl.field_count] =
            (char *)malloc(strlen(parser->previous->value) + 1);
        strcpy(node->struct_decl.field_names[node->struct_decl.field_count],
               parser->previous->value);
        node->struct_decl.field_count++;
      } while (parser_match(parser, TOKEN_COMMA));
    }

    if (!parser_match(parser, TOKEN_RBRACE)) {
      return NULL;
    }

    if (parser_match(parser, TOKEN_SEMICOLON)) {
      // Optional semicolon
    }
    return node;
  }

  // Class declaration: class MyClass { fnc constructor(x) { this.x = x; } fnc
  // method() { ... } }
  if (parser_match(parser, TOKEN_CLASS)) {
    ASTNode *node = ast_node_create(AST_CLASS_DECL, parser->previous);
    if (!parser_match(parser, TOKEN_IDENTIFIER)) {
      return NULL;
    }
    node->class_decl.name = (char *)malloc(strlen(parser->previous->value) + 1);
    strcpy(node->class_decl.name, parser->previous->value);

    if (!parser_match(parser, TOKEN_LBRACE)) {
      return NULL;
    }

    node->class_decl.methods = NULL;
    node->class_decl.method_count = 0;
    node->class_decl.constructor = NULL;
    node->class_decl.field_names = NULL;
    node->class_decl.field_count = 0;

    // Parse class content: methods and fields
    while (!parser_check(parser, TOKEN_RBRACE) &&
           !parser_check(parser, TOKEN_EOF)) {
      // Check if this is a field or method
      if (parser_match(parser, TOKEN_VAR)) {
        // Class field: var fieldName;
        if (!parser_match(parser, TOKEN_IDENTIFIER)) {
          return NULL;
        }
        char **new_fields = (char **)realloc(
            node->class_decl.field_names,
            sizeof(char *) * (node->class_decl.field_count + 1));
        node->class_decl.field_names = new_fields;
        node->class_decl.field_names[node->class_decl.field_count] =
            (char *)malloc(strlen(parser->previous->value) + 1);
        strcpy(node->class_decl.field_names[node->class_decl.field_count],
               parser->previous->value);
        node->class_decl.field_count++;

        // Skip value, if exists (var x = 10;)
        if (parser_match(parser, TOKEN_ASSIGN)) {
          parser_expression(parser); // Skip expression
        }
        parser_match(parser, TOKEN_SEMICOLON); // Optional semicolon
      } else if (parser_check(parser, TOKEN_IDENTIFIER)) {
        // Check if this is a constructor or field
        if (parser->current && strcmp(parser->current->value, node->class_decl.name) == 0) {
          // Constructor without fnc: Counter(...) { ... }
          parser_advance(parser); // Skip constructor name
          ASTNode *method = ast_node_create(AST_FUNCTION_DECL, parser->previous);
          method->function.modifiers = MODIFIER_PUBLIC;
          char *method_name = (char *)malloc(strlen(parser->previous->value) + 1);
          strcpy(method_name, parser->previous->value);
          method->function.name = method_name;

          if (!parser_match(parser, TOKEN_LPAREN)) {
            ast_node_destroy(method);
            return NULL;
          }

          method->function.params = NULL;
          method->function.param_count = 0;

          if (!parser_check(parser, TOKEN_RPAREN)) {
            do {
              if (!parser_match(parser, TOKEN_IDENTIFIER)) {
                ast_node_destroy(method);
                return NULL;
              }
              ASTNode **new_params = (ASTNode **)realloc(
                  method->function.params,
                  sizeof(ASTNode *) * (method->function.param_count + 1));
              method->function.params = new_params;
              ASTNode *param = ast_node_create(AST_IDENTIFIER, parser->previous);
              param->literal.identifier_value =
                  (char *)malloc(strlen(parser->previous->value) + 1);
              strcpy(param->literal.identifier_value, parser->previous->value);
              method->function.params[method->function.param_count++] = param;
            } while (parser_match(parser, TOKEN_COMMA));
          }

          if (!parser_match(parser, TOKEN_RPAREN)) {
            ast_node_destroy(method);
            return NULL;
          }

          method->function.body = parser_statement(parser);
          node->class_decl.constructor = method;
        } else {
          // Class field without var: fieldName or field1, field2
          do {
            if (!parser_match(parser, TOKEN_IDENTIFIER)) {
              return NULL;
            }
            char **new_fields = (char **)realloc(
                node->class_decl.field_names,
                sizeof(char *) * (node->class_decl.field_count + 1));
            node->class_decl.field_names = new_fields;
            node->class_decl.field_names[node->class_decl.field_count] =
                (char *)malloc(strlen(parser->previous->value) + 1);
            strcpy(node->class_decl.field_names[node->class_decl.field_count],
                   parser->previous->value);
            node->class_decl.field_count++;
          } while (parser_match(parser, TOKEN_COMMA));
          
          // Skip optional semicolon (not required for fields)
          parser_match(parser, TOKEN_SEMICOLON);
        }
      } else if (parser_match(parser, TOKEN_FNC)) {
        // Class method
        ASTNode *method = ast_node_create(AST_FUNCTION_DECL, parser->previous);
        method->function.modifiers = MODIFIER_PUBLIC;

        if (!parser_match(parser, TOKEN_IDENTIFIER)) {
          ast_node_destroy(method);
          return NULL;
        }
        char *method_name = (char *)malloc(strlen(parser->previous->value) + 1);
        strcpy(method_name, parser->previous->value);
        method->function.name = method_name;

        // Check if this is a constructor (name matches class name)
        int is_constructor = (strcmp(method_name, node->class_decl.name) == 0);

        if (!parser_match(parser, TOKEN_LPAREN)) {
          ast_node_destroy(method);
          return NULL;
        }

        method->function.params = NULL;
        method->function.param_count = 0;

        if (!parser_check(parser, TOKEN_RPAREN)) {
          do {
            if (!parser_match(parser, TOKEN_IDENTIFIER)) {
              ast_node_destroy(method);
              return NULL;
            }
            ASTNode **new_params = (ASTNode **)realloc(
                method->function.params,
                sizeof(ASTNode *) * (method->function.param_count + 1));
            method->function.params = new_params;
            ASTNode *param = ast_node_create(AST_IDENTIFIER, parser->previous);
            param->literal.identifier_value =
                (char *)malloc(strlen(parser->previous->value) + 1);
            strcpy(param->literal.identifier_value, parser->previous->value);
            method->function.params[method->function.param_count++] = param;
          } while (parser_match(parser, TOKEN_COMMA));
        }

        if (!parser_match(parser, TOKEN_RPAREN)) {
          ast_node_destroy(method);
          return NULL;
        }

        method->function.body = parser_statement(parser);

        if (is_constructor) {
          node->class_decl.constructor = method;
        } else {
          ASTNode **new_methods = (ASTNode **)realloc(
              node->class_decl.methods,
              sizeof(ASTNode *) * (node->class_decl.method_count + 1));
          node->class_decl.methods = new_methods;
          node->class_decl.methods[node->class_decl.method_count++] = method;
        }
      } else {
        // Unknown token, exit
        break;
      }
    }

    if (!parser_match(parser, TOKEN_RBRACE)) {
      return NULL;
    }

    if (parser_match(parser, TOKEN_SEMICOLON)) {
      // Optional semicolon
    }
    return node;
  }

  // Check modifiers before fnc
  AccessModifier fnc_mods = MODIFIER_PUBLIC;
  if (parser_check(parser, TOKEN_PRIVATE) ||
      parser_check(parser, TOKEN_PUBLIC) ||
      parser_check(parser, TOKEN_STATIC) ||
      parser_check(parser, TOKEN_EXPORT)) {
    fnc_mods = parser_modifiers(parser);
  }

  if (parser_match(parser, TOKEN_FNC)) {
    ASTNode *node = ast_node_create(AST_FUNCTION_DECL, parser->previous);
    node->function.modifiers = fnc_mods;

    if (!parser_match(parser, TOKEN_IDENTIFIER)) {
      return NULL;
    }
    node->function.name = (char *)malloc(strlen(parser->previous->value) + 1);
    strcpy(node->function.name, parser->previous->value);

    if (!parser_match(parser, TOKEN_LPAREN)) {
      return NULL;
    }

    node->function.params = NULL;
    node->function.param_count = 0;

    if (!parser_check(parser, TOKEN_RPAREN)) {
      do {
        if (!parser_match(parser, TOKEN_IDENTIFIER)) {
          return NULL;
        }
        ASTNode **new_params = (ASTNode **)realloc(
            node->function.params,
            sizeof(ASTNode *) * (node->function.param_count + 1));
        node->function.params = new_params;
        ASTNode *param = ast_node_create(AST_IDENTIFIER, parser->previous);
        param->literal.identifier_value =
            (char *)malloc(strlen(parser->previous->value) + 1);
        strcpy(param->literal.identifier_value, parser->previous->value);
        node->function.params[node->function.param_count++] = param;
      } while (parser_match(parser, TOKEN_COMMA));
    }

    if (!parser_match(parser, TOKEN_RPAREN)) {
      return NULL;
    }

    node->function.body = parser_statement(parser);
    return node;
  }

  // If declaration not found, try statement
  return parser_statement(parser);
}

Parser *parser_create(Lexer *lexer) {
  Parser *parser = (Parser *)calloc(1, sizeof(Parser));
  parser->lexer = lexer;
  parser->current = NULL;
  parser->previous = NULL;
  parser->script_dir = NULL;
  parser->interpreter_dir = NULL;
  parser_advance(parser);
  return parser;
}

Parser *parser_create_with_paths(Lexer *lexer, const char *script_dir,
                                 const char *interpreter_dir) {
  Parser *parser = (Parser *)calloc(1, sizeof(Parser));
  parser->lexer = lexer;
  parser->current = NULL;
  parser->previous = NULL;

  if (script_dir) {
    parser->script_dir = (char *)malloc(strlen(script_dir) + 1);
    strcpy(parser->script_dir, script_dir);
  } else {
    parser->script_dir = NULL;
  }

  if (interpreter_dir) {
    parser->interpreter_dir = (char *)malloc(strlen(interpreter_dir) + 1);
    strcpy(parser->interpreter_dir, interpreter_dir);
  } else {
    parser->interpreter_dir = NULL;
  }

  parser_advance(parser);
  return parser;
}

void parser_destroy(Parser *parser) {
  if (parser) {
    if (parser->current)
      token_destroy(parser->current);
    if (parser->previous)
      token_destroy(parser->previous);
    if (parser->script_dir)
      free(parser->script_dir);
    if (parser->interpreter_dir)
      free(parser->interpreter_dir);
    free(parser);
  }
}

// Function to read file
static char *read_file_content_internal(const char *filename) {
  FILE *file = fopen(filename, "r");
  if (!file) {
    return NULL;
  }

  fseek(file, 0, SEEK_END);
  long length = ftell(file);
  fseek(file, 0, SEEK_SET);

  char *buffer = (char *)malloc(length + 1);
  fread(buffer, 1, length, file);
  buffer[length] = '\0';

  fclose(file);
  return buffer;
}

// Function to get list of all .rzs files in directory
static char **list_rzs_files_in_dir(const char *dir_path, int *count) {
  *count = 0;
  char **files = NULL;
  int capacity = 0;
  
  #if PLATFORM_WINDOWS
  WIN32_FIND_DATA findData;
  char search_path[MAX_PATH];
  snprintf(search_path, MAX_PATH, "%s\\*.rzs", dir_path);
  HANDLE hFind = FindFirstFileA(search_path, &findData);
  
  if (hFind != INVALID_HANDLE_VALUE) {
    do {
      if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
        if (*count >= capacity) {
          capacity = capacity == 0 ? 4 : capacity * 2;
          files = (char **)realloc(files, sizeof(char *) * capacity);
        }
        files[*count] = (char *)malloc(strlen(findData.cFileName) + 1);
        strcpy(files[*count], findData.cFileName);
        (*count)++;
      }
    } while (FindNextFileA(hFind, &findData));
    FindClose(hFind);
  }
  #else
  DIR *dir = opendir(dir_path);
  if (dir) {
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
      if (entry->d_type == DT_REG || entry->d_type == DT_UNKNOWN) {
        const char *name = entry->d_name;
        size_t name_len = strlen(name);
        if (name_len > 4 && strcmp(name + name_len - 4, ".rzs") == 0) {
          if (*count >= capacity) {
            capacity = capacity == 0 ? 4 : capacity * 2;
            files = (char **)realloc(files, sizeof(char *) * capacity);
          }
          files[*count] = (char *)malloc(strlen(name) + 1);
          strcpy(files[*count], name);
          (*count)++;
        }
      }
    }
    closedir(dir);
  }
  #endif
  
  return files;
}

// Function to search and read module file in multiple directories
static char *read_file_content(Parser *parser, const char *filename) {
  // If path is absolute or starts with ./, try directly
  // Note: ../ paths are handled separately below
  if (filename[0] == '/' || 
      (filename[0] == '.' && filename[1] == '/')) {
    char *content = read_file_content_internal(filename);
    if (!content) {
      // Check if filename has an extension (after last slash)
      const char *last_dot = strrchr(filename, '.');
      const char *last_slash = strrchr(filename, '/');
      int has_extension = 0;
      if (last_dot && (!last_slash || last_dot > last_slash)) {
        // Has extension (after last slash if any)
        has_extension = 1;
    }
      
      if (!has_extension) {
    // If not found, try with .rzs extension
      char *with_ext = (char *)malloc(strlen(filename) + 5);
      sprintf(with_ext, "%s.rzs", filename);
      content = read_file_content_internal(with_ext);
      free(with_ext);
      }
    }
      if (content) {
        return content;
      }
  }
  
  // Handle relative paths with ../ relative to script directory
  if (parser && parser->script_dir && 
      filename[0] == '.' && filename[1] == '.' && filename[2] == '/') {
    // Build full path relative to script directory
    // Normalize path: remove script filename from script_dir, then add ../filename
    char *script_dir_copy = (char *)malloc(strlen(parser->script_dir) + 1);
    strcpy(script_dir_copy, parser->script_dir);
    
    // Remove trailing filename if script_dir includes filename
    char *last_slash = strrchr(script_dir_copy, '/');
    if (last_slash) {
      *last_slash = '\0';
    }
    
    // Build path: script_dir/../filename
    // Use realpath to normalize the path (resolve ..)
    char *temp_path = (char *)malloc(strlen(script_dir_copy) + strlen(filename) + 10);
    sprintf(temp_path, "%s/%s", script_dir_copy, filename);
    
    #if !PLATFORM_WINDOWS
    char *full_path = realpath(temp_path, NULL);
    if (!full_path) {
      // realpath failed, try with .rzs extension
      free(temp_path);
      temp_path = (char *)malloc(strlen(script_dir_copy) + strlen(filename) + 10);
      sprintf(temp_path, "%s/%s.rzs", script_dir_copy, filename);
      full_path = realpath(temp_path, NULL);
    }
    #else
    // On Windows, use the path as-is (realpath may not be available)
    char *full_path = temp_path;
    temp_path = NULL;
    #endif
    
    char *content = NULL;
    if (full_path) {
      content = read_file_content_internal(full_path);
      #if !PLATFORM_WINDOWS
      free(full_path);
      #endif
    }
    
    if (!content) {
      // Check if filename has an extension
      const char *last_dot = strrchr(filename, '.');
      const char *last_slash_in_filename = strrchr(filename, '/');
      int has_extension = 0;
      if (last_dot && (!last_slash_in_filename || last_dot > last_slash_in_filename)) {
        // Has extension (after last slash if any)
        has_extension = 1;
      }
      
      if (!has_extension) {
        // Try with .rzs extension if no extension in filename
        #if !PLATFORM_WINDOWS
        temp_path = (char *)malloc(strlen(script_dir_copy) + strlen(filename) + 10);
        #endif
        sprintf(temp_path, "%s/%s.rzs", script_dir_copy, filename);
        #if !PLATFORM_WINDOWS
        full_path = realpath(temp_path, NULL);
        if (full_path) {
          content = read_file_content_internal(full_path);
          free(full_path);
        }
        #else
        content = read_file_content_internal(temp_path);
        #endif
      }
    }
    
    free(script_dir_copy);
    if (temp_path) free(temp_path);
    if (content) {
      return content;
    }
  }

  // Try in script directory
  if (parser && parser->script_dir) {
    char *full_path =
        (char *)malloc(strlen(parser->script_dir) + strlen(filename) + 10);
    sprintf(full_path, "%s/%s", parser->script_dir, filename);
    char *content = read_file_content_internal(full_path);
    if (!content) {
      // Check if filename has an extension
      const char *last_dot = strrchr(filename, '.');
      const char *last_slash = strrchr(filename, '/');
      int has_extension = 0;
      if (last_dot && (!last_slash || last_dot > last_slash)) {
        has_extension = 1;
      }
      
      if (!has_extension) {
      // Try with .rzs extension
      sprintf(full_path, "%s/%s.rzs", parser->script_dir, filename);
      content = read_file_content_internal(full_path);
      }
    }
    free(full_path);
    if (content) {
      return content;
    }
  }

  // Try in interpreter directory
  if (parser && parser->interpreter_dir) {
    char *full_path =
        (char *)malloc(strlen(parser->interpreter_dir) + strlen(filename) + 10);
    sprintf(full_path, "%s/%s", parser->interpreter_dir, filename);
    char *content = read_file_content_internal(full_path);
    if (!content) {
      // Check if filename has an extension
      const char *last_dot = strrchr(filename, '.');
      const char *last_slash = strrchr(filename, '/');
      int has_extension = 0;
      if (last_dot && (!last_slash || last_dot > last_slash)) {
        has_extension = 1;
      }
      
      if (!has_extension) {
      // Try with .rzs extension
      sprintf(full_path, "%s/%s.rzs", parser->interpreter_dir, filename);
      content = read_file_content_internal(full_path);
      }
    }
    free(full_path);
    if (content) {
      return content;
    }
  }

  // Try as absolute path
  char *content = read_file_content_internal(filename);
  if (!content) {
    // Check if filename has an extension
    const char *last_dot = strrchr(filename, '.');
    const char *last_slash = strrchr(filename, '/');
    int has_extension = 0;
    if (last_dot && (!last_slash || last_dot > last_slash)) {
      has_extension = 1;
    }
    
    if (!has_extension) {
    // Try with .rzs extension
    char *with_ext = (char *)malloc(strlen(filename) + 5);
    sprintf(with_ext, "%s.rzs", filename);
    content = read_file_content_internal(with_ext);
    free(with_ext);
    }
  }
  if (content) {
    return content;
  }

  return NULL;
}

// Function to get module name from path
static char *get_module_name_from_path(const char *path) {
  // Extract name from path, for example "moduleB.rzs" -> "moduleB"
  const char *filename = strrchr(path, '/');
  if (!filename) {
    filename = path;
  } else {
    filename++; // Skip '/'
  }

  // Search for dot before extension
  char *dot = strrchr(filename, '.');
  size_t name_len = dot ? (size_t)(dot - filename) : strlen(filename);

  char *name = (char *)malloc(name_len + 1);
  strncpy(name, filename, name_len);
  name[name_len] = '\0';

  return name;
}

// Recursive function for parsing with use statement handling
static void parse_with_includes(Parser *parser, ASTNode *program) {
  while (!parser_check(parser, TOKEN_EOF)) {
    // Check if this is a uselib statement
    if (parser_check(parser, TOKEN_USELIB)) {
      parser_advance(parser); // consume 'uselib'

      // Read path to library
      if (parser_match(parser, TOKEN_STRING)) {
        char *lib_path = (char *)malloc(strlen(parser->previous->value) + 1);
        strcpy(lib_path, parser->previous->value);

        // Check for "as"
        char *alias = NULL;
        if (parser_check(parser, TOKEN_IDENTIFIER) && 
            strcmp(parser->current->value, "as") == 0) {
          parser_advance(parser); // consume 'as'
          if (parser_match(parser, TOKEN_IDENTIFIER)) {
            alias = (char *)malloc(strlen(parser->previous->value) + 1);
            strcpy(alias, parser->previous->value);
          }
        }

        // Skip semicolon if exists
        parser_match(parser, TOKEN_SEMICOLON);

        // Create AST node for uselib
        ASTNode *uselib_node = ast_node_create(AST_USELIB, parser->previous);
        uselib_node->uselib_stmt.lib_path = lib_path;
        uselib_node->uselib_stmt.alias = alias;

        // Add to program
        ASTNode **new_stmts = (ASTNode **)realloc(
            program->program.statements,
            sizeof(ASTNode *) * (program->program.statement_count + 1));
        program->program.statements = new_stmts;
        program->program.statements[program->program.statement_count++] =
            uselib_node;
      } else {
        // Syntax error in uselib statement
        break;
      }
    } else if (parser_check(parser, TOKEN_USE)) {
      parser_advance(parser); // consume 'use'

      // Read path to file
      if (parser_match(parser, TOKEN_STRING)) {
        char *module_path = (char *)malloc(strlen(parser->previous->value) + 1);
        strcpy(module_path, parser->previous->value);

        // Check if path ends with "/*" for loading all modules in directory
        int is_wildcard = 0;
        size_t path_len = strlen(module_path);
        if (path_len >= 2 && module_path[path_len - 2] == '/' && module_path[path_len - 1] == '*') {
          is_wildcard = 1;
          module_path[path_len - 2] = '\0'; // Remove "/*"
        }

        // Check for selective loading: use "path": module1, module2;
        char **selected_modules = NULL;
        int selected_count = 0;
        if (parser_match(parser, TOKEN_COLON)) {
          // Parse list of module names
          int capacity = 0;
          while (parser_match(parser, TOKEN_IDENTIFIER)) {
            if (selected_count >= capacity) {
              capacity = capacity == 0 ? 4 : capacity * 2;
              selected_modules = (char **)realloc(selected_modules, sizeof(char *) * capacity);
            }
            selected_modules[selected_count] = (char *)malloc(strlen(parser->previous->value) + 1);
            strcpy(selected_modules[selected_count], parser->previous->value);
            selected_count++;
            
            // Check for comma
            if (!parser_match(parser, TOKEN_COMMA)) {
              break;
            }
          }
        }

        char *module_alias = NULL;

        // Check if 'as' is for alias: use "file" as moduleName
        if (!is_wildcard && selected_count == 0 && 
            parser_match(parser, TOKEN_IDENTIFIER) &&
            strcmp(parser->previous->value, "as") == 0) {
          if (parser_match(parser, TOKEN_IDENTIFIER)) {
            module_alias = (char *)malloc(strlen(parser->previous->value) + 1);
            strcpy(module_alias, parser->previous->value);
          }
        }

        // Skip semicolon if exists
        parser_match(parser, TOKEN_SEMICOLON);

        if (is_wildcard) {
          // Load all .rzs files from directory
          char *dir_path = module_path;
          
          // Resolve directory path
          char *resolved_dir = NULL;
          if (dir_path[0] == '/' || (dir_path[0] == '.' && dir_path[1] == '/')) {
            resolved_dir = (char *)malloc(strlen(dir_path) + 1);
            strcpy(resolved_dir, dir_path);
          } else if (parser && parser->script_dir) {
            // Relative to script directory
            char *script_dir_copy = (char *)malloc(strlen(parser->script_dir) + 1);
            strcpy(script_dir_copy, parser->script_dir);
            char *last_slash = strrchr(script_dir_copy, '/');
            if (last_slash) {
              *last_slash = '\0';
            }
            resolved_dir = (char *)malloc(strlen(script_dir_copy) + strlen(dir_path) + 10);
            sprintf(resolved_dir, "%s/%s", script_dir_copy, dir_path);
            free(script_dir_copy);
          } else {
            resolved_dir = (char *)malloc(strlen(dir_path) + 1);
            strcpy(resolved_dir, dir_path);
          }

          #if !PLATFORM_WINDOWS
          char *normalized_dir = realpath(resolved_dir, NULL);
          if (normalized_dir) {
            free(resolved_dir);
            resolved_dir = normalized_dir;
          }
          #endif

          int file_count = 0;
          char **files = list_rzs_files_in_dir(resolved_dir, &file_count);

          if (files) {
            for (int i = 0; i < file_count; i++) {
              // If selective loading, check if file is in the list
              if (selected_count > 0) {
                int should_load = 0;
                char *file_name = files[i];
                // Remove .rzs extension for comparison
                size_t name_len = strlen(file_name);
                if (name_len > 4) {
                  file_name[name_len - 4] = '\0';
                }
                for (int j = 0; j < selected_count; j++) {
                  if (strcmp(file_name, selected_modules[j]) == 0) {
                    should_load = 1;
                    break;
                  }
                }
                if (name_len > 4) {
                  file_name[name_len - 4] = '.';
                }
                if (!should_load) {
                  continue;
                }
              }

              // Build full path to file
              char *full_file_path = (char *)malloc(strlen(resolved_dir) + strlen(files[i]) + 10);
              sprintf(full_file_path, "%s/%s", resolved_dir, files[i]);
              
              char *module_source = read_file_content_internal(full_file_path);
              if (module_source) {
                Lexer *module_lexer = lexer_create(module_source);
                Parser *module_parser = parser_create_with_paths(
                    module_lexer, parser->script_dir, parser->interpreter_dir);
                parse_with_includes(module_parser, program);
                parser_destroy(module_parser);
                lexer_destroy(module_lexer);
                free(module_source);
              }
              free(full_file_path);
            }

            // Free file list
            for (int i = 0; i < file_count; i++) {
              free(files[i]);
            }
            free(files);
          }

          free(resolved_dir);
        } else {
          // Single module loading
        // If alias not specified, use name from path
        if (!module_alias) {
          module_alias = get_module_name_from_path(module_path);
        }

        // Read module file content (with search in multiple directories)
        char *module_source = read_file_content(parser, module_path);

        if (module_source) {
          // Create new lexer and parser for module
          Lexer *module_lexer = lexer_create(module_source);
          // Inherit paths from parent parser
          Parser *module_parser = parser_create_with_paths(
              module_lexer, parser->script_dir, parser->interpreter_dir);

          // Recursively parse module (can contain its own use statements)
          parse_with_includes(module_parser, program);

          // Clean up module resources
          parser_destroy(module_parser);
          lexer_destroy(module_lexer);
          free(module_source);
        } else {
          print_warning("Cannot load module file '%s'", module_path);
          }
        }

        // Free selected modules list
        if (selected_modules) {
          for (int i = 0; i < selected_count; i++) {
            free(selected_modules[i]);
          }
          free(selected_modules);
        }

        free(module_path);
        if (module_alias) {
          free(module_alias);
        }
      } else if (parser_match(parser, TOKEN_IDENTIFIER)) {
        // Built-in modules (std, gc) - simply skip
        parser_match(parser, TOKEN_SEMICOLON);
      } else {
        // Syntax error in use statement
        break;
      }
    } else {
      // Regular statement
      ASTNode *stmt = parser_declaration(parser);
      if (stmt) {
        ASTNode **new_stmts = (ASTNode **)realloc(
            program->program.statements,
            sizeof(ASTNode *) * (program->program.statement_count + 1));
        program->program.statements = new_stmts;
        program->program.statements[program->program.statement_count++] = stmt;
      } else {
        break;
      }
    }
  }
}

ASTNode *parser_parse(Parser *parser) {
  ASTNode *program = ast_node_create(AST_PROGRAM, NULL);
  program->program.statements = NULL;
  program->program.statement_count = 0;

  parse_with_includes(parser, program);

  return program;
}
