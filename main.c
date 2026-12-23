#include <inttypes.h>
#include <string.h>
#include "./main.h"

void serialize_bytes(u64 instruction, u8 bytes[8]) {
  Assert(bytes != NULL, "Invalid byte buffer for 'void serialize_bytes(u64 instruction, u8 bytes[8]);'.\n");
  bytes[0] = (u8)(instruction & 0xFF);
  bytes[1] = (u8)((instruction >> 8) & 0xFF);
  bytes[2] = (u8)((instruction >> 16) & 0xFF);
  bytes[3] = (u8)((instruction >> 24) & 0xFF);
  bytes[4] = (u8)((instruction >> 32) & 0xFF);
  bytes[5] = (u8)((instruction >> 40) & 0xFF);
  bytes[6] = (u8)((instruction >> 48) & 0xFF);
  bytes[7] = (u8)((instruction >> 56) & 0xFF);
}

void write_instruction(FILE* f, u64 instruction) {
  Assert(f != NULL, "Invalid file pointer provided to 'void write_instruction(FILE* f, u64 instruction);.\n");
  u8 bytes[8];
  serialize_bytes(instruction, bytes);
  size_t written = fwrite(bytes, 1, 8, f);
  Assert(written == 8, "Could only write %zu/8 bytes of instruction.\n", written);
#ifdef DEBUG
  printf("Written %zu/8 bytes.\n", written);
#endif /* DEBUG */
}

void write_program(const char* path, const u64* program, size_t program_sz) {
  Assert(path != NULL && *path != '\0', "Invalid path: '(null)'.\n");
  Assert(program != NULL && program_sz != 0, "Invalid program provided to 'void write_program(const char* path, const u64* program, size_t program_sz);'.\n");

  FILE* f = fopen(path, "wb");
  Assert(f != NULL, "Invalid path: '%s'.\n", path);
  
  for (size_t i = 0; i < program_sz; i++) {
    write_instruction(f, program[i]);
  }
  Assert(fclose(f) == 0, "Could not close file: '%s'.\n", path);
}

u64 deserialize_instruction(const u8 bytes[8]) {
  return ((u64)bytes[0])
    | ((u64)bytes[1] << 8)
    | ((u64)bytes[2] << 16)
    | ((u64)bytes[3] << 24)
    | ((u64)bytes[4] << 32)
    | ((u64)bytes[5] << 40)
    | ((u64)bytes[6] << 48)
    | ((u64)bytes[7] << 56);
}

void load_program_from_file(VM* vm, const char* path) {
  Assert(path != NULL && *path != '\0', "Invalid path: '(null)'.\n");
  Assert(vm != NULL, "Cannot load program into empty VM.\n");

  FILE* f = fopen(path, "rb");
  Assert(f != NULL, "Invalid path: '%s'.\nCould not open file.\n", path);

  Assert(fseek(f, 0, SEEK_END) != -1, "Could not seek to end of file: '%s'.\n", path);
  long file_size = ftell(f);
  Assert(file_size != -1, "Invalid file size: '%s'.\n", path);
  Assert(file_size % sizeof(u64) == 0, "Malformed or incomplete bytecode: '%s'.\n", path);
  Assert(fseek(f, 0, SEEK_SET) != -1, "Could not rewind cursor: '%s'.\n", path);

  size_t program_size = (size_t)file_size / sizeof(u64);
  u64* program = malloc(program_size * sizeof(u64));
  Assert(program != NULL, "Could not allocate memory for size %zu bytes.\n", program_size * sizeof(u64));

  u8 bytes[8];
  for (size_t i = 0; i < program_size; i++) {
    Assert(fread(bytes, 1, 8, f) == 8, "Could not read instruction at index %zu.\n", i);
    program[i] = deserialize_instruction(bytes);
  }
  Assert(fclose(f) == 0, "Could not close file: '%s'.\n", path);

  free(vm->program);
  vm->program = program;
  vm->program_sz = program_size;
}

