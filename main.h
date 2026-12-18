#ifndef MAIN_H_
#define MAIN_H_

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#define Assert(condition, ...)			\
  do {						\
    if (!(condition)) {				\
      fprintf(stderr, __VA_ARGS__);		\
      abort();					\
    }						\
  } while (0)
#define STACK_SIZE 4096
#define R_COUNT 16

typedef enum {
  OP_LDI = 0x0,   // ldi [rd] [imm]
  OP_MOV = 0x1,   // mov [rd] [rs1]
  OP_ADD = 0x2,   // add [rd] [rs1] [rs2]
  OP_SUB = 0x3,   // sub [rd] [rs1] [rs2]
  OP_MUL = 0x4,   // mul [rd] [rs1] [rs2]
  OP_DIV = 0x5,   // div [rd] [rs1] [rs2]
  OP_MOD = 0x6,   // mod [rd] [rs1] [rs2]
  OP_OUT = 0x7,   // out [rd]
  OP_PRNT = 0x8,  // prnt
  OP_TRAP = 0x9,  // trap
  OP_NOP = 0xA,   // nop
  OP_PUSH = 0xB, // push [imm]
  OP_EQ = 0xC, // eq [rd] [rs1]
  OP_JEQ = 0xD, // jeq [imm]
  OP_JMP = 0xE, // jmp [imm]
  OP_POP = 0xF, // pop [rd]
  OP_READ = 0x10, // read [rd] [imm]
  OP_WRITE = 0x11, // write [rd] [imm]
  OP_LOAD_OPERANDS = 0x12, // load_operands [imm]
  OP_RET = 0x13, // ret
  OP_CALL = 0x14, // call [imm]
  OP_LABEL = 0x15, // dummy instruction
  OP_LOAD = 0x16, // load [rd] [rs1]
  OP_STORE = 0x17, // store [rd] [rs1]
  OP_NEQ = 0x18, // neq [rd] [rs1]
  OP_LT = 0x19, // lt [rd] [rs1]
  OP_GT = 0x1A, // gt [rd] [rs1]
  OP_LE = 0x1B, // le [rd] [rs1]
  OP_GE = 0x1C, // ge [rd] [rs1]
  OP_JNEQ = 0x1D, // jneq [imm]
  OP_JLT = 0x1E, // jlt [imm]
  OP_JGT = 0x1F, // jgt [imm]
  OP_JLE = 0x20, // jle [imm]
  OP_JGE = 0x21, // jge [imm]
  OP_HALT = 0xFF, // halt
} Opcode;

/*
  Four types of instructions:
  * I-type: [opcode][rd][imm]
  * R-type: [opcode][rd][rs1][rs2]
  * X-type: [opcode]
  * A-type: [opcode][imm]
  * C-type: [opcode][rd]
  */
#define ENCODE_I(op, rd, imm)					\
  ((((uint32_t)(op) & 0xFF) << 24) |				\
   (((uint32_t)(rd) & 0xFF) << 16) |				\
   ((uint16_t)(imm) & 0xFFFF))

#define ENCODE_R(op, rd, rs1, rs2)		\
  ((((uint32_t)(op) & 0xFF) << 24) |		\
   (((uint32_t)(rd) & 0xFF) << 16) |		\
   (((uint32_t)(rs1) & 0xFF) << 8) |		\
   ((uint8_t)(rs2) & 0xFF))

#define ENCODE_X(op)				\
  (((uint32_t)(op) & 0xFF) << 24)

#define ENCODE_A(op, imm)			\
  ((((uint32_t)(op) & 0xFF) << 24) |		\
   (((uint16_t)(imm) & 0xFFFF) << 8))

#define ENCODE_C(op, rd)			\
  ((((uint32_t)(op) & 0xFF) << 24) |		\
   ((uint32_t)(rd) & 0xFF) << 16)

typedef enum {
  COND_FLAGS_FALSE,
  COND_FLAGS_EQ,
  COND_FLAGS_NEQ,
  COND_FLAGS_LT,
  COND_FLAGS_GT,
  COND_FLAGS_LE,
  COND_FLAGS_GE,
} CondFlags;

typedef struct {
  uint16_t reg[R_COUNT];
  uint16_t data_mem[65536];
  uint16_t stack[STACK_SIZE];
  uint16_t sp;
  uint16_t call_stack[STACK_SIZE];
  uint16_t csp;
  uint16_t pc;
  CondFlags cflags;
  uint32_t *program;
  size_t program_sz;
  bool running;
} VM;

void serialize_bytes(uint32_t instruction, uint8_t bytes[4]);
void write_instruction(FILE *f, uint32_t instruction);
void write_program(const char *path, const uint32_t *program, size_t program_sz);

uint32_t deserialize_instruction(const uint8_t bytes[4]);
void load_program_from_file(VM *vm, const char *path);
void vm_run(VM *vm);

void disassemble(const uint32_t *program, size_t program_sz);

#endif /* MAIN_H_ */
