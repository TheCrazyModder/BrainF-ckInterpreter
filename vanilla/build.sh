rm interpreter.o


# gcc -O3 -march=native -flto -Wall -Wextra -std=c11 -o interpreter.o interpreter.c ../utils/stack.c
gcc -o interpreter.o interpreter.c ../utils/stack.c

./interpreter.o $1