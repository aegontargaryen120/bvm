#include "./common.h"
#include "./lexer.h"
#include "./parser.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

string read_file(const char* path) {
  if (!path || *path == '\0') {
    fprintf(stderr, "Invalid path: '%s'.\n", (path == NULL) ? "(null)" : path);
    abort();
  }

  FILE* f = fopen(path, "rb");
  if (!f) {
    fprintf(stderr, "Could not open file: '%s'.\n", path);
    abort();
  }

  if (fseek(f, 0, SEEK_END) != 0) {
    fprintf(stderr, "Could not seek to end of file: '%s'.\n", path);
    fclose(f);
    abort();
  }

  long size = ftell(f);
  if (size < 0) {
    fprintf(stderr, "Could not tell the size of file: '%s', or file has invalid size.\n", path);
    fclose(f);
    abort();
  }

  if (fseek(f, 0, SEEK_SET) != 0) {
    fprintf(stderr, "Could not rewind cursor of file: '%s'.\n", path);
    fclose(f);
    abort();
  }

  char* buffer = (char*)malloc((u64)size);
  if (!buffer) {
    fprintf(stderr, "Could not allocate memory for buffer of size %llu bytes.\n", (u64)size);
    fclose(f);
    abort();
  }

  u64 read = fread(buffer, 1, (u64)size, f);
  if (read != (u64)size) {
    fprintf(stderr, "Could only read %llu/%llu bytes.\n", read, (u64)size);
    fclose(f);
    free(buffer);
    abort();
  }

  if (fclose(f) != 0) {
    fprintf(stderr, "Could not close file: '%s'.\n", path);
    abort();
  }
  
  string str = {
    (u8*)buffer, (u64)size
  };
  return str;
}

#define STR(s) ((string) { (u8 *)(s), sizeof(s) - 1 })

int main(int argc, char** argv) {
  if (argc != 3) {
    fprintf(stderr, "Usage: %s [input.bsc] [output.bin]\n", argv[0]);
    return 1;
  }
  
  string source = read_file(argv[1]);
  Lexer lexer;
  lexer_init(&lexer, STR("main.src"), source);

  u64 token_count;
  Token *tokens = lexer_scan(&lexer, &token_count);

  if (!tokens)
    return 1;

  u32 *output = NULL;
  u64 output_count;
  
  if (!parser_compile(tokens, token_count, &output, &output_count))
    return 1;
 
  FILE* f = fopen(argv[2], "wb");
  if (!f) return 1;

  fwrite(output, sizeof(u32), output_count, f);
  
  fclose(f);  
  lexer_free(tokens);
  return 0;
}
