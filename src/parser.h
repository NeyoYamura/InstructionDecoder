#pragma once
#include "instruction.h"
#include <stdio.h>

void parse_instruction(Instruction* instruction, FILE* input_file, int instruction_code);
