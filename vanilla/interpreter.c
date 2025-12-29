#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../utils/stack.h"
#include <time.h>

#define DEBUG 0
#define TIME_DEBUG 1
#define FORCE_VANILLA_BF 0

#if (FORCE_VANILLA_BF == 1)
    #define DATA_SIZE 30000
#endif

#if (TIME_DEBUG == 1)
    #define OUTPUT 0
#endif

#ifndef OUTPUT
    #define OUTPUT 1
#endif

#ifndef DATA_SIZE
    #define DATA_SIZE 100000
#endif

#define STEP_C '>' // steps the pointer ahead
#define BSTEP_C '<' // steps the pointer back
#define OPENLOOP_C '[' // the opening token marking the start of a loop
#define CLOSELOOP_C ']' // the closing token for a loop
#define INC_C '+' // increments the current cell
#define DEC_C '-' // decrements the current cell
#define OUT_C '.' // prints out the current cells value as a char
#define IN_C ',' // accepts a char as input and stores it in the current cell

// the following symbols and features are not part of vanilla bf but are of bf+, my extention
#define LOAD_REG_C '$' // loads the current cell into the programs register
#define STORE_REG_C '%' // stores the registers value into the current cell
#define REG_SWAP_C '&' // swaps the registers value and the current cells value

enum { // keep less than 16 so they don't overflow in the OPCODE struct
    STEP,
    BSTEP,
    OPENLOOP,
    CLOSELOOP,
    INC,
    DEC,
    OUT,
    IN,
    
    LOAD_REG,
    STORE_REG,
    REG_SWAP,
    
    END
};

typedef struct {
    unsigned short op : 4; // 15 values
    unsigned short len : 12; // 0 - 4095
} OPCODE;

int is_symbol(char c) {
    return  c == STEP_C ||
            c == BSTEP_C ||
            c == OPENLOOP_C ||
            c == CLOSELOOP_C ||
            c == INC_C ||
            c == DEC_C ||
            c == OUT_C ||
            c == IN_C ||
            (c == LOAD_REG_C && !FORCE_VANILLA_BF) ||
            (c == STORE_REG_C && !FORCE_VANILLA_BF) ||
            (c == REG_SWAP_C && !FORCE_VANILLA_BF);
}

int get_op(char c) {
    switch (c) {
        case (STEP_C): return STEP;
        case (BSTEP_C): return BSTEP;
        case (OPENLOOP_C): return OPENLOOP;
        case (CLOSELOOP_C): return CLOSELOOP;
        case (INC_C): return INC;
        case (DEC_C): return DEC;
        case (OUT_C): return OUT;
        case (IN_C): return IN;
        case (LOAD_REG_C): return LOAD_REG;
        case (STORE_REG_C): return STORE_REG;
        case (REG_SWAP_C): return REG_SWAP;
    }
    return -1;
}

char get_char(int op) {
    switch (op) {
        case (STEP): return STEP_C;
        case (BSTEP): return BSTEP_C;
        case (OPENLOOP): return OPENLOOP_C;
        case (CLOSELOOP): return CLOSELOOP_C;
        case (INC): return INC_C;
        case (DEC): return DEC_C;
        case (OUT): return OUT_C;
        case (IN): return IN_C;
        case (LOAD_REG): return LOAD_REG_C;
        case (STORE_REG): return STORE_REG_C;
        case (REG_SWAP): return REG_SWAP_C;
    }
    return '#';
}


long fsize(FILE *fp) {
    long prev = ftell(fp);
    fseek(fp, 0L, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, prev, SEEK_SET);
    return sz;
}

typedef struct {
    uint32_t size;
    uint32_t head;
    uint32_t pc;
    int running;
    OPCODE *program;
    uint32_t *matches;
    uint16_t data[DATA_SIZE];
    uint16_t reg;
} Program;

int load_program(Program* program, FILE* fileptr) {
    long size = fsize(fileptr);
    if (size == -1) return -1;
    program->program = malloc(sizeof(OPCODE)*(size+1)); // opcode struct is 2 bytes
    if (!program->program) return -1;
    program->head = 0;
    program->pc = 0;
    
    // i know this is inefficient but its simple
    int c;
    uint32_t i = 0;
    
    char last_char = -1;
    unsigned short run = 1;
    
    int written = 0;
    
    while ((c = fgetc(fileptr)) != EOF) {
        if (is_symbol((char)c)) {
            //program->program[i++] = (char)c;
            
            if (last_char == -1) {
                last_char = (char)c;
                run = 1;
                continue;
            }
            
            if (c == last_char && run < 4095 && c != OPENLOOP_C && c != CLOSELOOP_C && c != IN_C && c != OUT_C) {
                run++;
                written = 0;
            } else {
                program->program[i++] = (OPCODE){.op = get_op(last_char), .len = run};
                last_char = (char)c;
                run = 1;
            }
        }
    }
    
    if (last_char != -1) {
        program->program[i++] = (OPCODE){.op = get_op(last_char), .len = run};
    }
    
    // shrink with realloc after loading in file
    //program->program[i] = (OPCODE){.op = END, .len = 0};

    
    OPCODE *tmp = realloc(program->program, sizeof(OPCODE) * (i + 1));
    if (tmp) program->program = tmp;
    program->size = i;
    
    memset(program->data, 0, sizeof(program->data));
    
    return 0;
}

