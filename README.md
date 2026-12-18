# BVM: A basic virtual machine implementation in C

## Instructions

| Name | Meaning |
| ---- | ------- |
| `PUSH` | Pushes onto the vm's stack |
| `ADD`, `SUB`, `MUL`, `DIV`, `MOD` | Does binary operators on registers |
| `TRAP` | Triggers a trap of the VM |
| `OUT` | `OUT` prints the register with the format `%d` |
| `NOP` | Does nothing |
| `HALT` | Cleanly exits the VM |
| `JMP` | Unconditional jump |
| `CALL` | Calls a label |
| `RET` | Returns from a label "scope" |
| `LOAD` | Loads an address stored in `rs1` into `rd` |
| `STORE` | Puts `rd` into the memory address stored in `rs1` |
| `PRNT` | Expects two operands on the stack: address of the first character in the string, and the length of the string, and it simply prints the string |

## Traps

> [!NOTE]
> Currently the `trap` instruction hasn't been implemented.

## Pointers

> **Pointers are defined as addresses in memory that are stored as 16-bit values in registers.**

## The `PRNT` instruction

> [!NOTE]
> You need to write the string character-by-character into memory, then push the first address onto the stack, and the length of the string on the stack.

> [!TIP]
> In order, push the address first, then the length.

## Comparison instructions

* EQ
* NEQ
* LT
* GT
* LE
* GE

## Jump instructions

* JEQ
* JNEQ
* JLT
* JGT
* JLE
* JGE

## Quick Start

To generate a test program that prints `Hello, world!`, you can use:

``` console
$ cc -o main main.c -DGENERATE && ./main test.bin
```

To run it, you simply compile without the generate flag and use:

``` console
$ cc -o main main.c && ./main -h
```

And the help menu will tell you what to do.
