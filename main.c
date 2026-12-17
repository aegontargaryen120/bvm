#include "main.h"

void serialize_bytes(uint32_t instruction, uint8_t bytes[4]) {
  Assert(bytes != NULL, "Invalid byte buffer for 'serialize_instruction'.\n");
  bytes[0] = (uint8_t)(instruction & 0xFF);
  bytes[1] = (uint8_t)((instruction >> 8) & 0xFF);
  bytes[2] = (uint8_t)((instruction >> 16) & 0xFF);
  bytes[3] = (uint8_t)((instruction >> 24) & 0xFF);
}

void write_instruction(FILE *f, uint32_t instruction) {
  Assert(f != NULL, "Invalid file pointer provided ot 'write_instruction'.\n");
  uint8_t bytes[4];
  serialize_bytes(instruction, bytes);
  size_t written = fwrite(bytes, 1, sizeof(bytes), f);
  Assert(written == sizeof(bytes), "Could only write %zu/4 bytes of instruction.\n", written);
  printf("Written %zu/%zu bytes.\n", written, sizeof(bytes));
}

void write_program(const char *path, const uint32_t *program, size_t program_sz) {
  Assert(path != NULL && *path != '\0', "Invalid path: '%s'.\n", path==NULL ? "(null)" : path);
  Assert(program != NULL || program_sz == 0, "Invalid program provided to 'write_program'.\n");
  FILE *f = fopen(path, "wb");
  Assert(f != NULL, "Could not open file: '%s'.\n", path);
  for (size_t i = 0; i < program_sz; ++i) {
    write_instruction(f, program[i]);
  }
  Assert(fclose(f) == 0, "Could not close file: '%s'.\n", path);
}

uint32_t deserialize_instruction(const uint8_t bytes[4]) {
  return ((uint32_t)bytes[0])
    | ((uint32_t)bytes[1] << 8)
    | ((uint32_t)bytes[2] << 16)
    | ((uint32_t)bytes[3] << 24);
}

void load_program_from_file(VM *vm, const char *path) {
  Assert(path != NULL && *path != '\0', "Invalid path: '%s'.\n", path==NULL ? "(null)" : path);
  Assert(vm != NULL, "Invalid virtual machine pointer passed to 'load_program_from_file'.\n");
  FILE *f = fopen(path, "rb");
  Assert(f != NULL, "Could not open file: '%s'.\n", path);

  Assert(fseek(f, 0, SEEK_END) != -1, "Could not read to end of file.\n");
  long size = ftell(f);
  Assert(size != -1, "Invalid file size.\n");
  rewind(f);

  Assert(size % sizeof(uint32_t) == 0,
	 "Invalid program: file size is not a multiple of 4.\n");
  size_t program_sz = (size_t)size / sizeof(uint32_t);
  uint32_t *program = malloc(program_sz * sizeof(uint32_t));

  uint8_t bytes[4];
  for (size_t i = 0; i < program_sz; ++i) {
    Assert(fread(bytes, 1, 4, f) == 4, "Could not read instruction at index %zu.\n", i);
    program[i] = deserialize_instruction(bytes);
  }
  Assert(fclose(f) == 0, "Could not close file: '%s'.\n", path);
  
  free(vm->program);
  vm->program = program;
  vm->program_sz = program_sz;
}

