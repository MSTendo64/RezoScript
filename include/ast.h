#ifndef AST_H
#define AST_H

#include "token.h"

typedef enum {
  MODIFIER_NONE = 0,
  MODIFIER_PRIVATE = 1,
  MODIFIER_PUBLIC = 2,
  MODIFIER_STATIC = 4,
  MODIFIER_EXPORT = 8
} AccessModifier;

typedef enum {
  AST_PROGRAM,
  AST_FUNCTION_DECL,
  AST_VAR_DECL,
  AST_ASSIGN,
  AST_BINARY_OP,
  AST_UNARY_OP,
  AST_NUMBER,
  AST_STRING,
  AST_FSTRING,
  AST_IDENTIFIER,
  AST_CALL,
  AST_BLOCK,
  AST_IF,
  AST_WHILE,
  AST_FOR,
  AST_RETURN,
  AST_USE,
  AST_USELIB,
  AST_ARRAY_LITERAL,
  AST_ARRAY_ACCESS,
  AST_HASHMAP_LITERAL,
  AST_HASHMAP_ACCESS,
  AST_STRUCT_DECL,
  AST_STRUCT_INSTANCE,
  AST_CLASS_DECL,
  AST_MEMBER_ACCESS,
  AST_TRY,
  AST_CATCH,
  AST_FINALLY,
  AST_THROW,
  AST_ASYNC,
  AST_AWAIT,
  AST_SPAWN
} ASTNodeType;

typedef struct ASTNode ASTNode;

struct ASTNode {
  ASTNodeType type;
  Token *token;

  // For different node types
  union {
    // Function declaration
    struct {
      char *name;
      ASTNode **params;
      int param_count;
      ASTNode *body;
      AccessModifier modifiers;
    } function;

    // Variable declaration
    struct {
      char *name;
      ASTNode *value;
      AccessModifier modifiers;
    } var_decl;

    // Assignment
    struct {
      char *name;
      ASTNode *value;
      ASTNode *array_access; // For array element assignment: arr[0] = value
    } assign;

    // Binary operation
    struct {
      ASTNode *left;
      ASTNode *right;
      RzTokenType op;
    } binary;

    // Unary operation
    struct {
      ASTNode *operand;
      RzTokenType op;
    } unary;

    // Literal
    struct {
      double number_value;
      char *string_value;
      char *identifier_value;
    } literal;

    // Function call
    struct {
      char *name;
      ASTNode **args;
      int arg_count;
    } call;

    // Block
    struct {
      ASTNode **statements;
      int statement_count;
    } block;

    // Control flow
    struct {
      ASTNode *condition;
      ASTNode *then_branch;
      ASTNode *else_branch;
    } if_stmt;

    struct {
      ASTNode *condition;
      ASTNode *body;
    } while_stmt;

    struct {
      ASTNode *init;
      ASTNode *condition;
      ASTNode *increment;
      ASTNode *body;
    } for_stmt;

    // Return
    struct {
      ASTNode *value;
    } return_stmt;

    // Use statement
    struct {
      char *module_path; // Path to module file (for example, "moduleB.rzs")
      char *module_name; // Module name for backward compatibility
    } use_stmt;

    // Uselib statement
    struct {
      char *lib_path; // Path to library (for example, "tests/libs/libraylib.so")
      char *alias; // Variable name for library (can be NULL)
    } uselib_stmt;

    // Program
    struct {
      ASTNode **statements;
      int statement_count;
    } program;

    // Array literal
    struct {
      ASTNode **elements;
      int element_count;
    } array_literal;

    // Array access
    struct {
      ASTNode *array;
      ASTNode *index;
    } array_access;

    // Hashmap literal: {key1: value1, key2: value2}
    struct {
      char **keys;      // Keys (strings)
      ASTNode **values; // Values (expressions)
      int pair_count;
    } hashmap_literal;

    // Hashmap access: map[key]
    struct {
      ASTNode *hashmap;
      ASTNode *key; // Key (can be string or expression)
    } hashmap_access;

    // Struct declaration
    struct {
      char *name;
      char **field_names;
      int field_count;
    } struct_decl;

    // Struct instance
    struct {
      char *struct_name;
      char **field_names;
      ASTNode **field_values;
      int field_count;
    } struct_instance;

    // Class declaration
    struct {
      char *name;
      ASTNode **methods; // Class methods (AST_FUNCTION_DECL)
      int method_count;
      ASTNode *constructor; // Constructor (AST_FUNCTION_DECL or NULL)
      char **field_names; // Class fields
      int field_count;
    } class_decl;

    // Member access
    struct {
      ASTNode *object;
      char *member_name;
    } member_access;

    // Try-catch-finally
    struct {
      ASTNode *try_block;
      ASTNode *catch_block;
      char *catch_var_name;
      ASTNode *finally_block;
    } try_stmt;

    // Throw
    struct {
      ASTNode *exception;
      char *exception_type;
    } throw_stmt;

    // Async function
    struct {
      ASTNode *function; // The function to make async
    } async_stmt;

    // Await expression
    struct {
      ASTNode *expression; // The async expression to await
    } await_stmt;

    // Spawn thread
    struct {
      ASTNode *function_call; // Function call to execute in thread
    } spawn_stmt;
  };
};

ASTNode *ast_node_create(ASTNodeType type, Token *token);
void ast_node_destroy(ASTNode *node);

#endif
