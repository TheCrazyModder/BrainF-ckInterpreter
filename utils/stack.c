#include "stack.h"
#include <stdio.h>

void initialize(Stack *stack) {
    stack->top = -1;
}

int isFull(Stack *stack) {
    return stack->top == STACK_DEPTH_LIMIT-1;
}

int isEmpty(Stack *stack) {
    return stack->top == -1;
}

int push(Stack *stack, uint32_t value) {
    if (isFull(stack)) {
        printf("Stack Overflow Error");
        return -1;
    }
    
    stack->arr[++stack->top] = value;
    return 0;
}

int64_t pop(Stack *stack) {
    if (isEmpty(stack)) {
        return -1;
    }
    
    uint32_t popped = stack->arr[stack->top];
    stack->top--;
    return (int64_t)popped;
}

int64_t peek(Stack *stack) {
    if (isEmpty(stack)) {
        return -1;
    }
    return (int64_t)stack->arr[stack->top];
}

int get_top(Stack *stack) {return stack->top;}