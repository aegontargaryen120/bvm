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
  OP_PRNT = 0x8,  // prnt [rd]
  OP_TRAP = 0x9,  // trap
  OP_NOP = 0xA,   // nop
  OP_PUSH = 0xB, // push [imm]
  OP_CMP = 0xC, // cmp [rd] [rs1]
  OP_JZ = 0xD, // jz [imm]
  OP_JMP = 0xE, // jmp [imm]
  OP_POP = 0xF, // pop [rd]
  OP_READ = 0x1A, // read [rd] [imm]
  OP_WRITE = 0x1B, // write [rd] [imm]
  OP_LOAD_OPERANDS = 0x1C, // load_operands [imm]
  OP_RET = 0x1D, // ret
  OP_CALL = 0x1E, // call [imm]
  OP_LABEL = 0x1F, // dummy instruction
  OP_LOAD = 0x2A, // load [rd] [rs1]
  OP_STORE = 0x2B, // store [rd] [rs1]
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

typedef struct {
  uint16_t reg[R_COUNT];
  uint16_t data_mem[65536];
  uint16_t stack[STACK_SIZE];
  uint16_t sp;
  uint16_t call_stack[STACK_SIZE];
  uint16_t csp;
  uint16_t pc;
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

#endif /* MAIN_H_ */
