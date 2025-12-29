#ifndef STACK_H_
#define STACK_H_

#include <stdint.h>

#define STACK_DEPTH_LIMIT 127

typedef struct {
    uint32_t arr[STACK_DEPTH_LIMIT];
    int top;
} Stack;

void initialize(Stack *stack);

int isFull(Stack *stack);
int isEmpty(Stack *stack);
int push(Stack *stack, uint32_t value);
int64_t pop(Stack *stack);
int64_t peek(Stack *stack);
int get_top(Stack *stack);

#endif