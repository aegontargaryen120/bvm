#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

#define assert(condition)			\
  if (!(condition)) { abort(); }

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
  OP_TRAP = 0x9,  // trap [imm]
  OP_NOP = 0xA,   // nop
  /* OP_SYSCALL = 0xD, // syscall [rd] [rs1] [rs2] */ // TODO
  OP_HALT = 0xF, // halt
} Opcode;

#define ENCODE_I(op, rd, imm)						\
  (((uint32_t)(op) << 24) | ((uint32_t)(rd) << 16) | (uint16_t)(imm))
#define ENCODE_R(op, rd, rs1, rs2)					\
  (((uint32_t)(op) << 24) | ((uint32_t)(rd) << 16) | ((uint32_t)(rs1) << 8) | (uint8_t)(rs2))
#define ENCODE_X(op) ((uint32_t)(op) << 24)

typedef struct {
  uint16_t reg[R_COUNT];
  uint16_t data_mem[65536];
  uint16_t pc;
  uint32_t *program;
  size_t program_sz;
  bool running;
} VM;

void load_program_from_file(VM *vm, const char *path) {
  assert(vm != NULL);
  assert(path != NULL);

  FILE *f = fopen(path, "rb");
  assert(f != NULL);

  assert(fseek(f, 0, SEEK_END) == 0);

  long size = ftell(f);
  assert(size >= 0);

  assert(size % sizeof(uint32_t) == 0);

  assert(fseek(f, 0, SEEK_SET) == 0);

  size_t program_sz = (size_t)size / sizeof(uint32_t);

  uint32_t *program = malloc(program_sz * sizeof(uint32_t));
  assert(program != NULL || program_sz == 0);

  size_t read = fread(program, sizeof(uint32_t), program_sz, f);
  assert(read == program_sz);

  assert(fclose(f) == 0);
  
  free(vm->program);
  
  vm->program = program;
  vm->program_sz = program_sz;
}

void vm_run(VM *vm) {
  vm->running = true;
  vm->pc = 0;
  uint32_t instr;
  uint8_t opcode;
  uint8_t rd;
  uint8_t rs1;
  uint8_t rs2;
  uint16_t imm;

  while (vm->running && vm->pc < vm->program_sz) {
    instr = vm->program[vm->pc++];
    opcode = (instr >> 24) & 0xFF;
    rd = (instr >> 16) & 0xFF;
    assert(rd < R_COUNT);

    switch (opcode) {
    case OP_LDI:
      imm = instr & 0xFFFF;
      vm->reg[rd] = imm;
      break;

    case OP_MOV:
      rs1 = (instr >> 8) & 0xFF;
      assert(rs1 < R_COUNT);
      vm->reg[rd] = vm->reg[rs1];
      break;

    case OP_ADD:
      rs1 = (instr >> 8) & 0xFF;
      rs2 = instr & 0xFF;
      assert(rs1 < R_COUNT);
      assert(rs2 < R_COUNT);

      vm->reg[rd] = vm->reg[rs1] + vm->reg[rs2];
      break;

    case OP_SUB:
      rs1 = (instr >> 8) & 0xFF;
      rs2 = instr & 0xFF;
      assert(rs1 < R_COUNT);
      assert(rs2 < R_COUNT);

      vm->reg[rd] = vm->reg[rs1] - vm->reg[rs2];
      break;

    case OP_MUL:
      rs1 = (instr >> 8) & 0xFF;
      rs2 = instr & 0xFF;
      assert(rs1 < R_COUNT);
      assert(rs2 < R_COUNT);

      vm->reg[rd] = vm->reg[rs1] * vm->reg[rs2];
      break;

    case OP_DIV:
      rs1 = (instr >> 8) & 0xFF;
      rs2 = instr & 0xFF;
      assert(rs1 < R_COUNT);
      assert(rs2 < R_COUNT);
      assert(vm->reg[rs2] > 0);

      vm->reg[rd] = vm->reg[rs1] / vm->reg[rs2];
      break;

    case OP_MOD:
      rs1 = (instr >> 8) & 0xFF;
      rs2 = instr & 0xFF;
      assert(rs1 < R_COUNT);
      assert(rs2 < R_COUNT);
      assert(vm->reg[rs2] > 0);

      vm->reg[rd] = vm->reg[rs1] % vm->reg[rs2];
      break;

    case OP_OUT:
      printf("%d", vm->reg[rd]);
      break;

    case OP_PRNT:
      printf("%c", vm->reg[rd]);
      break;

    case OP_NOP:
      break;

    case OP_TRAP: {
      int code = vm->reg[0]; // syscall code
      assert(code >= 0);
      if (code == 0) { 		// write
        int addr = vm->reg[1];
        assert(addr < 65536);
        uint16_t value = vm->reg[2];
        vm->data_mem[addr] = value;
      }
      else if (code == 1) { // read
        int addr = vm->reg[1];
        assert(addr < 65536);
        vm->reg[2] = vm->data_mem[addr];
      }
      else {
        abort();
      }
    } break;
      
    default:
      vm->running = false;
      break;
    }
  }
}

#if 1
int main(void) {
  uint32_t program[] = {
    // write 0, 65
    ENCODE_I(OP_LDI, 0, 0),
    ENCODE_I(OP_LDI, 1, 0),
    ENCODE_I(OP_LDI, 2, 65),
    ENCODE_X(OP_TRAP),
    ENCODE_I(OP_LDI, 0, 1),
    ENCODE_I(OP_LDI, 1, 0),
    ENCODE_R(OP_PRNT, 2, 0, 0),
    ENCODE_X(OP_HALT),
  };
  size_t program_sz = sizeof(program) / sizeof(program[0]);

  const char *path = "program.bin";
  FILE *f = fopen(path, "wb");
  assert(f);

  size_t written = fwrite(program, sizeof(uint32_t), program_sz, f);
  printf("Written %zu/%zu bytes.\n", written, program_sz);

  assert(fclose(f) == 0);

  printf("Generated file '%s'.\n", path);
  return 0;
}
#else
int main(int argc, char **argv) {
  assert(argc == 2);
  const char *path = argv[1];
  VM vm = {0};
  load_program_from_file(&vm, path);
  vm_run(&vm);
  
  return 0;
}
#endif // 0
