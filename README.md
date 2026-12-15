# BVM: A basic virtual machine implementation in C

## Quick Start

``` console
# Assemble and run program
$ cc -o asm asm.c
$ ./asm test.asm test.bin
Assembled 8 instructions into 'test.bin'.
$ cc -o main main.c
$ ./main test.bin
A
```

``` console
# Pre-generate program
$ cc -o main main.c -DGENERATE
$ ./main
$ cc -o main main.c
$ ./main program.bin
```
