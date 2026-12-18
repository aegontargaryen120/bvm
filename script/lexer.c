#include "common.h"
#include "lexer.h"

#include <stdlib.h>

static u8 peek(Lexer *l) {
  if (l->position >= l->source.size)
    return '\0';

  return l->source.str[l->position];
}

/* static u8 peek_next(Lexer *l) { */
/*   if (l->position + 1 >= l->source.size) */
/*     return '\0'; */

/*   return l->source.str[l->position + 1]; */
/* } */

static u8 advance(Lexer *l) {
  u8 c = peek(l);

  if (l->position < l->source.size) {
    l->position++;

    if (c == '\n') {
      l->line++;
      l->column = 1;
    } else {
      l->column++;
    }
  }

  return c;
}

static int is_at_end(Lexer *l) {
  return l->position >= l->source.size;
}

static int is_alpha(u8 c) {
  return (c >= 'a' && c <= 'z') ||
    (c >= 'A' && c <= 'Z') ||
    c == '_';
}

static int is_digit(u8 c) {
  return c >= '0' && c <= '9';
}

static int is_alnum(u8 c) {
  return is_alpha(c) || is_digit(c);
}

static string slice(string source, u64 start, u64 end) {
  return (string) {
    .str = source.str + start,
    .size = end - start
  };
}

static Token make_token(
			Lexer *l,
			TokenKind kind,
			u64 start,
			u64 line,
			u64 column
		       ) {
  return (Token) {
    .kind = kind,
    .lexeme = slice(l->source, start, l->position),
    .filename = l->filename,
    .line = line,
    .column = column
  };
}

static Token make_error(
			Lexer *l,
			u64 start,
			u64 line,
			u64 column
		       ) {
  return make_token(l, TOK_ERROR, start, line, column);
}

static void skip_whitespace(Lexer *l) {
  while (!is_at_end(l)) {
    u8 c = peek(l);

    if (c == ' ' || c == '\r' ||
        c == '\t' || c == '\n') {
      advance(l);
    } else {
      break;
    }
  }
}

/* ============================================================
 * Token scanners
 * ============================================================ */

static Token scan_identifier(
			     Lexer *l,
			     u64 start,
			     u64 line,
			     u64 column
			    ) {
  while (is_alnum(peek(l)))
    advance(l);

  return make_token(l, TOK_IDENTIFIER, start, line, column);
}

static Token scan_integer(
			  Lexer *l,
			  u64 start,
			  u64 line,
			  u64 column
			 ) {
  while (is_digit(peek(l)))
    advance(l);

  return make_token(l, TOK_INTEGER, start, line, column);
}

static Token scan_string(
			 Lexer *l,
			 u64 start,
			 u64 line,
			 u64 column
			) {
  while (!is_at_end(l) && peek(l) != '"') {
    if (peek(l) == '\n') {
      return make_error(l, start, line, column);
    }

    if (peek(l) == '\\') {
      advance(l);

      if (is_at_end(l))
        return make_error(l, start, line, column);

      advance(l);
    } else {
      advance(l);
    }
  }

  if (is_at_end(l))
    return make_error(l, start, line, column);

  advance(l); /* Closing quote. */

  return make_token(l, TOK_STRING, start, line, column);
}

/* ============================================================
 * Operators and delimiters
 * ============================================================ */

static Token scan_operator(
			   Lexer *l,
			   u64 start,
			   u64 line,
			   u64 column
			  ) {
  u8 c = advance(l);

  switch (c) {
  case '+': return make_token(l, TOK_PLUS, start, line, column);
  case '-': return make_token(l, TOK_MINUS, start, line, column);
  case '*': return make_token(l, TOK_STAR, start, line, column);
  case '/': return make_token(l, TOK_SLASH, start, line, column);
  case '%': return make_token(l, TOK_PERCENT, start, line, column);

  case '=':
    if (peek(l) == '=') {
      advance(l);
      return make_token(l, TOK_EQUAL_EQUAL, start, line, column);
    }
    return make_token(l, TOK_EQUAL, start, line, column);

  case '!':
    if (peek(l) == '=') {
      advance(l);
      return make_token(l, TOK_BANG_EQUAL, start, line, column);
    }
    return make_error(l, start, line, column);

  case '<':
    if (peek(l) == '=') {
      advance(l);
      return make_token(l, TOK_LESS_EQUAL, start, line, column);
    }
    return make_token(l, TOK_LESS, start, line, column);

  case '>':
    if (peek(l) == '=') {
      advance(l);
      return make_token(l, TOK_GREATER_EQUAL, start, line, column);
    }
    return make_token(l, TOK_GREATER, start, line, column);

  case '(':
    return make_token(l, TOK_LPAREN, start, line, column);
  case ')':
    return make_token(l, TOK_RPAREN, start, line, column);
  case '{':
    return make_token(l, TOK_LBRACE, start, line, column);
  case '}':
    return make_token(l, TOK_RBRACE, start, line, column);
  case ',':
    return make_token(l, TOK_COMMA, start, line, column);
  case ';':
    return make_token(l, TOK_SEMICOLON, start, line, column);

  default:
    return make_error(l, start, line, column);
  }
}

