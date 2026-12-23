#ifndef _MAIN_H
#define _MAIN_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

typedef int8_t  i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

#define Assert(condition, ...)			\
  do {						\
    if (!(condition)) {				\
      fprintf(stderr, __VA_ARGS__);		\
      abort();					\
    }						\
  } while (0)
#define STACK_SIZE 4096
#define MEM_SIZE 65536
#define R_COUNT 16

typedef enum {
  OP_LDI = 0x00,  // ldi [rd] [imm]      
  OP_MOV = 0x01,  // mov [rd] [rs1]      
  OP_ADD = 0x02,  // add [rd] [rs1] [rs2]
  OP_SUB = 0x03,  // sub [rd] [rs1] [rs2]
  OP_MUL = 0x04,  // mul [rd] [rs1] [rs2]
  OP_DIV = 0x05,  // div [rd] [rs1] [rs2]
  OP_MOD = 0x06,  // mod [rd] [rs1] [rs2]
  OP_OUT = 0x07,  // out [rd]
  OP_PRNT = 0x08, // prnt
  OP_TRAP = 0x09, // trap
  OP_NOP = 0x0A, // nop
  OP_PUSH = 0x0B, // push [imm]
  OP_EQ = 0x0C, // eq [rd] [rs1]
  OP_NEQ = 0x0D, // neq [rd] [rs1]
  OP_LT = 0x0E, // lt [rd] [rs1]
  OP_GT = 0x0F, // gt [rd] [rs1]
  OP_LE = 0x10, // le [rd] [rs1]
  OP_GE = 0x11, // ge [rd] [rs1]
  OP_JMP_IF = 0x12, // jmp_if [imm]
  OP_JMP_IF_NOT = 0x13, // jmp_if_not [imm]
  OP_JMP = 0x14, // jmp [imm]
  OP_POP = 0x15, // pop [rd]
  OP_READ = 0x16, // read [rd] [imm]
  OP_WRITE = 0x17, // write [rd] [imm]
  OP_LOAD = 0x18, // load [rd] [rs1]
  OP_STORE = 0x19, // store [rd] [rs1]
  OP_RET = 0x1A, // ret
  OP_CALL = 0x1B, // call [imm]
  OP_LABEL = 0x1C, // label
  OP_HALT = 0xFF // halt
} Opcode;

/*
  Four types of instructions:
  * I-type: [opcode][rd][imm]
  * R-type: [opcode][rd][rs1][rs2]
  * X-type: [opcode]
  * A-type: [opcode][imm]
  * C-type: [opcode][rd]
  */

#define ENCODE_I(op, rd, imm)			\
  ((((u64)(op) & 0xFF) << 56) |			\
   (((u64)(rd) & 0xFF) << 48) |			\
   (((u64)(imm) & 0xFFFFFFFF) << 16))

#define ENCODE_R(op, rd, rs1, rs2)		\
  ((((u64)(op) & 0xFF) << 56) |			\
   (((u64)(rd) & 0xFF) << 48) |			\
   (((u64)(rs1) & 0xFF) << 40) |		\
   (((u64)(rs2) & 0xFF) << 32))

#define ENCODE_X(op)				\
  (((u64)(op) & 0xFF) << 56)

#define ENCODE_A(op, imm)			\
  ((((u64)(op) & 0xFF) << 56) |			\
   (((u64)(imm) & 0xFFFFFFFF) << 24))

#define ENCODE_C(op, rd)			\
  ((((u64)(op) & 0xFF) << 56) |			\
   (((u64)(rd) & 0xFF) << 48))

typedef enum {
  CSTATE_TRUE,
  CSTATE_FALSE
} CondState;

typedef enum {
  CRES_EQ,
  CRES_NEQ,
  CRES_LT,
  CRES_GT,
  CRES_LE,
  CRES_GE
} CondResult;

typedef struct {
  u32 reg[R_COUNT];
  u32 mem[MEM_SIZE];
  u32 stack[STACK_SIZE];
  u32 sp;
  u32 call_stack[STACK_SIZE];
  u32 csp;
  u32 pc;
  CondState cstate;
  CondResult cres;
  u64* program;
  size_t program_sz;
  bool running;
} VM;

void serialize_bytes(u64 instruction, u8 bytes[8]);
void write_instruction(FILE* f, u64 instruction);
void write_program(const char* path, const u64* program, size_t program_sz);

u64 deserialize_instruction(const u8 bytes[8]);
void load_program_from_file(VM* vm, const char* path);
void vm_run(VM* vm);

void disassemble(const u32* program, size_t program_sz);

#endif /* _MAIN_H */
