#!/bin/sh
# Analyze the coursework files and /bin/ps with standard Linux commands.
export LC_ALL=C
mkdir -p ../logs
for target in elf_demo elf_exec elf_demo.o libelfdemo.so elf_stripped /bin/ps; do
    name=$(basename "$target")
    {
        echo "FILE: $target"
        file "$target"
        hexdump -C -n 64 "$target"
        readelf -h "$target"
        echo '--- program headers and section mapping ---'
        readelf -lW "$target"
        echo '--- section headers ---'
        readelf -SW "$target"
        readelf -dW -sW -g "$target"
        size "$target"
    } > "../logs/$name.txt" 2>&1
done
objdump -d -M intel elf_demo > ../logs/disassembly.txt
objdump -s -j .rodata elf_demo > ../logs/rodata.txt
readelf -rW elf_demo.o > ../logs/relocations.txt
printf 'Executable output: ' > ../logs/run.txt
./elf_demo >> ../logs/run.txt
printf 'Shell executable: ' > ../logs/shell.txt
readlink /proc/$$/exe >> ../logs/shell.txt
bash --version | head -n 1 >> ../logs/shell.txt
printf 'Analysis saved in ../logs\n'
