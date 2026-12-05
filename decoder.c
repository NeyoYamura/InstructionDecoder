#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "instruction.h"
#include "parser.h"
#include "serializer.h"


int main(int argc, char* argv[]){
    if(argc < 2) return 1;
    char* input_path = argv[1];
    char* output_path = argv[2];
    FILE* input_file = fopen(input_path, "rb");
    FILE* output_file = fopen(output_path, "w");
    fprintf(output_file, "bits 16\n\n");

    char cmd[60];
    Instruction instruction = { 0 };
    int instruction_code = fgetc(input_file);

    while(instruction_code != -1) {
        parse_instruction(&instruction, input_file, instruction_code);
        serialize_instruction(&instruction, cmd);
        fprintf(output_file, "%s\n", cmd);
        instruction_code = fgetc(input_file);
    }
    fclose(input_file);
    fclose(output_file);
    return 0;
}