void vm_run(VM *vm) {
  Assert(vm != NULL, "Invalid VM.\n");
  Assert(vm->program != NULL || vm->program_sz == 0, "Invalid program.\n");
  
  vm->running = true;
  vm->pc = 0;
  vm->sp = 0;
  vm->csp = 0;
  uint32_t instr;
  uint8_t opcode;
  uint8_t rd;
  uint8_t rs1;
  uint8_t rs2;
  uint16_t imm;
  uint16_t addr_to_ret_to;
  int code;
  int addr;
  uint16_t value;
  uint16_t len;
  uint16_t prnt_addr;

  while (vm->running && vm->pc < vm->program_sz) {
    instr = vm->program[vm->pc++];
    opcode = (instr >> 24) & 0xFF;

    switch (opcode) {
    case OP_LDI:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      imm = instr & 0xFFFF;
      vm->reg[rd] = imm;
      break;

    case OP_MOV:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      rs1 = (instr >> 8) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register index: %d.\n", rs1);
      vm->reg[rd] = vm->reg[rs1];
      break;

    case OP_ADD:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      rs1 = (instr >> 8) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register index: %d.\n", rs1);
      rs2 = instr & 0xFF;
      Assert(rs2 < R_COUNT, "Invalid register index: %d.\n", rs2);
      vm->reg[rd] = vm->reg[rs1] + vm->reg[rs2];
      break;

    case OP_SUB:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      rs1 = (instr >> 8) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register index: %d.\n", rs1);
      rs2 = instr & 0xFF;
      Assert(rs2 < R_COUNT, "Invalid register index: %d.\n", rs2);
      vm->reg[rd] = vm->reg[rs1] - vm->reg[rs2];
      break;

    case OP_MUL:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      rs1 = (instr >> 8) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register index: %d.\n", rs1);
      rs2 = instr & 0xFF;
      Assert(rs2 < R_COUNT, "Invalid register index: %d.\n", rs2);
      vm->reg[rd] = vm->reg[rs1] * vm->reg[rs2];
      break;

    case OP_DIV:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      rs1 = (instr >> 8) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register index: %d.\n", rs1);
      rs2 = instr & 0xFF;
      Assert(rs2 < R_COUNT, "Invalid register index: %d.\n", rs2);
      Assert(vm->reg[rs2] != 0, "Division by zero at register index: %d.\n", rs2);
      vm->reg[rd] = vm->reg[rs1] / vm->reg[rs2];
      break;

    case OP_MOD:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      rs1 = (instr >> 8) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register index: %d.\n", rs1);
      rs2 = instr & 0xFF;
      Assert(rs2 < R_COUNT, "Invalid register index: %d.\n", rs2);
      Assert(vm->reg[rs2] != 0, "Modulo by zero at register index: %d.\n", rs2);
      vm->reg[rd] = vm->reg[rs1] % vm->reg[rs2];
      break;

    case OP_OUT:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      printf("%u\n", vm->reg[rd]);
      break;

    case OP_PRNT: 
      Assert(vm->sp >= 2, "Expected two operands on stack.\n");
      len = vm->stack[--vm->sp];
      prnt_addr = vm->stack[--vm->sp];
      Assert(len == 0 || prnt_addr != 0, "Attempted to print a NULL string.\n");
      Assert((uint32_t)prnt_addr + len <= 65536, "String exceeds memory bounds.\n");
      for (uint16_t i = 0; i < len; ++i) {
        fputc((unsigned char)vm->data_mem[prnt_addr + i], stdout);
      }
      break;
  
    case OP_TRAP:
      code = vm->reg[0];
      printf("Trap activated: %d.\n", code);
      break;

    case OP_NOP:
      break;

    case OP_PUSH:
      imm = (instr >> 8) & 0xFFFF;
      Assert(vm->sp < STACK_SIZE, "Stack overflow.\n");
      vm->stack[vm->sp] = imm;
      vm->sp++;
      break;

    case OP_JEQ:
      imm = (instr >> 8) & 0xFFFF;
      Assert(imm < vm->program_sz, "Invalid jump address: %u.\n", imm);
      if (vm->cflags == COND_FLAGS_EQ) {
	vm->pc = imm;
      }
      break;
      
    case OP_JMP:
      imm = (instr >> 8) & 0xFFFF;
      Assert(imm < vm->program_sz, "Invalid jump address: %u.\n", imm);
      vm->pc = imm;
      break;

    case OP_POP:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %u.\n", (unsigned)rd);
      Assert(vm->sp > 0, "Stack underflow.\n");
      vm->reg[rd] = vm->stack[--vm->sp];
      break;

    case OP_READ:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %u.\n", rd);
      imm = instr & 0xFFFF;
      vm->reg[rd] = vm->data_mem[imm];
      break;

    case OP_WRITE:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %u.\n", rd);
      imm = instr & 0xFFFF;
      vm->data_mem[imm] = vm->reg[rd];
      break;

    case OP_LOAD_OPERANDS:
      imm = (instr >> 8) & 0xFFFF;
      Assert(imm <= R_COUNT, "Too many operands: %u.\n", (unsigned)imm);
      Assert(vm->sp >= imm, "Not enough operands on the stack.\n");
      for (uint16_t i = 0; i < imm; ++i) {
	vm->reg[i] = vm->stack[--vm->sp];
      }
      break;
      
    case OP_RET:
      Assert(vm->csp > 0, "Call stack underflow.\n");
      vm->pc = vm->call_stack[--vm->csp];
      break;
  
    case OP_CALL:
      imm = (instr >> 8) & 0xFFFF;
      Assert(imm < vm->program_sz, "Invalid call address: %u.\n", (unsigned)imm);
      Assert(vm->csp < STACK_SIZE, "Call stack overflow.\n");
      vm->call_stack[vm->csp++] = vm->pc;
      vm->pc = imm;
      break;
      
    case OP_LABEL:
      break;

    case OP_LOAD:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      rs1 = (instr >> 8) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register index: %d.\n", rs1);
      Assert(vm->reg[rs1] != 0, "NULL pointer is reserved.\n");
      vm->reg[rd] = vm->data_mem[vm->reg[rs1]];
      break;

    case OP_STORE:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      rs1 = (instr >> 8) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register index: %d.\n", rs1);
      Assert(vm->reg[rs1] != 0, "NULL pointer is reserved.\n");
      vm->data_mem[vm->reg[rs1]] = vm->reg[rd];
      break;

    case OP_EQ:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      rs1 = (instr >> 8) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register index: %d.\n", rs1);
      vm->cflags = COND_FLAGS_FALSE;
      if (vm->reg[rd] == vm->reg[rs1]) {
	vm->cflags = COND_FLAGS_EQ;
      }
      break;

    case OP_NEQ:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      rs1 = (instr >> 8) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register index: %d.\n", rs1);
      vm->cflags = COND_FLAGS_FALSE;
      if (vm->reg[rd] != vm->reg[rs1]) {
	vm->cflags = COND_FLAGS_NEQ;
      }
      break;

    case OP_LT:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      rs1 = (instr >> 8) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register index: %d.\n", rs1);
      vm->cflags = COND_FLAGS_FALSE;
      if (vm->reg[rd] < vm->reg[rs1]) {
	vm->cflags = COND_FLAGS_LT;
      }
      break;

    case OP_GT:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      rs1 = (instr >> 8) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register index: %d.\n", rs1);
      vm->cflags = COND_FLAGS_FALSE;
      if (vm->reg[rd] > vm->reg[rs1]) {
	vm->cflags = COND_FLAGS_GT;
      }
      break;

    case OP_LE:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      rs1 = (instr >> 8) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register index: %d.\n", rs1);
      vm->cflags = COND_FLAGS_FALSE;
      if (vm->reg[rd] <= vm->reg[rs1]) {
	vm->cflags = COND_FLAGS_LE;
      }
      break;

    case OP_GE:
      rd = (instr >> 16) & 0xFF;
      Assert(rd < R_COUNT, "Invalid register index: %d.\n", rd);
      rs1 = (instr >> 8) & 0xFF;
      Assert(rs1 < R_COUNT, "Invalid register index: %d.\n", rs1);
      vm->cflags = COND_FLAGS_FALSE;
      if (vm->reg[rd] >= vm->reg[rs1]) {
	vm->cflags = COND_FLAGS_GE;
      }
      break;

    case OP_JNEQ:
      imm = (instr >> 8) & 0xFFFF;
      Assert(imm < vm->program_sz, "Invalid jump address: %d.\n", imm);
      if (vm->cflags == COND_FLAGS_NEQ) {
	vm->pc = imm;
      }
      break;

    case OP_JLT:
      imm = (instr >> 8) & 0xFFFF;
      Assert(imm < vm->program_sz, "Invalid jump address: %d.\n", imm);
      if (vm->cflags == COND_FLAGS_LT) {
	vm->pc = imm;
      }
      break;

    case OP_JGT:
      imm = (instr >> 8) & 0xFFFF;
      Assert(imm < vm->program_sz, "Invalid jump address: %d.\n", imm);
      if (vm->cflags == COND_FLAGS_GT) {
	vm->pc = imm;
      }
      break;

    case OP_JLE:
      imm = (instr >> 8) & 0xFFFF;
      Assert(imm < vm->program_sz, "Invalid jump address: %d.\n", imm);
      if (vm->cflags == COND_FLAGS_LE) {
	vm->pc = imm;
      }
      break;

    case OP_JGE:
      imm = (instr >> 8) & 0xFFFF;
      Assert(imm < vm->program_sz, "Invalid jump address: %d.\n", imm);
      if (vm->cflags == COND_FLAGS_GE) {
	vm->pc = imm;
      }
      break;

    case OP_HALT:
      vm->running = false;
      break;
      
    default:
      fprintf(stderr, "Unknown opcode: %d.\n", opcode);
      vm->running = false;
      abort();
    }
  }
}

