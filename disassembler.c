#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int get_displacement(int dl, int dh) {
    if (dh != 0) {
        return (signed short)(dl + (signed short)(dh << 8));
    }
    return (signed char)dl;
}

char* register_field_encoding(unsigned char reg, unsigned char w_flag){
    int value = reg + (w_flag << 3);
    switch(value) {
        case 0b0000: return "al";
        case 0b1000: return "ax";
        case 0b0001: return "cl";
        case 0b1001: return "cx";
        case 0b0010: return "dl";
        case 0b1010: return "dx";
        case 0b0011: return "bl";
        case 0b1011: return "bx";
        case 0b0100: return "ah";
        case 0b1100: return "sp";
        case 0b0101: return "ch";
        case 0b1101: return "bp";
        case 0b0110: return "dh";
        case 0b1110: return "si";
        case 0b0111: return "bh";
        case 0b1111: return "di";
        default: return "";
    }
}

char* memory_field_encoding(unsigned char rm, unsigned char mod, int displacement){
    int value = rm + ((mod > 0) << 3);
    char* encoding = malloc(sizeof(char) * 20);
    char displ_sign = displacement < 0 ? '-' : '+';
    short displ = abs(displacement);
    switch(value) {
        // MOD 00
        case 0b0000: strcpy(encoding, "[bx + si]"); break;
        case 0b0001: strcpy(encoding, "[bx + di]"); break;
        case 0b0010: strcpy(encoding, "[bp + si]"); break;
        case 0b0011: strcpy(encoding, "[bp + di]"); break;
        case 0b0100: strcpy(encoding, "[si]"); break;
        case 0b0101: strcpy(encoding, "[di]"); break;
        case 0b0110: sprintf(encoding, "[%d]", displacement); break;
        case 0b0111: strcpy(encoding, "[bx]"); break;
        // MOD 01 / 10
        case 0b1000: sprintf(encoding, "[bx + si %c %d]", displ_sign, displ); break;
        case 0b1001: sprintf(encoding, "[bx + di %c %d]", displ_sign, displ); break;
        case 0b1010: sprintf(encoding, "[bp + si %c %d]", displ_sign, displ); break;
        case 0b1011: sprintf(encoding, "[bp + di %c %d]", displ_sign, displ); break;
        case 0b1100: sprintf(encoding, "[si %c %d]", displ_sign, displ); break;
        case 0b1101: sprintf(encoding, "[di %c %d]", displ_sign, displ); break;
        case 0b1110: sprintf(encoding, "[bp %c %d]", displ_sign, displ); break;
        case 0b1111: sprintf(encoding, "[bx %c %d]", displ_sign, displ); break;
    }
    return encoding;
}

void set_cmd_jump(char* cmd, FILE* input_file, char* instruction) {
    char data = (signed char)(fgetc(input_file));
    sprintf(cmd, "%s $+2%+d", instruction, data);
}

void set_cmd_rm_to_reg(char* cmd, FILE* input_file, char* asm_instr, int instruction) {
    int instr2 = fgetc(input_file);
    int d_flag = (instruction & 0b10) == 2;
    unsigned char w_flag = (instruction & 0b1) == 1;
    unsigned char reg = (instr2 >> 3) & 0b111;
    unsigned char mod = instr2 >> 6;
    unsigned char rm = instr2 & 0b111;
    int read_dl = (mod == 2 || mod == 1 || (rm == 6 && mod == 0));
    int read_dh = (mod == 2 || (read_dl && mod == 0));
    int dl = read_dl ? fgetc(input_file) : 0;
    int dh = read_dh ? fgetc(input_file) : 0;
    int displacement = get_displacement(dl, dh);

    char* reg_encoding = register_field_encoding(reg, w_flag);
    char* rm_encoding = (mod == 3) ? register_field_encoding(rm, w_flag) : memory_field_encoding(rm, mod, displacement);
    if (d_flag){
        sprintf(cmd, "%s %s, %s", asm_instr, reg_encoding, rm_encoding);
    } else {
        sprintf(cmd, "%s %s, %s", asm_instr, rm_encoding, reg_encoding);
    }
    if (mod != 3) free(rm_encoding);
}

void set_cmd_imm_to_rm(char* cmd, FILE* input_file, char* asm_instr, int instruction, int instruction2) {
    int w_flag = (instruction & 0b1);
    unsigned char mod = (instruction2 >> 6);
    unsigned char rm = instruction2 & 0b111;
    int read_dl = (mod == 2 || mod == 1 || (rm == 6 && mod == 0));
    int read_dh = (mod == 2 || (read_dl && mod == 0));
    int read_d2 = 0;
    if(strcmp(asm_instr, "mov ") == 0) {
        read_d2 = w_flag;
    } else {
        read_d2 = (instruction & 0b11) == 1;
    }
    int dl = read_dl ? fgetc(input_file) : 0;
    int dh = read_dh ? fgetc(input_file) : 0;
    int displacement = get_displacement(dl, dh);
    int d1 = fgetc(input_file);
    int d2 = read_d2 ? fgetc(input_file) : 0;
    int data_displacement = get_displacement(d1, d2);
    char* rm_encoding = (mod == 3) ? register_field_encoding(rm, w_flag) : memory_field_encoding(rm, mod, displacement);
    if(w_flag){
        sprintf(cmd, "%s %s, word %d", asm_instr, rm_encoding, data_displacement);
    } else {
        sprintf(cmd, "%s %s, byte %d", asm_instr, rm_encoding, data_displacement);
    }
}

