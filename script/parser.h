#ifndef PARSER_H_
#define PARSER_H_

#include <stdbool.h>

typedef struct {
  const Token* tokens;
  u64 count, position;

  u32* code;
  u64 code_count;
  u64 code_capacity;

  u16 next_string_address;

  bool had_error;
} Parser;

bool parser_compile(const Token* tokens, u64 count, u32** output, u64* output_count);

#endif /* PARSER_H_ */
