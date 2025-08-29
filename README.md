# asm8085

## About

This is an assembler for the Intel 8085 processor intended to be used with my [8085 emulator](https://github.com/ktheos78/8085vm), to convert Assembly programs into loadable machine code. It is case insensitive, supports comments, and most 8085 Assembly instructions except for conditional instructions related to the P, S and AC flags. Additionally, assembler directives such as `ORG`, `DB`, `EQU`, as well as macros are not supported (yet). Note that it is assumed that the program is loaded into address `0x0800`.

## Use

To use the assembler, build using `make` and then run it by typing `./asm8085 <input file> [output file]`; if no output file is provided, the output is written into `./prog.bin` by default.