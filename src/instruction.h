#pragma once

typedef enum {
    MOV, ADD, SUB, CMP, JE, JL, JLE, JNP, JNO, JNE, JB, JBE, JP,
    JCXZ, JO, JNS, LOOP, LOOPZ, LOOPNZ, JS, JNL, JG, JNB, JNBE,
} InstructionType;

typedef enum {
    REGISTER,
    MEMORY,
    IMMEDIATE,
    JUMP,
} ArgumentType;

typedef enum {
    NO_REG = 0, AL, AX, CL, CX, DL, DX, BL, BX, AH, SP, CH, BP, DH, SI, BH, DI,
} Register;

typedef enum {
    NO_SIZE,
    BYTE,
    WORD,
} ImmediateSize;

typedef struct {
    Register reg1;
    Register reg2;
    int displacement;
} Memory;

typedef struct {
    int data;
    ImmediateSize size;
} Immediate;

typedef struct {
    ArgumentType type;
    Register reg;
    Memory mem;
    Immediate imm;
} InstructionArgument;

typedef struct {
    InstructionType type;
    InstructionArgument arg1;
    InstructionArgument arg2;
} Instruction;
