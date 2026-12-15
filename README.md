# BVM: A basic virtual machine implementation in C

## Quick Start

``` console
$ cc -o main main.c && ./main
Written 7/7 bytes.
Generated file 'program.bin'.
```

Then, edit line 171 from `#if 0` to `#if 1`, and run:

``` console
$ cc -o main main.c && ./main program.bin
65
A
```
