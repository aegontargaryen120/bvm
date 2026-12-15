#include "main.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

/* ---------------------------------------------------------
 * Dynamic instruction buffer
 * --------------------------------------------------------- */

static bool emit(
		 uint32_t **program,
		 size_t *count,
		 size_t *capacity,
		 uint32_t instruction
		) {
  if (*count == *capacity) {
    size_t new_capacity = *capacity ? *capacity * 2 : 64;

    if (new_capacity < *capacity ||
	new_capacity > SIZE_MAX / sizeof(uint32_t)) {
      return false;
    }

    uint32_t *new_program = realloc(*program,
                                    new_capacity * sizeof(uint32_t));

    if (!new_program)
      return false;

    *program = new_program;
    *capacity = new_capacity;
  }

  (*program)[(*count)++] = instruction;
  return true;
}

/* ---------------------------------------------------------
 * Parsing helpers
 * --------------------------------------------------------- */

static char *skip_whitespace(char *text) {
  while (*text && isspace((unsigned char)*text))
    text++;

  return text;
}

static bool parse_register(const char *text, uint8_t *reg) {
  if (!text || text[0] != '$' ||
      !isdigit((unsigned char)text[1])) {
    return false;
  }

  errno = 0;

  char *end;
  long value = strtol(text + 1, &end, 10);

  if (errno != 0 || *end != '\0')
    return false;

  if (value < 0 || value >= R_COUNT)
    return false;

  *reg = (uint8_t)value;
  return true;
}

static bool parse_immediate(const char *text, uint16_t *imm) {
  if (!text)
    return false;

  int base = 10;

  if (text[0] == '0' &&
      (text[1] == 'x' || text[1] == 'X')) {
    base = 16;
  }

  errno = 0;

  char *end;
  long value = strtol(text, &end, base);

  if (errno != 0 || end == text || *end != '\0')
    return false;

  if (value < 0 || value > UINT16_MAX)
    return false;

  *imm = (uint16_t)value;
  return true;
}

/*
 * Parse comma-separated operands.
 *
 * Examples:
 *   $0
 *   $0, 65
 *   $0, $1, $2
 *
 * Whitespace around commas is allowed.
 */

static bool parse_operands(
			   char *text,
			   char **operands,
			   size_t max_operands,
			   size_t *operand_count
			  ) {
  *operand_count = 0;
  text = skip_whitespace(text);

  if (*text == '\0')
    return true;

  for (;;) {
    text = skip_whitespace(text);

    if (*text == '\0')
      return true;

    if (*operand_count >= max_operands)
      return false;

    char *start = text;

    while (*text &&
	   *text != ',' &&
	   !isspace((unsigned char)*text)) {
      text++;
    }

    if (text == start)
      return false;

    char delimiter = *text;

    if (delimiter != '\0')
      *text++ = '\0';

    operands[(*operand_count)++] = start;

    text = skip_whitespace(text);

    if (delimiter == ',') {
      if (*text == '\0')
	return false;

      continue;
    }

    if (*text == '\0')
      return true;

    if (*text != ',')
      return false;

    text++;
    text = skip_whitespace(text);

    if (*text == '\0')
      return false;
  }
}

/* ---------------------------------------------------------
 * Instruction lookup
 * --------------------------------------------------------- */

static bool get_binary_opcode(
			      const char *mnemonic,
			      uint8_t *opcode
			     ) {
  if (strcmp(mnemonic, "ADD") == 0)
    *opcode = OP_ADD;
  else if (strcmp(mnemonic, "SUB") == 0)
    *opcode = OP_SUB;
  else if (strcmp(mnemonic, "MUL") == 0)
    *opcode = OP_MUL;
  else if (strcmp(mnemonic, "DIV") == 0)
    *opcode = OP_DIV;
  else if (strcmp(mnemonic, "MOD") == 0)
    *opcode = OP_MOD;
  else
    return false;

  return true;
}

static bool error(size_t line, const char *message) {
  fprintf(stderr, "Line %zu: %s\n", line, message);
  return false;
}

/* ---------------------------------------------------------
 * Assemble one source line
 * --------------------------------------------------------- */

