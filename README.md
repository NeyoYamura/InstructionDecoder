# 8086 Decoder

This is a learning project for Computer Enhance course.
In this project I am attempting to learn more how CPU works by writing 8086 decoder (or disassembler).
Decoder translates binary files into assemble file (.asm).

# How to compile
## Build CMAKE
```shell
cmake -B build
```

## Build exec
```shell
cmake --build build
```

# How to test
To test correctness of my program, I am using files that Casey Muratori (author of Computer Enhance course) has prepared.
The idea is following
1. Decompile binary into assembly
1. Compile assembly into binary with nasm tool
1. Test if there is any difference between input and output binary file (If there is any you can use assembly file for debugging) 

Testing all files can be done with python script
```shell
python test.py
```

# Resources

- [Computer Enhance Course](https://www.computerenhance.com/)
- [8086 User manual](https://edge.edx.org/c4x/BITSPilani/EEE231/asset/8086_family_Users_Manual_1_.pdf)
- [nasm](https://www.nasm.us/)
- [Test files](https://github.com/cmuratori/computer_enhance/tree/main/perfaware/part1)
