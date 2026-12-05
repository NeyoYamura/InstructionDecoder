#include <stdio.h>
#include <stdlib.h>
#include "instruction.h"


int use_two_args(InstructionType type){
    return (type == ADD) || (type == SUB) || (type == CMP) || (type == MOV);
}

char* get_instruction_type_cmd(InstructionType type){
    switch (type) {
        case MOV: return "mov";
        case CMP: return "cmp";
        case ADD: return "add";
        case SUB: return "sub";
        case JE: return "je";
        case JL: return "jl";
        case JLE: return "jle";
        case JNP: return "jnp";
        case JNO: return "jno";
        case JNE: return "jne";
        case JB: return "jb";
        case JBE: return "jbe";
        case JP: return "jp";
        case JCXZ: return "jcxz";
        case JO: return "jo";
        case JNS: return "jns";
        case LOOP: return "loop";
        case LOOPZ: return "loopz";
        case LOOPNZ: return "loopnz";
        case JS: return "js";
        case JNL: return "jnl";
        case JG: return "jg";
        case JNB: return "jnb";
        case JNBE: return "jnbe";
    }
}

char* get_register_cmd(Register reg){
    switch(reg){
        case AL: return "al";
        case AX: return "ax";
        case CL: return "cl";
        case CX: return "cx";
        case DL: return "dl";
        case DX: return "dx";
        case BL: return "bl";
        case BX: return "bx";
        case AH: return "ah";
        case SP: return "sp";
        case CH: return "ch";
        case BP: return "bp";
        case DH: return "dh";
        case SI: return "si";
        case BH: return "bh";
        case DI: return "di";
        case NO_REG: return "err";
    }
}

void set_immediate_cmd(char* cmd, Immediate imm) {
    switch (imm.size) {
        case WORD: sprintf(cmd, "word %d", imm.data); break;
        case BYTE: sprintf(cmd, "byte %d", imm.data); break;
        default: sprintf(cmd, "%d", imm.data); break;
    }
}

void set_memory_cmd(char* cmd, Memory mem){
    int arg1_valid = mem.reg1 > 0;
    int arg2_valid = mem.reg2 > 0;
    int displ_valid = mem.displacement != 0;
    char displ_sign = (mem.displacement < 0) ? '-' : '+';
    int displ_val = abs(mem.displacement);
    char* reg1 = get_register_cmd(mem.reg1);
    char* reg2 = get_register_cmd(mem.reg2);
    int value = (arg1_valid << 2) + (arg2_valid << 1) + displ_valid;
    switch(value){
        case 0b000: break;
        case 0b001: sprintf(cmd, "[%d]", mem.displacement); break;
        case 0b010: sprintf(cmd, "[%s]", reg2); break;
        case 0b011: sprintf(cmd, "[%s %c %d]", reg2, displ_sign, displ_val); break;
        case 0b100: sprintf(cmd, "[%s]", reg1); break;
        case 0b101: sprintf(cmd, "[%s %c %d]", reg1, displ_sign, displ_val); break;
        case 0b110: sprintf(cmd, "[%s + %s]", reg1, reg2); break;
        case 0b111: sprintf(cmd, "[%s + %s %c %d]", reg1, reg2, displ_sign, displ_val); break;
    }
}

void set_argument_cmd(char* cmd, InstructionArgument arg) {
    switch(arg.type){
        case JUMP: sprintf(cmd, "$+2%+d", arg.imm.data); break;
        case REGISTER: sprintf(cmd, "%s", get_register_cmd(arg.reg)); break;
        case IMMEDIATE: set_immediate_cmd(cmd, arg.imm); break;
        case MEMORY: set_memory_cmd(cmd, arg.mem); break;
    }
}

void serialize_instruction(Instruction* instruction, char* cmd){
    char* instruction_type_cmd = get_instruction_type_cmd(instruction->type);
    char* first_arg_cmd = malloc(sizeof(char) * 20);
    set_argument_cmd(first_arg_cmd, instruction->arg1);
    if(use_two_args(instruction->type)) {
        char* second_arg_cmd = malloc(sizeof(char) * 20);
        set_argument_cmd(second_arg_cmd, instruction->arg2);
        sprintf(cmd, "%s %s, %s", instruction_type_cmd, first_arg_cmd, second_arg_cmd);
        free(second_arg_cmd);
    } else {
        sprintf(cmd, "%s %s", instruction_type_cmd, first_arg_cmd);
    }
    free(first_arg_cmd);
}
