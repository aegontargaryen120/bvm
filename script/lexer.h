#ifndef LEXER_H_
#define LEXER_H_

typedef enum {
  TOK_EOF,
  TOK_ERROR,

  TOK_IDENTIFIER,
  TOK_INTEGER,
  TOK_STRING,

  /* Arithmetic */
  TOK_PLUS,
  TOK_MINUS,
  TOK_STAR,
  TOK_SLASH,
  TOK_PERCENT,

  /* Equality */
  TOK_EQUAL,
  TOK_EQUAL_EQUAL,
  TOK_BANG_EQUAL,

  /* Comparison */
  TOK_LESS,
  TOK_GREATER,
  TOK_LESS_EQUAL,
  TOK_GREATER_EQUAL,

  /* Delimiters */
  TOK_LPAREN,
  TOK_RPAREN,
  TOK_LBRACE,
  TOK_RBRACE,
  TOK_COMMA,
  TOK_SEMICOLON,
} TokenKind;

typedef struct {
  TokenKind kind;
  string lexeme;
  string filename;

  u64 line;
  u64 column;
} Token;

typedef struct {
  string source;
  string filename;

  u64 position;
  u64 line;
  u64 column;
} Lexer;

/* Initialise a lexer. */
void lexer_init(Lexer *l, string filename, string source);

/* Scan the next token. */
Token lexer_next(Lexer *l);

/* Scan the entire source. */
Token *lexer_scan(Lexer *l, u64 *count);

/* Free a token array. */
void lexer_free(Token *tokens);

/* Get a token kind's name. */
string token_kind_name(TokenKind kind);

#endif /* LEXER_H) */
