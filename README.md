# BVM: A basic virtual machine implementation in C

## Instructions

| Name | Meaning |
| ---- | ------- |
| `PUSH` | Pushes onto the vm's stack |
| `ADD`, `SUB`, `MUL`, `DIV`, `MOD` | Does binary operators on registers |
| `TRAP` | Triggers a trap of the VM |
| `PRNT` vs `OUT` | `OUT` prints it with the format `%d`, while `PRNT` prints the register with the format `%c` |
| `NOP` | Does nothing |
| `HALT` | Cleanly exits the VM |
| `CMP` | Compares two registers; pushes 1 if yes and 0 if no |
| `JMP` and `JZ` | Unconditional and conditional jump based on top off stack |

## Traps

> [!NOTE]
> Currently the `trap` instruction hasn't been implemented.

## Quick Start

``` console
$ cc -o main main.c -DGENERATE
$ ./main progam.bin
[...]
$ cc -o main main.c
$ ./main program.bin
```
