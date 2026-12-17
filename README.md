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
| `CALL` | Calls a label |
| `RET` | Returns from a label "scope" |
| `LOAD` | Loads an address stored in `rs1` into `rd` |
| `STORE` | Puts `rd` into the memory address stored in `rs1` |

## Traps

> [!NOTE]
> Currently the `trap` instruction hasn't been implemented.

## Semantics of the `CMP` instruction

> **The `CMP` instruction pushes `0` to the stack when equal, and `1` when not equal.**

## Quick Start

``` console
$ cc -o main main.c -DGENERATE
$ ./main progam.bin
[...]
$ cc -o main main.c
$ ./main program.bin
```