int generate_matches(Program* program) {
    
    Stack stack;
    initialize(&stack);
    
    uint32_t size = program->size;
    if (size == 0) {
        printf("Program size is 0, returning\n");
        return -1;
    }
    
    if ((program->matches = malloc(sizeof(uint32_t) * size)) == 0) {
        return -1;
    }
    
    //uint32_t temp = 0;
    for (uint32_t i = 0; i < size; i++) {
        //temp = i;
        OPCODE op = program->program[i];
        
        //printf("#%i Scanning op %c:%i. Stack is at %i \n", i, get_char(op.op), op.len, get_top(&stack));
        
        if (op.op == OPENLOOP) {
            if (push(&stack, i) == -1) {
                printf("Error pushing to stack\n");
                return -1;
            }
        } else if (op.op == CLOSELOOP) {
            int64_t value = pop(&stack);
            if (value == -1) {
                printf("Stack underflow in match generation\n");
                return -1; // let the caller handle error cleanup
            }
            uint32_t t = (uint32_t) value;
            program->matches[t] = i;
            program->matches[i] = t;
        }
    }
    
    //printf("Matching result: %i (%i - %i) \n", (size - temp), size, temp);
    
    if (!isEmpty(&stack)) {
        printf("Unmatched bracket at: ");
        while (!isEmpty(&stack)) {
            printf("%lld", (long long)pop(&stack));
        }
        return -1; // let the caller handle error cleanup
    }
    
    return 0;
}

uint32_t wrap_add(uint32_t initial_value, uint32_t value, uint32_t max) {
    long long result = (uint64_t)initial_value + (uint64_t)value;
    
    result %= ((uint64_t)max + 1);
    
    return (uint32_t)result;
}

uint32_t wrap_sub(uint32_t initial_value, uint32_t value, uint32_t max) {
    long long result = initial_value - value;
    if (result < 0) {
        result += ((long long)max + 1);
    }
    
    result %= (max + 1);
    
    return (uint32_t)result;
}

void program_step(Program *program) {
    if (program->pc >= program->size) {
        program->running = 0;
        return;
    }
    
    OPCODE op = program->program[program->pc];
    
    if (op.len == 0) {
        printf("Encountered OPCODE %c with len 0 at %u", get_char(op.op), program->pc);
        program->running = 0;
        return;
    }
    
    int pc_moved = 0;
    
    switch (op.op) {
    
        case INC: 
            #if FORCE_VANILLA_BF
                program->data[program->head] = (program->data[program->head] + 1) & 0xFF;
                break;
            #endif
            
            program->data[program->head] += op.len;
            break;
        
        case DEC:
            #if FORCE_VANILLA_BF
                program->data[program->head] = (program->data[program->head] - 1) & 0xFF;
                break;
            #endif
            
            program->data[program->head] -= op.len;
            break;
        case STEP:
            program->head = wrap_add(program->head, op.len, DATA_SIZE - 1);
            break;
        case BSTEP:
            program->head = wrap_sub(program->head, op.len, DATA_SIZE - 1);
            break;
        case IN:
            int ch = getchar();
            program->data[program->head] = (ch == EOF) ? 0 : (uint8_t)ch;
            break;
        case OUT:
            #if OUTPUT
                putchar((unsigned char)(program->data[program->head] & 0xFF));
                #if DEBUG
                    fflush(stdout);
                #endif
            #endif
            
            break;
        case CLOSELOOP:
            if (program->data[program->head] != 0) {
                program->pc = program->matches[program->pc];
                pc_moved = 1;
            }
            break;
        case OPENLOOP:
            if (program->data[program->head] == 0) {
                program->pc = program->matches[program->pc]+1;
                pc_moved = 1;
            }
            break;
        case LOAD_REG:
            #if !FORCE_VANILLA_BF
                program->reg = program->data[program->head];
            #endif
            break;
        case STORE_REG:
            #if !FORCE_VANILLA_BF
                program->data[program->head] = program->reg;
            #endif
            break;
        case REG_SWAP:
            #if !FORCE_VANILLA_BF
                uint32_t temp = program->reg;
                program->reg = program->data[program->head];
                program->data[program->head] = temp;
            #endif
            break;
        default:
            #if DEBUG
                printf("char '%c' isn't a handled OPCODE. Skipping\n", op.op);
            #endif
            break;
        }
    
    if (!pc_moved) {
        program->pc++;
    }
}

void cleanup(Program* program) {
    if (program->program) free(program->program);
    if (program->matches) free(program->matches);
}

int main(int argc, char *argv[]) {
    //printf("%i\n", argc);
    if (argc < 2) {
        printf("No file specified\n");
        return 1;
    }
    
    const char* filename = argv[1];
    
    FILE *ptr = fopen(filename, "rb");
    if (ptr == NULL) {
        printf("Error opening file %s\n", filename);
        return 1;
    }
    
    Program program = {0};
    
    if (load_program(&program, ptr) < 0) {
        printf("Error allocating memory.\n");
        fclose(ptr);
        cleanup(&program);
        return 1;
    }
    
    fclose(ptr);
    
    if (generate_matches(&program) != 0) {
        printf("Error generating matches\n");
        cleanup(&program);
        return 1;
    }
    
    // do the program stepping here
    
    // test
    //printf("Size of program: %u\n", program.size);
    #if DEBUG
        for (OPCODE i = 0; i < program.size; i++) { printf("%us", program.program[i]); } 
        printf("\n");
    #endif
    
    program.running = 1;
    
    long long exc_tokens = 0;
    
    clock_t start_clk = clock();
    
    while (program.running) {
        //exc_tokens += program.program[program.pc].len;
        program_step(&program);
    }
    
    #if TIME_DEBUG
        long double time = (clock() - start_clk) / (long double) CLOCKS_PER_SEC;
        printf("\nRaw execution in %Lf sec (%i tokens/second) %lld total tokens\n", time, (int)(exc_tokens / time), exc_tokens);
    #endif
    
    // temp test
    #if DEBUG
        for (int i = 0; i < 10; i++) {printf("%hu,", program.data[i]);} 
        printf("\n");
    #endif
    
    cleanup(&program);
    
    return 0;
}