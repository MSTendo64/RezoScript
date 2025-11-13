#include "../include/ast.h"
#include <stdlib.h>
#include <string.h>

ASTNode *ast_node_create(ASTNodeType type, Token *token) {
  ASTNode *node = (ASTNode *)calloc(1, sizeof(ASTNode));
  node->type = type;
  node->token = token;
  // Initialize modifiers by default
  if (type == AST_FUNCTION_DECL) {
    node->function.modifiers = MODIFIER_PUBLIC;
  } else if (type == AST_VAR_DECL) {
    node->var_decl.modifiers = MODIFIER_PUBLIC;
  }
  return node;
}

void ast_node_destroy(ASTNode *node) {
  if (!node)
    return;

  switch (node->type) {
  case AST_FUNCTION_DECL:
    if (node->function.name)
      free(node->function.name);
    if (node->function.params) {
      for (int i = 0; i < node->function.param_count; i++) {
        ast_node_destroy(node->function.params[i]);
      }
      free(node->function.params);
    }
    if (node->function.body)
      ast_node_destroy(node->function.body);
    break;

  case AST_VAR_DECL:
    if (node->var_decl.name)
      free(node->var_decl.name);
    if (node->var_decl.value)
      ast_node_destroy(node->var_decl.value);
    break;

  case AST_ASSIGN:
    if (node->assign.name)
      free(node->assign.name);
    if (node->assign.value)
      ast_node_destroy(node->assign.value);
    if (node->assign.array_access)
      ast_node_destroy(node->assign.array_access);
    break;

  case AST_BINARY_OP:
    if (node->binary.left)
      ast_node_destroy(node->binary.left);
    if (node->binary.right)
      ast_node_destroy(node->binary.right);
    break;

  case AST_UNARY_OP:
    if (node->unary.operand)
      ast_node_destroy(node->unary.operand);
    break;

  case AST_STRING:
  case AST_FSTRING:
    if (node->literal.string_value)
      free(node->literal.string_value);
    break;

  case AST_IDENTIFIER:
    if (node->literal.identifier_value)
      free(node->literal.identifier_value);
    break;

  case AST_CALL:
    if (node->call.name)
      free(node->call.name);
    if (node->call.args) {
      for (int i = 0; i < node->call.arg_count; i++) {
        ast_node_destroy(node->call.args[i]);
      }
      free(node->call.args);
    }
    break;

  case AST_BLOCK:
    if (node->block.statements) {
      for (int i = 0; i < node->block.statement_count; i++) {
        ast_node_destroy(node->block.statements[i]);
      }
      free(node->block.statements);
    }
    break;

  case AST_IF:
    if (node->if_stmt.condition)
      ast_node_destroy(node->if_stmt.condition);
    if (node->if_stmt.then_branch)
      ast_node_destroy(node->if_stmt.then_branch);
    if (node->if_stmt.else_branch)
      ast_node_destroy(node->if_stmt.else_branch);
    break;

  case AST_WHILE:
    if (node->while_stmt.condition)
      ast_node_destroy(node->while_stmt.condition);
    if (node->while_stmt.body)
      ast_node_destroy(node->while_stmt.body);
    break;

  case AST_FOR:
    if (node->for_stmt.init)
      ast_node_destroy(node->for_stmt.init);
    if (node->for_stmt.condition)
      ast_node_destroy(node->for_stmt.condition);
    if (node->for_stmt.increment)
      ast_node_destroy(node->for_stmt.increment);
    if (node->for_stmt.body)
      ast_node_destroy(node->for_stmt.body);
    break;

  case AST_RETURN:
    if (node->return_stmt.value)
      ast_node_destroy(node->return_stmt.value);
    break;

  case AST_USE:
    if (node->use_stmt.module_name)
      free(node->use_stmt.module_name);
    if (node->use_stmt.module_path)
      free(node->use_stmt.module_path);
    break;

  case AST_USELIB:
    if (node->uselib_stmt.lib_path)
      free(node->uselib_stmt.lib_path);
    break;

  case AST_PROGRAM:
    if (node->program.statements) {
      for (int i = 0; i < node->program.statement_count; i++) {
        ast_node_destroy(node->program.statements[i]);
      }
      free(node->program.statements);
    }
    break;

  case AST_ARRAY_LITERAL:
    if (node->array_literal.elements) {
      for (int i = 0; i < node->array_literal.element_count; i++) {
        ast_node_destroy(node->array_literal.elements[i]);
      }
      free(node->array_literal.elements);
    }
    break;

  case AST_ARRAY_ACCESS:
    if (node->array_access.array)
      ast_node_destroy(node->array_access.array);
    if (node->array_access.index)
      ast_node_destroy(node->array_access.index);
    break;

  case AST_HASHMAP_LITERAL:
    if (node->hashmap_literal.keys) {
      for (int i = 0; i < node->hashmap_literal.pair_count; i++) {
        if (node->hashmap_literal.keys[i])
          free(node->hashmap_literal.keys[i]);
      }
      free(node->hashmap_literal.keys);
    }
    if (node->hashmap_literal.values) {
      for (int i = 0; i < node->hashmap_literal.pair_count; i++) {
        ast_node_destroy(node->hashmap_literal.values[i]);
      }
      free(node->hashmap_literal.values);
    }
    break;

  case AST_HASHMAP_ACCESS:
    if (node->hashmap_access.hashmap)
      ast_node_destroy(node->hashmap_access.hashmap);
    if (node->hashmap_access.key)
      ast_node_destroy(node->hashmap_access.key);
    break;

  case AST_STRUCT_DECL:
    if (node->struct_decl.name)
      free(node->struct_decl.name);
    if (node->struct_decl.field_names) {
      for (int i = 0; i < node->struct_decl.field_count; i++) {
        if (node->struct_decl.field_names[i])
          free(node->struct_decl.field_names[i]);
      }
      free(node->struct_decl.field_names);
    }
    break;

  case AST_CLASS_DECL:
    if (node->class_decl.name)
      free(node->class_decl.name);
    if (node->class_decl.methods) {
      for (int i = 0; i < node->class_decl.method_count; i++) {
        ast_node_destroy(node->class_decl.methods[i]);
      }
      free(node->class_decl.methods);
    }
    if (node->class_decl.constructor)
      ast_node_destroy(node->class_decl.constructor);
    if (node->class_decl.field_names) {
      for (int i = 0; i < node->class_decl.field_count; i++) {
        if (node->class_decl.field_names[i])
          free(node->class_decl.field_names[i]);
      }
      free(node->class_decl.field_names);
    }
    break;

  case AST_STRUCT_INSTANCE:
    if (node->struct_instance.struct_name)
      free(node->struct_instance.struct_name);
    if (node->struct_instance.field_names) {
      for (int i = 0; i < node->struct_instance.field_count; i++) {
        if (node->struct_instance.field_names[i])
          free(node->struct_instance.field_names[i]);
      }
      free(node->struct_instance.field_names);
    }
    if (node->struct_instance.field_values) {
      for (int i = 0; i < node->struct_instance.field_count; i++) {
        if (node->struct_instance.field_values[i])
          ast_node_destroy(node->struct_instance.field_values[i]);
      }
      free(node->struct_instance.field_values);
    }
    break;

  case AST_MEMBER_ACCESS:
    if (node->member_access.object)
      ast_node_destroy(node->member_access.object);
    if (node->member_access.member_name)
      free(node->member_access.member_name);
    break;

  case AST_TRY:
    if (node->try_stmt.try_block)
      ast_node_destroy(node->try_stmt.try_block);
    if (node->try_stmt.catch_block)
      ast_node_destroy(node->try_stmt.catch_block);
    if (node->try_stmt.finally_block)
      ast_node_destroy(node->try_stmt.finally_block);
    if (node->try_stmt.catch_var_name)
      free(node->try_stmt.catch_var_name);
    break;

  case AST_THROW:
    if (node->throw_stmt.exception)
      ast_node_destroy(node->throw_stmt.exception);
    if (node->throw_stmt.exception_type)
      free(node->throw_stmt.exception_type);
    break;

  case AST_AWAIT:
    if (node->await_stmt.expression)
      ast_node_destroy(node->await_stmt.expression);
    break;

  case AST_SPAWN:
    if (node->spawn_stmt.function_call)
      ast_node_destroy(node->spawn_stmt.function_call);
    break;

  default:
    break;
  }

  free(node);
}
