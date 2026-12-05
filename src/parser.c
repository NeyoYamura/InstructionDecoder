#include <stdio.h>
#include <stdlib.h>
#include "instruction.h"


int get_displacement(int dl, int dh) {
    if (dh != 0) {
        return (signed short)(dl + (signed short)(dh << 8));
    }
    return (signed char)dl;
}

Register register_encoding(unsigned char reg, unsigned char w_flag){
    int value = reg + (w_flag << 3);
    switch(value) {
        case 0b0000: return AL;
        case 0b1000: return AX;
        case 0b0001: return CL;
        case 0b1001: return CX;
        case 0b0010: return DL;
        case 0b1010: return DX;
        case 0b0011: return BL;
        case 0b1011: return BX;
        case 0b0100: return AH;
        case 0b1100: return SP;
        case 0b0101: return CH;
        case 0b1101: return BP;
        case 0b0110: return DH;
        case 0b1110: return SI;
        case 0b0111: return BH;
        case 0b1111: return DI;
    };
    return 0;
}

Memory memory_encoding(unsigned char rm, unsigned char mod, int displacement){
    Memory memory = (Memory){ 0 };
    memory.displacement = displacement;
    switch(rm) {
        case 0b000: memory.reg1 = BX; memory.reg2 = SI; break;
        case 0b001: memory.reg1 = BX; memory.reg2 = DI; break;
        case 0b010: memory.reg1 = BP; memory.reg2 = SI; break;
        case 0b011: memory.reg1 = BP; memory.reg2 = DI; break;
        case 0b100: memory.reg1 = SI; memory.reg2 = NO_REG; break;
        case 0b101: memory.reg1 = DI; memory.reg2 = NO_REG; break;
        case 0b110: memory.reg1 = (mod > 0) ? BP : NO_REG ; memory.reg2 = NO_REG; break;
        case 0b111: memory.reg1 = BX; memory.reg2 = NO_REG; break;
    }
    return memory;
}

void set_cmd_jump(Instruction* instruction, FILE* input_file, InstructionType jump_type) {
    Immediate imm = (Immediate){ .data = (signed char)(fgetc(input_file)) };
    instruction->type = jump_type;
    instruction->arg1 = (InstructionArgument){ .type = JUMP, .imm = imm };
}

InstructionArgument get_rm_argument(unsigned char mod, unsigned char rm, unsigned char w_flag, int displacement) {
    if (mod == 3){
        return (InstructionArgument){ .type = REGISTER, .reg = register_encoding(rm, w_flag) };
    } else {
        return (InstructionArgument){ .type = MEMORY, .mem = memory_encoding(rm, mod, displacement) };
    }
}

void set_cmd_rm_to_reg(
    Instruction* instruction,
    FILE* input_file,
    InstructionType instruction_type,
    int instruction_code
) {
    int instr2 = fgetc(input_file);
    int d_flag = (instruction_code & 0b10) == 2;
    unsigned char w_flag = (instruction_code & 0b1);
    unsigned char reg_code = (instr2 >> 3) & 0b111;
    unsigned char mod = instr2 >> 6;
    unsigned char rm = instr2 & 0b111;
    int read_dl = (mod == 2 || mod == 1 || (rm == 6 && mod == 0));
    int read_dh = (mod == 2 || (read_dl && mod == 0));
    int dl = read_dl ? fgetc(input_file) : 0;
    int dh = read_dh ? fgetc(input_file) : 0;
    int displacement = get_displacement(dl, dh);

    instruction->type = instruction_type;
    Register reg = register_encoding(reg_code, w_flag);
    if (d_flag){
        instruction->arg1 = (InstructionArgument){ .type = REGISTER, .reg = reg };
        instruction->arg2 = get_rm_argument(mod, rm, w_flag, displacement);
    } else {
        instruction->arg1 = get_rm_argument(mod, rm, w_flag, displacement);
        instruction->arg2 = (InstructionArgument){ .type = REGISTER, .reg = reg };
    }
}

void set_cmd_imm_to_rm(
    Instruction* instruction,
    FILE* input_file,
    InstructionType instruction_type,
    int instruction_code,
    int instruction_code2
) {
    int w_flag = (instruction_code & 0b1);
    unsigned char mod = (instruction_code2 >> 6);
    unsigned char rm_code = instruction_code2 & 0b111;
    int read_dl = (mod == 2 || mod == 1 || (rm_code == 6 && mod == 0));
    int read_dh = (mod == 2 || (read_dl && mod == 0));
    int read_d2 = 0;
    if(instruction_type == MOV) {
        read_d2 = w_flag;
    } else {
        read_d2 = (instruction_code & 0b11) == 1;
    }
    int dl = read_dl ? fgetc(input_file) : 0;
    int dh = read_dh ? fgetc(input_file) : 0;
    int displacement = get_displacement(dl, dh);
    int d1 = fgetc(input_file);
    int d2 = read_d2 ? fgetc(input_file) : 0;
    int data_displacement = get_displacement(d1, d2);

    instruction->type = instruction_type;
    instruction->arg1 = get_rm_argument(mod, rm_code, w_flag, displacement);
    instruction->arg2 = (InstructionArgument){ .type = IMMEDIATE, .imm = (Immediate){ .data = data_displacement } };
    if(w_flag){
        instruction->arg2.imm.size = WORD;
    } else {
        instruction->arg2.imm.size = BYTE;
    }
}

void set_cmd_imm_to_acc(
    Instruction* instruction,
    FILE* input_file,
    InstructionType instruction_type,
    int instruction_code
){
    int w_flag = instruction_code & 0b1;
    int dl = fgetc(input_file);
    int dh = w_flag ? fgetc(input_file) : 0;
    int displacement = get_displacement(dl, dh);
    instruction->type = instruction_type;
    instruction->arg1 = (InstructionArgument){ .type = REGISTER };
    instruction->arg2 = (InstructionArgument){ .type = IMMEDIATE, .imm = (Immediate){ .data = displacement } };
    if(w_flag){
        instruction->arg1.reg = AX;
    } else {
        instruction->arg1.reg = AL;
    }
}