#ifdef GENERATE
int main(int argc, char **argv) {
  uint32_t program[] = {
      // Initialise pointer and increment.
      ENCODE_I(OP_LDI, 1, 1),
      ENCODE_I(OP_LDI, 2, 1),

      // Store 'H'.
      ENCODE_I(OP_LDI, 0, 'H'),
      ENCODE_R(OP_STORE, 0, 1, 0),
      ENCODE_R(OP_ADD, 1, 1, 2),

      // Store 'e'.
      ENCODE_I(OP_LDI, 0, 'e'),
      ENCODE_R(OP_STORE, 0, 1, 0),
      ENCODE_R(OP_ADD, 1, 1, 2),

      // Store 'l'.
      ENCODE_I(OP_LDI, 0, 'l'),
      ENCODE_R(OP_STORE, 0, 1, 0),
      ENCODE_R(OP_ADD, 1, 1, 2),

      // Store 'l'.
      ENCODE_I(OP_LDI, 0, 'l'),
      ENCODE_R(OP_STORE, 0, 1, 0),
      ENCODE_R(OP_ADD, 1, 1, 2),

      // Store 'o'.
      ENCODE_I(OP_LDI, 0, 'o'),
      ENCODE_R(OP_STORE, 0, 1, 0),
      ENCODE_R(OP_ADD, 1, 1, 2),

      // Store ','
      ENCODE_I(OP_LDI, 0, ','),
      ENCODE_R(OP_STORE, 0, 1, 0),
      ENCODE_R(OP_ADD, 1, 1, 2),

      // Store ' '
      ENCODE_I(OP_LDI, 0, ' '),
      ENCODE_R(OP_STORE, 0, 1, 0),
      ENCODE_R(OP_ADD, 1, 1, 2),

      // Store 'w'
      ENCODE_I(OP_LDI, 0, 'w'),
      ENCODE_R(OP_STORE, 0, 1, 0),
      ENCODE_R(OP_ADD, 1, 1, 2),

      // Store 'o'
      ENCODE_I(OP_LDI, 0, 'o'),
      ENCODE_R(OP_STORE, 0, 1, 0),
      ENCODE_R(OP_ADD, 1, 1, 2),

      // Store 'r'
      ENCODE_I(OP_LDI, 0, 'r'),
      ENCODE_R(OP_STORE, 0, 1, 0),
      ENCODE_R(OP_ADD, 1, 1, 2),

      // Store 'l'
      ENCODE_I(OP_LDI, 0, 'l'),
      ENCODE_R(OP_STORE, 0, 1, 0),
      ENCODE_R(OP_ADD, 1, 1, 2),

      // Store 'd'
      ENCODE_I(OP_LDI, 0, 'd'),
      ENCODE_R(OP_STORE, 0, 1, 0),
      ENCODE_R(OP_ADD, 1, 1, 2),

      // Store '!'.
      ENCODE_I(OP_LDI, 0, '!'),
      ENCODE_R(OP_STORE, 0, 1, 0),
      ENCODE_R(OP_ADD, 1, 1, 2),

      // Store newline.
      ENCODE_I(OP_LDI, 0, '\n'),
      ENCODE_R(OP_STORE, 0, 1, 0),

      // Print string at address 1, length 7.
      ENCODE_A(OP_PUSH, 1),
      ENCODE_A(OP_PUSH, 14),
      ENCODE_X(OP_PRNT),

      ENCODE_X(OP_HALT),
  };
  size_t program_sz = sizeof(program) / sizeof(program[0]);

  Assert(argc == 2, "Invalid arguments.\nUsage: %s <output_file.bin>\n", argv[0]);
  const char *out_path = argv[1];
  write_program(out_path, program, program_sz);
  printf("Generated '%s'.\n", out_path);
  return 0;
}
#else
int main(int argc, char **argv) {
  VM vm = {0};
  Assert(argc == 2, "Invalid arguments.\nUsage: %s <input_file.bin>\n", argv[0]);
  const char *in_path = argv[1];
  load_program_from_file(&vm, in_path);
  vm_run(&vm);
  free(vm.program);
  return 0;
}
#endif // GENERATE
