import os
import subprocess

if __name__ == "__main__":
    files = os.listdir("./binary_files/")
    for file in files:
        if file in ["NOTE.md"]:
            continue
        input_file = f"./binary_files/{file}"
        output_binary_file = f"./output_files/{file}"
        output_file = f"{output_binary_file}.asm"
        subprocess.run(["./build/decoder", input_file, output_file], check=False)
        subprocess.run(["nasm", "-o", output_binary_file, output_file], check=True)
        subprocess.run(["cmp", input_file, output_binary_file], check=True)
    print("OK!")
