#!/bin/zsh
source ~/.zshrc

sed -i '' '148c\
#if 1' main.c

echo "\n----GENERATION----\n\n"

clang -o main main.c
if [ $? -eq 0 ]; then
    ./main
    if [ $? -eq 0 ]; then rm main; fi
fi

sed -i '' '148c\
#if 0' main.c

echo "\n----EXECUTION----\n\n"

clang -o main main.c
if [ $? -eq 0 ]; then
    ./main program.bin
    if [ $? -eq 0 ]; then rm main program.bin; fi
fi

sed -i '' '148c\
#if 1' main.c