void set_cmd_imm_to_acc(char* cmd, FILE* input_file, char* asm_instr, int instruction){
    int w_flag = instruction & 0b1;
    int dl = fgetc(input_file);
    int dh = w_flag ? fgetc(input_file) : 0;
    int displacement = get_displacement(dl, dh);
    if(w_flag){
        sprintf(cmd, "%s ax, %d", asm_instr, displacement);
    } else {
        sprintf(cmd, "%s al, %d", asm_instr, displacement);
    }
}

void set_cmd_mov_imm_to_reg(char* cmd, FILE* input_file, int instruction) {
    int w_flag = (instruction >> 3) & 0b1;
    int reg = instruction & 0b111;
    int dl = fgetc(input_file);
    int dh = w_flag ? fgetc(input_file) : 0;
    char* reg_encoding = register_field_encoding(reg, w_flag);
    sprintf(cmd, "mov %s, %d", reg_encoding, get_displacement(dl, dh));
}

void set_cmd_mov_mem_to_acc(char* cmd, FILE* input_file) {
    int dl = fgetc(input_file);
    int dh = fgetc(input_file);
    sprintf(cmd, "mov ax, [%d]", get_displacement(dl, dh));
}

void set_cmd_mov_acc_to_mem(char* cmd, FILE* input_file) {
    int dl = fgetc(input_file);
    int dh = fgetc(input_file);
    sprintf(cmd, "mov [%d], ax", get_displacement(dl, dh));
}


int main(int argc, char* argv[]){
    if(argc < 2) return 1;
    char* input_path = argv[1];
    char* output_path = argv[2];
    FILE* input_file = fopen(input_path, "rb");
    FILE* output_file = fopen(output_path, "w");
    fprintf(output_file, "bits 16\n\n");

    char cmd[20];
    int instruction = fgetc(input_file);

    while(instruction != -1) {
        switch(instruction >> 4){
            case 0b1011: set_cmd_mov_imm_to_reg(cmd, input_file, instruction); break;
        }
        switch(instruction >> 2){
            case 0b100010: set_cmd_rm_to_reg(cmd, input_file, "mov ", instruction); break;
            case 0b000000: set_cmd_rm_to_reg(cmd, input_file, "add ",  instruction); break;
            case 0b001010: set_cmd_rm_to_reg(cmd, input_file, "sub ", instruction); break;
            case 0b001110: set_cmd_rm_to_reg(cmd, input_file, "cmp ", instruction); break;
            case 0b100000: {
                int instruction2 = fgetc(input_file);
                int flag = (instruction2 >> 3) & 0b111;
                switch(flag) {
                    case 0b000:
                        set_cmd_imm_to_rm(cmd, input_file, "add ", instruction, instruction2); break;
                    case 0b101:
                        set_cmd_imm_to_rm(cmd, input_file, "sub ", instruction, instruction2); break;
                    case 0b111:
                        set_cmd_imm_to_rm(cmd, input_file, "cmp ", instruction, instruction2); break;
                    default:
                        printf("Invalid instruction2:\t%d\n", instruction2);
                        return 1;
                }
                break;
            }
        }
        switch(instruction >> 1){
            case 0b0011110: set_cmd_imm_to_acc(cmd, input_file, "cmp", instruction); break;
            case 0b0010110: set_cmd_imm_to_acc(cmd, input_file, "sub", instruction); break;
            case 0b0000010: set_cmd_imm_to_acc(cmd, input_file, "add", instruction); break;
            case 0b1100011: set_cmd_imm_to_rm(cmd, input_file, "mov ", instruction, fgetc(input_file)); break;
            case 0b1010000: set_cmd_mov_mem_to_acc(cmd, input_file); break;
            case 0b1010001: set_cmd_mov_acc_to_mem(cmd, input_file); break;
        }
        switch(instruction) {
            case 0b01110100: set_cmd_jump(cmd, input_file, "je"); break;
            case 0b01111100: set_cmd_jump(cmd, input_file, "jl"); break;
            case 0b01111110: set_cmd_jump(cmd, input_file, "jle"); break;
            case 0b01111011: set_cmd_jump(cmd, input_file, "jnp"); break;
            case 0b01110001: set_cmd_jump(cmd, input_file, "jno"); break;
            case 0b01110101: set_cmd_jump(cmd, input_file, "jne"); break;
            case 0b01110010: set_cmd_jump(cmd, input_file, "jb"); break;
            case 0b01110110: set_cmd_jump(cmd, input_file, "jbe"); break;
            case 0b01111010: set_cmd_jump(cmd, input_file, "jp"); break;
            case 0b11100011: set_cmd_jump(cmd, input_file, "jcxz"); break;
            case 0b01110000: set_cmd_jump(cmd, input_file, "jo"); break;
            case 0b01111001: set_cmd_jump(cmd, input_file, "jns"); break;
            case 0b11100010: set_cmd_jump(cmd, input_file, "loop"); break;
            case 0b11100001: set_cmd_jump(cmd, input_file, "loopz"); break;
            case 0b11100000: set_cmd_jump(cmd, input_file, "loopnz"); break;
            case 0b01111000: set_cmd_jump(cmd, input_file, "js"); break;
            case 0b01111101: set_cmd_jump(cmd, input_file, "jnl"); break;
            case 0b01111111: set_cmd_jump(cmd, input_file, "jg"); break;
            case 0b01110011: set_cmd_jump(cmd, input_file, "jnb"); break;
            case 0b01110111: set_cmd_jump(cmd, input_file, "jnbe"); break;
        }

        if(strcmp(cmd, "") == 0){
            printf("Invalid instruction:\t%d\n", instruction);
            return 1;
        }

        fprintf(output_file, "%s\n", cmd);
        strncpy(cmd, "", sizeof(cmd));
        instruction = fgetc(input_file);
    }
    fclose(input_file);
    fclose(output_file);
    return 0;
}