/* ============================================================
 * Public implementation
 * ============================================================ */

void lexer_init(Lexer *l, string filename, string source) {
  *l = (Lexer) {
    .source = source,
    .filename = filename,
    .position = 0,
    .line = 1,
    .column = 1
  };
}

Token lexer_next(Lexer *l) {
  skip_whitespace(l);

  u64 start = l->position;
  u64 line = l->line;
  u64 column = l->column;

  if (is_at_end(l))
    return make_token(l, TOK_EOF, start, line, column);

  u8 c = peek(l);

  if (is_alpha(c))
    return scan_identifier(l, start, line, column);

  if (is_digit(c))
    return scan_integer(l, start, line, column);

  if (c == '"') {
    advance(l);
    return scan_string(l, start, line, column);
  }

  return scan_operator(l, start, line, column);
}

Token *lexer_scan(Lexer *l, u64 *count) {
  if (!count)
    return NULL;

  u64 capacity = 16;
  u64 size = 0;

  Token *tokens = malloc(capacity * sizeof(Token));

  if (!tokens)
    return NULL;

  for (;;) {
    Token t = lexer_next(l);

    if (size == capacity) {
      capacity *= 2;

      Token *new_tokens = realloc(
				  tokens, capacity * sizeof(Token)
				 );

      if (!new_tokens) {
        free(tokens);
        return NULL;
      }

      tokens = new_tokens;
    }

    tokens[size++] = t;

    if (t.kind == TOK_EOF || t.kind == TOK_ERROR)
      break;
  }

  *count = size;
  return tokens;
}

void lexer_free(Token *tokens) {
  free(tokens);
}

/* ============================================================
 * Token names
 * ============================================================ */

#define TOKEN_NAME(name)			\
  (string) { (u8 *)name, sizeof(name) - 1 }

string token_kind_name(TokenKind kind) {
  switch (kind) {
  case TOK_EOF:          return TOKEN_NAME("EOF");
  case TOK_ERROR:        return TOKEN_NAME("ERROR");

  case TOK_IDENTIFIER:   return TOKEN_NAME("IDENTIFIER");
  case TOK_INTEGER:      return TOKEN_NAME("INTEGER");
  case TOK_STRING:       return TOKEN_NAME("STRING");

  case TOK_PLUS:         return TOKEN_NAME("PLUS");
  case TOK_MINUS:        return TOKEN_NAME("MINUS");
  case TOK_STAR:         return TOKEN_NAME("STAR");
  case TOK_SLASH:        return TOKEN_NAME("SLASH");
  case TOK_PERCENT:      return TOKEN_NAME("PERCENT");

  case TOK_EQUAL:        return TOKEN_NAME("EQUAL");
  case TOK_EQUAL_EQUAL:  return TOKEN_NAME("EQUAL_EQUAL");
  case TOK_BANG_EQUAL:   return TOKEN_NAME("BANG_EQUAL");

  case TOK_LESS:         return TOKEN_NAME("LESS");
  case TOK_GREATER:      return TOKEN_NAME("GREATER");
  case TOK_LESS_EQUAL:   return TOKEN_NAME("LESS_EQUAL");
  case TOK_GREATER_EQUAL:return TOKEN_NAME("GREATER_EQUAL");

  case TOK_LPAREN:       return TOKEN_NAME("LPAREN");
  case TOK_RPAREN:       return TOKEN_NAME("RPAREN");
  case TOK_LBRACE:       return TOKEN_NAME("LBRACE");
  case TOK_RBRACE:       return TOKEN_NAME("RBRACE");
  case TOK_COMMA:        return TOKEN_NAME("COMMA");
  case TOK_SEMICOLON:    return TOKEN_NAME("SEMICOLON");

  default:               return TOKEN_NAME("UNKNOWN");
  }
}

#undef TOKEN_NAME
