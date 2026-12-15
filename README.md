# BVM: A basic virtual machine implementation in C

## Quick Start

``` console
$ cc -o main main.c && ./main
Written 8/8 bytes.
Generated file 'program.bin'.
```

Then, edit `#if 1` to `#if 0`, and run:

``` console
$ cc -o main main.c && ./main program.bin
A
```
