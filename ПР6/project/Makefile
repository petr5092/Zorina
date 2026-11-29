.PHONY: all clean analyze
all:
	gcc -std=c89 -g -O0 -fPIE -pie elf_demo.c -o elf_demo
	gcc -std=c89 -g -O0 -fno-pie -no-pie elf_demo.c -o elf_exec
	gcc -std=c89 -g -O0 -fPIC -c elf_demo.c -o elf_demo.o
	gcc -shared elf_demo.o -o libelfdemo.so
	cp elf_demo elf_stripped
	strip elf_stripped
analyze: all
	sh ./analyze.sh
clean:
	rm -f elf_demo elf_exec elf_demo.o libelfdemo.so elf_stripped