void vm_run(VM* vm) {
  Assert(vm != NULL, "Cannot run an empty VM.\n");
  Assert(vm->program != NULL && vm->program_sz != 0, "Invalid program: Cannot run empty instruction(s).\n");

  vm->running = true;
  vm->pc = 0;
  vm->sp = 0;
  vm->csp = 0;
  u64 instr;
  u8 opcode;
  u8 rd, rs1, rs2;
  u32 imm, len, prnt_addr, addr;

  while (vm->pc < vm->program_sz && vm->running) {
    instr = vm->program[vm->pc++];
    opcode = (instr >> 56) & 0xFF;

    switch (opcode) {
    case OP_LDI:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register destination: %d.\n", rd);
      imm = (instr >> 16) & 0xFFFFFFFF;
      vm->reg[rd] = imm;
      break;

    case OP_MOV:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register destination: %d.\n", rd);
      rs1 = (instr >> 40) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register destination: %d.\n", rs1);
      vm->reg[rd] = vm->reg[rs1];
      break;

    case OP_ADD:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register destination: %d.\n", rd);
      rs1 = (instr >> 40) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register destination: %d.\n", rs1);
      rs2 = (instr >> 32) & 0xFF;
      Assert(rs2 < R_COUNT, "Invalid register destination: %d.\n", rs2);
      vm->reg[rd] = vm->reg[rs1] + vm->reg[rs2];
      break;

    case OP_SUB:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register destination: %d.\n", rd);
      rs1 = (instr >> 40) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register destination: %d.\n", rs1);
      rs2 = (instr >> 32) & 0xFF;
      Assert(rs2 < R_COUNT, "Invalid register destination: %d.\n", rs2);
      vm->reg[rd] = vm->reg[rs1] - vm->reg[rs2];
      break;

    case OP_MUL:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register destination: %d.\n", rd);
      rs1 = (instr >> 40) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register destination: %d.\n", rs1);
      rs2 = (instr >> 32) & 0xFF;
      Assert(rs2 < R_COUNT, "Invalid register destination: %d.\n", rs2);
      vm->reg[rd] = vm->reg[rs1] * vm->reg[rs2];
      break;

    case OP_DIV:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register destination: %d.\n", rd);
      rs1 = (instr >> 40) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register destination: %d.\n", rs1);
      rs2 = (instr >> 32) & 0xFF;
      Assert(rs2 < R_COUNT, "Invalid register destination: %d.\n", rs2);
      Assert(vm->reg[rs2] != 0, "Divion by zero at register index: %d.\n", rs2);
      vm->reg[rd] = vm->reg[rs1] / vm->reg[rs2];
      break;

    case OP_MOD:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register destination: %d.\n", rd);
      rs1 = (instr >> 40) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register destination: %d.\n", rs1);
      rs2 = (instr >> 32) & 0xFF;
      Assert(rs2 < R_COUNT, "Invalid register destination: %d.\n", rs2);
      Assert(vm->reg[rs2] != 0, "Modulus by zero at register index: %d.\n", rs2);
      vm->reg[rd] = vm->reg[rs1] % vm->reg[rs2];
      break;

    case OP_OUT:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register destination: %d.\n", rd);
      printf("%" PRIu32 "\n", vm->reg[rd]);
      break;

    case OP_PRNT:
      Assert(vm->sp >= 2, "Expected two operands on stack.\n");
      len = vm->stack[--vm->sp];
      prnt_addr = vm->stack[--vm->sp];
      Assert((uint32_t)prnt_addr + len <= MEM_SIZE, "String exceeds memory bounds.\n");
      for (u32 i = 0; i < len; i++) {
	fputc((unsigned char) vm->mem[prnt_addr + i], stdout);
      }
      break;

    case OP_TRAP:
      printf("Trap activated.\n");
      break;

    case OP_NOP:
      break;

    case OP_PUSH:
      imm = (instr >> 24) & 0xFFFFFFFF;
      Assert(vm->sp < STACK_SIZE, "Stack overflow in instruction 'push %d'.\n", imm);
      vm->stack[vm->sp++] = imm;
      break;

    case OP_EQ:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register destination: %d.\n", rd);
      rs1 = (instr >> 40) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register destination: %d.\n", rs1);
      vm->cstate = CSTATE_FALSE;
      if (vm->reg[rd] == vm->reg[rs1]) {
	vm->cres = CRES_EQ;
	vm->cstate = CSTATE_TRUE;
      }
      break;

    case OP_NEQ:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register destination: %d.\n", rd);
      rs1 = (instr >> 40) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register destination: %d.\n", rs1);
      vm->cstate = CSTATE_FALSE;
      if (vm->reg[rd] != vm->reg[rs1]) {
	vm->cres = CRES_NEQ;
	vm->cstate = CSTATE_TRUE;
      }
      break;

    case OP_LT:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register destination: %d.\n", rd);
      rs1 = (instr >> 40) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register destination: %d.\n", rs1);
      vm->cstate = CSTATE_FALSE;
      if (vm->reg[rd] < vm->reg[rs1]) {
	vm->cres = CRES_LT;
	vm->cstate = CSTATE_TRUE;
      }
      break;

    case OP_GT:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register destination: %d.\n", rd);
      rs1 = (instr >> 40) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register destination: %d.\n", rs1);
      vm->cstate = CSTATE_FALSE;
      if (vm->reg[rd] > vm->reg[rs1]) {
	vm->cres = CRES_GT;
	vm->cstate = CSTATE_TRUE;
      }
      break;

    case OP_LE:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register destination: %d.\n", rd);
      rs1 = (instr >> 40) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register destination: %d.\n", rs1);
      vm->cstate = CSTATE_FALSE;
      if (vm->reg[rd] <= vm->reg[rs1]) {
	vm->cres = CRES_LE;
	vm->cstate = CSTATE_TRUE;
      }
      break;

    case OP_GE:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register destination: %d.\n", rd);
      rs1 = (instr >> 40) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register destination: %d.\n", rs1);
      vm->cstate = CSTATE_FALSE;
      if (vm->reg[rd] >= vm->reg[rs1]) {
	vm->cres = CRES_GE;
	vm->cstate = CSTATE_TRUE;
      }
      break;

    case OP_JMP_IF:
      imm = (instr >> 24) & 0xFFFFFFFF;
      Assert(imm < vm->program_sz, "Invalid jump address: %d.\n", imm);
      if (vm->cstate == CSTATE_TRUE)
	vm->pc = imm;
      break;

    case OP_JMP_IF_NOT:
      imm = (instr >> 24) & 0xFFFFFFFF;
      Assert(imm < vm->program_sz, "Invalid jump address: %d.\n", imm);
      if (vm->cstate == CSTATE_FALSE)
	vm->pc = imm;
      break;

    case OP_JMP:
      imm = (instr >> 24) & 0xFFFFFFFF;
      Assert(imm < vm->program_sz, "Invalid jump address: %d.\n", imm);
      vm->pc = imm;
      break;

    case OP_POP:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      Assert(vm->sp > 0, "Stack underflow.\n");
      vm->reg[rd] = vm->stack[--vm->sp];
      break;

    case OP_READ:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      imm = (instr >> 16) & 0xFFFFFFFF;
      Assert(imm < MEM_SIZE, "Invalid memory address: %d.\n", imm);
      vm->reg[rd] = vm->mem[imm];
      break;

    case OP_WRITE:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      imm = (instr >> 16) & 0xFFFFFFFF;
      Assert(imm < MEM_SIZE, "Invalid memory address: %d.\n", imm);
      vm->mem[imm] = vm->reg[rd];
      break;

    case OP_LOAD:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      rs1 = (instr >> 40) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register index: %d.\n", rs1);
      Assert(vm->reg[rd] < MEM_SIZE, "Invalid memory address: %d.\n", vm->reg[rd]);
      vm->reg[rs1] = vm->mem[vm->reg[rd]];
      break;

    case OP_STORE:
      rd = (instr >> 48) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      rs1 = (instr >> 40) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register index: %d.\n", rs1);
      Assert(vm->reg[rd] < MEM_SIZE, "Invalid memory address: %d.\n", vm->reg[rd]);
      vm->mem[vm->reg[rd]] = vm->reg[rs1];
      break;

    case OP_RET:
      Assert(vm->csp >= 1, "Expected jump address on call stack.\n");
      addr = vm->call_stack[--vm->csp];
      Assert(addr < vm->program_sz, "Invalid jump address: %d.\n", addr);
      vm->pc = addr;
      break;

    case OP_CALL:
      imm = (instr >> 24) & 0xFFFFFFFF;
      Assert(imm < vm->program_sz, "Invalid jump address: %d.\n", imm);
      Assert(vm->csp < STACK_SIZE, "Call stack overflow.\n");
      vm->call_stack[vm->csp++] = vm->pc;
      vm->pc = imm;
      break;

    case OP_LABEL:
      break;

    case OP_HALT:
      vm->running = false;
      break;

    default:
      Assert(0, "Invalid opcode: %d.\n", opcode);
    }
  }
}