static bool assemble_line(
			  char *line,
			  size_t line_number,
			  uint32_t **program,
			  size_t *count,
			  size_t *capacity
			 ) {
  /* Strip comments.
     This handles both ';' and ';;'. */

  char *comment = strchr(line, ';');

  if (comment)
    *comment = '\0';

  char *cursor = skip_whitespace(line);

  /* Ignore empty lines and comment-only lines. */

  if (*cursor == '\0')
    return true;

  /* Extract the mnemonic. */

  char *mnemonic = cursor;

  while (*cursor &&
	 !isspace((unsigned char)*cursor)) {
    cursor++;
  }

  if (*cursor)
    *cursor++ = '\0';

  cursor = skip_whitespace(cursor);

  /* Normalise the mnemonic to uppercase. */

  for (char *p = mnemonic; *p; p++) {
    *p = (char)toupper((unsigned char)*p);
  }

  /* Parse operands. */

  char *operands[3];
  size_t operand_count = 0;

  if (!parse_operands(
		      cursor,
		      operands,
		      3,
		      &operand_count
		     )) {
    return error(
		 line_number,
		 "Malformed operand list. Expected comma-separated operands."
		);
  }

  uint32_t instruction = 0;

  uint8_t rd, rs1, rs2, opcode;
  uint16_t imm;

  /* -----------------------------------------------------
   * I-type: LDI rd, imm
   * ----------------------------------------------------- */

  if (strcmp(mnemonic, "LDI") == 0) {
    if (operand_count != 2)
      return error(line_number, "Expected: LDI $rd, immediate");

    if (!parse_register(operands[0], &rd))
      return error(line_number, "Invalid destination register.");

    if (!parse_immediate(operands[1], &imm))
      return error(line_number, "Invalid immediate (expected 0-65535).");

    instruction = ENCODE_I(OP_LDI, rd, imm);
  }

  /* -----------------------------------------------------
   * R-type: MOV rd, rs1
   * ----------------------------------------------------- */

  else if (strcmp(mnemonic, "MOV") == 0) {
    if (operand_count != 2)
      return error(line_number, "Expected: MOV $rd, $rs1");

    if (!parse_register(operands[0], &rd))
      return error(line_number, "Invalid destination register.");

    if (!parse_register(operands[1], &rs1))
      return error(line_number, "Invalid source register.");

    instruction = ENCODE_R(OP_MOV, rd, rs1, 0);
  }

  /* -----------------------------------------------------
   * R-type: ADD/SUB/MUL/DIV/MOD rd, rs1, rs2
   * ----------------------------------------------------- */

  else if (get_binary_opcode(mnemonic, &opcode)) {
    if (operand_count != 3)
      return error(line_number, "Expected: OP $rd, $rs1, $rs2");

    if (!parse_register(operands[0], &rd))
      return error(line_number, "Invalid destination register.");

    if (!parse_register(operands[1], &rs1))
      return error(line_number, "Invalid first source register.");

    if (!parse_register(operands[2], &rs2))
      return error(line_number, "Invalid second source register.");

    instruction = ENCODE_R(opcode, rd, rs1, rs2);
  }

  /* -----------------------------------------------------
   * R-type: OUT rd / PRNT rd
   * ----------------------------------------------------- */

  else if (strcmp(mnemonic, "OUT") == 0 ||
	   strcmp(mnemonic, "PRNT") == 0) {
    if (operand_count != 1)
      return error(line_number, "Expected: OUT $rd or PRNT $rd");

    if (!parse_register(operands[0], &rd))
      return error(line_number, "Invalid register.");

    if (strcmp(mnemonic, "OUT") == 0)
      instruction = ENCODE_R(OP_OUT, rd, 0, 0);
    else
      instruction = ENCODE_R(OP_PRNT, rd, 0, 0);
  }

  /* -----------------------------------------------------
   * X-type: TRAP / NOP / HALT
   * ----------------------------------------------------- */

  else if (strcmp(mnemonic, "TRAP") == 0 ||
	   strcmp(mnemonic, "NOP") == 0 ||
	   strcmp(mnemonic, "HALT") == 0) {
    if (operand_count != 0)
      return error(line_number, "Instruction takes no operands.");

    if (strcmp(mnemonic, "TRAP") == 0)
      instruction = ENCODE_X(OP_TRAP);
    else if (strcmp(mnemonic, "NOP") == 0)
      instruction = ENCODE_X(OP_NOP);
    else
      instruction = ENCODE_X(OP_HALT);
  }

  /* -----------------------------------------------------
   * Unknown instruction
   * ----------------------------------------------------- */

  else {
    fprintf(
            stderr,
            "Line %zu: Unknown instruction '%s'.\n",
            line_number,
            mnemonic
	   );

    return false;
  }

  /* Add the encoded instruction to the program. */

  if (!emit(program, count, capacity, instruction)) {
    return error(line_number, "Out of memory while generating bytecode.");
  }

  return true;
}