void set_cmd_mov_imm_to_reg(Instruction* instruction, FILE* input_file, unsigned char instruction_code) {
    int w_flag = (instruction_code >> 3) & 0b1;
    int reg_code = instruction_code & 0b111;
    int dl = fgetc(input_file);
    int dh = w_flag ? fgetc(input_file) : 0;
    Register reg = register_encoding(reg_code, w_flag);
    Immediate imm = (Immediate){ .data = get_displacement(dl, dh) };
    instruction->type = MOV;
    instruction->arg1 = (InstructionArgument){ .type = REGISTER, .reg = reg };
    instruction->arg2 = (InstructionArgument){ .type = IMMEDIATE, .imm = imm };
}

void set_cmd_mov_mem_to_acc(Instruction* instruction, FILE* input_file) {
    int dl = fgetc(input_file);
    int dh = fgetc(input_file);
    int displacement = get_displacement(dl, dh);
    instruction->type = MOV;
    instruction->arg1 = (InstructionArgument){ .type = REGISTER, .reg = AX };
    instruction->arg2 = (InstructionArgument){ .type = MEMORY, .mem = (Memory){
        .reg1 = NO_REG,
        .reg2 = NO_REG,
        .displacement = displacement
    } };
}

void set_cmd_mov_acc_to_mem(Instruction* instruction, FILE* input_file) {
    int dl = fgetc(input_file);
    int dh = fgetc(input_file);
    int displacement = get_displacement(dl, dh);
    instruction->type = MOV;
    instruction->arg1 = (InstructionArgument){ .type = MEMORY, .mem = (Memory){
        .reg1 = NO_REG,
        .reg2 = NO_REG,
        .displacement = displacement
    }};
    instruction->arg2 = (InstructionArgument){ .type = REGISTER, .reg = AX };
}

void parse_instruction(Instruction* instruction, FILE* input_file, int instruction_code){
    switch(instruction_code >> 4){
        case 0b1011: set_cmd_mov_imm_to_reg(instruction, input_file, instruction_code); break;
    }
    switch(instruction_code >> 2){
        case 0b100010: set_cmd_rm_to_reg(instruction, input_file, MOV, instruction_code); break;
        case 0b000000: set_cmd_rm_to_reg(instruction, input_file, ADD,  instruction_code); break;
        case 0b001010: set_cmd_rm_to_reg(instruction, input_file, SUB, instruction_code); break;
        case 0b001110: set_cmd_rm_to_reg(instruction, input_file, CMP, instruction_code); break;
        case 0b100000: {
            int instruction_code2 = fgetc(input_file);
            int flag = (instruction_code2 >> 3) & 0b111;
            InstructionType type;
            switch(flag) {
                case 0b000: type = ADD; break;
                case 0b101: type = SUB; break;
                case 0b111: type = CMP; break;
                default:
                    printf("Invalid instruction_code2:\t%d\n", instruction_code2);
                    exit(1);
            }
            set_cmd_imm_to_rm(instruction, input_file, type, instruction_code, instruction_code2);
            break;
        }
    }
    switch(instruction_code >> 1){
        case 0b0011110: set_cmd_imm_to_acc(instruction, input_file, CMP, instruction_code); break;
        case 0b0010110: set_cmd_imm_to_acc(instruction, input_file, SUB, instruction_code); break;
        case 0b0000010: set_cmd_imm_to_acc(instruction, input_file, ADD, instruction_code); break;
        case 0b1100011: set_cmd_imm_to_rm(instruction, input_file, MOV, instruction_code, fgetc(input_file)); break;
        case 0b1010000: set_cmd_mov_mem_to_acc(instruction, input_file); break;
        case 0b1010001: set_cmd_mov_acc_to_mem(instruction, input_file); break;
    }
    switch(instruction_code) {
        case 0b01110100: set_cmd_jump(instruction, input_file, JE); break;
        case 0b01111100: set_cmd_jump(instruction, input_file, JL); break;
        case 0b01111110: set_cmd_jump(instruction, input_file, JLE); break;
        case 0b01111011: set_cmd_jump(instruction, input_file, JNP); break;
        case 0b01110001: set_cmd_jump(instruction, input_file, JNO); break;
        case 0b01110101: set_cmd_jump(instruction, input_file, JNE); break;
        case 0b01110010: set_cmd_jump(instruction, input_file, JB); break;
        case 0b01110110: set_cmd_jump(instruction, input_file, JBE); break;
        case 0b01111010: set_cmd_jump(instruction, input_file, JP); break;
        case 0b11100011: set_cmd_jump(instruction, input_file, JCXZ); break;
        case 0b01110000: set_cmd_jump(instruction, input_file, JO); break;
        case 0b01111001: set_cmd_jump(instruction, input_file, JNS); break;
        case 0b11100010: set_cmd_jump(instruction, input_file, LOOP); break;
        case 0b11100001: set_cmd_jump(instruction, input_file, LOOPZ); break;
        case 0b11100000: set_cmd_jump(instruction, input_file, LOOPNZ); break;
        case 0b01111000: set_cmd_jump(instruction, input_file, JS); break;
        case 0b01111101: set_cmd_jump(instruction, input_file, JNL); break;
        case 0b01111111: set_cmd_jump(instruction, input_file, JG); break;
        case 0b01110011: set_cmd_jump(instruction, input_file, JNB); break;
        case 0b01110111: set_cmd_jump(instruction, input_file, JNBE); break;
    }
}