#if defined(GENERATE_NOP)
int main(int argc, char** argv) {
  if (argc != 2) {
    fprintf(stderr, "Usage: %s [output_file]\n", argv[0]);
    fprintf(stderr, "Expected 'output_file'.\n");
    return 1;
  }

  char* output_filename = argv[1];

  u64 program[] = {
    ENCODE_X(OP_NOP),
    ENCODE_X(OP_NOP),
    ENCODE_X(OP_NOP),
    ENCODE_X(OP_NOP),
    ENCODE_X(OP_NOP),
    ENCODE_X(OP_NOP),
    ENCODE_X(OP_NOP),
    ENCODE_X(OP_HALT)
  };
  size_t program_sz = sizeof(program) / sizeof(program[0]);

  write_program(output_filename, program, program_sz);

  return 0;
}
#elif defined(GENERATE_HELLO)
int main(int argc, char** argv) {
  u64 program[] = {
    // H
    ENCODE_I(OP_LDI, 0, 'H'),
    ENCODE_I(OP_WRITE, 0, 0),

    // e
    ENCODE_I(OP_LDI, 0, 'e'),
    ENCODE_I(OP_WRITE, 0, 1),

    // l
    ENCODE_I(OP_LDI, 0, 'l'),
    ENCODE_I(OP_WRITE, 0, 2),

    ENCODE_I(OP_WRITE, 0, 3),

    // o
    ENCODE_I(OP_LDI, 0, 'o'),
    ENCODE_I(OP_WRITE, 0, 4),

    // ,
    ENCODE_I(OP_LDI, 0, ','),
    ENCODE_I(OP_WRITE, 0, 5),

    // space
    ENCODE_I(OP_LDI, 0, ' '),
    ENCODE_I(OP_WRITE, 0, 6),

    // world
    ENCODE_I(OP_LDI, 0, 'w'),
    ENCODE_I(OP_WRITE, 0, 7),

    ENCODE_I(OP_LDI, 0, 'o'),
    ENCODE_I(OP_WRITE, 0, 8),

    ENCODE_I(OP_LDI, 0, 'r'),
    ENCODE_I(OP_WRITE, 0, 9),

    ENCODE_I(OP_LDI, 0, 'l'),
    ENCODE_I(OP_WRITE, 0, 10),

    ENCODE_I(OP_LDI, 0, 'd'),
    ENCODE_I(OP_WRITE, 0, 11),

    // !
    ENCODE_I(OP_LDI, 0, '!'),
    ENCODE_I(OP_WRITE, 0, 12),

    // newline
    ENCODE_I(OP_LDI, 0, '\n'),
    ENCODE_I(OP_WRITE, 0, 13),

    // Push print arguments
    ENCODE_A(OP_PUSH, 0),   // Starting address
    ENCODE_A(OP_PUSH, 14),  // String length

    // Print!
    ENCODE_X(OP_PRNT),

    ENCODE_X(OP_HALT)
  };
  size_t program_sz = sizeof(program) / sizeof(program[0]);
  if (argc != 2) {
    fprintf(stderr, "Usage: %s [output_file]\n", argv[0]);
    fprintf(stderr, "Expected 'output_file'.\n");
    return 1;
  }

  char* output_filename = argv[1];

  write_program(output_filename, program, program_sz);
  return 0;
}
#else
int main(int argc, char** argv) {
  if (argc != 2) {
    fprintf(stderr, "Usage: %s [input_file]\n", argv[0]);
    fprintf(stderr, "Expected 'input_file'.\n");
    return 1;
  }

  char* input_filename = argv[1];
  VM vm = {0};

  load_program_from_file(&vm, input_filename);
  vm_run(&vm);
  
  return 0;
}
#endif
