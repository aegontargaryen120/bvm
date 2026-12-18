#include "common.h"
#include "../main.h"
#include "./lexer.h"
#include "./parser.h"

#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

static const Token *current(Parser *p) {
  return &p->tokens[p->position];
}

static const Token *previous(Parser *p) {
  return &p->tokens[p->position - 1];
}

static bool check(Parser *p, TokenKind kind) {
  return current(p)->kind == kind;
}

static const Token *advance(Parser *p) {
  if (!check(p, TOK_EOF))
    p->position++;

  return previous(p);
}

static bool match(Parser *p, TokenKind kind) {
  if (!check(p, kind))
    return false;

  advance(p);
  return true;
}

static void error_at(Parser *p, const Token *token,
                     const char *message) {
  (void)p;

  fprintf(stderr,
          "%.*s:%llu:%llu: error: %s\n",
          (int)token->filename.size,
          token->filename.str,
          (unsigned long long)token->line,
          (unsigned long long)token->column,
          message);
}

static const Token *expect(Parser *p, TokenKind kind,
                           const char *message) {
  if (check(p, kind))
    return advance(p);

  error_at(p, current(p), message);
  p->had_error = true;
  return NULL;
}

static const Token *parser_expect(Parser *p, TokenKind kind,
                           const char *message) {
  if (check(p, kind))
    return advance(p);

  error_at(p, current(p), message);
  p->had_error = true;
  return NULL;
}

static bool emit(Parser *p, uint32_t instruction) {
  if (p->code_count >= p->code_capacity) {
    u64 capacity = p->code_capacity == 0
      ? 16
      : p->code_capacity * (u64)2;

    if (capacity > SIZE_MAX / sizeof(uint32_t))
      return false;

    uint32_t *code = realloc(
			     p->code,
			     capacity * sizeof(uint32_t)
			    );

    if (!code)
      return false;

    p->code = code;
    p->code_capacity = capacity;
  }

  p->code[p->code_count++] = instruction;
  return true;
}

#define EMIT(p, instruction)			\
  do {						\
    if (!emit((p), (instruction)))		\
      return false;				\
  } while (0)

static bool decode_string(
			  const Token *token,
			  u8 **output,
			  u64 *length
			 ) {
  if (token->lexeme.size < 2)
    return false;

  u64 capacity = token->lexeme.size;
  u8 *buffer = malloc(capacity);

  if (!buffer)
    return false;

  u64 size = 0;

  for (u64 i = 1; i < token->lexeme.size - 1; i++) {
    u8 c = token->lexeme.str[i];

    if (c == '\\') {
      if (++i >= token->lexeme.size - 1) {
        free(buffer);
        return false;
      }

      switch (token->lexeme.str[i]) {
      case 'n':  c = '\n'; break;
      case 't':  c = '\t'; break;
      case 'r':  c = '\r'; break;
      case '0':  c = '\0'; break;
      case '\\': c = '\\'; break;
      case '"':  c = '"'; break;

      default:
	free(buffer);
	return false;
      }
    }

    buffer[size++] = c;
  }

  *output = buffer;
  *length = size;

  return true;
}

static bool emit_string(Parser *p, const Token *token) {
  u8 *characters = NULL;
  u64 length = 0;

  if (!decode_string(token, &characters, &length)) {
    error_at(p, token, "Invalid string literal.");
    p->had_error = true;
    return false;
  }

  if (length == 0) {
    free(characters);
    error_at(p, token, "Empty strings are not supported yet.");
    p->had_error = true;
    return false;
  }

  /*
   * Address zero is reserved by the VM.
   * Ensure all characters fit in memory.
   */
  if ((u64)p->next_string_address + length > 65536) {
    free(characters);
    error_at(p, token, "String exceeds VM memory.");
    p->had_error = true;
    return false;
  }

  u16 address = p->next_string_address;

  /*
   * Use R0 for character data,
   * R1 for the memory address,
   * R2 for incrementing the address.
   */

  EMIT(p, ENCODE_I(OP_LDI, 1, address));
  EMIT(p, ENCODE_I(OP_LDI, 2, 1));

  for (u64 i = 0; i < length; i++) {
    EMIT(p, ENCODE_I(OP_LDI, 0, characters[i]));
    EMIT(p, ENCODE_R(OP_STORE, 0, 1, 0));

    if (i + 1 < length)
      EMIT(p, ENCODE_R(OP_ADD, 1, 1, 2));
  }

  EMIT(p, ENCODE_A(OP_PUSH, address));
  EMIT(p, ENCODE_A(OP_PUSH, length));
  EMIT(p, ENCODE_X(OP_PRNT));

  p->next_string_address += length;

  free(characters);
  return true;
}

static bool parse_print_statement(Parser *p) {
  /*
   * print '(' STRING ')' ';'
   */

  const Token *name = advance(p);

  if (name->lexeme.size != 5 ||
      memcmp(name->lexeme.str, "print", 5) != 0) {
    error_at(p, name, "Expected 'print'.");
    p->had_error = true;
    return false;
  }

  if (!parser_expect(p, TOK_LPAREN, "Expected '(' after 'print'."))
    return false;

  const Token *str = parser_expect(
			    p, TOK_STRING, "Expected a string literal."
			   );

  if (!str)
    return false;

  if (!parser_expect(p, TOK_RPAREN, "Expected ')' after string literal."))
    return false;

  if (!parser_expect(p, TOK_SEMICOLON, "Expected ';' after statement."))
    return false;

  return emit_string(p, str);
}

static bool parse_statement(Parser *p) {
  if (check(p, TOK_IDENTIFIER))
    return parse_print_statement(p);

  error_at(p, current(p), "Expected a statement.");
  p->had_error = true;

  return false;
}

static bool parse_program(Parser *p) {
  while (!check(p, TOK_EOF)) {
    if (!parse_statement(p))
      return false;
  }

  EMIT(p, ENCODE_X(OP_HALT));

  return !p->had_error;
}

bool parser_compile(
		    const Token *tokens,
		    u64 count,
		    uint32_t **output,
		    u64 *output_count
		   ) {
  if (!tokens || count == 0 || !output || !output_count)
    return false;

  Parser p = {
    .tokens = tokens,
    .count = count,
    .position = 0,

    .code = NULL,
    .code_count = 0,
    .code_capacity = 0,

    .next_string_address = 1,
    .had_error = false
  };

  bool success = parse_program(&p);

  if (!success) {
    free(p.code);
    return false;
  }

  *output = p.code;
  *output_count = p.code_count;

  return true;
}