typedef enum {
  LINE_ERROR = -1,
  LINE_EOF = 0,
  LINE_OK = 1
} LineStatus;

static LineStatus read_line(
			    FILE *input,
			    char **buffer,
			    size_t *capacity
			   ) {
  size_t length = 0;
  int ch;

  if (*buffer == NULL) {
    *capacity = 128;
    *buffer = malloc(*capacity);

    if (!*buffer) {
      *capacity = 0;
      return LINE_ERROR;
    }
  }

  while ((ch = fgetc(input)) != EOF && ch != '\n') {
    /* Reserve space for the character and null terminator. */

    if (length + 1 >= *capacity) {
      if (*capacity > SIZE_MAX / 2)
	return LINE_ERROR;

      size_t new_capacity = *capacity * 2;

      char *new_buffer = realloc(
				 *buffer,
				 new_capacity
				);

      if (!new_buffer)
	return LINE_ERROR;

      *buffer = new_buffer;
      *capacity = new_capacity;
    }

    (*buffer)[length++] = (char)ch;
  }

  if (ch == EOF) {
    if (ferror(input))
      return LINE_ERROR;

    if (length == 0)
      return LINE_EOF;
  }

  (*buffer)[length] = '\0';

  return LINE_OK;
}

/* ---------------------------------------------------------
 * Main assembler entry point
 * --------------------------------------------------------- */

int main(int argc, char **argv) {
  if (argc != 3) {
    fprintf(
            stderr,
            "Usage: %s <input.asm> <output.bin>\n",
            argv[0]
	   );

    return EXIT_FAILURE;
  }

  /* Open assembly source. */

  FILE *input = fopen(argv[1], "r");

  if (!input) {
    perror(argv[1]);
    return EXIT_FAILURE;
  }

  uint32_t *program = NULL;

  size_t program_count = 0;
  size_t program_capacity = 0;

  char *line = NULL;
  size_t line_capacity = 0;
  size_t line_number = 0;

  bool success = true;
  ssize_t length;

  /* Read and assemble source lines. */

  while ((length = getline(
			   &line,
			   &line_capacity,
			   input
			  )) != -1) {
    (void)length;
    line_number++;

    if (!assemble_line(
		       line,
		       line_number,
		       &program,
		       &program_count,
		       &program_capacity
		      )) {
      success = false;
      break;
    }
  }

  if (ferror(input)) {
    perror("Error reading source file");
    success = false;
  }

  free(line);

  if (fclose(input) != 0) {
    perror("Error closing source file");
    success = false;
  }

  if (!success) {
    free(program);
    return EXIT_FAILURE;
  }

  /* Open binary output. */

  FILE *output = fopen(argv[2], "wb");

  if (!output) {
    perror(argv[2]);
    free(program);
    return EXIT_FAILURE;
  }

  /* Write assembled instructions. */

  size_t written = 0;

  if (program_count > 0) {
    written = fwrite(
		     program,
		     sizeof(uint32_t),
		     program_count,
		     output
		    );
  }

  bool write_failed = written != program_count;

  if (fclose(output) != 0) {
    perror("Error closing output file");
    write_failed = true;
  }

  if (write_failed) {
    fprintf(stderr, "Failed to write complete binary program.\n");
    free(program);
    return EXIT_FAILURE;
  }

  printf(
	 "Assembled %zu instructions into '%s'.\n",
	 program_count,
	 argv[2]
	);

  free(program);

  return EXIT_SUCCESS;
}
